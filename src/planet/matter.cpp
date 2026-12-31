#include "matter.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace planet {
const Fluid& fluid(Species id,double p){
    // tests/planet/reference.py. Missing methane solid explicitly excluded.
    static constexpr Fluid table[]{
        {Species::water,1e5,260,390,273.152618,372.755929,37.7723,75.37687,37.44382,6006.684,40668.454},
        {Species::methane,1e5,95,125,0,111.507626,0,54.6724,35.55817,0,8199.784}};
    for(auto& f:table)if(id==f.id&&p==f.pressure)return f;
    throw std::domain_error("no pure-phase data at requested pressure");
}
Partition resolve(const Fluid& f,double rock,double n,double h){
    if(f!=fluid(f.id,f.pressure))
        throw std::domain_error("unknown fluid data");
    if(!(rock>0&&n>=0&&std::isfinite(h)&&std::isfinite(n+rock)))
        throw std::domain_error("invalid inventory or enthalpy");
    if(n==0)return {h/rock,0,0,0,rock};
    double c=rock+n*f.cpLiquid;
    double cold=c*f.melt,hot=c*f.boil;
    Partition r{h/c,0,n,0,c};
    if(f.fusion&&h<cold){
        double loss=cold-h;
        r.solid=std::min(n,loss/f.fusion);
        r.liquid=n-r.solid;
        r.capacity=rock+r.solid*f.cpSolid+r.liquid*f.cpLiquid;
        r.kelvin=f.melt-std::max(0.,loss-n*f.fusion)/r.capacity;
    }else if(h>hot){
        double gain=h-hot;
        r.vapour=std::min(n,gain/f.vaporization);
        r.liquid=n-r.vapour;
        r.capacity=rock+r.vapour*f.cpGas+r.liquid*f.cpLiquid;
        r.kelvin=f.boil+std::max(0.,gain-n*f.vaporization)/r.capacity;
    }
    if(!(r.kelvin>=f.low&&r.kelvin<=f.high))throw std::domain_error("outside W2 pure-fluid table");
    return r;
}
namespace {
// Neutral ideal gases, standard pressure 101325 Pa. Rows: H(O),H(O2),ln Kp.
// H includes formation enthalpy, J/mol. Cantera 3.2 air.yaml, 2800:100:3500 K.
using Row=std::array<double,3>;
constexpr Row table[]{
    {301567.4936226613,90152.93956198955,5.82781849252456},
    {303657.9749110665,94120.59946611791,5.0678380124167965},
    {305750.4875184118,98109.6609001974,4.358239930809162},
    {307845.3215719435,102119.52407061293,3.694179370087106},
    {309942.79075675574,106149.33680257105,3.0714135276429815},
    {312043.2347669009,110197.9512946923,2.486210405465542},
    {314147.0217565002,114263.88087360305,1.9352736001438693},
    {316254.55079085496,118345.25674852739,1.4156799477984308},
};
constexpr std::array<int,2> nu{-2,1}, oxygenCount{1,2}, charge{0,0};
constexpr int balance(auto a){return nu[0]*a[0]+nu[1]*a[1];}
static_assert(balance(oxygenCount)==0&&balance(charge)==0);
Row data(double t){
    if(!(t>=2800&&t<=3500))throw std::domain_error("oxygen outside HP table");
    int i=std::min(6,int((t-2800)/100));
    Row row{};
    for(int j=0;j<3;++j)row[j]=std::lerp(table[i][j],table[i+1][j],(t-2800)/100-i);
    return row;
}
}
double Oxygen::enthalpy() const{
    auto row=data(kelvin);
    double h=row[0]*atoms+row[1]*molecules;
    if(!(atoms>=0&&molecules>=0&&std::isfinite(h)))throw std::domain_error("oxygen stock");
    return h;
}
Oxygen Oxygen::equilibrium(double p) const{
    if(p!=101325)throw std::domain_error("oxygen requires standard pressure");
    double target=enthalpy();
    if(!atoms&&!molecules)return *this;
    auto candidate=[&](double t){
        // y2=K*y1^2 at standard pressure. Solve extent from the mole fraction.
        double y=2/(1+std::sqrt(1+4*std::exp(data(t)[2])));
        double xi=(atoms-y*(atoms+molecules))/(y*(nu[0]+nu[1])-nu[0]);
        return Oxygen{atoms+nu[0]*xi,molecules+nu[1]*xi,t};
    };
    double lo=2800,hi=3500;
    if(candidate(lo).enthalpy()>target||candidate(hi).enthalpy()<target)
        throw std::domain_error("HP equilibrium outside table");
    for(int i=0;i<60;++i){
        double mid=(lo+hi)/2;
        if(candidate(mid).enthalpy()<target)lo=mid;else hi=mid;
    }
    return candidate((lo+hi)/2);
}
}
