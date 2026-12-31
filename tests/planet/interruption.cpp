#include "observer.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace fs=std::filesystem;
using namespace planet;

void require(bool ok,const char* reason){
    if(!ok)throw std::runtime_error(reason);
}

int main(int argc,char** argv)try{
    if(argc==3&&std::string_view(argv[1])=="finish"){
        const fs::path work=argv[2];
        require(work.parent_path()==fs::current_path()&&work.filename().string().starts_with("interruption-"),
                "unexpected test path");
        require(fs::remove(work/"slot/world-000002.obs.0.part")&&fs::remove(work/"slot")&&fs::remove(work),
                "test directory not empty");
        return 0;
    }
    require(argc==2,"expected stage");
    auto mode=std::string_view(argv[1]);
    auto cfg=preset("wet");cfg.n=64;
    Session expected(cfg);
    expected.mark(17);expected.step();
    const fs::path root="slot";
    auto staging=root/"world-000002.obs.0.part"/"payload";
    if(mode=="write"){
        require(fs::create_directory(root),"test slot already exists");
        expected.save(root);
        for(RegionId i=0;i<expected.engine().state().bed.size();++i)expected.mark(i);
        for(int i=0;i<8;++i)expected.step();
        // Exit only this test executable, without running save cleanup. The main
        // thread uses the unmodified production path, including its read-back.
        std::jthread observer([&](std::stop_token stop){
            while(!stop.stop_requested()){
                std::error_code ec;
                auto bytes=fs::file_size(staging,ec);
                if(!ec&&bytes>0)std::_Exit(73);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
        expected.save(root);
        throw std::runtime_error("interruption window missed");
    }
    require(mode=="recover","unknown stage");
    auto bytes=fs::file_size(staging);
    require(bytes>0&&!fs::exists(root/"world-000002.obs"),"publication was not interrupted");
    bool fallback=true;
    auto restored=Session::latest(root,fallback);
    auto equal=[&](const Session& actual){
        return actual.engine().state()==expected.engine().state()&&actual.engine().ledger()==expected.engine().ledger()&&
               actual.tracks()==expected.tracks()&&actual.paused()==expected.paused()&&actual.rate()==expected.rate();
    };
    require(!fallback&&equal(restored),"first generation recovery");
    restored.step();expected.step();
    require(equal(restored),"resume mismatch");
    auto next=restored.save(root);
    require(next.filename()=="world-000002.obs"&&equal(Session::latest(root,fallback))&&!fallback,"republish");
    require(fs::file_size(staging)==bytes,"staged file modified");
    std::cout<<"interrupted staging bytes="<<bytes<<"; recovered 600 s, resumed to 1200 s and republished generation 2\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}
