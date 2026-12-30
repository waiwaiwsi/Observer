#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <vector>

namespace m0 {
inline void require(bool ok, const char* msg) {
    if (!ok) throw std::runtime_error(msg);
}

// Array positions are permanent IDs within the closed vessel. Even = X, odd = Y.
// Zero means empty. Partners are stored as ID + 1.
struct Unit {
    int out{}, in{}, weak{};
    bool active{};
    auto operator<=>(const Unit&) const = default;
};
using Graph = std::vector<Unit>;
enum Kind { charge, relax, pump, join, cut, bind, release };
struct Event {
    Kind kind;
    int a, b;
    double rate;
    bool operator==(const Event&) const = default;
};
inline int affinity(int i, int j) { return (i+j)%2 ? 2 : 1; }

// Energy in units of kBT ln 2. Check each edge from both ends.
inline int energy(const Graph& g) {
    int u=0, n=int(g.size());
    require(n>=2 && n<=8,"vessel size");
    for(int i=0;i<n;++i) {
        auto x=g[i];
        for(int p : {x.out,x.in,x.weak})
            require(p>=0 && p<=n && p!=i+1,"invalid partner");
        if(x.out) require(g[x.out-1].in==i+1 && !x.active,"outgoing port");
        if(x.in) require(g[x.in-1].out==i+1,"incoming port");
        if(x.weak) require(g[x.weak-1].weak==i+1,"weak port");
        u+=int(x.active)-int(x.out!=0);
        if(x.weak>i+1) u-=affinity(i,x.weak-1);
    }
    return u;
}
inline std::vector<Event> channels(const Graph& g,bool driven) {
    std::vector<Event> v;
    int n=int(g.size());
    for(int i=0;i<n;++i) {
        auto x=g[i];
        if(x.out) v.push_back({cut,i,x.out-1,1});
        else if(x.active) v.push_back({relax,i,i,2});
        else {
            v.push_back({charge,i,i,1});
            if(driven) v.push_back({pump,i,i,3});
        }
        if(x.weak>i+1) v.push_back({release,i,x.weak-1,1});
        for(int j=0;j<n;++j) {
            if(i!=j && x.active && !g[j].in) v.push_back({join,i,j,4});
            if(i<j && !x.weak && !g[j].weak)
                v.push_back({bind,i,j,double(1<<affinity(i,j))});
        }
    }
    return v;
}
inline Graph product(Graph g,Event e) {
    auto& x=g.at(e.a);
    auto& y=g.at(e.b);
    switch(e.kind) {
    case charge: case pump: x.active=true; break;
    case relax: x.active=false; break;
    case join: x.active=false; x.out=e.b+1; y.in=e.a+1; break;
    case cut: x.active=true; x.out=y.in=0; break;
    case bind: x.weak=e.b+1; y.weak=e.a+1; break;
    case release: x.weak=y.weak=0; break;
    }
    return g;
}
struct Draw {int index; double dt;};
template<class Range>
Draw sample(const Range& rates,std::mt19937_64& rng) {
    double total=0;
    for(double r:rates) {require(r>=0,"negative rate"); total+=r;}
    require(total>0 && std::isfinite(total),"invalid total");
    auto uniform=[&]{return (double(rng()>>12)+0.5)*0x1p-52;};
    double dt=-std::log(uniform())/total;
    double target=uniform()*total;
    int i=0;
    for(double r:rates) {
        if(target<r) return {i,dt};
        target-=r;
        ++i;
    }
    throw std::runtime_error("choice overflow");
}
struct Record {
    Event event;
    double t;
    int heat, work;
    bool driven;
    bool operator==(const Record&) const = default;
};
struct Vessel {
    Graph graph;
    std::mt19937_64 rng;
    double time{};
    int64_t heat{},work{};
    explicit Vessel(int n,uint64_t seed):rng(seed) {
        require(n>=2 && n<=8,"size"); graph.resize(n);
    }
    Record step(bool driven) {
        auto events=channels(graph,driven);
        std::vector<double> rates;
        for(auto e:events) rates.push_back(e.rate);
        auto [i,dt]=sample(rates,rng);
        auto e=events[i];
        int h=affinity(e.a,e.b);
        // Independently tabulated heat into the vessel. Pump spends two units.
        int q=std::array{1,-1,-1,-2,2,-h,h}[e.kind];
        int w=e.kind==pump ? 2:0;
        auto next=product(graph,e);
        require(next.size()==graph.size() && energy(next)-energy(graph)==q+w,"event budget");
        graph=std::move(next);
        time+=dt; heat+=q; work+=w;
        require(energy(graph)==heat+work,"closed ledger");
        return {e,time,q,w,driven};
    }
};
}
