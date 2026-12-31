#include "observer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
using namespace planet;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void capacity(){
    Config c=preset("wet");c.n=64;
    Session s(c);
    for(RegionId i=0;i<s.engine().state().bed.size();++i)s.mark(i);
    s.speed(8);s.pause(false);s.tick();
    {
        auto state=s.engine().state();auto ledger=s.engine().ledger();auto tracks=s.tracks();
        require(s.hasHistorySpace(1)&&!s.hasHistorySpace(2),"one remaining");
        s.pause(true);s.tick();s.pause(false);
        for(unsigned rate:{8,4,2}){
            s.speed(rate);
            bool rejected=false;
            try{s.tick();}catch(const std::length_error&){rejected=true;}
            require(rejected&&s.count()==221184&&s.engine().state()==state&&s.engine().ledger()==ledger&&
                    s.tracks()==tracks,"partial tick");
        }
    }
    s.speed(1);s.tick();
    require(!s.hasHistorySpace(1),"full");
    auto state=s.engine().state();auto ledger=s.engine().ledger();
    bool refused=false;
    try{s.step();}catch(const std::length_error&){refused=true;}
    require(refused&&s.count()==245760&&s.engine().state()==state&&s.engine().ledger()==ledger,"capacity");
    for(auto& [id,history]:s.tracks())require(history.size()==10&&history.back().seconds==5400,"history changed");
    size_t reserved=0;
    for(auto& [id,history]:s.tracks())reserved+=history.capacity();
    std::cout<<"simultaneous marks: reserved_slots="<<reserved<<'\n';
    // Mixed start times must not truncate old histories or change the last legal step.
    Session staggered(c);
    for(RegionId id=0;id<8192;++id)staggered.mark(id);
    for(int j=0;j<5;++j)staggered.step();
    for(RegionId id=8192;id<24576;++id)staggered.mark(id);
    for(int j=0;j<7;++j)staggered.step();
    require(staggered.count()==237568&&!staggered.hasHistorySpace(1),"staggered capacity");
    for(auto& [id,history]:staggered.tracks()){
        require(history.size()==(id<8192?13:8)&&history.front().seconds==(id<8192?0:3000)&&
                history.back().seconds==7200,"mixed history lost");
    }
    auto time=staggered.engine().state().time;
    try{staggered.step();throw std::runtime_error("staggered overflow");}
    catch(const std::length_error&){}
    require(staggered.engine().state().time==time&&staggered.count()==237568,"staggered advance");
    std::cout<<"capacity: 24576 tracks, 245760 samples, step 10 refused without changing state or ledger\n";
}
void memoryProfile(size_t marks){
    auto c=preset("ocean");c.n=64;
    Session session(c);
    for(RegionId i=0;i<marks;++i)session.mark(i*512);
    auto initial=session.engine().state().elements();
    std::cout<<"marks,day,samples,sample_bytes,reserved_bytes,working_set,private_bytes,peak_working_set,day_ms,relative_elements,relative_energy\n";
    for(size_t day=0;day<=30;++day){
        auto start=Clock::now();
        if(day)for(int i=0;i<144;++i)session.step();
        auto ms=elapsed(start);
        auto& world=session.engine().state();
        auto& ledger=session.engine().ledger();
        auto elements=world.elements();
        double drift=0;
        for(size_t i=0;i<initial.size();++i){
            require(std::isfinite(elements[i]),"invalid element count");
            drift=std::max(drift,std::abs(elements[i]-initial[i])/std::max(1.,std::abs(initial[i])));
        }
        auto relative=day?std::abs(ledger.residual)/(ledger.absorbed+ledger.outgoing):0.L;
        require(drift<1e-10&&relative<1e-10L,"conservation");
        size_t reserved=0;
        require(session.count()==marks*(1+144*day)&&session.tracks().size()==marks,"record count");
        for(auto& [id,track]:session.tracks()){
            require(track.size()==1+144*day&&track.back().seconds==world.time&&
                    track.back().surfaceK==session.engine().read(id).surfaceK,"sample");
            reserved+=track.capacity()*sizeof(Sample);
        }
        std::cout<<std::setprecision(12)<<marks<<','<<day<<','<<session.count()<<','
                 <<session.count()*sizeof(Sample)<<','<<reserved<<',';
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS_EX pm{};
        require(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm)),
                "memory query");
        std::cout<<pm.WorkingSetSize<<','<<pm.PrivateUsage<<','<<pm.PeakWorkingSetSize;
