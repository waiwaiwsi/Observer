#pragma once
#include "space.hpp"
#include <tuple>
#include <limits>

namespace chemistry {
using namespace space;

enum class Op { move, charge, relax, join, cut, bind, release };
struct Channel {
    Op op;
    int i,j;
    double rate;
    int heat;
    Move motion{{},{},0};
    bool operator==(const Channel&) const = default;
};
struct Stamp {
    uint64_t serial;
    double formed;
    bool operator==(const Stamp&) const = default;
};
struct State {
    World w;
    Inventory inv;
    std::vector<Stamp> stamps;
    uint64_t serial=0;
    int initial,heat=0;
    State(World world,std::vector<Material> units):
        w(std::move(world)),inv(w,std::move(units)),initial(inv.initialEnergy) {
        for(size_t k=0;k<w.links.size();++k) stamps.push_back({++serial,0});
    }
    bool operator==(const State&) const = default;
    int energy() const {return inv.initialEnergy;} // Inventory rebuilt for each state
    int h(int i,int j) const {return inv.units[i].kind==inv.units[j].kind?1:2;}
    uint64_t id(int i) const {return inv.units[i].id;}
    std::vector<Channel> channels() const {
        std::vector<Channel> v;
        for(auto m:proposals(w)) {
            std::sort(m.ids.begin(),m.ids.end(),[&](int a,int b){return id(a)<id(b);});
            v.push_back({Op::move,m.ids.front(),m.ids.front(),m.rate,0,std::move(m)});
        }
        const int n=int(w.p.size());
        for(int i=0;i<n;i++) {
            auto p=inv.ports[i];
            bool active=inv.units[i].active;
            if(!p.out) {
                if(active) v.push_back({Op::relax,i,i,2,-1});
                else v.push_back({Op::charge,i,i,1,1});
            }
            for(int j=0;j<n;j++) if(i!=j) {
                if(active && !p.out && !inv.ports[j].in && w.fits({i,j}))
                    v.push_back({Op::join,i,j,4,-2});
                if(id(i)<id(j) && !p.weak && !inv.ports[j].weak && w.fits({i,j,true}))
                    v.push_back({Op::bind,i,j,double(1<<h(i,j)),-h(i,j)});
            }
        }
        for(auto [i,j,weak]:w.links) {
            if(weak && id(i)>id(j)) std::swap(i,j);
            v.push_back({weak?Op::release:Op::cut,i,j,1,weak?h(i,j):2});
        }
        // Stable ties preserve A's direction order.
        auto key=[&](const Channel& c){return std::tuple{id(c.i),c.op,id(c.j)};};
        std::stable_sort(v.begin(),v.end(),[&](auto& a,auto& b){return key(a)<key(b);});
        return v;
    }
    // Validate before committing even when invoked on a restored pending draw.
    bool apply(const Channel& c,double t) {
        auto legal=channels();
        require(std::find(legal.begin(),legal.end(),c)!=legal.end(),"stale or altered channel");
        return commit(c,t);
    }
    // For exhaustive tests traversing an already enumerated channel list.
    bool commit(const Channel& c,double t) {
        State next=*this;
        auto& units=next.inv.units;
        auto& links=next.w.links;
        int i=c.i,j=c.j;
        bool accepted=true;
        switch(c.op) {
        case Op::move: accepted=space::detail::applyProposal(next.w,c.motion); break;
        case Op::charge: case Op::relax: units[i].active=c.op==Op::charge; break;
        case Op::join: case Op::bind:
            if(c.op==Op::join) units[i].active=false;
            links.push_back({i,j,c.op==Op::bind});
            next.stamps.push_back({++next.serial,t});
            break;
        case Op::cut: case Op::release: {
            bool weak=c.op==Op::release;
            auto it=std::find_if(links.begin(),links.end(),[&](Link e){
                return e==Link{i,j,weak} || (weak && e==Link{j,i,true});
            });
            require(it!=links.end(),"missing bond");
            if(!weak) units[i].active=true;
            next.stamps.erase(next.stamps.begin()+(it-links.begin()));
            links.erase(it);
            break;
        }}
        require(units.size()==inv.units.size() && links.size()==next.stamps.size(),"inventory");
        for(size_t k=0;k<units.size();++k)
            require(units[k].id==id(int(k)) && units[k].kind==inv.units[k].kind,"material drift");
        next.inv=Inventory(next.w,units);
        next.heat+=c.heat;
        require(next.energy()-energy()==c.heat && next.energy()==initial+next.heat,"heat ledger");
        *this=std::move(next);
        return accepted;
    }
};

struct Event {
    double t;
    Channel c;
    bool accepted;
    bool operator==(const Event&) const = default;
};
class Reactor {
    State state_;
    std::mt19937_64 rng;
    double now=0;
    std::optional<std::pair<double,Channel>> pending;
public:
    Reactor(State s,uint64_t seed):state_(std::move(s)),rng(seed){}
    const State& state() const {return state_;}
    double time() const {return now;}
    std::optional<Event> step(double until) {
        require(until>=now,"past time");
        if(!pending) {
            auto v=state_.channels();
            if(v.empty()) {now=until;return {};}
            std::vector<double> rates;
            for(auto& c:v) rates.push_back(c.rate);
            auto d=m0::sample(rates,rng);
            pending.emplace(now+d.dt,v.at(d.index));
        }
        if(pending->first>until) {now=until;return {};}
        auto [t,c]=pending.value();
        bool ok=state_.apply(c,t);
        pending.reset();
        now=t;
        return Event{t,c,ok};
    }
};
}
