#include "../Mansion.h"
#include "../Hands.h"
#include <cassert>
#include <cstdio>
using namespace wz;
int main() {
#ifndef WZ_III
    bool seen[15]{};
    Settings cfg{};
    for(int i=0;i<15;i++) {
        int flag=venues[i].flag;
        assert(flag>=0 && flag<15 && !seen[flag]);
        seen[flag]=true;
        auto only=[&](int n) { return n==flag; };
        assert(propertyOwned(i,cfg,only,false));
        assert(!propertyOwned(i,cfg,[](int){return false;},false));
        assert(closestVenue(venues[i].front,0,[&](int k){return propertyOwned(k,cfg,only,false);})==i);
        assert(square(guardPoint(i,0,0)-guardPoint(i,1,0))>24);
        cfg.homes=false;
        assert(propertyOwned(i,cfg,only,false)==(flag<8));
        cfg.homes=true;
    }
    auto empty=[](int){return false;};
    assert(!propertyOwned(Estate,cfg,empty,false) && propertyOwned(Estate,cfg,empty,true));
    assert(propertyOwned(Estate,cfg,[](int n){return n==3;},false));
    assert(!propertyOwned(Estate,cfg,[](int n){return n==10;},false));
    cfg.posts=2;
    assert(propertyOwned(Depot,cfg,empty,false));
    cfg.posts=0;
    assert(!propertyOwned(Hotel,cfg,empty,true) && !propertyOwned(Bar,cfg,empty,true));
#endif
    CardTable mesh{};
    mesh.absolute=true;
    // A plain standing skeleton, in the bone frames of the game's own peds:
    // x along the bone, palms towards the body, thumbs forward.
    static Matrix bones[48];
    const auto stand=[&](Rig& r) {
        r=Rig{};
        const auto set=[&](int tag,Vec p,Vec x,Vec y) {
            const Palm h=Palm::facing(x,y);
            bones[tag]={h.x,0,h.y,0,h.z,0,p,0}; r.joints[tag]=&bones[tag];
        };
        const Vec up{0,0,1},down{0,0,-1},ahead{0,1,0};
        set(2,{0,0,1.05f},up,ahead); set(3,{0,0,1.25f},up,ahead); set(4,{0,0,1.48f},up,ahead); set(5,{0,.03f,1.62f},up,ahead);
        for(int side=0;side<2;side++) {
            const float o=side?-1.f:1.f; const int k=side?31:21;
            const Vec in{-o,0,0};
            set(k,{.05f*o,0,1.46f},{o,0,0},ahead); set(k+1,{.17f*o,0,1.44f},down,in); set(k+2,{.21f*o,0,1.18f},down,in);
            set(k+3,{.22f*o,.03f,.91f},down,in); set(k+4,{.22f*o,.03f,.813f},down,in);
        }
    };
    const auto length=[&](int a,int b) { return std::sqrt(square(bones[a].pos-bones[b].pos)); };
    Rig rig;
    const Vec body{0,0,1.04f},ahead{0,1,0};
    for(Activity a:{Activity::Coffee,Activity::Cocktail,Activity::Cone,Activity::Dispatch,Activity::Pizza,Activity::Beer,Activity::Smoke}) {
        float low=3,high=-3,closest=9; int drags=0,smoke=0; Vec before{}; bool had=false;
        for(int i=0;i<2;i++,had=false) for(Time age=0;age<20000;age+=33) {
            stand(rig);
            const Matrix rest=bones[24];
            Serving cup;
            cup.build=Build::of(i?95:89);
            assert(rig.apply(body,ahead,cup,a,i,age));
            assert(std::fabs(length(22,23)-.263f)<.002f && std::fabs(length(23,24)-.2719f)<.002f && std::fabs(length(24,25)-.097f)<.002f);
            for(int tag:{22,23,24,25}) assert(bones[tag].rigid());
            low=std::min(low,cup.palm.z); high=std::max(high,cup.palm.z);
            // No jumps: at 30 pictures a second the wrist stays under 2.4 m/s.
            assert(!had || std::sqrt(square(bones[24].pos-before))<.08f);
            before=bones[24].pos; had=true;
            assert(square(cup.palm-bones[24].pos)<.19f*.19f);    // it is in his hand
            if(a==Activity::Smoke) {
                Vec through{},out{};
                cup.between(cup.hand,through,out);
                const float gap=std::sqrt(square(through-out*Serving::filter-cup.mouth));
                closest=std::min(closest,gap); drags+=gap<.012f; smoke+=cup.beat.breath>=0;
                assert(dot3(out,ahead)>.2f);                     // the ember never points at him
            }
            mesh.count=0; mesh.eye={2,3,1.6f};
            cup.append(mesh);
            assert(mesh.count>=6 && mesh.count<200);
            cup.haze(mesh,age);
            assert(mesh.count<420 && (a==Activity::Smoke || mesh.count<200));
            for(int k=0;k<mesh.count*4;k++) assert(valid(mesh.vertices[k].point) && square(mesh.vertices[k].point-Vec{0,.3f,1.4f})<1.f);
            rig.restore();
            assert(square(bones[24].pos-rest.pos)==0 && square(bones[24].right-rest.right)==0 && !rig.count);
        }
        assert(high-low>(a==Activity::Dispatch?.04f:.25f));
        if(a==Activity::Smoke) { std::printf("cigarette: filter %.0f mm from the lips, %d frames of drag, %d of smoke\n",closest*1000,drags,smoke); assert(closest<.010f && drags>120 && smoke>200); }
    }
    // Sitting down on a crate: no bone changes its length, the feet stay on the
    // floor and flat, the thighs come to rest on the seat, and nothing jumps.
    {
        const auto legs=[&]() {
            const auto set=[&](int tag,Vec p,Vec x,Vec y) { const Palm h=Palm::facing(x,y); bones[tag]={h.x,0,h.y,0,h.z,0,p,0}; rig.joints[tag]=&bones[tag]; };
            const Vec down{0,0,-1},ahead_{0,1,0};
            set(1,{0,0,1.02f},{0,0,1},ahead_);
            for(int s=0;s<2;s++) { const float o=s?-1.f:1.f; const int k=s?44:41;
                set(k,{.10f*o,.02f,.955f},down,ahead_); set(k+1,{.11f*o,.02f,.490f},down,ahead_); set(k+2,{.10f*o,-.04f,.066f},down,ahead_); }
        };
        Vec before[48]{}; float worst=0;
        for(int step=0;step<=30;step++) {
            stand(rig); legs();
            Matrix rest[48]; for(int i=0;i<48;i++) rest[i]=bones[i];
            const auto was=[&](int a_,int b) { return std::sqrt(square(rest[a_].pos-rest[b].pos)); };
            const bool moved=rig.sit(body,ahead,ease(float(step)/30.f),body,body+ahead);
            assert(moved==(step>1));
            for(auto p:{std::pair{41,42},{42,43},{44,45},{45,46},{2,3},{3,5},{22,23},{33,34},{1,2}}) assert(std::fabs(length(p.first,p.second)-was(p.first,p.second))<.002f);
            for(int tag:{1,2,3,5,22,24,41,42,43,44,45,46}) { assert(bones[tag].rigid()); if(step) worst=std::max(worst,std::sqrt(square(bones[tag].pos-before[tag]))); before[tag]=bones[tag].pos; }
            for(int tag:{43,46}) assert(bones[tag].pos.z>.05f && bones[tag].pos.z<.13f && dot3(bones[tag].right,{0,0,-1})>.999f);
            if(step==30) {
                const Vec hips=(bones[41].pos+bones[44].pos)*.5f;
                assert(std::fabs(hips.y+hipsBack)<.05f && hips.z-.02f>seatTop && hips.z-.02f<seatTop+.13f);
                for(int k:{42,45}) assert(bones[k].pos.y>hips.y+.36f && std::fabs(bones[k].pos.z-hips.z)<.16f);
            }
            rig.restore();
            for(int i=0;i<48;i++) assert(square(bones[i].pos-rest[i].pos)==0);
            assert(!rig.count);
        }
        assert(worst<.075f);
        // He stopped short of the crate, facing elsewhere, bent over his knees:
        // still on the seat, still looking at the table, upright.
        for(float off:{0.f,.6f,1.2f}) for(float turned:{0.f,1.2f,-2.6f}) for(float bent:{0.f,1.1f}) {
            stand(rig); legs();
            const Rotation bow=[&] { Rotation r{}; r.map({0,0,1},{0,std::sin(bent),std::cos(bent)}); return r; }(),way=Rotation::yaw(turned);
            const Vec hip=bones[2].pos;
            for(int tag:{2,3,4,5,21,22,23,24,25,26,31,32,33,34,35,36}) { Matrix& m=bones[tag]; m.pos=hip+bow(m.pos-hip); m.right=bow(m.right); m.forward=bow(m.forward); m.up=bow(m.up); }
            for(int i=0;i<48;i++) if(rig.joints[i]) { Matrix& m=bones[i]; m.pos=body+way(m.pos-body); m.right=way(m.right); m.forward=way(m.forward); m.up=way(m.up); }
            const Vec spot=body+Vec{off,-.3f*off,0},table=spot+Vec{0,.78f,0};
            assert(rig.sit(body,way(ahead),1.f,spot,table));
            const Vec hips=(bones[41].pos+bones[44].pos)*.5f,back=normal3(bones[5].pos-bones[2].pos);
            assert(std::fabs(hips.x-spot.x)<.02f && std::fabs(hips.y-(spot.y-hipsBack+.02f))<.02f);
            assert(back.z>.97f && bones[5].forward.y>.85f);
            for(int k:{42,45}) assert(bones[k].pos.y>hips.y+.36f);
            for(int k:{43,46}) assert(bones[k].pos.z>.05f && bones[k].pos.z<.13f);
            for(int i=0;i<48;i++) if(rig.joints[i]) assert(bones[i].rigid());
            rig.restore(); assert(!rig.count);
        }
        // Night takes the light off the props, not off the fire.
        const Daylight noon=Daylight::of({.33f,.33f,.33f},{1,1,1}),night=Daylight::of({.29f,.29f,.18f},{.39f,.39f,.41f});
        assert(noon.on(0xfff0eee6u)==0xfff0eee6u && (night.on(0xfff0eee6u)>>16&255)<150 && night.on(0xffffd45au)==0xffffd45au);
        assert(Daylight::of({},{}).on(0xff808080u)==0xff808080u);
        std::printf("sitting: feet on the floor, thighs on the seat, at most %.0f mm in a thirtieth of the way\n",worst*1000);
    }
    // The pen tip is on the paper, the hand is on the pen, the board on the other hand.
    {
        int writing=0,lifted=0;
        for(Time age=500;age<40000;age+=33) {
            stand(rig);
            Labor l{}; l.act=Act::Write; l.since=1; l.seed=3;
            assert(rig.work(body,ahead,l,age+1));
            const Pad& p=l.pad;
            const Vec d=p.nib-p.centre;
            const float off=dot3(d,p.normal)-.006f;
            assert(off>-.0005f && off<.032f && std::fabs(dot3(d,p.side))<.09f && std::fabs(dot3(d,p.up))<.12f);
            (off<.001f?writing:lifted)++;
            const Vec grip=l.palms[0].at(l.build.pen());
            const Vec along=grip-p.nib;
            assert(std::sqrt(square(along-p.pen*dot3(along,p.pen)))<.012f && dot3(along,p.pen)>.05f && dot3(along,p.pen)<.10f);
            const float under=dot3(l.palms[1].pos-p.centre,p.normal);
            assert(under<-.025f && under>-.07f);
            assert(p.centre.z>1.05f && p.centre.z<1.35f && p.centre.y>.2f);
            mesh.count=0; drawHeld(mesh,l,age); assert(mesh.count>10 && mesh.count<60);
            rig.restore();
        }
        std::printf("clipboard: pen on the paper %d%% of the time\n",writing*100/(writing+lifted));
        assert(writing>lifted*3);
    }
    // A guard folds his hands in front of his stomach, not inside it.
    for(int model:{83,89,91,93,94,95}) for(Time age=700;age<9000;age+=150) {
        stand(rig);
        // As in the idle animation: the right shoulder is further back.
        for(int tag:{21,22,23,24,25}) bones[tag].pos.y-=.07f;
        for(int tag:{31,32,33,34,35}) bones[tag].pos.y+=.04f;
        Labor l{}; l.act=Act::Guard; l.since=1;
        l.build=Build::of(model);
        assert(rig.work(body,ahead,l,age));
        const float front=bones[2].pos.y+l.build.belly;
        for(int side=0;side<2;side++) {
            const float o=side?-1.f:1.f;
            const Vec s=bones[side?32:22].pos,e=bones[side?33:23].pos,w=bones[side?34:24].pos;
            assert(w.y>front+.015f && w.z>bones[2].pos.z-.07f && w.z<s.z-(model==93?.02f:.15f));
            assert(e.x*o>s.x*o-.02f);                                  // elbow outside the ribs
            // Wherever the forearm is over the stomach, it is in front of it.
            for(float t=0;t<=1;t+=.1f) { const Vec p=e*(1-t)+w*t; const float in=std::fabs(p.x)/.20f; if(in<1) assert(p.y>bones[2].pos.y+l.build.belly*std::sqrt(1-in*in)-.03f); }
        }
        assert(std::sqrt(square(bones[24].pos-bones[34].pos))<.20f);     // the hands meet
        // Straight: shoulders square, both elbows alike, hands in the middle.
        const float mid=(bones[22].pos.x+bones[32].pos.x)*.5f;
        assert(std::fabs(bones[22].pos.y-bones[32].pos.y)<.012f);
        assert(std::fabs(bones[23].pos.x+bones[33].pos.x-2*mid)<(model>=93 && model<=94?.06f:.03f) && std::fabs(bones[23].pos.z-bones[33].pos.z)<.03f);
        assert(std::fabs((bones[24].pos.x+bones[34].pos.x)*.5f-mid)<.012f);
        rig.restore();
    }
    // Both hands reach what they carry.
    for(int g=1;g<=int(Goods::Case);g++) for(Time age=500;age<2500;age+=60) {
        stand(rig);
        Labor l{}; l.act=Act::Haul; l.load=Goods(g); l.since=1;
        assert(rig.work(body,ahead,l,age));
        const float wide=std::sqrt(square(l.palms[0].pos-l.palms[1].pos))*.5f;
        assert(wide>halfWidth(l.load)+.01f && wide<halfWidth(l.load)+.09f);
        rig.restore();
    }
    for(auto kind:{Activity::Chess,Activity::Bench,Activity::Pizza,Activity::Cards}) {
        Furnishing group{{-390,-568,19},{0,1,0},0,1,2,kind,true};
        for(Time t=0;t<64000;t+=223) {
            group.draw(mesh,t,t%2!=0);
            assert(mesh.count>8 && mesh.count<int(CardTable::maxQuads));
            for(int k=0;k<mesh.count*4;k++) assert(square(mesh.vertices[k].point-group.center)<4);
            for(int k=0;k<mesh.count*6;k++) assert(mesh.indices[k]<mesh.count*4);
        }
    }
    for(int deep:{0,1}) {
        ChessGame game;
        game.atTime(0,deep);
        Furnishing item{{0,0,0},{1,0,0},0,Time(deep),2,Activity::Chess,true};
        int n=deep?13:7;
        for(int i=0;i<n;i++) {
            Vec target{};
            Time when=2600+i*(deep?4300:6550)+370;
            assert(item.reach(when,1-i%2,target)==0 && item.reach(when,i%2,target)>.99f && valid(target));
            auto move=(deep?ChessGame::longGame:ChessGame::shortGame)[i];
            assert(game.pieces[move.from]*(i%2?-1:1)>0);
            assert(game.pieces[move.to]*(i%2?-1:1)<=0);
            game.atTime(2600+i*(deep?4300:6550)+800,deep);
            assert(!game.pieces[move.from] && game.pieces[move.to]);
        }
        assert(deep?game.pieces[35]==ChessGame::Knight:game.pieces[53]==ChessGame::Queen);
    }
    std::puts("OK: 15 property flags, estate, two-person gestures, hands, bone lengths and generated props");
}
