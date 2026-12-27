// v0.19: the player against the owners of a block. Same street as cover.cpp,
// with the player and his men in it as targets nobody gives orders to.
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
    Man men[120]{}; int n=0; Time now=0; std::vector<Box> cars; std::string last;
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
    Vec eye{},look{0,1,0}; bool open_=false;
    bool concealed(Vec p,float) const { if(open_) return false; const Vec d=p-eye; return dot(unit(d),look)<.62f || square(d)>42.f*42.f; }
    bool street(Vec p,Vec& m) const { m=p; m.z=1; return true; }
    bool room(int) const { return true; } bool ready(const Fight&) const { return true; } bool available(Spec) const { return true; }
    int told=0; void wave(const Fight&,int n_) { ++told; assert(n_>=1 && n_<=2); }
    void log(const char* s) { last=s; } void diagnose(const Fight&) {} void report(const Fight&) {}
    Man& at(const Actor& a) { assert(a.id.ref>=0 && a.id.ref<n); return men[a.id.ref]; }
    int spawnedInView=0;
    Identity spawn(Spec s,Vec p) { assert(n<120); spawnedInView+=!concealed(p,1.15f); men[n]=Man{}; men[n].p=men[n].goal=p; men[n].type=s.type; return {men+n,n++}; }
    void undo(const Actor& a) { at(a).alive=false; }
    bool live(const Actor& a) { return at(a).alive; } bool same(const Actor&) { return true; } bool canAct(const Actor& a) { return at(a).alive; }
    Vec position(const Actor& a) { return at(a).p; } float hp(const Actor& a) { return at(a).hp; }
    void equip(const Actor& a) { at(a).gun=a.spec.gun; } void unarmed(const Actor&) {} void draw(const Actor&) {} void face(const Actor&,Vec) {} void stay(const Actor&) {}
    void heed(const Actor&,bool) {} void taunt(const Actor&,int) {} void prime(const Actor&,int,int) {} bool hostile(const Actor&) { return false; }
    void hold(const Actor& a,bool on) { at(a).held=on; }
    void attack(const Actor& a,const Actor& b) { assert(!a.guest && live(a) && live(b)); auto& m=at(a); m.target=b.id.ref; m.run=m.walk=false; }
    bool engaged(const Actor& a,const Actor& b) { return at(a).target==b.id.ref; }
    void move(const Actor& a,Vec p) { assert(!a.guest); auto& m=at(a); assert(!m.held); m.goal=p; m.run=true; m.walk=false; m.target=-1; }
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
            if(!m.held && dist>4.f && i>3) { step(e.p,1.5f); strolling+=dt; }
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
// The same street, with the three men a gang sends after somebody it hates.
int battles(bool sent) {
    int won=0,lost=0,left=0,games=0,waves=0,most=0,views=0,carloads=0; double length=0,cover=0,men=0,longest=0;
    for(int k=1;k<=(sent?80:160);++k) {
        Director d{}; d.rng.state=k*5531u; d.cfg.automatic=false;
        Field f; dice.state=k*73u;
        for(int c=0;c<k%4*4;++c) f.cars.push_back({{dice.jitter(26),dice.jitter(26),0},dice.roll(2)?1.f:2.4f,dice.roll(2)?2.4f:1.f,1.38f});
        for(auto& c:f.cars) c.y=c.x>2?1.f:2.4f;
        // Man 0 is the player, 1-3 his men.
        Vec start{0,0,1}; while(!f.stand(start)) start=start+Vec{1,0,0};
        const int soldiers=k%4;
        Actor team[4]{};
        for(int i=0;i<=soldiers;++i) { Vec p=start+Vec{float(i)*1.4f,-1.f,0}; f.stand(p); f.men[i]=Man{}; f.men[i].p=f.men[i].goal=p; f.men[i].held=true; f.men[i].type=i?13:0; f.men[i].hp=i?200.f:200.f+130.f*float(k%3); team[i].id={f.men+i,i}; team[i].spec={i?13:0,95,uzi}; team[i].guest=true; }
        f.n=soldiers+1;
        const Crew host{"Rivals",8,85};
        Frame fr{start,{0,1,0},false,true,false,false}; fr.raid=&host; fr.posse=sent?3:0;
        const bool runs=k%10==0;            // sometimes he just drives off
        bool seen=false; double from=0; int peak=0,riders=0;
        for(int s=0;s<20*420;++s) {
            const bool war=d.state==State::Active;
            if(war) {
                Actor alive[4]; int n=0; for(int i=1;i<=soldiers;++i) if(f.men[i].alive) alive[n++]=team[i];
                assert(d.fight.raid); d.fight.guests(alive,n,team[0]);
            }
            // Every other time a carload of two gets out in the first wave.
            if(war && k%2 && !riders && (sent || d.fight.wave==0) && f.now>from+3500) {
                for(int j=0;j<2;++j) {
                    Vec p=f.men[0].p+Vec{j?17.f:-17.f,9.f,0}; int tries=0; while(!f.stand(p) && ++tries<30) p=p+Vec{1,0,0};
                    const int seenBefore=f.spawnedInView; Actor a{}; a.spec={8,85,uzi}; a.id=f.spawn(a.spec,p); f.spawnedInView=seenBefore;
                    d.fight.relief=0; d.fight.backup=false; const int at_=d.fight.total(); d.fight.actors[at_]=a; d.fight.spots[at_]=p; ++d.fight.reinforcements; ++riders;
                }
                ++carloads;
            }
            fr.player=f.eye=f.men[0].p;
            d.tick(f,f.now+1000,fr); fr.raid=nullptr;
            if(d.state==State::Active && !seen) { seen=true; from=f.now; assert(d.fight.raid); }
            // He and his men shoot the nearest one they see.
            for(int i=0;i<=soldiers;++i) if(f.men[i].alive) {
                float best=1e9f; f.men[i].target=-1;
                for(int j=4>f.n?f.n:soldiers+1;j<f.n;++j) if(f.men[j].alive) { const float q=square(f.men[j].p-f.men[i].p); if(q<best) { best=q; f.men[i].target=j; } }
                if(!i && f.men[0].target>=0) f.look=unit(f.men[f.men[0].target].p-f.men[0].p);
            }
            if(runs && seen && f.now>from+9000) { f.men[0].p.x+=.9f; }
            // A player aims and moves better than the street does.
            if(war && f.men[0].alive && f.men[0].target>=0) {
                auto& e=f.men[f.men[0].target];
                if(f.lane(f.men[0].p+Vec{0,0,.55f},e.p+Vec{0,0,.4f}) && (e.duckTill<f.now || f.lane(f.men[0].p+Vec{0,0,.55f},e.p-Vec{0,0,.45f})) && dice.roll(1000)<18+(k%5)*16) { e.hp-=30; if(e.hp<=0) { e.alive=false; ++f.deaths; } }
            }
            fr.forward=f.look;
            f.tick(.05f,war);
            if(war) {
                int up=0; for(int j=soldiers+1;j<f.n;++j) up+=f.men[j].alive;
                peak=std::max(peak,up);
                for(int i=0;i<soldiers+1;++i) assert(!f.men[i].run && !f.men[i].walk);     // never ordered about
            }
            if(seen && !f.men[0].alive) { fr.allowed=false; d.tick(f,f.now+1000,fr); break; }
            if(seen && d.state==State::Idle) break;
        }
        assert(seen);
        if(d.state!=State::Idle) std::printf("stuck k=%d wave %d sent %d/%d stalled %d\n",k,d.fight.wave,d.fight.sent[0],d.fight.quota(),d.fight.stalled);
        assert(d.state==State::Idle);
        ++games; most=std::max(most,peak); views+=f.spawnedInView;
        assert(peak<=d.fight.liveLimit+riders);
        const double secs=(f.now-from)/1000.;
        for(int j=soldiers+1;j<f.n;++j) if(f.men[j].alive) assert(!f.men[j].held);
        // Nobody who came in the car is forgotten: no win while one of them still fights.
        if(d.fight.won) for(int j=soldiers+1;j<f.n;++j) assert(!f.men[j].alive || square(f.men[j].p-f.men[0].p)>60.f*60.f);
        if(d.fight.won) { ++won; assert(d.fight.wave==2 && d.fight.sent[0]==d.fight.quota() && d.fight.quota()==(sent?3:d.cfg.raidSize) && f.told==(sent?0:2) && d.fight.hit==sent); length+=secs; longest=std::max(longest,secs); cover+=f.inCover/f.manTime; men+=f.n-soldiers-1; }
        else if(runs) ++left; else ++lost;
        waves+=d.fight.wave+1;
    }
    std::printf("%d wars: won %d, killed %d, drove off %d; a win takes %.0f s (longest %.0f), rivals in cover %.0f%%, at most %d at once, spawned in view %d\n",games,won,lost,left,length/won,longest,cover/won*100,most,views);
    if(sent) { assert(won>=40 && !views && most<=5 && longest<200); return 0; }
    assert(won>=60 && lost>=10 && left>=10 && !views && most<=9 && carloads>40 && longest<330);
    return 0;
}
int main() {
    battles(false); battles(true);
    // Weapons get better, and nobody with a rifle comes in the first wave.
    for(int k=1;k<=50;++k) {
        Random r{k*77u}; Settings c{}; c.raidSize=6+k%18; Fight b{}; b.planRaid(r,c,100,{"Rivals",7,83});
        assert(b.count<=capacity-2 && b.side()>=Fight::maxGuests && b.waveSize[0]+b.waveSize[1]+b.waveSize[2]==c.raidSize && b.waveSize[2]>=b.waveSize[0]);
        int smg[3]{},heavy=0;
        for(int i=0;i<c.raidSize;++i) { const int w=i<b.waveSize[0]?0:i<b.waveSize[0]+b.waveSize[1]?1:2; smg[w]+=b.actors[i].spec.gun==uzi; if(b.actors[i].spec.gun==rifle) { assert(w==2); ++heavy; } }
        assert(smg[0]==1 && heavy>=1);
        b.planRaid(r,[&]{ c.rifles=0; return c; }(),100,{"Rivals",7,83});
        for(int i=0;i<c.raidSize;++i) assert(b.actors[i].spec.gun!=rifle);
    }
    {
        // Everything in plain view: nobody ever pops up in front of him.
        Director d{}; d.rng.state=5u; Field f; f.open_=true; const Crew host{"Rivals",8,85};
        Frame fr{{0,0,1},{0,1,0},false,true,false,false}; fr.raid=&host;
        for(int s=0;s<20*30;++s) { d.tick(f,1000+s*50,fr); fr.raid=nullptr; }
        assert(d.state==State::Idle && !f.n);
    }
    std::puts("OK: three waves, better guns each time, soldiers and player only as targets");
}
