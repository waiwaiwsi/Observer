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
struct Button{RECT rect;int action;};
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
const wchar_t* layers[]={L"地形高程",L"入射日照",L"地表温度",L"液体深度",L"封闭相态",
                         L"SiO₂ 库存",L"N₂ 库存",L"H₂O 库存",L"CH₄ 库存"};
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
        advanced=research;
    }
    RegionId id=locate(camera.project(0,0,1),64);
    int presetId=0,gx=0,gy=0;
    size_t back=0;
    bool dirty=false,drag=false,moved=false;
    POINT last{};
    std::vector<Button> buttons;
    S status=L"拖动旋转    滚轮缩放    单击选区";
    fs::path root;
    fs::path slot() const{return root/presets[presetId];}
    void refresh(){
        if(back&&world.tracks().contains(id))
            back+=size_t((world.engine().state().time-snap->seconds)/Session::dt);
        snap=world.snapshot();
    }
    void resetView(){
        camera={};back=0;layer=ordinaryLayer=Layer::terrain;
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
        if(answer==IDYES)save();
        return answer==IDYES||answer==IDNO;
    }
    void choose(RegionId selected){if(selected!=Globe::space){id=selected;back=0;}}
    void action(int a,HWND hwnd){
        if(a==21||a==22)mode(a==22);
        if(a>=10&&a<(advanced?19:15))layer=Layer(a-10);
        if(a==1){world.pause(!world.paused());dirty=true;}
        if(a==2){world.pause(true);advance(true);}
        if(a==3){world.speed(world.rate()==8?1:2*world.rate());dirty=true;}
        if(a==4)save();
        if(a==20){
            wchar_t path[32768]{};
            auto folder=slot();
            OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=hwnd;
            dialog.lpstrFilter=L"Observer (*.obs)\0*.obs\0\0";dialog.lpstrFile=path;
            dialog.nMaxFile=32768;dialog.lpstrInitialDir=folder.c_str();
            dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
            if(GetOpenFileNameW(&dialog)&&confirm(hwnd)){
                auto next=Session::load(path);
                auto& cfg=next.engine().state().initial;
                presetId=cfg.methaneKg?3:!cfg.waterKg?1:cfg.waterKg==preset("ocean").waterKg?2:0;
                world=std::move(next);dirty=false;resetView();
                status=L"已打开指定存档 · 新保存将另建一代";
            }
        }
        if((a==5||a>=30)&&confirm(hwnd)){
            bool fallback=false;
            auto next=a==5?Session::latest(slot(),fallback):Session(preset(presets[a-30]));
            world=std::move(next);
            if(a>=30)presetId=a-30;
            dirty=false;resetView();
            status=a!=5?L"已新建世界":fallback?L"最新档损坏，已回退至有效存档":L"已恢复最新有效存档";
        }
        if(a==6){world.mark(id);dirty=true;back=0;status=L"已标记区域，每步记录 · 请保存进度";}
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
        Canvas c{dc};buttons.clear();
        c.fill(0,0,w,h,bg);
        auto button=[&](int x,int y,int width,int height,S title,int a,bool active=false){
            c.fill(x,y,width,height,active?mint:0x1a303d);
            c.label(x,y+(height-20)/2,title,14,active?bg:ink,active,width);
            buttons.push_back({{x,y,x+width,y+height},a});
        };
        int right=w-314;
        c.fill(0,0,w,70,panel);c.fill(0,69,w,1,line);
        c.fill(22,21,5,28,mint);
        c.label(38,16,L"OBSERVER",25,ink,true);
        button(192,16,87,38,L"普通模式",21,!advanced);
        button(283,16,87,38,L"进阶模式",22,advanced);
        c.label(392,17,clockText(snap->seconds),23,mint,true);
        int x=w-497;
        button(x,16,85,38,world.paused()?L"▶  运行":L"Ⅱ  暂停",1,true);
        button(x+93,16,88,38,L"单步 10 分",2);
        button(x+189,16,63,38,std::to_wstring(world.rate())+L" ×",3);
        button(x+264,16,59,38,L"保存",4);
        button(x+331,16,80,38,L"载入最新",5);
        button(x+419,16,63,38,L"打开…",20);
        gx=198;gy=80;int gw=right-gx-6,gh=h-201;
        globe=render(*snap,camera,layer,gw,gh,id);
        BITMAPINFO bi{};auto& info=bi.bmiHeader;
        info.biSize=sizeof(info);info.biWidth=gw;info.biHeight=-gh;info.biPlanes=1;info.biBitCount=32;
        SetDIBitsToDevice(dc,gx,gy,gw,gh,0,0,0,gh,globe.pixels.data(),&bi,DIB_RGB_COLORS);
        c.fill(16,86,176,h-136,panel);
        c.label(32,101,L"图层   /   LAYERS",14,muted,true);
        for(int i=0;i<(advanced?9:5);i++)button(29,134+36*i,150,31,layers[i],10+i,int(layer)==i);
        if(!advanced){
            c.label(32,330,L"观察操作",14,mint,true);
            c.label(32,357,L"空格   运行或暂停",14,ink);
            c.label(32,383,L"单步推进模拟时间",14,muted);
            c.label(32,405,L"10 分钟，然后暂停",14,muted);
            c.label(32,435,L"Tab   切换模式",14,ink);
        }
        c.label(32,472,L"新建世界",14,muted,true);
        for(int i=0;i<4;i++)button(29,503+35*i,150,30,names[i],30+i,presetId==i);
        int mid=(gx+right)/2;
        c.label(gx+12,89,names[presetId],17,ink,true);
        c.label(right-130,90,L"N "+std::to_wstring(snap->config.n)+L"   /   "+std::to_wstring(snap->cells.size()),13,muted);
        S unit=layer==Layer::light?L"W/m²":layer==Layer::temperature?L"K":int(layer)>=5?L"mol":L"m";
        if(layer!=Layer::phase){
            c.label(mid-160,h-117,S(layers[int(layer)])+L"   /   "+unit,14,ink,true,320);
            for(int i=0;i<310;i++)c.fill(mid-155+i,h-88,1,7,ramp(layer,globe.low==globe.high?.5:i/309.));
            c.label(mid-155,h-77,number(globe.low),13,muted);
            c.label(mid+66,h-77,number(globe.high),13,muted,false,116);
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
        button(x+180,99,86,32,marked?L"已标记":L"＋ 标记",6,marked);
        auto item=[&](int y,S key,S val){
            c.label(x,y,key,14,muted);c.label(x+111,y,val,14,ink);
        };
        using namespace display;
        auto temp=query(*snap,id,Field::temperature);
        item(147,L"地表温度",temp.raw?number(*temp.raw,5)+L" K":L"无效");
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
            button(x,422,266,36,L"在进阶模式查看此区域",22);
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
        button(x+153,493,113,28,L"下个标记",9);
        if(marked){
            auto& track=world.tracks().at(id);
            auto& s=track[track.size()-1-back];
            button(x,532,40,27,L"〈",7);button(x+225,532,40,27,L"〉",8);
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
        c.label(24,h-29,status,14,mint);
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
    if(preview){
        GdiFlush();
        BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);
        file.bfSize=file.bfOffBits+4*w*h;
        std::ofstream out("viewer-preview.bmp",std::ios::binary);
        out.write((char*)&file,sizeof(file));out.write((char*)&info,sizeof(info));out.write((char*)pixels,4*w*h);
    }else BitBlt(screen,0,0,w,h,dc,0,0,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
LRESULT CALLBACK handle(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)try{
    auto& a=*app;
    POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    switch(msg){
    case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={1110,770};return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(hwnd,&ps);paint(hwnd,dc);EndPaint(hwnd,&ps);return 0;}
    case WM_TIMER:if(a.world.paused()||!IsWindowEnabled(hwnd))return 0;a.advance(false);break;
    case WM_LBUTTONDOWN:
        for(auto b:a.buttons)if(PtInRect(&b.rect,p)){
            a.action(b.action,hwnd);InvalidateRect(hwnd,nullptr,FALSE);return 0;
        }
        a.drag=true;a.moved=false;a.last=p;SetCapture(hwnd);return 0;
    case WM_MOUSEMOVE:
        if(!a.drag)return 0;
        if(abs(p.x-a.last.x)+abs(p.y-a.last.y)<2)return 0;
        a.camera.lon-=(p.x-a.last.x)*.005/a.camera.zoom;
        a.camera.lat=std::clamp(a.camera.lat+(p.y-a.last.y)*.005/a.camera.zoom,-1.57,1.57);
        a.last=p;a.moved=true;break;
    case WM_CAPTURECHANGED:a.drag=false;return 0;
    case WM_LBUTTONUP:
        if(a.drag&&!a.moved)a.choose(a.globe.pick(p.x-a.gx,p.y-a.gy));
        a.drag=false;ReleaseCapture();break;
    case WM_MOUSEWHEEL:a.camera.zoom=std::clamp(a.camera.zoom*pow(1.15,GET_WHEEL_DELTA_WPARAM(wp)/120.),.55,8.);break;
    case WM_KEYDOWN:
        if(wp==VK_TAB&&!(lp&(1L<<30)))a.mode(!a.advanced);
        if(wp==VK_SPACE)a.action(1,hwnd);
        if(wp==VK_RIGHT)a.action(2,hwnd);
        if(wp>='1'&&wp<='9')a.action(10+int(wp-'1'),hwnd);
        if(wp=='S')a.action(4,hwnd);
        break;
    case WM_CLOSE:if(a.confirm(hwnd))DestroyWindow(hwnd);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    default:return DefWindowProcW(hwnd,msg,wp,lp);
    }
    InvalidateRect(hwnd,nullptr,FALSE);return 0;
}catch(const std::exception& e){
    app->world.pause(true);app->refresh();app->status=L"操作失败，已暂停 · 请检查模型边界、历史容量或存档";
    MessageBoxA(hwnd,e.what(),"Observer",MB_ICONWARNING);InvalidateRect(hwnd,nullptr,FALSE);return 0;
}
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
        if(state.buttons.empty()||!fs::exists("viewer-preview.bmp"))return 3;
        auto click=[&](int action){
            for(auto b:state.buttons)if(b.action==action){
                auto pt=MAKELPARAM(b.rect.left+4,b.rect.top+4);
                SendMessageW(win,WM_LBUTTONDOWN,0,pt);SendMessageW(win,WM_LBUTTONUP,0,pt);
                return;
            }
            throw std::runtime_error("missing control");
        };
        click(6);
        SendMessageW(win,WM_KEYDOWN,VK_RIGHT,0);
        SendMessageW(win,WM_KEYDOWN,'3',0);
        SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);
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
