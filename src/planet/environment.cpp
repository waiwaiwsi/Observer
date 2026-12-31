#include "environment.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace planet {
namespace {
constexpr double sigma=5.670374419e-8;
double thermalFlux(double t){return sigma*(t*t)*(t*t);}
void require(bool ok,const char* message){if(!ok)throw std::invalid_argument(message);}
void temperature(double t) {
    if(!(t>=90&&t<=500))throw std::domain_error("W1 effective temperature outside 90..500 K; step not committed");
}
Column makeColumn(const PlanetState& w,RegionId i,const ThermalModel& m) {
    double area=w.mesh.regions[i].area;
    auto kg=[&](Species sp){
        auto k=static_cast<size_t>(sp);
        return w.mol[k][i]*catalog[k].kgPerMol;
    };
    double gas=kg(Species::nitrogen);
    double capacity=kg(Species::silica)*m.rockCp;
    double albedo=m.rockAlbedo;
    // Fixed-phase sensible proxy. Cp at the W0 liquid anchors in J/(mol K).
    for(auto sp:{Species::water,Species::methane}) {
        auto k=static_cast<size_t>(sp);
        if(w.mol[k][i]==0)continue;
        double activeMol=std::min(w.mol[k][i],area*m.mixedDepth*catalog[k].liquidDensity/catalog[k].kgPerMol);
        capacity+=activeMol*(sp==Species::water?75.377:54.672);
        albedo=sp==Species::water?m.waterAlbedo:m.methaneAlbedo;
    }
    require(capacity>0&&std::isfinite(capacity),"surface requires a finite heat reservoir in every region");
    double massPerArea=gas/area;
    double eps=-std::expm1(-m.infraredOpacity*massPerArea);
    double exchange=area*m.sensible*std::min(1.,massPerArea/10000.);
    return {capacity,gas*m.gasCv,albedo,eps,exchange,massPerArea*w.body.gravity};
}
Reading sample(const Sun& sun,const Region& cell,const Column& c,double ts,double ta,bool radiation) {
    double q=sun.incident(cell.normal);
    return {q,radiation?q*(1-c.albedo):0,
        radiation?(1-c.emissivity)*thermalFlux(ts)+c.emissivity*thermalFlux(ta):0,
        ts,c.airCapacity>0?std::optional<double>(ta):std::nullopt};
}
}
Environment::Environment(const Config& c,ThermalModel model,const std::vector<double>& dryInitialK):
    world_(generate(c)),model_(model) {
    require(model.version==1,"unknown W1 model");
    for(double x:{model.rockCp,model.gasCv,model.mixedDepth})
        require(x>0&&std::isfinite(x),"invalid heat capacity or depth");
    for(double x:{model.rockAlbedo,model.waterAlbedo,model.methaneAlbedo})
        require(x>=0&&x<=1,"albedo outside [0,1]");
    for(double x:{model.infraredOpacity,model.sensible,model.surfaceConductance,model.airConductance})
        require(x>=0&&std::isfinite(x),"invalid transfer coefficient");
    auto& w=world_;
    const auto n=w.mesh.regions.size();
    require(dryInitialK.empty()||(dryInitialK.size()==n&&c.waterKg==0&&c.methaneKg==0),
            "temperature field requires a dry surface and one value per region");
    columns_.reserve(n);
    weight_.resize(n);
    for(RegionId i=0;i<n;++i) {
        auto col=makeColumn(w,i,model);
        double initial=dryInitialK.empty()?c.temperature:dryInitialK[i];
        temperature(initial);
        double s=col.surfaceCapacity*initial,a=col.airCapacity*c.temperature;
        require(std::isfinite(s)&&std::isfinite(a)&&s>0,"invalid initial energy");
        w.surfaceJ.push_back(s);
        if(a>0)w.airJ.push_back(a);
        columns_.push_back(col);
    }
    require(w.airJ.empty()||w.airJ.size()==n,"unsupported partial atmospheric columns");
    // W0 distributes a uniform nitrogen column. Transport vanishes with it.
    model_.airConductance*=std::min(1.,columns_.front().pressurePa/w.body.gravity/10000.);
    w.runningProcesses=(model.radiation?1u:0u)|(!w.airJ.empty()?2u:0u)|
        ((model.surfaceConductance>0||(!w.airJ.empty()&&model.airConductance>0))?4u:0u);
    for(auto& edge:w.mesh.edges) {
        double k=edge.length/edge.distance;
        edgeFactor_.push_back(k);
        weight_[edge.a]+=k;weight_[edge.b]+=k;
    }
    // Bound the fastest apparent angular motion, including eccentric periapsis.
    double fastest=std::sqrt(1+c.ecc)/std::pow(1-c.ecc,1.5)/w.body.orbitalPeriod;
    maxSeconds_=std::min(3600.,1/(24*(1/std::abs(c.spin)+fastest)));
}
Reading Environment::read(RegionId i) const {
    auto& w=world_;
    auto& col=columns_.at(i);
    return sample(sun(),w.mesh.regions[i],col,w.surfaceJ[i]/col.surfaceCapacity,
                  w.airJ.empty()?0:w.airJ[i]/col.airCapacity,model_.radiation);
}
void Environment::speed(unsigned steps) {
    require(steps>0&&steps<=10000,"speed must be 1..10000");
    speed_=steps;
}
void Environment::tick(double seconds) {
    if(!paused_)for(unsigned i=0;i<speed_;++i)step(seconds);
}
void Environment::step(double seconds) {
    require(seconds>0&&seconds<=86400&&std::isfinite(seconds),"step must be in (0,86400] seconds");
    double end=world_.time+seconds;
    require(end>world_.time,"time resolution exhausted");
    integrate(end);
}
void Environment::integrate(double end) {
    // Commit the entire requested step or none of it. Only these energy
    // columns, the physical clock and ledger may change; mol remains frozen.
    auto& w=world_;
    const auto& m=model_;
    const auto& cells=w.mesh.regions;
    auto surface=w.surfaceJ,air=w.airJ;
    auto book=ledger_;
    double now=w.time;
    const bool gas=!air.empty();
    std::vector<double> ts(cells.size()),ta(cells.size()),ds(cells.size()),da(cells.size());
    while(now<end) {
        double dt=std::min(maxSeconds_,end-now);
        for(size_t i=0;i<cells.size();++i) {
            auto& c=columns_[i];
            ts[i]=surface[i]/c.surfaceCapacity;
            temperature(ts[i]);
            if(gas){ta[i]=air[i]/c.airCapacity;temperature(ta[i]);}
            // Local diagonal loss Jacobian with explicit safety margin.
            double loss=c.exchange+weight_[i]*m.surfaceConductance;
            if(m.radiation)loss+=4*cells[i].area*thermalFlux(ts[i])/ts[i];
            if(loss>0)dt=std::min(dt,.25*c.surfaceCapacity/loss);
            if(gas) {
                loss=c.exchange+weight_[i]*m.airConductance;
                if(m.radiation)loss+=8*cells[i].area*c.emissivity*thermalFlux(ta[i])/ta[i];
                if(loss>0)dt=std::min(dt,.25*c.airCapacity/loss);
            }
        }
        if(!(now+dt>now)||book.substeps-ledger_.substeps>=100000)
            throw std::domain_error("stiff W1 configuration; step not committed");
        const auto star=illumination(w.initial,w.body,now+.5*dt);
        long double external=0,actual=0;
        for(size_t i=0;i<cells.size();++i) {
            const Column& c=columns_[i];
            auto r=sample(star,cells[i],c,ts[i],ta[i],m.radiation);
            double areaTime=cells[i].area*dt;
            double in=m.radiation?r.incident*areaTime:0;
            double absorbed=r.absorbed*areaTime;
            double outgoing=r.outgoing*areaTime;
            // Net surface-to-air transfer: captured longwave minus downward
            // emission plus sensible heat. Upward air emission escapes.
            double internal=c.exchange*(ts[i]-ta[i])*dt;
            double toSpace=0;
            if(m.radiation&&gas) {
                double down=c.emissivity*thermalFlux(ta[i])*areaTime;
                internal+=c.emissivity*thermalFlux(ts[i])*areaTime-down;
                toSpace=down;
            }
            ds[i]=absorbed-(outgoing-toSpace)-internal;
            da[i]=internal-toSpace;
            book.incident+=in;book.reflected+=in-absorbed;
            book.absorbed+=absorbed;book.outgoing+=outgoing;
            book.surfaceToAir+=internal;
            external+=static_cast<long double>(absorbed)-outgoing;
        }
        for(size_t k=0;k<w.mesh.edges.size();++k) {
            auto& e=w.mesh.edges[k];
            auto transfer=[&](double conductance,const auto& t,auto& delta) {
                double q=dt*conductance*edgeFactor_[k]*(t[e.a]-t[e.b]);
                delta[e.a]-=q;delta[e.b]+=q;
                book.horizontalGross+=std::abs(q);
            };
            transfer(m.surfaceConductance,ts,ds);
            if(gas)transfer(m.airConductance,ta,da);
        }
        for(size_t i=0;i<cells.size();++i) {
            auto apply=[&](double& joules,double delta,double capacity) {
                double old=joules;
                joules+=delta;
                temperature(joules/capacity);
                actual+=static_cast<long double>(joules)-old;
            };
            apply(surface[i],ds[i],columns_[i].surfaceCapacity);
            if(gas)apply(air[i],da[i],columns_[i].airCapacity);
        }
        book.energyChange+=actual;
        book.residual+=actual-external;
        ++book.substeps;
        now+=dt;
    }
    w.surfaceJ.swap(surface);w.airJ.swap(air);
    w.time=end;
    ledger_=book;
}
}
