#include "history.hpp"
#include <fstream>
#include <iostream>
#include <numeric>
using namespace m0;

constexpr uint64_t seed=20261231;
void near(double actual,double expected,double tol) {
    if(!(std::abs(actual-expected)<=tol))
        throw std::runtime_error("got "+std::to_string(actual)+" expected "+std::to_string(expected));
}
void graph() {
    for(int n:{2,3,4}) {
        std::set<Graph> seen;
        std::vector<Graph> pending{Graph(n)};
        seen.insert(pending.front());
        size_t arcs=0;
        while(!pending.empty()) {
            auto g=pending.back(); pending.pop_back();
            auto list=channels(g,false);
            require(!list.empty(),"dead state");
            for(auto e:list) {
                ++arcs;
                auto next=product(g,e);
                int delta=energy(next)-energy(g);
                bool inverse=false;
                for(auto back:channels(next,false)) {
                    if(back.a==e.a && back.b==e.b && product(next,back)==g) {
                        near(e.rate/back.rate,std::exp2(-delta),0);
                        inverse=true;
                    }
                }
                require(inverse,"missing reverse");
                if(seen.insert(next).second) pending.push_back(next);
            }
        }
        std::cout<<"n="<<n<<" reachable="<<seen.size()<<" directed="<<arcs<<"\n";
    }
    Graph g(3);
    auto fire=[&](Kind k,int a,int b){
        for(auto e:channels(g,false)) if(e.kind==k && e.a==a && e.b==b) {
            g=product(g,e); energy(g); return;
        }
        throw std::runtime_error("unreachable witness");
    };
    fire(charge,0,0); fire(join,0,1); fire(cut,0,1); fire(join,0,2);
    fire(bind,0,1); fire(release,0,1); fire(bind,0,2);
    require(g[0].out==3 && g[0].weak==3,"port reuse");
}
void vessel_balance() {
    std::map<Graph,double> weights;
    std::vector<Graph> states{Graph(2)};
    weights[states.front()]=1;
    double normalization=1;
    for(size_t i=0;i<states.size();++i) {
        for(auto e:channels(states[i],false)) {
            auto g=product(states[i],e);
            double w=std::exp2(-energy(g));
            if(weights.emplace(g,w).second) {
                normalization+=w;
                states.push_back(g);
            }
        }
    }
    require(states.size()==18,"two-unit state count");
    Vessel v(2,99417);
    for(bool recovery:{false,true}) {
        if(recovery) for(int i=0;i<20000;++i) v.step(true);
        for(int i=0;i<2000;++i) v.step(false);
        std::map<Graph,double> dwell;
        double start=v.time;
        for(int i=0;i<200000;++i) {
            // Credit the waiting interval to the state before the jump.
            auto& bin=dwell[v.graph];
            double before=v.time;
            v.step(false);
            bin+=v.time-before;
        }
        double duration=v.time-start, tv=0;
        for(auto& [g,w]:weights)
            tv+=0.5*std::abs(dwell[g]/duration-w/normalization);
        std::cout<<"vessel seed=99417 recovery="<<recovery<<" duration="<<duration<<" TV="<<tv<<"\n";
        near(tv,0,.02);
    }
}
void balance() {
    vessel_balance();
    std::mt19937_64 rng(seed);
    double wait=0; int fast=0;
    constexpr int N=200000;
    for(int i=0;i<N;++i) {
        auto d=sample(std::array{1.,3.},rng);
        wait+=d.dt; fast+=d.index;
    }
    std::cout<<"wait="<<wait/N<<" fast="<<double(fast)/N<<"\n";
    near(wait/N,.25,.004); near(double(fast)/N,.75,.006);
    // Symmetric conductances, weights 1:2:4. Keep residence times, not jump counts.
    for(int states:{2,3}) {
        int x=0, flow[3][3]{};
        double dwell[3]{},time=0;
        for(int i=0;i<N;++i) {
            std::array<double,3> rates{};
            for(int j=0;j<states;++j) if(j!=x) rates[j]=4./(1<<x);
            auto [y,dt]=sample(rates,rng);
            dwell[x]+=dt; time+=dt; ++flow[x][y]; x=y;
        }
        for(int i=0;i<states;++i) {
            int j=(i+1)%states;
            double current=(flow[i][j]-flow[j][i])/time;
            std::cout<<states<<" state="<<i<<" occupancy="<<dwell[i]/time
                     <<" forward="<<flow[i][j]<<" reverse="<<flow[j][i]<<" net="<<current<<"\n";
            near(dwell[i]/time,double(1<<i)/((1<<states)-1),.01);
            near(current,0,.015);
        }
    }
}
void drive() {
    Vessel v(8,seed);
    for(bool on:{false,true,false}) {
        auto start=v.work;
        std::array<int,7> counts{};
        for(int i=0;i<20000;++i) ++counts[v.step(on).event.kind];
        for(int k=0;k<7;++k) if(k!=pump || on) require(counts[k]>0,"unused channel");
        require(v.work-start==2LL*counts[pump] && ((v.work>start)==on),"drive leak");
        std::cout<<"on="<<on<<" pumps="<<counts[pump]<<" U="<<energy(v.graph)
                 <<" Q="<<v.heat<<" W="<<v.work<<"\n";
    }
}
void replay() {
    Vessel plain(6,seed), watched(6,seed);
    Journal journal{6,seed,{}};
    History viewer;
    for(int i=0;i<10000;++i) {
        auto r=watched.step(i<5000);
        journal.log.push_back(r);
        if(i==7000) viewer.marked.insert(1);
        if(viewer.marked.contains(1)) viewer.owners[1].push_back(watched.graph[1].out);
        require(plain.step(i<5000)==r && plain.graph==watched.graph,"observer effect");
    }
    auto bytes=journal.save();
    std::ofstream("m0.trace",std::ios::binary)<<bytes;
    std::ifstream file("m0.trace",std::ios::binary);
    auto loaded=Journal::restore(file);
    for(int i=0;i<10000;++i) {
        auto r=loaded.step(false);
        if(!(r==plain.step(false) && loaded.graph==plain.graph && loaded.heat==plain.heat))
            throw std::runtime_error("restore divergence at "+std::to_string(10000+i));
    }
    bool rejected=false;
    journal.log[42].heat++;
    std::istringstream corrupt(journal.save());
    try { Journal::restore(corrupt); }
    catch(const std::runtime_error& e) { rejected=std::string(e.what())=="divergence #42"; }
    require(rejected,"corruption not located");
    std::cout<<"saved=10000 bytes="<<bytes.size()<<" continued=10000 tamper=#42\n";
}
History fixture() {
    History h;
    h.members={{1,{10,11}},{2,{20,21}},{3,{30,31}},{4,{40,41}}};
    h.ready[1]=0;
    return h;
}
const Attempt first{1,2,1,2,3,4,2,{{10,20},{11,21}}};
void detector() {
    auto h=fixture();
    require(h.observe(first),"first link");
    require(h.observe({2,3,5,6,7,8,2,{{20,30},{21,31}}}),"second link");
    require(h.observe({1,4,6,7,8,9,2,{{10,40},{11,41}}}),"fork");
    require(h.descendants(1)==std::set{2,3,4},"lineage");
    for(int i=0;i<7;++i) {
        auto neg=fixture(); auto e=first;
        switch(i) {
        case 0: e.contact=2.5; break; // preexisting lookalike
        case 1: e.child=1; break; // fold
        case 2: neg.members[2]={10,11}; e.contacts={{10,10},{11,11}}; break; // fragments
        case 3: e.checked=3.1; break; // flicker
        case 4: e.contacts.clear(); break; // shared hotspot
        case 5: e.minGap=0; break; // periodic image
        case 6: e.contacts={{10,20},{10,21}}; break;
        }
        require(!neg.observe(e) && neg.descendants(1).empty(),"false parent");
    }
    std::cout<<"fork=1 negatives=7 false_edges=0\n";
}
void history() {
    const std::string legacy="history1\nM 2 20\nend\n";
    require(History::restore(legacy).save()==legacy,"legacy snapshot");
    History single;
    single.members={{1,{99}},{2,{20}}};
    single.transfer(99,1,2);
    single.extinct.insert(1);
    single.marked.insert(1);
    auto restored=History::restore(single.save());
    require(restored.members.contains(1),"empty source ID lost on restore");
    require(restored.members==single.members && !restored.members.contains(3)
            && restored.extinct==single.extinct && restored.marked==single.marked
            && restored.owners==single.owners,"single transfer round trip");
    single.marked.clear();
    single.members[7]={}; // Never held material, no other references.
    restored=History::restore(single.save());
    require(restored.members==single.members,"identity depends on labels or history");
    restored.marked.insert(1);
    restored=History::restore(restored.save());
    require(restored.marked.contains(1) && restored.extinct.contains(1)
            && restored.members.at(1).empty() && restored.members.at(7).empty()
            && restored.owners.at(99)==std::vector{1,2},"empty late mark");
    std::cout<<"empty IDs preserved; absent ID distinct; late mark OK\n";
    auto h=fixture();
    h.members[1].insert(99);
    h.transfer(99,1,4);
    bool blocked=false;
    try { h.transfer(99,1,2); } catch(const std::runtime_error&) { blocked=true; }
    require(blocked && h.members[4].contains(99) && !h.members[1].contains(99),"transfer");
    require(h.observe(first),"A to C");
    require(h.observe({2,3,5,6,7,8,2,{{20,30},{21,31}}}),"C to D");
    h.extinct={2,3};
    h=History::restore(h.save());
    h.marked={99,1,2,3};
    h=History::restore(h.save());
    require(h.marked.size()==4 && h.extinct==std::set{2,3},"lost extinct branch");
    require(h.owners.at(99)==std::vector{1,4} && h.descendants(1)==h.extinct,"late mark");
    std::cout<<"p:A->B ancestry:A->C->D extinct=C,D\n";
}
void references() {
    // Published rounded values, separate from artificial rates.
    double T=298.15, dg=-15400+36.6*T;
    near(dg,-4480,120);
    double K=std::exp(-dg*4.184/(8.314462618*T));
    double pm=10, pd=K*pm*pm/101325.;
    near((pd/101325.)/std::pow(pm/101325.,2),K,1e-9);
    std::cout<<"acetic acid dG(cal/mol)="<<dg<<" K="<<K<<" pD(Pa)="<<pd<<"\n";
    auto normalized=[](double mM){return 1+59*std::sqrt(mM/1000);};
    near(normalized(0),1,0);
    near((normalized(20)-1)/(normalized(5)-1),2,1e-12);
    std::cout<<"DA relative rates 0,5,10,20 mM: ";
    for(double c:{0.,5.,10.,20.}) std::cout<<normalized(c)<<" ";
    std::cout<<"\n";
}
int main(int argc,char** argv) {
    const std::map<std::string,void(*)()> cases{{"graph",graph},{"balance",balance},
        {"drive",drive},{"replay",replay},{"detector",detector},{"history",history},{"references",references}};
    try {
        require(argc==2,"expected one test name or all");
        std::string name=argv[1];
        for(auto [key,test]:cases) if(key==name || name=="all") {
            std::cout<<"["<<key<<"] seed="<<seed<<"\n"; test();
        }
        require(name=="all" || cases.contains(name),"unknown test");
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n"; return 1;}
}
