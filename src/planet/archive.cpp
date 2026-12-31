#include "observer.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <utility>
#include <string_view>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
namespace planet {
namespace fs=std::filesystem;
namespace {
struct DamagedArchive:std::runtime_error{
    DamagedArchive():std::runtime_error("damaged archive envelope"){}
};
void verify(bool ok){if(!ok)throw std::runtime_error("invalid W3 archive or unsupported version");}
constexpr auto version="OBSERVER-3.1/W2-v1/mesh1/dt600/no-rng/no-events";
uint64_t checksum(std::string_view data){
    uint64_t h=14695981039346656037ULL;
    for(unsigned char c:data)h=(h^c)*1099511628211ULL;
    return h; // accidental corruption only
}
template<class F>void fieldsOf(Config& c,F f){
    f(c.schema);f(c.rules);f(c.data);f(c.processes);f(c.seed);f(c.n);
    f(c.mass);f(c.radius);f(c.starMass);f(c.starRadius);f(c.luminosity);f(c.axis);
    f(c.ecc);f(c.spin);f(c.tilt);f(c.phase);f(c.rotation);f(c.relief);f(c.temperature);
    f(c.pressure);f(c.silicaKg);f(c.waterKg);f(c.methaneKg);f(c.synchronous);
}
template<class F>void row(Sample& s,F f){
    f(s.seconds);f(s.surfaceK);
    for(auto* a:{&s.mol,&s.incoming,&s.outgoing})for(double& d:*a)f(d);
}
std::vector<fs::path> generations(const fs::path& dir){
    std::vector<fs::path> files;
    if(fs::exists(dir))for(auto& e:fs::directory_iterator(dir)){
        auto name=e.path().filename().u8string();
        if(name.size()==16&&name.starts_with(u8"world-")&&name.ends_with(u8".obs")&&
           name.find_first_not_of(u8"0123456789",6)==12)files.push_back(e.path());
    }
    std::sort(files.rbegin(),files.rend());return files;
}
struct PendingSave {
    fs::path dir,payload;
    ~PendingSave(){
        // Only clean up our own temporary file and its now-empty directory.
        std::error_code ec;
        fs::remove(payload,ec);
        fs::remove(dir,ec);
    }
};
fs::path generationPath(const fs::path& dir,unsigned generation){
    if(generation>999999)throw std::length_error("archive generations exhausted");
    auto digits=std::to_string(generation);
    return dir/("world-"+std::string(6-digits.size(),'0')+digits+".obs");
}
// Return false only if another writer claimed this generation first.
bool publish(const fs::path& tmp,const fs::path& file){
#ifdef _WIN32
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
    verify(h!=INVALID_HANDLE_VALUE);
    bool ok=FlushFileBuffers(h);CloseHandle(h);
    verify(ok);
    if(!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_WRITE_THROUGH)){
        auto error=GetLastError();
        if(error==ERROR_ALREADY_EXISTS||error==ERROR_FILE_EXISTS)return false;
        throw fs::filesystem_error("archive publish",tmp,file,std::error_code(error,std::system_category()));
    }
#else
    int fd=open(tmp.c_str(),O_RDONLY);
    verify(fd>=0);
    int result=fsync(fd);close(fd);verify(result==0);
    std::error_code ec;
    fs::create_hard_link(tmp,file,ec);
    if(ec==std::errc::file_exists)return false;
    if(ec)throw fs::filesystem_error("archive publish",tmp,file,ec);
    fs::remove(tmp);
    fd=open(file.parent_path().c_str(),O_RDONLY|O_DIRECTORY);
    verify(fd>=0);result=fsync(fd);close(fd);verify(result==0);
#endif
    return true;
}
}
std::string Session::encode() const{
    std::ostringstream out;
    auto& w=sim_.state();
    auto c=w.initial;
    out<<std::setprecision(17)<<version<<' '<<paused_<<' '<<rate_<<' ';
    auto write=[&](auto x){out<<x<<' ';};
    fieldsOf(c,write);
    auto opt=[&](auto value){write(bool(value));if(value)write(*value);};
    opt(c.lockedTerrainSeed);opt(c.gravity);opt(c.orbitalPeriod);opt(c.nitrogenKg);
    write(c.locked.size());for(auto& key:c.locked)write(key);
    out<<'\n';
    // Frozen substrate, nitrogen and terrain must match the versioned generator.
    for(size_t i=0;i<w.bed.size();++i)out<<w.bed[i]<<' '<<w.mol[0][i]<<' '<<w.mol[1][i]<<'\n';
    out<<tracks_.size()<<'\n';
    for(auto& [id,track]:tracks_){
        out<<id<<' '<<track.size()<<'\n';
        for(auto s:track){
            // Preserve the W3 whitespace-separated, round-trip double format.
            row(s,[&](double x){
                char buf[64];
                auto [end,error]=std::to_chars(buf,buf+sizeof(buf),x,std::chars_format::general,
                                               std::numeric_limits<double>::max_digits10);
                verify(error==std::errc{});
                out.write(buf,end-buf).put(' ');
            });
            out.put('\n');
        }
    }
    sim_.saveMatter(out);
    verify(out.good());return std::move(out).str();
}
Session Session::decode(std::string body){
    std::istringstream in(std::move(body));
    auto read=[&](auto& x){verify(bool(in>>x));};
    std::string tag;read(tag);verify(tag==version);
    bool paused;unsigned speed;read(paused);read(speed);
    Config c;fieldsOf(c,read);
    auto opt=[&](auto& value){bool has;read(has);if(has)read(value.emplace());};
    opt(c.lockedTerrainSeed);opt(c.gravity);opt(c.orbitalPeriod);opt(c.nitrogenKg);
    size_t n;read(n);verify(n<=fields.size()+1);
    while(n--){std::string key;read(key);verify(c.locked.insert(key).second);}
    Session s(c);s.pause(paused);s.speed(speed);
    auto& w=s.sim_.state();
    // Read the bulk numeric block in-place. Keep the versioned W2 parser
    // and the configuration stream intact, including their validation.
    const auto text=in.view();
    auto offset=in.tellg();
    verify(offset>=0&&static_cast<size_t>(offset)<text.size());
    const char* cursor=text.data()+static_cast<size_t>(offset);
    const char* end=text.data()+text.size();
    auto space=[](char c){return c==' '||(c>='\t'&&c<='\r');};
    auto number=[&](auto& value){
        while(cursor<end&&space(*cursor))++cursor;
        auto parsed=std::from_chars(cursor,end,value);
        verify(parsed.ec==std::errc{}&&parsed.ptr<end&&space(*parsed.ptr));
        cursor=parsed.ptr;
    };
    for(size_t i=0;i<w.bed.size();++i){
        double a,b,d;number(a);number(b);number(d);
        verify(a==w.bed[i]&&b==w.mol[0][i]&&d==w.mol[1][i]);
    }
    number(n);verify(n<=w.bed.size());
    while(n--){
        RegionId id;size_t length;number(id);number(length);
        verify(id<w.bed.size()&&!s.tracks_.contains(id)&&length&&length<=maxSamples-s.count_);
        auto& track=s.tracks_[id];track.resize(length);s.count_+=length;
        double prev=-dt;
        for(auto& point:track){
            row(point,[&](double& d){number(d);verify(d>=0&&std::isfinite(d));});
            verify(point.seconds==prev+dt||(&point==track.data()&&std::fmod(point.seconds,dt)==0));
            prev=point.seconds;
        }
    }
    in.seekg(cursor-text.data());
    in>>std::ws;verify(in.good());s.sim_.restoreMatter(in);
    verify(std::fmod(s.sim_.state().time,dt)==0);
    for(auto& [id,track]:s.tracks_){
        auto last=s.sample(id,nullptr);
        verify(last.seconds==track.back().seconds&&last.mol==track.back().mol&&last.surfaceK==track.back().surfaceK);
    }
    return s;
}
Session Session::load(const fs::path& file){
    const auto bytes=fs::file_size(file);
    verify(bytes<256ULL*1024*1024);
    std::ifstream in(file,std::ios::binary);
    // A sharing violation, short read or changing file is not evidence of corruption.
    if(!in)throw std::ios_base::failure("cannot open archive");
    std::string body(static_cast<size_t>(bytes),'\0');
    if(!in.read(body.data(),static_cast<std::streamsize>(body.size()))||
       in.peek()!=std::char_traits<char>::eof()||!in.eof()||in.bad())
        throw std::ios_base::failure("cannot read stable archive");
    auto split=body.find('\n');
    if(split==std::string::npos||split+1==body.size())throw DamagedArchive{};
    uint64_t expected;
    auto result=std::from_chars(body.data(),body.data()+split,expected);
    if(result.ec!=std::errc{}||result.ptr!=body.data()+split||
       checksum(std::string_view(body).substr(split+1))!=expected)throw DamagedArchive{};
    // A valid checksum with unfamiliar rules may belong to a newer application.
    body.erase(0,split+1);
    return decode(std::move(body));
}
fs::path Session::save(const fs::path& dir) const{
    fs::create_directories(dir);
    auto files=generations(dir);
    unsigned next=files.empty()?1:std::stoul(files[0].stem().string().substr(6))+1;
    auto file=generationPath(dir,next);
    // Unique workspace per writer. A killed writer leaves only an ignored .part directory.
    auto tmp=file;
    for(unsigned i=0;;++i){
        tmp=file;tmp+="."+std::to_string(i)+".part";
        if(fs::create_directory(tmp))break;
    }
    PendingSave pending{tmp,tmp/"payload"};
    const auto& stage=pending.payload;
    {
        auto body=encode();
        std::ofstream out(stage,std::ios::binary);out.exceptions(std::ios::badbit|std::ios::failbit);
        out<<checksum(body)<<'\n'<<body;out.close();
    } // Release the encoded copy before validating the staged file.
    (void)load(stage);
    while(!publish(stage,file))file=generationPath(dir,++next);
    return file;
}
Session Session::latest(const fs::path& dir,bool& fallback){
    fallback=false;
    bool skipped=false;
    for(auto& file:generations(dir)){
        try{
            auto candidate=load(file);
            fallback=skipped;
            return candidate;
        }catch(const DamagedArchive&){skipped=true;}
    }
    throw std::runtime_error("no valid archive");
}
}
