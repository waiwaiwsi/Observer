#pragma once
#include "environment.hpp"
#include <filesystem>
#include <map>
#include <memory>

namespace planet {
struct Sample {
    double seconds,surfaceK;
    Amounts mol;
    std::array<double,4> incoming{},outgoing{}; // mol over last step, bottom/right/top/left
    bool operator==(const Sample&) const = default;
};
struct Observation {
    Vec normal;
    double bedM,depthM,areaM2,pressurePa;
    Reading light;
    Partition phase;
    Amounts mol;
};
struct Snapshot {
    Config config;
    double seconds;
    Ledger ledger;
    Sun star{};
    std::vector<Observation> cells; // RegionId is the index within this world
};
class Session {
    Environment sim_;
    std::map<RegionId,std::vector<Sample>> tracks_;
    size_t count_=0;
    bool paused_=true;
    unsigned rate_=1;
    Sample sample(RegionId,const std::vector<EdgeFlow>*) const;
    std::string encode() const;
    static Session decode(std::string);
public:
    static constexpr size_t maxSamples=250000;
    static constexpr double dt=600;
    explicit Session(const Config&);
    const Environment& engine() const{return sim_;}
    std::shared_ptr<const Snapshot> snapshot() const;
    void mark(RegionId);
    const auto& tracks() const{return tracks_;}
    size_t count() const{return count_;}
    void pause(bool p){paused_=p;}
    bool paused() const{return paused_;}
    void speed(unsigned);
    unsigned rate() const{return rate_;}
    bool hasHistorySpace(unsigned steps) const{
        return tracks_.empty()||steps<=(maxSamples-count_)/tracks_.size();
    }
    void step();
    void tick();
    std::filesystem::path save(const std::filesystem::path& directory) const;
    static Session load(const std::filesystem::path& file);
    static Session latest(const std::filesystem::path& directory,bool& fallback);
};
RegionId locate(Vec normal,int n);
}
