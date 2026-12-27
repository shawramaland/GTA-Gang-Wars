// A street with parked cars, men with a body and a walking speed, bullets with
// a chance to hit. Checks what a crew does once the shooting starts.
#include "../View.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
using namespace wz;
struct Man { Vec p{},goal{}; int target=-1,type=0,gun=0; bool alive=true,held=false,run=false,walk=false; float hp=100; Time duckTill=0,burst=0; };
struct Box { Vec c; float x,y,top; };
Random dice{77};
struct Field {
    Man men[capacity]{}; int n=0; Time now=0; std::vector<Box> cars; std::string last;
    int deaths=0; double inCover=0,manTime=0,strolling=0,gap=0,gaps=0;
    static bool hits(Vec a,Vec b,const Box& c) {
        float lo=0,hi=1; const Vec d=b-a;
        const float mn[3]={c.c.x-c.x,c.c.y-c.y,0},mx[3]={c.c.x+c.x,c.c.y+c.y,c.top},o[3]={a.x,a.y,a.z},v[3]={d.x,d.y,d.z};
        for(int k=0;k<3;++k) {
            if(std::fabs(v[k])<1e-6f) { if(o[k]<mn[k] || o[k]>mx[k]) return false; continue; }
            float p=(mn[k]-o[k])/v[k],q=(mx[k]-o[k])/v[k]; if(p>q) std::swap(p,q);
            lo=std::max(lo,p); hi=std::min(hi,q); if(lo>hi) return false;
        }
        return true;
    }
    bool lane(Vec a,Vec b) const { for(auto& c:cars) if(hits(a,b,c)) return false; return true; }
    bool visible(Vec,Vec) const { return true; }
    bool stand(Vec& p) const {
        p.z=1.f; if(std::fabs(p.x)>45 || std::fabs(p.y)>45) return false;
        for(auto& c:cars) if(std::fabs(p.x-c.c.x)<c.x+.8f && std::fabs(p.y-c.c.y)<c.y+.8f) return false;
        return true;
    }
    int parked(Vec c,float r,Vec* out,int most) const { int n=0; for(auto& b:cars) if(n<most && square(b.c-c)<r*r) out[n++]=b.c; return n; }
    bool concealed(Vec,float) const { return true; }
    bool street(Vec p,Vec& m) const { m=p; m.z=1; return true; }
    bool room(int) const { return true; } bool ready(const Fight&) const { return true; } bool available(Spec) const { return true; }
    void wave(const Fight&,int) {}
    void log(const char* s) { last=s; } void diagnose(const Fight&) {} void report(const Fight&) {}
    Man& at(const Actor& a) { assert(a.id.ref>=0 && a.id.ref<n); return men[a.id.ref]; }
    Identity spawn(Spec s,Vec p) { assert(n<capacity); men[n]=Man{}; men[n].p=men[n].goal=p; men[n].type=s.type; return {men+n,n++}; }
    void undo(const Actor& a) { at(a).alive=false; }
    bool live(const Actor& a) { return at(a).alive; } bool same(const Actor&) { return true; } bool canAct(const Actor& a) { return at(a).alive; }
    Vec position(const Actor& a) { return at(a).p; } float hp(const Actor& a) { return at(a).hp; }
    void equip(const Actor& a) { at(a).gun=a.spec.gun; } void unarmed(const Actor&) {} void draw(const Actor&) {} void face(const Actor&,Vec) {} void stay(const Actor&) {}
    void heed(const Actor&,bool) {} void taunt(const Actor&,int) {} void prime(const Actor&,int,int) {} bool hostile(const Actor&) { return false; }
    void hold(const Actor& a,bool on) { at(a).held=on; }
    void attack(const Actor& a,const Actor& b) { assert(live(a) && live(b)); auto& m=at(a); m.target=b.id.ref; m.run=m.walk=false; }
    bool engaged(const Actor& a,const Actor& b) { return at(a).target==b.id.ref; }
    void move(const Actor& a,Vec p) { auto& m=at(a); assert(!m.held); m.goal=p; m.run=true; m.walk=false; m.target=-1; }
    void walk(const Actor& a,Vec p) { auto& m=at(a); m.goal=p; m.walk=true; m.run=false; m.target=-1; }
    bool running(const Actor& a) { return at(a).run; }
    void cancelMove(const Actor& a) { auto& m=at(a); m.run=m.walk=false; m.target=-1; }
    void duck(const Actor& a,int ms) { at(a).duckTill=now+ms; }
    void flee(const Actor& a,const Actor&) { auto& m=at(a); assert(!m.held); m.target=-1; }
    void standDown(const Actor& a) { cancelMove(a); }
    bool walking(const Actor& a) { return at(a).walk; }
    void tick(float dt,bool war) {
        now+=Time(dt*1000);
        for(int i=0;i<n;++i) {
            auto& m=men[i]; if(!m.alive) continue;
            const auto step=[&](Vec to,float v) { Vec d=to-m.p; d.z=0; const float l=std::sqrt(square(d)); if(l<.2f) return true; Vec q=m.p+d*(std::min(l,v*dt)/l); if(!stand(q)) q=m.p+across(unit(d))*(v*dt); if(stand(q)) m.p=q; return false; };
            if(m.run && step(m.goal,5.4f)) m.run=false;
            if(m.walk && step(m.goal,1.5f)) m.walk=false;
            if(!war) continue;
            manTime+=dt;
            if(m.target<0 || !men[m.target].alive) continue;
            auto& e=men[m.target]; const float dist=std::sqrt(square(e.p-m.p));
            gap+=dist*dt; gaps+=dt;
            bool safe=!lane(m.p-Vec{0,0,.45f},e.p-Vec{0,0,.45f}); inCover+=safe*dt;
            if(!m.held && dist>4.f) { step(e.p,1.5f); strolling+=dt; }
            if(m.duckTill>now) continue;
            if(!m.burst) m.burst=now+900+dice.roll(900);
            if(now>m.burst && m.held) { m.duckTill=now+1000+dice.roll(1500); m.burst=0; continue; }
            if(!lane(m.p+Vec{0,0,.55f},e.p+Vec{0,0,.4f})) continue;
            const bool hidden=e.duckTill>now && !lane(m.p+Vec{0,0,.55f},e.p-Vec{0,0,.45f});
            if(hidden) continue;
            const float chance=(lane(m.p+Vec{0,0,.55f},e.p-Vec{0,0,.45f})?.55f:.26f)*std::clamp(1.3f-dist*.035f,.25f,1.f)*(e.run?.55f:1.f);
            if(dice.roll(1000)<int(chance*dt*1000)) { e.hp-=22; if(e.hp<=0) { e.alive=false; ++deaths; } }
        }
    }
};
int main() {
    double sum[2][8]{}; int fights[2]{},withCars=0,found=0,dull=0; double longest=0;
    for(int mode=0;mode<2;++mode) for(int k=1;k<=60;++k) {
        Director d{}; d.rng.state=k*7717u; d.cfg.tactics=mode; d.cfg.backOff=0; d.cfg.driveChance=0;
        if(!mode) d.cfg.activeLimit=12;
        Field f; dice.state=k*91u;
        const int parked=k%4*4;                                  // none, some, many
        for(int c=0;c<parked;++c) f.cars.push_back({{dice.jitter(20),dice.jitter(22)+6,0},dice.roll(2)?1.f:2.4f,dice.roll(2)?2.4f:1.f,1.38f});
        for(auto& c:f.cars) c.y=c.x>2?1.f:2.4f;
        Frame fr{{0,-14,1},{0,1,0},false,true,true,false};
        int far_=0,flanks=0,falls=0,bounds=0,cover=0,posts=0; double t0=0,t1=0; int most=0;
        for(int s=0;s<150*20 && !(d.state==State::Idle && s>200);++s) {
            const bool war=d.state==State::Active && d.fight.stage==Stage::War;
            d.tick(f,f.now+1000,fr); fr.request=false;
            f.tick(.05f,war);
            if(war) { if(!t0) t0=f.now; t1=f.now; int a=0; for(int i=0;i<f.n;++i) a+=f.men[i].alive; most=std::max(most,a); }
            if(d.state==State::Active) { flanks=d.fight.flanks; falls=d.fight.falls; bounds=d.fight.bounds; cover=0; for(int i=0;i<d.fight.postCount;++i) cover+=d.fight.posts[i].cover; posts=d.fight.postCount; }
            (void)far_;
        }
        assert(t0>0 && d.state==State::Idle);
        for(int i=0;i<f.n;++i) if(f.men[i].alive) assert(!f.men[i].held);   // nobody is left rooted to the spot
        const double v[8]={(t1-t0)/1000,f.inCover/f.manTime,f.strolling/f.manTime,f.gap/f.gaps,double(flanks),double(falls),double(bounds),double(most)};
        for(int j=0;j<8;++j) sum[mode][j]+=v[j];
        ++fights[mode];
        if(mode) { assert(posts>=4); if(parked>=8) { ++withCars; found+=cover>=1; } longest=std::max(longest,v[0]); if(f.deaths<4) ++dull; }
    }
    for(int m=0;m<2;++m) {
        for(auto& v:sum[m]) v/=fights[m];
        std::printf("%s: %.0f s, in cover %.0f%%, strolling at the enemy %.0f%%, distance %.1f m, flanks %.1f, fell back %.1f, bounds %.1f, alive at once %.1f\n",m?"v0.13":"old  ",sum[m][0],sum[m][1]*100,sum[m][2]*100,sum[m][3],sum[m][4],sum[m][5],sum[m][6],sum[m][7]);
    }
    assert(sum[1][2]<.12 && sum[0][2]>.3 && sum[1][1]>sum[0][1] && sum[1][4]>1 && sum[1][6]>1 && sum[1][0]>20 && sum[1][0]<100);
    std::printf("cover found in %d of %d streets with cars, longest fight %.0f s, dull fights %d\n",found,withCars,longest,dull);
    assert(found>=withCars*9/10 && dull<=3);
    std::puts("OK: cover, flanks, bounds and falling back");
}
