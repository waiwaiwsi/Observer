#pragma once
#include "observer.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace planet::display {
enum class Field { bed,temperature,pressure,depth,incident,air,area,silica,nitrogen,water,methane,
                   solid,liquid,vapour,humidity };
enum class Status { valid,noAir,noLiquid,notApplicable,unsupported,unrecorded,invalid };
struct Descriptor {std::string_view label,unit,source;};
inline constexpr Descriptor descriptors[]{
    {"地形高度","m","bedM"},{"地表温度","K","light.surfaceK"},
    {"氮气柱压","Pa","pressurePa"},{"液体深度","m","depthM"},
    {"入射日照","W/m²","light.incident"},{"气层温度","K","light.airK"},
    {"区域面积","m²","areaM2"},{"二氧化硅（SiO₂）","mol","mol[0]"},
    {"氮气（N₂）","mol","mol[1]"},{"水（H₂O）","mol","mol[2]"},
    {"甲烷（CH₄）","mol","mol[3]"},{"可凝物固相","mol","phase.solid"},
    {"可凝物液相","mol","phase.liquid"},{"封闭汽相","mol","phase.vapour"},
    {"相对湿度","%","unsupported"}
};
inline const Descriptor& describe(Field f){
    if(unsigned(f)>=std::size(descriptors))throw std::out_of_range("field");
    return descriptors[unsigned(f)];
}
struct Datum {
    Status status;
    std::optional<double> raw;
};
inline Datum valid(double v){
    if(!std::isfinite(v))return {Status::invalid,{}};
    return {Status::valid,v};
}
inline Datum query(const Snapshot& s,RegionId id,Field f){
    const auto& c=s.cells.at(id);
    switch(f){
    case Field::bed:return valid(c.bedM);
    case Field::temperature:return valid(c.light.surfaceK);
    case Field::pressure:
        if(!c.mol[1]&&c.pressurePa==0)return {Status::noAir,0.};
        return valid(c.pressurePa);
    case Field::depth:
        if(c.depthM==0)return {Status::noLiquid,0.};
        return valid(c.depthM);
    case Field::incident:return valid(c.light.incident);
    case Field::air:
        if(c.light.airK)return valid(*c.light.airK);
        return {c.mol[1]?Status::unrecorded:Status::noAir,{}};
    case Field::area:return valid(c.areaM2);
    case Field::silica:case Field::nitrogen:case Field::water:case Field::methane:
        return valid(c.mol[unsigned(f)-unsigned(Field::silica)]);
    case Field::solid:case Field::liquid:case Field::vapour:
        if(!s.config.waterKg&&!s.config.methaneKg)return {Status::notApplicable,{}};
        if(s.config.methaneKg&&f==Field::solid)return {Status::unsupported,{}};
        return valid(f==Field::solid?c.phase.solid:f==Field::liquid?c.phase.liquid:c.phase.vapour);
    default:return {Status::unsupported,{}};
    }
}
struct Range {
    std::optional<double> low,high;
    size_t count=0;
    bool uniform() const{
        if(!count)return false;
        double scale=std::max(std::abs(*low),std::abs(*high));
        return *high-*low<=64*std::numeric_limits<double>::epsilon()*scale;
    }
};
inline Range range(const Snapshot& s,Field f){
    Range r;
    for(RegionId i=0;i<s.cells.size();++i){
        auto d=query(s,i,f);
        if(d.status!=Status::valid)continue;
        double x=*d.raw;
        if(!r.count||x<*r.low)r.low=x;
        if(!r.count||x>*r.high)r.high=x;
        ++r.count;
    }
    return r;
}
}
