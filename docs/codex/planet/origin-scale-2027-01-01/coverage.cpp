// Check what is hidden by treating every positive liquid depth as coverage.
// Only the isolated Environment model's smoothing coefficient is varied.
#include "environment.hpp"
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace planet;
int main()try{
    std::cout<<std::setprecision(14)<<"n,smoothing_m2_s,hour,area_positive,area_at_least_1mm,area_at_least_1m,inventory_in_sub_mm_cells,water_drift,substeps\n";
    for(int n:{48,64,96,128})for(double d:{0.,1.e4,1.e5,1.e6}){
        if(n!=64&&d!=1.e6)continue;
        auto c=preset("wet");c.n=n;
        ThermalModel model{.matter=true};
        model.diffusivity=d;
        Environment engine(c,model);
        const auto& w=engine.state();
        const auto water=w.totals()[2];
        int steps=0;
        for(int h:{0,1,3,6,12,24}){
            while(steps<6*h){engine.step(600.);++steps;}
            long double area=0,wet=0,mm=0,m=0,tiny=0;
            for(RegionId i=0;i<w.bed.size();i++){
                double depth=w.depth(i),a=w.mesh.regions[i].area;
                area+=a;
                if(!(depth>=0&&std::isfinite(depth)))throw std::runtime_error("invalid depth");
                if(depth>0)wet+=a;
                if(depth>=.001)mm+=a;else tiny+=w.mol[2][i];
                if(depth>=1.)m+=a;
            }
            double drift=std::abs(w.totals()[2]/water-1.),coverage=w.coverage();
            if(!(std::abs(wet/area-coverage)<1.e-10&&drift<1.e-10&&m<=mm&&mm<=wet&&wet<=area&&w.time==3600.*h))
                throw std::runtime_error("coverage invariant");
            std::cout<<n<<','<<d<<','<<h<<','<<coverage<<','<<mm/area<<','<<m/area<<','<<tiny/water<<','<<drift<<','<<engine.ledger().substeps<<'\n';
        }
    }
    return 0;
}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
