#pragma once
#include "m0.hpp"
#include <algorithm>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>

namespace m0 {
// A versioned journal. Restore by replaying and verifying each event.
struct Journal {
    int n;
    uint64_t seed;
    std::vector<Record> log;
    std::string save() const {
        std::ostringstream s;
        s<<"M0v1 "<<n<<' '<<seed<<' '<<log.size()<<'\n'<<std::setprecision(17);
        for(auto r:log) {
            auto e=r.event;
            s<<r.driven<<' '<<r.t<<' '<<e.kind<<' '<<e.a<<' '<<e.b<<' '
             <<e.rate<<' '<<r.heat<<' '<<r.work<<'\n';
        }
        return s.str();
    }
    static Vessel restore(std::istream& s) {
        int size; uint64_t key,count; std::string version;
        require(bool(s>>version>>size>>key>>count) && version=="M0v1","header");
        Vessel v(size,key);
        for(uint64_t i=0;i<count;++i) {
            Record r{}; int k;
            require(bool(s>>r.driven>>r.t>>k>>r.event.a>>r.event.b
                >>r.event.rate>>r.heat>>r.work) && k>=0 && k<=6,"record");
            r.event.kind=Kind(k);
            if(v.step(r.driven)!=r) throw std::runtime_error("divergence #"+std::to_string(i));
        }
        s>>std::ws;
        require(s.eof(),"trailing data");
        return v;
    }
};

// Synthetic observer fixtures only. Object versions have immutable constituent IDs.
// A contact is (template material ID, incoming material ID), not a parent edge.
struct Attempt {
    int parent, child;
    double contact, formed, detached, checked;
    double minGap; // minimum image distance during the independent interval
    std::vector<std::pair<int,int>> contacts;
};
struct History {
    std::map<int,std::set<int>> members;
    std::map<int,std::vector<int>> owners, children;
    std::set<int> extinct, marked;
    std::map<int,double> ready;

    void transfer(int particle,int from,int to) {
        require(from!=to && members.contains(from) && members.contains(to)
                && members.at(from).contains(particle),"wrong owner");
        for(auto& [id,units]:members)
            require(id==from || !units.contains(particle),"duplicate identity");
        auto& path=owners[particle];
        if(path.empty()) path.push_back(from);
        require(path.back()==from,"stale transfer");
        members.at(from).erase(particle);
        members.at(to).insert(particle);
        path.push_back(to);
    }

    // Snapshot of observer state, independent of the physical journal.
    std::string save() const {
        std::ostringstream out;
        out<<"history1\n"<<std::setprecision(17);
        for(auto& [id,units]:members) {
            // An empty object has no M rows but still owns its identity.
            if(units.empty()) out<<"O "<<id<<"\n";
            for(int p:units) out<<"M "<<id<<" "<<p<<"\n";
        }
        for(auto& [p,path]:owners) for(int id:path) out<<"P "<<p<<" "<<id<<"\n";
        for(auto& [id,kids]:children) for(int k:kids) out<<"C "<<id<<" "<<k<<"\n";
        for(auto& [id,t]:ready) out<<"R "<<id<<" "<<t<<"\n";
        for(int id:extinct) out<<"E "<<id<<"\n";
        for(int id:marked) out<<"L "<<id<<"\n";
        return out.str()+"end\n";
    }
    static History restore(const std::string& bytes) {
        std::istringstream in(bytes);
        History h;
        std::string tag;
        require(bool(in>>tag) && tag=="history1","history version");
        while(in>>tag && tag!="end") {
            int id,x;
            require(bool(in>>id),"history id");
            if(tag=="O") h.members.try_emplace(id);
            else if(tag=="E") h.extinct.insert(id);
            else if(tag=="L") h.marked.insert(id);
            else if(tag=="R") in>>h.ready[id];
            else {
                require(bool(in>>x),"history edge");
                if(tag=="M") h.members[id].insert(x);
                else if(tag=="P") h.owners[id].push_back(x);
                else if(tag=="C") h.children[id].push_back(x);
                else throw std::runtime_error("unknown history tag");
            }
        }
        require(h.save()==bytes,"incomplete history");
        return h;
    }

    bool observe(const Attempt& e) {
        auto& a=members.at(e.parent);
        auto& b=members.at(e.child);
        if(!(ready.contains(e.parent) && ready.at(e.parent)<=e.contact &&
             e.contact<e.formed && e.formed<e.detached &&
             e.checked-e.detached>=1 && e.minGap>1) ||
             ready.contains(e.child) || extinct.contains(e.parent) ||
             extinct.contains(e.child)) return false;
        for(int x:b) if(a.contains(x)) return false;
        std::set<int> left,right;
        for(auto [i,j]:e.contacts) if(a.contains(i) && b.contains(j)) {
            left.insert(i); right.insert(j);
        }
        if(left.size()<2 || right.size()<2) return false;
        children[e.parent].push_back(e.child);
        ready[e.child]=e.checked;
        return true;
    }
    std::set<int> descendants(int id) const {
        std::set<int> out;
        std::vector<int> queue{id};
        while(!queue.empty()) {
            int x=queue.back(); queue.pop_back();
            if(children.contains(x)) for(int y:children.at(x))
                if(out.insert(y).second) queue.push_back(y);
        }
        return out;
    }
};
}
