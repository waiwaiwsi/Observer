#include "environment.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
using namespace planet;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void light() {
    Config c=preset("dry");
    c.ecc=0;c.spin=86400;c.tilt=0;
    auto b=derive(c);
    auto at=[&](double t){return illumination(c,b,t);};
    check(at(0).incident({1,0,0})==at(0).normalFlux && at(0).incident({-1,0,0})==0,"day/night");
    check(at(43200).incident({1,0,0})==0 && at(21600).direction.y<-.99,"rotation");
    c.spin*=-1;b=derive(c);
    check(at(21600).direction.y>.99,"retrograde");
    c.spin=b.orbitalPeriod;c.synchronous=true;c.phase=.4;c.rotation=1.5;b=derive(c);
    for(double k:{.01,.25,.9,2.4,83.5}) {
        auto u=at(k*b.orbitalPeriod).direction;
        check(std::abs(u.x-std::cos(-1.1))<1e-12&&std::abs(u.y-std::sin(-1.1))<1e-12,"tidal lock");
    }
    c=preset("dry");c.ecc=0;c.tilt=.41;b=derive(c);
    for(int hour=0;hour<=24;hour++) {
        for(int sign:{1,-1}) {
            auto sun=at((sign>0?.25:.75)*b.orbitalPeriod+3600*hour);
            check(sun.incident({0,0,double(sign)})>0&&sun.incident({0,0,double(-sign)})==0,"polar season");
        }
    }
    c.ecc=.6;b=derive(c);
    check(std::abs(at(0).normalFlux/at(b.orbitalPeriod/2).normalFlux-16)<1e-11,"inverse square");
    double E=1.25;
    auto probe=at((E-c.ecc*std::sin(E))*b.orbitalPeriod/(2*std::numbers::pi));
    check(std::abs(probe.distanceM/c.axis-(1-c.ecc*std::cos(E)))<1e-13,"Kepler phase");
    double last=1;
    for(int n:{8,16,32,64}) {
        auto mesh=sphere(n,c.radius);
        double worst=0;
        for(int k=0;k<24;k++) {
            auto sun=at(k*b.orbitalPeriod/24);
            long double power=0;
            for(auto& cell:mesh.regions)power+=cell.area*sun.incident(cell.normal);
            worst=std::max(worst,std::abs(double(power/sun.interceptedPower(c.radius)-1)));
        }
        std::cout<<"N="<<n<<" max_projected_power_relative_error="<<worst<<"\n";
        check(worst<last && (n!=64||worst<.0002),"projected area convergence");
        last=worst;
    }
}
long double diff(const PlanetState& a,const PlanetState& b) {
    long double total=0;
    for(size_t i=0;i<a.surfaceJ.size();i++) total+=static_cast<long double>(a.surfaceJ[i])-b.surfaceJ[i];
    for(size_t i=0;i<a.airJ.size();i++) total+=static_cast<long double>(a.airJ[i])-b.airJ[i];
    return total;
}
void advance(Environment& e,int count,double seconds) {
    for(int i=0;i<count;i++)e.step(seconds);
}
void ledger() {
    constexpr double sigma=5.670374419e-8;
    for(auto name:{"dry","wet","ocean","methane"}) {
        auto c=preset(name);c.n=16;
        Environment e(c);
        auto before=e.state();
        bool air=c.pressure>0;
        check(before.airJ.empty()==!air,"atmosphere presence");
        check(std::abs(e.column(0).pressurePa-c.pressure)<1e-8,"pressure derived from stock");
        check(e.read(0).airK.has_value()==air,"air temperature availability");
        advance(e,48,1800);
        auto& s=e.state();auto& b=e.ledger();
        check(s.time==86400 && s.mol==before.mol && s.bed==before.bed,"clock or inventory");
        auto change=diff(s,before);
        auto scale=b.absorbed+b.outgoing;
        check(std::abs(change-b.absorbed+b.outgoing)<1e-10L*scale,"energy closure");
        check(std::abs(change-b.energyChange)<1e-11L*scale && std::abs(b.residual)<1e-10L*scale,"residual");
        check(std::abs(b.incident-b.reflected-b.absorbed)<1e-11L*scale,"shortwave");
        check(b.horizontalGross>0 && (air?b.surfaceToAir!=0:b.surfaceToAir==0),"transport");
        std::cout<<name<<" dt=1800 steps="<<b.substeps<<" absorbed_J="<<b.absorbed
                 <<" OLR_J="<<b.outgoing<<" change_J="<<change<<" residual_J="<<b.residual
                 <<" residual_relative="<<std::abs(b.residual)/scale<<"\n";
    }
    auto c=preset("dry");c.n=1;c.ecc=0;c.tilt=0;
    c.spin=derive(c).orbitalPeriod;c.synchronous=true;
    c.luminosity=4*std::numbers::pi*c.axis*c.axis*sigma*std::pow(c.temperature,4);
    ThermalModel m;m.rockAlbedo=0;m.surfaceConductance=0;
    Environment black(c,m);
    double flux=sigma*std::pow(c.temperature,4);
    check(std::abs(black.read(0).absorbed-flux)<1e-9,"blackbody flux");
    black.step(3600);
    check(std::abs(black.read(0).surfaceK-c.temperature)<1e-10,"substellar equilibrium");
    check(black.read(1).surfaceK<c.temperature,"night cooling");
    auto lightRock=c;lightRock.silicaKg*=.5;
    Environment thin(lightRock,m);thin.step(3600);
    check(thin.read(1).surfaceK<black.read(1).surfaceK,"heat capacity");
    c.pressure=100000;
    Environment gray(c,m);
    auto col=gray.column(1);
    auto old=gray.state();
    gray.step(1);
    // Isothermal air initially returns epsilon times the surface emission.
    double area=old.mesh.regions[1].area;
    check(std::abs((gray.state().surfaceJ[1]-old.surfaceJ[1])/area+(1-col.emissivity)*flux)<1e-5,"gray surface");
    check(std::abs((gray.state().airJ[1]-old.airJ[1])/area+col.emissivity*flux)<1e-5,"gray air");
}
void transfer() {
    auto c=preset("dry");
    ThermalModel m;m.radiation=false;
    for(int n:{4,16,64}) {
        c.n=n;
        Environment uniform(c,m);
        uniform.step(60);
        check(uniform.ledger().horizontalGross<1e-14*uniform.state().surfaceJ.front(),"uniform drift");
        std::vector<double> temp(6*n*n,c.temperature);
        auto& mesh=uniform.state().mesh;
        RegionId i=mesh.id(0,0,n/2);
        auto edge=mesh.edges[mesh.regions[i].edges[3]];
        auto j=edge.other(i);
        check(j>=unsigned(n*n),"must cross seam");
        temp[i]+=10;
        Environment hot(c,m,temp);
        auto start=hot.state();
        hot.step(60);
        auto expected=60*m.surfaceConductance*edge.length/edge.distance*10;
        auto got=hot.state().surfaceJ[j]-start.surfaceJ[j];
        auto error=std::abs(got/expected-1);
        check(error<1e-5 && hot.ledger().substeps==1,"cross-face power");
        check(hot.ledger().absorbed==0 && hot.ledger().outgoing==0,"closed boundary");
        check(std::abs(diff(hot.state(),start))<1e-5*expected,"closed energy");
        std::cout<<"seam N="<<n<<" dE_J="<<got<<" relative_error="<<error<<"\n";
    }
    c.n=4;c.pressure=100000;
    Environment coupled(c,m,std::vector<double>(96,c.temperature+20));
    auto old=coupled.state();
    coupled.step(3600);
    check(coupled.read(0).surfaceK<c.temperature+20&&*coupled.read(0).airK>c.temperature,"sensible direction");
    check(std::abs(diff(coupled.state(),old))<1e-10*std::abs(coupled.ledger().surfaceToAir),"sensible closure");
    m.surfaceConductance=1e15;
    auto field=std::vector<double>(96,300);field[0]=320;
    Environment stiff(c,m,field);stiff.step(3600);
    check(stiff.ledger().substeps>1&&stiff.read(0).surfaceK<320,"diffusion guard");
}
template<class F> void rejects(F f) {
    try{f();}catch(const std::logic_error&){return;}
    throw std::runtime_error("expected explicit rejection");
}
void control() {
    auto c=preset("wet");c.n=8;
    Environment a(c),b(c);
    a.pause(true);a.speed(6);
    a.tick(600);check(a.state()==b.state(),"pause");
    a.step(600);b.step(600);check(a.state()==b.state(),"single");
    a.pause(false);
    for(int k=0;k<4;k++){
        a.tick(600);
        for(int j=0;j<6;j++){
            (void)b.read(k+j);(void)b.state().coverage();(void)b.sun();
            b.step(600);
        }
    }
    check(a.state()==b.state()&&a.ledger()==b.ledger(),"read/speed independence");
    rejects([&]{a.speed(0);});rejects([&]{a.step(-1);});
    c=preset("dry");c.n=4;c.spin=21600;
    Environment fast(c);fast.step(7200);
    auto thin=c;thin.pressure=1e-6;
    Environment trace(thin);trace.step(7200);
    check(trace.ledger().substeps<20&&trace.read(0).airK,"thin atmosphere");
    check(fast.ledger().substeps>=8,"short day aliasing");
    c.silicaKg=0;
    rejects([&]{Environment noHeat(c);});
    c=preset("dry");c.n=4;c.luminosity=1e30;
    Environment extreme(c);
    auto prev=extreme.state();
    rejects([&]{extreme.step(86400);});
    check(prev==extreme.state()&&extreme.ledger()==Ledger{},"atomic rollback");
}
double rms(const Environment& a,const Environment& b,bool air) {
    long double weighted=0;
    auto& s=a.state();
    for(RegionId i=0;i<s.mesh.regions.size();i++) {
        auto x=a.read(i),y=b.read(i);
        double d=air?*x.airK-*y.airK:x.surfaceK-y.surfaceK;
        weighted+=d*d*s.mesh.regions[i].area;
    }
    return std::sqrt(double(weighted/s.body.area));
}
void convergence() {
    for(auto name:{"dry","wet"}) {
        auto c=preset(name);c.n=16;
        Environment a(c),b(c),d(c),ref(c);
        advance(a,48,1800);advance(b,96,900);advance(d,192,450);advance(ref,384,225);
        for(bool air:{false,true}) {
            if(air&&c.pressure==0)continue;
            double x=rms(a,ref,air),y=rms(b,ref,air),z=rms(d,ref,air);
            std::cout<<name<<" air="<<air<<" RMS_K vs 225s at 1800,900,450s "<<x<<" "<<y<<" "<<z<<"\n";
            check(x>y&&y>z&&z<.1,"timestep convergence");
        }
    }
}
int main(int argc,char** argv) try {
    std::cout<<std::setprecision(12);
    check(argc==2,"test name");
    std::string name=argv[1];
    if(name=="light")light();
    else if(name=="ledger")ledger();
    else if(name=="transfer")transfer();
    else if(name=="control")control();
    else if(name=="convergence")convergence();
    else throw std::invalid_argument("unknown test");
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
