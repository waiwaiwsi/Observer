#include "globe.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace planet;
void check(bool ok,const char* m){if(!ok)throw std::runtime_error(m);}
int main(){
    auto cfg=preset("ocean");cfg.n=8;
    auto s=*Session(cfg).snapshot();
    auto map=[&](Layer l=Layer::temperature,bool enhance=false){
        return render(s,{},l,301,301,Globe::space,enhance);
    };
    auto center=map().pick(150,150);
    for(double d:{0.,5e-14,1e-8,.0001,.04,8.}){
        for(auto& c:s.cells)c.light.surfaceK=293.15;
        s.cells[center].light.surfaceK+=d;
        auto g=map();
        auto label=g.legend(Layer::temperature);
        check(g.from==90&&g.to==500&&std::abs(g.high-g.low-d)<1e-12,"absolute range");
        check(label.find(L"293.150000")!=std::wstring::npos||d<1e-12,"precision");
        check(g.pixels[150*301+150]==ramp(Layer::temperature,(g.high-90)/410),"pixel");
        check(d<1?g.lines.empty():!g.lines.empty(),"contour");
        if(d>.00001&&d<1)check(map(Layer::temperature,true).enhanced,"enhancement");
        std::cout<<"delta="<<d<<" pixel="<<g.pixels[150*301+150]<<" lines="<<g.lines.size()<<"\n";
    }
    s.cells[center].light.surfaceK=510;
    check(map().outside==1,"overflow");
    s.cells[center].light.surfaceK=NAN;
    check(map().missing==1,"invalid");
    for(auto& c:s.cells)c.light.surfaceK=NAN;
    check(map().valid==0&&map().legend(Layer::temperature).find(L"无有效")!=std::wstring::npos,"empty");
    check(map(Layer::pressure).uniform&&map(Layer::pressure).lines.empty(),"uniform pressure");
    for(auto& c:s.cells){c.pressurePa=100000+5000*c.normal.z;c.depthM=0;}
    check(!map(Layer::pressure).lines.empty(),"pressure");
    s.cells[center].depthM=200;
    check(map(Layer::depth).valid==1&&map(Layer::depth).lines.empty(),"mask");
    for(auto& c:s.cells)c.light.surfaceK=295+10*c.normal.z;
    for(int i=0;i<8;i++){
        auto g=render(s,{i*.785398,0,1},Layer::temperature,301,301,Globe::space);
        std::vector<bool> covered(301);
        for(auto a:g.lines)if(a.value==295){
            check(a.y==150&&a.v==150,"equator");
            for(int j=std::min(a.x,a.u);j<=std::max(a.x,a.u);j++)covered.at(j)=true;
        }
        check(std::all_of(covered.begin()+24,covered.end()-24,[](bool x){return x;}),"seam");
    }
    Session ocean(preset("ocean"));
    for(int i=0;i<144;i++)ocean.step();
    s=*ocean.snapshot();
    auto g=map();
    check(std::abs(g.high-g.low-.00227016)<1e-7&&g.legend(Layer::temperature).find(L"0.002270")!=std::wstring::npos,"ocean");
    std::cout<<"ocean N64 delta_K="<<g.high-g.low<<"\n";
}
