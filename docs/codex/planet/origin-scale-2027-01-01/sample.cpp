// Export compact observations from the existing Observer engine, no live world.
#include "observer.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace planet;
void sample(const Session& session,int n,int step){
    auto& e=session.engine();
    auto& w=e.state();
    if(w.time!=step*Session::dt)throw std::runtime_error("time");
    std::ofstream f;
    f.exceptions(std::ios::failbit|std::ios::badbit);
    f.open("sample-"+std::to_string(n)+"-"+std::to_string(step)+".csv");
    f<<std::setprecision(17)<<w.initial.radius<<'\n';
    for(RegionId i=0;i<w.mesh.regions.size();i++)
        f<<w.mesh.regions[i].area<<','<<w.mol[2][i]<<','<<e.read(i).surfaceK<<'\n';
    f.close();
}
int main(int argc,char** argv)try{
    if(argc!=3)return 2;
    auto c=preset("wet");
    auto seed=std::stoull(argv[1]);
    if(seed!=202)c=reroll(c,seed);
    double radius=std::stod(argv[2]);
    if(radius!=1.){c.radius*=radius;c.mass*=radius*radius*radius;}
    std::cout<<"seed,radius_m,mass_kg,n,day_ms,substeps,element_drift,energy_residual\n"<<std::setprecision(16);
    for(int n:{32,40,48,56,64,96,128}){
        c.n=n;
        Session s(c);
        auto before=s.engine().state().elements();
        sample(s,n,0);
        double ms=0;
        int step=0;
        for(int stop:{36,144}){
            auto start=std::chrono::steady_clock::now();
            while(step<stop){s.step();++step;}
            ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            sample(s,n,step);
        }
        auto after=s.engine().state().elements();
        double drift=0;
        for(int j=0;j<5;j++)drift=std::max(drift,std::abs(after[j]-before[j])/std::max(1.,before[j]));
        auto& l=s.engine().ledger();
        auto residual=std::abs(l.residual)/(l.absorbed+l.outgoing);
        if(!(residual<1e-10&&drift<1e-10))return 6;
        std::cout<<seed<<','<<c.radius<<','<<c.mass<<','<<n<<','<<ms<<','<<l.substeps<<','<<drift<<','<<residual<<std::endl;
    }
    return 0;
}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
