#include "globe.hpp"
#include <chrono>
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
void archive(){
    auto dir=fs::temp_directory_path()/("observer-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(dir),"temp dir");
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
int main(int argc,char** argv)try{
    check(argc==2,"case");std::string n=argv[1];
    if(n=="view")view();else if(n=="archive")archive();else if(n=="history")history();else check(false,"case");
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
