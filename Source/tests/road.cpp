// The road data of both games, rebuilt in memory exactly as the game keeps it.
#include "../Road.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace wz;
std::vector<unsigned char> mem(0x60000);
template<class T> void put(int at,T v) { std::memcpy(&mem[std::size_t(at)],&v,sizeof(T)); }
void node(int id,Vec p,int first,int count) {
    const int o=id*roadData.stride;
#ifdef WZ_III
    put(o,p.x); put(o+4,p.y); put(o+8,p.z);
#else
    put(o+4,short(p.x*8)); put(o+6,short(p.y*8)); put(o+8,short(p.z*8));
    count|=0x50;                                   // other flags share this byte
#endif
    put(o+roadData.first,short(first)); put(o+roadData.links,(unsigned char)count);
}
void link(int slot,int next,int id,int to,int left,int right) {
#ifdef WZ_III
    const int l=roadData.lanes+id*roadData.laneStride;
    put(l+0x12,(unsigned char)left); put(l+0x13,(unsigned char)right);
#else
    next|=0x4000;
    const int l=roadData.lanes+id*roadData.laneStride;
    put(l+8,(unsigned char)(left|right<<3|0xC0));
#endif
    put(roadData.connections+2*slot,(unsigned short)next);
    put(roadData.shared+2*slot,short(id));
    put(l+roadData.to,short(to));
}
bool is(Vec a,float x,float y) { return std::fabs(a.x-x)<.01f && std::fabs(a.y-y)<.01f; }
int main() {
    // 10 in the middle: 11 north (one lane each way), 12 east (one way, coming
    // from there), 13 south (one way out, two lanes), 14 steep.
    node(10,{100,200,10},40,4); node(11,{100,240,10},60,1); node(12,{140,200,10},61,1);
    node(13,{100,160,11},62,1); node(14,{80,200,30},63,1);
    link(40,11,7,11,1,1); link(41,12,8,10,2,0); link(42,13,9,13,2,0); link(43,14,6,14,1,1);
    link(61,10,8,10,2,0);
    Lane l{};
    assert(pickLane(mem.data(),10,{0,1,0},l) && is(l.dir,0,1) && l.side==2.5f && is(l.at,100,200));
    // East is against the traffic: never that way, whatever was asked.
    assert(pickLane(mem.data(),10,{1,-.1f,0},l) && is(l.dir,0,-1) && l.side==2.5f);
    assert(pickLane(mem.data(),10,{1,.1f,0},l) && is(l.dir,0,1));
    assert(pickLane(mem.data(),12,{1,0,0},l) && is(l.dir,-1,0));
    assert(pickLane(mem.data(),10,{-1,-.01f,0},l) && std::fabs(l.dir.x)<.01f);
    assert(!pickLane(mem.data(),-1,{0,1,0},l) && !pickLane(mem.data(),999,{0,1,0},l) && !pickLane(nullptr,10,{0,1,0},l));
    std::puts("OK: lanes follow the street and its traffic, no wrong way, bad data refused");
}
