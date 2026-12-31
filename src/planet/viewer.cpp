#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <chrono>
#include <charconv>
#define PSAPI_VERSION 2
#include <psapi.h>
#include <commdlg.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <sstream>
#include "bands.hpp"
#include "fields.hpp"

namespace {
using namespace planet;
namespace fs=std::filesystem;
using S=std::wstring;
constexpr unsigned bg=0x081119,panel=0x101f29,line=0x263944,ink=0xeaf5f6,
                   muted=0x94acbb,mint=0x66e3c5;
COLORREF rgb(unsigned c){return RGB(c>>16,c>>8,c);}
S number(double v,int digits=2){
    std::wostringstream s;
    if(std::abs(v)>=1e6||(v&&std::abs(v)<.01))s<<std::scientific;
    else s<<std::fixed;
    s<<std::setprecision(digits)<<v;return s.str();
}
S depthText(double m){
    if(!std::isfinite(m)||m<0)return L"不可用";
    if(m==0)return L"0 m · 无液";
    if(m<.01)return number(m,3)+L" m · 痕量";
    return number(m)+L" m";
}
S clockText(double t){
    long long a=t;
    std::wostringstream s;s<<L"D"<<std::setfill(L'0')<<std::setw(3)<<a/86400
        <<L"   "<<std::setw(2)<<a/3600%24<<L":"<<std::setw(2)<<a/60%60;
    return s.str();
}
struct Canvas {
    HDC dc;
    int measure(const S& s,int size=14){
        auto f=CreateFontW(-size,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                           CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
        auto old=SelectObject(dc,f);SIZE metrics{};
        GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&metrics);
        SelectObject(dc,old);DeleteObject(f);return metrics.cx;
    }
    void fill(int x,int y,int w,int h,unsigned c){
        RECT r{x,y,x+w,y+h};SetDCBrushColor(dc,rgb(c));FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void label(int x,int y,S text,int size=15,unsigned color=ink,bool bold=false,int width=0){
        auto f=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                           CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
        auto old=SelectObject(dc,f);
        SetTextColor(dc,rgb(color));SetBkMode(dc,TRANSPARENT);
        RECT r{x,y,x+(width?width:800),y+size+10};
        DrawTextW(dc,text.c_str(),-1,&r,DT_SINGLELINE|DT_NOPREFIX|(width?DT_CENTER:DT_LEFT));
        SelectObject(dc,old);DeleteObject(f);
    }
};
#include "controls.hpp"
const wchar_t* layers[]={L"地形高程",L"入射日照",L"地表温度",L"液体深度",L"封闭相态",
                         L"SiO₂ 库存",L"N₂ 库存",L"H₂O 库存",L"CH₄ 库存",L"氮气柱压"};
const wchar_t* names[]={L"湿润星球",L"干岩星球",L"海洋星球",L"甲烷星球"};
const char* presets[]={"wet","dry","ocean","methane"};
struct Viewport {
    int width=0,height=0,physicalW=0,physicalH=0;
    static Viewport fit(int w,int h,unsigned dpi){
        // Prefer native pixels in compact windows. Larger clients allow quarter steps.
        int quarters=std::clamp(std::min({int(dpi/24),4*w/1090,4*h/720}),4,12);
        return {4*w/quarters,4*h/quarters,w,h};
    }
    POINT logical(POINT p)const{
        if(!physicalW||!physicalH)return p;
        return {LONG(std::floor(double(p.x)*width/physicalW)),
                LONG(std::floor(double(p.y)*height/physicalH))};
    }
};
struct App {
    Viewport viewport;
    Session world{preset("wet")};
    std::shared_ptr<const Snapshot> snap=world.snapshot();
    Camera camera;
    Globe globe;
    Layer layer=Layer::terrain;
    bool advanced=false;
    Layer ordinaryLayer=Layer::terrain;
    void mode(bool research){
        if(research==advanced)return;
        if(research)ordinaryLayer=layer;
        else layer=ordinaryLayer;
        advanced=research;ui.items.clear();invalidateMap();
    }
    RegionId id=locate(camera.project(0,0,1),64);
    int presetId=0,gx=0,gy=0;
    size_t back=0;
    bool dirty=false,drag=false,moved=false;
    POINT last{};
    Controls ui;
    int menuTip=0;
    static constexpr int researchHelp=int(Command::researchHelp);
    static bool helpTopic(int key){return (key>=42&&key<=46)||key==researchHelp;}
    static constexpr int parameters=int(Command::initialParameters);
    bool dropdown()const{return page&&page!=parameters&&page!=40&&page!=50&&page!=57&&page!=58;}
    void closeDropdown(){
        page=menuTip=0;ui.focus=returnKey;ui.cancel();ui.items.clear();invalidateMap();
    }
    int page=0,returnKey=0,labelMode=0;
    S warning,source;
    std::vector<RECT> tags;
    // A dry cell has a measured depth of zero. An absent atmosphere has no pressure reading.
    static std::optional<double> analysisValue(display::Datum datum){
        using display::Status;
        if(datum.status==Status::valid||datum.status==Status::noLiquid)return datum.raw;
        return {};
    }
    struct RegionTable {
        struct Row {RegionId id;std::optional<double> value;};
        std::shared_ptr<const Snapshot> frame;
        std::vector<Row> rows;
        int sort=0,filter=0,wheel=0;
        static RECT bounds(int w,int h){
            int x=(w-780)/2,y=(h-606)/2;
            return {x,y,x+780,y+606};
        }
        void scroll(int pages){
            if(rows.empty())return;
            auto last=int((rows.size()-1)/10);
            start=10*std::clamp(int(start/10)+pages,0,last);
        }
        size_t start=0;
        void rebuild(display::Field field,const std::vector<RegionId>& selected){
            rows.clear();start=0;wheel=0;
            for(RegionId i=0;i<frame->cells.size();++i){
                auto datum=display::query(*frame,i,field);
                auto value=analysisValue(datum);
                if(filter==1&&!value)continue;
                if(filter==2&&std::find(selected.begin(),selected.end(),i)==selected.end())continue;
                rows.push_back({i,value});
            }
            if(sort)std::sort(rows.begin(),rows.end(),[this](const Row& a,const Row& b){
                if(bool(a.value)!=bool(b.value))return bool(a.value);
                if(a.value==b.value)return a.id<b.id;
                return sort==1?a.value<b.value:a.value>b.value;
            });
        }
    } table;
    S exportNotice;
    template<class Write> static fs::path publishCSV(const fs::path& dir,S prefix,Write write){
        auto stem=prefix+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
        return publishNamedCSV(dir,stem,write);
    }
    template<class Write> static fs::path publishNamedCSV(const fs::path& dir,const S& stem,Write write){
        fs::create_directories(dir);
        fs::path temp,dest;
        // The Windows uptime clock can return the same tick for multiple exports.
        for(unsigned i=0;;++i){
            if(i==1024)throw std::runtime_error("no free export name");
            auto name=i?stem+L"-"+std::to_wstring(i):stem;
            dest=dir/(name+L".csv");
            temp=dir/(name+L".part");
            if(!fs::exists(dest)&&fs::create_directory(temp))break;
        }
        auto staged=temp/"data";
        try{
            std::ofstream f;f.exceptions(std::ios::badbit|std::ios::failbit);
            f.imbue(std::locale::classic());f.open(staged,std::ios::binary);
            write(f);
            f.close();
            if(!MoveFileW(staged.c_str(),dest.c_str()))throw std::runtime_error("publish");
        }catch(...){
            std::error_code ec;fs::remove(staged,ec);fs::remove(temp,ec);throw;
        }
        std::error_code ec;fs::remove(temp,ec);return dest;
    }
    fs::path exportTable(const fs::path& dir)const{
        using namespace display;
        if(!table.frame||table.rows.empty())throw std::runtime_error("empty table");
        auto& frame=*table.frame;auto& cfg=frame.config;
        auto field=currentField();auto desc=describe(field);
        static constexpr const char* states[]={"valid","no_air","no_liquid","not_applicable","unsupported","unrecorded","invalid"};
        static constexpr const char* sorts[]={"id","ascending","descending"};
        static constexpr const char* filters[]={"all","valid","comparison"};
        return publishCSV(dir,L"regions-",[&](std::ostream& f){
            f<<"\xEF\xBB\xBF"<<"schema,rules,data,world_seed,terrain_seed,n,seconds,filter,sort,region_id,lat_deg,lon_deg,area_m2,field,unit,status,value,reference_id,delta\r\n";
            f<<std::setprecision(std::numeric_limits<double>::max_digits10);
            for(auto& row:table.rows){
                auto& cell=frame.cells.at(row.id);
                auto n=cell.normal;
                auto d=query(frame,row.id,field);
                f<<cfg.schema<<','<<cfg.rules<<','<<cfg.data<<','<<cfg.seed<<','<<cfg.terrainSeed()<<','<<cfg.n
                 <<','<<frame.seconds<<','<<filters[table.filter]<<','<<sorts[table.sort]<<','<<row.id
                 <<','<<asin(std::clamp(n.z,-1.,1.))*180/3.141592653589793<<','<<atan2(n.y,n.x)*180/3.141592653589793
                 <<','<<cell.areaM2<<','<<desc.source<<','<<desc.unit<<','<<states[int(d.status)]<<',';
                if(row.value)f<<*row.value;
                f<<',';
                if(!compare.empty())f<<compare.front();
                f<<',';
                if(!compare.empty()&&row.value){
                    auto ref=query(frame,compare.front(),field);
                    if(auto base=analysisValue(ref))f<<*row.value-*base;
                }
                f<<"\r\n";
            }
        });
    }
    struct HistoryStats {
        size_t first,last;
        double low,high,total,incoming,outgoing;
        bool gap=false;
    };
    static HistoryStats summarize(const std::vector<Sample>& track,size_t last){
        size_t first=last>144?last-144:0;
        auto initial=track.at(first).surfaceK;
        HistoryStats s{first,last,initial,initial,0,0,0};
        for(size_t i=first;i<=last;++i){
            auto& point=track[i];
            s.total+=point.surfaceK;
            s.low=std::min(s.low,point.surfaceK);s.high=std::max(s.high,point.surfaceK);
            if(i>first){
                if(point.seconds-track[i-1].seconds!=Session::dt){s.gap=true;continue;}
                for(double f:point.incoming)s.incoming+=f;
                for(double f:point.outgoing)s.outgoing+=f;
            }
        }
        return s;
    }
    std::optional<size_t> chartEnd;
    fs::path exportHistory(const fs::path& dir)const{
        if(page!=57||!chartEnd)throw std::runtime_error("no visible chart");
        auto& track=world.tracks().at(id);
        return publishCSV(dir,L"history-",[&](std::ostream& f){
            writeHistory(f,track,*chartEnd);
        });
    }
    void writeHistory(std::ostream& f,const std::vector<Sample>& track,size_t end)const{
        auto window=summarize(track,end);
        auto& cfg=snap->config;
        f<<"\xEF\xBB\xBF"<<"schema,rules,data,world_seed,terrain_seed,n,region_id,seconds,surface_K,SiO2_mol,N2_mol,H2O_mol,CH4_mol,interval_s,in_mol,out_mol,net_mol,rate_K_per_hour,status,in_bottom_mol,in_right_mol,in_top_mol,in_left_mol,out_bottom_mol,out_right_mol,out_top_mol,out_left_mol\r\n";
        f<<std::setprecision(std::numeric_limits<double>::max_digits10);
        for(size_t i=window.first;i<=window.last;++i){
            auto& p=track[i];
            f<<cfg.schema<<','<<cfg.rules<<','<<cfg.data<<','<<cfg.seed<<','<<cfg.terrainSeed()<<','<<cfg.n
             <<','<<id<<','<<p.seconds<<','<<p.surfaceK;
            for(double n:p.mol)f<<','<<n;
            if(i==window.first)f<<",,,,,,window_start,,,,,,,,\r\n";
            else{
                double in=std::accumulate(p.incoming.begin(),p.incoming.end(),0.);
                double out=std::accumulate(p.outgoing.begin(),p.outgoing.end(),0.);
                double dt=p.seconds-track[i-1].seconds;
                if(dt!=Session::dt)f<<",,,,,,gap,,,,,,,,\r\n";
                else{
                    f<<','<<dt<<','<<in<<','<<out<<','<<in-out<<','<<(p.surfaceK-track[i-1].surfaceK)*3600/dt<<",valid";
                    for(double x:p.incoming)f<<','<<x;
                    for(double x:p.outgoing)f<<','<<x;
                    f<<"\r\n";
                }
            }
        }
    }
    std::vector<RegionId> compare;
    display::Field currentField()const{
        using namespace display;
        constexpr Field keys[]={Field::bed,Field::incident,Field::temperature,Field::depth,
            Field::liquid,Field::silica,Field::nitrogen,Field::water,Field::methane,Field::pressure};
        return keys[int(layer)];
    }
    std::optional<double> difference(const Snapshot& frame,RegionId target,RegionId base)const{
        using namespace display;
        auto a=analysisValue(query(frame,target,currentField()));
        auto b=analysisValue(query(frame,base,currentField()));
        if(!a||!b)return {};
        return (*a-*b)/(layer==Layer::pressure?100.:1.);
    }
    S reading(const Snapshot& s,RegionId r)const{
        using namespace display;
        auto d=query(s,r,currentField());
        if(d.status==Status::noAir)return L"无气层";
        if(d.status==Status::noLiquid)return L"0 m · 无液";
        if(d.status!=Status::valid||!d.raw)return L"不可用";
        if(layer==Layer::depth&&*d.raw<.01)return depthText(*d.raw);
        S unit=layer==Layer::pressure?L" hPa":layer==Layer::light?L" W/m²":
            layer==Layer::temperature?L" K":int(layer)>=4?L" mol":L" m";
        return number(*d.raw/(layer==Layer::pressure?100.:1.),layer==Layer::temperature?6:2)+unit;
    }
    std::shared_ptr<const Snapshot> displayed;
    Camera projection{};
    RegionId renderedId=Globe::space;
    Layer renderedLayer=Layer::terrain;
    bool renderedEnhance=false;
    unsigned generation=0,shownGeneration=0;
    bool inMap(POINT p)const{
        return !page&&displayed&&shownGeneration==generation&&p.x>=gx&&p.y>=gy+36&&
            p.x<gx+globe.width&&p.y<gy+globe.height;
    }
    void invalidateMap(){displayed.reset();pending=tracking=false;drag=false;hint.clear();}
    S inspect(POINT p)const{
        if(!inMap(p))return {};
        auto r=globe.pick(p.x-gx,p.y-gy);
        if(r>=displayed->cells.size())return {};
        return L"#"+std::to_wstring(r)+L"   "+(layer==Layer::phase?L"液相":layers[int(layer)])+
               L"  "+reading(*displayed,r)+L"   "+clockText(displayed->seconds);
    }
    S status=L"拖动旋转    滚轮缩放    单击选区";
    fs::path root;
    static constexpr int customSlot=int(std::size(presets));
    static int classify(const Config& cfg){
        for(int i=0;i<customSlot;++i)if(cfg==preset(presets[i]))return i;
        return customSlot;
    }
    fs::path slot() const{return root/(presetId==customSlot?"custom":presets[presetId]);}
    void refresh(){
        if(back&&world.tracks().contains(id))
            back+=size_t((world.engine().state().time-snap->seconds)/Session::dt);
        snap=world.snapshot();
    }
    void resetView(){
        camera={};enhanced=false;back=0;layer=ordinaryLayer=Layer::terrain;
        refresh();id=locate(camera.project(0,0,1),snap->config.n);
    }
    bool checkHistory(unsigned steps){
        if(world.hasHistorySpace(steps))return true;
        if(!world.paused()){world.pause(true);dirty=true;}
        status=world.hasHistorySpace(1)?L"历史容量不足以按当前倍率运行，请降速或单步":L"历史容量已满，已暂停 · 请保存进度";
        return false;
    }
    void advance(bool single){
        if(!checkHistory(single?1:world.rate()))return;
        dirty=true;
        if(single)world.step();else world.tick();
        refresh();
    }
    void save(){
        auto path=world.save(slot());dirty=false;source=path.filename().wstring();warning.clear();
        status=L"已保存  "+path.filename().wstring();
    }
    bool confirm(HWND hwnd){
        if(!dirty)return true;
        auto answer=MessageBoxW(hwnd,L"是否先保存当前进度和标记历史？",L"Observer",MB_YESNOCANCEL|MB_ICONQUESTION);
        if(answer==IDYES)try{save();}catch(...){warning=status=L"保存失败，操作已取消";return false;}
        return answer==IDYES||answer==IDNO;
    }
    void choose(RegionId selected){if(selected!=Globe::space){id=selected;back=0;}}
    bool enhanced=false,confirming=false,failTest=false;
    S hint;
    POINT hover{};
    bool tracking=false;
    static constexpr DWORD hoverDelay=1000;
    bool pending=false;
    ULONGLONG hoverStart=0;
    void armHover(HWND win,POINT p,int key){
        TRACKMOUSEEVENT cancel{sizeof(cancel),TME_CANCEL|TME_HOVER,win,0};
        TrackMouseEvent(&cancel);
        hover=p;ui.hot=key;hint.clear();tracking=false;menuTip=0;
        hoverStart=GetTickCount64();pending=true;
        scheduleHover(win,hoverDelay);
    }
    void scheduleHover(HWND win,DWORD delay){
        TRACKMOUSEEVENT event{sizeof(event),TME_HOVER|TME_LEAVE,win,delay};
        TrackMouseEvent(&event);
    }
    S help(int a){
        switch(a){
        case 1:return L"运行或暂停模拟时间";
        case 2:return L"推进 600 秒模拟时间，然后暂停";
        case 3:return L"切换每次调度的步数，非现实时间倍率";
        case 4:return L"保存新一代世界档案，保留旧档";
        case 5:return L"恢复当前预设的最新有效存档";
        case 20:return L"选择存档替换当前世界";
        case 21:case 22:return L"切换观察模式，不改变模拟世界";
        case 6:return L"从现在开始记录此区域的库存与进出量";
        case 7:case 8:return L"查看相邻历史样本，不改变当前时间";
        case 9:return L"定位下一处已标记区域";
        case 23:return L"查看操作说明与快捷键";
        case 35:return L"按原参数和种子恢复初态，需确认";
        case 57:return L"查看截至历史光标的最近 144 步地温与物质收支";
        case 58:return L"查看当前快照的全球累计收支";
        case 50:return L"按当前图层浏览区域，表内时刻固定，模拟继续运行";
        case 48:return L"加入或移除选区，首区为基准。仅影响当前视图";
        case 49:return L"清空临时比较，保留全部历史与标记";
        case parameters:return L"查看当前世界生成时的参数与锁定项";
        case 47:return L"查看初始参数、保存、载入、新建或重置星球";
        case 36:return L"选择预设，新建星球";
        case 37:return L"切换自动标签、仅画线、隐藏等值线";
        case 39:return L"载入最新有效存档或指定文件";
        case 40:return L"查看固定分级的全部边界";
        case 41:return L"关闭状态提醒";
        case 24:return L"以当前全球温度范围增强对比，再按恢复绝对色标";
        default:return a>=30&&a<=33?L"新建预设世界，替换当前世界":L"";
        }
    }
    void restart(HWND hwnd) noexcept{
        if(confirming)return;
        confirming=true;
        int answer=MessageBoxW(hwnd,L"恢复当前星球最初状态？本次运行的模拟进展、历史记录和标记将清除。磁盘存档和导出文件保留。",L"重置星球状态",MB_OKCANCEL|MB_DEFBUTTON2);
        if(answer==IDOK)try{
            auto cfg=world.engine().state().initial;
            Session next(cfg);
            auto frame=next.snapshot();
            auto selected=locate(Camera{}.project(0,0,1),cfg.n);
            S message=L"已恢复初态 · 暂停 · 1 倍 · 尚未保存";
            if(failTest||frame->config!=cfg||frame->seconds!=0||frame->ledger!=Ledger{}||
               !next.paused()||next.rate()!=1||next.count()||selected>=frame->cells.size())
                throw std::runtime_error("reset");
            static_assert(std::is_nothrow_move_assignable_v<Session>);
            world=std::move(next);snap=std::move(frame);id=selected;
            camera={};globe={};ui.items.clear();invalidateMap();++generation;compare.clear();back=0;layer=ordinaryLayer=Layer::terrain;
            source.clear();dirty=true;enhanced=drag=moved=false;hint.clear();status.swap(message);
        }catch(...){
            MessageBoxW(hwnd,L"初态重建失败。原世界已保留。",L"重置失败",MB_OK|MB_ICONWARNING);
        }
        MSG msg;
        while(PeekMessageW(&msg,hwnd,WM_TIMER,WM_TIMER,PM_REMOVE)){}
        confirming=false;
    }
    // Stage all allocations and derived state before the no-throw commit.
    void replace(Session next,int slotId,S message,S origin={},bool fallback=false){
        S note=fallback?message:S{};
        auto frame=next.snapshot();
        auto region=locate(Camera{}.project(0,0,1),frame->config.n);
        if(failTest||region>=frame->cells.size())throw std::runtime_error("candidate");
        world=std::move(next);snap=std::move(frame);id=region;presetId=slotId;
        camera={};back=0;layer=ordinaryLayer=Layer::terrain;enhanced=false;dirty=origin.empty();source.swap(origin);warning.swap(note);
        invalidateMap();++generation;compare.clear();ui.items.clear();ui.cancel();status.swap(message);
    }
    struct Guard {
        App& owner; HWND window;
        Guard(App& a,HWND w):owner(a),window(w){owner.confirming=true;}
        ~Guard(){
            MSG msg;
            while(PeekMessageW(&msg,window,WM_TIMER,WM_TIMER,PM_REMOVE)){}
            owner.confirming=false;
        }
    };
    // WM_INITDIALOG hook used only by --picker-test on the isolated test window.
    struct PickerCase { S path; bool initialized=false; };
    static UINT_PTR CALLBACK pickerHook(HWND child,UINT msg,WPARAM wp,LPARAM lp){
        if(msg==WM_TIMER&&wp==88){
            KillTimer(child,88);
            auto test=reinterpret_cast<PickerCase*>(GetWindowLongPtrW(child,GWLP_USERDATA));
            auto main=GetParent(child);
            if(!test->path.empty())SendMessageW(main,CDM_SETCONTROLTEXT,0x480,reinterpret_cast<LPARAM>(test->path.c_str()));
            PostMessageW(GetDlgItem(main,test->path.empty()?IDCANCEL:IDOK),BM_CLICK,0,0);
            return 0;
        }
        if(msg!=WM_INITDIALOG)return 0;
        auto test=reinterpret_cast<PickerCase*>(reinterpret_cast<OPENFILENAMEW*>(lp)->lCustData);
        test->initialized=true;
        SetWindowLongPtrW(child,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(test));
        SetTimer(child,88,300,nullptr);
        return 0;
    }
    void exchangeWorld(Command cmd,HWND hwnd,PickerCase* test=nullptr){
        Guard guard(*this,hwnd);
        bool wasDirty=dirty;
        try{
            wchar_t path[32768]{};
            if(cmd==Command::open){
                auto folder=slot();
                OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=hwnd;
                d.lpstrFilter=L"Observer (*.obs)\0*.obs\0\0";d.lpstrFile=path;
                d.nMaxFile=32768;d.lpstrInitialDir=folder.c_str();
                d.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
                if(test){
                    if(test->path.size()>=std::size(path))throw std::runtime_error("test path");
                    std::copy(test->path.begin(),test->path.end(),path);
                    d.Flags|=OFN_ENABLEHOOK|OFN_EXPLORER|OFN_DONTADDTORECENT;
                    d.lpfnHook=pickerHook;d.lCustData=reinterpret_cast<LPARAM>(test);
                }
                if(!GetOpenFileNameW(&d)){
                    if(CommDlgExtendedError())warning=L"文件选择器失败，原世界已保留";
                    return;
                }
            }
            if(cmd==Command::open){
                // Validate the exact file before prompting to save or discard anything.
                auto next=Session::load(path);
                if(!confirm(hwnd))return;
                auto& cfg=next.engine().state().initial;
                int n=classify(cfg);
                replace(std::move(next),n,L"已打开指定存档 · 新保存将另建一代",fs::path(path).filename().wstring());
            }else if(!confirm(hwnd))return;
            else if(cmd==Command::latest){
                bool fallback=false;
                auto next=Session::latest(slot(),fallback);
                int group=classify(next.engine().state().initial);
                replace(std::move(next),group,fallback?L"最新档损坏，已回退至有效存档":L"已恢复最新有效存档",fallback?L"回退存档":L"最新有效存档",fallback);
            }else if(cmd>=Command::wet&&cmd<=Command::methaneWorld){
                int n=int(cmd)-int(Command::wet);
                replace(Session(preset(presets[n])),n,L"已新建世界");
            }
        }catch(const std::system_error&){
            warning=status=wasDirty&&!dirty?L"已保存，但无法读取存档，原世界已保留":
                L"无法读取存档，请检查文件占用或权限 · 原世界已保留";
        }catch(...){
            warning=status=wasDirty&&!dirty?L"已保存，替换失败，保留原世界":L"替换失败，保留原世界";
        }
    }
    void action(int a,HWND hwnd){
        Command cmd=decode(a);
        if(cmd==Command::none||confirming)return;
        menuTip=0;
        if(a==59){
            if(page==57&&chartEnd)try{
                auto path=exportHistory(root.parent_path()/"ObserverExports");
                status=L"ObserverExports / "+path.filename().wstring();
                exportNotice=L"已导出至 ObserverExports";
            }catch(...){exportNotice=L"导出失败，请检查目录与空间";}
            return;
        }
        if((a==57||a==58)&&advanced&&!page){
            if(a==57&&!world.tracks().contains(id))return;
            chartEnd.reset();exportNotice.clear();page=returnKey=a;ui.focus=38;ui.items.clear();invalidateMap();return;
        }
        if(a==38&&(page==57||page==58)){
            page=0;ui.focus=returnKey;ui.items.clear();invalidateMap();return;
        }
        if(a==50&&advanced&&!page){
            exportNotice.clear();table.frame=snap;table.rebuild(currentField(),compare);
            page=50;ui.focus=51;ui.items.clear();invalidateMap();return;
        }
        if(page==50){
            if(a==56){
                if(table.rows.empty())return;
                try{
                    auto path=exportTable(root.parent_path()/"ObserverExports");
                    exportNotice=L"已导出 "+std::to_wstring(table.rows.size())+L" 行";
                    status=L"ObserverExports / "+path.filename().wstring();
                }catch(...){exportNotice=L"导出失败，请检查目录与可用空间";}
                return;
            }
            if(a==38||(a>=60&&a<=69)){
                if(a!=38){
                    auto k=table.start+size_t(a-60);
                    if(k>=table.rows.size())return;
                    choose(table.rows[k].id);
                    auto n=table.frame->cells[id].normal;
                    camera={atan2(n.y,n.x),asin(std::clamp(n.z,-1.,1.)),camera.zoom};
                }
                table.frame.reset();table.rows.clear();
                page=0;ui.focus=50;ui.items.clear();invalidateMap();return;
            }
            if(a==53||a==54){
                table.wheel=0;
                table.scroll(a==53?-1:1);
                ui.items.clear();
            }
            if(a==51||a==52||a==55){
                exportNotice.clear();
                if(a==51)table.sort=(table.sort+1)%3;
                if(a==52)table.filter=(table.filter+1)%3;
                if(a==55)table.frame=snap;
                ui.items.clear();
                table.rebuild(currentField(),compare);
            }
            return;
        }
        if(a==48||a==49){
            if(!advanced)return;
            auto it=std::find(compare.begin(),compare.end(),id);
            if(a==49)compare.clear();
            else if(it!=compare.end())compare.erase(it);
            else if(compare.size()<4)compare.push_back(id);
            return;
        }
        if(a==parameters&&(page==47||page==36||page==39)){
            page=parameters;returnKey=47;ui.focus=38;ui.items.clear();invalidateMap();return;
        }
        if(page==parameters&&a==38){
            page=47;ui.focus=parameters;ui.items.clear();invalidateMap();return;
        }
        if(a==47||((page==47||page==36||page==39)&&(a==36||a==39))||((page==36||page==39)&&a==38)){
            ui.focus=a==38?page:a==47?4:a==36?30:5;
            page=a==38?47:a;returnKey=47;
            ui.items.clear();invalidateMap();return;
        }
        if((page==47||page==36||page==39)&&a!=38){
            page=0;ui.focus=47;ui.items.clear();invalidateMap();
        }
        if(cmd==Command::open||cmd==Command::latest||(cmd>=Command::wet&&cmd<=Command::methaneWorld)){
            exchangeWorld(cmd,hwnd);return;
        }
        if(a==19&&!advanced)return;
        if(a>=10&&a<=19)invalidateMap();
        hint.clear();
        if(a==35){restart(hwnd);return;}
        if(a==41){warning.clear();status=L"提示已关闭";return;}
        if(a==37){labelMode=(labelMode+1)%3;return;}
        if(helpTopic(a)){
            if(page==23||helpTopic(page)){page=a;ui.focus=a;ui.items.clear();tracking=false;}
            return;
        }
        if(a==38&&helpTopic(page)){
            ui.focus=page;page=23;ui.items.clear();tracking=false;return;
        }
        if(a==23||a==40||a==38){
            if(a!=38)returnKey=a;
            page=a==38?0:a;
            ui.focus=page==23?42:page?38:returnKey;ui.items.clear();invalidateMap();return;
        }
        if(a==24){enhanced=!enhanced;invalidateMap();}
        if(a==19)layer=Layer::pressure;
        if(a==21||a==22)mode(a==22);
        if(a>=10&&a<(advanced?19:15))layer=Layer(a-10);
        if(a==1){if(world.paused()&&!checkHistory(world.rate()))return;world.pause(!world.paused());dirty=true;}
        if(a==2){if(!checkHistory(1))return;world.pause(true);advance(true);}
        if(a==3){world.speed(world.rate()==8?1:2*world.rate());dirty=true;}
        if(a==4)try{save();}catch(...){warning=status=L"保存失败，保留原世界";}
        if(a==6&&!world.tracks().contains(id)){
            if(world.count()==Session::maxSamples){status=L"历史容量已满，无法新增标记";return;}
            world.mark(id);dirty=true;back=0;status=L"已标记区域，每步记录 · 请保存进度";}
        if(a==7&&world.tracks().contains(id)&&back+1<world.tracks().at(id).size())++back;
        if(a==8&&back)--back;
        if(a==9&&!world.tracks().empty()){
            auto it=world.tracks().upper_bound(id);
            choose((it==world.tracks().end()?world.tracks().begin():it)->first);
            auto n=snap->cells[id].normal;
            camera={atan2(n.y,n.x),asin(n.z),camera.zoom};
        }
    }
    struct Parameter {S name,value;bool locked;};
    std::array<std::vector<Parameter>,2> initialParameters()const{
        const auto& cfg=snap->config;
        std::array<std::vector<Parameter>,2> columns;
        auto field=[&](int col,const char* key,S name,double value){
            char buf[64];
            auto [end,error]=std::to_chars(buf,buf+sizeof(buf),value,std::chars_format::general);
            if(error!=std::errc{})throw std::runtime_error("parameter display");
            columns[col].push_back({name,S(buf,end),cfg.locked.contains(key)});
        };
        auto item=[&](int col,S key,S value,bool locked=false){
            columns[col].push_back({key,value,locked});
        };
        item(0,L"世界种子",std::to_wstring(cfg.seed));
        item(0,L"地形种子",std::to_wstring(cfg.terrainSeed()),cfg.locked.contains("terrain"));
        item(0,L"网格",L"N"+std::to_wstring(cfg.n)+L"  ·  "+std::to_wstring(snap->cells.size())+L" 区");
        field(0,"mass",L"星球质量 / kg",cfg.mass);
        field(0,"radius",L"星球半径 / m",cfg.radius);
        field(0,"relief",L"地形起伏 / m",cfg.relief);
        field(0,"temperature",L"初始温度 / K",cfg.temperature);
        if(advanced)field(0,"pressure",L"氮气柱压 / Pa",cfg.pressure);
        field(0,"silica",L"SiO₂ / kg",cfg.silicaKg);
        field(0,"water",L"H₂O / kg",cfg.waterKg);
        field(0,"methane",L"CH₄ / kg",cfg.methaneKg);
        field(1,"star_mass",L"恒星质量 / kg",cfg.starMass);
        field(1,"star_radius",L"恒星半径 / m",cfg.starRadius);
        field(1,"luminosity",L"恒星光度 / W",cfg.luminosity);
        field(1,"axis",L"轨道半长轴 / m",cfg.axis);
        field(1,"ecc",L"轨道偏心率",cfg.ecc);
        field(1,"spin",L"自转周期 / s",cfg.spin);
        field(1,"tilt",L"自转轴倾角 / rad",cfg.tilt);
        field(1,"phase",L"轨道初相 / rad",cfg.phase);
        field(1,"rotation",L"自转初相 / rad",cfg.rotation);
        item(1,L"同步自转",cfg.synchronous?L"是":L"否");
        item(1,L"规则 / 数据版本",std::to_wstring(cfg.rules)+L" / "+std::to_wstring(cfg.data));
        return columns;
    }
    void draw(HDC dc,int w,int h){
        Canvas c{dc};ui.items.clear();
        c.fill(0,0,w,h,bg);
        int right=w-314;
        c.fill(0,0,w,70,panel);c.fill(0,69,w,1,line);
        c.fill(22,21,5,28,mint);
        c.label(38,16,L"OBSERVER",25,ink,true);
        ui.choice(c,192,16,87,38,L"普通模式",21,!advanced);
        ui.choice(c,283,16,87,38,L"进阶模式",22,advanced);
        c.label(392,17,clockText(snap->seconds),23,mint,true);
        int x=w-481;
        ui.button(c,x,16,84,38,world.paused()?L"▶  运行":L"Ⅱ  暂停",1,true);
        ui.button(c,x+90,16,100,38,L"单步 10 分钟",2);
        ui.button(c,x+196,16,60,38,std::to_wstring(world.rate())+L" ×",3);
        c.fill(x+272,22,1,26,line);
        ui.button(c,x+286,16,104,38,L"世界操作 ▾",47);
        ui.button(c,x+397,16,68,38,L"帮助",23);
        c.label(540,12,world.paused()?L"已暂停":L"运行中",14,muted);
        c.label(540,36,dirty||source.empty()?L"尚未保存":L"已保存",13,dirty||source.empty()?0xf4c47b:mint);
        gx=220;gy=80;int gw=right-gx-6,gh=h-230;
        // Only reuse the map buffer. Text, focus and exclusion boxes are laid out again.
        if(!displayed||displayed!=snap||shownGeneration!=generation||
           renderedId!=id||renderedLayer!=layer||renderedEnhance!=enhanced||
           projection.lon!=camera.lon||projection.lat!=camera.lat||projection.zoom!=camera.zoom||
           globe.width!=gw||globe.height!=gh){
            globe=render(*snap,camera,layer,gw,gh,id,enhanced);
            renderedId=id;renderedLayer=layer;renderedEnhance=enhanced;
        }
        BITMAPINFO bi{};auto& info=bi.bmiHeader;
        info.biSize=sizeof(info);info.biWidth=gw;info.biHeight=-gh;info.biPlanes=1;info.biBitCount=32;
        SetDIBitsToDevice(dc,gx,gy,gw,gh,0,0,0,gh,globe.pixels.data(),&bi,DIB_RGB_COLORS);
        int saved=SaveDC(dc);IntersectClipRect(dc,gx,gy,gx+gw,gy+gh);
        RECT tip{};
        if(tracking&&!drag&&!page){
            displayed=snap;shownGeneration=generation;
            if(!ui.hot)hint=inspect(hover);else if(ui.find(ui.hot))hint=help(ui.find(ui.hot)->action);
            if(!hint.empty()){
                int width=c.measure(hint)+22;
                int tx=std::clamp<int>(hover.x+16,8,w-width-8);
                int ty=hover.y>h-105?hover.y-44:hover.y+24;
                if(ui.hot&&ui.find(ui.hot)){
                    auto r=ui.find(ui.hot)->rect;
                    ty=r.bottom>h-98?r.top-38:r.bottom+6;
                }
                tip={tx,ty,tx+width,ty+32};
            }
        }
        tags.clear();
        double major=layer==Layer::terrain?(camera.zoom<1.5?1000:500):
                     layer==Layer::depth?(camera.zoom<3?500:200):globe.interval*2;
        auto primary=[&](double v){return major>0&&std::abs(std::remainder(v,major))<1e-6;};
        if(labelMode!=2){
            SelectObject(dc,GetStockObject(DC_PEN));
            for(auto a:globe.lines){
                bool strong=primary(a.value);
                auto pixel=globe.pixels[std::clamp(a.y,0,gh-1)*gw+std::clamp(a.x,0,gw-1)];
                bool dark=((pixel>>8)&255)<105;
                SetDCPenColor(dc,rgb(dark?(strong?0x8bc9df:0x477098):(strong?0x273e48:0x54746b)));
                MoveToEx(dc,gx+a.x,gy+a.y,nullptr);LineTo(dc,gx+a.u,gy+a.v);
            }
        }
        if(!labelMode&&!drag){
            int budget=std::min<int>(camera.zoom<1.5?6:camera.zoom<3?5:4,gw*gh/55000);
            std::vector<double> levels;
            for(auto a:globe.lines){
                if(int(tags.size())>=budget)break;
                if(!primary(a.value)||std::find(levels.begin(),levels.end(),a.value)!=levels.end())continue;
                int x=gx+a.x,y=gy+a.y;
                if(y<gy+94||y>gy+gh-22||x<gx+60||x>gx+gw-60)continue;
                S label=number(a.value,0)+(layer==Layer::temperature?L" K":layer==Layer::pressure?L" hPa":L" m");
                int half=c.measure(label,12)/2+7;
                RECT r{x-half,y-10,x+half,y+10},pad=r,tmp{};
                InflateRect(&pad,36,25);
                if(IntersectRect(&tmp,&pad,&tip))continue;
                bool blocked=false;
                for(auto b:tags)if(IntersectRect(&tmp,&pad,&b))blocked=true;
                for(int j=r.top-4;j<r.bottom+4&&!blocked;++j)
                    for(int i=r.left-4;i<r.right+4;++i){
                        auto pick=globe.pick(i-gx,j-gy);
                        if(pick==id||pick==Globe::space){blocked=true;break;}
                    }
                if(blocked)continue;
                tags.push_back(r);levels.push_back(a.value);
                c.fill(r.left,r.top,half*2,20,panel);
                c.label(r.left,r.top+1,label,12,ink,false,half*2);
            }
        }
        RestoreDC(dc,saved);
        ui.section(c,14,82,196,advanced?384:285,L"观察图层");
        for(int i=0;i<(advanced?9:5);i++)ui.choice(c,26,124+(advanced?29:37)*i,172,advanced?27:33,layers[i],10+i,int(layer)==i);
        if(advanced)ui.choice(c,26,385,172,27,L"氮气柱压",19,layer==Layer::pressure);
        ui.button(c,26,advanced?420:319,172,32,labelMode==0?L"等值线  ·  自动标注":labelMode==1?L"等值线  ·  仅线":L"等值线  ·  已隐藏",37);

        if(advanced){
            bool included=std::find(compare.begin(),compare.end(),id)!=compare.end();
            ui.section(c,14,474,196,200,L"同刻比较");
            ui.button(c,114,481,84,28,L"区域表",50);
            ui.button(c,26,515,108,28,included?L"移除选区":L"加入选区",48,included,included||compare.size()<4);
            ui.button(c,140,515,58,28,L"清空",49,false,!compare.empty());
            if(compare.empty()){
                c.label(28,561,L"选择地图区域加入比较",14,ink);
                c.label(28,590,L"首区为基准，最多四区",14,muted);
                c.label(28,617,L"切换图层查看对应差值",14,muted);
            }else{
                S unit=layer==Layer::pressure?L"hPa":layer==Layer::light?L"W/m²":
                    layer==Layer::temperature?L"K":int(layer)>=4?L"mol":L"m";
                c.label(27,550,(layer==Layer::phase?S(L"液相"):S(layers[int(layer)]))+L" Δ / "+unit,13,mint);
                for(size_t i=0;i<compare.size();++i){
                    auto delta=difference(*snap,compare[i],compare[0]);
                    S value=i==0?L"基准":!delta?L"不可比较":
                        (*delta>0?S(L"+"):S{})+number(*delta,4);
                    ui.field(c,26,572+23*i,L"#"+std::to_wstring(compare[i]),value,70);
                }
            }
        }
        int mid=(gx+right)/2;
        c.fill(gx,gy,gw,36,bg);
        c.label(gx+12,89,S(presetId==customSlot?L"自定义星球":names[presetId])+L"   /   "+layers[int(layer)],16,ink,true);
        c.label(right-130,90,L"N "+std::to_wstring(snap->config.n)+L"   /   "+std::to_wstring(snap->cells.size()),13,muted);
        S unit=layer==Layer::pressure?L"hPa":layer==Layer::light?L"W/m²":layer==Layer::temperature?L"K":int(layer)>=5?L"mol":L"m";
        if(layer!=Layer::phase){
            auto& g=globe;
            auto title=g.legend(layer)+L" "+unit;
            c.label(gx,h-146,title,title.size()>60?12:14,ink,true,gw);
            S msg=g.missing?L"缺测或无效 "+std::to_wstring(g.missing):L"有效 "+std::to_wstring(g.valid);
            if(g.outside)msg+=L" · 粉色超界 "+std::to_wstring(g.outside);
            if(g.interval)msg+=labelMode==2?L" · 已隐藏线":L" · 主线 "+number(major,0)+L" / 次线 "+number(g.interval,0)+unit;
            if(g.uniform)msg+=L" · 均匀";
            else if(g.valid&&g.interval&&g.lines.empty())msg+=L" · 无可见等值线";
            c.label(gx,h-122,msg,13,muted,false,gw);
            if(layer==Layer::terrain||layer==Layer::depth){
                auto b=bands(layer);
                int left=mid-192;
                for(int i=0;i<int(b.size());++i)c.fill(left+i*320/b.size(),h-99,320/b.size(),10,b[i].color);
                c.label(left,h-81,layer==Layer::terrain?L"低    −3000 至 3000 m    高":L"浅    0 至 10000 m    深",13,ink);
                c.label(left+194,h-81,L"固定非等距",13,muted);
                ui.button(c,left+328,h-104,82,33,L"分级表",40);
            }else{
            for(int i=0;i<310;i++)c.fill(mid-155+i,h-96,1,7,ramp(layer,i/309.));
            auto scale=(g.enhanced?L"局部增强 · ":L"绝对色标 · ")+number(g.from,g.enhanced?12:0)+L" ~ "+number(g.to,g.enhanced?12:0)+L" "+unit;
            c.label(gx,h-82,scale,14,g.enhanced?0xffc279:mint,false,gw);
            }
            if(layer==Layer::temperature)ui.button(c,mid-52,120,104,28,enhanced?L"恢复绝对色标":L"局部增强",24,enhanced);
            if(layer==Layer::light){
                auto z=snap->star.direction.z;
                c.label(gx,120,L"直射纬度 "+number(asin(z)*180/3.141592653589793)+L"° · 0 为夜侧或晨昏线",13,mint,false,gw);
            }
        }else{
            c.label(mid-170,h-112,L"冰",16,0xe3f6ff,true);
            c.label(mid-100,h-112,L"液体",16,0x19b6bc,true);
            c.label(mid,h-112,L"封闭蒸气",16,0xc986ee,true);
            c.label(mid+116,h-112,L"无库存",16,muted);
            c.label(mid-215,h-79,L"按相份额混色 · 等效深度不足 1 cm 降低着色强度",13,muted,false,430);
        }
        c.fill(right,86,298,h-136,panel);
        x=right+16;
        auto& cell=snap->cells[id];
        c.label(x,101,L"区域   #"+std::to_wstring(id),21,ink,true);
        bool marked=world.tracks().contains(id);
        ui.button(c,x+180,99,86,32,marked?L"已标记":L"＋ 标记",6,marked,!marked);
        auto item=[&](int y,S key,S val){
            ui.field(c,x,y,key,val);
        };
        using namespace display;
        auto temp=query(*snap,id,Field::temperature);
        c.fill(x,139,266,32,0x19353e);
        c.label(x+8,145,layer==Layer::phase?L"液相":layers[int(layer)],14,mint,true);
        c.label(x+107,145,reading(*snap,id),14,ink,true);
        int lineY=179;
        auto row=[&](Layer field,S key,S text){
            if(field!=layer&&lineY<=254){item(lineY,key,text);lineY+=23;}
        };
        row(Layer::temperature,L"地表温度",temp.raw?number(*temp.raw,6)+L" K":L"无效");
        row(Layer::terrain,L"高程",number(cell.bedM)+L" m");
        row(Layer::depth,L"液深",depthText(cell.depthM));
        row(Layer::light,L"日照",number(cell.light.incident)+L" W/m²");
        if(lineY<=254)item(lineY,L"气层温度",cell.light.airK?number(*cell.light.airK)+L" K":L"无气层");
        c.fill(x,275,266,1,line);
        if(!advanced){
            c.label(x,288,L"区域环境",14,mint,true);
            item(320,L"地表液体",cell.depthM==0?L"无液体":snap->config.waterKg?L"水":L"甲烷");
        }else{
        auto pressure=query(*snap,id,Field::pressure);
        if(layer!=Layer::pressure)item(281,L"氮气柱压",pressure.status==Status::noAir?L"无气层":pressure.raw?number(*pressure.raw/100)+L" hPa":L"无效");
        c.label(x,304,L"物种库存    /    mol",14,mint,true);
        for(int k=0;k<4;k++)item(327+k*20,layers[5+k],number(cell.mol[k],4));
        auto phaseText=[&](Field f){
            auto d=query(*snap,id,f);
            return d.raw?number(*d.raw):S(d.status==Status::unsupported?L"不支持":L"不适用");
        };
        item(407,L"固相 · 可凝物",phaseText(Field::solid));
        item(429,L"液相",phaseText(Field::liquid));
        item(451,L"封闭汽相",phaseText(Field::vapour));
        }
        c.fill(x,483,266,1,line);
        if(advanced){
            ui.button(c,x,493,89,28,L"历史分析",57,false,marked);
            ui.button(c,x+94,493,68,28,L"账本",58);
        }else c.label(x,497,L"区域历史",15,mint,true);
        ui.button(c,x+167,493,99,28,L"下个标记",9,false,!world.tracks().empty());
        if(marked){
            auto& track=world.tracks().at(id);
            auto& s=track[track.size()-1-back];
            ui.button(c,x,532,40,27,L"〈",7);ui.button(c,x+225,532,40,27,L"〉",8);
            c.label(x+43,536,clockText(s.seconds),14,ink,false,178);
            item(563,L"地表",number(s.surfaceK)+L" K");
            item(584,L"可凝物 / mol",number(s.mol[2]+s.mol[3]));
            auto sum=[](auto& a){return std::accumulate(a.begin(),a.end(),0.);};
            item(605,L"流入 / mol",back+1==track.size()?L"起始点":number(sum(s.incoming)));
            item(626,L"流出 / mol",back+1==track.size()?L"起始点":number(sum(s.outgoing)));
        }else{
            c.label(x,537,L"标记后记录每 600 秒的区域库存",14,muted);
            c.label(x,560,L"及液体进出量。无微观轨迹。",14,muted);
        }
        S capacity=L"记录 "+std::to_wstring(world.count())+L" / "+std::to_wstring(Session::maxSamples);
        bool full=false;
        if(!world.tracks().empty()){
            auto left=(Session::maxSamples-world.count())/world.tracks().size();
            full=left==0;
            capacity+=full?L" · 容量已满":L" · 余 "+std::to_wstring(left)+L" 步";
        }
        c.label(x,h-73,capacity,13,full?0xffbe77:muted);
        c.fill(0,h-37,w,37,panel);
        if(!page&&tip.right)ui.tip(c,tip,hint);
        if(page){
            ui.items.clear();
            static constexpr const wchar_t* topics[]={L"观察地图",L"模拟时间",L"世界与存档",L"区域与历史",L"键盘快捷键",L"进阶研究与导出"};
            bool worldPage=page==47||page==36||page==39;
            int anchor=w-(worldPage?91:16)-184;
            int left=anchor-580,top=60,row=top+54;
            auto surface=[&](int x,int y,int width,int height){
                c.fill(x-1,y-1,width+2,height+2,0x345260);
                c.fill(x,y,width,height,panel);
            };
            if(page==57||page==58){
                int x=(w-780)/2,y=(h-544)/2;
                surface(x,y,780,544);
                ui.button(c,x+656,y+14,100,32,L"关闭 Esc",38);
                if(page==57){
                    auto& track=world.tracks().at(id);
                    chartEnd=track.size()-1-back;
                    auto [first,last,low,high,total,incoming,outgoing,gap]=summarize(track,*chartEnd);
                    auto& a=track[first];auto& b=track[last];
                    c.label(x+24,y+20,L"区域 #"+std::to_wstring(id)+L"   /   历史地表温度",18,mint,true);
                    c.label(x+24,y+65,clockText(a.seconds)+L"    →    "+clockText(b.seconds)+
                        L"     ·     "+std::to_wstring(last-first+1)+L" 个样本",15,ink);
                    double span=b.seconds-a.seconds;
                    c.fill(x+24,y+111,732,185,bg);
                    c.label(x+34,y+124,number(high,8)+L" K",13,muted);
                    c.label(x+34,y+263,number(low,8)+L" K",13,muted);
                    auto pen=SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,rgb(mint));
                    for(size_t i=first;i<=last;++i){
                        auto& point=track[i];
                        int px=x+172+(span?int(560*(point.seconds-a.seconds)/span):0);
                        int py=y+204-(high>low?int(144*((point.surfaceK-low)/(high-low)-.5)):0);
                        if(i==first||point.seconds-track[i-1].seconds!=Session::dt)MoveToEx(dc,px,py,nullptr);
                        else LineTo(dc,px,py);
                        c.fill(px-1,py-1,3,3,mint);
                    }
                    SelectObject(dc,pen);
                    c.label(x+24,y+310,L"局部纵轴   ·   极差 "+number(high-low,6)+L" K    ·    横轴为模拟时间，间隔 600 s",14,muted);
                    ui.field(c,x+24,y+351,L"样本均温",number(total/(last-first+1),8)+L" K");
                    ui.field(c,x+400,y+351,L"时段温差",span?number(b.surfaceK-a.surfaceK,6)+L" K":L"样本不足");
                    ui.field(c,x+24,y+386,L"平均变化率",gap?L"时段有缺口":span?number((b.surfaceK-a.surfaceK)*3600/span,6)+L" K/h":L"样本不足");
                    ui.field(c,x+400,y+386,L"净流入",gap?L"时段有缺口":span?number(incoming-outgoing,6)+L" mol":L"样本不足");
                    ui.field(c,x+24,y+421,L"累计流入",gap?L"时段有缺口":span?number(incoming,6)+L" mol":L"样本不足");
                    ui.field(c,x+400,y+421,L"累计流出",gap?L"时段有缺口":span?number(outgoing,6)+L" mol":L"样本不足");
                    ui.button(c,x+24,y+475,100,32,L"前一时刻",7,false,first<last);
                    ui.button(c,x+134,y+475,100,32,L"后一时刻",8,false,back>0);
                    ui.button(c,x+468,y+14,176,32,L"导出历史 CSV · "+std::to_wstring(last-first+1)+L" 行",59);
                    if(!exportNotice.empty())c.label(x+478,y+67,exportNotice,14,mint);
                    c.label(x+276,y+482,back?L"历史光标固定，球面仍为当前世界":L"跟随最新样本，最多显示最近 144 步",14,muted);
                }else{
                    auto& book=snap->ledger;
                    c.label(x+24,y+20,L"全球累计账本   /   "+clockText(snap->seconds),18,mint,true);
                    int row=y+76;
                    auto field=[&](S name,long double value,S unit=L" J"){
                        std::wostringstream text;text<<std::scientific<<std::setprecision(10)<<value<<unit;
                        ui.field(c,x+26,row,name,text.str(),276);row+=38;
                    };
                    field(L"入射能量",book.incident);field(L"反射能量",book.reflected);
                    field(L"吸收能量",book.absorbed);field(L"向外辐射",book.outgoing);
                    field(L"地表向气层传热",book.surfaceToAir);field(L"水平交换总量",book.horizontalGross);
                    field(L"能量变化",book.energyChange);field(L"数值残差",book.residual);
                    field(L"迁移物质",book.movedMol,L" mol");field(L"物质携带能量",book.carriedJ);
                    ui.field(c,x+26,row,L"物理子步",std::to_wstring(book.substeps),276);
                    c.label(x+26,y+502,L"内部交换与外部收支分列，不能重复加总。",14,muted);
                }
            }else if(page==50){
                auto bounds=RegionTable::bounds(w,h);
                int x=bounds.left,y=bounds.top;
                surface(x,y,780,606);
                c.label(x+22,y+17,S(L"区域表   /   ")+(layer==Layer::phase?L"液相":layers[int(layer)]),18,mint,true);
                c.label(x+285,y+18,L"固定快照  "+clockText(table.frame->seconds),15,ink);
                ui.button(c,x+560,y+12,92,32,L"刷新快照",55);
                ui.button(c,x+662,y+12,96,32,L"关闭 Esc",38);
                ui.button(c,x+22,y+60,142,32,table.sort==0?L"按区域编号":table.sort==1?L"原值升序":L"原值降序",51);
                ui.button(c,x+174,y+60,142,32,table.filter==0?L"全部区域":table.filter==1?L"仅有效值":L"比较集合",52);
                c.label(x+330,y+67,L"点击编号定位到当前世界",14,muted);
                ui.button(c,x+526,y+60,232,32,L"导出筛选结果 CSV · "+std::to_wstring(table.rows.size())+L" 行",56,false,!table.rows.empty());
                c.label(x+254,y+557,exportNotice.empty()?L"导出到程序目录 / ObserverExports":exportNotice,13,mint);
                int lineY=y+110;
                ui.field(c,x+24,lineY,L"区域编号",L"区域原值",114);
                c.label(x+339,lineY,L"纬度 / °",14,muted);c.label(x+451,lineY,L"经度 / °",14,muted);
                c.label(x+570,lineY,L"面积 / m²",14,muted);
                if(table.rows.empty())c.label(x+24,lineY+54,L"当前筛选没有区域",15,muted);
                for(size_t i=0;i<10&&table.start+i<table.rows.size();++i){
                    auto r=table.rows[table.start+i].id;
                    auto& cell=table.frame->cells[r];auto n=cell.normal;
                    int top=lineY+30+40*i;
                    ui.button(c,x+22,top,92,32,L"#"+std::to_wstring(r),60+int(i),r==id);
                    c.label(x+138,top+6,reading(*table.frame,r),14,ink);
                    c.label(x+339,top+6,number(asin(std::clamp(n.z,-1.,1.))*180/3.141592653589793,4),14,ink);
                    c.label(x+451,top+6,number(atan2(n.y,n.x)*180/3.141592653589793,4),14,ink);
                    c.label(x+570,top+6,number(cell.areaM2,6),14,ink);
                }
                c.label(x+24,y+557,std::to_wstring(table.rows.size())+L" 区域    第 "+
                    std::to_wstring(table.rows.empty()?0:1+table.start/10)+L" / "+std::to_wstring((table.rows.size()+9)/10)+L" 页",14,ink);
                ui.button(c,x+546,y+550,100,32,L"上一页",53,false,table.start>0);
                ui.button(c,x+658,y+550,100,32,L"下一页",54,false,table.start+10<table.rows.size());
            }else if(page==parameters){
                int x=(w-920)/2,y=(h-566)/2;
                surface(x,y,920,566);
                c.label(x+26,y+19,S(L"初始参数   /   ")+(presetId==customSlot?L"自定义星球":names[presetId]),18,mint,true);
                ui.button(c,x+780,y+14,114,34,L"返回  Esc",38);
                auto data=initialParameters();
                for(int side:{0,1}){
                    int dx=x+26+side*450;
                    c.label(dx,y+68,side?L"恒星与轨道":L"星球与物质",15,ink,true);
                    c.fill(dx,y+99,415,1,line);
                    int dy=y+114;
                    for(const auto& field:data[side]){
                        ui.field(c,dx,dy,field.name,field.value,164);
                        if(field.locked)c.label(dx+371,dy,L"锁定",13,mint);
                        dy+=35;
                    }
                }
                c.fill(x+26,y+508,868,1,line);
                c.label(x+26,y+524,L"锁定项在重新随机时保持不变。这里显示生成时的数值。",14,muted);
            }else if(worldPage){
                surface(anchor,top,184,212);
                ui.menuRow(c,anchor+4,top+5,176,L"保存",4);
                ui.menuRow(c,anchor+4,top+43,176,L"载入",39,true,page==39);
                ui.menuRow(c,anchor+4,top+81,176,L"新建星球",36,true,page==36);
                ui.menuRow(c,anchor+4,top+119,176,L"初始参数",parameters);
                c.fill(anchor+12,top+161,160,1,line);
                ui.menuRow(c,anchor+4,top+166,176,L"重置当前星球…",35);
                if(page==39){
                    surface(anchor-202,top+39,200,84);
                    ui.menuRow(c,anchor-198,top+43,192,L"载入最新有效存档…",5);
                    ui.menuRow(c,anchor-198,top+81,192,L"选择存档文件…",20);
                }else if(page==36){
                    surface(anchor-202,top+77,200,160);
                    for(int k=0;k<4;++k)ui.menuRow(c,anchor-198,top+81+38*k,192,names[k],30+k);
                }
                if(menuTip&&ui.hot==menuTip){
                    if(auto b=ui.find(menuTip)){
                        S note=help(menuTip);
                        int width=c.measure(note)+22;
                        int right=b->rect.right;
                        int y=page==36?top+246:top+222;
                        ui.tip(c,{right-width,y,right,y+32},note);
                    }
                }
            }else if(page!=40){
                surface(anchor,top,184,10+38*int(std::size(topics)));
                for(int i=0;i<int(std::size(topics));++i){
                    auto key=i==5?researchHelp:42+i;
                    ui.menuRow(c,anchor+4,top+5+38*i,176,topics[i],key,true,page==key);
                }
                if(helpTopic(page)){
                std::vector<std::pair<const wchar_t*,const wchar_t*>> entries;
                auto entry=[&](const wchar_t* key,const wchar_t* text){entries.emplace_back(key,text);};
                switch(page){
                case 42:
                    entry(L"旋转与缩放",L"拖动球面旋转，在地图上滚动滚轮缩放。");
                    entry(L"悬停预览",L"停留一秒查看当前图层的数值、单位和时刻。");
                    entry(L"点击固定",L"单击选中区域，右栏持续显示该区域的读数。");
                    entry(L"区域原值",L"悬停和选区读数都来自所选网格的原始数据。");
                    entry(L"等值线",L"线条由网格插值得出，线值可能与区域原值不同。");
                    entry(L"显示标注",L"点击等值线按钮切换自动标注、仅线和隐藏。");
                    entry(L"分级表",L"在高程或液深图例旁查看各色带的实际范围。");
                    entry(L"局部增强",L"按当前温度范围增强对比，仅改变显示。");
                    break;
                case 43:
                    entry(L"运行与暂停",L"点击顶部运行按钮开始模拟，再次点击暂停。");
                    entry(L"单步 10 分钟",L"推进 600 秒模拟时间，然后暂停。");
                    entry(L"倍率",L"点击倍率切换每次调度推进的步数。");
                    entry(L"查看帮助",L"打开帮助期间，运行中的模拟仍会继续。");
                    break;
                case 44:
                    entry(L"新建星球",L"从四种预设中选择，新世界需要主动保存。");
                    entry(L"初始参数",L"查看世界种子、生成参数和锁定项。");
                    entry(L"保存",L"新建一代存档，并保留旧档。");
                    entry(L"载入最新",L"损坏档可回退。文件被占用时保留当前世界。");
                    entry(L"选择存档",L"打开指定的 .obs 文件替换当前世界。");
                    entry(L"自定义星球",L"可用命令行 --viewer-world 生成初始存档。");
                    entry(L"保存位置",L"自定义星球后续保存在 ObserverSaves/custom。");
                    entry(L"重置当前星球",L"按原参数和种子恢复初态，确认后清除当前进展、");
                    entry(L"",L"区域标记和历史。磁盘上的旧档和导出文件保留。");
                    break;
                case 45:
                    entry(L"标记",L"先点击区域，再点右栏的标记按钮开始记录。");
                    entry(L"下个标记",L"定位到下一个已标记区域。");
                    entry(L"区域历史",L"点击时间两侧的箭头翻阅样本，不改变模拟时钟。");
                    entry(L"保存记录",L"保存当前世界时一并保留标记与历史。");
                    entry(L"进阶区域表",L"按打开时的快照排序，刷新后才更新读数。");
                    entry(L"区域表翻页",L"在表内滚动滚轮，或按 Page Up / Page Down。");
                    entry(L"区域定位",L"点击编号，在当前世界定位到该区域。");
                    break;
                case 46:
                    entry(L"Tab",L"切换普通和进阶模式，保留观察位置。");
                    entry(L"1 – 5   /   6 – 9",L"选择环境层或进阶库存层。柱压仅在进阶模式显示。");
                    entry(L"空格",L"运行或暂停。");
                    entry(L"→",L"推进 10 分钟模拟时间，然后暂停。");
                    entry(L"S",L"保存当前世界。");
                    entry(L"F6 / Shift + F6",L"向后或向前移动控件焦点。");
                    entry(L"Enter / Esc",L"执行焦点操作或退出焦点。");
                    entry(L"帮助内",L"上下键选择，Enter 打开，Esc 逐级返回。");
                    break;
                case researchHelp:
                    entry(L"同刻比较",L"最多选取四区，差值为各区原值减去首区原值。");
                    entry(L"液深与柱压",L"无液按零米计算，无气层时不计算柱压差。");
                    entry(L"区域表导出",L"导出筛选后的所有页。柱压以 Pa 写入。");
                    entry(L"历史分析",L"标记后可查看地温，最多显示 145 个样本。");
                    entry(L"历史光标",L"后退可固定时刻，回到末尾后跟随最新记录。");
                    entry(L"样本均温",L"当前区域窗口内各次采样的算术平均值。");
                    entry(L"历史导出",L"仅导出图中时段。首行和缺口的区间值留空。");
                    entry(L"四边流量",L"单位 mol，按网格局部下、右、上、左排列。");
                    entry(L"全球账本",L"内部传热和物质迁移不能重复计入外部收支。");
                    entry(L"文件位置",L"CSV 存在程序旁的 ObserverExports 文件夹。");
                    entry(L"数据范围",L"CSV 不含完整世界配置，复现时请保留存档。");
                    break;
                }
                surface(left,top,578,60+42*int(entries.size()));
                c.label(left+22,top+15,topics[page==researchHelp?5:page-42],16,mint,true);
                for(auto [key,text]:entries){ui.field(c,left+22,row,key,text,145);row+=42;}
                }
            }else{
                left=gx+(gw-580)/2;top=h/2-294;row=top+74;
                ui.section(c,left,top,580,588,L"固定分级表  /  米");
                ui.button(c,left+468,top+9,96,32,L"关闭  Esc",38);
                auto b=bands(layer);
                for(size_t i=0;i<b.size();++i){
                    double end=i+1<b.size()?b[i+1].from:globe.to;
                    c.fill(left+28,row,64,17,b[i].color);
                    auto fmt=[](double v){return number(v,v==.01?2:0);};
                    S label=fmt(b[i].from)+L"  至  "+fmt(end)+L" m";
                    if(!i&&layer==Layer::depth)label+=L"   痕量，排除 0";
                    c.label(left+110,row,label,14,ink);row+=23;
                }
                c.label(left+28,top+516,L"各段含左端，最后一段含上限。等值线按网格插值。",14,ink);
                c.label(left+28,top+544,L"灰色为无液，紫灰为缺测，粉色为超界。",14,muted);
            }
        }
        c.label(22,h-29,warning.empty()?status:warning,14,warning.empty()?mint:0xffbe77);
        if(!warning.empty()&&!page)ui.button(c,w-114,h-33,96,28,L"关闭提醒",41);
        else c.label(w-306,h-29,L"纯相封闭模型   ·   无云雨与行星化学",14,muted);
    }
};
App* app=nullptr;
uint64_t processTicks(){
    FILETIME created,exit,kernel,user;
    if(!GetProcessTimes(GetCurrentProcess(),&created,&exit,&kernel,&user))throw std::runtime_error("cpu");
    auto ticks=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
    return ticks(kernel)+ticks(user);
}
void paint(HWND hwnd,HDC screen,bool preview=false){
    RECT rect{};GetClientRect(hwnd,&rect);
    if(rect.right<1||rect.bottom<1)return;
    using DpiQuery=UINT (WINAPI *)(HWND);
    static auto getDpi=reinterpret_cast<DpiQuery>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));
    auto vp=Viewport::fit(rect.right,rect.bottom,getDpi?getDpi(hwnd):96);
    vp.width=std::max(vp.width,1090);vp.height=std::max(vp.height,720);
    app->viewport=vp;
    int w=vp.width,h=vp.height;
    HDC dc=CreateCompatibleDC(screen);
    BITMAPINFO bi{};auto& info=bi.bmiHeader;info.biSize=sizeof(info);
    info.biWidth=w;info.biHeight=-h;info.biPlanes=1;info.biBitCount=32;
    void* pixels=nullptr;
    auto bmp=CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    auto old=SelectObject(dc,bmp);
    
    app->draw(dc,w,h);
    app->ui.finish();
    app->displayed=app->snap;app->shownGeneration=app->generation;
    app->projection=app->camera;
    if(preview){
        GdiFlush();
        BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);
        file.bfSize=file.bfOffBits+4*w*h;
        std::ofstream out("viewer-preview.bmp",std::ios::binary);
        out.write((char*)&file,sizeof(file));out.write((char*)&info,sizeof(info));out.write((char*)pixels,4*w*h);
    }else if(w==rect.right&&h==rect.bottom)BitBlt(screen,0,0,w,h,dc,0,0,SRCCOPY);
    else{
        int oldMode=SetStretchBltMode(screen,HALFTONE);
        POINT origin{};SetBrushOrgEx(screen,0,0,&origin);
        StretchBlt(screen,0,0,rect.right,rect.bottom,dc,0,0,w,h,SRCCOPY);
        SetBrushOrgEx(screen,origin.x,origin.y,nullptr);
        SetStretchBltMode(screen,oldMode);
    }
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
// Exercise the actual modal loop on this test window only.
int response=0,dialogs=0;
void CALLBACK answerBox(HWND win,UINT,UINT_PTR,DWORD){
    HWND dlg=nullptr;
    EnumThreadWindows(GetCurrentThreadId(),[](HWND h,LPARAM p)->BOOL{
        wchar_t name[40]{};GetClassNameW(h,name,40);
        if(S(name)==L"#32770"){*reinterpret_cast<HWND*>(p)=h;return FALSE;}
        return TRUE;
    },reinterpret_cast<LPARAM>(&dlg));
    if(!dlg)return;
    wchar_t title[64]{};GetWindowTextW(dlg,title,64);
    if(!app->confirming)return;
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --gallery")){
        RECT r{};GetWindowRect(dlg,&r);
        int w=r.right-r.left,h=r.bottom-r.top;
        auto dc=CreateCompatibleDC(nullptr);
        BITMAPINFO bi{};auto& info=bi.bmiHeader;
        info.biSize=sizeof(info);info.biWidth=w;info.biHeight=-h;info.biPlanes=1;info.biBitCount=32;
        void* pixels=nullptr;
        auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
        auto old=SelectObject(dc,bmp);
        if(PrintWindow(dlg,dc,0)){
            GdiFlush();
            BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);
            file.bfSize=file.bfOffBits+4*w*h;
            std::ofstream out("confirmation.bmp",std::ios::binary);
            out.write((char*)&file,sizeof(file));out.write((char*)&info,sizeof(info));out.write((char*)pixels,4*w*h);
        }
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --picker-test")&&S(title)!=L"Observer")return;
    ++dialogs;
    SendMessageW(win,WM_TIMER,1,0);
    if(response==1||S(title)==L"重置失败")PostMessageW(dlg,WM_CLOSE,0,0);
    else if(response==2)PostMessageW(dlg,WM_KEYDOWN,VK_ESCAPE,0);
    else PostMessageW(GetDlgItem(dlg,response==5?IDYES:response==0?IDCANCEL:IDOK),BM_CLICK,0,0);
}
int resetTest(HWND win,App& a){
    a.root=fs::temp_directory_path()/("reset-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    if(!fs::create_directory(a.root))return 20;
    auto bytes=[](fs::path p){
        std::ifstream in(p,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in),{});
    };
    auto csv=a.root/"export.csv";std::ofstream(csv)<<"unchanged";
    SetTimer(win,99,60,answerBox);
    for(bool research:{false,true}){
        auto cfg=preset("wet");cfg.n=8;lock(cfg,"terrain");cfg.seed=12345;
        a.world=Session(cfg);a.resetView();a.mode(research);a.choose(15);
        a.camera.zoom=2;a.world.mark(15);a.world.speed(4);a.world.pause(false);a.advance(false);
        auto file=a.world.save(a.slot());auto prev=bytes(file);
        a.world=Session::load(file);a.refresh();a.back=1;a.dirty=research;
        auto frame=a.snap;auto before=a.world.engine().state();auto tracks=a.world.tracks();
        auto ledger=a.world.engine().ledger();
        for(response=0;response<4;++response){
            a.failTest=response==3;a.restart(win);
            if(a.snap!=frame||a.world.engine().state()!=before||a.world.tracks()!=tracks||
               a.world.engine().ledger()!=ledger||a.world.paused()||a.world.rate()!=4||
               a.dirty!=research||a.back!=1||a.id!=15||a.camera.zoom!=2)return 21;
        }
        a.failTest=false;
        Session fresh(cfg);
        for(int i=0;i<2;i++){
            a.restart(win);
            if(a.world.engine().state()!=fresh.engine().state()||a.world.count()||a.back||
               a.snap->seconds||a.snap->ledger!=Ledger{}||a.world.rate()!=1||
               !a.world.paused()||!a.dirty||a.advanced!=research)return 22;
        }
        a.save();a.world=Session::latest(a.slot(),a.failTest);
        a.advance(true);fresh.step();
        if(a.world.engine().state()!=fresh.engine().state()||a.world.engine().ledger()!=fresh.engine().ledger()||
           bytes(file)!=prev||bytes(csv)!="unchanged"||Session::load(file).tracks()!=tracks)return 23;
    }
    KillTimer(win,99);fs::remove_all(a.root);
    return dialogs>=14?0:24;
}
LRESULT CALLBACK handle(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)try{
    auto& a=*app;
    POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    if(msg!=WM_MOUSEWHEEL)p=a.viewport.logical(p);
    switch(msg){
    case WM_DPICHANGED:{
        auto bounds=reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd,nullptr,bounds->left,bounds->top,bounds->right-bounds->left,
                     bounds->bottom-bounds->top,SWP_NOZORDER|SWP_NOACTIVATE);
        a.invalidateMap();a.ui.items.clear();break;
    }
    case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={1110,770};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(hwnd,&ps);paint(hwnd,dc);EndPaint(hwnd,&ps);return 0;}
    case WM_TIMER:if(a.confirming||a.world.paused()||!IsWindowEnabled(hwnd))return 0;a.advance(false);break;
    case WM_SIZE:if(GetCapture()==hwnd)ReleaseCapture();a.invalidateMap();a.ui.cancel();a.ui.items.clear();break;
    case WM_LBUTTONDOWN:
        if(a.page&&!a.ui.hit(p)){
            if(a.dropdown()){
                RECT r{};r.right=a.viewport.width;
                int other=p.y>=16&&p.y<54?(p.x>=r.right-84&&p.x<r.right-16?23:
                    p.x>=r.right-195&&p.x<r.right-91?47:0):0;
                if(other==a.returnKey)other=0;
                a.closeDropdown();if(other)a.action(other,hwnd);
                break;
            }
            return 0;
        }
        if(a.confirming)return 0;
        a.pending=a.tracking=false;a.menuTip=0;a.hint.clear();
        if(a.ui.press(p)){if(a.ui.down)SetCapture(hwnd);break;}
        if(!a.inMap(p))return 0;
        a.ui.focus=0;a.drag=true;a.moved=false;a.last=p;SetCapture(hwnd);return 0;
    case WM_MOUSEMOVE:
        if(!a.drag){
            auto key=a.ui.hit(p);
            if(a.ui.down){a.ui.hot=key;break;}
            if(a.dropdown()){
                if(key==a.ui.hot)return 0;
                a.armHover(hwnd,p,key);
                if(!a.ui.down&&key){
                    if(key==36||key==39||App::helpTopic(key))a.page=key;
                    else if(key==4||key==35||key==App::parameters)a.page=47;
                    a.ui.focus=key;
                }
                break;
            }
            if(key==a.ui.hot&&key&&(a.pending||a.tracking))return 0;
            bool visible=a.tracking||key!=a.ui.hot;
            a.armHover(hwnd,p,key);
            if(!visible)return 0;
            break;
        }
        if(abs(p.x-a.last.x)+abs(p.y-a.last.y)<2)return 0;
        a.camera.lon-=(p.x-a.last.x)*.005/a.camera.zoom;
        a.camera.lat=std::clamp(a.camera.lat+(p.y-a.last.y)*.005/a.camera.zoom,-1.57,1.57);
        a.last=p;a.moved=true;break;
    case WM_MOUSEHOVER:
        if(!a.pending||a.drag||a.ui.down||a.ui.hit(p)!=a.ui.hot)return 0;
        if(auto elapsed=GetTickCount64()-a.hoverStart;elapsed<App::hoverDelay){
            // A queued message from the previous target can arrive after rearming.
            a.scheduleHover(hwnd,App::hoverDelay-static_cast<DWORD>(elapsed));
            return 0;
        }
        a.pending=false;
        if(a.dropdown())a.menuTip=a.ui.hot;
        else if(!a.page){
            a.hover=p;a.tracking=true;
            a.hint=a.ui.hot?a.help(a.ui.find(a.ui.hot)->action):a.inspect(p);
        }
        break;
    case WM_MOUSELEAVE:a.table.wheel=0;a.menuTip=0;a.pending=a.tracking=false;a.hint.clear();a.ui.hot=0;break;
    case WM_CANCELMODE:case WM_KILLFOCUS:case WM_CAPTURECHANGED:
        a.table.wheel=0;
        if(msg!=WM_CAPTURECHANGED&&a.dropdown())a.closeDropdown();
        a.pending=a.tracking=false;a.menuTip=0;a.ui.cancel();a.drag=false;a.hint.clear();
        if(msg!=WM_CAPTURECHANGED&&GetCapture()==hwnd)ReleaseCapture();
        break;
    case WM_LBUTTONUP:{
        int cmd=a.ui.release(p);
        if(a.drag&&!a.moved&&a.inMap(p)&&!a.ui.hit(p))
            a.choose(a.globe.pick(p.x-a.gx,p.y-a.gy));
        a.drag=false;if(GetCapture()==hwnd)ReleaseCapture();
        if(cmd)a.action(cmd,hwnd);
        break;
    }
    case WM_MOUSEWHEEL:
        if(a.confirming||a.drag||a.ui.down||!ScreenToClient(hwnd,&p))return 0;
        p=a.viewport.logical(p);
        if(a.page==50){
            auto bounds=App::RegionTable::bounds(a.viewport.width,a.viewport.height);
            if(!PtInRect(&bounds,p)){a.table.wheel=0;return 0;}
            a.table.wheel+=GET_WHEEL_DELTA_WPARAM(wp);
            int pages=-a.table.wheel/WHEEL_DELTA;
            a.table.wheel%=WHEEL_DELTA;
            if(!pages)return 0;
            a.table.scroll(pages);
            a.ui.items.clear();a.ui.hot=0;a.pending=a.tracking=false;
            break;
        }
        if(!a.inMap(p)||a.ui.hit(p))return 0;
        a.pending=a.tracking=false;
        a.camera.zoom=std::clamp(a.camera.zoom*pow(1.15,GET_WHEEL_DELTA_WPARAM(wp)/120.),.55,8.);
        a.hint.clear();break;
    case WM_KEYDOWN:
        if(a.confirming||a.ui.down||a.drag||(lp&(1L<<30)))return 0;
        a.pending=a.tracking=false;a.hint.clear();a.ui.hot=0;
        if(a.page){
            if(a.page==50&&(wp==VK_PRIOR||wp==VK_NEXT)){
                a.action(wp==VK_PRIOR?53:54,hwnd);break;
            }
            a.menuTip=0;
            if(wp==VK_ESCAPE||wp==VK_RIGHT)a.action(38,hwnd);
            else if(wp==VK_LEFT&&(a.ui.focus==36||a.ui.focus==39||App::helpTopic(a.ui.focus)))a.action(a.ui.focus,hwnd);
            else if(wp==VK_RETURN)a.action(a.ui.activate(a.ui.focus),hwnd);
            else if(wp==VK_UP||wp==VK_DOWN||wp==VK_F6)
                a.ui.traverse(wp==VK_UP||(wp==VK_F6&&GetKeyState(VK_SHIFT)<0)?-1:1);
            break;
        }
        if(wp==VK_F6)a.ui.traverse(GetKeyState(VK_SHIFT)<0?-1:1);
        if(wp==VK_ESCAPE)a.ui.focus=0;
        if(wp==VK_RETURN)a.action(a.ui.activate(a.ui.focus),hwnd);
        if(wp==VK_TAB)a.action(a.advanced?21:22,hwnd);
        if(wp==VK_SPACE)a.action(1,hwnd);
        if(wp==VK_RIGHT)a.action(2,hwnd);
        if(wp>='1'&&wp<='9')a.action(10+int(wp-'1'),hwnd);
        if(wp=='S')a.action(4,hwnd);
        break;
    case WM_CLOSE:{
        if(a.confirming)return 0;
        bool close;{App::Guard guard(a,hwnd);close=a.confirm(hwnd);}if(close)DestroyWindow(hwnd);
        break;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    default:return DefWindowProcW(hwnd,msg,wp,lp);
    }
    InvalidateRect(hwnd,nullptr,FALSE);return 0;
}catch(const std::exception& e){
    app->world.pause(true);app->refresh();app->warning=app->status=L"操作失败，已暂停 · 请检查模型边界、历史容量或存档";
    MessageBoxA(hwnd,e.what(),"Observer",MB_ICONWARNING);InvalidateRect(hwnd,nullptr,FALSE);return 0;
}
}
int controlsTest(HWND win,App& a){
    a.root=fs::temp_directory_path()/("observer-ui-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    if(!fs::create_directory(a.root))return 20;
    auto draw=[&](bool capture=false){
        auto dc=GetDC(win);paint(win,dc,capture);ReleaseDC(win,dc);
    };
    auto send=[&](UINT msg,LPARAM point=0){SendMessageW(win,msg,0,point);};
    auto key=[&](int k){SendMessageW(win,WM_KEYDOWN,k,0);};
    auto point=[&](int k){
        auto b=a.ui.find(k);
        if(!b||b->name.empty())throw std::runtime_error("missing widget");
        return MAKELPARAM(b->rect.left+6,b->rect.top+6);
    };
    auto click=[&](int k){
        auto p=point(k);send(WM_LBUTTONDOWN,p);send(WM_LBUTTONUP,p);
    };
    draw();
    auto start=a.snap;
    for(int invalid:{-1,0,25,29,34,9999})a.action(invalid,win);
    if(a.snap!=start||a.dirty)return 21;
    auto p=point(22);
    for(auto msg:{WM_MOUSEMOVE,WM_KILLFOCUS,WM_CAPTURECHANGED,WM_CANCELMODE}){
        send(WM_LBUTTONDOWN,p);
        if(a.advanced||a.ui.down!=22)return 22;
        send(msg);send(WM_LBUTTONUP,msg==WM_MOUSEMOVE?0:p);
        if(a.advanced||a.ui.down)return 23;
    }
    key(VK_ESCAPE);key(VK_F6);key(VK_F6);key(VK_RETURN);
    if(!a.advanced||a.ui.focus!=22)return 24;
    draw();click(21);draw();click(12);draw();
    if(a.advanced||a.layer!=Layer::temperature)return 25;
    click(6);draw();
    if(!a.ui.activate(a.ui.focus)||a.ui.focus==6)return 38;
    a.ui.focus=12;draw(true);
    if(a.ui.activate(6)||a.world.tracks().size()!=1)return 26;
    click(6);click(47);draw();click(4);draw();
    if(a.dirty||a.world.tracks().size()!=1)return 27;
    SendMessageW(win,WM_KEYDOWN,VK_SPACE,1L<<30);
    if(!a.world.paused())return 28;
    auto q=MAKELPARAM(500,300);
    auto expected=a.globe.pick(500-a.gx,300-a.gy);
    if(a.ui.find(19)||!a.help(12).empty())return 66;
    a.action(19,win);if(a.layer==Layer::pressure)return 67;
    send(WM_MOUSEMOVE,q);send(WM_MOUSEHOVER,q);
    if(!a.pending||a.tracking||!a.hint.empty())return 68;
    for(auto cancel:{WM_MOUSELEAVE,WM_KILLFOCUS,WM_CANCELMODE,WM_CAPTURECHANGED}){
        send(WM_MOUSEMOVE,q);
        send(cancel);a.hoverStart-=App::hoverDelay;send(WM_MOUSEHOVER,q);
        if(a.tracking||a.pending||!a.hint.empty())return 207;
    }
    POINT wheelPoint{500,300};ClientToScreen(win,&wheelPoint);
    auto wheel=[&](int delta){
        SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,delta),MAKELPARAM(wheelPoint.x,wheelPoint.y));
    };
    send(WM_MOUSEMOVE,q);wheel(60);wheel(60);
    if(a.pending||a.tracking||std::abs(a.camera.zoom-1.15)>1e-10)return 208;
    wheel(2400);if(a.camera.zoom!=8.)return 209;
    wheel(-4800);if(a.camera.zoom!=.55)return 210;
    a.camera.zoom=1;draw();
    send(WM_MOUSEMOVE,q);
    Sleep(1010);send(WM_MOUSEHOVER,q);auto hint=a.hint;
    if(expected==Globe::space||hint.empty())return 29;
    send(WM_LBUTTONDOWN,q);a.world.pause(false);send(WM_TIMER);
    if(a.snap==a.displayed||a.inspect({500,300})!=hint)return 30;
    send(WM_LBUTTONUP,q);
    if(a.id!=expected||a.snap->seconds!=600)return 31;
    draw();auto before=a.snap;auto camera=a.camera;
    SetTimer(win,99,60,answerBox);
    response=0;a.action(31,win);
    if(a.snap!=before||!a.dirty||a.world.paused())return 32;
    response=5;a.failTest=true;
    auto root=a.root;
    a.root=root/"blocked";
    {std::ofstream out(a.root);out<<"blocked";}
    a.action(31,win);a.root=root;
    draw();send(WM_MOUSEMOVE,point(47));draw();
    if(a.warning.empty()||a.ui.hot!=47)return 43;
    if(a.snap!=before||!a.dirty||a.status.find(L"保存失败")==S::npos)return 33;
    a.action(31,win);
    KillTimer(win,99);
    if(a.snap!=before||a.dirty||a.world.paused()||a.id!=expected||
       a.camera.lon!=camera.lon||a.status.find(L"已保存")==S::npos)return 34;
    bool fallback=false;
    auto saved=Session::latest(a.slot(),fallback);
    if(fallback||saved.engine().state()!=a.world.engine().state())return 35;
    a.action(5,win);
    if(a.snap!=before||a.world.paused())return 36;
    a.failTest=false;a.action(31,win);
    if(a.presetId!=1||a.displayed||a.snap==before)return 37;
    if(!a.dirty||!a.source.empty())return 39;
    a.action(4,win);if(a.dirty||a.source.empty())return 40;
    a.action(2,win);if(!a.dirty)return 41;
    a.action(4,win);a.action(5,win);
    if(a.dirty||a.source.empty()||a.snap->seconds!=600)return 42;
    fs::remove_all(root);
    auto cfg=preset("wet");cfg.n=64;
    a.world=Session(cfg);a.resetView();
    for(RegionId i=0;i<a.snap->cells.size();++i)a.world.mark(i);
    a.world.speed(8);a.action(1,win);send(WM_TIMER);
    if(a.snap->seconds!=4800||a.world.paused())return 161;
    a.back=1;before=a.snap;send(WM_TIMER);
    if(!a.world.paused()||a.snap!=before||a.back!=1||a.status.find(L"降速")==S::npos)return 162;
    a.dirty=false;a.action(1,win);
    if(!a.world.paused()||a.dirty)return 163;
    a.action(2,win);
    if(a.snap->seconds!=5400||a.back!=2||!a.dirty)return 164;
    a.dirty=false;before=a.snap;a.action(2,win);
    if(a.dirty||a.snap!=before||a.status.find(L"容量已满")==S::npos)return 165;
    return 0;
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show)try{
    using DpiSetup=BOOL (WINAPI *)(DPI_AWARENESS_CONTEXT);
    auto setup=reinterpret_cast<DpiSetup>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
    if(!setup||!setup(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))SetProcessDPIAware();
    App state;app=&state;
    wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
    state.root=fs::path(exe).parent_path()/L"ObserverSaves";
    WNDCLASSW wc{};wc.lpfnWndProc=handle;wc.hInstance=inst;wc.lpszClassName=L"ObserverPlanet3";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);
    auto win=CreateWindowW(wc.lpszClassName,L"Observer   /   行星观测台",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1280,830,nullptr,nullptr,inst,nullptr);
    if(!win)return 1;
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --history-export")){
        auto& a=state;auto cfg=preset("wet");cfg.n=16;
        a.world=Session(cfg);a.resetView();a.mode(true);a.action(6,win);a.action(57,win);
        auto dc=GetDC(win);paint(win,dc);
        auto dir=fs::temp_directory_path()/("observer-history-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
        if(!fs::create_directory(dir))return 161;
        a.root=dir/"saves";
        auto initial=a.exportHistory(dir);
        for(int i=0;i<150;++i)a.advance(true);
        paint(win,dc);a.advance(true);
        auto snapshot=a.snap;
        auto path=a.exportHistory(dir);
        auto& t=a.world.tracks().at(a.id);
        auto s=App::summarize(t,150);
        if(s.first!=6||s.last!=150||a.chartEnd!=150)return 162;
        long double total=0,in=0,out=0;
        auto close=[](long double a,long double b){return std::abs(a-b)<1e-12L*std::max(1.L,std::abs(b));};
        auto verify=[&](fs::path file,size_t first,size_t last){
            std::ifstream stream(file);std::string line;
            if(!std::getline(stream,line))return false;
            for(size_t i=first;i<=last;++i){
                if(!std::getline(stream,line))return false;
                std::istringstream row(line+",end");std::vector<std::string> values;
                for(std::string value;std::getline(row,value,',');)values.push_back(value);
                if(values.size()!=28||std::stoul(values[6])!=a.id||std::stod(values[7])!=t[i].seconds||std::stod(values[8])!=t[i].surfaceK)return false;
                for(int k=0;k<4;++k)if(std::stod(values[9+k])!=t[i].mol[k])return false;
                if(i==first){
                    if(values[18]!="window_start")return false;
                    for(int k=19;k<27;++k)if(!values[k].empty())return false;
                    for(int j=13;j<=17;++j)if(!values[j].empty())return false;
                }else{
                    if(values[18]!="valid"||std::stod(values[13])!=600)return false;
                    long double sumIn=0,sumOut=0;
                    for(int k=0;k<4;++k){
                        auto x=std::stod(values[19+k]),y=std::stod(values[23+k]);
                        if(x!=t[i].incoming[k]||y!=t[i].outgoing[k])return false;
                        sumIn+=x;sumOut+=y;
                    }
                    if(!close(sumIn,std::stod(values[14]))||!close(sumOut,std::stod(values[15]))||
                       !close(std::stod(values[14])-std::stod(values[15]),std::stod(values[16]))||
                       !close((t[i].surfaceK-t[i-1].surfaceK)*6,std::stod(values[17])))return false;
                    in+=sumIn;out+=sumOut;
                }
                total+=std::stod(values[8]);
            }
            return !std::getline(stream,line);
        };
        if(!verify(initial,0,0))return 163;
        total=0;
        if(!verify(path,6,150))return 164;
        if(!close(s.total,total)||!close(s.incoming,in)||!close(s.outgoing,out)||a.snap!=snapshot)return 165;
        std::vector<Sample> synthetic{t[0],t[1],t[3]};
        synthetic[1].incoming={1,2,3,4};synthetic[1].outgoing={5,6,7,8};
        synthetic[2].incoming={500,0,0,0};
        auto summary=App::summarize(synthetic,2);
        std::ostringstream gap;a.writeHistory(gap,synthetic,2);
        if(!summary.gap||summary.incoming!=10||summary.outgoing!=26||
           gap.str().find(",valid,1,2,3,4,5,6,7,8\r\n")==std::string::npos||
           !gap.str().ends_with(",,,,,,gap,,,,,,,,\r\n"))return 167;
        a.action(7,win);paint(win,dc);a.advance(true);paint(win,dc);
        if(a.chartEnd!=150||a.back!=2||!verify(a.exportHistory(dir),6,150))return 168;
        a.action(8,win);a.action(8,win);paint(win,dc);
        if(a.chartEnd!=152||a.back||!verify(a.exportHistory(dir),8,152))return 169;
        a.action(59,win);paint(win,dc,true);ReleaseDC(win,dc);
        if(a.exportNotice.find(L"已导出")==S::npos||a.world.count()!=153)return 166;
        fs::remove_all(dir);return 0;
    }
    bool sustained=std::wstring_view(GetCommandLineW()).ends_with(L" --interaction-five");
    if(sustained||std::wstring_view(GetCommandLineW()).ends_with(L" --interaction-minute")){
        using Clock=std::chrono::steady_clock;
        std::ofstream log(sustained?"interaction-five.csv":"interaction.csv");
        if(!log)return 152;
        log<<"elapsed_s,frames,steps,working_bytes,peak_bytes,gdi_objects,user_objects,median_ms,p95_ms,worst_ms,private_bytes,cpu_ms,page\n";
        auto dc=GetDC(win);
        state.world.pause(false);
        state.action(6,win);
        auto cpu=processTicks();
        auto start=Clock::now();
        auto deadline=start+std::chrono::seconds(sustained?300:60);
        auto advanceAt=start+std::chrono::milliseconds(250);
        auto nextFrame=start;
        auto report=start+std::chrono::seconds(5);
        std::vector<double> times;
        int frames=0,steps=0;
        auto flush=[&](Clock::time_point end){
            PROCESS_MEMORY_COUNTERS_EX pm{};
            if(!GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm)))return false;
            auto current=processTicks();
            std::sort(times.begin(),times.end());
            log<<std::chrono::duration<double>(end-start).count()<<','<<frames<<','<<steps<<','
               <<pm.WorkingSetSize<<','<<pm.PeakWorkingSetSize<<','
               <<GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<<','<<GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS)
               <<','<<times[times.size()/2]<<','<<times[(95*times.size()-1)/100]<<','<<times.back()
               <<','<<pm.PrivateUsage<<','<<(current-cpu)/10000.<<','<<state.page<<std::endl;
            times.clear();cpu=current;
            return bool(log);
        };
        while(Clock::now()<deadline){
            auto now=Clock::now();
            if(now<nextFrame){Sleep(2);continue;}
            nextFrame=now+std::chrono::milliseconds(50);
            if(now>=advanceAt){
                SendMessageW(win,WM_TIMER,1,0);
                ++steps;
                advanceAt=now+std::chrono::milliseconds(250);
            }
            if(sustained){
                if(frames%100==0){
                    if(state.page)state.action(38,win);
                    int phase=frames/100%5;
                    state.mode(phase!=0);
                    state.layer=phase?Layer::depth:Layer::terrain;
                    if(phase>=2)state.action(phase==2?50:phase==3?57:58,win);
                }
                if(state.page==50&&frames%20==10)state.action(54,win);
            }else{
                if(frames%100==0)state.mode(!state.advanced);
                state.layer=frames%200<100?Layer::depth:Layer::terrain;
            }
            if(!state.page&&frames%40<20)state.camera.lon+=.005;
            state.tracking=!state.page;state.hover={510+frames%50,320};
            paint(win,dc);GdiFlush();
            ++frames;
            auto end=Clock::now();
            times.push_back(std::chrono::duration<double,std::milli>(end-now).count());
            if(end>=report){
                if(!flush(end))return 150;
                report+=std::chrono::seconds(5);
            }
        }
        if(!times.empty()&&!flush(Clock::now()))return 150;
        ReleaseDC(win,dc);
        Session control(preset("wet"));control.mark(state.id);
        for(int i=0;i<steps;++i)control.step();
        return steps>0&&control.engine().state()==state.world.engine().state()&&
            control.engine().ledger()==state.world.engine().ledger()&&control.tracks()==state.world.tracks()?0:151;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --analysis-test")){
        auto& a=state;auto cfg=preset("wet");cfg.n=16;
        a.world=Session(cfg);a.resetView();a.mode(true);
        a.action(57,win);if(a.page)return 140;
        auto dc=GetDC(win);a.action(6,win);a.action(57,win);paint(win,dc);
        if(a.page!=57||a.ui.activate(7)||a.ui.activate(8))return 141;
        for(int i=0;i<150;++i)a.advance(true);
        auto before=a.snap;
        a.action(7,win);paint(win,dc,true);
        if(a.back!=1||a.snap!=before||a.world.count()!=151)return 142;
        a.advance(true);if(a.back!=2)return 143;
        a.action(38,win);a.action(58,win);
        auto book=a.snap->ledger;paint(win,dc);ReleaseDC(win,dc);
        if(a.page!=58||a.world.engine().ledger()!=book||a.back!=2)return 144;
        a.action(38,win);return a.ui.focus==58?0:145;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --io-profile")){
        std::ofstream log("io-profile.csv");
        log.exceptions(std::ios::failbit|std::ios::badbit);
        log<<"n,tracks,samples,operation,bytes,wall_ms,process_cpu_ms,working_set_bytes,process_peak_bytes"<<std::endl;
        try{
            using Clock=std::chrono::steady_clock;
            for(int n:{32,64}){
                auto cfg=preset("wet");cfg.n=n;
                auto dir=fs::temp_directory_path()/("observer-io-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
                if(!fs::create_directory(dir))return 181;
                auto& a=state;a.world=Session(cfg);a.mode(true);a.layer=Layer::depth;
                for(RegionId id=0;id<a.world.engine().state().bed.size();++id)a.world.mark(id);
                while(a.world.hasHistorySpace(1))a.world.step();
                a.resetView();a.layer=Layer::depth;
                auto measure=[&](const char* label,auto run){
                    auto c=processTicks();auto t=Clock::now();
                    auto path=run();
                    auto ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
                    auto usage=(processTicks()-c)/10000.;
                    PROCESS_MEMORY_COUNTERS pm{};
                    if(!GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm)))throw std::runtime_error("memory");
                    log<<n<<','<<a.world.tracks().size()<<','<<a.world.count()<<','<<label<<','
                       <<(path.empty()?0:fs::file_size(path))<<','<<ms<<','<<usage<<','
                       <<pm.WorkingSetSize<<','<<pm.PeakWorkingSetSize<<std::endl;
                    return path;
                };
                a.table.frame=a.snap;a.table.sort=1;
                measure("sort",[&]{a.table.rebuild(a.currentField(),a.compare);return fs::path{};});
                auto csv=measure("csv",[&]{return a.exportTable(dir);});
                std::ifstream in(csv,std::ios::binary);
                std::string line;std::getline(in,line);
                for(auto& row:a.table.rows){
                    if(!std::getline(in,line))return 182;
                    size_t p=0;
                    for(int j=0;j<17;++j){
                        auto end=line.find(',',p);if(end==std::string::npos)return 183;
                        if(j==9&&std::stoul(line.substr(p,end-p))!=row.id)return 184;
                        if(j==16&&std::stod(line.substr(p,end-p))!=a.snap->cells[row.id].depthM)return 185;
                        p=end+1;
                    }
                }
                if(!in.eof()&&std::getline(in,line))return 186;
                in.close();
                auto file=measure("save",[&]{return a.world.save(dir);});
                std::optional<Session> copy;
                measure("load",[&]{copy.emplace(Session::load(file));return file;});
                if(copy->engine().state()!=a.world.engine().state()||copy->engine().ledger()!=a.world.engine().ledger()||
                   copy->tracks()!=a.world.tracks()||copy->count()!=245760||a.table.rows.size()!=size_t(6*n*n))return 187;
                for(bool table:{false,true}){
                    try{if(table)a.exportTable(file);else a.world.save(csv);return 188;}
                    catch(const fs::filesystem_error&){}
                }
                if(Session::load(file).tracks()!=copy->tracks()||!fs::file_size(csv))return 189;
                fs::remove(file);fs::remove(csv);fs::remove(dir);
            }
            return 0;
        }catch(const std::exception& e){log<<"error,"<<e.what()<<std::endl;return 190;}
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --csv-test")){
        auto dir=fs::temp_directory_path()/("observer-export-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
        if(!fs::create_directory(dir))return 130;
        auto& a=state;a.root=dir/"ObserverSaves";a.mode(true);
        auto collision=dir/"same-1.part";
        if(!fs::create_directory(collision))return 230;
        auto first=App::publishNamedCSV(dir,L"same",[](std::ostream& f){f<<"original";});
        auto second=App::publishNamedCSV(dir,L"same",[](std::ostream& f){f<<"second";});
        std::string one,two;
        std::ifstream(first)>>one;std::ifstream(second)>>two;
        if(first.filename()!="same.csv"||second.filename()!="same-2.csv"||
           one!="original"||two!="second"||!fs::is_directory(collision))return 231;
        try{
            App::publishNamedCSV(dir,L"same",[](std::ostream& f){
                f<<"unfinished";throw std::runtime_error("interrupted");
            });
            return 232;
        }catch(const std::runtime_error&){}
        if(fs::exists(dir/"same-3.part")||fs::exists(dir/"same-3.csv")||!fs::is_directory(collision))return 233;
        a.layer=Layer::pressure;a.choose(0);a.action(48,win);
        auto sample=std::make_shared<Snapshot>(*a.snap);
        sample->cells[0].pressurePa=101325.125;sample->cells[1].pressurePa=101323.25;
        sample->cells[2].pressurePa=0;sample->cells[2].mol[1]=0;
        a.snap=sample;a.action(50,win);a.advance(true);
        auto f=a.exportTable(dir);
        std::ifstream in(f,std::ios::binary);std::string line;
        for(int i=0;i<2;++i)std::getline(in,line);
        if(!line.ends_with(",pressurePa,Pa,valid,101325.125,0,0\r"))return 131;
        std::getline(in,line);
        if(!line.ends_with(",pressurePa,Pa,valid,101323.25,0,-1.875\r"))return 132;
        std::getline(in,line);
        if(!line.ends_with(",pressurePa,Pa,no_air,,0,\r"))return 133;
        in.close();
        a.action(52,win);a.action(52,win);a.action(56,win);
        if(a.exportNotice!=L"已导出 1 行")return 134;
        auto dc=GetDC(win);paint(win,dc,true);ReleaseDC(win,dc);
        try{a.exportTable(f);return 135;}catch(const std::exception&){}
        if(!fs::is_regular_file(f)||a.snap->seconds!=600)return 136;
        a.layer=Layer::depth;
        auto depth=std::make_shared<Snapshot>(*sample);
        depth->cells.resize(3);
        depth->cells[0].depthM=0;depth->cells[1].depthM=.125;
        depth->cells[2].depthM=std::numeric_limits<double>::quiet_NaN();
        a.table.frame=depth;a.table.filter=1;a.table.sort=1;
        a.table.rebuild(a.currentField(),a.compare);
        if(a.table.rows.size()!=2||a.difference(*depth,1,0)!=.125||
           a.difference(*depth,0,1)!=-.125||a.difference(*depth,2,0))return 137;
        std::ifstream dry(a.exportTable(dir),std::ios::binary);
        for(int i=0;i<2;++i)std::getline(dry,line);
        if(!line.ends_with(",depthM,m,no_liquid,0,0,0\r"))return 138;
        std::getline(dry,line);
        if(!line.ends_with(",depthM,m,valid,0.125,0,0.125\r")||std::getline(dry,line))return 139;
        dry.close();
        fs::remove_all(dir);return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --regions-test")){
        auto& a=state;
        a.mode(true);a.layer=Layer::depth;a.action(50,win);
        auto& t=a.table;
        if(t.rows.size()!=a.snap->cells.size())return 120;
        auto redraw=[&](){auto dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);};
        redraw();
        auto wheel=[&](int delta,bool inside=true){
            POINT p{inside?a.viewport.physicalW/2:1,a.viewport.physicalH/2};
            ClientToScreen(win,&p);
            SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,delta),MAKELPARAM(p.x,p.y));
        };
        auto key=[&](int vk){SendMessageW(win,WM_KEYDOWN,vk,0);};
        auto zoom=a.camera.zoom;
        a.ui.focus=60;
        wheel(-120,false);wheel(-60);
        if(t.start||t.wheel!=-60)return 201;
        SendMessageW(win,WM_KILLFOCUS,0,0);
        wheel(-60);
        if(t.start)return 202;
        wheel(-60);key(VK_RETURN);
        if(t.start!=10||a.page!=50||a.camera.zoom!=zoom)return 203;
        redraw();wheel(-240);key(VK_PRIOR);
        if(t.start!=20)return 204;
        key(VK_NEXT);wheel(480);
        if(t.start||a.camera.zoom!=zoom)return 205;
        redraw();
        auto row=a.ui.find(60)->rect;
        auto pt=MAKELPARAM(row.left+5,row.top+5);
        SendMessageW(win,WM_LBUTTONDOWN,0,pt);
        wheel(-120);
        SendMessageW(win,WM_CANCELMODE,0,0);
        SendMessageW(win,WM_LBUTTONUP,0,pt);
        if(t.start||a.page!=50||a.ui.down)return 211;
        t.scroll(100000);
        if(t.start!=(t.rows.size()-1)/10*10)return 206;
        t.scroll(-100000);redraw();
        a.action(51,win);a.action(52,win);
        if(t.rows.size()!=a.snap->cells.size()||t.rows.front().value!=0.||!(t.rows.back().value>0.))return 121;
        for(size_t i=0;i<t.rows.size();++i){
            auto r=t.rows[i];
            if(!r.value||*r.value!=a.snap->cells[r.id].depthM||*r.value<0)return 122;
            if(i&&t.rows[i-1].value>r.value)return 123;
        }
        a.action(51,win);a.action(54,win);
        if(t.start!=10||t.rows[0].value<t.rows.back().value)return 124;
        auto old=t.frame;a.advance(true);
        if(t.frame!=old||t.frame==a.snap)return 125;
        auto dc=GetDC(win);paint(win,dc,true);ReleaseDC(win,dc);
        auto expected=t.rows[10].id;
        a.action(60,win);
        if(a.page||a.id!=expected||a.world.count()||a.snap->seconds!=600)return 126;
        a.action(50,win);a.action(52,win);
        if(!t.rows.empty())return 127;
        a.action(38,win);a.action(48,win);a.action(50,win);
        if(t.rows.size()!=1||t.rows[0].id!=expected)return 128;
        a.advance(true);a.action(55,win);
        return t.frame==a.snap?0:129;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --compare-test")){
        auto& a=state;
        a.mode(true);a.layer=Layer::terrain;
        auto before=a.snap;auto ledger=a.world.engine().ledger();
        auto dc=GetDC(win);
        auto toggle=[&](int region){
            a.choose(region);paint(win,dc);
            auto button=a.ui.find(48);if(!button)return;
            auto p=MAKELPARAM(button->rect.left+8,button->rect.top+8);
            SendMessageW(win,WM_LBUTTONDOWN,0,p);SendMessageW(win,WM_LBUTTONUP,0,p);
        };
        for(int i:{1,41,202,404,505})toggle(i);
        if(a.compare!=std::vector<RegionId>{1,41,202,404})return 111;
        if(a.difference(*a.snap,41,1)!=before->cells[41].bedM-before->cells[1].bedM)return 112;
        paint(win,dc,true);ReleaseDC(win,dc);
        a.mode(false);a.action(49,win);a.mode(true);
        if(a.compare.size()!=4||a.dirty||a.snap!=before||a.world.count()!=0||
           a.world.engine().ledger()!=ledger)return 113;
        a.layer=Layer::pressure;
        auto sample=*before;
        sample.cells[1].pressurePa=500;sample.cells[41].pressurePa=200;
        if(a.difference(sample,41,1)!=-3)return 114;
        sample.cells[1].pressurePa=0;sample.cells[1].mol[1]=0;
        if(a.difference(sample,41,1))return 115;
        a.choose(1);a.action(48,win);if(a.compare.front()!=41)return 116;
        a.action(31,win);return a.compare.empty()?0:117;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --layout-test")){
        auto screen=GetDC(win),dc=CreateCompatibleDC(screen);
        auto bitmap=CreateCompatibleBitmap(screen,1280,800);
        auto previous=SelectObject(dc,bitmap);
        std::ofstream log("layout-test.csv");
        log<<"dpi,physical_width,physical_height,layout_width,layout_height,advanced,page,controls\n";
        state.world.mark(state.id);state.advance(true);
        state.compare={1,41,202,404};
        for(unsigned dpi:{96,120,144,192})for(bool narrow:{false,true})for(bool advanced:{false,true}){
            auto v=Viewport::fit(narrow?1090:1280*dpi/96,narrow?720:800*dpi/96,dpi);
            state.mode(advanced);
            for(int page:{0,23,42,43,44,45,46,App::researchHelp,47,36,39,App::parameters,40,50,57,58}){
                if(!advanced&&(page==50||page==57||page==58))continue;
                if(App::helpTopic(page))state.action(23,win);
                if(page==36||page==39||page==App::parameters)state.action(47,win);
                if(page)state.action(page,win);
                if(state.page!=page)return 108;
                state.draw(dc,v.width,v.height);
                auto& list=state.ui.items;
                if(list.empty())return 109;
                log<<dpi<<","<<v.physicalW<<","<<v.physicalH<<","<<v.width<<","<<v.height<<","<<advanced<<","<<page<<","<<list.size()<<std::endl;
                if(!narrow&&(v.width!=1280||v.height!=800))return 101;
                for(auto& b:list){
                    auto r=b.rect;
                    if(r.left<0||r.right>v.width||r.top<0||r.bottom>v.height)return 102;
                    POINT center{MulDiv((r.left+r.right)/2,v.physicalW,v.width),
                                 MulDiv((r.top+r.bottom)/2,v.physicalH,v.height)};
                    if(state.ui.hit(v.logical(center))!=b.key)return 103;
                    for(auto& other:list)if(&b!=&other){
                        RECT intersection;if(IntersectRect(&intersection,&r,&other.rect))return 104;
                    }
                }
                if(page)state.action(38,win);
                if(state.page)state.action(38,win);
                if(state.page)return 110;
            }
        }
        SelectObject(dc,previous);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(win,screen);
        state.action(47,win);
        auto draw=[&](){auto dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);};
        draw();
        auto r=state.ui.find(39)->rect;
        for(int x=r.right-2;x>=r.left-25;--x)
            SendMessageW(win,WM_MOUSEMOVE,0,MAKELPARAM(x,r.top+10));
        draw();
        if(state.page!=39||!state.ui.find(20))return 105;
        auto child=state.ui.find(20)->rect;
        SendMessageW(win,WM_MOUSEMOVE,0,MAKELPARAM(child.left+12,child.top+12));
        if(state.ui.hot!=20||state.page!=39)return 106;
        SendMessageW(win,WM_KILLFOCUS,0,0);draw();
        if(state.page||state.ui.focus!=47||state.pending)return 107;
        return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --initial-test")){
        auto path=fs::absolute("world-000001.obs");
        if(!fs::is_regular_file(path))return 240;
        state.root=fs::absolute("test-saves");
        if(!fs::create_directory(state.root))return 241;
        App::PickerCase opened{path.wstring()};
        state.exchangeWorld(Command::open,win,&opened);
        if(!opened.initialized||state.presetId!=App::customSlot||state.dirty||!state.world.paused()||
           state.snap->seconds!=0||state.snap->config.n!=16||state.snap->config.seed!=983||
           state.snap->config.terrainSeed()!=712||state.snap->config.relief!=1234.5)return 242;
        auto original=state.snap;
        auto ordinary=state.initialParameters();
        if(ordinary[0].size()!=10||ordinary[1].size()!=11||ordinary[0][0].value!=L"983"||
           ordinary[0][1].value!=L"712"||!ordinary[0][1].locked||
           ordinary[0][5].value!=L"1234.5"||!ordinary[0][5].locked)return 245;
        for(auto& col:ordinary)for(auto& row:col)if(row.name.find(L"柱压")!=S::npos)return 246;
        state.action(47,win);state.action(App::parameters,win);
        auto render=[&](){auto target=GetDC(win);paint(win,target);ReleaseDC(win,target);};
        render();
        if(state.page!=App::parameters||state.ui.focus!=38)return 247;
        SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);render();
        if(state.page!=47||state.ui.focus!=App::parameters)return 248;
        SendMessageW(win,WM_KEYDOWN,VK_RETURN,0);render();
        if(state.page!=App::parameters)return 249;
        SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);render();
        SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);
        if(state.page||state.snap!=original||!state.world.paused()||state.dirty||!state.world.tracks().empty())return 250;
        state.mode(true);
        auto research=state.initialParameters();
        if(research[0].size()!=11||research[0][7].name!=L"氮气柱压 / Pa")return 251;
        state.mode(false);
        auto dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        state.action(6,win);state.action(2,win);state.action(4,win);
        auto saved=state.root/"custom"/"world-000001.obs";
        if(state.dirty||!fs::is_regular_file(saved)||state.world.count()!=2)return 243;
        auto loaded=Session::load(saved);
        if(loaded.engine().state()!=state.world.engine().state()||loaded.tracks()!=state.world.tracks()||
           loaded.engine().ledger()!=state.world.engine().ledger()||Session::load(path).engine().state().time!=0)return 244;
        fs::remove(saved);fs::remove(state.root/"custom");fs::remove(state.root);
        return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --picker-test")){
        auto dir=fs::temp_directory_path()/("observer-picker-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
        if(!fs::create_directory(dir))return 90;
        state.root=dir;
        auto cfg=preset("wet");cfg.n=8;
        Session previous(cfg);previous.step();
        auto valid=previous.save(dir/"custom");
        auto broken=dir/"custom"/"world-000002.obs";
        {std::ofstream out(broken);out<<"broken";}
        state.world.pause(false);state.advance(false);state.choose(11);state.camera.zoom=2;
        auto snap=state.snap;
        auto unchanged=[&](){return state.snap==snap&&state.id==11&&state.camera.zoom==2&&
            state.dirty&&!state.world.paused()&&!state.confirming;};
        App::PickerCase cancel{},bad{broken.wstring()},good{valid.wstring()};
        std::ofstream trace("picker-test.log");trace<<"cancel"<<std::endl;
        state.exchangeWorld(Command::open,win,&cancel);
        if(!cancel.initialized||!unchanged()||!state.warning.empty())return 91;
        trace<<"bad"<<std::endl;
        state.exchangeWorld(Command::open,win,&bad);
        if(!bad.initialized||!unchanged()||state.warning.empty()||fs::exists(state.slot()/"world-000003.obs"))return 92;
        response=0;SetTimer(win,99,60,answerBox);
        trace<<"good dirty="<<state.dirty<<std::endl;
        state.exchangeWorld(Command::open,win,&good);
        KillTimer(win,99);
        if(!good.initialized||!unchanged()||!dialogs)return 93;
        state.dirty=false;
        trace<<"good dirty="<<state.dirty<<std::endl;
        state.exchangeWorld(Command::open,win,&good);
        if(state.slot()!=dir/"custom"||state.snap==snap||state.dirty||state.source!=valid.filename().wstring()||
           state.world.engine().state()!=previous.engine().state())return 94;
        auto restored=state.snap;
        // The newest file is locked, so its contents are unknown. Do not fall back.
        HANDLE locked=CreateFileW(broken.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);
        if(locked==INVALID_HANDLE_VALUE)return 96;
        state.action(5,win);
        CloseHandle(locked);
        if(state.snap!=restored||state.dirty||state.source!=valid.filename().wstring()||
           state.warning.find(L"无法读取")==S::npos)return 97;
        trace<<"locked generation retained current world"<<std::endl;
        state.action(5,win);
        if(state.warning.empty()||state.source!=L"回退存档"||fs::file_size(broken)!=6||
            state.world.engine().state()!=previous.engine().state())return 95;
        fs::remove_all(dir);return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --readout-test")){
        auto cfg=preset("dry");cfg.n=8;
        Session dry(cfg);
        auto sample=*dry.snapshot();
        state.layer=Layer::pressure;
        if(state.reading(sample,0)!=L"无气层")return 71;
        sample.cells[0].mol[1]=1;
        if(state.reading(sample,0)!=L"0.00 hPa")return 72;
        state.layer=Layer::depth;
        if(state.reading(sample,0)!=L"0 m · 无液")return 73;
        for(auto& c:sample.cells)c.depthM=.000012;
        if(state.reading(sample,0).find(L"痕量")==S::npos)return 74;
        auto trace=render(sample,Camera{},Layer::depth,120,120,Globe::space);
        if(trace.legend(Layer::depth).find(L"0.000012")==S::npos)return 75;
        for(auto l:{Layer::terrain,Layer::depth}){
            auto list=bands(l);
            for(size_t i=1;i<list.size();++i){
                auto cut=list[i].from;
                if(bandColor(l,std::nextafter(cut,-INFINITY))!=list[i-1].color||
                   bandColor(l,cut)!=list[i].color||bandColor(l,std::nextafter(cut,INFINITY))!=list[i].color)return 76;
            }
        }
        if(bandColor(Layer::depth,6100)!=bandColor(Layer::depth,7900))return 77;
        auto dc=GetDC(win);
        for(int i=0;i<40;++i){
            state.camera.zoom=.55+i*.17;
            state.layer=i%2?Layer::terrain:Layer::depth;
            state.enhanced=i%3==0;
            state.choose(i);
            paint(win,dc);paint(win,dc);
            auto reference=render(*state.snap,state.camera,state.layer,state.globe.width,state.globe.height,state.id,state.enhanced);
            if(reference.ids!=state.globe.ids||reference.pixels!=state.globe.pixels)return 78;
            for(size_t j=0;j<state.tags.size();++j)for(size_t k=0;k<j;++k){
                RECT common;if(IntersectRect(&common,&state.tags[j],&state.tags[k]))return 79;
            }
        }
        ReleaseDC(win,dc);return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --paired-profile")){
        using Clock=std::chrono::steady_clock;
        std::ofstream log("paired-profile.csv");
        if(!log)return 220;
        log<<"preset,n,trial,mode,steps,wall_ms,cpu_ms,median_ms,p95_ms,max_ms,working_bytes,private_bytes,width,height\n";
        auto dc=GetDC(win);
        if(!dc)return 221;
        try{
            for(int n:{32,64})for(int i=0;i<4;++i)for(int trial:{1,2}){
                auto cfg=preset(presets[i]);cfg.n=n;
                Session control(cfg);
                for(RegionId id:{0u,512u,2048u})control.mark(id);
                state.world=control;state.presetId=i;state.resetView();state.mode(true);
                state.layer=Layer::depth;state.choose(512);state.tracking=false;
                state.compare={0,512,2048};state.invalidateMap();
                paint(win,dc);GdiFlush();
                for(int order:{0,1}){
                    bool gui=order==(trial==1?1:0);
                    constexpr int steps=40;
                    std::array<double,steps> times{};
                    auto cpu=processTicks();auto begin=Clock::now();
                    for(int k=0;k<steps;++k){
                        auto t=Clock::now();
                        if(gui){
                            state.advance(true);
                            state.camera.lon=.5+.005*k;
                            paint(win,dc);GdiFlush();
                        }else control.step();
                        times[k]=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
                    }
                    auto ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
                    auto cpuMs=(processTicks()-cpu)/10000.;
                    PROCESS_MEMORY_COUNTERS_EX pm{};
                    if(!GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm)))
                        throw std::runtime_error("memory");
                    std::sort(times.begin(),times.end());
                    log<<presets[i]<<','<<n<<','<<trial<<','<<(gui?"viewer":"step")<<','<<steps<<','
                       <<ms<<','<<cpuMs<<','<<(times[19]+times[20])*.5<<','<<times[37]<<','<<times.back()<<','
                       <<pm.WorkingSetSize<<','<<pm.PrivateUsage<<','<<state.viewport.physicalW<<','<<state.viewport.physicalH<<std::endl;
                }
                if(control.engine().state()!=state.world.engine().state()||control.engine().ledger()!=state.world.engine().ledger()||
                   control.tracks()!=state.world.tracks()||state.snap->seconds!=40*Session::dt||state.world.count()!=123)
                    throw std::runtime_error("paired state");
            }
        }catch(const std::exception& e){
            log<<"error,"<<e.what()<<std::endl;ReleaseDC(win,dc);return 222;
        }
        ReleaseDC(win,dc);return log?0:223;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --profile-ui")){
        using Clock=std::chrono::steady_clock;
        std::ofstream out("ui-profile.csv");
        out<<"n,trial,paint_ms,hover_paint_ms,inspect_us,step_ms,working_set_bytes\n";
        auto dc=GetDC(win);
        for(int n:{32,64}){
            auto cfg=preset("wet");cfg.n=n;
            state.world=Session(cfg);state.resetView();
            paint(win,dc);GdiFlush();
            auto avg=[](int count,auto task){
                auto t=Clock::now();
                for(int i=0;i<count;++i)task(i);
                return std::chrono::duration<double,std::milli>(Clock::now()-t).count()/count;
            };
            for(int trial=1;trial<=3;++trial){
                state.tracking=false;
                double moving=avg(12,[&](int i){
                    state.camera.lon=.5+.007*i;paint(win,dc);GdiFlush();
                });
                state.tracking=true;
                double hoverCost=avg(12,[&](int i){
                    state.hover={500+i*4,300};paint(win,dc);GdiFlush();
                });
                size_t length=0;
                double inspect=avg(500,[&](int i){length+=state.inspect({500+i%50,300}).size();});
                if(!length)return 81;
                double step=avg(12,[&](int){state.advance(true);});
                PROCESS_MEMORY_COUNTERS pm{};
                if(!GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm)))return 82;
                out<<n<<","<<trial<<","<<moving<<","<<hoverCost<<","<<inspect*1000<<","<<step<<","<<pm.WorkingSetSize<<"\n";
            }
        }
        ReleaseDC(win,dc);return out?0:83;
    }

    if(std::wstring_view(GetCommandLineW()).ends_with(L" --atlas")){
        auto dc=GetDC(win);
        auto shot=[&](S name){
            paint(win,dc,true);
            fs::copy_file("viewer-preview.bmp",name+L".bmp",fs::copy_options::overwrite_existing);
        };
        for(int i:{0,2,1,3})for(int alt:{0,1}){
            auto cfg=preset(presets[i]);cfg.seed+=alt;
            state.world=Session(cfg);state.resetView();state.presetId=i;
            auto before=state.world.engine().state();
            for(auto l:{Layer::terrain,Layer::depth,Layer::temperature,Layer::pressure}){
                state.mode(l==Layer::pressure);state.layer=l;
                for(double zoom:{1.,3.2}){
                    state.camera.zoom=zoom;
                    S name=std::to_wstring(i)+L"-"+std::to_wstring(int(l))+(zoom>1?L"-near":L"-far");
                    if(!alt&&(i==0||i==2)&&(l==Layer::terrain||l==Layer::depth)){
                        shot(name);
                        state.labelMode=1;shot(name+L"-bare");state.labelMode=0;
                    }else paint(win,dc);
                    if(state.world.engine().state()!=before)return 51;
                    for(size_t j=0;j<state.tags.size();++j)for(size_t k=0;k<j;++k){
                        RECT intersection;
                        if(IntersectRect(&intersection,&state.tags[j],&state.tags[k]))return 52;
                    }
                    if(state.tags.size()>(zoom>3?4:6))return 53;
                }
            }
        }
        state.mode(false);state.layer=Layer::terrain;state.mode(true);state.camera.zoom=1;
        state.action(19,win);shot(L"pressure");
        if(!state.ui.find(19)||state.layer!=Layer::pressure)return 69;
        state.mode(false);if(state.layer!=Layer::terrain)return 70;
        state.mode(true);shot(L"advanced");
        SendMessageW(win,WM_MOUSEMOVE,0,MAKELPARAM(500,300));Sleep(1010);SendMessageW(win,WM_MOUSEHOVER,0,MAKELPARAM(500,300));shot(L"reading");
        SendMessageW(win,WM_MOUSELEAVE,0,0);
        state.action(40,win);shot(L"bands");state.action(38,win);
        state.action(23,win);shot(L"help");
        for(int topic:{42,43,44,45,46,App::researchHelp}){
            if(state.ui.focus!=topic)return 56;
            SendMessageW(win,WM_KEYDOWN,VK_RETURN,0);
            if(state.page!=topic)return 57;
            if(topic==42)shot(L"map-help");
            else if(topic==45)shot(L"history-help");
            else if(topic==App::researchHelp)shot(L"research-help");
            else paint(win,dc);
            SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);
            paint(win,dc);
            if(state.page!=23||state.ui.focus!=topic)return 58;
            SendMessageW(win,WM_KEYDOWN,VK_DOWN,0);
        }
        SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);
        if(state.ui.focus!=23)return 54;
        state.mode(false);shot(L"home");
        if(state.ui.find(122)||state.ui.find(4)||!state.ui.find(47))return 59;
        state.action(47,win);shot(L"world");
        auto r=state.ui.find(39)->rect;
        auto pt=MAKELPARAM(r.left+35,r.top+15);
        SendMessageW(win,WM_MOUSEMOVE,0,pt);
        paint(win,dc);
        if(state.page!=39||state.menuTip||!state.ui.find(20))return 63;
        Sleep(1010);SendMessageW(win,WM_MOUSEHOVER,0,pt);
        shot(L"hover-load");
        if(state.menuTip!=39)return 64;
        SendMessageW(win,WM_LBUTTONDOWN,0,0);
        if(state.page)return 65;
        state.action(47,win);paint(win,dc);
        for(int branch:{36,39}){
            state.action(branch,win);shot(branch==36?L"create":L"load");
            if(state.page!=branch||!state.ui.find(branch==36?30:20))return 60;
            SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);paint(win,dc);
            if(state.page!=47||state.ui.focus!=branch)return 61;
        }
        SendMessageW(win,WM_KEYDOWN,VK_ESCAPE,0);paint(win,dc);
        if(state.page||state.ui.focus!=47)return 62;
        if(bandColor(Layer::depth,3600)==bandColor(Layer::depth,3900)||
           bandColor(Layer::depth,4100)==bandColor(Layer::depth,4300)||
           bandColor(Layer::depth,0)==bandColor(Layer::depth,.005))return 55;
        {
            auto cfg=preset("wet");cfg.seed=712;lock(cfg,"terrain");
            edit(cfg,"relief",1234.5);lock(cfg,"relief");cfg=reroll(cfg,983);
            state.world=Session(cfg);state.presetId=App::customSlot;state.resetView();state.mode(true);
            state.action(47,win);state.action(App::parameters,win);shot(L"initial-parameters");
        }
        ReleaseDC(win,dc);return 0;
    }

    if(std::wstring_view(GetCommandLineW()).ends_with(L" --controls"))return controlsTest(win,state);
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --reset-test"))return resetTest(win,state);
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --gallery")){
        auto dc=GetDC(win);
        for(auto name:{"terrain","light","depth","ocean","enhanced","pressure","advanced"}){
            S key=fs::path(name).wstring();
            if(key==L"ocean"){
                state.world=Session(preset("ocean"));state.presetId=2;
                for(int i=0;i<144;i++)state.world.step();
                state.resetView();
            }
            state.mode(key==L"advanced"||key==L"pressure");
            state.layer=key==L"terrain"?Layer::terrain:key==L"light"?Layer::light:key==L"depth"?Layer::depth:
                key==L"pressure"?Layer::pressure:Layer::temperature;
            state.enhanced=key==L"enhanced";
            paint(win,dc,true);
            fs::copy_file("viewer-preview.bmp",std::string(name)+".bmp",fs::copy_options::overwrite_existing);
        }
        state.mode(false);state.layer=Layer::terrain;
        SendMessageW(win,WM_MOUSEMOVE,0,MAKELPARAM(70,693));
        paint(win,dc,true);
        fs::copy_file("viewer-preview.bmp","help.bmp",fs::copy_options::overwrite_existing);
        response=4;SetTimer(win,99,180,answerBox);state.restart(win);KillTimer(win,99);
        paint(win,dc,true);ReleaseDC(win,dc);return state.snap->seconds==0?0:3;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --modes")){
        for(auto name:presets){
            auto cfg=preset(name);cfg.n=32;
            Session control(cfg);
            state.world=Session(cfg);state.resetView();
            if(state.advanced||state.back||state.world.count())return 10;
            state.choose(17);state.camera={.8,.3,1.4};
            state.action(12,win);state.action(6,win);control.mark(17);
            state.action(2,win);control.step();state.action(7,win);
            for(unsigned speed:{1u,2u,4u,8u}){
                state.world.speed(speed);
                for(bool paused:{true,false}){
                    state.world.pause(paused);
                    auto snap=state.snap;
                    auto before=state.world.engine().state();
                    auto book=state.world.engine().ledger();
                    auto history=state.world.tracks();
                    auto back=state.back;
                    state.action(22,win);state.action(17,win);
                    if(!state.advanced||state.layer!=Layer::water)return 11;
                    auto dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
                    SendMessageW(win,WM_KEYDOWN,VK_TAB,0);
                    if(state.advanced||state.snap!=snap||state.layer!=Layer::temperature||
                       state.camera.lon!=.8||state.camera.lat!=.3||state.camera.zoom!=1.4||
                       state.id!=17||state.back!=back||state.world.rate()!=speed||
                       state.world.paused()!=paused||state.world.engine().state()!=before||
                       state.world.engine().ledger()!=book||state.world.tracks()!=history)return 12;
                    state.mode(true);
                    SendMessageW(win,WM_TIMER,1,0);state.mode(false);
                    if(!paused)for(unsigned k=0;k<speed;k++)control.step();
                    if(state.world.engine().state()!=control.engine().state()||
                       state.world.engine().ledger()!=control.engine().ledger()||
                       state.world.tracks()!=control.tracks()||state.back+1!=state.world.count())return 13;
                }
            }
        }
        return 0;
    }
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --preview")){
        auto dc=GetDC(win);paint(win,dc,true);ReleaseDC(win,dc);
        if(state.ui.items.empty()||!fs::exists("viewer-preview.bmp"))return 3;
        auto click=[&](int action){
            for(auto b:state.ui.items)if(b.action==action){
                auto pt=MAKELPARAM(b.rect.left+4,b.rect.top+4);
                SendMessageW(win,WM_LBUTTONDOWN,0,pt);SendMessageW(win,WM_LBUTTONUP,0,pt);
                return;
            }
            throw std::runtime_error("missing control");
        };
        click(6);
        SendMessageW(win,WM_KEYDOWN,VK_RIGHT,0);
        SendMessageW(win,WM_KEYDOWN,'3',0);
        dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        POINT wheel{500,300};ClientToScreen(win,&wheel);
        SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,120),MAKELPARAM(wheel.x,wheel.y));
        SendMessageW(win,WM_LBUTTONDOWN,0,MAKELPARAM(500,300));
        SendMessageW(win,WM_MOUSEMOVE,0,MAKELPARAM(550,320));
        SendMessageW(win,WM_LBUTTONUP,0,MAKELPARAM(550,320));
        if(state.snap->seconds!=600||state.layer!=Layer::temperature||state.camera.zoom<=1||state.camera.lon>=.5)return 2;
        state.root=fs::temp_directory_path()/("viewer-check-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
        if(!fs::create_directory(state.root))return 4;
        click(3);click(1);SendMessageW(win,WM_TIMER,1,0);click(1);
        if(state.snap->seconds!=1800||state.world.count()!=4)return 5;
        SendMessageW(win,WM_KEYDOWN,'S',0);click(22);state.choose(42);state.action(5,win);
        if(!state.advanced||state.back||state.id!=locate(state.camera.project(0,0,1),64))return 7;
        dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        click(21);
        if(!state.ui.items.empty()||state.advanced)return 8;
        dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        click(9);
        dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        click(7);
        bool ok=state.snap->seconds==1800&&state.world.count()==4&&state.back==1;
        fs::remove_all(state.root);
        return ok?0:6;
    }
    ShowWindow(win,show);SetTimer(win,1,250,nullptr);
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return 0;
}catch(const std::exception& e){
    if(std::wstring_view(GetCommandLineW()).ends_with(L" --preview"))
        std::ofstream("viewer-failure.txt")<<e.what();
    else MessageBoxA(nullptr,e.what(),"Observer",MB_ICONERROR);
    return 1;
}
