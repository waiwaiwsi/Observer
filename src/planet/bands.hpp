#pragma once
#include "globe.hpp"
#include <algorithm>
#include <cmath>
#include <span>
namespace planet {
struct Band {double from;unsigned color;};
inline std::span<const Band> bands(Layer layer){
    static constexpr Band land[]={
        {-3000,0x233748},{-2000,0x295565},{-1500,0x316f74},{-1000,0x35867b},
        {-750,0x50a183},{-500,0x73bb85},{-250,0x9ccc83},{0,0xc8d58c},
        {250,0xf2d28a},{500,0xe9ab68},{750,0xd58250},{1000,0xab5942},
        {1500,0x894636},{2000,0xfbe7ce}};
    static constexpr Band sea[]={
        {0,0x667b78},{.01,0xf0fff0},{1,0xd7fae5},{10,0xb9f6e1},{50,0x97efdd},
        {100,0x77e5d8},{250,0x56d8d2},{500,0x40cdcf},{1000,0x32c0c9},
        {2000,0x24b3c4},{3000,0x19a7bf},{3500,0x118ab8},{3750,0x1264a5},
        {4000,0x194289},{4250,0x202766},{4500,0x1e2657},{5000,0x191e49},
        {6000,0x12183b},{8000,0x0e112f}};
    return layer==Layer::terrain?std::span<const Band>(land):std::span<const Band>(sea);
}
inline unsigned bandColor(Layer layer,double v){
    if(!std::isfinite(v))return 0x644863;
    if(layer==Layer::depth&&v==0)return 0x30383e;
    auto b=bands(layer);
    if(v<b.front().from||v>(layer==Layer::terrain?3000:10000))return 0xff39ad;
    auto it=std::upper_bound(b.begin(),b.end(),v,[](double x,Band a){return x<a.from;});
    return (it-1)->color;
}
}
