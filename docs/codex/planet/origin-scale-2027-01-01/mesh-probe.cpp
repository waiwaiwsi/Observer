#include "viewer.cpp"
#include <iostream>
#include <memory>
#include <functional>
using Steady = std::chrono::steady_clock;
double msince(Steady::time_point start) {return std::chrono::duration<double,std::milli>(Steady::now()-start).count();}
int main(int argc,char** argv) try {
    if(argc!=6)return 2;
    const int n=std::stoi(argv[1]),trial=std::stoi(argv[2]);
    bool view=std::stoi(argv[3])!=0;
    double f=std::stod(argv[4]);
    auto c=preset("wet");c.n=n;c.radius*=f;c.mass*=f*f*f;
    MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);if(!GlobalMemoryStatusEx(&mem))return 3;
    HWND win=nullptr;HDC dc=nullptr;std::unique_ptr<App> v;
    std::unique_ptr<Session> pure;
    int width=0,height=0;
    if(view){
        SetProcessDPIAware();
        v=std::make_unique<App>();app=v.get();
        v->world=Session(c);v->resetView();v->mode(true);
        v->presetId=App::classify(c);
        for(RegionId id:{0u,512u,2048u})v->world.mark(id);
        v->layer=Layer::depth;v->choose(512);v->compare={0,512,2048};v->invalidateMap();
        win=CreateWindowW(L"STATIC",L"Observer test",WS_POPUP,0,0,1280,830,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!win)throw std::runtime_error("window");
        dc=GetDC(win);if(!dc)throw std::runtime_error("DC");paint(win,dc);GdiFlush();
        width=v->viewport.physicalW;height=v->viewport.physicalH;
    }else pure=std::make_unique<Session>(c);
    auto& s=view?v->world:*pure;
    auto before=s.engine().state().elements();
    int rate=std::stoi(argv[5]);s.speed(rate);s.pause(false);
    std::vector<double> batch(144/rate);double drawMs=0;
    auto start=Steady::now();
    for(int k=0;k<int(batch.size());k++){
        auto b=Steady::now();
        if(view){
            v->advance(false);
            auto p=Steady::now();paint(win,dc);GdiFlush();drawMs+=msince(p);
        }else s.tick();
        batch[k]=msince(b);
    }
    double total=msince(start);
    PROCESS_MEMORY_COUNTERS_EX pm{};
    if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&pm,sizeof(pm)))return 4;
    auto& engine=s.engine();auto& state=engine.state();auto& l=engine.ledger();
    if(state.time!=86400.||s.count()!=(view?435:0)||(view&&v->snap->seconds!=86400.))return 5;
    auto after=state.elements();double drift=0;
    for(int j=0;j<5;j++)drift=std::max(drift,std::abs(after[j]-before[j])/std::max(1.,before[j]));
    auto residual=std::abs(l.residual)/(l.absorbed+l.outgoing);
    if(!(residual<1e-10&&drift<1e-10))return 6;
    std::sort(batch.begin(),batch.end());
    std::ostringstream out;engine.saveMatter(out);
    auto content=std::hash<std::string_view>{}(out.view());
    auto area=state.body.area/1e6;
    int late=std::count_if(batch.begin(),batch.end(),[](double t){return t>250.;});
    std::cout<<std::setprecision(11)<<rate<<','<<trial<<','<<n<<','<<f<<','<<state.mesh.regions.size()<<','<<std::sqrt(area/state.mesh.regions.size())<<','<<(view?"advanced":"headless")<<','<<width<<','<<height<<','<<s.tracks().size()<<','<<l.substeps<<','<<total<<','<<drawMs<<','<<.5*(batch[batch.size()/2-1]+batch[batch.size()/2])<<','<<batch.back()<<','<<late<<','<<pm.PeakWorkingSetSize/1048576.<<','<<pm.PrivateUsage/1048576.<<','<<mem.ullTotalPhys/1048576.<<','<<mem.ullAvailPhys/1048576.<<','<<drift<<','<<residual<<','<<content<<std::endl;
    if(view){ReleaseDC(win,dc);DestroyWindow(win);}
    return 0;
} catch(std::exception& e){std::cerr<<e.what()<<std::endl;return 11;}
