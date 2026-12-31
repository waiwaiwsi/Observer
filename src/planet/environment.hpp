#pragma once
#include "sun.hpp"
#include "matter.hpp"
#include <iosfwd>
#include <cstddef>

namespace planet {
// W1 effective coefficients, not spectroscopic data. No phase conversion.
struct ThermalModel {
    unsigned version=1;
    double rockCp=750,gasCv=740; // J/(kg K)
    double mixedDepth=1; // m; remaining liquid is thermally isolated
    double rockAlbedo=.25,waterAlbedo=.08,methaneAlbedo=.12;
    double infraredOpacity=8e-5; // m^2/kg
    double sensible=6; // W/(m^2 K), scaled by column mass
    double surfaceConductance=2e8,airConductance=2e10; // W/K per unit arc ratio
    bool radiation=true;
    bool matter=false;
    double diffusivity=1e6; // effective liquid column smoothing, m^2/s
};
struct Column {
    double surfaceCapacity,airCapacity; // J/K
    double albedo,emissivity,exchange,pressurePa;
    bool operator==(const Column&) const = default;
};
struct Ledger {
    long double incident=0,reflected=0,absorbed=0,outgoing=0;
    long double surfaceToAir=0,horizontalGross=0,energyChange=0,residual=0;
    uint64_t substeps=0;
    long double movedMol=0,carriedJ=0;
    bool operator==(const Ledger&) const = default;
};
struct Reading {
    double incident,absorbed,outgoing,surfaceK;
    std::optional<double> airK;
};
struct EdgeFlow { double forward=0,reverse=0; }; // mol, a->b and b->a
class Environment {
    PlanetState world_;
    ThermalModel model_;
    std::vector<Column> columns_;
    std::vector<double> edgeFactor_,weight_;
    Ledger ledger_;
    std::vector<Partition> phases_;
    const Fluid* fluid_=nullptr;
    Partition derivePhase(size_t,double,double,Column&) const;
    double maxSeconds_;
    bool paused_=false;
    unsigned speed_=1;
    void integrate(double end,std::vector<EdgeFlow>* flows);
public:
    explicit Environment(const Config&,ThermalModel model={},const std::vector<double>& dryInitialK={});
    const PlanetState& state() const {return world_;}
    const Column& column(RegionId id) const {return columns_.at(id);}
    const Ledger& ledger() const {return ledger_;}
    Sun sun() const {return illumination(world_.initial,world_.body,world_.time);}
    Reading read(RegionId id) const;
    const Partition& phase(RegionId i) const{return phases_.at(i);}
    void saveMatter(std::ostream&) const;
    void restoreMatter(std::istream&);
    void pause(bool value){paused_=value;}
    void speed(unsigned steps);
    // Manual steps ignore pause. Tick is a scheduler action, not a render callback.
    void step(double seconds,std::vector<EdgeFlow>* flows=nullptr);
    void tick(double seconds);
};
}
