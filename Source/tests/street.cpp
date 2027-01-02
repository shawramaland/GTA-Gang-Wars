// Run the same neighborhood controller with mocked game state and commands.
#include "../SceneLoads.h"
#include "../Ride.h"
#include "../Mansion.h"
#include "../District.h"
#include "../Respect.h"
#include "../Works.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <functional>
using namespace wz;
using Word=std::uintptr_t;
using Byte=unsigned char;
#define __thiscall
struct Person {
    Vec p{};
    bool alive=true;
    int idle=0,objective=0;
    Vec goal{};
};
Person actors[320]{};
bool bought[15]{};
int total=0,released=0,chats=0,cars=0,attacks=0;
bool blocked=false,steps=false,openRoad=false,dark=false;
// A house wall for the business tests: nothing passes the plane behind the door.
bool walls=false; Vec wallAt{},wallOut{}; float wallDeep=1.9f;
bool behind(Vec p) { return walls && dot(p-wallAt,wallOut)< -wallDeep; }
Director manager{};
#ifndef WZ_III
SceneLoads sceneLoads{};
#endif
Time clockMs=0;
CardTable table{};
bool cardsHooked=true,snacksHooked=true,furnitureHooked=true;
int greetings=0;
bool fading=false;
int patrolModel=0;
struct Drinks {
    bool reported=false;
    Activity kind{};
    int interior=0;
    void begin(const Actor*,Activity k,int area) { kind=k; interior=area; }
    void clear() { kind=Activity::Talk; }
} refreshments,gameHands,cornerProps[3];
int hour=12;
int gameHour() { return hour; }
bool blockOne=false;
int walksIntoView=0;
struct { bool now=false,with[320]{}; bool holds(void* p) const { return now && p>=(void*)actors && p<(void*)(actors+320) && with[static_cast<Person*>(p)-actors]; } } party;
void record(const char*) {}
template<class T> T field(void* p,Word k) {
    if constexpr(std::is_same_v<T,Vec>) return static_cast<Person*>(p)->p;
    else if constexpr(std::is_same_v<T,void*>) { assert(k==0x4C); return p; }
    else {
        auto& a=*static_cast<Person*>(p);
        return k==0x258?a.idle:a.objective;
    }
}
template<class T> T read(Word address) {
    assert(address>=0xA10AFD && address<0xA10AFD+15);
    return T(bought[address-0xA10AFD]);
}
void speak(void*,void*,unsigned) { ++chats; }
void clearSeat(void* p) { static_cast<Person*>(p)->idle=0; }
template<class T> T at(Word) {
    if constexpr(std::is_same_v<T,void(*)(void*)>) return &clearSeat;
    else return &speak;
}
Person tommy{};
int notices=0;
void notice(const wchar_t*) { ++notices; }
struct Moods { Feel of[sideCount]; Moods() { for(auto& f:of) f=Feel::Neutral; } Feel& operator[](int i) { return of[i]; } Feel* begin() { return of; } Feel* end() { return of+sideCount; } } moods;
Feel feeling(int type,int skin) { const int s=sideOf(type,skin); return s<0?Feel::Neutral:moods[s]; }
bool ninesHere=true;
#ifdef WZ_III
bool ninesLeft() { return ninesHere; }
#endif
struct Native {
    bool available=true;
    int waves=0,enemy=-1;
    void wave(const Actor& a) { assert(live(a)); ++waves; }
    bool assailant(int type,Actor& out) {
        if(enemy<0 || !actors[enemy].alive) return false;
        out=Actor{}; out.id={actors+enemy,enemy}; out.spec={type==7?8:7,10,0};
        return true;
    }
    Actor hero() { Actor a{}; a.id={&tommy,319}; a.guest=true; return a; }
    bool playerOnFoot() const { return true; }
    void face(const Actor&,Vec) const;
    Person& ped(const Actor& a) { assert(a.id.ptr); return *static_cast<Person*>(a.id.ptr); }
    bool live(const Actor& a) { return a.id.ptr && ped(a).alive; }
    bool same(const Actor& a) { return a.id.ptr!=nullptr; }
    bool room(int n) { return total+n<310; }
    bool cold=false;
    Status model[400]{};
    int requests=0, drops=0;
    int identity(int) { return -1; }
    Status inspect(int id) {
        assert(id>0 && id<400);
        return cold?model[id]:Status{available?1:0,0,available};
    }
    void request(int id,int f) {
        if(!cold) { assert(!f); return; }
        assert(id==95 || id==96 || id==weaponModel(pistol) || id==weaponModel(uzi) || id==216);
        assert(f==20 && model[id].state==0);
        model[id]={2,f,false};
        ++requests;
    }
    void drop(int id) {
        assert(model[id].flags&4);
        model[id].flags&=~4;
        ++drops;
    }
    int weaponModel(int gun) { return gun+300; }
    void acknowledge(const Actor& a) { assert(live(a)); ++greetings; }
    bool fadeCoversRoom() const { return fading; }
    bool mansionBlip() { return false; }
    void assignArea(const Actor&,int area) { assert(area==0 || area==17 || area==2); }
    bool outfits(int (&s)[2],bool,int first=0) { s[0]=120-first;s[1]=121-first;return true; }
    bool barHere=true;
    int barGuy(int which,bool) { return barHere && !cold?118+(which&1):0; }
    bool node(Vec v,Vec& p,int kind=0) { p=v; if(!kind) p.y+=openRoad?30.f:4.f; return !blocked; }
    bool stand(Vec&) { return !blocked; }
    bool lane(Vec a,Vec b) { return !blocked && !behind(a) && !behind(b); }
    bool lane(Vec p,Vec want,Lane& l) { l.at=p; l.dir=unit(want); return !blocked; }
    bool visible(Vec a,Vec b) { return lane(a,b); }
    bool floor(Vec& p) { return !blocked && (!walls || dot(p-wallAt,wallOut)>.45f-wallDeep); }
    bool ground(Vec&) { return !blocked; }
    bool standBy(Vec& p,const void*) {
        if(!floor(p)) return false;
        if(steps) for(int i=0;i<total;i++) if(actors[i].alive && square(actors[i].p-p)<.5f*.5f) return false;
        return true;
    }
    int turned=0;
    bool turnedAway(const Actor&,Vec) { return turned>0 && turned--; }
    bool faded() const { return dark; }
    void stay(const Actor& a) { ped(a).objective=1; }
    bool concealed(Vec p,float) { return !blocked && (!blockOne || p.y< -572.f); }
    Identity spawn(Spec,Vec p) {
        assert(!blocked && total<320);
        int id=total++;
        actors[id]=Person{p};
        return {actors+id,id};
    }
    void undo(const Actor& a) { ped(a).alive=false; }
    Vec position(const Actor& a) const { return actors[a.id.ref].p; }
    float hp(const Actor&) { return 100; }
    bool canAct(const Actor& a) { return live(a); }
    void equip(const Actor& a) { assert(live(a)); }
    void glance(const Actor& a,const Actor& b) { assert(live(a) && live(b)); }
    void unarmed(const Actor& a) { assert(live(a)); }
    int drawn=0,taunts=0,kept=0;
    void draw(const Actor& a) { assert(live(a)); ++drawn; }
    void taunt(const Actor& a,int ms) { assert(live(a) && ms>0); ++taunts; }
    bool hostile(const Actor& a) { return ped(a).objective==8; }
    bool running(const Actor&) { return false; }
    void keep(const Actor&) { ++kept; }
    void standDown(const Actor& a) { ++released; ped(a).objective=0; }
    bool walking(const Actor& a) { return ped(a).objective==24; }
    void walk(const Actor& a,Vec p) { if(blockOne && p.y> -572.f) ++walksIntoView; ped(a).objective=24; if(steps) ped(a).goal=p; else ped(a).p=p; }
    void attack(const Actor& a,const Actor& b) {
        assert(live(a) && live(b) && a.spec.type!=b.spec.type);
        ++attacks; ped(a).objective=8;
    }
    bool engaged(const Actor& a,const Actor&) { return ped(a).objective==8; }
    void cancelMove(const Actor& a) { ped(a).objective=0; }
};
void runCommand(const Command& cmd) {
    assert(cmd.valid);
    unsigned short op;
    int ref;
    std::memcpy(&op,cmd.bytes,2);
    std::memcpy(&ref,cmd.bytes+3,4);
    assert(ref>=0 && ref<total);
    auto& p=actors[ref];
    if(op==0x0194) p.objective=4;
    else if(op==0x0192) p.objective=1;
    else if(op==0x0372) std::memcpy(&p.idle,cmd.bytes+8,4);
    else assert(op==0x0173);
}
bool spaceForCar() { return true; }
Person carActor{};
void* vehicle(int) { return &carActor; }
struct Support {
    Identity cruise(Native&,Spec s,int model,const DrivePath& path) {
        patrolModel=model;
        assert(model==216 || model==gangCar(s.type));
        assert(s.gun==uzi && !blocked && valid(path.start)); ++cars;
        carActor.p=path.start; return {&carActor,0};
    }
};
struct Workshop {
    struct Car { Vec p{},f{}; int model=0; bool here=false,hood=false,ours=false; } lot[60]{};
    int made=0,removed=0;
    bool sound(Identity id,int model) const { return id.ptr && lot[id.ref].here && lot[id.ref].model==model; }
    Identity create(Native&,int model,Vec p,Vec f) { assert(made<60 && valid(p)); auto& c=lot[made]; c={p+Vec{0,0,1},f,model,true,false,true}; return {&c,made++}; }
    bool look(Identity id,int model,Vec& p,Vec& f) const { if(!sound(id,model)) return false; p=lot[id.ref].p; f=lot[id.ref].f; return true; }
    void size(int,float& h,float& w) const { h=2.5f; w=1.f; }
    bool hood(Identity id,bool up) { if(id.ptr) lot[id.ref].hood=up; return up; }
    void remove(Identity id,int model) { if(sound(id,model)) { lot[id.ref].here=false; ++removed; } }
    bool wronged(Identity id,int model,const void*) const { return !sound(id,model); }
    void handBack(Identity id,int) { if(id.ptr) lot[id.ref].ours=false; }
} workshop;
#ifdef WZ_III
int sitting=0,stoodUp=0;
void takeSeat(const Actor& a,Vec spot,Vec face);
void leaveSeat(const Actor& a) { assert(a.id.ptr); ++stoodUp; }
void clearSeats() {}
#endif
#include "../Street.inl"
#ifdef WZ_III
// Nobody sits down before he has reached his seat.
void takeSeat(const Actor& a,Vec spot,Vec face) { assert(a.id.ptr && valid(spot) && square(static_cast<Person*>(a.id.ptr)->p-spot)<1.31f*1.31f && square(face-spot)>.2f); ++sitting; }
#endif
// Every gang on its own turf, in both games: corners fill up, people come and
// go, the same crew is back on the same corner, and they back up their own side.
void gangScenario(Native& w) {
    auto& gangs=streetLife.gangs;
    manager=Director{};
    manager.rng.state=77;
    streetLife.reset();
    steps=true;
    int types[16]{},crews=0,seatedScenes=0,barrels=0,circles=0,walking=0,most=0;
    Vec forward{0,1,0};
    const auto pass=[&](Vec player,int polls,const std::function<void()>& check) {
        for(int i=0;i<polls;i++,clockMs+=250) {
            for(int k=0;k<total;k++) if(actors[k].objective==24) {
                Vec d=actors[k].goal-actors[k].p; const float n=std::sqrt(square(d));
                if(n<.45f) { actors[k].p=actors[k].goal; actors[k].objective=0; } else actors[k].p=actors[k].p+d*(.4f/n);
            }
            streetLife.tick(w,player,forward,true);
            gangs.presence(w);
            if(check) check();
        }
    };
#ifdef WZ_III
    const Vec places[]={{1220,-250,9},{900,-690,9},{850,-180,9},{380,-1250,20},{450,-800,20},{300,-300,20},{-650,-150,20}};
    const Vec empty[]={{0,-700,10},{1000,100,10},{-1000,-800,10},{0,-1300,10},{0,-100,10}};
#else
    const Vec places[]={{-1100,100,10},{-1050,-500,10},{-600,900,10},{0,1000,10},{-900,-1250,10},{-700,1300,10},{-500,-600,12}};
    // The beach side: nobody hangs out, walks or drives there for a gang.
    const Vec empty[]={{300,500,10},{250,-400,10},{100,-1200,10},{20,200,10},{-1500,-700,14}};
#endif
    for(Vec beach:empty) {
        streetLife.reset();
        pass(beach,240,[&] {
            for(auto& c:gangs.corners) assert(!c.active || !calm(areaAt(c.center)));
            for(auto& g:gangs.walks) assert(!g.active);
            assert(!streetLife.patrol.exists && !streetLife.friends.exists && !streetLife.car.ptr);
        });
    }
    for(Vec player:places) {
        total=0;                       // the game cleaned the previous block up
        streetLife.reset();
        const int owner=turf(player,false).pedType;
        int firstKey=0; Vec firstSpot{};
        pass(player,200,[&] {
            int members=0;
            for(auto& c:gangs.corners) if(c.active) {
                members+=c.present();
                assert(c.wanted>=3 && c.wanted<=6);
                for(auto& m:c.m) if(m.a.id.ptr) assert(m.a.spec.type==c.crew.pedType && m.a.spec.gun==pistol);
            }
            for(auto& g:gangs.walks) if(g.active) { members+=g.count; walking=std::max(walking,g.count); }
            assert(members<=manager.cfg.lifeMembers);
            most=std::max(most,members);
        });
        int here=0;
        for(auto& c:gangs.corners) if(c.active) {
            ++crews; ++here;
            assert(c.full && c.present()>=3);
            ++types[c.crew.pedType];
            assert(c.crew.pedType==turf(c.center,false).pedType || c.crew.pedType==owner);
            seatedScenes+=c.scene==Scene::Party || c.scene==Scene::Cards;
            barrels+=c.scene==Scene::Barrel; circles+=c.scene==Scene::Circle || c.scene==Scene::Deal;
            if(!firstKey) { firstKey=c.key; firstSpot=c.center; }
            assert((cornerSets[c.slot].active)==(c.scene!=Scene::Circle && c.scene!=Scene::Deal));
            if(c.props) assert(cornerProps[c.slot].kind!=Activity::Talk);
        }
        assert(here>=1);
        // Walk away and come back: same crew, same corner.
        pass(player+Vec{400,0,0},8,nullptr);
        for(auto& c:gangs.corners) assert(!c.active || c.key!=firstKey);
        total=0; gangs.reset();
        pass(player,120,nullptr);
        bool again=false;
        for(auto& c:gangs.corners) again|=c.active && c.key==firstKey && square(c.center-firstSpot)<.01f;
        assert(again);
    }
    assert(crews>=9 && walking>=3 && most>=10 && w.taunts>20 && w.kept>1000);
    int gangsSeen=0; for(int n:types) gangsSeen+=n>0;
    assert(gangsSeen>=5);
    assert(seatedScenes+barrels>=2);
#ifdef WZ_III
    assert(sitting>=2);
#endif
    // A standoff on the corner's own block, then shooting.
    Corner* c=nullptr;
    for(auto& x:gangs.corners) if(x.active && x.full) c=&x;
    assert(c);
    auto& b=manager.fight; b=Fight{};
    manager.state=State::Active;
    b.count=4; b.center=c->center+Vec{12,0,0}; b.axis={1,0,0}; b.since=clockMs; b.stage=Stage::Standoff;
    b.rally[0]=c->center+Vec{5,0,0}; b.rally[1]=c->center+Vec{19,0,0};
    const int rival=c->crew.pedType==9?7:9;
    for(int i=0;i<4;i++) {
        b.actors[i].spec={i<2?c->crew.pedType:rival,40+i,pistol};
        b.actors[i].id=w.spawn(b.actors[i].spec,b.rally[i/2]+Vec{0,float(i%2),0});
    }
    const int before=attacks,mates=c->present();
    pass(c->center+Vec{0,-20,0},12,nullptr);
    assert(attacks==before && c->fighting && !w.drawn);
    b.stage=Stage::War; b.opened=clockMs;
    pass(c->center+Vec{0,-20,0},14,nullptr);
    assert(attacks>before && w.drawn>=mates-1);
    manager.state=State::Idle;
    for(int i=0;i<4;i++) actors[b.actors[i].id.ref].alive=false;
    pass(c->center+Vec{0,-20,0},70,nullptr);
    assert(c->active && !c->fighting && c->present()>=3);
    // The player hurts one of them: the corner breaks up and stays empty for a while.
    const int key=c->key;
    for(auto& m:c->m) if(m.a.id.ptr) { actors[m.a.id.ref].alive=false; break; }
    pass(c->center+Vec{0,-20,0},40,[&]{ for(auto& x:gangs.corners) assert(!x.active || x.key!=key); });
    streetLife.tick(w,Vec{},forward,false);
    for(auto& x:gangs.corners) assert(!x.active);
    for(auto& f:cornerSets) assert(!f.active);
    // The meshes stay inside the buffer at any hour.
    static CardTable mesh;
    for(Activity kind:{Activity::Party,Activity::Barrel}) for(bool lit:{false,true}) for(Time t=0;t<3000;t+=77) {
        Furnishing f{}; f.kind=kind; f.active=true; f.axis={1,0,0}; f.lit=lit; f.seed=t*31;
        f.draw(mesh,t,true);
        assert(mesh.count>40 && mesh.count<400);
        for(int i=0;i<mesh.count*4;i++) assert(square(mesh.vertices[i].point)<4.f);
    }
}
#ifndef WZ_III
// A working day at every business, with a wall behind each door.
void businessScenario(Native& w) {
    manager=Director{};
    manager.rng.state=4242;
    streetLife.reset();
    steps=openRoad=true;
    for(auto& l:layouts) blank(l); // the older scenes had no walls
    auto& life=streetLife;
    auto& works=life.works;
    int hauled=0,bagged=0,placedJobs=0,jobs=0;
    const auto named=[](int site,const char* n) { assert(!std::strcmp(venues[site].name,n) && planFor(site)); return *planFor(site); };
    assert(named(1,"Cherry Popper").models[0]==153 && named(2,"Print Works").goods==Goods::Bundle && named(3,"InterGlobal Films").film.set());
    assert(named(4,"Sunshine Autos").hood && named(5,"Kaufman Cabs").models[0]==216 && named(6,"Boatyard").goods==Goods::Crate);
    assert(named(0,"Malibu Club").ropes && named(7,"Pole Position").ropes);
    for(const Plan& plan:plans) {
        const int site=plan.site,area=venues[site].area;
        const auto& v=venues[site];
        for(auto& b:bought) b=false;
        if(v.flag>=0) bought[v.flag]=true; else bought[3]=true;
        walls=false; // the real walls are checked against the map itself
        for(auto& a:actors) a=Person{};
        total=0;
        life.reset();
        Vec player=v.front+v.out*22.f;
        if(site==Hall) player={-378.5f,-575.f,19.6f};
        if(site==Estate) player={-378.f,-505.f,12.7f};
        if(site==Bar) player=v.front+Vec{9,-9,0};
        Vec forward=v.out*(-1.f);
        int roles[12]{},loaded=0,tick=0;
        const auto pass=[&](int polls,const std::function<void()>& check) {
            for(int i=0;i<polls;i++,clockMs+=110,tick++) {
                for(int k=0;k<total;k++) if(actors[k].alive && actors[k].objective==24) {
                    Vec d=actors[k].goal-actors[k].p; const float n=std::sqrt(square(d));
                    if(n<.2f) { actors[k].p=actors[k].goal; actors[k].objective=0; } else actors[k].p=actors[k].p+d*(.17f/n);
                }
                life.tick(w,player,forward,true,area);
                works.presence(w);
                if(check) check();
            }
        };
        pass(1500,[&] {
            assert(works.plan==&plan || tick<2);
            for(int i=0;i<works.limit;i++) {
                auto& h=works.hands[i];
                const auto& l=labor[i];
                if(!h.a.id.ptr) { assert(l.act==Act::None && !l.clump); continue; }
                assert(h.a.spec.type==13 && l.actor.id.ptr==h.a.id.ptr);
                if(h.here) ++roles[int(plan.duty[i].role)];
                if(l.load!=Goods::None) { ++loaded; (l.load==Goods::Bag?bagged:hauled)++; }
                if(works.onCar(i) && h.here && h.phase==1) {
                    const auto& c=works.cars[plan.duty[i].bay];
                    assert(c.id.ptr);
                    const float d=std::sqrt(square(w.position(h.a)-c.pos));
                    assert(d>.9f && d<4.1f);
                }
            }
        });
        const Layout& l=layouts[site];
        assert(l.done && l.guarded);
        int placed=0; for(int i=0;i<plan.size;i++) placed+=l.ok[i];
        placedJobs+=placed; jobs+=plan.size;
        std::fprintf(stderr,"%s: %d/%d placed, %d at work, guards %.1f/%.1f line %.2f\n",v.name,placed,plan.size,works.working(),
            dot(l.guard[0]-v.front,across(v.out)),dot(l.guard[1]-v.front,across(v.out)),l.line);
        assert(placed==plan.size && works.limit==std::min(plan.size,manager.cfg.crew));
        assert(works.working()>=works.limit-1);
        for(int b=0;b<plan.cars;b++) {
            assert(works.cars[b].id.ptr);
            assert(workshop.lot[works.cars[b].id.ref].hood==plan.hood);
            if(site==5) assert(works.cars[b].model==216);
        }
        for(int i=0;i<works.limit;i++) if(l.ok[i]) assert(roles[int(plan.duty[i].role)]>0);
        if(plan.goods!=Goods::None) assert(loaded>50);
        // Nobody is told to stand inside a vehicle or in the way of the door.
        for(int i=0;i<plan.size;i++) if(l.ok[i] && !works.onCar(i) && square(l.spot[i])>.01f) {
            for(auto& b:l.bay) if(b.ok) assert(Works::toBay(b,l.spot[i])>.35f);
            for(int j=0;j<i;j++) if(l.ok[j] && !works.onCar(j) && square(l.spot[j])>.01f) assert(square(l.spot[i]-l.spot[j])>.6f*.6f);
        }
        // A guard on each side of the door, and nobody in the way out of it.
        {
            const Vec door=plan.door.at(plan.guardZ),out=plan.door.way(),side=across(out);
            const float a=dot(l.guard[0]-door,side),b=dot(l.guard[1]-door,side);
            assert(a*b<0 && std::fabs(a)>1.3f && std::fabs(b)>1.3f && std::fabs(a)<6.f && std::fabs(b)<6.f);
            for(int i=0;i<plan.size;i++) if(l.ok[i] && !works.onCar(i) && square(l.spot[i])>.01f) {
                const Vec d=l.spot[i]-door;
                assert(!(dot(d,out)>-.5f && dot(d,out)<9.f && std::fabs(dot(d,side))<1.2f));
            }
        }
        assert(life.post.complete(w));
        // Leave and come back: same posts, no pile of old cars.
        const Vec g0=l.guard[0],g1=l.guard[1];
        const int made=workshop.made;
        if(!area && site!=Estate) {
            const Vec home=player;
            player=player+Vec{600,0,0}; pass(4,nullptr);
            assert(!works.plan && !works.working());
            for(auto& q:pieces) assert(q.kind==Prop::None);
            int standing=0; for(auto& c:workshop.lot) standing+=c.here;
            assert(!standing);
            for(auto& p:actors) p.alive=false; // the game cleans up behind you
            player=home; pass(260,nullptr);
            assert(works.working()>=works.limit-1 && workshop.made==made+plan.cars);
            assert(square(life.post.spot[0]-g0)<.001f && square(life.post.spot[1]-g1)<.001f);
            // Somebody drives off with a car they were fixing.
            if(plan.cars) {
                workshop.lot[works.cars[0].id.ref].p.x+=9.f;
                pass(3,nullptr);
                assert(!works.cars[0].id.ptr);
                for(int i=0;i<works.limit;i++) if(works.onCar(i) && plan.duty[i].bay==0) assert(!works.hands[i].a.id.ptr);
                for(auto& c:workshop.lot) assert(!c.hood || c.ours);
            }
            // A war comes too close: they clear out and come back later.
            manager.state=State::Active; { const Fight fresh{}; manager.fight=fresh; }
            manager.fight.center=v.front+Vec{40,0,0}; manager.fight.count=4;
            pass(6,nullptr); assert(!works.working());
            manager.state=State::Idle;
            for(auto& p:actors) p.alive=false;
            pass(400,nullptr); assert(works.working()>=works.limit-2);
            // And if the player shoots one of them, the rest stop working.
            for(auto& h:works.hands) if(h.a.id.ptr) { w.ped(h.a).alive=false; break; }
            pass(3,nullptr); assert(!works.working());
            assert(life.nearBusiness(w,v.front+Vec{100,0,0},150));
        }
        life.tick(w,player,forward,false,area);
        assert(!works.plan && !works.working());
        for(auto& c:workshop.lot) c.here=c.hood=false;
        workshop.made=0;
    }
    assert(hauled>500 && bagged>50 && placedJobs*100>=jobs*92);
    // Loading a save outside a business: the crew is there when the picture comes up.
    bought[4]=true; for(auto& b:bought) b=&b==&bought[4];
    total=0; life.reset();
    dark=true;
    Vec player=venues[4].front+venues[4].out*9.f;
    for(int i=0;i<30;i++,clockMs+=75) life.tick(w,player,venues[4].out*(-1.f),true);
    dark=false;
    assert(works.working()==6 && works.cars[0].id.ptr && works.cars[1].id.ptr);
    // Guards who face the wall are turned round.
    w.turned=2; clockMs+=4000; life.tick(w,player,venues[4].out,true); assert(w.turned==0);
    // Fewer men on request, none at all with 0.
    life.release(w); manager.cfg.crew=4; total=0;
    for(int i=0;i<200;i++,clockMs+=110) life.tick(w,player,venues[4].out*(-1.f),true);
    assert(works.limit==4 && works.working()<=4 && works.working()>0);
    life.release(w); manager.cfg.crew=0; total=0;
    for(int i=0;i<60;i++,clockMs+=110) life.tick(w,player,venues[4].out*(-1.f),true);
    assert(!works.plan && !works.working());
    life.release(w);
    walls=openRoad=steps=false;
    // Held goods, tools and set pieces stay inside the buffer and in reach.
    static CardTable mesh;
    for(int a=0;a<=int(Act::Serve);a++) for(int g=0;g<=int(Goods::Case);g++) for(Time t=0;t<9000;t+=170) {
        Labor l{}; l.act=Act(a); l.load=Goods(g); l.seed=t; l.facing={0,1,0}; l.across_={1,0,0}; l.right={.2f,.4f,1.1f}; l.left={-.2f,.4f,1.1f};
        l.cup.axis={0,0,1}; l.cup.right={1,0,0}; l.cup.palm=l.right; l.cup.kind=Activity::Coffee;
        for(int k=0;k<2;k++) { l.palms[k].pos=k?l.left:l.right; l.palms[k].x={0,1,0}; l.palms[k].y={k?1.f:-1.f,0,0}; l.palms[k].z={0,0,k?-1.f:1.f}; }
        l.pad.at(t,l.seed); l.pad.settle({0,.4f,1.1f},{1,0,0},{0,1,0});
        mesh.absolute=true; mesh.count=0; drawHeld(mesh,l,t);
        assert(mesh.count<130);
        for(int i=0;i<mesh.count*4;i++) assert(square(mesh.vertices[i].point-Vec{0,.4f,1.1f})<1.f);
        const Limbs b=laborPose(l.act,t,l.seed);
        assert(b.bend>-.2f && b.bend<1.1f);
        for(int side=0;side<2;side++) {
            const Vec s{side?-.17f:.17f,0,1.40f},e{side?-.22f:.22f,0,1.1f},h{side?-.23f:.23f,.02f,.85f};
            const Vec q=side?b.left:b.right; Vec bent{},grip{};
            if(!(side?b.useLeft:b.useRight)) continue;
            assert(limb(s,e,h,s+Vec{q.x*(side?-1.f:1.f),q.y,q.z},{side?-.62f:.62f,0,-1},bent,grip));
            assert(std::fabs(std::sqrt(square(bent-s))-std::sqrt(square(e-s)))<.001f && std::fabs(std::sqrt(square(grip-bent))-std::sqrt(square(h-e)))<.001f);
            assert(grip.y>.02f);        // in front of the body, never through it
        }
    }
    for(int k=1;k<=int(Prop::Ropes);k++) for(int g=0;g<=int(Goods::Case);g++) {
        Setpiece s{}; s.kind=Prop(k); s.goods=Goods(g); s.axis={0,1,0}; s.span=1.45f; s.seed=k*77+g;
        s.draw(mesh); assert((mesh.count>8 || !g) && mesh.count<900);
        for(int i=0;i<mesh.count*4;i++) assert(square(mesh.vertices[i].point)<9.f && mesh.vertices[i].point.z>-.01f);
    }
}
#endif
#ifndef WZ_III
// v0.19: rivals look, warn, and only then shoot. Walking off settles it.
void warningScenario(Native& w) {
    int warned=0,calmed=0,fought=0;
    for(int k=0;k<12;k++) {
        manager=Director{}; manager.rng.state=501u+k*77u;
        for(auto& b:bought) b=true;
        streetLife.reset(); total=0; steps=true;
        auto& gangs=streetLife.gangs;
        Vec player{k%2?-1050.f:-600.f,k%2?-500.f:900.f,10},forward{0,1,0};
        const auto run=[&](int polls) {
            for(int i=0;i<polls;i++,clockMs+=250) {
                for(int j=0;j<total;j++) if(actors[j].objective==24) {
                    Vec d=actors[j].goal-actors[j].p; const float n=std::sqrt(square(d));
                    if(n<.45f) { actors[j].p=actors[j].goal; actors[j].objective=0; } else actors[j].p=actors[j].p+d*(.4f/n);
                }
                tommy.p=player;
                streetLife.tick(w,player,forward,true);
            }
        };
        run(700);
        Corner* c=nullptr;
        for(auto& x:gangs.corners) if(x.active && x.full && x.crew.pedType!=13) c=&x;
        if(!c) continue;
        const int key=c->key,before=notices;
        // Walking past is nobody's business.
        player=c->center+Vec{3.5f,0,0}; run(6); assert(c->mood==0);
        player=c->center+Vec{25,0,0}; run(30); assert(c->mood==0 && notices==before);
        // Hanging around is.
        player=c->center+Vec{2.f,0,0};
        run(14); assert(c->mood>=1);
        run(24); assert(c->mood==2 && notices==before+1); ++warned;
        for(auto& m:c->m) if(m.a.id.ptr) assert(actors[m.a.id.ref].objective!=8);
        if(k%3) {
            player=c->center+Vec{20,0,0}; run(28);
            assert(c->active && c->key==key && c->mood==0); ++calmed;
            run(60); int here=0; for(auto& m:c->m) here+=m.a.id.ptr && m.here;
            assert(here>=3);
        } else {
            const int shots=attacks;
            run(34); assert(c->mood==3 && attacks>=shots+3); ++fought;
            player=c->center+Vec{58,0,0}; run(4); assert(c->mood==0);
        }
    }
    assert(warned>=8 && calmed>=4 && fought>=2);
    // His own men never mind, and the switch turns all of it off.
    for(auto& b:bought) b=false;
    std::printf("warnings: %d corners warned, %d calmed down, %d fought\n",warned,calmed,fought);
}
#endif
// v0.28: the same corner, five ways, depending on what the gang thinks of him.
void respectScenario(Native& w) {
    int greeted=0,left=0,warned=0,shot=0,helped=0,shown=0,sites=0;
#ifdef WZ_III
    const Vec places[]={{1220,-250,9},{900,-690,9},{850,-180,9},{380,-1250,20},{450,-800,20},{-650,-150,20}};
#else
    // Before he runs a gang of his own: nobody minds him without a reason.
    const Vec places[]={{-950,60,10},{-1000,-690,10},{-30,1000,10},{-600,900,10},{-950,-1300,10},{-1050,-450,10}};
    for(auto& b:bought) b=false;
#endif
    for(int k=0;k<30;k++) {
        manager=Director{}; manager.rng.state=901u+k*77u;
        streetLife.reset(); total=0; steps=true; w.enemy=-1; ninesHere=k%2;
        for(auto& m:moods) m=Feel::Neutral;
        auto& gangs=streetLife.gangs;
        Vec player=places[k%6],forward{0,1,0};
        const auto run=[&](int polls) {
            for(int i=0;i<polls;i++,clockMs+=250) {
                for(int j=0;j<total;j++) if(actors[j].objective==24) {
                    Vec d=actors[j].goal-actors[j].p; const float n=std::sqrt(square(d));
                    if(n<.45f) { actors[j].p=actors[j].goal; actors[j].objective=0; } else actors[j].p=actors[j].p+d*(.4f/n);
                }
                tommy.p=player;
                streetLife.tick(w,player,forward,true);
            }
        };
        run(700);
        Corner* c=nullptr;
        for(auto& x:gangs.corners) if(x.active && x.full && x.crew.pedType!=vercetti.pedType) c=&x;
        if(!c) continue;
        ++shown;
        const int skin=GangLife::skinOf(*c),side=sideOf(c->crew.pedType,skin);
        assert(side>=0);
        if(c->crew.pedType==13) for(auto& m:c->m) if(m.a.id.ptr) { assert(m.a.spec.model==skin); assert(ninesHere || skin==22); }
        const Feel f=Feel(k/6%5); moods[side]=f;
        const int before=notices,shots=attacks,hello=w.waves;
        gangs.nextWalk=clockMs+9000000;
        if(f==Feel::Hated) {
            player=c->center+Vec{40,0,0}; run(8); assert(c->mood==0);
            player=c->center+Vec{15,0,0}; run(4); assert(c->mood==3 && attacks>=shots+3 && notices==before); ++shot;
            player=c->center+Vec{58,0,0}; run(4); assert(c->mood==0);
        } else if(f==Feel::Disliked) {
            player=c->center+Vec{2.f,0,0}; run(38); assert(c->mood==2 && notices==before+1); ++warned;
        } else {
            // He can stand there as long as he likes.
            player=c->center+Vec{2.f,0,0}; run(160); assert(c->active && c->mood==0 && attacks==shots && notices==before);
            if(f==Feel::Neutral) { ++left; assert(w.waves==hello); } else greeted+=w.waves>hello;
            // Somebody goes for the player next to them.
            actors[319]=Person{c->center+Vec{9,0,0}}; w.enemy=319;
            run(10);
            if(f==Feel::Respected) {
                assert(c->mood==4 && attacks>=shots+2); ++helped;
                actors[319].alive=false; run(40);
                assert(c->active && c->mood==0);
                run(80); int here=0; for(auto& m:c->m) here+=m.a.id.ptr && m.here;
                assert(here>=2);
            } else assert(attacks==shots && c->mood==0);
        }
    }
    assert(shown>=24 && greeted>=5 && left>=3 && warned>=3 && shot>=3 && helped>=3);
    // A man shot: the others of his gang near by draw, whatever they thought before.
    // At the working places: friends look around, others are sent off, enemies are shot at.
    for(int k=0;k<operationCount;++k) for(Feel f:{Feel::Hated,Feel::Disliked,Feel::Neutral,Feel::Liked}) {
        manager=Director{}; manager.rng.state=77u+k; streetLife.reset(); total=0; steps=true; w.enemy=-1;
        for(auto& l:layouts) blank(l);
        for(auto& c:workshop.lot) c=Workshop::Car{};
        workshop.made=0;
        for(auto& m:moods) m=Feel::Neutral;
        walls=true; wallAt=operations[k].front; wallOut=operations[k].out;
        #ifdef WZ_III
        constexpr float off=70.f;
#else
        constexpr float off=40.f;                          // his places come up closer by in Vice City
        blocksHeld=0; holdings=Holdings{};
#endif
        Vec player=operations[k].front+operations[k].out*off,forward=operations[k].out*-1.f;
        const auto run=[&](int polls) {
            for(int i=0;i<polls;i++,clockMs+=100) {
                for(int j=0;j<total;j++) if(actors[j].objective==24) {
                    Vec d=actors[j].goal-actors[j].p; const float n=std::sqrt(square(d));
                    if(n<.25f) { actors[j].p=actors[j].goal; actors[j].objective=0; } else actors[j].p=actors[j].p+d*(.16f/n);
                }
                tommy.p=player; streetLife.tick(w,player,forward,true);
            }
        };
        run(900);
        auto& works=streetLife.works;
        if(works.working()<3) { walls=false; continue; }
        moods[sideOf(works.crew.pedType,works.crew.skin)]=f;
        const int shots=attacks,before=notices;
        int one=0; for(int i=0;i<Works::most;i++) if(works.hands[i].a.id.ptr) one=i;
        if(f==Feel::Hated) {
            player=w.position(works.hands[one].a)+operations[k].out*14.f; run(5); assert(attacks>=shots+3 && notices==before);
        } else if(f==Feel::Disliked) {
            for(int i=0;i<34;i++) { if(works.hands[one].a.id.ptr) player=w.position(works.hands[one].a)+operations[k].out*2.f; run(1); }
            if(!(notices==before+1 && attacks==shots)) std::fprintf(stderr,"op %d: notices %d attacks %d loiter %u\n",k,notices-before,attacks-shots,works.loiter);
            assert(notices==before+1 && attacks==shots);
            for(int i=0;i<60;i++) { if(works.hands[one].a.id.ptr) player=w.position(works.hands[one].a)+operations[k].out*2.f; run(1); }
            assert(attacks>=shots+3);
        } else {
            for(int i=0;i<200;i++) { if(works.hands[one].a.id.ptr) player=w.position(works.hands[one].a)+operations[k].out*2.f; run(1); }
            assert(attacks==shots && notices==before && works.working()>=3);
        }
        ++sites;
        walls=false;
    }
    assert(sites>=12);
    for(auto& m:moods) m=Feel::Neutral;
    ninesHere=true; w.enemy=-1;
    std::printf("respect: %d corners, %d shot on sight, %d warned, %d greeted, %d stepped in, %d visits to their places\n",shown,shot,warned,greeted,helped,sites);
}
// v0.31: the dance mod keeps everybody for a while. Nobody gets an order, nobody
// is sent home, and afterwards all of them go on.
void partyScenario(Native& w) {
    int men=0,rounds=0,again=0;
    for(int k=0;k<operationCount+6;++k) for(Time length:{9000u,240000u}) {
        manager=Director{}; manager.rng.state=501u+k*31u; streetLife.reset(); total=0; steps=true; w.enemy=-1; holdings=Holdings{};
        for(auto& l:layouts) blank(l);
        for(auto& c:workshop.lot) c=Workshop::Car{};
        workshop.made=0;
#ifndef WZ_III
        blocksHeld=0;
#endif
#ifdef WZ_III
        const Vec places[]={{1220,-250,9},{900,-690,9},{850,-180,9},{380,-1250,20},{450,-800,20},{-650,-150,20}};
#else
        const Vec places[]={{-1100,100,10},{-1050,-500,10},{-600,900,10},{0,1000,10},{-900,-1250,10},{-700,1300,10}};
#endif
        const bool work=k<operationCount;
        Vec player=work?operations[k].front+operations[k].out*14.f:places[k-operationCount],forward{0,1,0};
        const auto run=[&](int polls) {
            for(int i=0;i<polls;i++,clockMs+=120) {
                for(int j=0;j<total;j++) if(actors[j].objective==24) {
                    Vec d=actors[j].goal-actors[j].p; const float n=std::sqrt(square(d));
                    if(n<.25f) { actors[j].p=actors[j].goal; actors[j].objective=0; } else actors[j].p=actors[j].p+d*(.2f/n);
                }
                tommy.p=player; streetLife.tick(w,player,forward,true);
            }
        };
        run(work?300+k*37:900);
        int crew[320],n=0; bool sent[320]{};
        for(int i=0;i<total;i++) if(actors[i].alive && streetLife.holds(actors+i)) crew[n++]=i;
        if(n<3) continue;
        const char* who[320]{}; for(int i=0;i<n;i++) { void* q=actors+crew[i]; who[i]=streetLife.works.holds(q)?"worker":streetLife.gangs.holds(q)?"gang":"pair"; for(auto& g:streetLife.gangs.walks) if(g.active) for(auto& m:g.m) if(m.a.id.ptr==q) who[i]="walker"; }
        ++rounds; men+=n;
        for(int i=0;i<n;i++) { auto& a=actors[crew[i]]; if(a.objective>1) { a.objective=1; sent[i]=true; } }
        for(bool& b:party.with) b=false;
        for(int i=0;i<n;i++) party.with[crew[i]]=true;
        const int shots=attacks;
        party.now=true;
        run(int(length/120));
        assert(attacks==shots);                                             // others may come and go
        for(int i=0;i<n;i++) assert(actors[crew[i]].objective<=1 && streetLife.holds(actors+crew[i]));
        party.now=false;
        for(int i=0;i<n;i++) if(sent[i]) actors[crew[i]].objective=0;
        run(3);
        int still=0; for(int i=0;i<n;i++) still+=streetLife.holds(actors+crew[i]);
        assert(still==n);
        int moves=0; for(int i=0;i<250;i++) { run(1); int m=0; for(int j=0;j<n;j++) m+=actors[crew[j]].objective==24; moves=std::max(moves,m); }
        // Walking crews split up at a dead end, as they always do.
        still=0; for(int i=0;i<n;i++) still+=streetLife.holds(actors+crew[i]) || !std::strcmp(who[i],"walker");
        if(still<n-2 && std::getenv("LOUD")) { for(int i=0;i<n;i++) if(!streetLife.holds(actors+crew[i])) std::fprintf(stderr,"   man %d was %s, sent %d\n",crew[i],who[i],int(sent[i])); }
        if(still<n-2) std::fprintf(stderr,"place %d: %d of %d left after the party\n",k,still,n);
        assert(still>=n-2 && attacks==shots);                              // people come and go as always
        again+=moves>0;
    }
    assert(rounds>=10 && again>=rounds/2);
    std::printf("party: %d times, %d men stayed and went on\n",rounds,men);
}
// v0.23: every gang has a place of its own, run by whoever holds the district.
// What the men of a crew may look like, with the special models of this test.
bool wears(const Crew& c,int model) {
#ifndef WZ_III
    if(c.pedType==11) return model==120 || model==121;
    if(c.pedType==13 && (model==118 || model==119)) return true;
#endif
    return model==c.skin || model==c.skin+1;
}
void operationScenario(Native& w) {
    int reports=0,his_[2]{};
#ifdef WZ_III
    constexpr int acts=1;
#else
    constexpr int acts=3;                                  // Diaz, the Forellis, what is left of them
#endif
    for(int act=0;act<acts;++act) for(int k=0;k<operationCount;++k) for(int owner=0;owner<2;++owner) {
#ifndef WZ_III
        if(act && areaAt(operations[k].front)!=port) continue;
        mob=Mob(act);
#endif
        manager=Director{}; manager.rng.state=77u+k; streetLife.reset(); total=0; steps=true;
        for(auto& l:layouts) blank(l);
        for(auto& b:bought) b=true;
        for(auto& c:workshop.lot) c=Workshop::Car{};
        workshop.made=0;
        const int site=venueCount+k,area=areaAt(operations[k].front);
#ifdef WZ_III
        const int taker=nativeCrew(area,true).pedType==13?8:13;
        assert(planFor(site) && planFor(site)->size>=7 && calm(area)==(k==0));
        if(calm(area) && owner) continue;                  // nobody can take Trenton
#else
        constexpr int taker=13;
        assert(!calm(area) && planFor(site) && planFor(site)->size==6);
#endif
        holdings=Holdings{}; if(owner) assert(holdings.take(area,taker,true));
        auto& works=streetLife.works;
        Vec player=operations[k].front+operations[k].out*14.f,forward=operations[k].out*(-1.f);
#ifndef WZ_III
        blocksHeld=0;
#endif
        const auto run=[&](int polls) {
            for(int i=0;i<polls;i++,clockMs+=120) {
                for(int j2=0;j2<total;j2++) if(actors[j2].objective==24) {
                    Vec d=actors[j2].goal-actors[j2].p; const float n=std::sqrt(square(d));
                    if(n<.25f) { actors[j2].p=actors[j2].goal; actors[j2].objective=0; } else actors[j2].p=actors[j2].p+d*(.2f/n);
                }
                tommy.p=player; streetLife.tick(w,player,forward,true);
            }
        };
        run(260);
        #ifdef WZ_III
        const int type=operationCrew(site).pedType;
        assert(calm(area) || type==nativeCrew(area,true).pedType);
#else
        const int type=nativeCrew(area,true).pedType;
        assert(area!=port || type==(act?11:10));
#endif
        assert(works.site==site && works.working()>=5 && works.crew.pedType==(owner?taker:type));
        for(auto& h:works.hands) if(h.a.id.ptr) { assert(h.a.spec.type==works.crew.pedType && wears(works.crew,h.a.spec.model)); if(works.crew.pedType==13) ++his_[h.a.spec.model==118 || h.a.spec.model==119]; }
        for(auto& c:streetLife.gangs.corners) assert(!c.active || square(c.center-operations[k].front)>=41.f*41.f);
        int busy=0;
        for(auto& c:streetLife.gangs.corners) busy+=c.active;
        assert(busy<=1);
        for(int b=0;b<planFor(site)->cars;++b) assert(works.cars[b].id.ptr);
        assert(!works.torched);
        ++reports;
        // The block changes hands while he stands there: other men, same work.
        if(!owner && !calm(area)) {
            const auto gone=[&] { for(int j2=0;j2<total;j2++) if(actors[j2].objective==0) actors[j2].alive=false; };   // they walk off
            assert(holdings.take(area,taker,true)); run(1); gone(); run(300);
            assert(works.site==site && works.crew.pedType==taker && works.working()>=5);
            holdings=Holdings{}; run(1); gone(); run(300); assert(works.crew.pedType==type && works.working()>=5);
        }
        // Their car goes up in flames. Rivals go for him, his own men just stop.
        run(40);
        const int shots=attacks;
        int men=0;
        for(auto& h:works.hands) men+=h.a.id.ptr && w.live(h.a);
        assert(men>=5);
        for(auto& c:workshop.lot) c.here=false;
        run(3);
        #ifdef WZ_III
        const bool his=false;                              // Claude has no men of his own
#else
        const bool his=owner!=0;
#endif
        assert(his?attacks==shots && !works.torched:attacks>=shots+men && works.torched && !works.working());
        works.torched=false; run(20); assert(his || (!works.working() && !works.torched));
        // Far away nothing is left running.
        player=player+Vec{0,0,0}+operations[k].out*700.f; run(6); assert(!works.plan && !works.working());
    }
    holdings=Holdings{}; for(auto& b:bought) b=false;
#ifndef WZ_III
    mob=Mob::Away;
    assert(his_[1]*2==his_[0]);                            // one in three
    // The streets of Viceport, act by act.
    int groups[3]{},biggest[3]{};
    for(int act=0;act<3;++act) for(int spot=0;spot<40;++spot) {
        mob=Mob(act);
        manager=Director{}; manager.rng.state=991u+spot; streetLife.reset(); total=0; steps=false; blocksHeld=0;
        const Vec here{-1150.f+float(spot%8)*105.f,-1720.f+float(spot/8)*150.f,10};
        if(areaAt(here)!=port) continue;
        for(int i=0;i<60;++i,clockMs+=250) { tommy.p=here; streetLife.tick(w,here,{0,1,0},true); }
        for(auto& c:streetLife.gangs.corners) if(c.active && areaAt(c.center)==port && blockAt(c.center)<0) {
            ++groups[act]; biggest[act]=std::max(biggest[act],c.wanted);
            assert(c.crew.pedType==(act?11:10));
            for(auto& m:c.m) if(m.a.id.ptr) assert(m.a.spec.type==c.crew.pedType && wears(c.crew,m.a.spec.model));
        }
    }
    mob=Mob::Away; steps=true;
    std::printf("Viceport: corners with Diaz %d, the Forellis %d, the last of them %d (at most %d men); %d of %d of Tommy's workers from Bar Brawl\n",groups[0],groups[1],groups[2],biggest[2],his_[1],his_[0]+his_[1]);
    assert(groups[1]>=groups[0]*3/4 && groups[2]*5<groups[1]*4 && groups[2]>0 && biggest[2]==3 && biggest[1]>3);
#endif
    std::printf("operations: %d gangs, %d set-ups, own men after a win, all at once when provoked\n",operationCount,reports);
}
int main() {
    Native w{};
    auto& life=streetLife;
    manager.cfg.gangLife=false; // the older scenes first
    manager.cfg.crew=0;
#ifdef WZ_III
    Vec player{400,-900,1},forward{0,1,0};
#else
    Vec player{-950,-1250,1},forward{0,1,0};
#endif
    auto advance=[&](int steps) {
        for(int i=0;i<steps;i++,clockMs+=250) life.tick(w,player,forward,true);
    };
    blocked=true; advance(12);
    assert(!total && !cars);
    blocked=false; w.available=false; advance(8);
    assert(!total && !cars);
    w.available=true; advance(36);
    assert(life.patrol.exists && life.friends.exists && cars==1);
    assert(!life.post.exists);
    life.tick(w,player,forward,false);
    assert(!life.initialized && !table.present && released>=2);
#ifdef WZ_III
    assert(chats==2);
#else
    // Start the save at Malibu with neither skin resident. Enter the club
    // before streaming finishes. Nobody may appear in view before the fade.
    w.cold=true;
    bought[0]=true;
    player=venues[Malibu].front+venues[Malibu].out*24.f;
    for(auto& status:w.model) status={0,0,false};
    w.model[w.weaponModel(pistol)]={1,4,true}; // a pre-existing requirement
    advance(3);
    assert(w.requests==3 && !life.post.exists && !life.friends.exists);
    player=venues[Bar].front+Vec{14,-14,0};
    auto inClub=[&](int steps) {
        for(int i=0;i<steps;++i,clockMs+=250) life.tick(w,player,forward,true,17);
    };
    inClub(4);
    assert(!life.friends.exists && !life.post.exists);
    for(auto& status:w.model) if(status.state==2 && (status.flags&4)) status={1,4,true};
    blockOne=true;
    inClub(4);
    assert(!life.friends.exists && !life.post.exists);
    fading=true;
    inClub(6);
    assert(life.post.complete(w) && life.friends.complete(w));
    assert(refreshments.kind==Activity::Cocktail && refreshments.interior==17);
    assert(w.requests==3);
    life.release(w);
    ModelBatch borrow{};
    borrow.include(95);
    sceneLoads.collect(w,clockMs+SceneLoads::lifetime,borrow,false);
    assert(w.drops==2 && w.model[95].flags==4 && w.model[w.weaponModel(pistol)].flags==4);
    sceneLoads.collect(w,clockMs,borrow,true);
    assert(w.drops==3 && !w.model[95].flags && w.model[w.weaponModel(pistol)].flags==4);
    fading=blockOne=w.cold=bought[0]=false;
    for(int site:{3,6}) {
        player=venues[site].front+venues[site].out*24.f;
        assert(closestVenue(player,0,[](int){return true;})==site);
        advance(11);
        assert(!life.post.exists);
        life.release(w);
        bought[venues[site].flag]=true;
        advance(16);
        assert(life.post.exists && life.post.site==site && life.friends.sitting && table.present);
        assert(life.post.people[0].spec.type==13);
        assert(life.friends.people[1].spec.type==13);
        int minQuads=10000,maxQuads=0;
        for(Time t=0;t<47000;t+=133) {
            table.build(table.started+t);
            minQuads=std::min(minQuads,table.count);
            maxQuads=std::max(maxQuads,table.count);
            for(int i=0;i<table.count*6;i++) assert(table.indices[i]<table.count*4);
            for(int i=0;i<table.count*4;i++)
                assert(square(table.vertices[i].point-table.center)<4);
        }
        assert(maxQuads>minQuads+30 && maxQuads<int(CardTable::maxQuads));
        w.ped(life.friends.people[0]).alive=false;
        advance(2);
        assert(!table.present && !life.friends.exists);
        life.release(w);
        bought[venues[site].flag]=false;
    }
    for(int site:{Malibu,Factory,Depot}) {
        player=venues[site].front+venues[site].out*24.f;
        bought[venues[site].flag]=true;
        blockOne=site==Factory;
        if(blockOne) {
            advance(3);
            assert(life.post.exists && !life.post.complete(w));
        }
        advance(16);
        assert(life.post.exists && life.friends.exists && life.arrivalQuiet(player));
        if(blockOne) {
            assert(walksIntoView>0);
            blockOne=false;
            advance(6);
        }
        assert(life.post.complete(w));
        for(int i=0;i<2;++i) { const int m=life.post.people[i].spec.model; assert(m==95+i || m==118 || m==119); }
        assert(refreshments.kind==venues[site].activity);
        if(site==Depot) assert(patrolModel==216);
        if(site==Malibu) {
            int traffic=cars;
            player=venues[Bar].front+Vec{14,-14,0};
            for(int n=0;n<22;n++,clockMs+=250) life.tick(w,player,forward,true,17);
            assert(life.venue==Bar && refreshments.interior==17 && refreshments.kind==Activity::Cocktail);
            assert(!life.patrol.exists && cars==traffic && !life.police.exists && life.post.exists);
        }
        life.tick(w,player,forward,false);
        assert(!life.initialized && !snack(refreshments.kind));
        bought[venues[site].flag]=false;
    }
    auto indoors=[&](int count) {
        for(int i=0;i<count;i++,clockMs+=250) life.tick(w,player,forward,true,2);
    };
    auto& home=life.residents;
    manager.cfg.mansionGroups=3;
    player={-378.5f,-560,19.6f};
    int before=total,vehicles=cars;
    indoors(16);
    assert(total==before && !home.started); // before acquisition
    bought[0]=true;
    blocked=true; indoors(18);
    assert(total==before);
    blocked=false;
    indoors(40);
    assert(life.venue==Hall && life.post.complete(w) && home.rover.complete(w));
    assert(total==before+10 && vehicles==cars);
    assert(!life.friends.exists && !life.patrol.exists);
    for(int i=0;i<3;i++) {
        auto& pair=home.leisure[i];
        assert(pair.complete(w) && pair.sitting && estateFurniture[i].active);
        assert(pair.people[0].spec.type==13 && pair.people[1].spec.type==13);
        assert(pair.people[0].spec.model!=pair.people[1].spec.model && pair.people[0].spec.model!=0);
    }
    assert(gameHands.kind==Activity::Chess && estateFurniture[0].kind==Activity::Chess && estateFurniture[1].kind==Activity::Pizza);
    assert(estateFurniture[2].kind==Activity::Bench && refreshments.kind==Activity::Pizza);
    player=home.leisure[0].spot[0]+Vec{1.9f,0,0};
    greetings=0;
    indoors(20);
    assert(greetings==1);
    indoors(228);
    assert(gameHands.kind==Activity::Cards && estateFurniture[0].kind==Activity::Cards && total==before+10);
    w.ped(home.leisure[1].people[0]).alive=false;
    indoors(2);
    assert(!estateFurniture[1].active && !snack(refreshments.kind));
    assert(estateFurniture[0].active && estateFurniture[2].active);
    player={-378,-538,16.5f};
    advance(32);
    assert(life.venue==Estate && home.started && home.leisure[0].sitting);
    assert(estateFurniture[0].area==0 && estateFurniture[0].kind==Activity::Cards);
    assert(refreshments.interior==0 && cars==vehicles);
    advance(98);
    assert(life.arrivalQuiet(player));
    manager.cfg.peacefulEstate=false;
    assert(!life.arrivalQuiet(player));
    manager.cfg.peacefulEstate=true;
    life.tick(w,player,forward,false);
    assert(!home.started && !home.rover.exists && !snack(refreshments.kind));
    for(auto& f:estateFurniture) assert(!f.active);
    manager.cfg.mansionGroups=1;
    player={-377,-612,11.3f};
    advance(50);
    assert(life.venue==Estate && home.leisure[0].exists && home.leisure[0].spot[0].y< -600);
    assert(!home.leisure[1].exists && !home.leisure[2].exists);
    life.release(w);
    manager.cfg.mansionGroups=3; bought[0]=false;
    player=venues[3].front+venues[3].out*24.f;
    manager.cfg.posts=2;
    advance(6); assert(life.post.exists);
    life.release(w);
    cardsHooked=false;
    advance(15); assert(life.friends.exists && !table.present && chats>=2);
    life.release(w);
#endif
    player={0,0,1};
    manager.state=State::Active;
    auto& b=manager.fight; b.count=4; b.center=player; b.since=b.opened=clockMs; b.axis={1,0,0};
    for(int i=0;i<4;i++) {
        auto& a=b.actors[i];
        a.spec={7+i/2,11+i,pistol};
        a.id=w.spawn(a.spec,{float(i),2,1});
    }
    advance(70); assert(!life.police.exists);
    advance(40); assert(life.police.exists && attacks==2);
    manager.state=State::Idle;
    advance(2); assert(!life.police.exists);
    manager.cfg.enabled=false;
    advance(1); assert(!life.initialized && !table.present);
    gangScenario(w);
    operationScenario(w);
    partyScenario(w);
    respectScenario(w);
#ifndef WZ_III
    warningScenario(w);
    businessScenario(w);
#endif
    std::puts("OK: background activity, blocked spawns, patrols, social scenes, police and cleanup");
}
