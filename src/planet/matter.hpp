#pragma once
#include "world.hpp"
namespace planet {
// W2-v1, pure isobaric cells. Liquid sensible enthalpy origin h_l=C_l*T.
// Solid and vapour offsets are fixed by coexistence, never added again as heat.
struct Fluid {
    Species id;
    double pressure,low,high,melt,boil,cpSolid,cpLiquid,cpGas,fusion,vaporization;
    bool operator==(const Fluid&) const = default;
};
const Fluid& fluid(Species,double pressure);
struct Partition {
    double kelvin,solid,liquid,vapour,capacity; // K, mol, mol, mol, J/K
    bool operator==(const Partition&) const = default;
};
Partition resolve(const Fluid&,double rockCapacity,double mol,double joules);
struct Oxygen {
    double atoms,molecules,kelvin; // mol O, mol O2, K
    double enthalpy() const;
    Oxygen equilibrium(double pressurePa) const;
};
}
