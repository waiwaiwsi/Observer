#pragma once
#include "world.hpp"

namespace planet {
// Direction from the planet towards the star, in rotating surface coordinates.
struct Sun {
    Vec direction;
    double distanceM,normalFlux;
    double incident(Vec normal) const;
    double interceptedPower(double radius) const;
};
Sun illumination(const Config& c,const Derived& body,double seconds);
}
