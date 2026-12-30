#include "b_fixtures.hpp"
#include <iostream>
#include <map>
using namespace rc2;
using enum Op;

struct Path {
    State s=initial('D');
    Observer o{s};
    double now=0;
    void fire(Op op,int i,int j,double t,int dy=0,int size=1) {
        for(auto c:s.channels()) {
            if(c.op!=op||c.i!=i||c.j!=j) continue;
            if(op==Op::move && (c.motion.delta.y!=dy || int(c.motion.ids.size())!=size)) continue;
            auto before=s;
            o.interval(s,now,t);
            require(s.apply(c,t),"rejected witness");
            o.observe(before,{t,c,true},s);
            now=t;return;
        }
        throw std::runtime_error("missing witness channel "+std::to_string(int(op))+" at "+std::to_string(t));
    }
    void assemble(bool adsorb=true) {
        if(adsorb) fire(bind,0,5,.01);
        for(auto [i,j]:{std::pair{6,4},{4,7},{7,5}}) {
            fire(charge,i,i,now+.01);fire(join,i,j,now+.01);
        }
        require(o.candidates.size()==1,"new path");
        if(adsorb) fire(release,0,5,.1);
        fire(move,4,4,.2,1,4);
    }
};
void witnesses() {
    Path p;
    p.assemble();
    require(p.o.candidates[0].chain.order==std::array{6,4,7,5},"order");
    p.fire(move,4,4,.71,-1,4);
    p.fire(move,4,4,.72,1,4);
    p.fire(move,4,4,1.8,-1,4);
    p.fire(bind,0,5,1.9);
    auto& a=p.o.candidates[0];
    require(a.confirmed==.72+1 && a.returnAt==1.8 && a.rebound==1.9,"recontact");
    Path broken;broken.assemble();
    broken.fire(cut,0,2,.3);broken.fire(join,0,2,.4);
    require(!broken.o.intact() && broken.o.candidates[0].end=="parent_cut","resurrection");
    Path damage;damage.assemble();
    damage.fire(cut,6,4,.3);damage.fire(join,6,4,.4);
    require(damage.o.candidates.size()==2 && damage.o.candidates[0].end=="product_changed"
      && damage.o.candidates[1].away==.4 && damage.o.candidates[0].chain!=damage.o.candidates[1].chain,"versions");
    Path boundary;boundary.assemble();
    boundary.fire(move,4,4,1.2,-1,4);
    require(boundary.o.candidates[0].end=="boundary","boundary ambiguity");
    Path contactOnly;contactOnly.assemble(false);
    contactOnly.o.interval(contactOnly.s,.2,1.25,true);
    require(!contactOnly.o.candidates[0].priorWeak && contactOnly.o.candidates[0].confirmed==1.2,"geometric only");
    Path trapped;trapped.assemble();
    trapped.fire(move,4,4,.3,-1,4);
    trapped.o.finish();
    require(trapped.o.candidates[0].end=="still_bound","contact without bridge");
    Path shortWindow;shortWindow.assemble();shortWindow.o.finish();
    require(shortWindow.o.candidates[0].end=="censored","censor");
    Path weakOnly;weakOnly.fire(bind,0,5,.1);weakOnly.fire(release,0,5,.2);
    weakOnly.fire(move,5,5,.3,1);
    require(weakOnly.o.candidates.empty() && weakOnly.o.offs==1,"adsorption only");
    auto far=initial('D');
    for(int i=4;i<8;++i) far.w.p[i].y=12;
    Path distant{far,Observer(far)};
    distant.assemble(false);
    require(distant.o.candidates[0].end=="background","remote product");
    auto pre=p.s;for(auto& stamp:pre.stamps) stamp.formed=0;
    require(!product(pre),"preformed");
    auto wrapped=initial('D');
    for(int i=4;i<8;i++) wrapped.w.p[i].y-=16;
    require(View(wrapped).contacts==10,"periodic contacts");
    World pair{{{0,0,0},{1,0,0}},{}};
    State free(pair,{{0,Species::X,true},{1,Species::Y}});
    auto choose=[](const State& s,Op op){
        for(auto c:s.channels()) if(c.op==op) return c;
        throw std::runtime_error("missing channel");
    };
    auto link=choose(free,join);
    auto result=free;
    result.apply(link,1);result.apply(choose(result,cut),2);
    require(result.inv==free.inv && !result.heat,"no-template recovery");
    auto rejects=[](auto f){try{f();}catch(const std::runtime_error&){return true;}return false;};
    auto noHeat=link;noHeat.heat=0;
    require(rejects([&]{result.commit(noHeat,3);}) && result.inv==free.inv,"heat fault");
    for(auto c:result.channels()) if(c.op==move && c.i==0 && c.motion.delta.x==-1) result.apply(c,3);
    require(rejects([&]{result.apply(link,4);}),"stale channel");
    std::cout<<"release, reset, cuts, versions, censor, periodic, no-template, heat and stale faults passed\n";
}

