// A manufactured two-store exchange problem. Years below are synthetic.
// No weather, chemistry, biology, 3D transport, rendering or real save files.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>
using Year=std::int64_t;
constexpr Year endYear=4500000000LL, period=2000000;
constexpr double tau=1.e6, w=2*std::numbers::pi/period, wt=w*tau, extra=.15;
constexpr Year first=2123456123LL,last=first+120;
constexpr double tolerance=.01;
void require(bool ok){if(!ok)throw std::runtime_error("long-time check failed");}
double exact(Year t){
    double theta=w*(t%period);
    double y=.2*(std::sin(theta)-wt*std::cos(theta))/(1+wt*wt);
    if(t>first)y+=extra*(-std::expm1(-double(std::min(t,last)-first)/tau))*std::exp(-double(std::max<Year>(0,t-last))/tau);
    return y;
}
template<class F>void schedule(Year stride,bool split,F execute){
    for(Year start=0;start<endYear;start+=stride){
        Year t=start,stop=std::min(start+stride,endYear);
        auto advance=[&](Year to){
            double mid=t+.5*double(to-t);
            bool event=mid>=first&&mid<last;
            double q=.2*std::sin(w*std::fmod(mid,double(period)))+(event?extra:0.);
            double lambda=-std::expm1(-double(to-t)/tau);
            execute(t,to,q,lambda,event);
            t=to;
        };
        if(split&&t<first&&first<stop)advance(first);
        if(split&&t<last&&last<stop)advance(last);
        advance(stop);
    }
}
Year calibrate(bool csv){
    double amplitude=.2/std::hypot(1.,wt);
    Year accepted=0;
    if(csv)std::cout<<"stride_y,split,steps,elapsed_y,pulse_seen_y,peak_error_fraction,closure,within1pct_and_event\n";
    for(Year stride:{1000000,100000,10000,1000}){
        for(bool split:{false,true}){
            double a=.5+exact(0),b=1-a,err=0,closure=0;
            Year duration=0,pulse=0,steps=0;
            schedule(stride,split,[&](Year t,Year to,double q,double lambda,bool event){
                require(t==duration&&to>t);
                duration+=to-t;
                steps++;
                if(event)pulse+=to-t;
                double transfer=(.5+q-a)*lambda;
                a+=transfer;
                b-=transfer;
                require(a>=0&&b>=0);
                closure=std::max(closure,std::abs(a+b-1));
                err=std::max(err,std::abs(a-(.5+exact(to)))/amplitude);
            });
            require(duration==endYear&&closure<1.e-10);
            require(split?pulse==last-first:pulse==0);
            bool ok=err<=tolerance&&pulse==last-first;
            if(ok&&!accepted)accepted=stride;
            if(csv)std::cout<<stride<<','<<int(split)<<','<<steps<<','<<duration<<','<<pulse<<','<<err<<','<<closure<<','<<ok<<'\n';
        }
    }
    require(accepted>0);
    return accepted;
}
void sweep(int n,Year stride){
    const int size=6*n*n;
    std::vector<double> a(size),b(size),scale(size);
    for(int i=0;i<size;i++){
        scale[i]=1.-.5*i/size;
        a[i]=.5+scale[i]*exact(0);
        b[i]=1-a[i];
    }
    Year steps=0,pulse=0,year=0;
    double maxError=0;
    auto start=std::chrono::steady_clock::now();
    schedule(stride,true,[&](Year t,Year to,double q,double lambda,bool event){
        for(int i=0;i<size;i++){
            double transfer=(.5+scale[i]*q-a[i])*lambda;
            a[i]+=transfer;b[i]-=transfer;
        }
        if(event)pulse+=to-t;
        ++steps;year=to;
        maxError=std::max(maxError,std::abs(a[0]-(.5+exact(to))));
    });
    auto seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    double drift=0,finalError=0,amp=.2/std::hypot(1.,wt);
    for(int i=0;i<size;i++){
        require(a[i]>=0&&b[i]>=0);
        drift=std::max(drift,std::abs(a[i]+b[i]-1));
        finalError=std::max(finalError,std::abs(a[i]-(.5+scale[i]*exact(year)))/(scale[i]*amp));
    }
    require(drift<1.e-10&&maxError/amp<=tolerance&&finalError<=tolerance&&pulse==last-first&&year==endYear);
    std::cout<<n<<','<<size<<','<<stride<<','<<steps<<','<<year<<','<<pulse<<','<<seconds<<','<<maxError/amp<<','<<finalError<<','<<drift<<'\n';
}
int main(int argc,char** argv)try{
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    std::cout<<std::setprecision(12);
    Year stride=calibrate(mode=="errors");
    if(mode=="cost"){
        std::cout<<"n,independent_boxes,stride_y,steps,elapsed_y,pulse_seen_y,wall_seconds,first_peak_error_fraction,all_final_error_fraction,final_closure\n";
        for(int n:{32,64})sweep(n,stride);
    }else if(mode=="check"){
        const double sec=endYear*31557600.,ulp=std::nextafter(sec,std::numeric_limits<double>::infinity())-sec;
        std::cout<<"selected stride in years = "<<stride<<", binary64 spacing in seconds = "<<ulp<<'\n';
        require(ulp==16.);
    }else if(mode!="errors")return 2;
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
