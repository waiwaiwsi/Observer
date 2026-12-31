#include "world.hpp"
#include <algorithm>
#include <limits>
#include <iomanip>
#include <cmath>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>
#include <string>
using namespace planet;
void check(bool pass,const char* msg){if(!pass)throw std::runtime_error(msg);}
void meshTest() {
    constexpr double r=6371000;
    for(int n:{1,2,7,32,64,128}) {
        auto m=sphere(n,r);
        check(m.regions.size()==size_t(6*n*n)&&m.edges.size()==size_t(12*n*n),"counts");
        std::vector<int> uses(m.edges.size());
        std::set<std::pair<int,int>> seams;
        int crossings=0;
        long double area=0;
        auto face=[&](int i){return i/(n*n);};
        for(RegionId i=0;i<m.regions.size();i++) {
            auto& cell=m.regions[i];
            check(m.id(face(i),i%n,(i/n)%n)==i,"region identity");
            auto [x,y,z]=cell.normal;
            check(std::abs(x*x+y*y+z*z-1)<1e-14&&cell.area>0,"normal");
            check(cell.center==Vec{r*x,r*y,r*z},"center");
            area+=cell.area;
            std::set<RegionId> neighbors;
            for(auto k:cell.edges) {
                auto& edge=m.edges.at(k);++uses[k];
                auto j=edge.other(i);
                auto& peer=m.regions.at(j);
                check(edge.other(j)==i&&i!=j&&neighbors.insert(j).second,"reciprocity");
                bool back=false;
                for(auto id:peer.edges)back|=id==k;
                check(back&&edge.length>0&&edge.distance>0,"shared edge");
                auto u=peer.normal;
                double chord=std::hypot(x-u.x,y-u.y,z-u.z);
                check(std::abs(chord-2*std::sin(edge.distance/(2*r)))<1e-12,"center distance");
                if(i<j&&face(i)!=face(j)) {
                    ++crossings;seams.emplace(face(i),face(j));
                    check(face(i)/2!=face(j)/2,"opposite faces");
                }
            }
        }
        for(int count:uses)check(count==2,"edge use");
        check(crossings==12*n&&seams.size()==12,"seam count");
        auto error=std::abs(area/(4*std::numbers::pi*r*r)-1);
        check(error<1e-12,"area");
        check(m==sphere(n,r),"stable mesh");
        std::cout<<"N="<<n<<" regions="<<m.regions.size()<<" edges="<<uses.size()
                 <<" seams="<<crossings<<" relative_area_error="<<double(error)<<"\n";
    }
}
template<class F> void rejects(F f,std::string_view fragment) {
    try {f();}
    catch(const std::invalid_argument& e) {
        check(std::string_view(e.what()).find(fragment)!=std::string_view::npos,"wrong rejection");
        return;
    }
    throw std::runtime_error("invalid input accepted");
}
void configTest() {
    auto c=preset("dry");
    auto d=derive(c);
    check(std::abs(d.gravity-9.82)<.01&&std::abs(d.orbitalPeriod/86400-365.25)<.1,"Earth-scale");
    c.gravity=d.gravity;c.orbitalPeriod=d.orbitalPeriod;c.nitrogenKg=0;
    derive(c);
    auto invalid=[&](std::string_view field,double x,std::string_view why){
        auto b=preset("dry");edit(b,field,x);rejects([&]{derive(b);},why);
    };
    invalid("radius",0,"radius");
    invalid("mass",1,"density");
    invalid("spin",150,"spin");
    invalid("ecc",1,"orbit");
    invalid("axis",1e6,"periapsis");
    invalid("pressure",-1,"pressure");
    invalid("water",-1,"negative");
    invalid("water",1e12,"anchor");
    invalid("luminosity",0,"star");
    invalid("tilt",4,"angles");
    invalid("temperature",1,"temperature");
    c.gravity=12;rejects([&]{derive(c);},"gravity");c.gravity.reset();
    c.orbitalPeriod=100;rejects([&]{derive(c);},"period");c.orbitalPeriod.reset();
    c.nitrogenKg=1;rejects([&]{derive(c);},"nitrogen");c.nitrogenKg.reset();
    c.spin=-86400;check(derive(c).spinSeconds<0,"retrograde");
    c.ecc=0;c.tilt=0;c.synchronous=true;
    rejects([&]{derive(c);},"synchronous");
    c.spin=d.orbitalPeriod;
    auto sync=reroll(c,45);
    check(sync.spin==derive(sync).orbitalPeriod,"synchronous");
    c=preset("wet");c.methaneKg=1;rejects([&]{derive(c);},"mixed");
    c=preset("methane");c.temperature=293.15;rejects([&]{derive(c);},"anchor");
    c=preset("dry");c.mass=std::numeric_limits<double>::quiet_NaN();
    rejects([&]{derive(c);},"nonfinite");
    c=preset("dry");c.rules=2;rejects([&]{derive(c);},"version");
    c=preset("dry");c.processes=1;rejects([&]{derive(c);},"initialization");
    c=preset("dry");c.n=0;rejects([&]{derive(c);},"N outside");
    c=preset("dry");c.mass=6.417e23;c.radius=3389500;
    check(std::abs(derive(c).gravity-3.73)<.02,"Mars-scale");
    c.mass=4.867e24;c.radius=6051800;
    check(std::abs(derive(c).gravity-8.87)<.02,"Venus-scale");
}
void seedTest() {
    auto c=preset("wet");c.n=16;
    check(generate(c)==generate(c),"same seed");
    auto changed=c;changed.seed++;
    check(generate(changed).bed!=generate(c).bed,"world seed controls terrain");
    auto free=reroll(c,4321);
    edit(c,"axis",1.6e11);
    lock(c,"axis");lock(c,"water");lock(c,"terrain");lock(c,"relief");
    auto fixed=reroll(c,4321);
    check(fixed.axis==c.axis && fixed.waterKg==c.waterKg && fixed.mass!=c.mass,"locks");
    check(fixed.mass==free.mass&&fixed.spin==free.spin,"stream isolation");
    check(generate(fixed).bed==generate(c).bed,"terrain lock");
    rejects([&]{edit(c,"axis",1);},"unlock");
    lock(c,"axis",false);lock(c,"terrain",false);
    auto a=reroll(c,4321);
    check(a.axis!=c.axis&&generate(a).bed!=generate(c).bed,"unlocked");
    check(generate(a)==generate(reroll(c,4321)),"reroll repeat");
    c.gravity=derive(c).gravity;
    rejects([&]{reroll(c,25);},"gravity");
    check(c.gravity==derive(c).gravity,"rejection did not mutate input");
}
void stockTest() {
    for(auto name:{"dry","wet","ocean","methane"}) {
        auto c=preset(name);
        auto s=generate(c);
        auto n=s.totals();auto atoms=s.elements();
        check(s.time==0 && s.bed.size()==24576,"initial state");
        Amounts kg{c.silicaKg,c.pressure*s.body.area/s.body.gravity,c.waterKg,c.methaneKg};
        double worst=0;
        for(size_t k=0;k<4;++k) {
            for(double x:s.mol[k])check(std::isfinite(x)&&x>=0,"invalid stock");
            double delta=std::abs(n[k]*catalog[k].kgPerMol-kg[k]);
            if(kg[k]==0)check(n[k]==0,"invented inventory");
            else worst=std::max(worst,delta/kg[k]);
        }
        check(worst<1e-11,"mass conservation");
        check(atoms==std::array{2*n[2]+4*n[3],n[3],2*n[1],2*n[0]+n[2],n[0]},"element ledger");
        auto fraction=s.coverage();
        if(c.seed==101)check(!s.initialLevel && fraction==0 && n[1]==0,"vacuum");
        else if(c.seed==303)check(fraction==1,"global coverage");
        else check(fraction>0&&fraction<1,"partial coverage");
        long double volume=0;
        for(RegionId i=0;i<s.bed.size();++i) {
            double depth=s.depth(i);
            check(std::abs(s.bed[i])<=c.relief,"bounded terrain");
            if(depth>0)check(std::abs(s.bed[i]+depth-s.initialLevel.value())<1e-8,"pool level");
            else if(s.initialLevel)check(s.bed[i]>=*s.initialLevel-1e-8,"dry cell");
            volume+=depth*s.mesh.regions[i].area;
        }
        double expected=c.waterKg/998.21+c.methaneKg/438.94;
        check(std::abs(volume-expected)<=1e-11*expected,"species-specific volume");
        std::cout<<std::setprecision(12)<<name<<" seed="<<c.seed<<" wet_area="<<fraction
                 <<" max_mass_error="<<worst<<" volume_m3="<<double(volume)<<"\n";
    }
    auto c=preset("dry");c.silicaKg=0;c.n=2;
    check(generate(c).totals()==Amounts{},"all inventories zero");
    c.pressure=1e5;
    check(generate(c).coverage()==0,"gas only");
    c.waterKg=1e19;c.relief=0;
    check(generate(c).coverage()==1,"flat surface");
}
int main(int argc,char** argv) try {
    check(argc==2,"test name");
    std::string name=argv[1];
    if(name=="mesh")meshTest();
    else if(name=="config")configTest();
    else if(name=="seed")seedTest();
    else if(name=="stock")stockTest();
    else throw std::runtime_error("unknown test");
} catch(const std::exception& ex) {std::cerr<<ex.what()<<"\n";return 1;}
