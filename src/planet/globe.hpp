#pragma once
#include "observer.hpp"
namespace planet {
enum class Layer { terrain,light,temperature,depth,phase,silica,nitrogen,water,methane,pressure };
struct Camera {
    double lon=.5,lat=.25,zoom=1;
    Vec project(double x,double y,double z) const;
};
struct Globe {
    int width,height;
    std::vector<unsigned> pixels;
    std::vector<RegionId> ids;
    double low,high;
    double from=0,to=1,interval=0;
    unsigned valid=0,missing=0,outside=0;
    bool uniform=false,enhanced=false;
    struct Line {int x,y,u,v;double value;};
    std::vector<Line> lines;
    std::wstring legend(Layer l) const;
    static constexpr RegionId space=~RegionId(0);
    RegionId pick(int x,int y) const;
};
unsigned ramp(Layer,double fraction);
Globe render(const Snapshot&,Camera,Layer,int width,int height,RegionId selected,bool enhance=false);
}
