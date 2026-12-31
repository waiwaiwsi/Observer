#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>

namespace planet {
namespace {
using std::numbers::pi;
constexpr double G=6.67430e-11;
constexpr std::array<double Config::*,fields.size()> members{
    &Config::mass,&Config::radius,&Config::starMass,&Config::starRadius,&Config::luminosity,
    &Config::axis,&Config::ecc,&Config::spin,&Config::tilt,&Config::phase,&Config::rotation,
    &Config::relief,&Config::temperature,&Config::pressure,&Config::silicaKg,&Config::waterKg,&Config::methaneKg};
size_t index(std::string_view key) {
    auto it=std::find(fields.begin(),fields.end(),key);
    if(it==fields.end())throw std::invalid_argument("unknown field: "+std::string(key));
    return it-fields.begin();
}
void valid(bool ok,const char* why){if(!ok)throw std::invalid_argument(why);}
void matches(std::optional<double> requested,double actual,const char* why) {
    if(requested)valid(std::isfinite(*requested) && *requested>=0 &&
        std::abs(*requested-actual)<=1e-10*actual,why);
}
}
Config preset(std::string_view name) {
    Config c;
    if(name=="dry") c.seed=101;
    else if(name=="wet") {c.seed=202;c.pressure=1e5;c.waterKg=7e19;}
    else if(name=="ocean"){c.seed=303;c.pressure=1e5;c.waterKg=2e21;c.relief=750;}
    else if(name=="methane"){
        c.seed=404;c.pressure=1e5;c.methaneKg=4e19;c.temperature=100;c.axis*=9;
    } else throw std::invalid_argument("expected dry, wet, ocean or methane");
    return c;
}
void lock(Config& c,std::string_view field,bool on) {
    if(field=="terrain") {
        if(on)c.lockedTerrainSeed=c.terrainSeed();
        else c.lockedTerrainSeed.reset();
    } else (void)index(field);
    if(on)c.locked.emplace(field);
    else c.locked.erase(std::string(field));
}
void edit(Config& c,std::string_view field,double v) {
    valid(!c.locked.contains(std::string(field)),"unlock field before editing");
    valid(std::isfinite(v),"nonfinite input");
    c.*members[index(field)]=v;
}
Derived derive(const Config& c) {
    valid(c.schema==1&&c.rules==1&&c.data==1,"unsupported schema/rules/data version");
    valid(c.processes==0,"W0 supports initialization only");
    valid(c.locked.contains("terrain")==c.lockedTerrainSeed.has_value(),"inconsistent terrain lock");
    for(auto& key:c.locked)if(key!="terrain")(void)index(key);
    valid(c.n>=1&&c.n<=128,"N outside 1..128");
    for(auto ptr:members)valid(std::isfinite(c.*ptr),"nonfinite parameter");
    valid(c.radius>=1e6&&c.radius<=1.5e7&&c.mass>0,"unsupported rock body mass/radius");
    double area=4*pi*c.radius*c.radius;
    double density=3*c.mass/(area*c.radius),g=G*c.mass/(c.radius*c.radius);
    valid(density>=2000&&density<=9000,"bulk density outside rocky envelope");
    valid(c.starMass>=1e29&&c.starMass<=1e31&&c.starRadius>=1e7&&c.starRadius<=1e10
        &&c.luminosity>=1e22&&c.luminosity<=1e30,"unsupported star");
    valid(c.axis>0&&c.axis<=1e14&&c.ecc>=0&&c.ecc<1,"expected bound orbit");
    double peri=c.axis*(1-c.ecc);
    valid(peri>c.starRadius+c.radius+c.relief,"periapsis intersects star");
    double period=2*pi*std::sqrt(c.axis*c.axis*c.axis/(G*(c.starMass+c.mass)));
    valid(c.tilt>=0&&c.tilt<=pi&&c.phase>=0&&c.phase<2*pi&&c.rotation>=0&&c.rotation<2*pi,
          "angles must be radians within range");
    valid(!c.synchronous||(c.ecc==0&&c.tilt==0),"synchronous mode needs circular orbit and zero tilt");
    if(c.synchronous)matches(c.spin,period,"spin conflicts with synchronous orbit");
    valid(c.spin!=0 && std::pow(2*pi/c.spin,2)*c.radius<.1*g,"spin outside spherical approximation");
    valid(c.relief>=0&&c.relief<=.01*c.radius,"relief outside 0..1% of radius");
    valid(c.temperature>=90&&c.temperature<=500,"initial temperature outside 90..500 K");
    valid(c.pressure>=0&&c.pressure<=2e5,"unsupported pressure outside 0..200000 Pa");
    valid(c.waterKg>=0&&c.methaneKg>=0&&c.silicaKg>=0,"negative inventory");
    valid(!(c.waterKg>0&&c.methaneKg>0),"mixed liquids unsupported");
    if(c.waterKg>0||c.methaneKg>0) {
        auto& liquid=catalog[c.waterKg>0?2:3];
        valid(c.pressure==1e5&&c.temperature==liquid.liquidK,
              "liquid anchor requires 100000 Pa and H2O 293.15 K or CH4 100 K");
    }
    double gas=c.pressure*area/g;
    valid(gas<=.0001*c.mass && gas+c.silicaKg+c.waterKg+c.methaneKg<=.01*c.mass,
          "surface stocks outside thin-shell mass range");
    matches(c.gravity,g,"gravity conflicts with mass/radius");
    matches(c.orbitalPeriod,period,"period conflicts with orbital parameters");
    matches(c.nitrogenKg,gas,"nitrogen mass conflicts with pressure");
    return {g,density,period,c.spin,peri,area,gas};
}
Config reroll(const Config& source,uint64_t seed) {
    derive(source);
    Config c=source;
    c.seed=seed;
    // Independent field streams. Rejection leaves the caller's original intact.
    auto unit=[&](size_t k) {
        std::mt19937_64 rng(seed+0x9e3779b97f4a7c15ULL*(k+1));
        return double(rng()>>11)*0x1p-53;
    };
    for(size_t k=0;k<fields.size();k++) {
        if(c.locked.contains(std::string(fields[k])))continue;
        double& v=c.*members[k];
        double x=unit(k);
        auto key=fields[k];
        if(c.synchronous&&(key=="tilt"||key=="ecc"||key=="spin"))continue;
        if(key=="phase"||key=="rotation")v=x*2*pi;
        else if(key=="tilt")v=x*pi;
        else if(key=="ecc")v=x*.25;
        else if(key=="temperature"||key=="pressure") {
            if(source.waterKg==0&&source.methaneKg==0)v*=.98+.04*x;
        } else v*=.95+.1*x;
    }
    if(c.synchronous&&!c.locked.contains("spin")) {
        Config orbit=c;
        orbit.synchronous=false;
        orbit.spin=86400;
        c.spin=derive(orbit).orbitalPeriod;
    }
    derive(c);
    return c;
}
}
