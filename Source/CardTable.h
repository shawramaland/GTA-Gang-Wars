#pragma once
#include "Encounter.h"

namespace wz {
// Measured on the game's own SEAT_idle animation: the hips are 42 cm behind the
// point where a man stands, thighs 46 cm above the floor, back 20 cm behind
// the hips. A seat goes there, not under the point itself.
constexpr float hipsBack=.42f, seatTop=.462f;
constexpr float seatAt=.66f;      // card and dinner tables, from the middle
constexpr float crateAt=.78f;     // the crates beside the boombox
// Small, world-space, untextured mesh. The table and its stools have no collision
// or game objects to save. All geometry belongs to a single social group.
struct CardTable {
    Vec center{},axis{}; // ground contact and direction towards the first seat
    Time started=0,seed=0;
    bool present=false,absolute=false;
    struct Vertex { Vec point,normal; std::uint32_t color; float u,v; };
    static_assert(sizeof(Vertex)==36);
    static constexpr unsigned maxQuads=1480;
    Vertex vertices[maxQuads*4]{};
    std::uint16_t indices[maxQuads*6]{};
    int count=0;
    Vec eye{};                    // smoke turns towards the camera
    Vec world(Vec p) const { if(absolute) return p; return center+axis*p.x+across(axis)*p.y+Vec{0,0,p.z}; }
    void quad(Vec a,Vec b,Vec c,Vec d,unsigned rgb) {
        if(count>=int(maxQuads)) return;
        unsigned i=4*count;
        Vec points[4]={a,b,c,d};
        for(unsigned k=0;k<4;k++) vertices[i+k]={world(points[k]),{0,0,1},0xff000000u|rgb,0,0};
        int offset=count++*6;
        for(int k:{0,1,2,0,2,3}) indices[offset++]=std::uint16_t(i+k);
    }
    // A soft round puff: solid in the middle, nothing at the rim.
    void puff(Vec c,float r,unsigned rgb,float alpha) {
        const Vec look=eye-c;
        Vec side=across(unit(look));
        if(square(side)<.5f) side={1,0,0};
        const Vec up{0,0,1};
        const std::uint32_t core=(std::uint32_t(std::clamp(alpha,0.f,1.f)*255.f)<<24)|rgb;
        Vec last=c+side*r;
        for(int k=1;k<=8;k++) {
            const float q=k*.78539816f;
            const Vec next=c+side*(r*std::cos(q))+up*(r*std::sin(q));
            if(count>=int(maxQuads)) return;
            const int v=count*4;
            quad(c,last,next,next,rgb);
            vertices[v].color=core;
            for(int j=1;j<4;j++) vertices[v+j].color=rgb;
            last=next;
        }
    }
    void panel(float x,float y,float z,float a,float b,unsigned rgb) {
        quad({x-a,y-b,z},{x+a,y-b,z},{x+a,y+b,z},{x-a,y+b,z},rgb);
    }
    void box(float x,float y,float z,float a,float b,float h,unsigned rgb) {
        Vec v[4]={{x-a,y-b,z},{x+a,y-b,z},{x+a,y+b,z},{x-a,y+b,z}};
        Vec up{0,0,h};
        for(int i=0;i<4;i++) {
            Vec p=v[i],q=v[(i+1)%4];
            quad(p,q,q+up,p+up,(i&1)?(rgb&0xfefefe)>>1:rgb);
        }
        panel(x,y,z,a,b,0x34241c);
        panel(x,y,z+h,a,b,rgb);
    }
    void furniture() {
        box(0,0,.695f,.54f,.64f,.07f,0x925731);
        panel(0,0,.763f,.49f,.59f,0x126052);
        for(int s:{-1,1}) {
            for(int t:{-1,1}) {
                box(s*.42f,t*.52f,0,.033f,.033f,.70f,0x613823);
                box(s*(seatAt+hipsBack),t*.155f,0,.13f,.027f,.385f,0x633d30);
            }
            box(s*(seatAt+hipsBack),0,.385f,.205f,.215f,.047f,0x945130);
            box(s*(seatAt+hipsBack),0,.432f,.198f,.205f,seatTop-.432f,0x623328);
        }
    }
    // Two hole cards each and a shared flop, turn and river. Deal from a
    // shuffled 52-card deck once per hand, with a brief slide across the felt.
    void build(Time now) {
        count=0;
        const Time elapsed=now-started;
        int phase=elapsed%23200u;
        Random r{(seed+0x9e3779b9u*(elapsed/23200u+1))|1u};
        furniture();
        box(-.23f,.445f,.764f,.056f,.038f,.024f,0xeedbbd);
        panel(-.23f,.445f,.790f,.051f,.034f,0x902f39);
        if(phase>21900) return;
        int deck[52];
        for(int i=0;i<52;i++) deck[i]=i;
        for(int i=0;i<9;++i) {
            int t=phase-(i<4?i*450:i<7?4900+(i-4)*380:i==7?10400:15100);
            if(t<0) break;
            std::swap(deck[i],deck[i+r.roll(52-i)]);
            float slide=std::min(1.f,t/340.f);
            float x=i<4?(i%2?-.347f:.347f):.0f;
            float y=i<4?(i<2?-.05f:.05f):.098f*(i-6);
            x=-.23f+(x+.23f)*slide;
            y=.445f+(y-.445f)*slide;
            float z=.766f+.027f*(1.f-slide);
            panel(x,y,z,.056f,.039f,0xfff0d5);
            if(i<4 && phase<18200) {
                panel(x,y,z+.0014f,.051f,.034f,0x9f343d);
                panel(x,y,z+.0026f,.024f,.017f,0xf4d49e);
                panel(x,y,z+.0034f,.019f,.012f,0x9f343d);
            } else {
                unsigned ink=deck[i]%4<2?0xb7282c:0x181b22;
                int rank=1+deck[i]/4;
                for(int k=0;k<rank;k++) {
                    float u=x+(k%5-2)*.018f,v=y+(k/5-1)*.019f;
                    quad({u-.007f,v,z+.002f},{u,v+.006f,z+.002f},
                         {u+.007f,v,z+.002f},{u,v-.006f,z+.002f},ink);
                }
            }
        }
        // Stacks shift toward the middle as the hand progresses.
        for(int s:{-1,1}) for(int i=0;i<3;++i) {
            float x=(phase>3000+6000*i?.12f:.34f)*s,y=-.455f+.056f*i;
            box(x,y,.765f,.023f,.023f,.012f*(i+1),i==1?0xe2bd77:s>0?0xb23d34:0x276bb1);
        }
    }
};
} // namespace wz
