#include "globe.hpp"
#include <chrono>
#include <future>
#include <latch>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace planet;
namespace fs=std::filesystem;
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
void view(){
    for(auto name:{"dry","wet","methane","ocean"}){
        auto c=preset(name);c.n=12;
        Session a(c),b(c);
        auto first=a.snapshot();
        for(RegionId i=0;i<first->cells.size();++i)check(locate(first->cells[i].normal,c.n)==i,"projection");
        a.mark(1);a.pause(false);a.speed(2);
        for(int j=0;j<9;++j){
            auto frame=a.snapshot();
            Camera camera{j*.5,.2,1+.1*j};
            auto g=render(*frame,camera,Layer(j),301,251,1);
            check(g.pick(150,125)==locate(camera.project(0,0,1),c.n),"pick");
            check(g.pick(-1,1)==Globe::space,"outside");
            check(frame->cells[1].light.surfaceK==a.engine().read(1).surfaceK,"temperature");
            a.tick();b.step();b.step();
        }
        check(a.engine().state()==b.engine().state()&&a.engine().ledger()==b.engine().ledger(),"view changed physics");
        check(first->seconds==0&&first->cells[0].light.surfaceK==c.temperature,"snapshot changed");
        a.pause(true);a.tick();check(a.engine().state()==b.engine().state(),"pause");
        std::cout<<name<<" 9 layers 18 steps exact\n";
    }
}
void history(){
    auto c=preset("wet");c.n=4;Session s(c);
    s.step();
    for(RegionId i=0;i<s.engine().state().bed.size();++i)s.mark(i);
    s.mark(0);s.step();
    long double in=0,out=0;
    for(auto& [id,h]:s.tracks()){
        check(h.size()==2&&h[0].seconds==600&&h[1].seconds==1200,"late mark");
        auto& r=h[1];
        double a=std::accumulate(r.incoming.begin(),r.incoming.end(),0.);
        double b=std::accumulate(r.outgoing.begin(),r.outgoing.end(),0.);
        check(std::abs(r.mol[2]-h[0].mol[2]-a+b)<1e-12*std::max(1.,r.mol[2]+b),"local flow");
        in+=a;out+=b;
    }
    check(in>0&&std::abs(in-out)<1e-12*in,"global flow");
    std::cout<<"marked="<<s.tracks().size()<<" in="<<in<<" out="<<out<<" mol\n";
}
void writers(const fs::path& root,bool lastSlot){
    check(fs::create_directory(root),"writer dir");
    Config cfg=preset("wet");cfg.n=32;
    Session older(cfg);older.mark(7);older.step();
    auto newer=older;newer.step();
    auto original=older.save(root);
    if(lastSlot){
        fs::rename(original,root/"world-999998.obs");
        original=root/"world-999998.obs";
    }
    auto stale=root/(lastSlot?"world-999999.obs.0.part":"world-000002.obs.0.part");
    check(fs::create_directory(stale),"stale dir");
    std::ofstream(stale/"payload")<<"untouched";
    std::latch ready(2);
    auto save=[&](const Session& s){
        ready.arrive_and_wait();
        try{return s.save(root);}
        catch(const std::length_error&){return fs::path{};}
    };
    auto worker=std::async(std::launch::async,save,std::cref(older));
    auto b=save(newer);auto a=worker.get();
    check(a!=b&&(lastSlot?(a.empty()!=b.empty()):(!a.empty()&&!b.empty())),"writer result");
    auto matches=[](const fs::path& file,const Session& expected){
        auto loaded=Session::load(file);
        return loaded.engine().state()==expected.engine().state()&&loaded.engine().ledger()==expected.engine().ledger()&&
               loaded.tracks()==expected.tracks();
    };
    check(matches(original,older),"old generation changed");
    if(!a.empty())check(matches(a,older),"first writer");
    if(!b.empty())check(matches(b,newer),"second writer");
    std::string value;std::ifstream(stale/"payload")>>value;
    check(value=="untouched","stale payload changed");
    for(auto& entry:fs::directory_iterator(root))
        check(entry.path()==original||entry.path()==a||entry.path()==b||entry.path()==stale,"staging leak");
    std::cout<<"concurrent publication last_slot="<<lastSlot<<" exact restore, original and stale preserved\n";
}
void archive(){
    auto dir=fs::temp_directory_path()/("observer-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(dir),"temp dir");
    writers(dir/"race",false);
    writers(dir/"last",true);
    for(auto name:{"dry","wet","methane","ocean"}){
        auto c=preset(name);c.n=8;lock(c,"terrain");lock(c,"mass");c.seed+=20;
        c.gravity=derive(c).gravity;
        Session a(c);a.speed(4);a.pause(false);a.tick();a.mark(7);a.tick();
        auto slot=dir/name;
        auto file=a.save(slot);
        Session b=Session::load(file);
        check(b.rate()==4&&!b.paused(),"scheduler");
        a.tick();b.tick();
        check(a.engine().state()==b.engine().state()&&a.engine().ledger()==b.engine().ledger()&&
            a.tracks()==b.tracks(),"resume");
        auto second=b.save(slot);bool fallback;
        std::ofstream(slot/"world-000003.obs.part")<<"interrupted";
        check(Session::latest(slot,fallback).engine().state()==b.engine().state()&&!fallback,"staging");
        std::fstream bad(second,std::ios::binary|std::ios::out|std::ios::in);
        bad.seekp(40);bad.put('!');bad.close();
        auto prior=Session::latest(slot,fallback);
        check(fallback&&prior.engine().state().time==4800,"corruption fallback");
        fs::resize_file(second,32);
        check(Session::latest(slot,fallback).tracks()==prior.tracks()&&fallback,"truncation");
        std::cout<<name<<" resume, partial, corruption, truncation OK\n";
    }
    fs::remove_all(dir);
}
void initial(const fs::path& slot){
    // Only consume the CLI-generated test fixture in the CTest working directory.
    auto c=preset("wet");c.n=16;c.seed=712;lock(c,"terrain");edit(c,"relief",1234.5);
    lock(c,"relief");c=reroll(c,983);
    Session expected(c);
    bool fallback=false;
    auto loaded=Session::latest(slot,fallback);
    check(!fallback&&loaded.paused()&&loaded.rate()==1&&!loaded.count()&&loaded.engine().state()==expected.engine().state(),
          "CLI custom initial state");
    for(int i=0;i<12;++i){loaded.step();expected.step();}
    check(loaded.engine().state()==expected.engine().state()&&loaded.engine().ledger()==expected.engine().ledger(),
          "CLI custom continuation");
}
int main(int argc,char** argv)try{
    if(argc==3&&std::string_view(argv[1])=="initial"){initial(argv[2]);return 0;}
    check(argc==2,"case");std::string n=argv[1];
    if(n=="view")view();else if(n=="archive")archive();else if(n=="history")history();else check(false,"case");
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