// Pull a permuted state and channel back to the original labeling.
using Signature=std::tuple<Op,int,int,int,int,int,int,double,int,std::vector<int>>;
auto signatures(const State& s,bool permuted) {
    std::multiset<Signature> result;
    auto label=[&](int i){int id=int(s.id(i));return permuted&&id<2?1-id:id;};
    for(auto c:s.channels()) {
        State out=s;
        bool ok=out.apply(c,1);
        int i=label(c.i),j=label(c.j);
        if((c.op==bind||c.op==release) && i>j) std::swap(i,j);
        auto d=c.motion.delta;
        std::vector<int> dest;
        for(int a=0;a<8;a++) {
            int k=permuted?7-a:a;
            auto p=out.w.p[k];
            require(label(k)==a,"inverse map");
            dest.insert(dest.end(),{p.x,p.y,p.a,int(out.inv.units[k].active),int(out.inv.units[k].kind)});
            for(int b=0;b<8;b++) {
                int mask=0;
                for(auto e:out.w.links) {
                    int x=label(e.i),y=label(e.j);
                    if(x==a&&y==b) mask|=e.weak?2:1;
                    if(e.weak&&x==b&&y==a) mask|=2;
                }
                dest.push_back(mask);
            }
        }
        if(c.op==move) {
            i=j=8;
            for(int k:c.motion.ids) i=j=std::min(i,label(k));
            for(int k=0;k<8;k++) dest.push_back(std::any_of(c.motion.ids.begin(),c.motion.ids.end(),
                [&](int x){return label(x)==k;}));
        }
        result.emplace(c.op,i,j,d.x,d.y,d.a,ok,c.rate,out.energy()-s.energy(),dest);
    }
    return result;
}
void relabel() {
    auto s=initial('D');
    for(auto c:s.channels()) if(c.op==charge && c.i==6) s.apply(c,.1);
    auto w=s.w;auto u=s.inv.units;
    std::reverse(w.p.begin(),w.p.end());std::reverse(u.begin(),u.end());
    for(auto& m:u) if(m.id<2)m.id=1-m.id;
    for(auto& e:w.links){e.i=7-e.i;e.j=7-e.j;}
    require(signatures(s,false)==signatures(State(w,u),true),"relabel distribution");
}
void replay() {
    auto s=initial('D');
    Reactor live(s,330000),unwatched=live;
    Observer observer(s);
    auto advance=[](Reactor& r,Observer& o,double end){
        auto old=r.state();auto t=r.time();
        auto e=r.step(end);
        o.interval(old,t,r.time(),!e && end==8);
        if(e)o.observe(old,*e,r.state());
        return e;
    };
    while(advance(live,observer,.75)) {}
    auto copy=live;auto saved=observer;
    while(unwatched.step(.75)) {}
    int n=0;
    for(;;) {
        auto e=advance(live,observer,8);
        require(advance(copy,saved,8)==e && unwatched.step(8)==e,"event mismatch");
        require(live.state()==copy.state() && live.state()==unwatched.state() && saved==observer,"state mismatch");
        if(!e)break;
        ++n;
    }
    Reactor direct(s,330000);
    while(direct.step(8)) {}
    require(direct.state()==live.state() && direct.time()==live.time(),"pending mismatch");
    std::cout<<"replay events after snapshot="<<n<<"\n";
}
int main() try {witnesses();relabel();replay();}
catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
