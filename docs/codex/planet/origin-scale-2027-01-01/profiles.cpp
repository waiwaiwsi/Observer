// Run in a new empty scratch directory. Use only fresh, paused test worlds.
#include "observer.hpp"
#include <iostream>
#include <string>
#include <stdexcept>
#include <cmath>
namespace fs=std::filesystem;
using namespace planet;
int main(int argc,char** argv)try{
    bool verify=argc==2&&std::string(argv[1])=="verify";
    if(argc!=1&&!verify)return 2;
    std::cout<<"file,n,seed,radius_m,rate,paused,bytes,verified_through_s\n";
    for(int n:{48,64,96,128}){
        auto c=preset("wet");c.n=n;
        unsigned rate=n==128?2:8;
        Session control(c);
        auto& w=control.engine().state();
        const auto length=std::lround(std::sqrt(w.body.area/w.mesh.regions.size())/1000.);
        std::string name="Wet-N"+std::to_string(n)+"-"+std::to_string(length)+"km-"+std::to_string(rate)+"x.obs";
        control.speed(rate); control.pause(true);
        if(!verify){
            if(fs::exists(name))throw std::runtime_error("will not overwrite a world");
            auto staged=control.save("scratch");
            fs::copy_file(staged,name);
        }
        auto loaded=Session::load(name);
        if(!loaded.paused()||loaded.rate()!=rate||loaded.count()!=0||loaded.engine().state()!=w||
           loaded.snapshot()->cells.size()!=6u*n*n)throw std::runtime_error("initial state mismatch");
        loaded.pause(false);
        for(unsigned k=0;k<8/rate;k++)loaded.tick();
        for(int k=0;k<8;k++)control.step();
        if(loaded.engine().state()!=w||w.time!=4800||loaded.engine().ledger()!=control.engine().ledger())
            throw std::runtime_error("replay mismatch");
        auto disk=Session::load(name);
        if(!disk.paused()||disk.engine().state().time!=0||disk.rate()!=rate)throw std::runtime_error("on-disk change");
        std::cout<<name<<','<<n<<','<<c.seed<<','<<c.radius<<','<<rate<<",1,"<<fs::file_size(name)<<','<<w.time<<'\n';
    }
    return 0;
}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
