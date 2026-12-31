#include "observer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace planet;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void capacity(){
    Config c=preset("wet");c.n=64;
    Session s(c);
    for(RegionId i=0;i<s.engine().state().bed.size();++i)s.mark(i);
    for(int i=0;i<9;++i)s.step();
    auto state=s.engine().state();auto ledger=s.engine().ledger();
    bool refused=false;
    try{s.step();}catch(const std::length_error&){refused=true;}
    require(refused&&s.count()==245760&&s.engine().state()==state&&s.engine().ledger()==ledger,"capacity");
    for(auto& [id,history]:s.tracks())require(history.size()==10&&history.back().seconds==5400,"history changed");
    std::cout<<"capacity: 24576 tracks, 245760 samples, step 10 refused without changing state or ledger\n";
}
int main(int argc,char** argv)try{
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
    require(argc==2&&std::string_view(argv[1])=="--week","usage: observer_soak [--week]");
    auto root=fs::temp_directory_path()/("observer-soak-"+std::to_string(Clock::now().time_since_epoch().count()));
    require(fs::create_directory(root),"temp");
    std::cout<<std::setprecision(12)<<"preset,day,steps,substeps,step_ms,save_ms,load_ms,bytes,samples,max_relative_elements,residual_J,relative_residual\n";
    bool ok=true;
    for(auto name:{"dry","wet","methane","ocean"}){
        auto cfg=preset(name);cfg.n=64;
        Session a(cfg);
        for(RegionId i:{0u,1024u,15000u})a.mark(i);
        auto initial=a.engine().state().elements();
        auto days=std::string_view(name)=="ocean"?1:7;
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
                    <<fs::file_size(path)<<','<<a.count()<<','<<drift<<','<<ledger.residual<<','<<relative<<std::endl;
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
