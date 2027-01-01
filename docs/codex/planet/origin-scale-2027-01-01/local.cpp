// Standalone numerical tests for a passive scalar. No chemistry or life rule.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>
using Field = std::vector<double>;
constexpr double pi = std::numbers::pi;
constexpr double errorBudget = .01;
constexpr double batchBudgetMs = 25.;
void require(bool ok){if(!ok)throw std::runtime_error("passive scalar check failed");}
struct Tile {
    int n;
    Field a,b;
    Tile(int side,int m,double amplitude=.5):n(side),a(n*n),b(n*n) {
        const double u=pi*m/(2*n),sinc=std::sin(u)/u;
        for(int j=0;j<n;j++)for(int i=0;i<n;i++)
            a[j*n+i]=1+amplitude*sinc*sinc*std::cos(pi*m*(i+.5)/n)*std::cos(pi*m*(j+.5)/n);
    }
    // Cell averages, zero normal flux. r = D*dt/dx^2. Two SSP-RK2 stages.
    void step(double r){
        for(int k=0;k<2;k++){
            const Field& read=k?b:a;
            for(int j=0;j<n;j++){
                int base=j*n,up=std::max(0,j-1)*n,down=std::min(n-1,j+1)*n;
                for(int i=0;i<n;i++){
                    int id=base+i;
                    double e=read[id]+r*(read[id-(i>0)]+read[id+(i+1<n)]+read[up+i]+read[down+i]-4*read[id]);
                    if(k)a[id]=.5*(a[id]+e);
                    else b[id]=e;
                }
            }
        }
    }
    double drift()const{
        long double sum=0;
        for(double x:a){require(std::isfinite(x)&&x>=0);sum+=x;}
        double d=std::abs(double(sum/(n*n))-1);
        require(d<1e-10);
        return d;
    }
};
int refine(int mode,bool csv){
    int first=0;
    for(int n:{4,8,16,32,64,128}){
        if(n<=mode){
            if(csv)std::cout<<mode<<','<<n<<",0,0,0,,,0,unresolved\n";
            continue;
        }
        const double time=1/(2*pi*pi*mode*mode); // D*t/L^2
        const int steps=int(std::ceil(time*n*n/.125));
        bool passed=true;
        for(int factor:{1,2}){
            Tile tile(n,mode);
            const Tile exact(n,mode,.5*std::exp(-1.));
            int count=steps*factor;
            double r=time*n*n/count;
            for(int i=0;i<count;i++)tile.step(r);
            double diff=0,peak=0;
            for(int i=0;i<n*n;i++){
                peak=std::max(peak,std::abs(exact.a[i]-1));
                diff=std::max(diff,std::abs(exact.a[i]-tile.a[i]));
            }
            const double error=diff/peak,drift=tile.drift();
            bool ok=error<=errorBudget;
            if(csv)std::cout<<mode<<','<<n<<','<<factor<<','<<count<<','<<r<<','<<error<<','<<drift<<','<<int(ok)<<",resolved\n";
            passed&=ok;
        }
        if(!first&&passed)first=n;
        if(first)require(passed);
    }
    require(first>0);
    return first;
}
void batches(int n){
    std::cout<<"side,tiles,fields,steps_per_tile,r,repeats,median_ms,slowest_ms,working_arrays_MiB,under25ms_all,checksum\n";
    for(int count:{1,2,4,8,16,32,64,128,256}){
        std::array<double,7> samples{};
        double signal=0;
        for(int trial=-1;trial<int(samples.size());trial++){
            std::vector<Tile> tiles;
            tiles.reserve(count);
            for(int i=0;i<count;++i)tiles.emplace_back(n,4,.3+.1*((trial+1+i)%3));
            auto start=std::chrono::steady_clock::now();
            for(auto& tile:tiles)for(int k=0;k<16;++k)tile.step(.12);
            auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            if(trial>=0)samples[trial]=ms;
            for(auto& tile:tiles){tile.drift();signal+=tile.a[0];}
        }
        std::sort(samples.begin(),samples.end());
        std::cout<<n<<','<<count<<",1,16,0.12,"<<samples.size()<<','<<samples[3]<<','<<samples.back()<<','
            <<2.*count*n*n*sizeof(double)/1048576<<','<<(samples.back()<=batchBudgetMs)<<','<<signal<<'\n';
    }
}
int main(int argc,char** argv)try{
    std::cout<<std::setprecision(12);
    if(argc!=2)return 2;
    std::string_view cmd=argv[1];
    if(cmd=="check"||cmd=="errors"){
        bool csv=cmd=="errors";
        if(csv)std::cout<<"mode,side,time_refine,steps,r,relative_peak_error,mean_drift,at_most_1pct,status\n";
        int low=refine(1,csv),high=refine(4,csv);
        require(low<high);
        if(!csv)std::cout<<"First passing sides: "<<low<<", "<<high<<'\n';
    }else if(cmd=="cost") batches(refine(4,false));
    else return 2;
    return 0;
}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
