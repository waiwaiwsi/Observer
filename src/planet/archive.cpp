#include "observer.hpp"
#include <algorithm>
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
void verify(bool ok){if(!ok)throw std::runtime_error("invalid W3 archive or unsupported version");}
constexpr auto version="OBSERVER-3.1/W2-v1/mesh1/dt600/no-rng/no-events";
uint64_t checksum(const std::string& data){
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
void publish(const fs::path& tmp,const fs::path& file){
#ifdef _WIN32
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
    verify(h!=INVALID_HANDLE_VALUE);
    bool ok=FlushFileBuffers(h);CloseHandle(h);
    verify(ok&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_WRITE_THROUGH));
#else
    int fd=open(tmp.c_str(),O_RDONLY);
    verify(fd>=0);
    int result=fsync(fd);close(fd);verify(result==0);
    fs::create_hard_link(tmp,file);fs::remove(tmp);
    fd=open(file.parent_path().c_str(),O_RDONLY|O_DIRECTORY);
    verify(fd>=0);result=fsync(fd);close(fd);verify(result==0);
#endif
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
        for(auto s:track){row(s,write);out<<'\n';}
    }
    sim_.saveMatter(out);
    verify(out.good());return out.str();
}
Session Session::decode(const std::string& body){
    std::istringstream in(body);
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
    for(size_t i=0;i<w.bed.size();++i){
        double a,b,d;read(a);read(b);read(d);
        verify(a==w.bed[i]&&b==w.mol[0][i]&&d==w.mol[1][i]);
    }
    read(n);verify(n<=w.bed.size());
    while(n--){
        RegionId id;size_t length;read(id);read(length);
        verify(id<w.bed.size()&&!s.tracks_.contains(id)&&length&&length<=maxSamples-s.count_);
        auto& track=s.tracks_[id];track.resize(length);s.count_+=length;
        double prev=-dt;
        for(auto& point:track){
            row(point,[&](double& d){read(d);verify(d>=0&&std::isfinite(d));});
            verify(point.seconds==prev+dt||(&point==track.data()&&std::fmod(point.seconds,dt)==0));
            prev=point.seconds;
        }
    }
    in>>std::ws;s.sim_.restoreMatter(in);
    verify(std::fmod(s.sim_.state().time,dt)==0);
    for(auto& [id,track]:s.tracks_){
        auto last=s.sample(id,nullptr);
        verify(last.seconds==track.back().seconds&&last.mol==track.back().mol&&last.surfaceK==track.back().surfaceK);
    }
    return s;
}
Session Session::load(const fs::path& file){
    verify(fs::file_size(file)<256ULL*1024*1024);
    std::ifstream in(file,std::ios::binary);
    uint64_t sum;verify(bool(in>>sum)&&in.get()=='\n');
    std::ostringstream data;data<<in.rdbuf();
    auto body=data.str();verify(checksum(body)==sum);
    return decode(body);
}
fs::path Session::save(const fs::path& dir) const{
    fs::create_directories(dir);
    auto files=generations(dir);
    unsigned next=files.empty()?1:std::stoul(files[0].stem().string().substr(6))+1;
    verify(next<=999999);
    std::ostringstream name;name<<"world-"<<std::setw(6)<<std::setfill('0')<<next<<".obs";
    auto file=dir/name.str();
    // Unique workspace per writer. A killed writer leaves only an ignored .part directory.
    auto tmp=file;
    for(unsigned i=0;;++i){
        tmp=file;tmp+="."+std::to_string(i)+".part";
        if(fs::create_directory(tmp))break;
    }
    auto stage=tmp/"payload";
    auto body=encode();
    std::ofstream out(stage,std::ios::binary);out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<checksum(body)<<'\n'<<body;out.close();
    (void)load(stage);
    publish(stage,file);
    std::error_code ec;fs::remove(tmp,ec);
    return file;
}
Session Session::latest(const fs::path& dir,bool& fallback){
    fallback=false;
    for(auto& file:generations(dir)){
        try{return load(file);}
        catch(const std::exception&){fallback=true;}
    }
    throw std::runtime_error("no valid archive");
}
}
