#include "observer.hpp"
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
       <<" processes="<<s.runningProcesses<<" time_s="<<s.time<<" seed="<<c.seed<<" terrain_seed="<<c.terrainSeed()
       <<" N="<<c.n<<" regions="<<s.mesh.regions.size()<<" edges="<<s.mesh.edges.size()<<"\nlocked=";
    for(auto& field:c.locked)out<<field<<' ';
    out<<"\nmass_kg="<<c.mass<<" radius_m="<<c.radius<<" gravity_m_s2="<<s.body.gravity
       <<" density_kg_m3="<<s.body.density<<" area_m2="<<s.body.area
       <<"\nstar_mass_kg="<<c.starMass<<" star_radius_m="<<c.starRadius<<" luminosity_W="<<c.luminosity
       <<"\naxis_m="<<c.axis<<" eccentricity="<<c.ecc<<" periapsis_m="<<s.body.periapsis
       <<" period_s="<<s.body.orbitalPeriod<<" spin_s="<<c.spin<<" synchronous="<<c.synchronous
       <<" tilt_rad="<<c.tilt<<" phase_rad="<<c.phase<<" rotation_rad="<<c.rotation
       <<(s.surfaceJ.empty()?"\ntemperature_K=":"\ninitial_temperature_K=")<<c.temperature<<" pressure_Pa="<<c.pressure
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
void report(std::ostream& out,const Environment& sim,RegionId id) {
    auto r=sim.read(id);
    auto sun=sim.sun();
    auto& l=sim.ledger();
    if(sim.state().runningProcesses&8){
        auto p=sim.phase(id);
        out<<"thermal_model=W2-v1 confined_pure_phase=1 moved_mol="<<l.movedMol<<" carried_J="<<l.carriedJ
           <<"\nsolid_mol="<<p.solid<<" liquid_mol="<<p.liquid<<" vapour_mol="<<p.vapour<<"\n";
    }else out<<"thermal_model=W1-v1 fixed_phase=1 ";
    out<<"distance_m="<<sun.distanceM<<" normal_W_m2="<<sun.normalFlux
       <<" star_xyz="<<sun.direction.x<<','<<sun.direction.y<<','<<sun.direction.z
       <<"\nregion="<<id<<" incident_W_m2="<<r.incident<<" absorbed_W_m2="<<r.absorbed
       <<" outgoing_W_m2="<<r.outgoing<<" surface_K="<<r.surfaceK<<" air_K=";
    if(r.airK)out<<*r.airK;else out<<"none";
    out<<" N2_Pa="<<sim.column(id).pressurePa<<"\nsubsteps="<<l.substeps
       <<" incident_J="<<l.incident<<" reflected_J="<<l.reflected<<" absorbed_J="<<l.absorbed
       <<" outgoing_J="<<l.outgoing<<" surface_to_air_J="<<l.surfaceToAir
       <<" horizontal_gross_J="<<l.horizontalGross<<" delta_J="<<l.energyChange
       <<" residual_J="<<l.residual<<"\n";
}
void exportTables(const fs::path& dir,const PlanetState& s,const Environment* sim=nullptr,RegionId id=0) {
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
    if(sim){
        report(info,*sim,id);
        auto env=open("environment.csv");
        env<<"id,incident_W_m2,absorbed_W_m2,outgoing_W_m2,surface_K,surface_J_K,surface_J,air_K,air_J_K,air_J,N2_Pa\n";
        for(RegionId i=0;i<s.mesh.regions.size();++i){
            auto r=sim->read(i);
            auto& c=sim->column(i);
            env<<i<<','<<r.incident<<','<<r.absorbed<<','<<r.outgoing<<','<<r.surfaceK
               <<','<<c.surfaceCapacity<<','<<s.surfaceJ[i]<<',';
            if(r.airK)env<<*r.airK;
            env<<','<<c.airCapacity<<','<<(r.airK?s.airJ[i]:0)<<','<<c.pressurePa<<'\n';
        }
        env.close();
        if(s.runningProcesses&8){
            auto phase=open("phases.csv");
            phase<<"id,solid_mol,liquid_mol,confined_vapour_mol\n";
            for(RegionId i=0;i<s.mesh.regions.size();++i){
                auto p=sim->phase(i);
                phase<<i<<','<<p.solid<<','<<p.liquid<<','<<p.vapour<<'\n';
            }
            phase.close();
            auto save=open("matter.txt");
            sim->saveMatter(save);
            save.close();
        }
    }
    info.close();
}
}
int main(int argc,char** argv) try {
    if(argc<2||std::string_view(argv[1])=="--help") {
        std::cout<<"observer_planet dry|wet|ocean|methane [options, applied left to right]\n"
            <<"--n N --seed U64 --set field value --lock field --unlock field --reroll U64\n"
            <<"--sync (circular zero tilt) --gravity g --period seconds --nitrogen kg --out new_folder\n"
            <<"--viewer-world directory : save paused initial world (.obs); configuration options only\n"
            <<"W1: --steps ticks --dt seconds (default 1800) --speed steps_per_tick --paused --single --region id\n"
            <<"W2: --matter [--resume matching_matter.txt] [--play] [--out new_folder]\n"
            <<"SI fields:";
        for(auto k:fields)std::cout<<' '<<k;
        std::cout<<"\nLock terrain to retain the noise seed. Liquid anchors at 100000 Pa: H2O 293.15 K, CH4 100 K.\n";
        return 0;
    }
    auto c=preset(argv[1]);
    std::optional<fs::path> output,viewerWorld;
    unsigned ticks=0;
    std::optional<unsigned> speed;
    std::optional<fs::path> resume;
    ThermalModel model;
    double dt=1800;
    std::optional<bool> paused;
    bool single=false,run=false;
    RegionId region=0;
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
        else if(opt=="--viewer-world"){
            if(viewerWorld)throw std::invalid_argument("duplicate --viewer-world");
            viewerWorld=fs::path(arg());
        }
        else {
            run=true;
            if(opt=="--steps")ticks=number<unsigned>(arg());
            else if(opt=="--matter")model.matter=true;
            else if(opt=="--resume"){resume=fs::path(arg());model.matter=true;}
            else if(opt=="--dt")dt=number<double>(arg());
            else if(opt=="--speed")speed=number<unsigned>(arg());
            else if(opt=="--paused")paused=true;
            else if(opt=="--play")paused=false;
            else if(opt=="--single")single=true;
            else if(opt=="--region")region=number<RegionId>(arg());
            else throw std::invalid_argument("unknown option: "+std::string(opt));
        }
    }
    if(viewerWorld){
        if(run||output||viewerWorld->empty())
            throw std::invalid_argument("--viewer-world requires a directory and initial configuration options only");
        Session world(c);
        auto file=world.save(*viewerWorld);
        summary(std::cout,world.engine().state());
        std::cout<<"viewer_world="<<file<<" paused=1 dt_s="<<Session::dt<<"\n";
        return 0;
    }
    if(run){
        if(!(dt>0&&dt<=86400))throw std::invalid_argument("expected 0 < dt <= 86400");
        Environment sim(c,model);
        if(resume){
            std::ifstream in(*resume);
            sim.restoreMatter(in);
        }
        (void)sim.column(region);
        if(speed)sim.speed(*speed);
        if(paused)sim.pause(*paused);
        if(!paused.value_or(false))for(unsigned k=0;k<ticks;++k)sim.tick(dt);
        if(single)sim.step(dt);
        if(output)exportTables(*output,sim.state(),&sim,region);
        summary(std::cout,sim.state());
        report(std::cout,sim,region);
        return 0;
    }
    auto state=generate(c);
    if(output)exportTables(*output,state);
    summary(std::cout,state);
} catch(const std::exception& ex) {
    std::cerr<<"planet: "<<ex.what()<<"\n";return 1;
}
