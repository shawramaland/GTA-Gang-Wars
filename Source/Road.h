#pragma once
#include "Encounter.h"
#include <cstring>

namespace wz {
// v0.24: every gang drives its own car, on the side of the road where it belongs.
#ifdef WZ_III
constexpr int gangCar(int type) {
    switch(type) { case 7: return 134; case 8: return 132; case 9: return 137; case 10: return 136;
        case 11: return 135; case 12: return 138; case 13: return 139; }
    return 0;
}
constexpr bool onTwoWheels(int) { return false; }
#else
// Cuban Hermes, Voodoo, Gang Burrito and Angel are the cars the story gives
// them. Diaz drives a Sentinel, the Forellis a Sentinel XS, Tommy's men an Admiral.
constexpr int gangCar(int type) {
    switch(type) { case 7: return 164; case 8: return 142; case 9: return 179; case 10: return 135;
        case 11: return 174; case 12: return 166; case 13: return 175; }
    return 0;
}
constexpr bool onTwoWheels(int model) { return model==166 || model==193; }
#endif
// One lane of one street: a point on its middle line, the way the traffic goes
// there and how far to the right of the middle a car belongs.
struct Lane { Vec at{},dir{}; float side=1.55f; };
struct RoadData {
    int nodes,stride,first,links,mask,connections,shared,lanes,laneStride,to;
};
#ifdef WZ_III
constexpr RoadData roadData{4930,0x20,0x18,0x1A,0xFF,0x3434A,0x40BAE,0x26840,0x18,0x10};
constexpr int roadLinks=2076,roadConnections=10260;
#else
constexpr RoadData roadData{9650,0x14,0x0C,0x10,0x0F,0x3A980,0x49890,0x2F1E8,0x0C,0x04};
constexpr int roadLinks=3500,roadConnections=20400;
#endif
template<class T> T peek(const unsigned char* base,int offset) { T v; std::memcpy(&v,base+offset,sizeof(T)); return v; }
inline Vec roadNode(const unsigned char* base,int id) {
    const int o=id*roadData.stride;
#ifdef WZ_III
    return {peek<float>(base,o),peek<float>(base,o+4),peek<float>(base,o+8)};
#else
    return {peek<short>(base,o+4)*.125f,peek<short>(base,o+6)*.125f,peek<short>(base,o+8)*.125f};
#endif
}
// The lane that leaves this node closest to the wanted direction. The game
// itself refuses to put a car where no lane goes that way, and so do we.
inline bool pickLane(const unsigned char* base,int id,Vec want,Lane& out) {
    if(!base || id<0 || id>=roadData.nodes) return false;
    const int o=id*roadData.stride,first=peek<short>(base,o+roadData.first);
    const int count=peek<unsigned char>(base,o+roadData.links)&roadData.mask;
    const Vec here=roadNode(base,id);
    if(first<0 || count<1 || count>12 || first+count>roadConnections || !valid(here)) return false;
    want.z=0; want=unit(want);
    float best=-2.f;
    for(int i=0;i<count;++i) {
        const int next=peek<unsigned short>(base,roadData.connections+2*(first+i))&0x3FFF;
        const int link=peek<short>(base,roadData.shared+2*(first+i));
        if(next>=roadData.nodes || next==id || link<0 || link>=roadLinks) continue;
        const int l=roadData.lanes+link*roadData.laneStride;
        const bool along=peek<short>(base,l+roadData.to)==next;
#ifdef WZ_III
        const int left=peek<unsigned char>(base,l+0x12),right=peek<unsigned char>(base,l+0x13);
#else
        const int both=peek<unsigned char>(base,l+0x08),left=both&7,right=(both>>3)&7;
#endif
        const int mine=along?left:right,other=along?right:left;
        if(mine<1 || mine>6) continue;
        Vec d=roadNode(base,next)-here;
        if(!valid(d) || std::fabs(d.z)>.2f*std::sqrt(d.x*d.x+d.y*d.y)) continue;
        d.z=0;
        if(dot(d,d)<16.f) continue;
        d=unit(d);
        const float fits=dot(d,want);
        if(fits<=best) continue;
        best=fits;
        // Lanes are five metres wide. The outer one, next to the pavement.
        const float inner=other?.5f:.5f-.5f*float(mine);
        out={here,d,(inner+float(mine-1))*5.f};
    }
    return best>-2.f;
}
} // namespace wz
