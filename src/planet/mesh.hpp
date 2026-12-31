#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace planet {
using RegionId=std::uint32_t;
using EdgeId=std::uint32_t;
struct Vec {
    double x,y,z;
    bool operator==(const Vec&) const = default;
};
struct Region {
    Vec normal,center; // unit vector, then meters from the origin
    double area;
    std::array<EdgeId,4> edges{}; // bottom, right, top, left in face coordinates
    bool operator==(const Region&) const = default;
};
struct Edge {
    RegionId a,b;
    double length,distance; // shared arc, center-to-center arc (m)
    RegionId other(RegionId id) const;
    bool operator==(const Edge&) const = default;
};
struct Mesh {
    int n;
    double radius;
    std::vector<Region> regions;
    std::vector<Edge> edges;
    RegionId id(int face,int i,int j) const;
    bool operator==(const Mesh&) const = default;
};
Mesh sphere(int n,double radius);
}
