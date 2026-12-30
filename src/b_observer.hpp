#pragma once
#include "chemistry.hpp"
#include <array>
#include <set>
#include <string>

namespace rc2 {
using namespace chemistry;

// Only the observer and the initializer know which materials belong to R and F.
// The RC2 fixtures use slot == original label; chemistry never relies on that.
inline bool cross(int i,int j){return (i<4)!=(j<4);}
struct Product {
    std::array<int,4> order{};
    std::array<Stamp,3> bonds{};
    bool operator==(const Product&) const = default;
};
inline std::optional<Product> product(const State& s) {
    if(s.w.p.size()!=8) return {};
    std::array<int,8> next{},incoming{};
    int count=0;
    for(size_t k=0;k<s.w.links.size();++k) {
        auto e=s.w.links[k];
        if(e.weak || e.i<4 || e.j<4) continue;
        if(s.stamps[k].formed<=0) return {};
        next[e.i]=int(k)+1;
        incoming[e.j]++;
        ++count;
    }
    if(count!=3) return {};
    Product p;
    for(int i=4;i<8;i++) if(!incoming[i]) p.order[0]=i;
    for(int k=0;k<3;k++) {
        int edge=next[p.order[k]]-1;
        if(edge<0) return {};
        p.bonds[k]=s.stamps[edge];
        p.order[k+1]=s.w.links[edge].j;
    }
    return p;
}
struct Candidate {
    Product chain;
    double formed,away=-1,confirmed=-1,returnAt=-1,rebound=-1;
    bool priorContact=false,priorWeak=false;
    std::string end="bound";
    bool operator==(const Candidate&) const = default;
};
struct Stratum {
    double exposure=0;
    int joins=0;
    bool operator==(const Stratum&) const = default;
};
struct View {
    int contacts=0,weak=0,bridges=0,eligible=0;
    std::array<bool,8> near{};
    std::vector<Link> strong;
    std::optional<Product> path;
    explicit View(const State& s):path(product(s)){
        for(auto [i,j]:s.w.contacts()) if(cross(i,j)) {
            ++contacts;
            near[std::max(i,j)]=true;
            if(!s.inv.ports[i].weak && !s.inv.ports[j].weak && s.w.fits({i,j,true})) ++eligible;
        }
        for(auto e:s.w.links) if(cross(e.i,e.j)) {
            ++bridges;
            weak+=e.weak;
        } else if(!e.weak && e.i>=4) strong.push_back(e);
    }
};
struct Observer {
    bool original;
    double cut=-1,contact=-1,eligible=-1,bind=-1,join=-1;
    double contactTime=0,eligibleTime=0,boundTime=0,freeTime=0,activeTime=0;
    int charges=0,relaxations=0,rr=0,rf=0,binds=0,offs=0,rebinds=0;
    int dimers=0,trimers=0,rings=0;
    std::set<std::pair<int,int>> seen;
    std::array<Stratum,4> strata{}; // intact near/far, broken or background near/far
    std::vector<Candidate> candidates;
    std::vector<std::pair<double,std::string>> transitions;
    bool tracking=false;
    bool operator==(const Observer&) const = default;
    explicit Observer(const State& s):original(!s.w.links.empty()) {
        for(size_t i=0;i<s.inv.units.size();i++) require(s.id(int(i))==i,"fixture label");
        note(View(s),0);
    }
    bool intact() const {return original && cut<0;}
    static void first(double& x,double t){if(x<0)x=t;}
    void note(const View& v,double t) {
        if(v.contacts) first(contact,t);
        if(v.eligible) first(eligible,t);
    }
    int bucket(const View& v,int i,int j) const {
        return (intact()?0:2)+int(!v.near[i] && !v.near[j]);
    }
    void interval(const State& s,double from,double to,bool terminal=false) {
        double dt=to-from;
        require(dt>=0,"negative interval");
        View v(s);
        contactTime+=dt*v.contacts;
        eligibleTime+=dt*v.eligible;
        boundTime+=dt*v.weak;
        if(s.w.p.size()==8) freeTime+=dt*(16-v.weak);
        for(auto& m:s.inv.units) if(m.active) activeTime+=dt;
        for(int i=4;i<int(s.w.p.size());i++) for(int j=4;j<8;j++)
            if(i!=j && s.inv.units[i].active && !s.inv.ports[i].out &&
               !s.inv.ports[j].in && s.w.fits({i,j}))
                strata[bucket(v,i,j)].exposure+=dt;
        if(!tracking) return;
        auto& p=candidates.back();
        if(p.away<0 || p.confirmed>=0) return;
        double deadline=p.away+1;
        if(deadline<to || (terminal && deadline<=to)) {
            p.confirmed=deadline;
            p.end="confirmed";
            transitions.emplace_back(deadline,"confirmed");
        }
    }
    void observe(const State& before,const Event& e,const State& after) {
        auto [t,c,ok]=e;
        if(!ok) {
            // A null event cannot interrupt an exactly completed window.
            interval(before,t,t,true);
            return;
        }
        View old(before),v(after);
        int i=c.i,j=c.j;
        if(c.op==Op::charge) ++charges;
        if(c.op==Op::relax) ++relaxations;
        if(c.op==Op::join) {
            if(cross(i,j)) ++rf;
            else if(i<4) ++rr;
            else {
                first(join,t);
                ++strata[bucket(old,i,j)].joins;
                std::set<int> component{i,j};
                for(int pass=0;pass<3;pass++) for(auto edge:v.strong)
                    if(component.contains(edge.i)||component.contains(edge.j)){
                        component.insert(edge.i);component.insert(edge.j);
                    }
                int edges=0;
                for(auto edge:v.strong) edges+=component.contains(edge.i);
                if(edges==int(component.size())) ++rings;
                else if(edges==1) ++dimers;
                else if(edges==2) ++trimers;
            }
        }
        if(c.op==Op::bind && cross(i,j)) {
            first(bind,t); ++binds;
            if(!seen.emplace(i,j).second) ++rebinds;
        }
        if(c.op==Op::release && cross(i,j)) ++offs;
        if(c.op==Op::cut && intact() && ((i==0&&j==2)||(i==2&&j==1)||(i==1&&j==3))) {
            cut=t;
            transitions.emplace_back(t,"first_cut");
        }
        if(old.weak && !v.weak) transitions.emplace_back(t,"last_weak_off");
        if(old.bridges && !v.bridges) transitions.emplace_back(t,"no_bridge");
        if(old.contacts && !v.contacts) transitions.emplace_back(t,"out_of_range");
        if(tracking) {
            auto& p=candidates.back();
            bool changed=!intact() || v.path!=p.chain ||
                         (c.op==Op::join && cross(i,j));
            bool collision=v.contacts||v.bridges;
            if(p.confirmed<0 && p.away>=0 && t==p.away+1 && (collision||changed)) {
                p.end="boundary";tracking=false;
            } else if(changed) {
                if(p.confirmed<0) p.end=!intact()?"parent_cut":(v.path!=p.chain?"product_changed":"extended");
                tracking=false;
            } else if(p.confirmed>=0) {
                if(v.contacts) first(p.returnAt,t);
                if(v.weak) first(p.rebound,t);
            } else if(collision) {
                if(p.away>=0) transitions.emplace_back(t,"reset");
                p.away=-1;
            }
            if(!tracking) transitions.emplace_back(t,"version_end");
        }
        if(intact() && v.path && !old.path && c.op==Op::join && i>=4 && j>=4) {
            Candidate p{*v.path,t};
            p.priorContact=contact>=0;
            p.priorWeak=bind>=0;
            tracking=p.priorContact;
            if(!tracking) p.end="background";
            candidates.push_back(p);
            transitions.emplace_back(t,"formed");
        }
        if(tracking) {
            auto& p=candidates.back();
            if(!v.contacts && !v.bridges && p.away<0) {
                p.away=t;
                transitions.emplace_back(t,"away");
            }
            if(p.away>=0 && p.confirmed<0 && t==p.away+1) {
                p.confirmed=t;p.end="confirmed";
                transitions.emplace_back(t,"confirmed");
            }
        }
        note(v,t);
    }
    void finish(){
        if(tracking && candidates.back().confirmed<0)
            candidates.back().end=candidates.back().away<0?"still_bound":"censored";
    }
};
}
