#include "environment.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace planet;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void reject(F f){
    try{f();}catch(const std::logic_error&){return;}
    throw std::runtime_error("accepted invalid input");
}
ThermalModel model(){
    ThermalModel m;m.matter=true;return m;
}
void phase(){
    auto& w=fluid(Species::water,1e5);
    auto& m=fluid(Species::methane,1e5);
    for(auto f:{w,m}){
        double h=(100+2*f.cpLiquid)*f.boil;
        auto p=resolve(f,100,2,h+f.vaporization);
        check(std::abs(p.vapour-1)<1e-12&&p.kelvin==f.boil,"boiling");
        auto gas=resolve(f,100,2,h+2*f.vaporization+100);
        check(gas.vapour==2&&gas.kelvin>f.boil,"gas");
        check(resolve(f,100,2,h-100).vapour==0,"condensed");
        check(resolve(f,100,0,30000).liquid==0,"empty");
        std::cout<<"boil_K="<<p.kelvin<<" latent_J_mol="<<f.vaporization<<" vapour_mol="<<p.vapour<<"\n";
    }
    auto ice=resolve(w,100,2,(100+2*w.cpLiquid)*w.melt-w.fusion);
    check(std::abs(ice.solid-1)<1e-12&&ice.kelvin==w.melt,"fusion");
    reject([&]{resolve(m,100,1,92*(100+m.cpLiquid));});
    reject([&]{resolve(w,100,-1,1);});
    auto unknown=w;unknown.fusion=0;
    reject([&]{resolve(unknown,100,1,30000);});
    reject([]{fluid(Species::water,0);});
    reject([]{fluid(Species::nitrogen,1e5);});
}
void transfer(){
    for(auto name:{"dry","wet","methane"}){
        auto c=preset(name);c.n=8;
        auto m=model();m.radiation=false;
        Environment sim(c,m);
        auto old=sim.state();
        sim.step(600);
        if(c.pressure){
            unsigned slot=c.waterKg?2:3;
            auto expected=old.mol[slot];
            long double cross=0;
            for(auto e:old.mesh.edges){
                double q=600*m.diffusivity*e.length/e.distance*
                   (old.mol[slot][e.a]/old.mesh.regions[e.a].area-old.mol[slot][e.b]/old.mesh.regions[e.b].area);
                expected[e.a]-=q;expected[e.b]+=q;
                if(e.a/64!=e.b/64)cross+=std::abs(q);
            }
            check(cross>0,"nonzero seam demand");
            for(size_t i=0;i<expected.size();++i)
                check(std::abs(expected[i]-sim.state().mol[slot][i])<=1e-12*expected[i],"one-step flux");
        }
        for(int k=1;k<24;k++)sim.step(600);
        auto& s=sim.state();
        auto& b=sim.ledger();
        long double change=0,scale=0;
        bool seam=false;
        for(auto e:s.mesh.edges)if(e.a/64!=e.b/64&&old.depth(e.a)!=old.depth(e.b)
            &&s.depth(e.a)!=old.depth(e.a))seam=true;
        for(RegionId i=0;i<s.bed.size();++i){
            auto p=sim.phase(i);
            check(p.liquid>=0&&p.solid>=0&&p.vapour>=0,"overdraw");
            check(std::abs(p.kelvin-c.temperature)<1e-8,"carried sensible heat");
            change+=s.surfaceJ[i]-old.surfaceJ[i];
            scale+=old.surfaceJ[i];
            if(!s.airJ.empty())change+=s.airJ[i]-old.airJ[i];
        }
        for(size_t k=0;k<5;++k)
            check(std::abs(s.elements()[k]-old.elements()[k])<=1e-12*old.elements()[k],"atoms");
        check(std::abs(change)<scale*1e-12&&b.absorbed==0&&b.outgoing==0,"closed");
        if(c.pressure)check(seam&&b.movedMol>0&&b.carriedJ>0,"transfer");
        else check(b.movedMol==0&&b.carriedJ==0&&s.airJ.empty()&&s.mol==old.mol,"dry");
        std::cout<<name<<" moved_mol="<<b.movedMol<<" closed_dE_over_surface="<<change/scale<<"\n";
    }
}
void cycle(){
    auto base=preset("wet");base.n=1;base.relief=0;base.silicaKg=1e15;base.waterKg=1e14;
    auto control=model();control.diffusivity=0;
    Environment unchanged(base,control);
    for(int i=0;i<3000;i++)unchanged.step(1);
    std::cout<<"control night K="<<unchanged.read(1).surfaceK<<"\n";
    check(unchanged.phase(1).solid==0,"control");
    auto hot=base;hot.luminosity*=3;
    Environment boil(hot,control);
    for(int i=0;i<300&&boil.phase(0).vapour==0;++i)boil.step(1);
    check(boil.phase(0).vapour>0&&boil.phase(0).liquid>0,"water vapour");
    std::cout<<"heated water t="<<boil.state().time<<" K="<<boil.read(0).surfaceK<<"\n";
    for(auto name:{"wet","methane"}){
        auto c=preset(name);c.n=1;c.relief=0;c.silicaKg=1e15;
        if(c.waterKg)c.waterKg=1e14;else c.methaneKg=1e14;
        auto m=model();m.diffusivity=0;
        if(c.methaneKg)c.luminosity*=100;
        else m.sensible=0; // isolate radiative cooling from atmospheric reheating
        Environment sim(c,m);
        bool observed=false;
        for(int j=0;j<3000&&!observed;++j){
            sim.step(1);
            for(RegionId i=0;i<6;++i){
                auto p=sim.phase(i);
                if((c.waterKg?p.solid:p.vapour)>0){
                    observed=true;
                    check(p.liquid>0&&sim.state().depth(i)>0,"plateau");
                    std::cout<<name<<" t="<<sim.state().time<<" K="<<p.kelvin<<" solid="<<p.solid<<" vapour="<<p.vapour<<"\n";
                    break;
                }
            }
        }
        check(observed,"radiation did not trigger phase");
        std::stringstream file;sim.saveMatter(file);
        Environment copy(c,m);copy.restoreMatter(file);
        check(copy.state()==sim.state()&&copy.ledger()==sim.ledger(),"plateau restart");
        auto before=sim.state();auto book=sim.ledger();
        check(std::abs(book.residual)<1e-10*(book.absorbed+book.outgoing),"phase ledger");
        reject([&]{sim.step(86400);});
        check(sim.state()==before&&sim.ledger()==book,"phase rollback");
    }
}
void convergence(){
    auto c=preset("wet");c.n=8;
    auto run=[&](int dt){
        Environment s(c,model());
        for(int t=0;t<14400;t+=dt)s.step(dt);
        return s;
    };
    auto ref=run(75);
    double prev=1;
    for(int dt:{600,300,150}){
        auto s=run(dt);
        double err=0;
        for(size_t i=0;i<s.state().bed.size();++i)
            err+=std::abs(s.state().mol[2][i]-ref.state().mol[2][i]);
        err/=ref.state().totals()[2];
        std::cout<<"dt="<<dt<<" relative_L1_vs_75s="<<err<<"\n";
        check(err>0&&err<prev,"transport refinement");
        prev=err;
    }
}
void restore(){
    for(auto name:{"dry","wet","methane","ocean"})for(bool custom:{false,true}){
        auto c=preset(name);c.n=8;
        if(custom){
            c.seed=712;lock(c,"terrain");edit(c,"relief",1234.5);lock(c,"relief");c=reroll(c,983);
        }
        Environment a(c,model()),b(c,model());
        a.speed(3);a.tick(600);
        std::stringstream file;a.saveMatter(file);
        b.restoreMatter(file);
        check(a.state()==b.state()&&a.ledger()==b.ledger(),"exact restore");
        std::ostringstream saved;b.saveMatter(saved);
        check(saved.str()==file.str(),"W2 byte round trip");
        auto wrong=c;wrong.seed++;
        Environment other(wrong,model());
        std::istringstream mismatch(file.str());
        reject([&]{other.restoreMatter(mismatch);});
        a.tick(600);b.tick(600);
        check(a.state()==b.state()&&a.ledger()==b.ledger(),"restart");
        for(RegionId i=0;i<a.state().bed.size();++i)
            check(a.phase(i)==b.phase(i)&&a.column(i)==b.column(i),"cache");
        auto text=file.str();
        auto start=text.find('\n',text.find('\n')+1)+1;
        auto firstEnd=text.find_first_of(" \n",start);
        for(auto bad:{text.substr(0,200),"X"+text,text+"extra",text.substr(0,text.size()-5),
                      text.substr(0,firstEnd)+"x"+text.substr(firstEnd),
                      text.substr(0,start)+"nan"+text.substr(firstEnd),
                      text.substr(0,start)+"1e9999"+text.substr(firstEnd),
                      text.substr(0,text.size()-1)+" extra"}){
            Environment d(c,model());auto initial=d.state();
            std::stringstream input(bad);
            reject([&]{d.restoreMatter(input);});
            check(d.state()==initial,"restore rollback");
        }
    }
}
void reaction(){
    for(auto t:{3100.,3200.}){
        Oxygen a{.1,.9,t};auto b=a.equilibrium(101325);
        double x=b.atoms/(b.atoms+b.molecules);
        std::cout<<"HP "<<t<<" K="<<b.kelvin<<" yO="<<x<<" dH_J="<<b.enthalpy()-a.enthalpy()<<"\n";
        check(std::abs(b.atoms+2*b.molecules-1.9)<1e-14&&std::abs(b.enthalpy()-a.enthalpy())<1e-8,"reaction balance");
        check(std::abs(b.kelvin-(t==3100?3014.46678:3041.90313))<1&&
              std::abs(x-(t==3100?.11201415:.12215227))<.0003,"Cantera HP");
    }
    check(Oxygen{0,0,3000}.equilibrium(101325).atoms==0,"empty oxygen");
    check(Oxygen{.2,.8,3000}.equilibrium(101325).molecules>.8,"reverse");
    reject([]{Oxygen{-1,1,3100}.equilibrium(101325);});
    reject([]{Oxygen{1,0,3100}.equilibrium(101325);});
    reject([]{Oxygen{1,0,100}.equilibrium(101325);});
}
int main(int argc,char** argv)try{
    check(argc==2,"name");
    std::cout<<std::setprecision(14);
    std::string n=argv[1];
    if(n=="phase")phase();
    else if(n=="transport")transfer();
    else if(n=="cycle")cycle();
    else if(n=="restore")restore();
    else if(n=="reaction")reaction();
    else if(n=="refinement")convergence();
    else check(false,"unknown");
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
