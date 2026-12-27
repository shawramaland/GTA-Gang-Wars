#pragma once
#include "Encounter.h"
#include "Road.h"
#include <cstring>

namespace wz {
// A small typed encoder for the stock game commands used by this add-on.
// All returns use local variable zero. There are no writes to mission script space.
struct Command {
    unsigned char bytes[48]{};
    int used=0;
    bool valid=true;
    template<class T> void emit(T value) {
        if(used+int(sizeof(T))>int(sizeof(bytes))) { valid=false; return; }
        std::memcpy(bytes+used,&value,sizeof(T));
        used+=sizeof(T);
    }
    explicit Command(std::uint16_t opcode) { emit(opcode); }
    Command& integer(int n) { emit<std::uint8_t>(1); emit<std::int32_t>(n); return *this; }
    Command& number(float n) {
        emit<std::uint8_t>(6);
        if(!std::isfinite(n)) { valid=false; return *this; }
#ifdef WZ_III
        if(n< -2048.f || n>=2048.f) { valid=false; return *this; }
        emit<std::int16_t>(std::int16_t(n*16.f));
#else
        emit(n);
#endif
        return *this;
    }
    Command& point(Vec p) { number(p.x); number(p.y); return number(p.z); }
    Command& output() { emit<std::uint8_t>(3); emit<std::uint16_t>(0); return *this; }
};
struct DrivePath {
    Vec start{}, forward{}, destination{};
    int crew=0;
    float heading=0;
};
// Build an approach from two road nodes. Reject long jumps, sharp grades,
// blocked lanes and spawns next to or on top of the player.
template<class World>
bool approach(World& w, const Fight& b, Vec player,int attempt,DrivePath& path) {
    Vec mid{}, approachNode{};
    if(!w.node(b.center,mid) || !valid(mid) || square(mid-b.center)>15*15) return false;
    Vec dir=across(b.axis);
    if(attempt%2) dir=dir*(-1.f);
    if(attempt%6>=4) dir=unit(dir+b.axis*(attempt%2?1.f:-1.f));
    if(!w.node(mid-dir*(15.f+float(attempt/2)*2.5f),approachNode) || !valid(approachNode)) return false;
    Vec delta=mid-approachNode;
    if(dot(delta,delta)<7.f*7.f || dot(delta,delta)>45.f*45.f || std::fabs(delta.z)>4.2f) return false;
    Vec f=unit(delta),right=across(f);
    if(std::fabs(dot(right,b.axis))<.47f) return false;
    // Two nodes near each other are not yet one street: follow the lane itself.
    Lane lane{};
    if(!w.lane(approachNode,f,lane) || dot(lane.dir,f)<.94f) return false;
    Vec start=mid-f*(17.f+float(attempt%5)*4.f)+right*1.45f;
    start.z=mid.z+.8f;
    if(!w.stand(start) || !valid(start) || square(start-player)<11*11 ||
       square(start-player)>64*64 || std::fabs(start.z-b.center.z)>3.3f) return false;
    for(int x:{-1,1}) for(int y:{-1,1}) {
        Vec p=start+right*(x*.73f)+f*(y*1.82f);
        if(!w.stand(p) || !valid(p) || std::fabs(p.z-start.z)>.5f) return false;
    }
    if(!w.concealed(start,3.1f)) return false;
    Vec end=mid+f*24.f+right*1.45f;
    end.z=mid.z+.8f;
    if(!w.lane(start,start+f*7.f) || !w.visible(start,mid+Vec{0,0,1.f}) ||
       !w.visible(mid+Vec{0,0,1.f},end)) return false;
    float heading=std::atan2(-f.x,f.y)*57.29577951f;
    if(heading<0.f) heading+=360.f;
    path={start-Vec{0,0,.96f},f,end,dot(right,b.axis)>0?0:1,heading};
    return true;
}
struct Burst {
    int shots=0;
    Time next=0;
    template<class World>
    int opponent(World& w,const Fight& b,int crew,Vec origin,Vec right) const {
        int pick=-1;
        float best=1e8f;
        for(int i=0;i<b.total();++i) {
            auto& a=b.actors[i];
            if(b.team(i)==crew || a.retreat || !a.id.ptr || !w.live(a)) continue;
            Vec pos=w.position(a)+Vec{0,0,.22f};
            Vec d=pos-origin;
            float cost=square(d);
            if(cost<4.f || cost>22.f*22.f || cost>=best || dot(d,right)<.40f*std::sqrt(cost) ||
                !w.lane(origin,pos)) continue;
            best=cost;
            pick=i;
        }
        return pick;
    }
    bool ready(Time now,Vec velocity,Vec forward) const {
        return shots<9 && due(now,next) && dot(velocity,forward)>.028f;
    }
    void fired(Time now) { ++shots; next=now+(shots%3==0?510:120); }
};
} // namespace wz
