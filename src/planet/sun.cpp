#include "sun.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace planet {
namespace {
constexpr double turn=2*std::numbers::pi;
double angle(double start,double period,double t) {
    return std::remainder(start+turn*std::remainder(t,period)/period,turn);
}
double eccentricAnomaly(double m,double e) {
    if(e==0 || m==0)return m;
    // E - e sin E is strictly increasing. Safeguard Newton near periapsis.
    double lo=-std::numbers::pi,hi=std::numbers::pi,x=m;
    for(int k=0;k<64;++k) {
        double f=x-e*std::sin(x)-m;
        if(std::abs(f)<1e-15)return x;
        if(f>0)hi=x;else lo=x;
        double y=x-f/(1-e*std::cos(x));
        x=(y>lo&&y<hi)?y:(lo+hi)*.5;
    }
    throw std::runtime_error("Kepler solve failed");
}
}
Sun illumination(const Config& c,const Derived& body,double seconds) {
    if(!std::isfinite(seconds)||seconds<0)throw std::invalid_argument("invalid orbital time");
    double m=angle(c.phase,body.orbitalPeriod,seconds);
    double E=eccentricAnomaly(m,c.ecc);
    double ratio=1-c.ecc*std::cos(E),r=c.axis*ratio;
    double cf=(std::cos(E)-c.ecc)/ratio;
    double sf=std::sqrt((1-c.ecc)*(1+c.ecc))*std::sin(E)/ratio;
    // Equinox at periapsis by convention. Rotate orbital plane about x,
    // then transform to the body frame using the signed sidereal period.
    double theta=angle(c.rotation,body.spinSeconds,seconds);
    double x=cf,y=sf*std::cos(c.tilt),z=sf*std::sin(c.tilt);
    return {{x*std::cos(theta)+y*std::sin(theta),
             y*std::cos(theta)-x*std::sin(theta),z},r,c.luminosity/(2*turn*r*r)};
}
double Sun::incident(Vec n) const {
    double mu=n.x*direction.x+n.y*direction.y+n.z*direction.z;
    return normalFlux*std::max(0.,mu);
}
double Sun::interceptedPower(double radius) const {
    return std::numbers::pi*radius*radius*normalFlux;
}
}
