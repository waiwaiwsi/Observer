#include "observer.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace planet {
Session::Session(const Config& c):sim_(c,ThermalModel{.matter=true}){}
std::shared_ptr<const Snapshot> Session::snapshot() const{
    auto& w=sim_.state();
    auto out=std::make_shared<Snapshot>();
    out->star=sim_.sun();out->config=w.initial;out->seconds=w.time;out->ledger=sim_.ledger();
    out->cells.reserve(w.bed.size());
    for(RegionId i=0;i<w.bed.size();++i){
        Observation cell{w.mesh.regions[i].normal,w.bed[i],w.depth(i),w.mesh.regions[i].area,
                         sim_.column(i).pressurePa,sim_.read(i),sim_.phase(i),{}};
        for(size_t k=0;k<catalog.size();++k)cell.mol[k]=w.mol[k][i];
        out->cells.push_back(cell);
    }
    return out;
}
Sample Session::sample(RegionId id,const std::vector<EdgeFlow>* flows) const{
    auto& w=sim_.state();
    Sample s{w.time,sim_.read(id).surfaceK,{}};
    for(size_t k=0;k<catalog.size();++k)s.mol[k]=w.mol[k][id];
    if(flows)for(int j=0;j<4;++j){
        auto k=w.mesh.regions[id].edges[j];
        auto f=(*flows)[k];
        if(w.mesh.edges[k].b==id)std::swap(f.forward,f.reverse);
        s.outgoing[j]=f.forward;s.incoming[j]=f.reverse;
    }
    return s;
}
void Session::mark(RegionId id){
    if(tracks_.contains(id))return;
    if(count_>=maxSamples)throw std::length_error("history full");
    tracks_.emplace(id,std::vector<Sample>{sample(id,nullptr)});
    ++count_;
}
void Session::speed(unsigned rate){
    if(rate!=1&&rate!=2&&rate!=4&&rate!=8)throw std::invalid_argument("invalid rate");
    rate_=rate;
}
void Session::step(){
    if(!hasHistorySpace(1))throw std::length_error("history full");
    // Allocate before the physical commit. Never drop a marked sample on overflow.
    // Every future step appends to every track, including late additions.
    // Do not request more new slots per track than we can still fill.
    const size_t remaining=tracks_.empty()?0:(maxSamples-count_)/tracks_.size();
    for(auto& [id,v]:tracks_)if(v.size()==v.capacity())
        v.reserve(v.size()+std::min(v.size(),remaining));
    std::vector<EdgeFlow> flows;
    sim_.step(dt,tracks_.empty()?nullptr:&flows);
    for(auto& [id,v]:tracks_)v.push_back(sample(id,&flows));
    count_+=tracks_.size();
}
void Session::tick(){
    if(paused_)return;
    // A capacity rejection must not commit a prefix of a scheduled batch.
    if(!hasHistorySpace(rate_))throw std::length_error("history full");
    for(unsigned i=0;i<rate_;++i)step();
}
RegionId locate(Vec p,int n){
    auto [x,y,z]=p;
    double r=std::max({std::abs(x),std::abs(y),std::abs(z)});
    if(!(r>0&&std::isfinite(x+y+z)&&n>0&&n<=128))throw std::invalid_argument("direction");
    auto id=[&](int face,double u,double v){
        auto index=[&](double a){return std::clamp(int((1+a/r)*n*.5),0,n-1);};
        return RegionId((face*n+index(v))*n+index(u));
    };
    if(std::abs(x)==r)return x>0?id(0,y,z):id(1,-y,z);
    if(std::abs(y)==r)return y>0?id(2,-x,z):id(3,x,z);
    return z>0?id(4,x,y):id(5,x,-y);
}
}
