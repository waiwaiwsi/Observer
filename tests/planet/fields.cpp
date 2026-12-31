#include "fields.hpp"
#include <iostream>
using namespace planet;
using namespace planet::display;
void check(bool ok){if(!ok)throw std::runtime_error("field contract");}
int main(){
    for(auto name:{"dry","wet","methane","ocean"}){
        auto cfg=preset(name);cfg.n=16;
        Session world(cfg);
        auto s=world.snapshot();
        auto p=range(*s,Field::pressure),d=range(*s,Field::depth);
        check(cfg.pressure?p.uniform()&&p.count==s->cells.size():!p.low&&!p.count);
        check(cfg.pressure?d.count>0:!d.count);
        for(RegionId i=0;i<s->cells.size();i++){
            auto q=[&](Field f){return query(*s,i,f);};
            check(q(Field::temperature).raw==world.engine().read(i).surfaceK);
            check(q(Field::pressure).raw==world.engine().column(i).pressurePa);
            check(q(Field::depth).raw==world.engine().state().depth(i));
            check(q(Field::air).raw==world.engine().read(i).airK);
            check(q(Field::water).raw==world.engine().state().mol[2][i]);
            check(q(Field::humidity).status==Status::unsupported);
            if(cfg.methaneKg)check(q(Field::solid).status==Status::unsupported);
            if(!cfg.pressure)check(q(Field::solid).status==Status::notApplicable&&
                q(Field::pressure).status==Status::noAir&&q(Field::depth).status==Status::noLiquid);
        }
        std::cout<<name<<" pressure cells="<<p.count<<" wet cells="<<d.count<<"\n";
    }
    check(describe(Field::temperature).unit=="K"&&describe(Field::pressure).unit=="Pa");
    auto cfg=preset("wet");cfg.n=1;
    auto test=*Session(cfg).snapshot();
    auto& c=test.cells[0];
    c.light.airK.reset();
    check(query(test,0,Field::air).status==Status::unrecorded);
    check(range(test,Field::temperature).uniform());
    for(double delta:{.04,5.}){
        c.light.surfaceK=cfg.temperature+delta;
        auto r=range(test,Field::temperature);
        check(!r.uniform()&&std::abs(*r.high-*r.low-delta)<1e-11);
    }
    c.light.surfaceK=std::numeric_limits<double>::quiet_NaN();
    check(query(test,0,Field::temperature).status==Status::invalid&&range(test,Field::temperature).count==5);
}
