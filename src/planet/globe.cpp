#include "bands.hpp"
#include "fields.hpp"
#include <map>
#include <sstream>
#include <iomanip>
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
// Dual mesh: collect the cyclic ring of cell centres around each cube vertex.
// Topology depends only on resolution, never on the view or physical values.
using Triangle=std::array<unsigned,3>;
const std::vector<Triangle>& triangles(int n){
    static thread_local int cached=0;
    static thread_local std::vector<Triangle> result;
    if(cached==n)return result;
    std::map<std::array<int,3>,std::map<unsigned,std::pair<unsigned,unsigned>>> rings;
    for(int f=0;f<6;f++)for(int j=0;j<n;j++)for(int i=0;i<n;i++){
        auto point=[&](int a,int b){
            int u=2*(i+a)-n,v=2*(j+b)-n;
            std::array<int,3> p[]={{n,u,v},{-n,-u,v},{-u,n,v},{u,-n,v},{u,v,n},{u,-v,-n}};
            return p[f];
        };
        auto id=unsigned((f*n+j)*n+i);
        auto p=std::array{point(0,0),point(1,0),point(1,1),point(0,1)};
        for(int k=0;k<4;k++){
            auto direction=[&](auto q){
                int axis=0;while(q[axis]==p[k][axis])++axis;
                return unsigned(axis+(q[axis]<p[k][axis]?3:0));
            };
            rings[p[k]][direction(p[(k+1)%4])]={id,direction(p[(k+3)%4])};
        }
    }
    result.clear();
    for(auto& [key,ring]:rings){
        std::vector<unsigned> ids;
        unsigned edge=ring.begin()->first;
        for(size_t k=0;k<ring.size();k++){
            auto [id,next]=ring.at(edge);ids.push_back(id);edge=next;
        }
        if(ids.size()==4){
            result.push_back({ids[0],ids[2],ids[3]});
        }
        result.push_back({ids.at(0),ids.at(1),ids.at(2)});
    }
    cached=n;return result;
}
void contours(Globe& g,const Snapshot& s,const std::vector<double>& values,Camera camera,double radius){
    auto project=[&](Vec a,Vec b,double t){
        Vec p{std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.z,b.z,t)};
        double r=std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);
        auto dot=[&](Vec v){return (p.x*v.x+p.y*v.y+p.z*v.z)/r;};
        return Vec{dot(camera.project(1,0,0)),dot(camera.project(0,1,0)),dot(camera.project(0,0,1))};
    };
    for(auto tri:triangles(s.config.n)){
        double a=values[tri[0]],b=values[tri[1]],c=values[tri[2]];
        if(!std::isfinite(a+b+c))continue;
        double low=std::min({a,b,c}),high=std::max({a,b,c});
        for(double level=(std::floor(std::max(low,g.from-g.interval)/g.interval)+1)*g.interval;level<=std::min(high,g.to);level+=g.interval){
            Vec pts[2];int count=0;
            for(int j=0;j<3;j++){
                auto i=tri[j],k=tri[(j+1)%3];
                if((values[i]<level)==(values[k]<level))continue;
                if(i>k)std::swap(i,k);
                pts[count++]=project(s.cells[i].normal,s.cells[k].normal,(level-values[i])/(values[k]-values[i]));
            }
            if(count!=2)continue;
            auto [p,q]=pts;
            if(p.z<0)std::swap(p,q);
            if(p.z<0)continue;
            if(q.z<0){
                double t=p.z/(p.z-q.z);
                q={std::lerp(p.x,q.x,t),std::lerp(p.y,q.y,t),0};
            }
            int x=int(g.width*.5+p.x*radius),y=int(g.height*.5-p.y*radius);
            int u=int(g.width*.5+q.x*radius),v=int(g.height*.5-q.y*radius);
            if(x!=u||y!=v)g.lines.push_back({x,y,u,v,level});
        }
    }
}
std::wstring Globe::legend(Layer l) const{
    if(!valid)return missing?L"无有效数据":l==Layer::depth?L"无液体":L"无气层";
    std::wostringstream s;
    s<<(l==Layer::depth?L"液区 ":L"实际 ");
    auto format=[](double x,int p){std::wostringstream t;t<<std::fixed<<std::setprecision(p)<<x;return t.str();};
    int p=l==Layer::temperature?6:2;
    if(l==Layer::depth&&low>0&&low<.01){
        p=std::min(17,2+int(std::ceil(-std::log10(low))));
    }
    while(low!=high&&p<17&&format(low,p)==format(high,p))++p;
    if(std::max(std::abs(low),std::abs(high))>1e7||p==17)s<<std::setprecision(17)<<low<<L" ~ "<<high;
    else s<<format(low,p)<<L" ~ "<<format(high,p);
    s<<(l==Layer::temperature?L"   ΔT ":L"   Δ ")<<std::setprecision(6)<<high-low;
    return s.str();
}
Globe render(const Snapshot& s,Camera camera,Layer l,int w,int h,RegionId selected,bool enhance){
    if(w<1||h<1||w>8192||h>8192||s.cells.empty())throw std::invalid_argument("viewport");
    Globe g{w,h,{},{},1e300,-1e300};
    g.pixels.resize(w*h);g.ids.assign(w*h,Globe::space);
    std::vector<unsigned> colors;
    using namespace display;
    constexpr Field fieldsByLayer[]={Field::bed,Field::incident,Field::temperature,Field::depth,Field::liquid,
        Field::silica,Field::nitrogen,Field::water,Field::methane,Field::pressure};
    const double scales[][3]={{-3000,3000,250},{0,1500,0},{90,500,5},{0,10000,100},{0,1,0},
        {0,1e17,0},{0,1e17,0},{0,1e20,0},{0,1e19,0},{0,2000,10}};
    auto [lo,hi,step]=scales[int(l)];
    g.from=lo;g.to=hi;g.interval=step;
    std::vector<double> values;
    for(RegionId i=0;i<s.cells.size();++i){
        auto d=query(s,i,fieldsByLayer[int(l)]);
        if(d.status!=Status::valid){
            if(d.status==Status::invalid||d.status==Status::unrecorded)++g.missing;
            values.push_back(NAN);continue;
        }
        double v=*d.raw/(l==Layer::pressure?100.:1.);
        values.push_back(v);++g.valid;
        g.low=std::min(g.low,v);g.high=std::max(g.high,v);
    }
    g.uniform=g.valid&&g.high-g.low<=64*std::numeric_limits<double>::epsilon()*std::max(std::abs(g.high),std::abs(g.low));
    if(enhance&&l==Layer::temperature&&g.valid&&!g.uniform){
        g.enhanced=true;g.from=g.low;g.to=g.high;
    }
    for(auto& cell:s.cells){
        double v=values[colors.size()];
        unsigned color=l==Layer::depth&&cell.depthM==0?0x30383e:0x644863;
        if(std::isfinite(v)){
            if(v<g.from||v>g.to){++g.outside;color=0xff39ad;}
            else if(l==Layer::terrain||l==Layer::depth)color=bandColor(l,v);
            else color=ramp(l,(v-g.from)/(g.to-g.from));
        }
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
            g.pixels[k]=0x081119;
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
    if(step&&g.valid&&!g.uniform)contours(g,s,values,camera,radius);
    return g;
}
}
