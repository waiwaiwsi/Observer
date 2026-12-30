#include "space.hpp"
#include <iostream>
#include <fstream>
#include <map>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
using namespace space;

using enum Species;
std::vector<Material> fixture(size_t n) {
    std::vector<Material> result;
    for(size_t i=0;i<n;++i)
        result.push_back({100+7*i,i%4<2?X:Y,false});
    return result;
}
World chain() {return {{{14,0,0},{15,0,0},{16,0,0},{17,0,0}},{{0,1},{1,2},{2,3}}};}
void geometry() {
    World w{{{15,0,0},{17,0,4}},{}};
    bool rejected=false;
    try {attempt(w,{{0},{3,0,0},.25});} catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"barrier bypass");
    require(w.contacts().empty(),"initial");
    require(attempt(w,proposals(w)[0]) && w.contacts().size()==1,"periodic encounter");
    auto old=w;
    require(!attempt(w,proposals(w)[0]) && !attempt(w,proposals(w)[7]) && w==old,"head on");
    require(attempt(w,proposals(w)[2]) && w.r2(0,1)==2,"graze");
    require(attempt(w,proposals(w)[0]) && w.r2(0,1)==1,"tangent");
    w.p[1]=w.p[0]; w.p[1].y+=16;
    try {w.check();} catch(const std::runtime_error&) {return;}
    throw std::runtime_error("accepted image overlap");
}
void reversibility() {
    int states=0,edges=0;
    for(int x=0;x<4;x++) for(int y=0;y<4;y++) if(x||y)
    for(int a=0;a<8;a++) for(int b=0;b<8;b++) for(int k=0;k<3;k++) {
        World w{{{0,0,a},{x,y,b}},{},4};
        if(k) {
            Link e{0,1,k==2};
            if(!w.fits(e)) continue;
            w.links.push_back(e);
        }
        w.check(); ++states;
        std::map<std::vector<Pose>,double> rates;
        for(auto m:proposals(w)) {
            auto v=w;
            if(attempt(v,m)) rates[v.p]+=m.rate;
        }
        for(auto& [p,r]:rates) {
            auto v=w; v.p=p; v.check();
            double reverse=0;
            for(auto m:proposals(v)) {
                auto u=v;
                if(attempt(u,m) && u==w) reverse+=m.rate;
            }
            require(r==reverse,"reverse rate"); ++edges;
        }
    }
    std::cout<<"states "<<states<<" edges "<<edges<<"\n";
    require(states==1104,"state enumeration");
}
void mobility() {
    auto w=chain();
    auto moves=proposals(w);
    require(moves.size()==28 && moves[6].rate==.0625 && moves[6].ids.size()==4,"block");
    auto joined=w;
    joined.p.push_back({14,1,4}); joined.links.push_back({0,4,true}); joined.check();
    require(proposals(joined)[6].ids.size()==5,"mixed connectivity");
    joined.links.pop_back();
    require(proposals(joined)[6].ids.size()==4,"recompute");
    require(!attempt(joined,proposals(joined)[8]),"block collision");
    // Deterministic witness: spread to diagonal, rotate ports, close to vertical.
    auto move=[&](int i,Pose d) {
        for(auto m:proposals(w)) if(m.ids==std::vector<int>{i} && m.delta==d) {
            require(attempt(w,m),"turn"); w.check(); return;
        }
        throw std::runtime_error("missing channel");
    };
    for(int j=1;j<=3;j++) for(int i=3;i>=j;i--) move(i,{0,1,0});
    for(int i=0;i<4;i++) move(i,{0,0,1});
    for(int j=1;j<=3;j++) for(int i=3;i>=j;i--) move(i,{-1,0,0});
    for(int i=0;i<4;i++) move(i,{0,0,1});
    require(w.p[3]==Pose{14,3,2},"vertical");
    double sum=0;
    std::ofstream raw("chain.csv");
    raw<<"seed,sum_dx,sum_dy\n";
    for(int s=0;s<128;s++) {
        Clock c(chain(),80000+s,fixture(4));
        while(c.step(16)) c.state().check();
        double x=0,y=0;
        for(auto p:c.state().p) {x+=p.x-15.5; y+=p.y;}
        raw<<80000+s<<','<<x<<','<<y<<'\n';
        sum+=(x*x+y*y)/16;
    }
    raw.flush(); require(raw.good(),"chain write");
    std::cout<<"COM D(16) "<<sum/(128*64)<<"\n";
    require(sum>0,"locked");
}
void inventory() {
    auto w0=chain();
    auto u=fixture(4);
    Inventory a(w0,u);
    require(a.initialEnergy==-3 && a.ports[0].out==107 && a.ports[1].in==100 &&
            !a.ports[3].out && !a.ports[0].in,"chain inventory");
    auto bad=a;
    bad.ports[1].in.reset();
    auto rejects=[](auto run){
        try {run();} catch(const std::runtime_error&) {return true;}
        return false;
    };
    require(rejects([&]{bad.verify(w0);}),"port mismatch");
    bad=a; ++bad.initialEnergy;
    require(rejects([&]{bad.verify(w0);}),"energy mismatch");
    auto duplicate=u; duplicate[1].id=duplicate[0].id;
    require(rejects([&]{Inventory test(w0,duplicate);}),"duplicate ID");
    u[0].active=true;
    require(rejects([&]{Inventory test(w0,u);}),"active occupied");
    World pair{{{0,0,0},{0,1,4}},{{0,1,true}}};
    Inventory weak(pair,{{10,X,true},{12,Y,false}});
    require(weak.initialEnergy==-1 && weak.ports[0].weak==12 &&
            weak.ports[1].weak==10,"weak energy");
    Clock fixed(pair,714,weak.units);
    auto snapshot=fixed;
    while(auto event=fixed.step(1)) {
        require(snapshot.step(1)==event && snapshot.state()==fixed.state() &&
                fixed.materials()==weak && snapshot.materials()==weak,"active replay");
        weak.verify(fixed.state());
    }
    // Explicit species survive relabeling. Same-species weak affinity differs.
    Inventory relabeled(pair,{{19,X,true},{12,Y,false}});
    Inventory same(pair,{{10,X,true},{12,X,false}});
    require(relabeled.initialEnergy==weak.initialEnergy && same.initialEnergy==0 &&
            relabeled.ports[1].weak==19,"identity independent of species");
    auto full=chain();
    for(int i=0;i<60;++i) full.p.push_back({i%15,3+i/15,0});
    auto pool=fixture(64);
    Inventory stock(full,pool);
    require(stock.units.size()==64 && stock.initialEnergy==-3 &&
            std::count_if(pool.begin(),pool.end(),[](auto m){return m.kind==X;})==32 &&
            std::count_if(pool.begin(),pool.end(),[](auto m){return m.kind==Y;})==32,
            "chain must consume four of 64");
    require(attempt(full,proposals(full)[6]),"periodic chain translation");
    stock.verify(full);
    std::cout<<"inventory 32X 32Y chain_U=-3 active_weak_U=-1 duplicate/port/energy rejected\n";
}
void replay() {
    World dense;
    for(int i=0;i<64;i++) dense.p.push_back({i%8,i/8,i%8});
    int blocked=0;
    for(auto w:{dense,chain(),World{{{0,0,0},{15,0,4}}, {}}}) {
        auto input=fixture(w.p.size());
        Clock live(w,714,input), watched=live;
        auto original=live.materials();
        if(input.size()==64) {
            require(std::count_if(input.begin(),input.end(),[](auto m){return m.kind==X;})==32 &&
                    original.initialEnergy==0,"32X 32Y");
        }
        while(watched.step(.75)) (void)watched.state().contacts();
        Clock restored=watched;
        while(live.step(.75)) {}
        while(auto e=live.step(12)) {
            require(watched.step(12)==e && restored.step(12)==e,"event replay");
            require(live.state()==watched.state() && live.state()==restored.state(),"state replay");
            auto& v=watched.state();
            original.verify(v);
            require(live.materials()==original && restored.materials()==original &&
                    watched.materials()==original,"inventory replay");
            (void)v.contacts();
            require(v.links==w.links && v.p.size()==w.p.size(),"ledger");
            if(!e->accepted) ++blocked;
        }
        require(!restored.step(12) && !watched.step(12),"extra event");
        Clock direct(w,714,input);
        while(direct.step(12)) {}
        require(direct.state()==live.state() && direct.step(14)==live.step(14),"horizon");
    }
    Clock idle(World{},0,{});
    require(!idle.step(1) && idle.time()==1 && blocked>0,"null clock");
    std::cout<<"blocked "<<blocked<<"\n";
}
struct Stats {
    double x=0,y=0,xx=0,yy=0,xy=0;
    void add(double a,double b=1) {x+=a;y+=b;xx+=a*a;yy+=b*b;xy+=a*b;}
    bool interval(int n,const char* label) const {
        double r=x/y, se=std::sqrt((xx-2*r*xy+r*r*yy)*n/(n-1))/y;
        double lo=r-1.96*se, hi=r+1.96*se;
        std::cout<<label<<" "<<r<<" ["<<lo<<","<<hi<<"] ";
        return lo>=.85 && hi<=1.15;
    }
};
bool batch(int n,int base,std::ofstream& raw) {
    Stats stats[3][3];
    int t[]={1,4,16};
    for(int i=0;i<n;i++) {
        Clock c(World{{{0,0,0}},{}},base+i,fixture(1));
        int nx=0,ny=0;
        for(int j=0;j<3;j++) {
            while(auto e=c.step(t[j])) {
                require(e->accepted,"free obstruction");
                nx+=std::abs(e->move.delta.x); ny+=std::abs(e->move.delta.y);
            }
            auto [x,y,a]=c.state().p[0];
            raw<<base+i<<','<<t[j]<<','<<x<<','<<y<<','<<a<<','<<nx<<','<<ny<<'\n';
            stats[j][0].add(double(x*x+y*y)/t[j]);
            stats[j][1].add(a*a*da*da/(2*t[j]));
            stats[j][2].add(nx,ny);
        }
    }
    bool ok=true;
    for(int j=0;j<3;j++) {
        std::cout<<n<<" t="<<t[j]<<" ";
        ok&=stats[j][0].interval(n,"D/D0");
        ok&=stats[j][1].interval(n,"Dr/Dr0");
        ok&=stats[j][2].interval(n,"Dx/Dy");
        std::cout<<"\n";
    }
    raw.flush(); require(raw.good(),"raw write");
    return ok;
}
void diffusion() {
    auto m=proposals(World{{{0,0,0}},{}});
    require(m.size()==6,"free channels");
    for(int i=0;i<6;i++) require(m[i].rate==(i<4?.25:1/(da*da)),"free rates");
    std::ofstream raw("motion.csv");
    raw<<"seed,t,x,y,a,nx,ny\n";
    if(!batch(256,10000,raw)) require(batch(2048,20000,raw),"confirmation CI");
}
int main(int argc,char** argv) try {
    require(argc==2,"case");
    std::map<std::string,void(*)()> cases{{"geometry",geometry},{"reversibility",reversibility},
        {"inventory",inventory},{"chain",mobility},{"replay",replay},{"diffusion",diffusion}};
    cases.at(argv[1])();
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS mem{};
    FILETIME start,end,k,u;
    require(GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof mem) &&
            GetProcessTimes(GetCurrentProcess(),&start,&end,&k,&u),"resource counters");
    auto ticks=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)+t.dwLowDateTime;};
    std::cout<<"peak_bytes "<<mem.PeakWorkingSetSize<<" cpu_s "<<(ticks(k)+ticks(u))*1e-7<<"\n";
#endif
} catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
