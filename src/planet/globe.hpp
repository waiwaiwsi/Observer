#pragma once
#include "observer.hpp"
namespace planet {
enum class Layer { terrain,light,temperature,depth,phase,silica,nitrogen,water,methane };
struct Camera {
    double lon=.5,lat=.25,zoom=1;
    Vec project(double x,double y,double z) const;
};
struct Globe {
    int width,height;
    std::vector<unsigned> pixels;
    std::vector<RegionId> ids;
    double low,high;
    static constexpr RegionId space=~RegionId(0);
    RegionId pick(int x,int y) const;
};
unsigned ramp(Layer,double fraction);
Globe render(const Snapshot&,Camera,Layer,int width,int height,RegionId selected);
}
