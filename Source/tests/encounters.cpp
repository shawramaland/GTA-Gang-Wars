// Exercise the actual encounter director with a minimal substitute for the game.
#include "../View.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
using namespace wz;
struct FakePed {
    Vec pos{};
    int type{}, weapon{}, target=-1;
    bool alive=true, owned=true;
};
struct Street {
    FakePed peds[capacity]{};
    int issued{}, armed{}, stopped{}, spawned{}, rollback{}, fail=-1;
    bool loaded=true, roomLeft=true, obstructed=false, walls=false, noRoad=false, hidden=false;
    std::string last;
    int recovering=-1, triggers=0, manual=0, scheduled=0;
    bool exposed=false, camera=true;
    Vec eye{0,-4,2}, forward{0,1,0};
    bool concealed(Vec p,float r) {
        if(exposed) return false;
        if(!camera || hidden) return true;
        Vec d=p-eye;
        float z=dot(forward,d);
        if(z<.1f) return true;
        return outsideFrame({960+960*dot(across(forward),d)/z,540,z},1920,1080,r);
    }
    void log(const char* msg) {
        if(!std::strncmp(msg,"Automatic encounter",19)) ++scheduled;
        if(!std::strcmp(msg,"Manual request")) ++manual;
        last=msg;
    }
    void diagnose(const Fight&) {}
    bool canAct(const Actor& a) { return a.id.ref!=recovering; }
    void report(const Fight& b) {
        ++triggers;
        assert(b.sent[0]==1 && b.sent[1]==1 && b.mobilizing);
        assert(armed==spawned && b.entryChecks>=2);
    }
    bool ready(const Fight&) { return loaded; }
    bool room(int) { return roomLeft; }
    bool street(Vec p,Vec& mid) { mid=p; return !noRoad; }
    bool stand(Vec& p) { p.z=1.f; return !obstructed; }
    int parked(Vec,float,Vec*,int) { return 0; }
    int wavesTold=0; void wave(const Fight&,int) { ++wavesTold; }
    bool visible(Vec,Vec) { return !hidden; }
    bool lane(Vec,Vec) { return !walls; }
    Identity spawn(Spec s,Vec v) {
        assert(concealed(v,1.15f));
        if(spawned==fail) return {};
        assert(spawned<capacity);
        int i=spawned++;
        peds[i]={v,s.type};
        return {peds+i,i};
    }
    FakePed& get(const Actor& a) {
        assert(a.id.ref>=0 && a.id.ref<spawned && a.id.ptr==peds+a.id.ref);
        return peds[a.id.ref];
    }
    bool live(const Actor& a) { return get(a).alive && get(a).owned; }
    Vec position(const Actor& a) { assert(live(a)); return get(a).pos; }
    void equip(const Actor& a) { assert(live(a)); get(a).weapon=a.spec.gun; ++armed; }
    void undo(const Actor& a) { get(a).owned=false; ++rollback; }
    bool engaged(const Actor& a,const Actor& b) { assert(live(a)); return get(a).target==b.id.ref; }
    void attack(const Actor& a,const Actor& b) {
        assert(live(a) && live(b) && get(a).type!=get(b).type);
        assert(get(a).weapon!=0);
        get(a).target=b.id.ref;
        ++issued;
    }
    int moves=0,ducks=0,escapes=0;
    float health=100;
    bool available(Spec) { return loaded; }
    float hp(const Actor&) { return health; }
    void move(const Actor& a,Vec pos) { ++moves; get(a).pos=pos; get(a).target=-2; }
    void walk(const Actor& a,Vec p) { move(a,p); }
    int taunts=0,drawn=0,holstered=0,hostileRef=-1;
    bool same(const Actor& a) { return get(a).owned; }
    void face(const Actor&,Vec) {}
    void prime(const Actor&,int,int) {}
    void draw(const Actor& a) { assert(live(a)); ++drawn; }
    void unarmed(const Actor& a) { assert(live(a)); ++holstered; }
    void stay(const Actor& a) { assert(live(a)); }
    int calmed=0;
    void heed(const Actor& a,bool on) { assert(live(a)); calmed+=on?-1:1; assert(calmed>=0); }
    void taunt(const Actor& a,int ms) { assert(live(a) && ms>0); ++taunts; }
    bool hostile(const Actor& a) { return a.id.ref==hostileRef; }
    bool walking(const Actor& a) { return running(a); }
    bool running(const Actor& a) { return get(a).target==-2; }
    void cancelMove(const Actor& a) { get(a).target=-1; }
    void duck(const Actor&,int) { ++ducks; }
    int holds=0;
    void hold(const Actor& a,bool on) { assert(live(a)); holds+=on?1:-1; assert(holds>=0); }
    void flee(const Actor& a,const Actor&) { ++escapes; get(a).target=-1; }
    void standDown(const Actor& a) { assert(live(a)); get(a).target=-1; ++stopped; }
};
struct Boulevard : Street {
    bool street(Vec p,Vec& mid) { mid=p; mid.x=p.x*.37f; return std::fabs(p.x)<17.f; }
    bool stand(Vec& p) { p.z=1.f; return std::fabs(p.x)<7.f; }
};
Frame freeRoam{{0,0,1},{0,1,0},false,true,false,false};
// Shoot-on-arrival rules with the old timing. BuildUp=0 must keep working.
Director legacy() {
    Director d{};
    auto& c=d.cfg;
    c.initial=6; c.minGap=18; c.maxGap=34; c.localGap=38; c.blockDistance=135; c.duration=90;
    c.buildUp=0; c.activeLimit=12;
    return d;
}
Director baseline() {
    Director d=legacy();
    d.cfg.varied=d.cfg.tactics=false; d.cfg.reserves=0; d.cfg.size=4;
    d.cfg.reinforcements=d.cfg.driveChance=0;
    return d;
}
void run(Director& d, Street& s, Frame f, Time start, Time span) {
    for(Time t=0;t<=span;t+=50) {
        int before=s.spawned;
        d.tick(s,start+t,f);
        f.request=f.toggle=f.car=false;
        assert(s.spawned-before<=4); // two entries plus two possible emergency arrivals
    }
}
int main() {
    assert(!outsideFrame({10,0,18},1920,1080,1.f));
    assert(outsideFrame({-500,0,24},1920,1080,1.f));
    assert(!outsideFrame({-500,0,24},1920,1080,4.f));
    assert(!blockedView({0,0,1},{0,20,1},1.f,[](Vec,Vec b){return b.x>.4f;}));
    assert(blockedView({0,0,1},{0,20,1},1.f,[](Vec,Vec){return false;}));
    for(int k=1;k<=600;++k) {
        Director d=legacy();
        d.rng.state=1013923*k;
        Street s{};
        Frame f=freeRoam;
        f.forward={std::cos(.123f*k),std::sin(.123f*k),0};
        s.forward=f.forward;
        s.eye=f.player-f.forward*4.f+Vec{0,0,1.f};
        f.driving=k%2;
        run(d,s,f,0,5950);
        assert(s.spawned==0);
        run(d,s,f,6000,16000);
        assert(d.state==State::Active && s.scheduled==1 && !s.manual);
        auto& b=d.fight;
        assert(b.opening>=10 && b.opening<=12);
        assert(s.spawned==b.opening*2 && s.armed==s.spawned && s.issued>=s.spawned);
        assert(b.peak[0]==b.opening && b.peak[1]==b.opening);
        assert(b.sent[0]==b.opening && b.sent[1]==b.opening);
        assert(square(b.gates[0]-b.gates[1])>=49);
        for(int i=0;i<b.count;++i) {
            auto a=b.actors[i];
            if(!a.id.ptr) continue;
            assert(a.target>=0 && b.team(i)!=b.team(a.target));
        }
    }
    for(int k=1;k<=60;++k) {
        // v0.9: nobody sets up a street war for someone driving past it.
        Director d=legacy(); d.rng.state=77771*k;
        Street s{};
        Frame f=freeRoam; f.driving=true;
        s.hidden=true;
        Time t=0;
        const auto drive=[&](float metresPerSecond,Time span) {
            for(Time end=t+span;t<end;t+=50) { f.player.y+=metresPerSecond*.05f; s.eye=f.player-f.forward*4.f+Vec{0,0,1.f}; d.tick(s,t,f); f.request=false; }
        };
        drive(18.f,60000);
        assert(d.state==State::Idle && !s.scheduled && !s.spawned && d.passing);
        // The overdue war starts soon after slowing down, and both crews get there.
        drive(2.f,6000);
        assert(s.scheduled==1 && d.state==State::Active && s.spawned>=2);
        drive(0.f,14000);
        assert(d.fight.sent[0]>=d.fight.opening && d.fight.sent[1]>=d.fight.opening);
    }
    {
        // A key works at any speed, 0 restores the old rule, a teleport is not speed.
        Director d=legacy(); Street s{}; s.hidden=true; Frame f=freeRoam; Time t=0;
        for(;t<9000;t+=50) { f.player.y+=1.f; f.request=t==4000; d.tick(s,t,f); }
        assert(s.manual==1 && s.spawned>=2);
        Director old=legacy(); old.cfg.slowSpeed=0; Street q{}; q.hidden=true; f=freeRoam;
        for(t=0;t<9000;t+=50) { f.player.y+=1.f; old.tick(q,t,f); }
        assert(q.scheduled==1);
        Director jump=legacy(); Street j{}; f=freeRoam;
        for(t=0;t<5000;t+=50) { if(t==2500) f.player.x+=900.f; jump.tick(j,t,f); assert(!jump.tooFast()); }
    }
    {
        // Drive 80 m off while the crews are arriving, come back: they keep arriving.
        Director d=legacy(); d.rng.state=4243; Street s{}; s.hidden=true; Frame f=freeRoam; Time t=0;
        f.request=true;
        for(;t<20000 && !(d.state==State::Active && s.spawned>=6);t+=50) { d.tick(s,t,f); f.request=false; }
        assert(d.state==State::Active && !d.fight.openingDone());
        const Vec home=f.player; const int before=s.spawned;
        f.player=d.fight.center+Vec{80,0,0}; for(Time e=t+5000;t<e;t+=50) d.tick(s,t,f);
        assert(d.state==State::Active && s.spawned==before && d.fight.mobilizing);
        f.player=home; for(Time e=t+12000;t<e;t+=50) d.tick(s,t,f);
        assert(d.fight.openingDone() && s.spawned>before);
    }
    {
        // Turning toward the entrance suspends creation, then clearing it permits fresh arrivals.
        Director d=baseline(); Street s{};
        Frame f=freeRoam; f.request=true;
        for(Time t=0;t<=3000 && !s.spawned;t+=100) { d.tick(s,t,f); f.request=false; }
        assert(s.spawned==2);
        s.exposed=true;
        run(d,s,f,3100,3000);
        assert(s.spawned==2 && d.fight.stalled>0);
        s.exposed=false;
        run(d,s,f,6200,6300);
        assert(s.spawned==8 && !d.fight.mobilizing);
        s.peds[0].alive=false;
        s.peds[1].owned=false;
        run(d,s,f,12600,1100);
        for(int i=0;i<8;++i) {
            const auto& a=d.fight.actors[i];
            if(s.live(a)) assert(a.target>=0 && s.live(d.fight.actors[a.target]));
        }
        f.allowed=false;
        d.tick(s,13900,f);
        assert(d.state==State::Idle && s.stopped==6);
    }
    for(int k=0;k<7;++k) {
        Street s{};
        s.loaded=k!=0; s.noRoad=k==1; s.obstructed=k==2; s.walls=k==3;
        s.exposed=k==4; s.roomLeft=k!=5;
        if(k==6) s.fail=1;
        Director d=baseline(); d.cfg.automatic=false;
        Frame f=freeRoam; f.request=true;
        run(d,s,f,0,9200);
        assert(d.state==State::Idle && !s.issued && !s.armed);
        assert(s.rollback==s.spawned && s.rollback==(k==6?1:0));
    }
    {
        Director d=baseline(); Street s{};
        Frame f=freeRoam;
        f.request=true;
        run(d,s,f,0,4800);
        f.request=false;
        for(int i=0;i<8;++i) s.peds[i].alive=false;
        run(d,s,f,4850,2300);
        assert(d.state==State::Idle && s.scheduled==0);
        run(d,s,f,7200,9500);
        assert(d.state==State::Active && s.scheduled==1 && s.manual==1);
        for(int i=0;i<s.spawned;++i) s.peds[i].alive=false;
        run(d,s,f,16750,12500);
        assert(d.state==State::Idle && s.scheduled==1);
        f.player.x=170; s.eye.x+=170;
        run(d,s,f,29300,4500);
        assert(s.scheduled==2 && d.state==State::Active);
    }
    {
        Director d=baseline(); d.cfg.reinforcements=100; d.cfg.tactics=true;
        Street s{}; Frame f=freeRoam;
        f.request=true;
        run(d,s,f,1000,5000); f.request=false;
        s.peds[d.fight.actors[0].id.ref].alive=false;
        s.peds[d.fight.actors[1].id.ref].alive=false;
        run(d,s,f,6100,11500);
        assert(s.spawned==8+d.fight.reinforcements && d.fight.reinforcements>=1 && d.fight.reinforcements<=2 && s.moves>0 && s.ducks>0);
        f.toggle=true;
        d.tick(s,18100,f);
        assert(d.state==State::Idle && !d.cfg.enabled);
    }
    {
        Director d=legacy(); Street s{}; Frame f=freeRoam;
        d.cfg.reinforcements=0; d.cfg.varied=false;
        d.cfg.activeLimit=d.cfg.size=16; d.cfg.reserves=8;
        f.request=f.car=true;
        run(d,s,f,0,12400);
        assert(d.fight.driveBy && d.fight.carKey && s.spawned==32);
        for(int i=0;i<32;++i) s.peds[i].alive=false;
        f.request=f.car=false;
        run(d,s,f,12500,16700);
        assert(s.spawned==48 && d.state==State::Active);
        assert(d.fight.total()<=capacity);
    }
    {
        Director d=baseline(); Street s{}; Frame f=freeRoam;
        Time from=std::numeric_limits<Time>::max()-4000;
        f.allowed=false; f.request=true;
        d.tick(s,from,f); assert(!s.spawned);
        f.allowed=true; f.request=false;
        run(d,s,f,from+50,10400);
        assert(d.state==State::Active && s.spawned==8);
        f.player.y+=200;
        d.tick(s,from+11000,f);
        assert(d.state==State::Idle);
    }
    for(int k=1;k<=80;++k) {
        // Long straight road, both sidewalks initially inside the camera view.
        Director d=legacy(); d.rng.state=k*6781u;
        Boulevard s{};
        Frame f=freeRoam; f.driving=k%2;
        for(Time t=0;t<19000;t+=50) d.tick(s,t,f);
        assert(s.triggers==1 && !s.manual && s.spawned>=18);
    }
    {
        Director d=legacy(); Street s{};
        Frame f=freeRoam;
        d.cfg.activeLimit=6; d.cfg.reinforcements=0;
        run(d,s,f,0,16000);
        assert(s.spawned==12);
        s.peds[d.fight.actors[0].id.ref].alive=false;
        run(d,s,f,16050,4000);
        assert(s.spawned==13 && d.fight.peak[0]==6);
    }
    {
        Director d=baseline(); Street s{};
        Frame f=freeRoam;
        f.handInProgress=true;
        run(d,s,f,0,14500);
        assert(d.state==State::Idle && !s.spawned);
        f.request=true;
        run(d,s,f,14550,2100);
        assert(d.state==State::Active && s.spawned>0);
    }
    {
        Director d=baseline(); Street s{};
        Settings cfg{};
        cfg.driveChance=cfg.rideChance=cfg.reinforcements=100;
        d.fight.plan(d.rng,cfg,false,1,-1);
        assert(d.fight.driveBy && d.fight.transport && !d.fight.faceOff);
        auto& b=d.fight;
        b.gates[0]={-15,-18,1}; b.gates[1]={15,-18,1};
        b.rally[0]={-10,-15,1}; b.rally[1]={10,-15,1};
        b.center={0,-15,1}; b.axis={1,0,0};
        b.inward[0]={1,0,0}; b.inward[1]={-1,0,0};
        assert(b.start(s,1));
        b.arrival[1]=15000;
        for(Time t=200;t<11000;t+=150) b.deploy(s,t,freeRoam.player);
        assert(b.sent[0]==3 && b.sent[1]==1);
    }
    // v0.10: standoff, waves, rout and aftermath.
    int cooled=0,ran=0;
    for(int k=1;k<=300;++k) {
        Director d{}; d.rng.state=90121u*k;
        Street s{}; s.hidden=true;
        Frame f=freeRoam; f.host=k%8<7?7+k%6:0;
        Time t=0;
        for(;t<39900;t+=50) d.tick(s,t,f);
        assert(!s.spawned);                                   // no war in the first 40 s
        while(d.state!=State::Active && t<60000) { d.tick(s,t,f); t+=50; }
        assert(d.state==State::Active);
        auto& b=d.fight;
        assert(b.stage==Stage::Standoff && b.waves && b.opened==0);
        if(f.host) {
            bool possible=false;
            for(auto& pair:pairs) possible|=pair.a.pedType==f.host || pair.b.pedType==f.host;
            if(possible) assert(b.actors[0].spec.type==f.host);
        }
        const Time began=t;
        bool early=k%5==0;
        while(d.state==State::Active && b.stage==Stage::Standoff && t<began+40000) {
            assert(!s.issued);                                // nobody attacks yet
            assert(b.sent[0]<=b.front && b.sent[1]<=b.front);
            if(early && t-began>4000) s.peds[0].alive=false;  // somebody gets shot
            d.tick(s,t,f); t+=50;
        }
        if(d.state==State::Idle) { ++cooled; assert(!s.calmed); assert(!early && s.last.find("backed off")!=std::string::npos && !s.issued); continue; }
        assert(b.stage==Stage::War && s.taunts>0);
        if(!early) assert(!s.calmed);
        if(early) assert(t-began<6000);
        else assert(t-began>=10000 && t-began<28000 && b.sent[0]>=3 && b.sent[1]>=3 && s.drawn>=6);
        const int first=s.spawned;
        // Reaction times differ: not everybody opens fire on the same tick.
        const int before=s.issued;
        for(Time e=t+500;t<e;t+=50) d.tick(s,t,f);
        assert(s.issued>before || early);
        assert(s.issued-before<first);
        for(Time e=t+45000;t<e;t+=50) d.tick(s,t,f);
        assert(d.state==State::Active && b.stage==Stage::War);
        assert(b.peak[0]>=b.liveLimit-2 && b.peak[1]>=b.liveLimit-2 && b.peak[0]<=b.liveLimit+2 && s.spawned>first);
        // One crew falls apart: it runs or dies, then the winners hold the street.
        const int loser=k%2;
        while(b.stage==Stage::War && t<began+200000) {
            int standing=0;
            for(int i=0;i<b.total();++i) if(b.actors[i].id.ptr && b.team(i)==loser && s.live(b.actors[i]) && !b.actors[i].retreat) ++standing;
            for(int i=0;i<b.total() && standing>(k%3?1:0);++i) if(b.actors[i].id.ptr && b.team(i)==loser && s.live(b.actors[i])) { s.get(b.actors[i]).alive=false; --standing; }
            for(int j=0;j<10;++j,t+=50) d.tick(s,t,f);
            if(d.state!=State::Active) break;
        }
        assert(d.state==State::Active && b.stage==Stage::Aftermath && b.winner==1-loser);
        ran+=s.escapes>0;
        const int fired=s.issued; const Time held=t;
        while(d.state==State::Active && t<held+20000) { d.tick(s,t,f); t+=50; }
        assert(d.state==State::Idle && s.issued==fired && t-held>5000 && t-held<16000);
        // And the block stays quiet for a while.
        for(Time e=t+60000;t<e;t+=50) d.tick(s,t,f);
        assert(d.state==State::Idle);
    }
    assert(cooled>=8 && cooled<=60 && ran>=40);
    {
        // Next to a business: no automatic war however long he watches, a key
        // still works, and none starts the moment he walks off.
        Director d{}; d.rng.state=99u; Street s{}; s.hidden=true; Frame f=freeRoam; f.peace=true;
        Time t=0;
        for(;t<900000;t+=50) d.tick(s,t,f);
        assert(!s.spawned && d.state==State::Idle);
        f.peace=false;
        for(Time e=t+15000;t<e;t+=50) d.tick(s,t,f);
        assert(d.state==State::Idle);
        for(Time e=t+20000;t<e;t+=50) d.tick(s,t,f);
        assert(d.state==State::Active);
        Director m{}; m.rng.state=7u; Street q{}; q.hidden=true; f.peace=true; f.request=true;
        for(t=1000;t<4000;t+=50) { m.tick(q,t,f); f.request=false; }
        assert(m.state==State::Active);
    }
    {
        // One hothead attacks by himself: held back early, a fight later on.
        Director d{}; d.rng.state=515u; Street s{}; s.hidden=true; Frame f=freeRoam; f.request=true;
        d.cfg.buildUp=30; Time t=0;
        for(;t<9000;t+=50) { d.tick(s,t,f); f.request=false; }
        assert(d.state==State::Active && d.fight.stage==Stage::Standoff);
        s.hostileRef=0;
        for(Time e=t+1500;t<e;t+=50) d.tick(s,t,f);
        assert(d.fight.stage==Stage::Standoff && !s.issued);
        for(Time e=t+9000;t<e && d.fight.stage==Stage::Standoff;t+=50) d.tick(s,t,f);
        assert(d.fight.stage==Stage::War && s.last!="Standoff over - shots fired");
    }
    {
        // K shows a shorter build-up straight away and never cools down.
        for(int k=1;k<=60;++k) {
            Director d{}; d.rng.state=k*331u; Street s{}; s.hidden=true;
            Frame f=freeRoam; f.request=true; f.car=k%2;
            Time t=1000;
            for(;t<26000;t+=50) { d.tick(s,t,f); f.request=f.car=false; }
            assert(d.state==State::Active && d.fight.stage==Stage::War);
            assert(d.fight.opened-d.fight.since>=5000 && d.fight.opened-d.fight.since<20000);
        }
    }
    std::puts("OK: off-camera approaches, moving and walking viewpoints, automatic schedule, recovery, 16 per side plus reserves");
}
