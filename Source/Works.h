#pragma once
#include "Leisure.h"
// v0.12. The working day at the Vercetti businesses: who does what, how the
// body moves while he does it, and what is lying around. No game memory here.
namespace wz {
enum class Role { Engine, Wash, Carry, Count, Run, Clip, Bouncer, Film, Smoke, Drink, Coffee, Roam };
enum class Goods { None, Box, Bundle, Crate, Tyre, Bag, Case, Can, Sack, Beer, Telly, Brick };
enum class Act { None, Repair, Polish, Haul, Lift, Count, Write, Guard, Film, Brow, Give, Serve };

// Palm targets are measured from that hand's own shoulder:
// x towards the outside of the body, y forward, z up.
struct Limbs {
    float bend=0;                 // whole upper body, radians forward
    Vec right{},left{};
    bool useRight=false,useLeft=false;
    float nod=0;                  // he looks at what he is doing
    // Which way the hands are turned, in the same directions. along is wrist to
    // knuckles, palm is where the palm looks. Zero keeps the forearm's.
    Vec alongR{},palmR{},alongL{},palmL{};
    float openR=0,openL=0;        // fingers, 0 is the closed fist of the model
};
// The clipboard: a board in front of the chest, lines filling up from the top,
// and a pen whose tip is where the line ends.
struct Pad {
    static constexpr int lines=6;
    static constexpr Time line=2350,back=420,rest=2600;
    Vec centre{},side{},up{},normal{},nib{},pen{};
    float done=0;                 // lines written so far
    float lift=0;                 // pen off the paper
    float glance=0;               // he looks up from the page
    static constexpr float left=-.074f,wide=.146f,top=.074f,gap=.030f;
    static float width(int row,unsigned seed) { return wide*(1.f-.13f*float((seed+unsigned(row)*7u)%4u)); }
    void at(Time age,unsigned seed) {
        const Time page=lines*(line+back)+rest;
        const Time t=(age+seed*613u)%page;
        const int row=int(t/(line+back));
        if(row>=lines) {
            const float r=float(t-lines*(line+back))/float(rest);
            done=float(lines);
            glance=ease(r*5.f)*ease((1.f-r)*5.f);
            lift=.030f*ease(r*6.f)*ease((1.f-r)*6.f);
            place(left+wide*(1.f-ease(r))*.8f,top-gap*float(lines-1)*(1.f-ease(r)),0);
            return;
        }
        const Time in=t-Time(row)*(line+back);
        const float s=std::min(1.f,float(in)/float(line));
        glance=lift=0;
        if(in>line) {            // back to the start of the next line
            const float r=ease(float(in-line)/float(back));
            lift=.014f*std::sin(3.14159f*r);
            const float next=row+1<lines?r:0;
            place(left+width(row,seed)*(1.f-next),top-gap*(float(row)+next),0);
            done=float(row+1);
            return;
        }
        done=float(row)+s;
        const float w=float(in)*.001f;
        place(left+width(row,seed)*s+.0035f*std::sin(19.f*w),top-gap*float(row)+.0045f*std::sin(23.f*w),0);
    }
    void place(float x,float y,float) { nx=x; ny=y; }
    float nx=0,ny=0;
    void settle(Vec c,Vec right,Vec forward) {
        centre=c; side=right;
        up=normal3(forward*.80f+Vec{0,0,.60f});
        normal=normal3(cross3(side,up));
        nib=centre+side*nx+up*ny+normal*(.006f+lift);
        pen=normal3(normal*.74f+side*.46f-up*.42f);
    }
};
constexpr Time liftTime=1500;
constexpr float halfWidth(Goods g) {
    return g==Goods::Bundle?.19f:g==Goods::Crate?.23f:g==Goods::Case?.24f:g==Goods::Bag?.16f:g==Goods::Tyre?.31f:g==Goods::Can?.15f:g==Goods::Sack?.23f:g==Goods::Telly?.25f:.21f;
}
inline Limbs laborPose(Act act,Time age,unsigned seed) {
    Limbs b;
    const float t=float(age%600000u)*.001f+float(seed%53)*.37f;
    const auto both=[&](Vec v) { b.right=b.left=v; b.useRight=b.useLeft=true; };
    switch(act) {
        case Act::Repair:
            b.bend=.60f+.045f*std::sin(.9f*t);
            both({-.04f,.40f,-.31f+.015f*std::sin(1.7f*t)});
            b.right={-.06f+.08f*std::sin(2.3f*t),.43f+.03f*std::sin(3.1f*t),-.27f+.05f*std::sin(5.3f*t)};
            break;
        case Act::Polish:
            b.bend=.20f+.06f*std::sin(.8f*t);
            both({.02f,.30f,-.31f});
            b.nod=.12f;
            // Flat hand on the panel, the sponge under it.
            b.alongR={-.25f,.35f,.90f}; b.palmR={0,1,-.1f}; b.openR=1.15f;
            b.right={.02f+.14f*std::cos(4.2f*t),.42f,-.14f+.11f*std::sin(4.2f*t)+.08f*std::sin(.6f*t)};
            break;
        case Act::Haul:
            b.bend=-.05f;
            both({-.02f,.34f,-.33f+.008f*std::sin(9.f*t)});
            break;
        case Act::Lift: {
            const float s=std::sin(3.14159f*std::clamp(float(age)/float(liftTime),0.f,1.f));
            b.bend=.98f*s-.05f*(1.f-s);
            both({-.02f,.30f+.05f*s,-.34f-.12f*s});
            break;
        }
        case Act::Count:
            b.bend=.17f+.02f*std::sin(.7f*t);
            both({-.07f,.34f,-.37f});
            b.right={-.10f+.08f*std::sin(3.4f*t),.36f,-.33f+.045f*std::fabs(std::cos(3.4f*t))};
            b.nod=.34f;
            b.alongR={-.35f,.85f,-.30f}; b.palmR={-.55f,0,-.85f}; b.openR=.75f;
            b.alongL={-.45f,.80f,-.10f}; b.palmL={-.35f,0,.95f}; b.openL=.75f;
            break;
        case Act::Write:
            // Hands come from the clipboard itself, see Rig::work.
            b.bend=.05f; b.nod=.36f;
            both({-.12f,.30f,-.22f});
            break;
        case Act::Guard:
            // Where the hands meet depends on his stomach, see Rig::work.
            both({-.16f,.30f,-.33f});
            break;
        case Act::Film:
            b.bend=.05f;
            both({-.10f,.35f,.0f});
            break;
        case Act::Brow:
            b.useRight=true;
            b.right={-.13f+.07f*std::sin(5.f*t),.17f,.25f};
            break;
        case Act::Give:
            b.useRight=true;
            b.right={-.04f,.44f,-.16f};
            break;
        case Act::None: case Act::Serve: break;
    }
    return b;
}
// Two bones, fixed lengths. The hand stops where the arm ends.
inline bool limb(Vec shoulder,Vec elbow,Vec wrist,Vec target,Vec hint,Vec& bent,Vec& grip) {
    const float a=std::sqrt(square(elbow-shoulder)),b=std::sqrt(square(wrist-elbow));
    if(!(a>.10f && a<.50f && b>.10f && b<.50f)) return false;
    const Vec delta=target-shoulder;
    if(square(delta)<.0004f) return false;
    const Vec reach=normal3(delta);
    const float length=std::clamp(std::sqrt(square(delta)),std::fabs(a-b)+.018f,a+b-.012f);
    Vec pole=hint-reach*dot3(hint,reach);
    if(square(pole)<.0004f) return false;
    pole=normal3(pole);
    const float x=(a*a-b*b+length*length)/(2.f*length);
    bent=shoulder+reach*x+pole*std::sqrt(std::max(0.f,a*a-x*x));
    grip=shoulder+reach*length;
    return valid(bent) && valid(grip);
}
// One worker as the renderer sees him. The street code writes the order, the
// renderer fills in where the hands ended up.
struct Labor {
    Actor actor{};
    void* clump=nullptr;
    Act act=Act::None;
    Activity serve=Activity::Talk;
    Goods load=Goods::None;
    Time since=0,ended=0;
    unsigned seed=0;
    int area=0,side=0;
    bool rendered=false;
    Vec right{},left{},facing{},across_{};
    Palm palms[2]{};
    Build build{};
    Pad pad{};
    Serving cup{};
    void order(Act next,Time now) {
        if(next==act && !ended) return;
        if(next==Act::None) { if(act!=Act::None && !ended) ended=now?now:1; return; }
        act=next; since=now; ended=0;
    }
    // Ease in and out, so nobody snaps into a pose.
    float weight(Time now) const {
        if(act==Act::None) return 0;
        const float in=ease(float(now-since)/420.f);
        return ended?in*(1.f-ease(float(now-ended)/380.f)):act==Act::Lift || act==Act::Haul?std::max(in,.7f):in;
    }
};
inline Labor labor[14]{};

// ---- geometry -------------------------------------------------------------
struct Solid {
    CardTable& m;
    Vec o,r,f;                    // origin, right, forward. Up is world up.
    Vec at(float x,float y,float z) const { return o+r*x+f*y+Vec{0,0,z}; }
    void box(float x,float y,float z,float a,float b,float h,unsigned rgb) {
        const unsigned dark=(rgb&0xfefefe)>>1,mid=dark+((rgb&0xfcfcfc)>>2);
        const Vec p[4]={at(x-a,y-b,z),at(x+a,y-b,z),at(x+a,y+b,z),at(x-a,y+b,z)};
        const Vec up{0,0,h};
        for(int i=0;i<4;i++) m.quad(p[i],p[(i+1)%4],p[(i+1)%4]+up,p[i]+up,(i&1)?mid:rgb);
        m.quad(p[0]+up,p[1]+up,p[2]+up,p[3]+up,rgb);
        m.quad(p[3],p[2],p[1],p[0],dark);
    }
    void tube(float x,float y,float z,float h,float a,float b,unsigned rgb,int n=10) {
        Vec u=at(x+a,y,z),v=at(x+b,y,z+h);
        for(int k=1;k<=n;k++) {
            const float q=6.2831853f*float(k)/float(n);
            const Vec p=at(x+a*std::cos(q),y+a*std::sin(q),z),w=at(x+b*std::cos(q),y+b*std::sin(q),z+h);
            m.quad(u,p,w,v,k*2>n && k*3<n*2+2?(rgb&0xfefefe)>>1:rgb);
            u=p; v=w;
        }
    }
    // Lying flat, or standing with its axle along `axle`.
    void tyre(Vec c,Vec axle,Vec radial,Vec third) {
        constexpr float outer=.31f,inner=.175f,half=.09f;
        Vec last=radial;
        for(int k=1;k<=12;k++) {
            const float q=k*.52359878f;
            const Vec d=radial*std::cos(q)+third*std::sin(q),w=axle*half;
            m.quad(c+last*outer-w,c+d*outer-w,c+d*outer+w,c+last*outer+w,k%2?0x25262a:0x303238);
            m.quad(c+last*inner+w,c+d*inner+w,c+d*outer+w,c+last*outer+w,0x1b1c1f);
            m.quad(c+last*outer-w,c+d*outer-w,c+d*inner-w,c+last*inner-w,0x1b1c1f);
            m.quad(c+last*.10f+w*.5f,c+d*.10f+w*.5f,c+d*inner+w*.5f,c+last*inner+w*.5f,k%3?0xa9adb3:0x70747b);
            last=d;
        }
    }
    void goods(Goods g,float x,float y,float z,unsigned seed) {
        switch(g) {
            case Goods::Box:
                box(x,y,z,.21f,.17f,.26f,seed%3==0?0xc79a62:seed%3==1?0xb98a52:0xf0e6d6);
                box(x,y,z+.26f,.035f,.171f,.004f,0xe7d9b4);
                break;
            case Goods::Bundle:
                box(x,y,z,.19f,.14f,.17f,seed%2?0x9db58e:0xe6e3d6);
                box(x,y,z+.17f,.030f,.141f,.004f,0x3b6fa5);
                box(x,y,z+.17f,.191f,.026f,.005f,0x3b6fa5);
                break;
            case Goods::Crate:
                box(x,y,z,.23f,.17f,.25f,0x9a6a3c);
                for(int s:{-1,1}) for(float h:{.03f,.12f,.21f}) box(x,y+.173f*float(s),z+h,.23f,.004f,.025f,0x5f3f22);
                break;
            case Goods::Case:
                box(x,y,z,.24f,.13f,.24f,0x2b2d33);
                box(x,y,z+.11f,.243f,.133f,.018f,0xb9bec6);
                box(x,y,z+.24f,.05f,.015f,.025f,0xb9bec6);
                break;
            case Goods::Bag:
                box(x,y,z,.16f,.10f,.17f,seed%2?0x6a4a34:0x35506b);
                box(x,y,z+.17f,.06f,.012f,.03f,0x20242a);
                break;
            case Goods::Tyre: tyre(at(x,y,z+.09f),{0,0,1},r,f); break;
            // v0.23: what the other gangs move about.
            case Goods::Can:                               // solvent
                box(x,y,z,.15f,.09f,.29f,seed%3==0?0x9aa7b0:seed%3==1?0xb8b04a:0x7f8c96);
                box(x,y+.0905f,z+.08f,.10f,.001f,.12f,0xd9512c);
                tube(x+.09f,y,z+.29f,.04f,.028f,.028f,0x2a2d31,6); box(x-.03f,y,z+.29f,.06f,.012f,.03f,0x3a3f45);
                break;
            case Goods::Sack:                              // coffee, says the label
                box(x,y,z,.23f,.15f,.13f,0xb39a6c); box(x,y,z+.13f,.20f,.125f,.05f,0xc2a97a);
                box(x,y,z+.18f,.09f,.055f,.002f,0x5a3a22); box(x+.215f,y,z+.05f,.03f,.05f,.06f,0x9a835a);
                break;
            case Goods::Beer:
                box(x,y,z,.21f,.15f,.20f,seed%2?0xb0302a:0x2f6b43);
                for(int i=0;i<8;i++) tube(x-.14f+.093f*float(i%4),y+(i<4?-.065f:.065f),z+.17f,.09f,.026f,.012f,0x6b4320,5);
                break;
            case Goods::Telly:                             // still has the shop's sticker on it
                box(x,y,z,.25f,.18f,.36f,0x6f4a2c); box(x-.04f,y+.181f,z+.05f,.17f,.004f,.26f,0x1c2a2c);
                box(x+.19f,y+.181f,z+.05f,.035f,.004f,.26f,0x2b2d31); box(x+.19f,y+.186f,z+.24f,.014f,.004f,.03f,0xc9ccd1);
                box(x+.10f,y,z+.36f,.05f,.04f,.002f,0xf0d24a);
                break;
            case Goods::Brick:                             // wrapped and taped
                box(x,y,z,.21f,.14f,.13f,seed%2?0xe9e2cf:0xd8c39a);
                box(x,y,z+.13f,.211f,.022f,.004f,0xa9793a); box(x,y,z+.13f,.024f,.141f,.005f,0xa9793a);
                break;
            case Goods::None: break;
        }
    }
};
enum class Prop { None, Pile, Bench, Tools, Bucket, Camera, Ropes };
struct Setpiece {
    Prop kind=Prop::None;
    Goods goods=Goods::None;
    Vec ground{},axis{};          // axis points at the person using it
    int area=0;
    unsigned seed=0;
    float span=0;
    bool submitted=false;
    void draw(CardTable& mesh) const {
        mesh.absolute=true; mesh.count=0;
        Solid s{mesh,ground,across(axis),axis};
        switch(kind) {
            case Prop::Pile:
                if(goods==Goods::Tyre) {
                    for(int i=0;i<4;i++) s.goods(goods,.02f*float(i%2),0,.18f*float(i),seed+i);
                    for(int i=0;i<2;i++) s.goods(goods,.72f,.03f,.18f*float(i),seed+i);
                    break;
                }
                if(goods==Goods::Can) {                    // drums at the back, cans in front
                    for(int i=0;i<3;i++) {
                        const float x=-.62f+.62f*float(i);
                        s.tube(x,-.42f,0,.86f,.27f,.27f,i==1?0x2f5f8f:0x8a3a2c,12); s.tube(x,-.42f,.86f,0,.27f,0,0x4a4f55,12);
                        s.tube(x,-.42f,.28f,.03f,.283f,.283f,0x24272b,12); s.tube(x,-.42f,.57f,.03f,.283f,.283f,0x24272b,12);
                    }
                    for(int i=0;i<4;i++) s.goods(goods,-.55f+.37f*float(i),.06f,0,seed+i);
                    break;
                }
                for(int i=0;i<3;i++) s.goods(goods,-.50f+.50f*float(i),0,0,seed+i);
                for(int i=0;i<3;i++) s.goods(goods,-.48f+.50f*float(i),-.38f,0,seed+i+3);
                for(int i=0;i<2;i++) s.goods(goods,-.27f+.52f*float(i),-.36f,.265f,seed+i+6);
                s.goods(goods,-.02f,-.35f,.53f,seed+9);
                break;
            case Prop::Bench:
                s.box(0,0,.73f,.80f,.34f,.035f,0xb9a47c);
                for(int x:{-1,1}) for(int y:{-1,1}) s.box(.73f*float(x),.27f*float(y),0,.025f,.025f,.73f,0x4a4d52);
                if(goods==Goods::Bundle) {
                    for(int i=0;i<10;i++) s.box(-.66f+.145f*float(i),-.12f+.12f*float(i%2),.765f,.055f,.032f,.02f+.018f*float((seed>>i)&3),i%4==3?0xd8d6c4:0x86a878);
                    s.box(.10f,.20f,.765f,.12f,.07f,.09f,0x3a3f47);
                } else if(goods==Goods::Box) {
                    for(int i=0;i<8;i++) s.box(-.60f+.17f*float(i),-.14f+.09f*float(i%3),.765f,.05f,.04f,.045f,0xf4f2ea);
                    s.goods(Goods::Bag,.62f,.10f,.765f,seed); s.goods(Goods::Bag,-.62f,.12f,.765f,seed+1);
                    s.tube(.18f,.18f,.765f,.10f,.07f,.09f,0xc3c7cc);
                } else if(goods==Goods::Can) {
                    // The kitchen: a scale, a bowl, and a row of little bags.
                    s.box(-.52f,.05f,.765f,.13f,.11f,.05f,0xb8bcc2); s.tube(-.52f,.05f,.815f,.035f,.09f,.12f,0xd9dce0);
                    s.tube(-.20f,.10f,.765f,.09f,.08f,.14f,0xe8e4d8); s.tube(-.20f,.10f,.835f,0,.125f,0,0xf7f5ee);
                    for(int i=0;i<9;i++) s.box(.04f+.075f*float(i),-.16f+.10f*float(i%3),.765f,.026f,.032f,.022f,0xf4f2ea);
                    s.goods(Goods::Can,.62f,.20f,.765f,seed);
                } else if(goods==Goods::Sack) {
                    // Takings on the left, coffee tins on the right.
                    for(int i=0;i<8;i++) s.box(-.66f+.135f*float(i),-.10f+.12f*float(i%2),.765f,.055f,.032f,.016f+.016f*float((seed>>i)&3),0x86a878);
                    for(int i=0;i<4;i++) s.tube(.40f+.11f*float(i%2),.02f+.13f*float(i/2),.765f,.13f,.048f,.048f,i%2?0xb5312a:0xd9a92f,8);
                    s.box(.18f,.21f,.765f,.12f,.08f,.10f,0x3a3f47);
                } else if(goods==Goods::Telly) {
                    // Car radios, watches, somebody's camera.
                    for(int i=0;i<5;i++) { s.box(-.62f+.22f*float(i),-.10f+.05f*float(i%2),.765f,.09f,.075f,.05f,0x24262b); s.box(-.62f+.22f*float(i),-.026f+.05f*float(i%2),.78f,.06f,.002f,.02f,0x5fd08a); }
                    for(int i=0;i<6;i++) s.box(-.50f+.10f*float(i),.18f,.765f,.012f,.05f,.008f,i%2?0xd8b04a:0xb9bec6);
                    s.box(.46f,.16f,.765f,.08f,.05f,.09f,0x2b2d33); s.tube(.46f,.10f,.80f,.02f,.03f,.03f,0x7fb2d9,8);
                } else if(goods==Goods::Brick) {
                    for(int i=0;i<4;i++) s.goods(goods,-.55f+.44f*float(i%2),-.12f+.0f*float(i),.765f+.135f*float(i/2),seed+i);
                    s.box(.30f,.02f,.765f,.13f,.11f,.05f,0xb8bcc2); s.tube(.30f,.02f,.815f,.03f,.09f,.12f,0xd9dce0); s.box(.30f,.02f,.845f,.06f,.04f,.035f,0xf4f2ea);
                    for(int i=0;i<4;i++) s.box(.52f+.07f*float(i%2),.12f+.09f*float(i/2),.765f,.028f,.036f,.05f,0x86a878);
                } else {
                    s.box(-.35f,0,.765f,.16f,.11f,.15f,0x6b7078);
                    s.tube(-.35f,0,.915f,.07f,.05f,.05f,0x3f434a);
                    for(int i=0;i<5;i++) s.box(.12f+.13f*float(i),-.10f+.05f*float(i%3),.765f,.015f,.09f,.012f,0xaeb3ba);
                }
                break;
            case Prop::Tools:
                s.box(0,0,.10f,.36f,.23f,.72f,0xb5312a);
                for(int i=0;i<4;i++) { s.box(0,.232f,.16f+.16f*float(i),.32f,.004f,.12f,0xcf4038); s.box(0,.238f,.22f+.16f*float(i),.13f,.005f,.018f,0xc9ccd1); }
                for(int x:{-1,1}) for(int y:{-1,1}) s.box(.29f*float(x),.17f*float(y),0,.03f,.03f,.10f,0x1e2024);
                s.box(-.10f,.02f,.82f,.012f,.13f,.012f,0xc2c6cc); s.box(.08f,-.03f,.82f,.015f,.10f,.014f,0xe0a52e);
                s.box(-.72f,.05f,0,.09f,.28f,.11f,0x2f6fa8); s.tube(-.72f,.20f,.11f,.06f,.05f,.05f,0xb5b9bf);
                s.goods(Goods::Tyre,.80f,-.05f,0,seed);
                break;
            case Prop::Bucket:
                s.tube(0,0,0,.27f,.12f,.155f,0x2e76b5); s.tube(0,0,.25f,0,.15f,0,0xe9f3f7);
                s.box(.30f,.06f,0,.09f,.06f,.05f,0xf0cf45); s.box(-.32f,.05f,0,.045f,.045f,.21f,0x3fa06a);
                break;
            case Prop::Camera:
                for(int i=0;i<3;i++) {
                    const float a=1.57f+2.0943951f*float(i);
                    const Vec foot=s.at(.42f*std::cos(a),.42f*std::sin(a),0),top=s.at(0,0,1.28f),w=s.r*.018f,v=s.f*.018f;
                    mesh.quad(foot-w,foot+w,top+w,top-w,0x3a3d43); mesh.quad(foot-v,foot+v,top+v,top-v,0x2a2c31);
                }
                s.box(0,-.02f,1.28f,.085f,.20f,.19f,0x24262b);
                s.box(0,-.30f,1.33f,.055f,.09f,.10f,0x3c4048); s.box(0,-.395f,1.345f,.045f,.006f,.075f,0x7fb2d9);
                for(int i:{-1,1}) s.box(0,.10f*float(i)-.02f,1.47f,.022f,.085f,.15f,0x17181b);
                s.box(1.15f,-.35f,0,.22f,.22f,.02f,0x2a2c31); s.tube(1.15f,-.35f,.02f,1.95f,.018f,.018f,0x8b9098,6);
                s.box(1.15f,-.35f,1.90f,.17f,.09f,.24f,0x1d1f23); s.box(1.15f,-.445f,1.92f,.15f,.005f,.20f,0xfff0b8);
                break;
            case Prop::Ropes:
                // Two short brass rails leave the way to the door open.
                for(int d:{-1,1}) {
                    const float x=span*float(d);
                    for(float y:{.55f,1.95f}) {
                        s.tube(x,y,0,.03f,.16f,.15f,0xb98f35); s.tube(x,y,.03f,.90f,.022f,.022f,0xd8b04a,8); s.tube(x,y,.93f,.06f,.045f,.02f,0xe8c765,8);
                    }
                    Vec last=s.at(x,.55f,.88f);
                    for(int k=1;k<=6;k++) {
                        const float u=float(k)/6.f;
                        const Vec p=s.at(x,.55f+1.40f*u,.88f-.26f*4.f*u*(1.f-u));
                        mesh.quad(last-Vec{0,0,.022f},p-Vec{0,0,.022f},p+Vec{0,0,.022f},last+Vec{0,0,.022f},0x9c1f2b);
                        mesh.quad(last-s.r*.02f,p-s.r*.02f,p+s.r*.02f,last+s.r*.02f,0xb92a37);
                        last=p;
                    }
                }
                break;
            case Prop::None: break;
        }
    }
};
constexpr int maxPieces=9;
inline Setpiece pieces[maxPieces]{};

inline void drawHeld(CardTable& mesh,const Labor& l,Time now) {
    if(l.act==Act::Serve) { l.cup.append(mesh); return; }
    if(l.load!=Goods::None && (l.act==Act::Haul || l.act==Act::Lift)) {
        const Vec mid=(l.right+l.left)*.5f+l.facing*.13f;
        if(l.load==Goods::Tyre) { Solid s{mesh,mid,l.across_,l.facing}; s.tyre(mid+Vec{0,0,.05f},l.facing,l.across_,{0,0,1}); }
        else { Solid s{mesh,mid-Vec{0,0,.11f},l.across_,l.facing}; s.goods(l.load,0,0,0,l.seed); }
        return;
    }
    Solid r{mesh,l.right,l.across_,l.facing};
    const Palm& h=l.palms[0];
    // A rod with a square section, from a to b.
    const auto rod=[&](Vec a,Vec b,float r,unsigned c) {
        const Vec d=normal3(b-a);
        Vec u=cross3(d,{0,0,1}); if(square(u)<.01f) u=cross3(d,{1,0,0});
        u=normal3(u)*r; const Vec v=normal3(cross3(d,u))*r;
        const Vec p[4]={u,v,u*-1.f,v*-1.f};
        for(int i=0;i<4;i++) mesh.quad(a+p[i],a+p[(i+1)%4],b+p[(i+1)%4],b+p[i],i&1?(c&0xfefefe)>>1:c);
    };
    if(l.act==Act::Repair) {
        // A spanner through the fist, the jaw past the thumb.
        const Vec g=h.at(l.build.fit({.082f,.045f,0})),d=normal3(h.z+h.x*.25f),w=normal3(cross3(d,h.y));
        rod(g-d*.085f,g+d*.115f,.008f,0xb4b9c0);
        for(float s:{-1.f,1.f}) rod(g+d*.110f+w*(.004f*s),g+d*.150f+w*(.017f*s),.007f,0xdde0e4);
    } else if(l.act==Act::Polish) {
        const Vec g=h.at(l.build.fit({.105f,.052f,0})),u=h.x*.062f,v=h.z*.045f,t=h.y*.018f;
        mesh.quad(g-u-v-t,g+u-v-t,g+u+v-t,g-u+v-t,0xf0cf45); mesh.quad(g-u-v+t,g+u-v+t,g+u+v+t,g-u+v+t,0xd8b838);
        for(float s:{-1.f,1.f}) {
            mesh.quad(g+u*s-v-t,g+u*s+v-t,g+u*s+v+t,g+u*s-v+t,0xc9a92f); mesh.quad(g+v*s-u-t,g+v*s+u-t,g+v*s+u+t,g+v*s-u+t,0xe0c03c);
        }
    } else if(l.act==Act::Write) {
        const Pad& p=l.pad;
        const auto sheet=[&](float x0,float x1,float lo,float hi,float z,unsigned c) {
            const Vec o=p.centre+p.normal*z;
            mesh.quad(o+p.side*x0+p.up*lo,o+p.side*x1+p.up*lo,o+p.side*x1+p.up*hi,o+p.side*x0+p.up*hi,c);
        };
        sheet(-.108f,.108f,-.150f,.140f,-.005f,0x6e4325); sheet(-.108f,.108f,-.150f,.140f,0,0x8a5630);
        sheet(-.094f,.094f,-.140f,.118f,.003f,0xf3ecd8); sheet(-.036f,.036f,.104f,.146f,.007f,0x59616b); sheet(-.030f,.030f,.112f,.130f,.009f,0xb9bec6);
        for(int i=0;i<Pad::lines;i++) {
            const float part=std::clamp(p.done-float(i),0.f,1.f);
            if(part<=0) break;
            const float y=Pad::top-Pad::gap*float(i);
            sheet(Pad::left,Pad::left+Pad::width(i,l.seed)*part,y-.0034f,y+.0034f,.0045f,0x3c4a72);
        }
        rod(p.nib,p.nib+p.pen*.014f,.0022f,0xc9b26a);
        rod(p.nib+p.pen*.014f,p.nib+p.pen*.135f,.0046f,0x20304a);
    } else if(l.act==Act::Count) {
        // Notes in the left hand, one going over with the right.
        const Palm& o=l.palms[1];
        const unsigned c=(now/600u+l.seed)%2?0x86a878:0xd8d6c4;
        const auto stack=[&](const Palm& q,Vec m,float thick,unsigned ink) {
            const Vec g=q.at(l.build.fit(m)),u=q.x*.064f,v=q.z*.033f,t=q.y*thick;
            mesh.quad(g-u-v+t,g+u-v+t,g+u+v+t,g-u+v+t,ink); mesh.quad(g-u-v,g+u-v,g+u+v,g-u+v,(ink&0xfefefe)>>1);
            for(float s:{-1.f,1.f}) { mesh.quad(g+u*s-v,g+u*s+v,g+u*s+v+t,g+u*s-v+t,ink); mesh.quad(g+v*s-u,g+v*s+u,g+v*s+u+t,g+v*s-u+t,(ink&0xfefefe)>>1); }
        };
        stack(o,{.125f,.056f,0},.016f,0x86a878);
        stack(h,{.130f,.056f,.02f},.003f,c);
    }
    else if(l.act==Act::Give && l.load!=Goods::None) r.goods(l.load,0,.08f,-.16f,l.seed);
}

// ---- who works where ------------------------------------------------------
// v0.12. Every place is set by hand against the map itself: the workshop floor,
// the loading dock, the studio yard. Nobody stands where Tommy walks in or out,
// on a pickup, in front of a garage, or where the game parks its own vehicle.
// A direction points away from the wall, towards the partner, or along the car.
struct Mark {
    float x=0,y=0,dx=0,dy=0;
    constexpr bool set() const { return x!=0; }
    Vec at(float z) const { return {x,y,z}; }
    Vec way() const { return unit(Vec{dx,dy,0}); }
};
struct Duty { Role role; int bay; Mark spot{},alt{}; };
struct Plan {
    int site;
    int cars;                     // vehicles they work on
    int models[3];                // first one that fits is used, cars alternate
    bool cargo;                   // goods go into the back of the vehicle
    Goods goods;
    bool ropes,hood;
    float z,guardZ;               // standing height
    Mark door;                    // middle of the doorway, and the way out
    Mark guard[2];
    Mark bay[2];
    Mark pile,pile2,bench,tools,film;
    int size;
    Duty duty[8];                 // the first ones are the ones you always see
    bool bikes=false;
};
#define E Role::Engine
#define W Role::Wash
#define C Role::Carry
#define N Role::Count
#ifdef WZ_III
// v0.25. What the gangs of Liberty City live on, each where the story puts it
// and measured on the map: Joey Leone's cars, the Triads' fish factory, El
// Burro's magazines, Kenji's casino, the alley behind 8-Ball's Newport shop,
// the Cartel's building site and D-Ice's yard. Nobody stands on a contact's
// marker, at a phone, in front of a garage or in a gateway.
constexpr Venue operations[]={
    {"the lot by Joey's garage",-1,{1223.0f,-881.0f,15.0f},{.707f,.707f,0}},
    {"the fish factory",-1,{976.0f,-1097.0f,13.1f},{0,1,0}},
    {"the plaza in Hepburn Heights",-1,{929.0f,-231.0f,4.9f},{-1,0,0}},
    {"Kenji's casino",-1,{460.0f,-1421.0f,26.1f},{-.707f,-.707f,0}},
    {"the alley in Newport",-1,{368.0f,-547.0f,26.1f},{0,1,0}},
    {"the building site",-1,{423.0f,-240.0f,15.9f},{0,1,0}},
    {"the yard in Wichita Gardens",-1,{-454.0f,-16.0f,3.8f},{1,0,0}}
};
constexpr int operationCount=sizeof(operations)/sizeof(operations[0]);
constexpr const Venue& placeOf(int site) { return operations[site>0 && site<operationCount?site:0]; }
constexpr Crew operationCrew(int site) {
    constexpr Crew who[]={{"Mafia",7,10},{"Triads",8,12},{"Diablos",9,14},{"Yakuza",10,16},{"Yardies",11,18},{"Cartel",12,20},{"Hoods",13,22}};
    return who[site>0 && site<operationCount?site:0];
}
constexpr Plan plans[]={
    // Mafia: two cars that belonged to somebody else this morning.
    {0,2,{134,111,95},false,Goods::Tyre,false,true,15.03f,15.03f,{1223.0f,-881.0f,.707f,.707f},{{},{}},
        {{1220.4f,-879.3f,.707f,.707f},{1223.6f,-882.5f,.707f,.707f}},
        {1226.2f,-885.1f,-.707f,.707f},{},{},{1218.4f,-877.3f,.707f,-.707f},{},7,
        {{E,0},{E,1},{Role::Clip,0,{1225.0f,-878.0f,-1,-.3f}},{C,1},{Role::Smoke,0,{1229.6f,-884.0f,.9f,-.9f}},
         {Role::Coffee,0,{1230.5f,-884.9f,-.9f,.9f}},{E,0}}},
    // Triads: crates off the ramp into the fish van, the takings on the bench.
    {1,1,{132,133,132},true,Goods::Crate,false,false,13.15f,13.15f,{976.0f,-1097.0f,0,1},{{},{}},
        {{974.0f,-1094.0f,-1,0},{}},
        {980.4f,-1094.0f,-1,0},{},{974.5f,-1101.2f,0,1},{},{},7,
        {{C,0},{N,0},{C,0},{Role::Smoke,0,{966.4f,-1098.8f,1.1f,.2f}},{Role::Coffee,0,{967.5f,-1098.6f,-1.1f,-.2f}},{N,0},
         {Role::Bouncer,0,{1012.6f,-1100.4f,1,-.2f}}}},
    // Diablos: the Stallions come first, then El Burro's magazines.
    {2,2,{137,129,137},true,Goods::Bundle,false,true,4.94f,4.94f,{929.0f,-231.0f,-1,0},{{},{}},
        {{926.6f,-231.0f,0,1},{930.9f,-231.0f,0,1}},
        {926.6f,-237.6f,0,1},{},{},{923.8f,-231.0f,1,0},{},7,
        {{E,0},{W,1},{Role::Drink,0,{933.6f,-225.0f,1.1f,.1f}},{Role::Smoke,0,{934.7f,-224.9f,-1.1f,-.1f}},{C,0},{E,1},
         {Role::Clip,0,{929.0f,-236.0f,-.9f,-.3f}}}},
    // Yakuza: suits at the doors, the Stinger gets its shine, cases go out the back.
    {3,1,{136,92,95},true,Goods::Case,false,false,26.11f,26.11f,{460.0f,-1421.0f,-.707f,-.707f},{{},{}},
        {{459.2f,-1432.6f,.707f,-.707f},{}},
        {454.7f,-1428.1f,.707f,-.707f},{},{449.6f,-1423.7f,.707f,.707f},{},{},8,
        {{Role::Bouncer,0,{454.4f,-1406.5f,-.707f,-.707f}},{Role::Bouncer,0,{463.4f,-1415.5f,-.707f,-.707f}},{W,0},{N,0},{C,0},
         {Role::Smoke,0,{467.2f,-1421.5f,.8f,-.8f}},{Role::Coffee,0,{468.0f,-1422.3f,-.8f,.8f}},{N,0}}},
    // Yardies: what grows on somebody's roof is weighed, bagged and driven off.
    {4,1,{135,135,135},true,Goods::Sack,false,false,26.15f,26.15f,{368.0f,-547.0f,0,1},{{},{}},
        {{373.3f,-546.6f,0,1},{}},
        {373.3f,-553.0f,0,1},{},{362.0f,-548.6f,1,0},{},{},7,
        {{N,0},{C,0},{Role::Smoke,0,{366.6f,-540.6f,1.1f,.2f}},{Role::Smoke,0,{367.7f,-540.4f,-1.1f,-.2f}},
         {Role::Run,0,{},{362.6f,-537.0f}},{W,0},{Role::Bouncer,0,{374.6f,-536.4f,-.4f,.9f}}}},
    // Cartel: SPANK between the site huts, and nobody comes near it.
    {5,1,{138,138,138},true,Goods::Brick,false,false,15.9f,15.9f,{423.0f,-240.0f,0,1},{{},{}},
        {{424.6f,-243.8f,0,-1},{}},
        {424.6f,-237.4f,0,-1},{},{419.6f,-236.6f,1,0},{},{},7,
        {{C,0},{N,0},{Role::Bouncer,0,{428.4f,-231.4f,.3f,1}},{Role::Clip,0,{421.4f,-241.4f,.9f,.6f}},{C,0},
         {Role::Bouncer,0,{416.6f,-245.0f,-.8f,-.6f}},{N,0}}},
    // Hoods: D-Ice's Red Jacks work on their vans in the bays by the tower.
    {6,2,{139,130,139},false,Goods::Tyre,false,true,3.84f,3.84f,{-454.0f,-16.0f,1,0},{{},{}},
        {{-457.0f,-14.2f,0,-1},{-451.0f,-14.2f,0,-1}},
        {-447.8f,-14.6f,-1,0},{},{},{-454.2f,-14.0f,-1,0},{},7,
        {{E,0},{E,1},{Role::Drink,0,{-453.6f,-20.4f,1.1f,.2f}},{Role::Smoke,0,{-452.5f,-20.2f,-1.1f,-.2f}},{C,1},{E,0},
         {Role::Bouncer,0,{-448.2f,-19.4f,1,.2f}}}}
};
#else
constexpr Plan plans[]={
    // Sunshine Autos: two cars out on the lot, clear of the showroom door and the ramp.
    {4,2,{135,169,175},false,Goods::Tyre,false,true,12.9f,12.9f,{-1009.1f,-868.2f,.707f,-.707f},
        {{-1010.9f,-871.2f},{-1006.4f,-867.8f}},
        {{-1016.5f,-884.5f,.707f,.707f},{-1012.6f,-888.4f,.707f,.707f}},
        {-1010.3f,-890.7f,-.707f,.707f},{},{},{-1018.4f,-882.6f,.707f,-.707f},{},8,
        {{E,0},{E,1},{Role::Clip,0,{-1012.0f,-884.4f,-1,-.2f}},{E,0},{C,1},{Role::Smoke,0,{-1019.9f,-879.6f,-.9f,.9f}},
         {Role::Coffee,0,{-1020.8f,-878.7f,.9f,-.9f}},{W,1}}},
    // Kaufman Cabs: inside the garage. The lane from the shutter to the office stays open.
    {5,2,{216,216,216},false,Goods::Tyre,false,true,11.3f,11.3f,{-1010.8f,199.0f,-1,.1f},
        {{-1011.1f,203.4f},{-1012.0f,194.5f}},
        {{-1007.4f,189.4f,.12f,.99f},{-999.3f,207.9f,-.12f,-.99f}},
        {-1006.6f,211.2f,.1f,-1},{},{},{-1010.5f,190.6f,1,-.12f},{},8,
        {{E,0},{E,1},{Role::Clip,0,{-1003.6f,192.4f,-.8f,-.6f}},{C,1},{E,0},{Role::Coffee,0,{-1001.2f,188.9f,.8f,1.0f}},
         {Role::Smoke,0,{-1000.4f,189.9f,-.8f,-1.0f}},{W,0}}},
    // Cherry Popper: boxes into the van by the north shutter, bags packed by the south wall.
    {1,1,{153,143,170},true,Goods::Box,false,false,11.1f,11.1f,{-866.4f,-572.2f,1,0},
        {{-866.0f,-567.9f},{-865.0f,-577.1f}},
        {{-859.6f,-563.4f,.99f,.12f},{}},
        {-866.0f,-564.3f,.99f,.12f},{},{-861.6f,-578.7f,0,1},{},{},8,
        {{C,0},{N,0},{Role::Run,0,{},{-854.4f,-579.4f}},{C,0},{Role::Clip,0,{-862.6f,-566.6f,.3f,1}},{N,0},
         {Role::Smoke,0,{-873.6f,-563.6f,1.2f,-.3f}},{Role::Coffee,0,{-872.4f,-563.9f,-1.2f,.3f}}}},
    // Print Works: the yard under the roof, guards up on the dock beside the door.
    {2,1,{143,170,212},true,Goods::Bundle,false,false,11.4f,12.1f,{-1063.8f,-279.0f,1,0},
        {{-1062.6f,-275.4f},{-1062.6f,-282.6f}},
        {{-1055.3f,-266.6f,1,0},{}},
        {-1060.2f,-270.6f,1,0},{},{-1051.6f,-271.4f,0,1},{},{},8,
        {{C,0},{N,0},{C,0},{N,0},{Role::Clip,0,{-1055.0f,-270.6f,1,-.2f}},{Role::Smoke,0,{-1047.6f,-264.6f,1.2f,.2f}},
         {Role::Coffee,0,{-1046.4f,-264.4f,-1.2f,-.2f}},{C,0}}},
    // InterGlobal: the shoot is in the yard behind the arch, two men in front of the lens.
    {3,1,{170,143,148},true,Goods::Case,false,false,10.9f,10.9f,{13.6f,963.2f,.98f,-.17f},
        {{14.8f,967.4f},{13.4f,958.6f}},
        {{-8.4f,972.6f,0,-1},{}},
        {-8.4f,979.4f,0,-1},{},{},{},{1.8f,973.4f,.8f,-.6f},8,
        {{Role::Film,0},{C,0},{Role::Clip,0,{3.4f,975.4f,-1,.2f}},{Role::Smoke,0,{-2.2f,975.8f,-.9f,.9f}},
         {Role::Drink,0,{-3.1f,976.7f,.9f,-.9f}},{C,0},{Role::Coffee,0,{5.6f,970.4f,-1,.6f}},{Role::Coffee,0,{6.6f,979.6f,-1,-.4f}}}},
    // Boatyard: crates along the shed, the edge of the quay stays free.
    {6,0,{152,212,208},false,Goods::Crate,false,false,12.5f,12.5f,{-684.9f,-1489.0f,-.93f,.37f},
        {{-685.7f,-1486.5f},{-684.2f,-1491.9f}},
        {{},{}},
        {-677.7f,-1492.9f,.37f,.93f},{-671.6f,-1495.3f,.37f,.93f},{-666.4f,-1496.6f,.37f,.93f},{},{},8,
        {{C,0},{N,0},{C,0},{Role::Clip,0,{-674.6f,-1492.6f,-.1f,-1}},{Role::Smoke,0,{-662.4f,-1498.5f,1.15f,-.45f}},
         {Role::Drink,0,{-661.2f,-1498.9f,-1.15f,.45f}},{N,0},{C,0}}},
    // Pole Position: the door is in the corner, everything else goes along the walls.
    {7,0,{139,175,145},false,Goods::Crate,true,false,10.4f,10.4f,{96.5f,-1470.2f,.5f,-.87f},
        {{99.2f,-1469.4f},{93.4f,-1472.4f}},
        {{},{}},
        {106.6f,-1458.4f,.9f,-.43f},{102.3f,-1465.4f,.76f,-.65f},{},{},{},8,
        {{Role::Bouncer,0,{99.7f,-1472.3f,.5f,-.87f}},{Role::Bouncer,0,{95.6f,-1474.6f,.5f,-.87f}},{C,0},
         {Role::Smoke,0,{89.8f,-1473.6f,-1.2f,-.1f}},{Role::Drink,0,{88.6f,-1473.7f,1.2f,.1f}},{Role::Clip,0,{105.2f,-1463.2f,-.3f,1}},{C,0},
         {Role::Drink,0,{110.6f,-1453.6f,.9f,-.4f}}}},
    // Malibu: the steps are Tommy's. Crates in the east court, a break in the west one.
    {0,1,{145,159,141},false,Goods::Crate,true,false,11.4f,11.4f,{490.4f,-77.0f,.707f,-.707f},
        {{492.7f,-76.0f},{489.4f,-79.3f}},
        {{505.7f,-69.6f,0,-1},{}},
        {500.3f,-71.4f,-1,0},{495.7f,-73.0f,.92f,-.39f},{},{},{},8,
        {{Role::Bouncer,0,{494.2f,-78.0f,.707f,-.707f}},{Role::Bouncer,0,{491.4f,-80.8f,.707f,-.707f}},{W,0},{C,0},
         {Role::Drink,0,{484.4f,-85.4f,-1,-.6f}},{Role::Smoke,0,{483.4f,-86.0f,1,.6f}},{Role::Clip,0,{498.4f,-75.4f,.3f,1}},{C,0}}},
    // Malibu inside: along the counter, guards either side of the way in.
    {17,0,{0,0,0},false,Goods::None,false,false,11.6f,11.6f,{489.4f,-76.0f,-.707f,.707f},
        {{490.4f,-74.1f},{487.6f,-76.9f}},
        {{},{}},{},{},{},{},{},6,
        {{Role::Drink,0,{467.1f,-57.4f,-.5f,.9f}},{Role::Drink,0,{468.0f,-56.1f,-.9f,-.5f}},{Role::Bouncer,0,{464.1f,-61.0f,.7f,-.3f}},
         {Role::Drink,0,{470.2f,-53.7f,1.7f,.7f}},{Role::Smoke,0,{471.9f,-53.0f,-1.7f,-.7f}},
         {Role::Drink,0,{469.3f,-54.9f,-.6f,.6f}}}},
    // The estate: the steps and the middle of the drive are free.
    {15,1,{145,139,141},false,Goods::None,false,false,12.8f,19.4f,{-378.5f,-552.6f,0,1},
        {{-381.4f,-552.0f},{-375.6f,-552.0f}},
        {{-399.0f,-515.0f,1,0},{}},{},{},{},{},{},6,
        {{Role::Bouncer,0,{-390.4f,-520.8f,0,1}},{Role::Bouncer,0,{-366.8f,-520.8f,0,1}},{W,0},
         {Role::Smoke,0,{-357.4f,-515.4f,1.2f,0}},{Role::Drink,0,{-356.2f,-515.4f,-1.2f,0}},{W,0}}},
    // The hall: the carpet from the front door to the stairs is his.
    {18,0,{0,0,0},false,Goods::None,false,false,19.6f,19.6f,{-378.5f,-556.0f,0,-1},
        {{-384.0f,-563.4f,0,1},{-373.0f,-563.4f,0,1}},
        {{},{}},{},{},{},{},{},2,
        {{Role::Drink,0,{-363.8f,-580.6f,-1.1f,-.6f}},{Role::Smoke,0,{-364.9f,-581.2f,1.1f,.6f}}}}
};
// v0.23. What the other gangs live on, each at the place the story gives them.
// Run by whoever holds the district: take it over and Tommy's men work there.
constexpr Venue operations[]={
    {"Auntie Poulet's yard",-1,{-980.0f,117.5f,9.2f},{0,1,0}},
    {"Cafe Robina",-1,{-1177.5f,-619.0f,11.6f},{-1,0,0}},
    {"The Greasy Chopper",-1,{-603.5f,653.0f,11.0f},{0,1,0}},
    {"the squatted mansion",-1,{66.0f,1082.0f,16.5f},{0,-1,0}},
    {"the container yard",-1,{-950.0f,-1398.5f,11.7f},{.44f,.90f,0}}
};
constexpr int operationCount=sizeof(operations)/sizeof(operations[0]);
constexpr const Venue& placeOf(int site) { return site<venueCount?venues[site]:operations[site-venueCount]; }
constexpr Plan rivalPlans[]={
    // Haitians: the solvent factory is history, so they cook between the huts
    // and load the Voodoo in the lane.
    {venueCount,1,{142,142,142},true,Goods::Can,false,false,9.2f,9.2f,{-980.0f,117.5f,0,1},{{},{}},
        {{-962.9f,119.2f,0,1},{}},
        {-984.4f,119.8f,0,-1},{},{-979.4f,115.5f,0,1},{},{},6,
        {{N,0},{C,0},{N,0},{Role::Smoke,0,{-977.2f,121.6f,1.1f,.3f}},{Role::Drink,0,{-976.1f,121.9f,-1.1f,-.3f}},
         {Role::Bouncer,0,{-963.6f,125.6f,1,.1f}}}},
    // Cubans: Umberto's father pours, the takings are counted at the wall, sacks
    // that are not all coffee go into the Hermes, and the Hermes gets polished.
    {venueCount+1,1,{164,164,164},true,Goods::Sack,false,false,11.6f,11.6f,{-1177.5f,-619.0f,-1,0},{{},{}},
        {{-1183.2f,-620.4f,-.11f,.99f},{}},
        {-1174.5f,-625.6f,-.99f,-.11f},{},{-1175.3f,-619.6f,-.99f,-.11f},{},{},6,
        {{W,0},{N,0},{Role::Coffee,0,{-1177.4f,-612.6f,.2f,-1.1f}},{Role::Coffee,0,{-1177.2f,-613.7f,-.2f,1.1f}},{C,0},
         {Role::Clip,0,{-1179.0f,-616.6f,-.9f,-.4f}}}},
    // Bikers: two hogs in bits outside their bar, beer coming out as fast as it goes.
    {venueCount+2,2,{166,193,166},false,Goods::Beer,false,false,11.0f,11.0f,{-603.5f,653.0f,-.13f,.99f},{{},{}},
        {{-609.7f,650.7f,.13f,-.99f},{-606.6f,651.1f,-.13f,.99f}},
        {-593.4f,652.6f,-.13f,.99f},{-602.0f,651.7f,-.13f,.99f},{},{-613.4f,650.7f,-.13f,.99f},{},6,
        {{E,0},{E,1},{Role::Drink,0,{-600.6f,654.4f,1.1f,.15f}},{Role::Drink,0,{-599.5f,654.55f,-1.1f,-.15f}},{C,0},
         {Role::Bouncer,0,{-598.9f,651.9f,-.13f,.99f}}},true},
    // Sharks: a boarded-up villa, a van, and other people's televisions.
    {venueCount+3,1,{179,179,179},true,Goods::Telly,false,false,16.4f,16.4f,{66.0f,1082.0f,0,-1},{{},{}},
        {{60.6f,1082.4f,-1,0},{}},
        {69.4f,1083.2f,0,-1},{},{60.8f,1085.8f,0,-1},{},{},6,
        {{C,0},{N,0},{Role::Drink,0,{74.2f,1082.4f,1.1f,-.1f}},{Role::Smoke,0,{75.3f,1082.3f,-1.1f,.1f}},{C,0},
         {Role::Bouncer,0,{54.8f,1084.4f,-1,0}}}},
    // Diaz: product off the boats, between the trailers where nobody looks.
    {venueCount+4,1,{212,143,170},true,Goods::Brick,false,false,11.7f,11.7f,{-950.0f,-1398.5f,.44f,.90f},{{},{}},
        {{-952.2f,-1396.2f,.44f,.90f},{}},
        {-947.9f,-1405.2f,-.90f,.44f},{},{-946.3f,-1399.9f,-.90f,.44f},{},{},6,
        {{C,0},{N,0},{Role::Bouncer,0,{-946.0f,-1392.8f,.44f,.90f}},{Role::Clip,0,{-951.0f,-1400.6f,-.5f,.8f}},{C,0},
         {Role::Bouncer,0,{-954.4f,-1405.4f,-.44f,-.90f}}}}
};
#endif
#undef E
#undef W
#undef C
#undef N
constexpr int planCount=sizeof(plans)/sizeof(plans[0]);
// The gang's place he is close to. The one that is running is kept a little longer.
inline int operationNear(Vec p,int running) {
    for(int i=0;i<operationCount;i++) {
#ifdef WZ_III
        // Farther out than people are drawn, so a car does not outrun them. The
        // whole island's ground is in memory there.
        const float r=running==venueCount+i?124.f:104.f;
#else
        const float r=running==venueCount+i?84.f:66.f;
#endif
        if(square(p-operations[i].front)<r*r && std::fabs(p.z-operations[i].front.z)<14.f) return venueCount+i;
    }
    return -1;
}
inline const Plan* planFor(int site) {
    for(const auto& p:plans) if(p.site==site) return &p;
#ifndef WZ_III
    for(const auto& p:rivalPlans) if(p.site==site) return &p;
#endif
    return nullptr;
}
#ifdef WZ_III
constexpr bool classy(int) { return false; }
#else
constexpr bool classy(int site) { return site==Malibu || site==7 || site==Estate; }
#endif
inline const char* workName(int site) {
#ifdef WZ_III
    constexpr const char* what[operationCount]={"working on stolen cars","loading the fish van","Stallions and magazines",
        "doors, takings and the Stinger","weighing and loading","unloading SPANK","vans and tyres"};
    return site>=0 && site<operationCount?what[site]:"";
#else
    switch(site) {
        case 4: return "fixing cars"; case 5: return "fixing cabs"; case 1: return "loading the van and moving bags";
        case 2: return "counting and loading paper"; case 3: return "filming and loading gear"; case 6: return "moving crates";
        case venueCount: return "cooking and loading solvent"; case venueCount+1: return "coffee, cash and the Hermes";
        case venueCount+2: return "bikes and beer"; case venueCount+3: return "stolen televisions"; case venueCount+4: return "unloading product";
        case 7: case 0: return "door, valets and deliveries"; case 17: return "drinking and watching the floor"; default: return "house crew";
    }
#endif
}
// Beside, in front of or behind a parked vehicle. `reach` is the gap to the body.
inline Vec besideCar(Vec car,Vec fwd,float half,float wide,Role role,int nth) {
    const Vec side=across(fwd);
    if(half<1.6f) return car+side*((nth%2?-1.f:1.f)*(wide+.42f))+fwd*.05f;     // a motorbike
    if(role==Role::Engine) return nth==0?car+fwd*(half+.36f)+side*.22f
                                        :car+fwd*(half-.62f)+side*((nth%2?1.f:-1.f)*(wide+.36f));
    if(role==Role::Wash) return car+side*((nth%2?-1.f:1.f)*(wide+.42f))+fwd*(-.35f+.85f*float((nth/2)%3-1));
    return car-fwd*(half+.62f)+side*(.38f*float(nth%3-1)); // tailgate
}
} // namespace wz
