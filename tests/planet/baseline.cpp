#include "globe.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace planet;
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
double spread(const Snapshot& s){
    auto [a,b]=std::minmax_element(s.cells.begin(),s.cells.end(),[](auto& x,auto& y){
        return x.light.surfaceK<y.light.surfaceK;
    });
    return b->light.surfaceK-a->light.surfaceK;
}
int main(){
    std::cout<<std::setprecision(12)<<"world,N,seed,trial,steps,headless_ms,observed_ms,snapshot_ms,raster_ms,initial_delta_K,end_delta_K,substeps,residual_J\n";
    for(int n:{32,64})for(auto name:{"dry","wet","ocean","methane"}){
        auto cfg=preset(name);cfg.n=n;
        auto draw=[](const auto& frame){return render(*frame,Camera{},Layer::temperature,560,560,0);};
        Session warm(cfg);warm.step();(void)draw(warm.snapshot());
        for(int trial=1;trial<=3;trial++){
            Session a(cfg),b(cfg);
            double initial=spread(*a.snapshot());
            auto t=Clock::now();
            for(int i=0;i<144;i++)a.step();
            double base=ms(t),snap=0,raster=0;
            t=Clock::now();
            for(int i=1;i<=144;i++){
                b.step();
                if(i%8)continue;
                auto start=Clock::now();
                auto frame=b.snapshot();
                snap+=ms(start);start=Clock::now();
                auto g=draw(frame);
                raster+=ms(start);
                if(g.pick(280,280)==Globe::space)throw std::runtime_error("invalid frame");
            }
            double total=ms(t);
            if(a.engine().state()!=b.engine().state()||a.engine().ledger()!=b.engine().ledger())
                throw std::runtime_error("observation mismatch");
            auto& l=a.engine().ledger();
            std::cout<<name<<','<<n<<','<<cfg.seed<<','<<trial<<",144,"<<base<<','<<total<<','<<snap
                <<','<<raster<<','<<initial<<','<<spread(*b.snapshot())<<','<<l.substeps<<','<<l.residual<<std::endl;
        }
    }
}
