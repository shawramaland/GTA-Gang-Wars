// The borders, the people who come and go with them, and the coloured map.
#include "../District.h"
#ifndef WZ_III
#include "../Turfmap.h"
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace wz;
int main(int argc,char** argv) {
    (void)argc; (void)argv;
#ifndef WZ_III
    auto at=[](float x,float y) { return std::string(areaNames[areaAt({x,y,10})]); };
    // Known addresses of the story.
    assert(at(-945.9f,110.3f)=="Little Haiti" && at(-1015,200)=="Little Haiti");       // his war, the cab firm
    assert(at(-1170,-606)=="Little Havana" && at(-878,-575)=="Little Havana");          // café, ice cream
    assert(at(-597,653)=="Downtown" && at(-378,-551)=="Starfish Island" && at(-60,1000)=="Prawn Island");
    assert(at(490,-80)=="Vice Point" && at(230,-1270)=="Ocean Beach" && at(-1400,-900)=="Escobar Airport");
    // A gang that lost its block is not met there again, by no way in.
    Random rng{}; rng.state=77;
    const Vec haiti{-962,147,9};
    int before=0,after=0,mine=0;
    for(int i=0;i<4000;++i) before+=neighborhood(haiti,rng,false,true).pedType==8;
    assert(before>3200 && landmarkCrew(landmarks[1],true).pedType==8);
    assert(holdings.take(3,13,true));
    for(int i=0;i<4000;++i) { const int t=neighborhood(haiti,rng,false,true).pedType; after+=t==8; mine+=t==13; }
    for(int i=0;i<4000;++i) { const int t=passerby(haiti,rng,14,true).pedType; after+=t==8; mine+=t==13; }
    assert(after==0 && mine==8000 && landmarkCrew(landmarks[1],true).pedType==13);
    assert(landmarkCrew(landmarks[0],true).pedType==7 && landmarkCrew(landmarks[2],true).pedType==12);
    // No gang on the beach side, whatever is asked, and nobody can take it.
    for(const Vec p:{Vec{490,-160,10},Vec{250,-1000,10},Vec{150,-600,10},Vec{400,900,10},Vec{0,200,10},Vec{-1400,-900,14},Vec{-1359,-330,10}}) {
        for(int i=0;i<500;++i) assert(!neighborhood(p,rng,false,true).pedType && !passerby(p,rng,14,true).pedType);
        const int a=areaAt(p); assert(calm(a) && !holdings.take(a,13,true) && !holdings.settle(a,9,true) && !holdings.settle(a,9,true) && !holdings.owner[a]);
    }
    for(int a:{0,1,2,3,4,5}) assert(!calm(a) && holdings.crew(a,true).pedType);
    {
        std::uint16_t q[0x22]{}; q[0x40/2]=10; q[0x2A/2]=50;                       // the mall: Sharks, guards, Tommy's own
        const int s2[9]={0,0,50,0,50,7,30,0,3}; int c1=10,c2=50;
        for(int i=0;i<9;++i) { c1+=s2[i]; c2+=s2[i]; q[0x2E/2+i]=std::uint16_t(c1); q[0x18/2+i]=std::uint16_t(c2); }
        clearGangs(q);
        assert(q[0x2E/2+3]==10 && q[0x2E/2+4]==60 && q[0x2E/2+5]==60 && q[0x2E/2+6]==90 && q[0x2E/2+8]==93 && q[0x18/2+8]==133 && q[0x40/2]==10 && q[0x2A/2]==50);
    }
    // Cars: shares move, the sum stays, a gang without a car leaves the road.
    std::uint16_t z[0x22]{};
    z[0x2A/2]=20;
    const int share[9]={0,80,0,0,5,0,0,0,7}; int sum=20;
    for(int i=0;i<9;++i) { sum+=share[i]; z[0x18/2+i]=std::uint16_t(sum); }
    std::uint16_t y[0x22]; std::memcpy(y,z,sizeof(z));
    handOverCars(z,6,true);
    assert(z[0x18/2+1]==20 && z[0x18/2+5]==25 && z[0x18/2+6]==105 && z[0x18/2+8]==sum && z[0x2A/2]==20);
    handOverCars(y,6,false);
    assert(y[0x18/2+6]==25 && y[0x18/2+8]==32);
    // A property he has bought is his, the district around it is not.
    const Vec shop=venues[Factory].front,cafe{-1170,-606,11},films=venues[2+1].front;
    assert(turf(shop,true).pedType==7 && blockAt(shop)<0);             // not bought: the Cubans have it
    blocksHeld=(1u<<blockCount)-1;
    for(const auto& b:blocks) assert(blockAt(venues[b.site].front)==int(&b-blocks));
    for(const auto& l:landmarks) assert(blockAt(l.p)<0);
    assert(turf(shop,true).pedType==13 && turf(films,true).pedType==13 && turf(cafe,true).pedType==7 && turf({491,-161,10},true).pedType==0 && turf({491,-78,10},true).pedType==13);
    for(int i=0;i<4000;++i) assert(neighborhood(shop,rng,false,true).pedType==13);
    assert(holdings.crew(areaAt(shop),true).pedType==7);               // and a war there is still about Little Havana
    assert(holdings.take(4,8,true) && turf(shop,true).pedType==13 && holdings.take(4,7,true));
    // Land: every piece lies in its own block, none overlap, names stand on land.
    double sq[areaCount]{};
    for(int i=0;i<landCount;++i) {
        const Land& l=land[i];
        assert(l.x0<l.x1 && l.y0<l.y1 && l.area<areaCount);
        assert(areaAt({(l.x0+l.x1)*.5f,(l.y0+l.y1)*.5f,0})==l.area && blockAt({(l.x0+l.x1)*.5f,(l.y0+l.y1)*.5f,0})==l.block);
        sq[l.area]+=double(l.x1-l.x0)*(l.y1-l.y0);
        for(int k=i+1;k<landCount;++k) assert(land[k].x1<=l.x0 || land[k].x0>=l.x1 || land[k].y1<=l.y0 || land[k].y0>=l.y1);
    }
    for(int i=0;i<areaCount;++i) {
        assert(sq[i]>20000); bool on=false;
        for(const Land& l:land) on|=l.area==i && labels[i].x>=l.x0 && labels[i].x<=l.x1 && labels[i].y>=l.y0 && labels[i].y<=l.y1;
        assert(on);
    }
    // Radar: nothing leaves the circle, and what is inside has the right colour.
    int pieces=0,most=0; long wrong=0,checked=0;
    for(int k=0;k<1500;++k) {
        Lens l{};
        l.origin={-1700.f+float(rng.roll(3000)),-1700.f+float(rng.roll(3200))};
        l.range=120.f+float(rng.roll(230));
        const float a=float(rng.roll(6283))*.001f; l.s=std::sin(a); l.c=std::cos(a);
        l.cx=230; l.cy=850; l.rx=140; l.ry=150;
        assert(l.sane(1920,1080));
        std::vector<std::vector<Flat>> all; std::vector<int> who;
        const int n=paintTurf(l,[&](int area,const Flat* p,int c) {
            assert(c>=3 && c<=4+rim);
            for(int i=0;i<c;++i) { const float x=(p[i].x-l.cx)/l.rx,yy=(p[i].y-l.cy)/l.ry; assert(x*x+yy*yy<1.0f); }
            all.emplace_back(p,p+c); who.push_back(area);
        });
        pieces+=n; most=std::max(most,n);
        for(int t=0;t<40;++t) {
            const float r=.9f*std::sqrt(float(rng.roll(1000))*.001f),b=float(rng.roll(6283))*.001f;
            const Flat s=l.screen({r*std::cos(b),r*std::sin(b)});
            // back to the world
            const float X=(s.x-l.cx)/l.rx,Y=(l.cy-s.y)/l.ry,wx=l.origin.x+(l.c*X-l.s*Y)*l.range,wy=l.origin.y+(l.s*X+l.c*Y)*l.range;
            int want=-1; bool edge=false;
            for(const Land& q:land) { if(wx>q.x0 && wx<q.x1 && wy>q.y0 && wy<q.y1) want=q.block>=0?areaCount:q.area;
                for(float e:{wx-q.x0,wx-q.x1,wy-q.y0,wy-q.y1}) edge|=std::fabs(e)<.6f; }
            if(edge) continue;
            int got=-1,hits=0;
            for(std::size_t i=0;i<all.size();++i) {
                bool in=true; const auto& p=all[i]; float turn=0;
                for(std::size_t j=0;j<p.size() && in;++j) {
                    const Flat u=p[j],v=p[(j+1)%p.size()];
                    const float c=(v.x-u.x)*(s.y-u.y)-(v.y-u.y)*(s.x-u.x);
                    if(std::fabs(c)>.02f) { if(turn==0) turn=c; in=turn*c>0; }
                }
                if(in) { got=who[i]; ++hits; }
            }
            ++checked; wrong+=got!=want || hits>1;
        }
    }
    assert(wrong*500<=checked);
    // The menu map is one plain rectangle and shows everything.
    Lens m{}; m.range=1190; m.round=false; m.cx=960; m.cy=540; m.rx=700; m.ry=700;
    assert(m.sane(1920,1080));
    const int whole=paintTurf(m,[&](int,const Flat*,int c) { assert(c==4); });
    assert(whole==landCount);
    Lens bad=m; bad.rx=NAN; assert(!bad.sane(1920,1080)); bad=m; bad.range=0; assert(!bad.sane(1920,1080));
    if(argc>1) {       // for the preview picture
        holdings=Holdings{};
        for(int i=0;i<areaCount;++i) { const Ink k=gangInk(holdings.crew(i,true).pedType); if(!calm(i)) std::printf("I %d %d %d %d\n",i,k.r,k.g,k.b); }
        std::printf("I %d 255 60 165\n",areaCount);
        Lens l{}; l.origin={470,-110}; l.range=180; const float a=.6f; l.s=std::sin(a); l.c=std::cos(a); l.cx=200; l.cy=200; l.rx=l.ry=160;
        paintTurf(l,[&](int area,const Flat* p,int c) { std::printf("R %d",area); for(int i=0;i<c;++i) std::printf(" %f %f",p[i].x,p[i].y); std::printf("\n"); });
        for(const Land& q:land) std::printf("L %d %d %d %d %d\n",q.block>=0?areaCount:q.area,q.x0,q.y0,q.x1,q.y1);
        for(int i=0;i<areaCount;++i) std::printf("T %f %f %s\n",labels[i].x,labels[i].y,areaNames[i]);
        return 0;
    }
    std::printf("OK: %d pieces of land in %d blocks, at most %d on the radar, %ld of %ld spots off, beaten gang met 0 of 8000 times\n",landCount,areaCount,most,wrong,checked);
#else
    Random rng{}; rng.state=77;
    const Vec p=landmarks[1].p; const int a=areaAt(p);
    assert(holdings.take(a,nativeCrew(a,false).pedType==8?9:8,false));
    for(int i=0;i<2000;++i) assert(neighborhood(p,rng,false).pedType==holdings.owner[a]);
    assert(landmarkCrew(landmarks[1],false).pedType==holdings.owner[a]);
    std::printf("OK: a beaten gang does not come back to its block\n");
#endif
}
