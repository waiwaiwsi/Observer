#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <sstream>
#include "globe.hpp"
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
S clockText(double t){
    long long a=t;
    std::wostringstream s;s<<L"D"<<std::setfill(L'0')<<std::setw(3)<<a/86400
        <<L"   "<<std::setw(2)<<a/3600%24<<L":"<<std::setw(2)<<a/60%60;
    return s.str();
}
struct Canvas {
    HDC dc;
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
struct App {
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
        advanced=research;invalidateMap();
    }
    RegionId id=locate(camera.project(0,0,1),64);
    int presetId=0,gx=0,gy=0;
    size_t back=0;
    bool dirty=false,drag=false,moved=false;
    POINT last{};
    Controls ui;
    std::shared_ptr<const Snapshot> displayed;
    Camera projection{};
    unsigned generation=0,shownGeneration=0;
    bool inMap(POINT p)const{
        return displayed&&shownGeneration==generation&&p.x>=gx&&p.y>=gy&&
            p.x<gx+globe.width&&p.y<gy+globe.height;
    }
    void invalidateMap(){displayed.reset();tracking=false;drag=false;hint.clear();}
    S inspect(POINT p)const{
        if(!inMap(p))return {};
        auto r=globe.pick(p.x-gx,p.y-gy);
        if(r>=displayed->cells.size())return {};
        auto& cell=displayed->cells[r];
        return L"#"+std::to_wstring(r)+L"  "+clockText(displayed->seconds)+
            L"  高程 "+number(cell.bedM)+L" m  液深 "+number(cell.depthM)+L" m";
    }
    S status=L"拖动旋转    滚轮缩放    单击选区";
    fs::path root;
    fs::path slot() const{return root/presets[presetId];}
    void refresh(){
        if(back&&world.tracks().contains(id))
            back+=size_t((world.engine().state().time-snap->seconds)/Session::dt);
        snap=world.snapshot();
    }
    void resetView(){
        camera={};enhanced=false;back=0;layer=ordinaryLayer=Layer::terrain;
        refresh();id=locate(camera.project(0,0,1),snap->config.n);
    }
    void advance(bool single){
        dirty=true;
        if(single)world.step();else world.tick();
        refresh();
    }
    void save(){
        auto path=world.save(slot());dirty=false;
        status=L"已保存  "+path.filename().wstring();
    }
    bool confirm(HWND hwnd){
        if(!dirty)return true;
        auto answer=MessageBoxW(hwnd,L"是否先保存当前进度和标记历史？",L"Observer",MB_YESNOCANCEL|MB_ICONQUESTION);
        if(answer==IDYES)try{save();}catch(...){status=L"保存失败，操作已取消";return false;}
        return answer==IDYES||answer==IDNO;
    }
    void choose(RegionId selected){if(selected!=Globe::space){id=selected;back=0;}}
    bool enhanced=false,confirming=false,failTest=false;
    S hint;
    POINT hover{};
    bool tracking=false;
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
        case 23:return L"查看操作说明、快捷键或重置当前星球";
        case 24:return L"以当前全球温度范围增强对比，再按恢复绝对色标";
        default:return a>=30?L"新建预设世界，替换当前世界":L"切换真实数据图层，线为插值，点击读取区域原值";
        }
    }
    void restart(HWND hwnd) noexcept{
        if(confirming)return;
        confirming=true;
        int answer=MessageBoxW(hwnd,L"恢复当前星球最初状态？本次运行的模拟进展、历史记录和标记将清除。磁盘存档和导出文件保留。",L"重置星球状态",MB_OKCANCEL|MB_DEFBUTTON2|MB_ICONWARNING);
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
            camera={};globe={};ui.items.clear();invalidateMap();++generation;back=0;layer=ordinaryLayer=Layer::terrain;
            dirty=true;enhanced=drag=moved=false;hint.clear();status.swap(message);
        }catch(...){
            MessageBoxW(hwnd,L"初态重建失败。原世界已保留。",L"重置失败",MB_OK|MB_ICONWARNING);
        }
        MSG msg;
        while(PeekMessageW(&msg,hwnd,WM_TIMER,WM_TIMER,PM_REMOVE)){}
        confirming=false;
    }
    void menu(HWND hwnd){
        auto m=CreatePopupMenu();
        AppendMenuW(m,0,1,L"键盘快捷键");
        AppendMenuW(m,0,2,L"操作说明");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,0,3,L"⚠ 重置星球状态…");
        POINT pt{24,68};ClientToScreen(hwnd,&pt);
        int cmd=TrackPopupMenu(m,TPM_RETURNCMD,pt.x,pt.y,0,hwnd,nullptr);
        DestroyMenu(m);
        if(cmd==3)restart(hwnd);
        if(cmd==1)MessageBoxW(hwnd,L"F6 / Shift+F6  移动焦点，Enter 执行，Esc 退出焦点\n空格  运行 / 暂停\n→  推进 10 模拟分钟后暂停\nTab  切换模式\n1–5  环境层，6–9  进阶库存层\nS  保存新一代",L"键盘快捷键",MB_OK);
        if(cmd==2)MessageBoxW(hwnd,L"拖动旋转，滚轮缩放，单击读取原始区域值。线为插值，非额外采样。\n运行推进模拟时间，暂停停止推进。单步推进 600 模拟秒后暂停。倍率表示每次调度步数。\n切换模式保留世界和选区。局部增强只改变地温色标。\n标记从现在记录，下一标记定位，左右翻阅历史。\n保存新一代，打开或载入最新替换当前世界。新建使用预设，重置恢复本世界原始配置。",L"操作说明",MB_OK);
    }
    // Stage all allocations and derived state before the no-throw commit.
    void replace(Session next,int slotId,S message){
        auto frame=next.snapshot();
        auto region=locate(Camera{}.project(0,0,1),frame->config.n);
        if(failTest||region>=frame->cells.size())throw std::runtime_error("candidate");
        world=std::move(next);snap=std::move(frame);id=region;presetId=slotId;
        camera={};back=0;layer=ordinaryLayer=Layer::terrain;enhanced=dirty=false;
        invalidateMap();++generation;ui.items.clear();ui.cancel();status.swap(message);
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
    void exchangeWorld(Command cmd,HWND hwnd){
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
                if(!GetOpenFileNameW(&d))return;
            }
            if(!confirm(hwnd))return;
            if(cmd==Command::open){
                auto next=Session::load(path);
                auto& cfg=next.engine().state().initial;
                int n=cfg.methaneKg?3:!cfg.waterKg?1:cfg.waterKg==preset("ocean").waterKg?2:0;
                replace(std::move(next),n,L"已打开指定存档 · 新保存将另建一代");
            }else if(cmd==Command::latest){
                bool fallback=false;
                auto next=Session::latest(slot(),fallback);
                replace(std::move(next),presetId,fallback?L"最新档损坏，已回退至有效存档":L"已恢复最新有效存档");
            }else if(cmd>=Command::wet&&cmd<=Command::methaneWorld){
                int n=int(cmd)-int(Command::wet);
                replace(Session(preset(presets[n])),n,L"已新建世界");
            }
        }catch(...){
            status=wasDirty&&!dirty?L"已保存，替换失败，保留原世界":L"替换失败，保留原世界";
        }
    }
    void action(int a,HWND hwnd){
        Command cmd=decode(a);
        if(cmd==Command::none||confirming)return;
        if(cmd==Command::open||cmd==Command::latest||cmd>=Command::wet){
            exchangeWorld(cmd,hwnd);return;
        }
        if(a>=10&&a<=19)invalidateMap();
        hint.clear();
        if(a==23)menu(hwnd);
        if(a==24){enhanced=!enhanced;invalidateMap();}
        if(a==19)layer=Layer::pressure;
        if(a==21||a==22)mode(a==22);
        if(a>=10&&a<(advanced?19:15))layer=Layer(a-10);
        if(a==1){world.pause(!world.paused());dirty=true;}
        if(a==2){world.pause(true);advance(true);}
        if(a==3){world.speed(world.rate()==8?1:2*world.rate());dirty=true;}
        if(a==4)try{save();}catch(...){status=L"保存失败，保留原世界";}
        if(a==6&&!world.tracks().contains(id)){world.mark(id);dirty=true;back=0;status=L"已标记区域，每步记录 · 请保存进度";}
        if(a==7&&world.tracks().contains(id)&&back+1<world.tracks().at(id).size())++back;
        if(a==8&&back)--back;
        if(a==9&&!world.tracks().empty()){
            auto it=world.tracks().upper_bound(id);
            choose((it==world.tracks().end()?world.tracks().begin():it)->first);
            auto n=snap->cells[id].normal;
            camera={atan2(n.y,n.x),asin(n.z),camera.zoom};
        }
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
        int x=w-497;
        ui.button(c,x,16,85,38,world.paused()?L"▶  运行":L"Ⅱ  暂停",1,true);
        ui.button(c,x+93,16,88,38,L"单步 10 分",2);
        ui.button(c,x+189,16,63,38,std::to_wstring(world.rate())+L" ×",3);
        ui.button(c,x+264,16,59,38,L"保存",4);
        ui.button(c,x+331,16,80,38,L"载入最新",5);
        ui.button(c,x+419,16,63,38,L"打开…",20);
        gx=198;gy=80;int gw=right-gx-6,gh=h-230;
        globe=render(*snap,camera,layer,gw,gh,id,enhanced);
        BITMAPINFO bi{};auto& info=bi.bmiHeader;
        info.biSize=sizeof(info);info.biWidth=gw;info.biHeight=-gh;info.biPlanes=1;info.biBitCount=32;
        SetDIBitsToDevice(dc,gx,gy,gw,gh,0,0,0,gh,globe.pixels.data(),&bi,DIB_RGB_COLORS);
        int saved=SaveDC(dc);IntersectClipRect(dc,gx,gy,gx+gw,gy+gh);
        SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,rgb(0x132935));
        for(auto a:globe.lines){
            MoveToEx(dc,gx+a.x,gy+a.y,nullptr);LineTo(dc,gx+a.u,gy+a.v);
        }
        std::vector<POINT> tags;
        for(auto a:globe.lines){
            int x=a.x,y=a.y;
            if(x<34||y<52||x>gw-34||y>gh-24||globe.pick(x,y)==id)continue;
            if(std::any_of(tags.begin(),tags.end(),[&](POINT p){return abs(p.x-x)<116&&abs(p.y-y)<78;}))continue;
            tags.push_back({x,y});
            c.fill(gx+x-30,gy+y-9,60,18,panel);
            c.label(gx+x-30,gy+y-9,number(a.value,0)+(layer==Layer::temperature?L"K":layer==Layer::pressure?L"hPa":L"m"),12,ink,false,60);
        }
        RestoreDC(dc,saved);
        c.fill(16,86,176,h-136,panel);
        c.label(32,101,L"图层   /   LAYERS",14,muted,true);
        for(int i=0;i<(advanced?9:5);i++)ui.choice(c,29,134+(advanced?32:36)*i,150,30,layers[i],10+i,int(layer)==i);
        ui.choice(c,29,advanced?422:314,150,30,L"氮气柱压",19,layer==Layer::pressure);
        if(!advanced){
            c.label(32,364,L"等值线为网格插值",14,muted);
            c.label(32,390,L"点击查看区域原值",14,muted);
        }
        ui.button(c,29,h-102,150,32,L"操作与帮助",23);
        c.label(32,472,L"新建世界",14,muted,true);
        for(int i=0;i<4;i++)ui.button(c,29,498+31*i,150,27,names[i],30+i,presetId==i);
        int mid=(gx+right)/2;
        c.label(gx+12,89,names[presetId],17,ink,true);
        c.label(right-130,90,L"N "+std::to_wstring(snap->config.n)+L"   /   "+std::to_wstring(snap->cells.size()),13,muted);
        S unit=layer==Layer::pressure?L"hPa":layer==Layer::light?L"W/m²":layer==Layer::temperature?L"K":int(layer)>=5?L"mol":L"m";
        if(layer!=Layer::phase){
            auto& g=globe;
            auto title=g.legend(layer)+L" "+unit;
            c.label(gx,h-146,title,title.size()>60?12:14,ink,true,gw);
            S msg=g.missing?L"缺测或无效 "+std::to_wstring(g.missing):L"有效 "+std::to_wstring(g.valid);
            if(g.outside)msg+=L" · 粉色超界 "+std::to_wstring(g.outside);
            if(g.interval)msg+=L" · 线距 "+number(g.interval,0)+unit;
            if(g.uniform)msg+=L" · 均匀";
            else if(g.valid&&g.interval&&g.lines.empty())msg+=L" · 无可见等值线";
            c.label(gx,h-122,msg,13,muted,false,gw);
            for(int i=0;i<310;i++)c.fill(mid-155+i,h-96,1,7,ramp(layer,i/309.));
            auto scale=(g.enhanced?L"局部增强 · ":L"绝对色标 · ")+number(g.from,g.enhanced?12:0)+L" ~ "+number(g.to,g.enhanced?12:0)+L" "+unit;
            c.label(gx,h-82,scale,14,g.enhanced?0xffc279:mint,false,gw);
            if(layer==Layer::temperature)ui.button(c,mid-65,88,130,28,enhanced?L"恢复绝对色标":L"局部增强",24,enhanced);
            if(layer==Layer::light){
                auto z=snap->star.direction.z;
                c.label(gx,92,L"直射纬度 "+number(asin(z)*180/3.141592653589793)+L"° · 0 为夜侧或晨昏线",13,mint,false,gw);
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
            c.label(x,y,key,14,muted);c.label(x+111,y,val,14,ink);
        };
        using namespace display;
        auto temp=query(*snap,id,Field::temperature);
        item(147,L"地表温度",temp.raw?number(*temp.raw,6)+L" K":L"无效");
        item(171,L"气层温度",cell.light.airK?number(*cell.light.airK)+L" K":L"无气层");
        item(195,L"日照",number(cell.light.incident)+L" W/m²");
        item(219,L"高程",number(cell.bedM)+L" m");
        item(243,L"液深",number(cell.depthM)+L" m");
        c.fill(x,275,266,1,line);
        if(!advanced){
            auto pressure=query(*snap,id,Field::pressure);
            c.label(x,288,L"区域环境",14,mint,true);
            item(320,L"氮气柱压",pressure.status==Status::noAir?L"无气层":pressure.raw?number(*pressure.raw/100)+L" hPa":L"无效");
            item(348,L"地表液体",cell.depthM==0?L"无液体":snap->config.waterKg?L"水":L"甲烷");
            c.label(x,389,L"物种库存与分相见进阶模式",14,muted);
            ui.button(c,x,422,266,36,L"在进阶模式查看此区域",22,false,true,122);
        }else{
        c.label(x,288,L"物种库存    /    mol",14,mint,true);
        for(int k=0;k<4;k++)item(316+k*22,layers[5+k],number(cell.mol[k],4));
        auto phaseText=[&](Field f){
            auto d=query(*snap,id,f);
            return d.raw?number(*d.raw):S(d.status==Status::unsupported?L"不支持":L"不适用");
        };
        item(407,L"固相 · 可凝物",phaseText(Field::solid));
        item(429,L"液相",phaseText(Field::liquid));
        item(451,L"封闭汽相",phaseText(Field::vapour));
        }
        c.fill(x,483,266,1,line);
        c.label(x,497,L"区域历史",15,mint,true);
        ui.button(c,x+153,493,113,28,L"下个标记",9,false,!world.tracks().empty());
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
        c.label(x,h-75,L"记录   "+std::to_wstring(world.count())+L" / 250000",13,muted);
        c.fill(0,h-37,w,37,panel);
        if(tracking&&!ui.hit(hover)){
            displayed=snap;shownGeneration=generation;
            hint=inspect(hover);
        }
        c.label(24,h-29,hint.empty()?status:hint,14,mint);
        c.label(w-565,h-29,L"W2-v1    /    规则 1    /    物性 1    ·    纯相封闭模型    ·    无云雨与行星化学",14,muted);
    }
};
App* app=nullptr;
void paint(HWND hwnd,HDC screen,bool preview=false){
    RECT rect{};GetClientRect(hwnd,&rect);
    int w=rect.right,h=rect.bottom;if(w<900||h<600)return;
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
    }else BitBlt(screen,0,0,w,h,dc,0,0,SRCCOPY);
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
    switch(msg){
    case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={1110,770};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(hwnd,&ps);paint(hwnd,dc);EndPaint(hwnd,&ps);return 0;}
    case WM_TIMER:if(a.confirming||a.world.paused()||!IsWindowEnabled(hwnd))return 0;a.advance(false);break;
    case WM_SIZE:if(GetCapture()==hwnd)ReleaseCapture();a.invalidateMap();a.ui.cancel();a.ui.items.clear();break;
    case WM_LBUTTONDOWN:
        if(a.confirming)return 0;
        a.tracking=false;a.hint.clear();
        if(a.ui.press(p)){if(a.ui.down)SetCapture(hwnd);break;}
        if(!a.inMap(p))return 0;
        a.ui.focus=0;a.drag=true;a.moved=false;a.last=p;SetCapture(hwnd);return 0;
    case WM_MOUSEMOVE:
        if(!a.drag){
            auto key=a.ui.hit(p);
            S text=key?a.help(a.ui.find(key)->action):a.inspect(p);
            if(key==a.ui.hot&&text==a.hint)return 0;
            a.ui.hot=key;a.hint=text;a.hover=p;a.tracking=true;
            TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,hwnd,0};TrackMouseEvent(&ev);
            break;
        }
        if(abs(p.x-a.last.x)+abs(p.y-a.last.y)<2)return 0;
        a.camera.lon-=(p.x-a.last.x)*.005/a.camera.zoom;
        a.camera.lat=std::clamp(a.camera.lat+(p.y-a.last.y)*.005/a.camera.zoom,-1.57,1.57);
        a.last=p;a.moved=true;break;
    case WM_MOUSELEAVE:a.tracking=false;a.hint.clear();a.ui.hot=0;break;
    case WM_CANCELMODE:case WM_KILLFOCUS:case WM_CAPTURECHANGED:
        a.tracking=false;a.ui.cancel();a.drag=false;a.hint.clear();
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
        ScreenToClient(hwnd,&p);
        if(!a.inMap(p)||a.ui.hit(p))return 0;
        a.camera.zoom=std::clamp(a.camera.zoom*pow(1.15,GET_WHEEL_DELTA_WPARAM(wp)/120.),.55,8.);
        a.hint.clear();break;
    case WM_KEYDOWN:
        if(a.confirming||a.ui.down||a.drag||(lp&(1L<<30)))return 0;
        a.tracking=false;a.hint.clear();a.ui.hot=0;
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
    app->world.pause(true);app->refresh();app->status=L"操作失败，已暂停 · 请检查模型边界、历史容量或存档";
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
    click(6);a.ui.focus=12;draw(true);
    if(a.ui.activate(6)||a.world.tracks().size()!=1)return 26;
    click(6);click(4);
    if(a.dirty||a.world.tracks().size()!=1)return 27;
    SendMessageW(win,WM_KEYDOWN,VK_SPACE,1L<<30);
    if(!a.world.paused())return 28;
    auto q=MAKELPARAM(500,300);
    auto expected=a.globe.pick(500-a.gx,300-a.gy);
    send(WM_MOUSEMOVE,q);auto hint=a.hint;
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
    fs::remove_all(root);
    return 0;
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show)try{
    SetProcessDPIAware();
    App state;app=&state;
    wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
    state.root=fs::path(exe).parent_path()/L"ObserverSaves";
    WNDCLASSW wc{};wc.lpfnWndProc=handle;wc.hInstance=inst;wc.lpszClassName=L"ObserverPlanet3";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);
    auto win=CreateWindowW(wc.lpszClassName,L"Observer   /   行星观测台",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1280,830,nullptr,nullptr,inst,nullptr);
    if(!win)return 1;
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
            state.mode(key==L"advanced");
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
        click(4);click(22);state.choose(42);click(5);
        if(!state.advanced||state.back||state.id!=locate(state.camera.project(0,0,1),64))return 7;
        dc=GetDC(win);paint(win,dc);ReleaseDC(win,dc);
        click(21);click(9);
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
