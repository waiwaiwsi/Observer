#include "world.hpp"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace planet;
namespace fs=std::filesystem;

template<class T> T number(std::string_view input) {
    T value{};
    auto [end,error]=std::from_chars(input.data(),input.data()+input.size(),value);
    if(error!=std::errc{} || end!=input.data()+input.size())
        throw std::invalid_argument("invalid number: "+std::string(input));
    return value;
}
void summary(std::ostream& out,const PlanetState& s) {
    const auto& c=s.initial;
    auto [lo,hi]=std::minmax_element(s.bed.begin(),s.bed.end());
    out<<std::setprecision(17)<<"schema="<<c.schema<<" rules="<<c.rules<<" data="<<c.data
       <<" processes="<<c.processes<<" time_s="<<s.time<<" seed="<<c.seed<<" terrain_seed="<<c.terrainSeed()
       <<" N="<<c.n<<" regions="<<s.mesh.regions.size()<<" edges="<<s.mesh.edges.size()<<"\nlocked=";
    for(auto& field:c.locked)out<<field<<' ';
    out<<"\nmass_kg="<<c.mass<<" radius_m="<<c.radius<<" gravity_m_s2="<<s.body.gravity
       <<" density_kg_m3="<<s.body.density<<" area_m2="<<s.body.area
       <<"\nstar_mass_kg="<<c.starMass<<" star_radius_m="<<c.starRadius<<" luminosity_W="<<c.luminosity
       <<"\naxis_m="<<c.axis<<" eccentricity="<<c.ecc<<" periapsis_m="<<s.body.periapsis
       <<" period_s="<<s.body.orbitalPeriod<<" spin_s="<<c.spin<<" synchronous="<<c.synchronous
       <<" tilt_rad="<<c.tilt<<" phase_rad="<<c.phase<<" rotation_rad="<<c.rotation
       <<"\ntemperature_K="<<c.temperature<<" pressure_Pa="<<c.pressure
       <<" relief_m="<<c.relief<<" bed_min_m="<<*lo<<" bed_max_m="<<*hi
       <<" coverage="<<s.coverage()<<" initial_level_m=";
    if(s.initialLevel)out<<*s.initialLevel;else out<<"none";
    out<<"\n";
    auto n=s.totals();
    for(size_t k=0;k<n.size();k++)
        out<<catalog[k].formula<<" mol="<<n[k]<<" kg="<<n[k]*catalog[k].kgPerMol<<"\n";
    out<<"atoms_mol_H_C_N_O_Si";
    for(double x:s.elements())out<<" "<<x;
    out<<"\n";
}
void exportTables(const fs::path& dir,const PlanetState& s) {
    if(!fs::create_directory(dir))throw std::invalid_argument("use a new output directory");
    auto open=[&](const char* file) {
        std::ofstream out;
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(dir/file);
        out<<std::setprecision(17);
        return out;
    };
    auto cells=open("regions.csv");
    cells<<"id,face,i,j,nx,ny,nz,area_m2,bed_m,depth_m,SiO2_mol,N2_mol,H2O_mol,CH4_mol,bottom,right,top,left\n";
    unsigned n=s.mesh.n;
    for(RegionId i=0;i<s.mesh.regions.size();i++){
        auto& cell=s.mesh.regions[i];
        auto u=cell.normal;
        cells<<i<<','<<i/(n*n)<<','<<i%n<<','<<(i/n)%n<<','<<u.x<<','<<u.y<<','<<u.z<<','
             <<cell.area<<','<<s.bed[i]<<','<<s.depth(i);
        for(auto& col:s.mol)cells<<','<<col[i];
        for(auto e:cell.edges)cells<<','<<e;
        cells<<'\n';
    }
    cells.close();
    auto edges=open("edges.csv");
    edges<<"edge,a,b,length_m,distance_m\n";
    for(EdgeId k=0;k<s.mesh.edges.size();k++){
        auto e=s.mesh.edges[k];
        edges<<k<<','<<e.a<<','<<e.b<<','<<e.length<<','<<e.distance<<'\n';
    }
    edges.close();
    auto info=open("summary.txt");
    summary(info,s);
    info.close();
}
}
int main(int argc,char** argv) try {
    if(argc<2||std::string_view(argv[1])=="--help") {
        std::cout<<"observer_planet dry|wet|ocean|methane [options, applied left to right]\n"
            <<"--n N --seed U64 --set field value --lock field --unlock field --reroll U64\n"
            <<"--sync (circular zero tilt) --gravity g --period seconds --nitrogen kg --out new_folder\n"
            <<"SI fields:";
        for(auto k:fields)std::cout<<' '<<k;
        std::cout<<"\nLock terrain to retain the noise seed. Liquid anchors at 100000 Pa: H2O 293.15 K, CH4 100 K.\n";
        return 0;
    }
    auto c=preset(argv[1]);
    std::optional<fs::path> output;
    for(int i=2;i<argc;i++) {
        std::string_view opt=argv[i];
        auto arg=[&]() -> std::string_view {
            if(++i>=argc)throw std::invalid_argument("missing argument for "+std::string(opt));
            return argv[i];
        };
        if(opt=="--n")c.n=number<int>(arg());
        else if(opt=="--seed")c.seed=number<uint64_t>(arg());
        else if(opt=="--set"){auto field=arg();edit(c,field,number<double>(arg()));}
        else if(opt=="--lock"||opt=="--unlock")lock(c,arg(),opt=="--lock");
        else if(opt=="--reroll")c=reroll(c,number<uint64_t>(arg()));
        else if(opt=="--gravity")c.gravity=number<double>(arg());
        else if(opt=="--period")c.orbitalPeriod=number<double>(arg());
        else if(opt=="--nitrogen")c.nitrogenKg=number<double>(arg());
        else if(opt=="--sync"){
            if(c.locked.contains("spin"))throw std::invalid_argument("unlock spin before --sync");
            c.spin=derive(c).orbitalPeriod;
            c.synchronous=true;
        }
        else if(opt=="--out")output=fs::path(arg());
        else throw std::invalid_argument("unknown option: "+std::string(opt));
    }
    auto state=generate(c);
    if(output)exportTables(*output,state);
    summary(std::cout,state);
} catch(const std::exception& ex) {
    std::cerr<<"W0: "<<ex.what()<<"\n";return 1;
}
