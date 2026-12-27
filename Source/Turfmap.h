#pragma once
// v0.20. Who holds which block, painted on the radar and on the map in the
// pause menu. Only the arithmetic is here, so it can be tested on its own.
#include "District.h"
#include "Land.h"
namespace wz {
struct Ink { unsigned char r,g,b; };
inline Ink gangInk(int type) {
    switch(type) {
        case 13: return {255,60,165};    // Tommy, Vice City pink
        case 8:  return {130,60,225};    // Haitians
        case 7:  return {0,200,230};     // Cubans
        case 10: return {255,215,0};     // Diaz
        case 9:  return {110,225,40};    // Sharks
        case 12: return {255,130,0};     // Bikers
        case 11: return {230,45,35};     // Forelli
        default: return {160,160,160};
    }
}
struct Flat { float x,y; };
constexpr Flat labels[areaCount]={{-420,-560},{-30,1000},{-600,1010},{-950,120},{-1000,-600},{-950,-1250},
    {430,600},{190,-650},{110,-1300},{30,250},{-1530,-700}};
// How the game puts the world on the screen: turned and scaled into a circle of
// radius one, then stretched to where the radar or the map is drawn.
struct Lens {
    Flat origin{}; float range=1,s=0,c=1;       // the game's own numbers
    float cx=0,cy=0,rx=1,ry=1;                  // the circle on the screen
    bool round=true;                            // the radar; the menu map is not cut
    Flat turn(float x,float y) const {
        const float dx=(x-origin.x)/range,dy=(y-origin.y)/range;
        return {c*dx+s*dy,c*dy-s*dx};
    }
    Flat screen(Flat p) const { return {cx+p.x*rx,cy-p.y*ry}; }
    bool sane(float w,float h) const {
        for(float v:{origin.x,origin.y,range,s,c,cx,cy,rx,ry}) if(!std::isfinite(v)) return false;
        if(range<20.f || range>6000.f || std::fabs(s*s+c*c-1.f)>.05f || rx<4.f || ry<4.f) return false;
        if(!round) return rx<w*20.f && ry<h*20.f;
        return cx>0 && cx<w && cy>0 && cy<h && rx<w*.35f && ry<h*.35f;
    }
};
constexpr int rim=24;
// Cuts a piece of land to the round edge of the radar. Returns the corners.
inline int cut(const Flat* in,int n,Flat* out) {
    static Flat ring[rim]{};
    static bool made=false;
    if(!made) {
        made=true;
        for(int i=0;i<rim;++i) { const float a=6.2831853f*(float(i)+.5f)/float(rim); ring[i]={std::cos(a),std::sin(a)}; }
    }
    const float reach=std::cos(3.14159265f/float(rim))*.985f;       // stays inside the frame
    Flat a[4+rim+2],b[4+rim+2];
    for(int i=0;i<n;++i) a[i]=in[i];
    for(int k=0;k<rim && n>2;++k) {
        int m=0;
        for(int i=0;i<n;++i) {
            const Flat p=a[i],q=a[(i+1)%n];
            const float dp=p.x*ring[k].x+p.y*ring[k].y-reach,dq=q.x*ring[k].x+q.y*ring[k].y-reach;
            if(dp<=0) b[m++]=p;
            if((dp<0 && dq>0) || (dp>0 && dq<0)) { const float t=dp/(dp-dq); b[m++]={p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t}; }
        }
        n=m;
        for(int i=0;i<n;++i) a[i]=b[i];
    }
    if(n<3) return 0;
    for(int i=0;i<n;++i) out[i]=a[i];
    return n;
}
// `areaCount` stands for a block of his own inside a district.
// Every visible piece of land, as a fan of up to `room` corners on the screen.
template<class Paint>
int paintTurf(const Lens& lens,Paint paint) {
    int drawn=0;
    for(const Land& l:land) {
        if(lens.round) {
            const float r=lens.range*1.05f;
            const float dx=std::max({float(l.x0)-lens.origin.x,lens.origin.x-float(l.x1),0.f}),
                        dy=std::max({float(l.y0)-lens.origin.y,lens.origin.y-float(l.y1),0.f});
            if(dx*dx+dy*dy>r*r) continue;
        }
        Flat q[4]={lens.turn(l.x0,l.y0),lens.turn(l.x1,l.y0),lens.turn(l.x1,l.y1),lens.turn(l.x0,l.y1)},cutOff[4+rim+2];
        int n=4; const Flat* at=q;
        if(lens.round) {
            bool inside=true;
            for(const Flat& p:q) inside&=p.x*p.x+p.y*p.y<.93f;
            if(!inside) { n=cut(q,4,cutOff); at=cutOff; }
        }
        if(n<3) continue;
        Flat s[4+rim+2];
        for(int i=0;i<n;++i) s[i]=lens.screen(at[i]);
        paint(l.block>=0 && (blocksHeld>>l.block&1u)?areaCount:int(l.area),s,n);
        ++drawn;
    }
    return drawn;
}
} // namespace wz
