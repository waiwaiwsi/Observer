#pragma once
#include "m0.hpp"
#include <algorithm>
#include <numbers>
#include <numeric>
#include <optional>

namespace space {
using m0::require;
constexpr double da=std::numbers::pi/4;
struct Pose {
    int x,y,a; // unwrapped, indices are slots, material identity lives in Inventory
    auto operator<=>(const Pose&) const = default;
};
struct Link {
    int i,j;
    bool weak=false;
    bool operator==(const Link&) const = default;
};
inline int mod(int x,int n) { return (x%n+n)%n; }
struct World {
    std::vector<Pose> p;
    std::vector<Link> links;
    int box=16;
    bool operator==(const World&) const = default;
    int image(int x) const {return mod(x+box/2,box)-box/2;}
    int r2(int i,int j) const {
        int x=image(p[j].x-p[i].x), y=image(p[j].y-p[i].y);
        return x*x+y*y;
    }
    std::vector<std::pair<int,int>> contacts() const {
        std::vector<std::pair<int,int>> v;
        for(int i=0;i<int(p.size());++i)
            for(int j=0;j<i;++j) if(r2(i,j)<=2) v.emplace_back(j,i);
        return v;
    }
    bool fits(Link e) const {
        auto u=p.at(e.i),v=p.at(e.j);
        if(r2(e.i,e.j)>2 || !r2(e.i,e.j)) return false;
        int dir=int(std::round(std::atan2(image(v.y-u.y),image(v.x-u.x))/da));
        auto near=[](int a){return mod(a+1,8)<=2;}; // +/-45 on grid, within 50
        return near(u.a+(e.weak?2:0)-dir) && near(v.a+(e.weak?2:4)-dir-4);
    }
    void check() const {
        require(box>=4,"ambiguous images");
        std::vector<std::array<int,3>> used(p.size());
        for(auto [i,j]:contacts()) require(r2(i,j)>0,"overlap");
        for(auto e:links) {
            require(fits(e),"link geometry");
            require(!used[e.i][e.weak?2:0]++ && !used[e.j][e.weak?2:1]++,"port");
        }
    }
};
struct Move {
    std::vector<int> ids;
    Pose delta;
    double rate;
    bool operator==(const Move&) const = default;
};
inline std::vector<Move> proposals(const World& w) {
    std::vector<Move> out;
    auto translate=[&](const std::vector<int>& ids){
        for(Pose d: {Pose{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}})
            out.push_back({ids,d,.25/ids.size()});
    };
    int n=int(w.p.size());
    std::vector<int> label(n);
    std::iota(label.begin(),label.end(),0);
    for(auto e:w.links) {
        int a=label[e.i], b=label[e.j];
        std::replace(label.begin(),label.end(),std::max(a,b),std::min(a,b));
    }
    for(int i=0;i<n;++i) {
        translate({i});
        for(int sign:{-1,1}) out.push_back({{i},{0,0,sign},1/(da*da)});
        if(label[i]!=i) continue;
        std::vector<int> group;
        for(int j=i;j<n;++j) if(label[j]==i) group.push_back(j);
        if(group.size()>1) translate(group);
    }
    return out;
}
// For one axial lattice step, relative coordinates are constant or move
// between consecutive integers. No periodic image can approach closer
// than at an endpoint. The fixed-image bond cone and outer disk are convex;
// a one-notch spin between allowed angles stays inside the same cone.
namespace detail {
inline bool applyProposal(World& w,const Move& m) {
    World next=w;
    for(int i:m.ids) {
        auto& q=next.p.at(i);
        q.x+=m.delta.x; q.y+=m.delta.y; q.a+=m.delta.a;
    }
    for(int i:m.ids)
        for(int j=0;j<int(next.p.size());++j)
            if(i!=j && !next.r2(i,j)) return false;
    for(auto e:next.links) if(!next.fits(e)) return false;
    w=std::move(next);
    return true;
}
}
inline bool attempt(World& w,const Move& m) {
    auto moves=proposals(w);
    require(std::find(moves.begin(),moves.end(),m)!=moves.end(),"unknown proposal");
    return detail::applyProposal(w,m);
}
struct Record {
    double time;
    Move move;
    bool accepted;
    bool operator==(const Record&) const = default;
};
enum class Species { X, Y };
struct Material {
    uint64_t id;
    Species kind;
    bool active=false;
    bool operator==(const Material&) const = default;
};
struct Ports {
    std::optional<uint64_t> out,in,weak;
    bool operator==(const Ports&) const = default;
};
// Fixed topology only. IDs are never allocated or recycled by motion.
// The port map is stored separately from the slot-based geometric edges.
struct Inventory {
    std::vector<Material> units;
    std::vector<Ports> ports;
    int initialEnergy=0;
    bool operator==(const Inventory&) const = default;
    Inventory(const World& w,std::vector<Material> input):units(std::move(input)),ports(units.size()) {
        w.check();
        require(units.size()==w.p.size(),"inventory size");
        for(size_t i=0;i<units.size();++i) {
            for(size_t j=0;j<i;++j) require(units[i].id!=units[j].id,"duplicate ID");
            require(units[i].kind==Species::X || units[i].kind==Species::Y,"species");
            initialEnergy+=units[i].active;
        }
        for(auto e:w.links) {
            auto a=units[e.i], b=units[e.j];
            if(e.weak) {
                ports[e.i].weak=b.id;
                ports[e.j].weak=a.id;
                initialEnergy-=a.kind==b.kind?1:2;
            } else {
                require(!a.active,"active occupied output");
                ports[e.i].out=b.id;
                ports[e.j].in=a.id;
                --initialEnergy;
            }
        }
    }
    void verify(const World& w) const {
        require(*this==Inventory(w,units),"port or energy mismatch");
    }
};
class Clock {
    World w;
    Inventory inventory;
    std::mt19937_64 rng;
    double now=0;
    std::optional<std::pair<double,Move>> pending;
public:
    Clock(World initial,uint64_t seed,std::vector<Material> input):
        w(std::move(initial)),inventory(w,std::move(input)),rng(seed){}
    const Inventory& materials() const {return inventory;}
    const World& state() const {return w;}
    double time() const {return now;}
    // A snapshot copies the pending absolute event too. Observation horizons
    // never redraw a clock. No material or energy inputs in A.
    std::optional<Record> step(double until) {
        require(until>=now,"past horizon");
        if(!pending) {
            auto moves=proposals(w);
            if(moves.empty()) {now=until; return {};}
            std::vector<double> rates;
            for(auto& m:moves) rates.push_back(m.rate);
            auto d=m0::sample(rates,rng);
            pending.emplace(now+d.dt,moves.at(d.index));
        }
        if(pending->first>until) {now=until; return {};}
        auto [t,m]=*pending;
        pending.reset();
        now=t;
        return Record{t,m,detail::applyProposal(w,m)};
    }
};
}
