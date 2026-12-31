#pragma once
// A control has a stable focus key, independent of its command (two buttons
// can open advanced mode). Only validated commands reach the application.
enum class Command : int { none, run, step, speed, save, latest, mark, older, newer,
    next, terrain, light, temperature, depth, phase, silica, nitrogen, water,
    methane, pressure, open, ordinary, advanced, help, enhance,
    reset=35,newMenu,labels,closePage,loadMenu,scalePage,dismiss,
    mapHelp,timeHelp,worldHelp,historyHelp,keyHelp,worldMenu,compareToggle,compareClear,
    regions,sortRegions,filterRegions,prevRegions,nextRegions,refreshRegions,exportRegions,historyChart,energyLedger,exportHistory,
    firstRow=60,lastRow=69,researchHelp=70,initialParameters=71,
    wet=30, dry, ocean, methaneWorld };
inline Command decode(int id){
    return (id>=1&&id<=24)||(id>=35&&id<=59)||(id>=60&&id<=71)||(id>=30&&id<=33)?Command(id):Command::none;
}
struct Button { RECT rect; int action,key; bool enabled; S name; };
struct Theme {
    unsigned normal=0x1a303d,hover=0x284957,pressed=0x346275,selected=mint;
    int font=14,pad=4;
};
struct Controls {
    std::vector<Button> items;
    int hot=0,down=0,focus=0;
    Theme theme;
    const Button* find(int key)const{
        for(auto& b:items)if(b.key==key)return &b;
        return nullptr;
    }
    int hit(POINT p)const{
        for(auto& b:items)if(PtInRect(&b.rect,p))return b.key;
        return 0;
    }
    int activate(int key)const{
        auto b=find(key);return b&&b->enabled?b->action:0;
    }
    bool press(POINT p){
        hot=hit(p);
        if(activate(hot))focus=down=hot;
        return hot!=0;
    }
    int release(POINT p){
        int old=down;down=0;hot=hit(p);
        return old==hot?activate(old):0;
    }
    void cancel(){hot=down=0;}
    void traverse(int dir){
        int n=int(items.size()),i=0;
        while(i<n&&items[i].key!=focus)++i;
        if(i==n)i=dir>0?-1:0;
        for(int j=0;j<n;++j){
            i=(i+dir+n)%n;
            if(items[i].enabled){focus=items[i].key;return;}
        }
        focus=0;
    }
    void finish(){
        if(focus&&!activate(focus)){
            if(find(focus))traverse(1);
            else focus=activate(21)?21:0;
        }
        if(!activate(down))down=0;
        if(!find(hot))hot=0;
    }
    void button(Canvas& c,int x,int y,int w,int h,S name,int id,
                bool active=false,bool enabled=true,int key=0){
        if(!key)key=id;
        enabled=enabled&&decode(id)!=Command::none;
        h=std::max(h,theme.font+2*theme.pad);
        w=std::max(w,2*theme.pad+theme.font);
        items.push_back({{x,y,x+w,y+h},id,key,enabled,name});
        auto color=!enabled?panel:down==key&&hot==key?theme.pressed:
            hot==key?theme.hover:active?theme.selected:theme.normal;
        c.fill(x,y,w,h,color);
        if(enabled&&focus==key){
            auto ring=color==theme.selected?bg:mint;
            c.fill(x+1,y+1,w-2,2,ring);c.fill(x+1,y+h-3,w-2,2,ring);
            c.fill(x+1,y+1,2,h-2,ring);c.fill(x+w-3,y+1,2,h-2,ring);
        }
        c.label(x,y+(h-theme.font-6)/2,name,theme.font,
                !enabled?muted:color==theme.selected?bg:ink,active,w);
        if(active&&enabled&&focus!=key)c.fill(x+3,y+4,2,h-8,color==theme.selected?bg:mint);
    }
    void section(Canvas& c,int x,int y,int w,int h,S title){
        c.fill(x,y,w,h,panel);
        c.label(x+16,y+14,title,15,muted,true);
    }
    void field(Canvas& c,int x,int y,S key,S value,int offset=111){
        c.label(x,y,key,14,muted);c.label(x+offset,y,value,14,ink);
    }
    void tip(Canvas& c,RECT r,S value){
        c.fill(r.left,r.top,r.right-r.left,r.bottom-r.top,0x253f4b);
        c.fill(r.left,r.top,3,r.bottom-r.top,mint);
        c.label(r.left+10,r.top+6,value,14,ink);
    }
    int menu(HWND win,int key,std::initializer_list<std::pair<int,S>> options){
        auto trigger=find(key);if(!trigger)return 0;
        POINT origin{trigger->rect.left,trigger->rect.bottom};
        ClientToScreen(win,&origin);
        auto menu=CreatePopupMenu();if(!menu)return 0;
        for(auto& [id,title]:options)AppendMenuW(menu,MF_STRING,id,title.c_str());
        int choice=TrackPopupMenu(menu,TPM_RETURNCMD,origin.x,origin.y,0,win,nullptr);
        DestroyMenu(menu);focus=key;
        return choice;
    }
    void menuRow(Canvas& c,int x,int y,int width,S title,int command,bool branch=false,bool open=false){
        items.push_back({{x,y,x+width,y+38},command,command,true,title});
        bool active=hot==command||open||focus==command;
        c.fill(x,y,width,38,down==command?theme.pressed:active?theme.hover:panel);
        if(focus==command)c.fill(x,y+6,2,26,mint);
        if(branch)c.label(x+10,y+6,L"‹",18,muted);
        c.label(x+30,y+9,title,theme.font,active?mint:ink);
    }
    void choice(Canvas& c,int x,int y,int w,int h,S title,int id,bool selected){
        button(c,x,y,w,h,title,id,selected);
    }
};
