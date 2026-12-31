#include "globe.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace planet {
namespace {
unsigned mix(unsigned a,unsigned b,double t){
    unsigned result=0;
    for(int shift:{0,8,16})result|=unsigned(std::lerp(double(a>>shift&255),double(b>>shift&255),t))<<shift;
    return result;
}
double value(const Observation& c,Layer layer){
    switch(layer){
    case Layer::terrain:return c.bedM;
    case Layer::light:return c.light.incident;
    case Layer::temperature:return c.light.surfaceK;
    case Layer::depth:return c.depthM;
    case Layer::phase:return c.phase.liquid;
    default:return c.mol.at(int(layer)-5);
    }
}
}
unsigned ramp(Layer l,double t){
    unsigned a=0x11273f,b=0x268991,c=0x9ef5cb;
    switch(l){
    case Layer::terrain:a=0x112d40;b=0x45857a;c=0xf7d495;break;
    case Layer::light:a=0x152033;b=0xce7134;c=0xffefad;break;
    case Layer::temperature:a=0x385ad4;b=0xa1ebde;c=0xff663c;break;
    case Layer::depth:a=0x24353c;b=0x1a99af;c=0xa4efff;break;
    default:break;
    }
    return t<.5?mix(a,b,t*2):mix(b,c,t*2-1);
}
Vec Camera::project(double x,double y,double z) const{
    double a=z*cos(lat)-y*sin(lat);
    return {a*cos(lon)-x*sin(lon),a*sin(lon)+x*cos(lon),z*sin(lat)+y*cos(lat)};
}
RegionId Globe::pick(int x,int y) const{
    return x<0||y<0||x>=width||y>=height?space:ids[y*width+x];
}
Globe render(const Snapshot& s,Camera camera,Layer l,int w,int h,RegionId selected){
    if(w<1||h<1||w>8192||h>8192||s.cells.empty())throw std::invalid_argument("viewport");
    Globe g{w,h,{},{},1e300,-1e300};
    g.pixels.resize(w*h);g.ids.assign(w*h,Globe::space);
    std::vector<unsigned> colors;
    for(auto& cell:s.cells){
        double v=value(cell,l);g.low=std::min(g.low,v);g.high=std::max(g.high,v);
    }
    for(auto& cell:s.cells){
        double t=g.high==g.low?.5:(value(cell,l)-g.low)/(g.high-g.low);
        auto color=ramp(l,t);
        if(l==Layer::phase){
            auto p=cell.phase;
            double total=p.solid+p.liquid+p.vapour;
            color=0x26343f;
            if(total>0){
                auto condensed=p.liquid+p.solid;
                auto solidLiquid=condensed>0?mix(0xe3f6ff,0x19b6bc,p.liquid/condensed):0;
                double kg=s.config.waterKg?catalog[2].kgPerMol:catalog[3].kgPerMol;
                double density=s.config.waterKg?catalog[2].liquidDensity:catalog[3].liquidDensity;
                color=mix(color,mix(solidLiquid,0xc986ee,p.vapour/total),
                          std::min(1.,total*kg/(cell.areaM2*density*.01)));
            }
        }
        colors.push_back(color);
    }
    auto u=camera.project(1,0,0),v=camera.project(0,1,0),d=camera.project(0,0,1);
    double radius=std::min(w,h)*.432*camera.zoom;
    for(int j=0;j<h;++j)for(int i=0;i<w;++i){
        double x=(i+.5-w*.5)/radius,y=(h*.5-j-.5)/radius,r2=x*x+y*y;
        size_t k=j*w+i;
        if(r2>1){
            g.pixels[k]=mix(0x081119,0x224853,std::max(0.,1-(r2-1)*4)*.58);
            continue;
        }
        double z=std::sqrt(1-r2);
        Vec normal{x*u.x+y*v.x+z*d.x,x*u.y+y*v.y+z*d.y,x*u.z+y*v.z+z*d.z};
        auto id=locate(normal,s.config.n);
        g.ids[k]=id;
        g.pixels[k]=colors.at(id);
    }
    for(int j=0;j<h;++j)for(int i=0;i<w;++i)
        if(g.pick(i,j)==selected&&selected!=Globe::space&&
           (g.pick(i-2,j)!=selected||g.pick(i+2,j)!=selected||g.pick(i,j-2)!=selected||g.pick(i,j+2)!=selected))
            g.pixels[j*w+i]=0xffffff;
    return g;
}
}
