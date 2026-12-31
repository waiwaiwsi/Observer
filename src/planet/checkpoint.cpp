#include "environment.hpp"
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
namespace planet {
namespace {
// Only dynamic W2 columns are stored. Recreate the same immutable world first.
std::string identity(const Config& c,const ThermalModel& m){
    std::ostringstream o;
    o<<std::setprecision(17)<<"W2-v1 "<<c.schema<<' '<<c.rules<<' '<<c.data<<' '<<c.seed<<' '
     <<c.terrainSeed()<<' '<<c.n<<' '<<c.synchronous<<' '<<m.version<<' '<<m.radiation;
    for(double x:{c.mass,c.radius,c.starMass,c.starRadius,c.luminosity,c.axis,c.ecc,c.spin,
        c.tilt,c.phase,c.rotation,c.relief,c.temperature,c.pressure,c.silicaKg,c.waterKg,c.methaneKg,
        m.rockCp,m.gasCv,m.mixedDepth,m.rockAlbedo,m.waterAlbedo,m.methaneAlbedo,
        m.infraredOpacity,m.sensible,m.surfaceConductance,m.airConductance,m.diffusivity})o<<' '<<x;
    return o.str();
}
void check(bool ok){if(!ok)throw std::invalid_argument("invalid or incompatible W2 checkpoint");}
}
void Environment::saveMatter(std::ostream& out) const{
    check(model_.matter);
    auto& w=world_;
    auto& b=ledger_;
    out<<identity(w.initial,model_)<<'\n'<<std::setprecision(std::numeric_limits<long double>::max_digits10)
       <<w.time<<' '<<paused_<<' '<<speed_<<' '<<b.substeps<<' '<<b.incident<<' '<<b.reflected
       <<' '<<b.absorbed<<' '<<b.outgoing<<' '<<b.surfaceToAir<<' '<<b.horizontalGross<<' '
       <<b.energyChange<<' '<<b.residual<<' '<<b.movedMol<<' '<<b.carriedJ<<'\n';
    for(size_t i=0;i<w.surfaceJ.size();++i){
        out<<w.surfaceJ[i];
        if(!w.airJ.empty())out<<' '<<w.airJ[i];
        if(fluid_)out<<' '<<w.mol[unsigned(fluid_->id)][i];
        out<<'\n';
    }
    out<<"END\n";
    check(out.good());
}
void Environment::restoreMatter(std::istream& in){
    // Restore into a fresh matching base so initial energy can be audited.
    check(model_.matter&&world_.time==0);
    std::string header;
    std::getline(in,header);
    check(header==identity(world_.initial,model_));
    auto next=*this;
    auto& w=next.world_;
    auto& b=next.ledger_;
    in>>w.time>>next.paused_>>next.speed_>>b.substeps>>b.incident>>b.reflected
      >>b.absorbed>>b.outgoing>>b.surfaceToAir>>b.horizontalGross>>b.energyChange
      >>b.residual>>b.movedMol>>b.carriedJ;
    check(bool(in)&&w.time>=0&&std::isfinite(w.time)&&next.speed_>0&&next.speed_<=10000);
    for(auto x:{b.incident,b.reflected,b.absorbed,b.outgoing,b.surfaceToAir,b.horizontalGross,
                b.energyChange,b.residual,b.movedMol,b.carriedJ})check(std::isfinite(x));
    long double change=0,scale=0;
    for(size_t i=0;i<w.surfaceJ.size();++i){
        auto read=[&](double& value){
            double old=value;
            in>>value;
            check(bool(in)&&value>0&&std::isfinite(value));
            change+=static_cast<long double>(value)-old;
            scale+=old;
        };
        auto& c=next.columns_[i];
        read(w.surfaceJ[i]);
        if(!w.airJ.empty()){
            read(w.airJ[i]);
            double t=w.airJ[i]/c.airCapacity;
            check(t>=90&&t<=500);
        }
        if(fluid_){
            auto& n=w.mol[unsigned(fluid_->id)][i];
            in>>n;
            next.phases_[i]=derivePhase(i,n,w.surfaceJ[i],c);
            w.liquidFraction[i]=n>0?next.phases_[i].liquid/n:0;
        }else{
            double t=w.surfaceJ[i]/c.surfaceCapacity;
            check(t>=90&&t<=500);
            next.phases_[i].kelvin=t;
        }
    }
    std::string end;
    in>>end;
    check(end=="END"&&!(in>>end));
    auto initial=world_.totals(),now=w.totals();
    for(size_t i=0;i<now.size();++i)check(std::abs(now[i]-initial[i])<=1e-11*initial[i]);
    check(std::abs(change-b.energyChange)<=1e-11L*scale&&
          std::abs(change-b.absorbed+b.outgoing-b.residual)<=1e-11L*scale);
    *this=std::move(next);
}
}
