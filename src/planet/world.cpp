#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace planet {
namespace {
// Seeded smooth value noise sampled in 3D; no face or region number enters it.
uint64_t mix(uint64_t x) {
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
double terrain(Vec p,uint64_t seed) {
    auto fade=[](double t){return t*t*(3-2*t);};
    double value=0,weight=1,total=0;
    for(int level=0;level<5;++level) {
        double f=1.75*(1<<level);
        int a=int(std::floor(f*p.x)),b=int(std::floor(f*p.y)),c=int(std::floor(f*p.z));
        double x=fade(f*p.x-a),y=fade(f*p.y-b),z=fade(f*p.z-c);
        for(int i=0;i<2;++i)for(int j=0;j<2;++j)for(int k=0;k<2;++k) {
            uint64_t key=uint64_t(a+i+64)*65536+uint64_t(b+j+64)*256+uint64_t(c+k+64);
            double sample=double(mix(seed^(key+uint64_t(level)*0x1000000))>>11)*0x1p-52-1;
            value+=weight*(i?x:1-x)*(j?y:1-y)*(k?z:1-z)*sample;
        }
        total+=weight;
        weight*=.5;
    }
    return value/total;
}
long double sum(const std::vector<double>& amounts) {
    long double total=0;
    for(double n:amounts)total+=n;
    return total;
}
// Initialize every depression below the chosen datum as a separate pool.
// No hydraulic exchange between basins is implied. W1+ must not call this to
// equalize already running inventories.
void fill(PlanetState& state,size_t slot,double kg) {
    auto& def=catalog[slot];
    const auto& bed=state.bed;
    const auto& cells=state.mesh.regions;
    std::vector<RegionId> order(bed.size());
    std::iota(order.begin(),order.end(),0);
    std::stable_sort(order.begin(),order.end(),[&](auto a,auto b){return bed[a]<bed[b];});
    long double remaining=static_cast<long double>(kg)/def.liquidDensity;
    long double area=0;
    // Walk the exact piecewise-linear volume curve, layer by layer.
    for(size_t k=0;k<order.size();k++) {
        auto i=order[k];
        area+=cells[i].area;
        if(k+1<order.size()) {
            long double span=static_cast<long double>(bed[order[k+1]])-bed[i];
            long double layer=span*area;
            if(remaining>layer) {remaining-=layer;continue;}
        }
        long double level=bed[i]+remaining/area;
        state.initialLevel=double(level);
        for(size_t j=0;j<=k;++j) {
            auto id=order[j];
            long double depth=level-bed[id];
            if(depth>.01*state.mesh.radius)throw std::invalid_argument("liquid depth exceeds thin layer");
            state.mol[slot][id]=double(depth*cells[id].area*def.liquidDensity/def.kgPerMol);
        }
        return;
    }
}
}
Amounts PlanetState::totals() const {
    Amounts result{};
    for(size_t k=0;k<catalog.size();++k)result[k]=double(sum(mol[k]));
    return result;
}
std::array<double,5> PlanetState::elements() const {
    auto stocks=totals();
    std::array<double,5> result{};
    for(size_t k=0;k<catalog.size();++k)
        for(size_t j=0;j<result.size();++j)result[j]+=stocks[k]*catalog[k].atoms[j];
    return result;
}
double PlanetState::depth(RegionId i) const {
    double volume=0;
    for(size_t k=0;k<catalog.size();++k)if(catalog[k].phase==Phase::liquid)
        volume+=mol[k].at(i)*catalog[k].kgPerMol/catalog[k].liquidDensity;
    return volume*(liquidFraction.empty()?1:liquidFraction.at(i))/mesh.regions.at(i).area;
}
double PlanetState::coverage() const {
    long double wet=0,area=0;
    for(RegionId i=0;i<bed.size();i++) {
        area+=mesh.regions[i].area;
        if(depth(i)>0)wet+=mesh.regions[i].area;
    }
    return double(wet/area);
}
PlanetState generate(const Config& c) {
    auto body=derive(c);
    PlanetState state{c,body,sphere(c.n,c.radius),0,{},{},{}};
    const auto& cells=state.mesh.regions;
    for(auto& column:state.mol)column.resize(cells.size());
    state.bed.reserve(cells.size());
    Amounts kg{c.silicaKg,body.nitrogenKg,c.waterKg,c.methaneKg};
    for(size_t i=0;i<cells.size();i++) {
        state.bed.push_back(c.relief*terrain(cells[i].normal,c.terrainSeed()));
        for(size_t k:{0u,1u})
            state.mol[k][i]=(kg[k]/catalog[k].kgPerMol)*(cells[i].area/body.area);
    }
    if(c.waterKg>0)fill(state,2,c.waterKg);
    if(c.methaneKg>0)fill(state,3,c.methaneKg);
    auto totals=state.totals();
    for(size_t k=0;k<kg.size();k++) {
        double actual=totals[k]*catalog[k].kgPerMol;
        if(!std::isfinite(actual)||std::abs(actual-kg[k])>1e-11*kg[k])
            throw std::invalid_argument("inventory cannot be resolved at this numerical precision");
    }
    return state;
}
}
