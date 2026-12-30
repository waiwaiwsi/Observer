#pragma once
#include "b_observer.hpp"

namespace rc2 {
inline State initial(char group,int seed=0) {
    using enum Species;
    std::vector<Material> m{{0,X},{1,Y},{2,X},{3,Y}};
    World w{{{6,7,0},{8,7,0},{7,7,0},{9,7,0}},{{0,2},{2,1},{1,3}}};
    if(group=='L') return {w,m};
    m.insert(m.end(),{{4,X},{5,Y},{6,X},{7,Y}});
    if(group=='D') {
        w.p.insert(w.p.end(),{{8,8,4},{6,8,4},{9,8,4},{7,8,4}});
    } else {
        require(group=='P'||group=='N',"unknown group");
        if(group=='N') w.links.clear();
        std::mt19937_64 rng(seed);
        // Exact bounded draws, independent of standard-library shuffle choices.
        auto pick=[&](uint64_t n){
            uint64_t k;
            do {k=rng();} while(k<(-n)%n);
            return k%n;
        };
        std::vector<int> cells;
        for(int i=0;i<256;i++) if(i<118 || i>121) cells.push_back(i);
        while(w.p.size()<8) {
            auto index=pick(cells.size());
            int cell=cells[index];
            cells.erase(cells.begin()+index);
            w.p.push_back({cell%16,cell/16,int(pick(8))});
        }
    }
    return {w,m};
}
}
