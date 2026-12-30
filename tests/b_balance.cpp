#include "chemistry.hpp"
#include <iostream>
#include <map>
#include <set>
using namespace chemistry;
using enum Species;

// Independent two-particle state encoding: absolute grid positions and
// orientations, activation bits and three possible typed edges.
int key(const State& s) {
    int k=0;
    for(auto [x,y,a]:s.w.p) k=k*128+32*mod(x,4)+8*mod(y,4)+mod(a,8);
    int mask=s.inv.units[0].active+2*s.inv.units[1].active;
    for(auto e:s.w.links) mask|=e.weak?16:(e.i?8:4);
    return k*32+mask;
}
using Edges=std::map<int,double>;
struct Row {double weight; Edges edges;};
using Graph=std::map<int,Row>;
bool balanced(const Graph& graph) {
    std::map<int,double> residual;
    for(auto& [i,row]:graph) for(auto [j,r]:row.edges) {
        auto it=graph.find(j);
        if(it==graph.end() || !it->second.edges.contains(i)) return false;
        double out=row.weight*r,in=it->second.weight*it->second.edges.at(i);
        if(std::abs(out-in)>1e-12) return false;
        residual[i]+=in-out;
    }
    for(auto [i,r]:residual) if(std::abs(r)>1e-12) return false;
    return true;
}
void enumerate(bool joint,bool unlike) {
    Graph graph;
    size_t edges=0;
    int dual=0;
    for(int a=0;a<(joint?16:1);a++) for(int b=0;b<16;b++) if(a!=b)
    for(int u=0;u<8;u++) for(int v=0;v<8;v++) {
        // Table of compass offsets, independent of World::fits and atan2.
        constexpr int dx[]={1,1,0,-1,-1,-1,0,1},dy[]={0,1,1,1,0,-1,-1,-1};
        int dir=-1;
        for(int k=0;k<8;k++) if((a/4+dx[k]+4)%4==b/4 && (a%4+dy[k]+4)%4==b%4) dir=k;
        auto faces=[&](int angle,int target){return dir>=0 && (angle-target+17)%8<=2;};
        bool ab=faces(u,dir)&&faces(v,dir);
        bool ba=faces(u,dir+4)&&faces(v,dir+4);
        bool weak=faces(u+2,dir)&&faces(v+2,dir+4);
        for(int m=0;m<32;m++) {
            if((m&4)&&(!ab||(m&1))) continue;
            if((m&8)&&(!ba||(m&2))) continue;
            if((m&16)&&!weak) continue;
            World w{{{a/4,a%4,u},{b/4,b%4,v}},{},4};
            if(m&4) w.links.push_back({0,1});
            if(m&8) w.links.push_back({1,0});
            if(m&16) w.links.push_back({0,1,true});
            if(w.links.size()==2) ++dual;
            State s(w,{{0,X,bool(m&1)},{1,unlike?Y:X,bool(m&2)}});
            int i=key(s),h=unlike?2:1;
            int energy=bool(m&1)+bool(m&2)-bool(m&12)-h*bool(m&16);
            require(s.energy()==energy,"energy table");
            Row row{std::ldexp(1.,-energy),{}};
            Edges expected,actual;
            // Hand transition table: destination mask and directed rate.
            for(int bit:{1,2}) {
                if(m&(bit*4)) expected[(m^(bit*4))|bit]=1;
                else {
                    expected[m^bit]=(m&bit)?2:1;
                    if((m&bit) && (bit==1?ab:ba)) expected[(m^bit)|(bit*4)]=4;
                }
            }
            if(weak) expected[m^16]=(m&16)?1:1<<h;
            int blocks=0;
            for(auto c:s.channels()) {
                bool motion=c.op==Op::move;
                if(motion && c.motion.ids.size()==2) {
                    require(c.rate==.125,"block rate"); ++blocks;
                }
                if(!joint && motion) continue;
                State next=s;
                if(!next.commit(c,1)) continue;
                int j=key(next);
                if(!motion) actual[j%32]+=c.rate;
                row.edges[j]+=c.rate;
            }
            require(blocks==(w.links.empty()?0:4),"component frequency");
            require(actual==expected,"chemical table");
            edges+=row.edges.size();
            require(graph.emplace(i,std::move(row)).second,"duplicate state");
        }
    }
    require(dual && balanced(graph),"detailed balance");
    std::cout<<"joint="<<joint<<" unlike="<<unlike<<" states="<<graph.size()
             <<" edges="<<edges<<" dual="<<dual<<" residual<=1e-12\n";
    auto& row=graph.begin()->second.edges;
    row.erase(row.begin());
    require(!balanced(graph),"deleted reverse not detected");
}
int main() try {
    for(bool unlike:{false,true}) {
        enumerate(false,unlike);
        enumerate(true,unlike);
    }
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
