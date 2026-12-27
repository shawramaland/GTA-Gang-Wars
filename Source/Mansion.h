#pragma once
#include "Leisure.h"

namespace wz {
// A scripted game per board. Square numbers run a1=0 to h8=63.
// The first line is Scholar's mate, the second is a Legal trap.
struct ChessGame {
    enum Piece { Pawn=1, Knight, Bishop, Rook, Queen, King };
    struct Move { int from,to; };
    static constexpr Move shortGame[]={{12,28},{52,36},{5,26},{57,42},{3,39},{62,45},{39,53}};
    static constexpr Move longGame[]={{12,28},{52,36},{6,21},{51,43},{5,26},{58,30},
        {1,18},{55,47},{21,36},{30,3},{26,53},{60,52},{18,35}};
    int pieces[64]{},from=-1,to=-1;
    float slide=0;
    void atTime(Time now,Time seed) {
        constexpr int rank[]={Rook,Knight,Bishop,Queen,King,Bishop,Knight,Rook};
        *this=ChessGame{};
        for(int i=0;i<8;i++) {
            pieces[i]=rank[i]; pieces[i+8]=Pawn;
            pieces[48+i]=-Pawn; pieces[56+i]=-rank[i];
        }
        bool deep=(seed&1)!=0;
        const Move* line=deep?longGame:shortGame;
        int moves=deep?13:7;
        for(int i=0;i<moves;i++) {
            unsigned tick=2600u+i*(deep?4300u:6550u);
            if(now<tick) break;
            Move m=line[i];
            if(now-tick<740u) {
                from=m.from; to=m.to; slide=ease((now-tick)/740.f);
                break;
            }
            pieces[m.to]=pieces[m.from]; pieces[m.from]=0;
        }
    }
    static Vec center(int square) {
        return {(3.5f-square/8)*.082f,(3.5f-square%8)*.082f,.790f};
    }
    void draw(CardTable& mesh,bool close) const {
        mesh.box(0,0,.764f,.351f,.351f,.021f,0x6a3422);
        for(int i=0;i<64;i++) {
            Vec p=center(i);
            mesh.panel(p.x,p.y,.787f,.041f,.041f,((i/8+i)%2)?0xe9c887:0x61382c);
        }
        for(int i=0;i<64;++i) {
            if(!pieces[i]) continue;
            Vec p=center(i);
            if(i==from) {
                p=p+(center(to)-p)*slide;
                p.z+=.105f*4.f*slide*(1.f-slide);
            }
            int type=std::abs(pieces[i]);
            unsigned color=pieces[i]>0?0xffebbc:0x282833;
            unsigned rim=pieces[i]>0?0xbd874e:0x575363;
            float height[]={0,.053f,.073f,.081f,.070f,.093f,.106f};
            float h=height[type];
            if(!close) { mesh.box(p.x,p.y,p.z,.021f,.021f,h,color); continue; }
            auto turn=[&](float bottom,float top,float a,float b,unsigned c) {
                Vec u=p+Vec{a,0,bottom},v=p+Vec{b,0,top};
                for(int k=1;k<=6;k++) {
                    float rad=k*1.04719755f;
                    Vec r{std::cos(rad),std::sin(rad),0};
                    Vec x=p+r*a+Vec{0,0,bottom},y=p+r*b+Vec{0,0,top};
                    mesh.quad(u,x,y,v,k==3 || k==4?rim:c);
                    u=x; v=y;
                }
            };
            turn(0,.014f,.029f,.022f,color);
            turn(.014f,h-.024f,.021f,.010f,color);
            if(type==Knight) {
                mesh.box(p.x,p.y,p.z+h-.027f,.012f,.014f,.032f,color);
                mesh.box(p.x+(pieces[i]>0?-.013f:.013f),p.y,p.z+h-.019f,.021f,.012f,.014f,color);
            } else {
                turn(h-.024f,h-.011f,.012f,type==Rook?.026f:.019f,color);
                turn(h-.011f,h,type==Rook?.026f:.019f,type==Bishop?0.f:.014f,color);
                mesh.panel(p.x,p.y,p.z+h,.014f,.014f,color);
                if(type==Rook) for(int side:{-1,1})
                    mesh.box(p.x+.017f*side,p.y,p.z+h-.002f,.006f,.011f,.014f,color);
                if(type==King) {
                    mesh.box(p.x,p.y,p.z+h,.004f,.004f,.024f,color);
                    mesh.box(p.x,p.y,p.z+h+.011f,.005f,.013f,.006f,color);
                }
                if(type==Queen) turn(h,h+.015f,.013f,0,0xf3b44f);
            }
        }
    }
};
struct Furnishing {
    Vec center{},axis{};
    Time born=0,seed=0;
    int area=0;
    Activity kind=Activity::Talk;
    bool active=false, submitted=false, lit=false;
    // Each player reaches from their own side. The hand follows the timing
    // of the moving piece or bet, limited by the actor's actual arm length.
    float reach(Time now,int member,Vec& goal) const {
        if(!active || (kind!=Activity::Cards && kind!=Activity::Chess)) return 0;
        int elapsed=int(now-born);
        float weight=0;
        Vec p{};
        if(kind==Activity::Chess) {
            bool deep=(seed&1)!=0;
            int gap=deep?4300:6550;
            for(int i=member;i<(deep?13:7);i+=2) {
                int dt=elapsed-2600-i*gap;
                if(dt< -650 || dt>1520) continue;
                auto m=(deep?ChessGame::longGame:ChessGame::shortGame)[i];
                float u=ease(dt/740.f);
                p=ChessGame::center(m.from)*(1-u)+ChessGame::center(m.to)*u;
                p.z+=.11f+.085f*4*u*(1-u);
                weight=ease((dt+650.f)/650.f)*ease((1520.f-dt)/780.f);
                break;
            }
        } else {
            int hand=elapsed/23200;
            int t=elapsed%23200;
            for(int i=0;i<3;i++) {
                int dt=t-3000-i*6000-((hand+member)%2)*560;
                if(dt< -730 || dt>990) continue;
                p={(member?-1.f:1.f)*(.38f-.2f*ease((dt+180.f)/480.f)),-.455f+.056f*i,.864f};
                weight=ease((dt+730.f)/630.f)*ease((990.f-dt)/650.f);
                break;
            }
        }
        goal=center+axis*p.x+across(axis)*p.y+Vec{0,0,p.z};
        return weight;
    }
    void draw(CardTable& m,Time now,bool close) const {
        m.absolute=false; m.count=0; m.center=center; m.axis=axis; m.seed=seed; m.started=born;
        if(kind==Activity::Cards) { m.build(now);return; }
        if(kind==Activity::Bench) {
            // Upholstered two-seat bench, with a gap behind the seated pelvis.
            m.box(0,0,.07f,1.25f,.34f,.30f,0x693d2e);
            m.box(0,-.375f,.33f,1.25f,.064f,.57f,0x593627);
            for(float sign:{-1.f,1.f}) {
                m.box(sign*.595f,.02f,.37f,.58f,.32f,seatTop-.37f,0x32887e);
                m.box(sign*.595f,-.315f,.455f,.58f,.06f,.40f,0x286960);
                m.box(sign*1.195f,0,.37f,.057f,.33f,.22f,0x844b36);
            }
            return;
        }
        if(kind==Activity::Party) {
            // Crate with a boombox, two crates to sit on, a cooler and empties.
            m.box(0,0,0,.31f,.24f,.40f,0x7a5230);
            for(int s:{-1,1}) m.box(0,.243f*s,.13f,.30f,.004f,.05f,0x4e331e);
            m.box(0,0,.40f,.33f,.078f,.235f,0x24262c);
            m.box(0,0,.660f,.20f,.012f,.014f,0x9a9ea4);
            for(int s:{-1,1}) m.box(.19f*s,0,.63f,.012f,.012f,.032f,0x9a9ea4);
            const float beat=now%480u<90u?.010f:0.f;
            for(int face:{-1,1}) {
                for(int s:{-1,1}) {
                    m.box(.205f*s,.080f*face,.435f-beat,.085f+beat,.004f,.165f+2*beat,0x767c85);
                    m.box(.205f*s,.084f*face,.480f,.034f,.004f,.072f,0x2c2f36);
                }
                m.box(0,.080f*face,.475f,.085f,.004f,.095f,0xc2c7ce);
                m.box(0,.084f*face,.500f,.050f,.003f,.040f,0x33363d);
            }
            const unsigned tint[]={0xb8402f,0x2f6f96,0x3f7d4b,0xa87a2a};
            for(int s:{-1,1}) {
                m.box((crateAt+hipsBack)*s,0,0,.215f,.215f,seatTop-.022f,tint[(seed>>(s+3))&3]);
                m.box((crateAt+hipsBack)*s,0,seatTop-.022f,.205f,.205f,.022f,0x3a3d42);
            }
            m.box(.10f,-.68f,0,.27f,.17f,.31f,0x2b66a8);
            m.box(.10f,-.68f,.31f,.28f,.18f,.055f,0xf0eee6);
            for(int i=0;i<4;i++) {
                const float x=-.42f+.19f*float(i)+.03f*float((seed>>i)&3),y=.52f+.07f*float((seed>>(i+4))&3);
                m.box(x,y,0,.029f,.029f,.13f,i%2?0x70401d:0x2f6b3a);
                m.box(x,y,.13f,.011f,.011f,.08f,i%2?0x70401d:0x2f6b3a);
            }
            return;
        }
        if(kind==Activity::Barrel) {
            auto hoop=[&](float low,float high,float a,float b,unsigned color) {
                Vec u{a,0,low},v{b,0,high};
                for(int k=1;k<=12;k++) {
                    const float r=k*.52359878f;
                    Vec x{a*std::cos(r),a*std::sin(r),low},y{b*std::cos(r),b*std::sin(r),high};
                    m.quad(u,x,y,v,k>5 && k<10?(color&0xfefefe)>>1:color);
                    u=x; v=y;
                }
            };
            hoop(0,.86f,.285f,.285f,0x7c4a2f);
            for(float z:{.02f,.29f,.57f,.83f}) hoop(z,z+.032f,.297f,.297f,0x5a3625);
            hoop(.80f,.80f,.28f,0,lit?0xb8431a:0x1d1a18);
            for(int i=0;i<3;i++) { // scrap wood sticking out
                const float r=float(i)*2.1f+float(seed&7)*.3f;
                m.box(.14f*std::cos(r),.14f*std::sin(r),.78f,.022f,.030f,.20f+.05f*float(i),0x8a6a45);
            }
            if(lit) for(int i=0;i<7;i++) {
                const float t=float(now+i*173u)*.001f;
                const float x=.15f*std::cos(i*.9f)+.03f*std::sin(t*7.1f+i),y=.15f*std::sin(i*.9f)+.03f*std::cos(t*6.3f+i);
                const float h=.20f+.17f*std::fabs(std::sin(t*5.7f+i*1.7f)),r=.062f;
                const unsigned color=i%3==0?0xffd45a:i%3==1?0xff9a2c:0xf2601c;
                m.quad({x-r,y,.80f},{x+r,y,.80f},{x+.012f,y,.80f+h},{x-.012f,y,.80f+h},color);
                m.quad({x,y-r,.80f},{x,y+r,.80f},{x,y+.012f,.80f+h},{x,y-.012f,.80f+h},color);
            }
            return;
        }
        m.furniture();
        if(kind==Activity::Chess) {
            ChessGame game;
            game.atTime(now-born,seed);
            game.draw(m,close);
            return;
        }
        // Open takeout box with eight wedges. Two are already in the diners' hands.
        m.box(0,0,.765f,.276f,.271f,.018f,0xc99663);
        for(float sign:{-1.f,1.f}) m.box(sign*.268f,0,.78f,.008f,.27f,.035f,0xdcb17c);
        m.box(0,-.267f,.78f,.259f,.008f,.035f,0xc69261);
        m.quad({-.268f,.266f,.78f},{.268f,.266f,.78f},{.268f,.568f,1.192f},{-.268f,.568f,1.192f},0xe1ba86);
        for(int i=0;i<8;++i) {
            if(i==0 || i==4) continue;
            float a=i*.78539816f;
            Vec edge{std::cos(a),std::sin(a),0};
            auto point=[&](float x,float y,float h){return edge*x+across(edge)*y+Vec{0,0,h};};
            m.quad(point(.016f,-.005f,.793f),point(.205f,-.081f,.793f),point(.205f,.081f,.793f),point(.016f,.005f,.793f),0xffc756);
            m.quad(point(.204f,-.083f,.793f),point(.227f,-.092f,.812f),point(.227f,.092f,.812f),point(.204f,.083f,.793f),0xbc5e29);
            for(int k=0;k<3;k++) {
                Vec p=point(k?.16f:.096f,k==1?-.035f:k==2?.035f:0,.795f);
                m.panel(p.x,p.y,p.z,.016f,.016f,0xb13021);
            }
        }
        for(int side:{-1,1}) {
            float x=side*.33f,y=.26f*side;
            m.box(x,y,.768f,.035f,.035f,.12f,side==1?0xc83235:0x1e7793);
            m.panel(x,y,.891f,.034f,.034f,0xd6d6cd);
            m.panel(x,y+.01f,.893f,.009f,.012f,0x3c3532);
            m.panel(.36f*side,-y,.767f,.071f,.09f,0xf2e4bf);
        }
    }
};
inline Furnishing estateFurniture[3]{};
inline Furnishing cornerSets[3]{};
} // namespace wz
