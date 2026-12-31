#pragma once
#include "mesh.hpp"
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace planet {
enum class Species : unsigned { silica, nitrogen, water, methane };
enum class Phase { solid, gas, liquid };
enum class Reservoir { substrate, atmosphere, surface };
struct Definition {
    std::string_view formula;
    Phase phase;
    Reservoir reservoir;
    std::array<int,5> atoms; // H C N O Si
    double kgPerMol;
    double liquidDensity; // kg/m^3 at exactly the initialization anchor, 0 if N/A
    double liquidK;
};
inline constexpr std::array<Definition,4> catalog{{
    {"SiO2",Phase::solid,Reservoir::substrate,{0,0,0,2,1},.060083,0,0},
    {"N2",Phase::gas,Reservoir::atmosphere,{0,0,2,0,0},.028014,0,0},
    {"H2O",Phase::liquid,Reservoir::surface,{2,0,0,1,0},.018015,998.21,293.15},
    {"CH4",Phase::liquid,Reservoir::surface,{4,1,0,0,0},.016043,438.94,100}
}};
using Amounts=std::array<double,catalog.size()>;
inline constexpr std::array<std::string_view,17> fields{
    "mass","radius","star_mass","star_radius","luminosity","axis","ecc","spin",
    "tilt","phase","rotation","relief","temperature","pressure","silica","water","methane"};
struct Config {
    uint64_t seed=1;
    std::optional<uint64_t> lockedTerrainSeed;
    uint64_t terrainSeed() const {return lockedTerrainSeed.value_or(seed);}
    unsigned schema=1,rules=1,data=1;
    int n=64;
    // SI. Input masses include the accounted surface stocks, not additive to them.
    double mass=5.9722e24,radius=6371000,starMass=1.98847e30,starRadius=6.957e8;
    double luminosity=3.828e26,axis=149597870700.,ecc=.0167;
    double spin=86164,tilt=.4091,phase=0,rotation=0; // signed period (s), angles (rad)
    double relief=3000,temperature=293.15,pressure=0,silicaKg=5e18;
    double waterKg=0,methaneKg=0;
    bool synchronous=false;
    // Optional derived inputs are constraints, never another source of mass.
    std::optional<double> gravity,orbitalPeriod,nitrogenKg;
    std::set<std::string> locked;
    unsigned processes=0; // W0 has no running physics
    bool operator==(const Config&) const = default;
};
struct Derived {
    double gravity,density,orbitalPeriod,spinSeconds,periapsis,area,nitrogenKg;
    bool operator==(const Derived&) const = default;
};
struct PlanetState {
    Config initial;
    Derived body;
    Mesh mesh;
    double time=0;
    std::vector<double> bed;
    std::array<std::vector<double>,catalog.size()> mol;
    std::optional<double> initialLevel;
    // Empty until W1 initialization. A vacuum has no air-energy column.
    std::vector<double> surfaceJ{},airJ{};
    unsigned runningProcesses=0;
    std::vector<double> liquidFraction{}; // derived W2 cache, not a second inventory
    Amounts totals() const;
    std::array<double,5> elements() const;
    double depth(RegionId id) const;
    double coverage() const;
    bool operator==(const PlanetState&) const = default;
};
Config preset(std::string_view name);
void edit(Config& c,std::string_view field,double value);
void lock(Config& c,std::string_view field,bool on=true);
Config reroll(const Config& c,uint64_t newSeed);
Derived derive(const Config& c);
PlanetState generate(const Config& c);
}
