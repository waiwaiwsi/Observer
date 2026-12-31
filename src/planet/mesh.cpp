#include "mesh.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>

namespace planet {
namespace {
using Point=std::array<int,3>;
// Integer cube coordinates give identical seam keys on either face.
// Each local (u,v) frame is right handed with respect to its outward normal.
Point cube(int face,int u,int v,int n) {
    switch(face) {
        case 0:return {n,u,v};
        case 1:return {-n,-u,v};
        case 2:return {-u,n,v};
        case 3:return {u,-n,v};
        case 4:return {u,v,n};
        default:return {u,-v,-n};
    }
}
Vec unit(Point p) {
    auto [x,y,z]=p;
    double r=std::sqrt(double(x*x+y*y+z*z));
    return {x/r,y/r,z/r};
}
double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double arc(Vec a,Vec b) {
    auto c=cross(a,b);
    return std::atan2(std::sqrt(dot(c,c)),dot(a,b));
}
double solidAngle(Vec a,Vec b,Vec c) {
    return 2*std::atan2(dot(a,cross(b,c)),1+dot(a,b)+dot(b,c)+dot(c,a));
}
}
RegionId Edge::other(RegionId id) const {
    if(a==id)return b;
    if(b==id)return a;
    throw std::out_of_range("region is not incident to edge");
}
RegionId Mesh::id(int face,int i,int j) const {
    if(face<0||face>=6||i<0||i>=n||j<0||j>=n)throw std::out_of_range("face/i/j outside mesh");
    return RegionId((face*n+j)*n+i);
}
Mesh sphere(int n,double radius) {
    if(n<1||n>128)throw std::invalid_argument("resolution N must be 1..128");
    if(!(radius>0 && std::isfinite(radius*radius*16)))throw std::invalid_argument("invalid radius in m");
    Mesh mesh{n,radius,{},{}};
    mesh.regions.reserve(6*n*n);
    mesh.edges.reserve(12*n*n);
    std::map<std::pair<Point,Point>,EdgeId> open;
    for(int f=0;f<6;++f)for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        auto p=[&](int du,int dv){return cube(f,2*i-n+du,2*j-n+dv,n);};
        Point v[]={p(0,0),p(2,0),p(2,2),p(0,2)};
        Vec a=unit(v[0]),b=unit(v[1]),c=unit(v[2]),d=unit(v[3]),u=unit(p(1,1));
        auto area=radius*radius*(solidAngle(a,b,c)+solidAngle(a,c,d));
        if(!(area>0))throw std::logic_error("degenerate spherical cell");
        Region region{u,{radius*u.x,radius*u.y,radius*u.z},area};
        RegionId id=mesh.id(f,i,j);
        for(int k=0;k<4;k++) {
            auto ends=std::minmax(v[k],v[(k+1)%4]);
            auto [it,fresh]=open.emplace(ends,EdgeId(mesh.edges.size()));
            region.edges[k]=it->second;
            if(fresh) {
                mesh.edges.push_back({id,id,radius*arc(unit(ends.first),unit(ends.second)),0});
            } else {
                auto& edge=mesh.edges[it->second];
                edge.b=id;
                edge.distance=radius*arc(mesh.regions.at(edge.a).normal,u);
                open.erase(it);
            }
        }
        mesh.regions.push_back(region);
    }
    if(!open.empty()||mesh.edges.size()!=size_t(12*n*n))throw std::logic_error("unclosed sphere");
    return mesh;
}
}