#else
        std::cout<<",,";
#endif
        std::cout<<','<<ms<<','<<drift<<','<<relative<<std::endl;
    }
}
int main(int argc,char** argv)try{
    if(argc==3&&std::string_view(argv[1])=="--memory"){
        std::string_view n=argv[2];
        require(n=="0"||n=="3"||n=="48","expected 0, 3 or 48 tracks");
        memoryProfile(n=="0"?0:n=="3"?3:48);return 0;
    }
    if(argc==1){capacity();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--generations"){
        auto root=fs::temp_directory_path()/("observer-generations-"+std::to_string(Clock::now().time_since_epoch().count()));
        require(fs::create_directory(root),"test root");
        std::cout<<"marks,generation,samples,bytes,cumulative_bytes,save_ms,latest_ms\n";
        for(int marks:{0,1,96}){
            auto cfg=preset("wet");cfg.n=32;
            auto dir=root/std::to_string(marks);
            Session world(cfg);
            for(int i=0;i<marks;++i)world.mark(i);
            std::vector<fs::path> paths;
            uintmax_t total=0;
            for(int generation=1;generation<=12;++generation){
                for(int step=0;step<12;++step)world.step();
                auto start=Clock::now();
                auto p=world.save(dir);double save=elapsed(start);
                paths.push_back(p);total+=fs::file_size(p);
                bool fallback=false;start=Clock::now();auto latest=Session::latest(dir,fallback);
                double read=elapsed(start);
                require(!fallback&&latest.engine().state()==world.engine().state()&&latest.engine().ledger()==world.engine().ledger()&&
                    latest.tracks()==world.tracks(),"latest mismatch");
                std::cout<<marks<<','<<generation<<','<<world.count()<<','<<fs::file_size(p)<<','<<total<<','<<save<<','<<read<<std::endl;
            }
            auto expected=Session::load(paths.at(8));
            for(size_t i=9;i<12;++i)fs::resize_file(paths[i],10);
            auto incomplete=dir/"world-000013.obs.0.part";require(fs::create_directory(incomplete),"staging");
            bool fallback=false;auto recovered=Session::latest(dir,fallback);
            require(fallback&&expected.engine().state()==recovered.engine().state()&&
                expected.engine().ledger()==recovered.engine().ledger()&&expected.tracks()==recovered.tracks(),"fallback mismatch");
            recovered.step();expected.step();
            require(expected.engine().state()==recovered.engine().state()&&expected.engine().ledger()==recovered.engine().ledger()&&
                expected.tracks()==recovered.tracks(),"fallback resume");
            auto next=recovered.save(dir);
            require(next.filename()=="world-000013.obs"&&fs::exists(incomplete),"generation or staging changed");
            for(size_t i=9;i<12;++i)require(fs::file_size(paths[i])==10,"damaged file modified");
            auto loaded=Session::latest(dir,fallback);
            require(!fallback&&loaded.engine().state()==expected.engine().state(),"post-recovery save");
            for(auto& p:paths)fs::remove(p);
            fs::remove(next);fs::remove(incomplete);fs::remove(dir);
        }
        fs::remove(root);return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="--w3-preview"){
        auto old=Session::load(argv[2]);
        require(old.count()==4&&old.tracks().size()==1&&old.engine().state().time==1800,"unexpected fixture");
        Session control(preset("wet"));
        control.mark(old.tracks().begin()->first);
        control.speed(2);
        for(int i=0;i<3;++i)control.step();
        for(int step=3;step<=15;++step){
            require(old.engine().state()==control.engine().state()&&old.engine().ledger()==control.engine().ledger()&&
                    old.tracks()==control.tracks()&&old.rate()==control.rate()&&old.paused()==control.paused(),"legacy comparison");
            if(step<15){control.step();old.step();}
        }
        std::cout<<"W3 preview: scheduler, state, ledger and history exact at t=1800 and 12 further steps\n";
        return 0;
    }
    bool extended=argc==2&&std::string_view(argv[1])=="--extended";
    require(extended||(argc==2&&std::string_view(argv[1])=="--week"),
            "usage: observer_soak [--week|--extended|--memory 0/3/48|--generations|--w3-preview file]");
    auto root=fs::temp_directory_path()/("observer-soak-"+std::to_string(Clock::now().time_since_epoch().count()));
    require(fs::create_directory(root),"temp");
    std::cout<<std::setprecision(12)<<"preset,day,steps,substeps,step_ms,save_ms,load_ms,bytes,samples,max_relative_elements,residual_J,relative_residual,working_set_bytes,private_bytes\n";
    bool ok=true;
    for(auto name:{"dry","wet","methane","ocean"}){
        auto cfg=preset(name);cfg.n=64;
        Session a(cfg);
        for(RegionId i:{0u,1024u,15000u})a.mark(i);
        auto initial=a.engine().state().elements();
        auto days=extended&&std::string_view(name)=="ocean"?30:7;
        try{
            for(int day=1;day<=days;++day){
                auto start=Clock::now();
                for(int i=0;i<144;++i)a.step();
                auto steps=elapsed(start);
                auto& world=a.engine().state();
                auto sums=world.elements();
                double drift=0;
                for(size_t i=0;i<sums.size();++i){
                    require(std::isfinite(sums[i]),"nonfinite");
                    drift=std::max(drift,std::abs(sums[i]-initial[i])/std::max(1.,std::abs(initial[i])));
                }
                require(drift<1e-10,"elements");
                for(auto& species:world.mol)for(auto n:species)require(std::isfinite(n)&&n>=0,"negative inventory");
                start=Clock::now();auto path=a.save(root/name);auto save=elapsed(start);
                start=Clock::now();auto b=Session::load(path);auto load=elapsed(start);
                auto& ledger=a.engine().ledger();
                auto relative=std::abs(ledger.residual)/(ledger.absorbed+ledger.outgoing);
                require(std::isfinite(relative)&&relative<1e-10L,"energy residual");
                require(world==b.engine().state()&&ledger==b.engine().ledger()&&a.tracks()==b.tracks(),"restore");
                std::cout<<name<<','<<day<<','<<144*day<<','<<ledger.substeps<<','<<steps<<','<<save<<','<<load<<','
                    <<fs::file_size(path)<<','<<a.count()<<','<<drift<<','<<ledger.residual<<','<<relative;
#ifdef _WIN32
                // Sample the same phase each day: original plus restored session, before resume copies.
                PROCESS_MEMORY_COUNTERS_EX pm{};
                require(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm)),
                        "process memory");
                std::cout<<','<<pm.WorkingSetSize<<','<<pm.PrivateUsage<<std::endl;
#else
                std::cout<<",,"<<std::endl;
#endif
                auto copy=a;copy.step();b.step();
                require(copy.engine().state()==b.engine().state()&&copy.engine().ledger()==b.engine().ledger()&&copy.tracks()==b.tracks(),"resume");
                fs::remove(path);
            }
        }catch(const std::exception& e){
            ok=false;std::cerr<<name<<" last_seconds="<<a.engine().state().time<<" error="<<e.what()<<std::endl;
        }
        std::error_code ec;fs::remove(root/name,ec);
    }
    std::error_code ec;fs::remove(root,ec);return ok?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 2;}
