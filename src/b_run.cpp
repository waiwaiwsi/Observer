#include "b_fixtures.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif

namespace {
using namespace rc2;
using namespace std::chrono;
struct Output {
    std::ofstream worlds{"worlds.csv"},events{"events.csv"},history{"history.csv"},products{"products.csv"};
    Output() {
        for(auto file:{&worlds,&events,&history,&products}) {
            file->exceptions(std::ios::badbit|std::ios::failbit);
            *file<<std::setprecision(17);
        }
        worlds<<"group,seed,init_seed,stop,events,blocked,U0,U,Q,cut,contact,eligible,bind,join,"
                "contact_time,eligible_time,weak_time,unbound_time,active_time,charges,relaxations,"
                "RR_join,RF_join,binds,offs,rebinds,dimers,trimers,rings,products,"
                "intact_near_t,intact_near_n,intact_far_t,intact_far_n,other_near_t,other_near_n,other_far_t,other_far_n\n";
        events<<"seed,t,op,i,j,move_mask,dx,dy,da,accepted,heat,U,bond_serial\n";
        history<<"seed,t,transition\n";
        products<<"seed,order,serial1,t1,serial2,t2,serial3,t3,formed,contact_before,weak_before,away,confirmed,return,rebind,end\n";
    }
    void flush(){worlds.flush();events.flush();history.flush();products.flush();}
    void record(int seed,const Event& e,const State& before,const State& after) {
        auto& c=e.c;
        int mask=0;
        for(int k:c.motion.ids) mask|=1<<before.id(k);
        auto d=c.motion.delta;
        uint64_t serial=0;
        if(c.op==Op::join||c.op==Op::bind) serial=after.serial;
        if(c.op==Op::cut||c.op==Op::release) {
            for(size_t k=0;k<before.w.links.size();++k)
                if(before.w.links[k]==Link{c.i,c.j,c.op==Op::release}) serial=before.stamps[k].serial;
            require(serial!=0,"missing removed version");
        }
        events<<seed<<','<<e.t<<','<<int(c.op)<<','<<before.id(c.i)<<','<<before.id(c.j)<<','
              <<mask<<','<<d.x<<','<<d.y<<','<<d.a<<','<<e.accepted<<','<<c.heat<<','<<after.energy()<<','<<serial<<'\n';
    }
    double run(char group,int seed,int init,double end) {
        std::cout<<"start "<<group<<" "<<seed<<std::endl;
        State start=initial(group,init);
        Reactor sim(start,seed);
        Observer o(start);
        int total=0,blocked=0;
        while(sim.time()<end) {
            auto before=sim.state();
            double t=sim.time();
            auto event=sim.step(end);
            o.interval(before,t,sim.time(),!event);
            if(!event) break;
            ++total;
            blocked+=!event->accepted;
            record(seed,*event,before,sim.state());
            o.observe(before,*event,sim.state());
            if(group=='L' && !o.intact()) break;
        }
        o.finish();
        const auto& final=sim.state();
        require(final.energy()==start.initial+final.heat,"world ledger");
        worlds<<group<<','<<seed<<','<<init<<','<<sim.time()<<','<<total<<','<<blocked<<','
              <<start.initial<<','<<final.energy()<<','<<final.heat<<','<<o.cut<<','<<o.contact<<','
              <<o.eligible<<','<<o.bind<<','<<o.join<<','<<o.contactTime<<','<<o.eligibleTime<<','
              <<o.boundTime<<','<<o.freeTime<<','<<o.activeTime<<','<<o.charges<<','<<o.relaxations<<','
              <<o.rr<<','<<o.rf<<','<<o.binds<<','<<o.offs<<','<<o.rebinds<<','<<o.dimers<<','
              <<o.trimers<<','<<o.rings<<','<<o.candidates.size();
        for(auto row:o.strata) {
            require(row.exposure>0||!row.joins,"zero exposure join");
            worlds<<','<<row.exposure<<','<<row.joins;
        }
        worlds<<'\n';
        for(auto& [time,name]:o.transitions)history<<seed<<','<<time<<','<<name<<'\n';
        for(auto& p:o.candidates) {
            products<<seed<<',';
            for(int id:p.chain.order) products<<id;
            for(auto b:p.chain.bonds) products<<','<<b.serial<<','<<b.formed;
            products<<','<<p.formed<<','<<p.priorContact<<','<<p.priorWeak<<','<<p.away<<','
                    <<p.confirmed<<','<<p.returnAt<<','<<p.rebound<<','<<p.end<<'\n';
        }
        flush();
        return o.cut;
    }
};
void profile(const char* label,Output& out,steady_clock::time_point start) {
    out.flush();
    std::cerr<<label<<" wall_s="<<duration<double>(steady_clock::now()-start).count()
             <<" cumulative_event_bytes="<<out.events.tellp();
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS mem{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof mem)) std::cerr<<" peak_WS="<<mem.PeakWorkingSetSize;
#endif
    std::cerr<<"\n";
}
}
int main() try {
    for(auto f:{"events.csv","worlds.csv","history.csv","products.csv"})
        require(!std::filesystem::exists(f),"use a fresh output directory");
    Output out;
    auto start=steady_clock::now();
    std::array<int,3> counts{};
    double sum=0;
    for(int i=0;i<512;i++) {
        double cut=out.run('L',310000+i,0,2);
        double t=cut<0?2:cut;
        sum+=t;
        counts[0]+=t>1./3;counts[1]+=t>1;counts[2]+=cut<0;
        if(i==3)profile("L4",out,start);
    }
    std::cerr<<"survival "<<counts[0]<<" "<<counts[1]<<" "<<counts[2]<<" RMST="<<sum/512<<"\n";
    require(counts[0]>=161&&counts[0]<=217&&counts[1]>=14&&counts[1]<=39&&counts[2]<=5,"survival alarm");
    profile("L512",out,start);
    for(int i=0;i<64;i++) {
        out.run('P',321000+i,320000+i,4);
        out.run('N',322000+i,320000+i,4);
        if(i==3)profile("PN4",out,start);
    }
    profile("PN64",out,start);
    for(int i=0;i<16;i++) {
        out.run('D',330000+i,0,8);
        if(i==3)profile("D4",out,start);
    }
    profile("D16",out,start);
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
