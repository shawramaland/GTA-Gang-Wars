// The player's own men: picking, following, riding, fighting, letting go.
// A stand-in for the game executes the same commands the plugin sends.
#include "../Models.h"
#include "../Ride.h"
#include "../Mansion.h"
#include "../District.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
using namespace wz;
#ifdef WZ_III
int main() { std::puts("OK: soldiers are Vice City only"); }
#else
using Word=std::uintptr_t; using Byte=std::uint8_t;
#define __thiscall
#define __cdecl
struct Car; 
struct Man { Vec p{},goal{}; float hp=100; int type=13,model=95,objective=0; Man* foe=nullptr; Man* leader=nullptr; Car* car=nullptr; Car* want=nullptr; bool in=false,down=false,seated=false; Byte owner=1; bool lazy=false; int gun=0; };
struct Car { Vec p{},v{}; int seats=3,used=0; float hp=1000; };
struct Pool { void* objects=nullptr; Byte* flags=nullptr; int size=0; };
constexpr int slots=40;
Man people[slots]{}; Byte flags[slots]{};
Man tommy{}; Car ride{}; Car other{};
Time clockMs=1000; Director manager{};
struct { Word getPed=1,pedType=0x3D4,inCar=0x3AC,health=0x354; unsigned kill=8; } g;
struct { Word velocity=0x70; } road;
int blips=0,made=0; std::wstring said; std::string wrote;
void notice(const wchar_t* t) { said=t; } void record(const char* t) { wrote=t; }
bool healthy(void* p) { return p && static_cast<Man*>(p)->hp>0; }
template<class T> T field(const void* p,Word k) {
    if(p==&ride || p==&other) { if constexpr(std::is_same_v<T,Vec>) return static_cast<const Car*>(p)->v; else { assert(false); return T{}; } }
    const Man& m=*static_cast<const Man*>(p);
    if constexpr(std::is_same_v<T,Vec>) { assert(k==0x34); return m.p; }
    else if constexpr(std::is_same_v<T,void*>) return k==0x3A8?static_cast<void*>(m.car):static_cast<void*>(m.foe);
    else if constexpr(std::is_same_v<T,short>) return short(m.model);
    else if constexpr(std::is_same_v<T,Byte>) return k==0x160?m.owner:Byte(m.in);
    else if constexpr(std::is_same_v<T,unsigned>) return k==0x184?unsigned(Word(m.leader)):unsigned(m.objective);
    else return T(m.type);
}
void* pedOf(int ref) { return (ref>>8)<slots && flags[ref>>8]==Byte(ref) ? people+(ref>>8) : nullptr; }
int carOf(void* c) { return c==&ride?5:c==&other?6:-1; }
void* vehicle(int ref) { return ref==5?&ride:ref==6?&other:nullptr; }
template<class T> T at(Word a) {
    if constexpr(std::is_same_v<T,void*(*)(int)>) return &pedOf;
    else if constexpr(std::is_same_v<T,int(*)(void*)>) return &carOf;
    else { Man* m=nullptr; for(auto& x:people) if(a==Word(&x)+0x354) m=&x; assert(m); return &m->hp; }
}
struct Native {
    static bool vercettiSkin(int m) { return m==95 || m==96 || m==118; }
    Pool* pool{}; void* player{};
    static bool kept(void* p) { return static_cast<Man*>(p)->owner==2 && static_cast<Man*>(p)->lazy; }
    Actor hero() const { Actor a{}; a.id={player,-7}; a.guest=true; return a; }
    Man& m(const Actor& a) { return *static_cast<Man*>(a.id.ptr); }
    bool same(const Actor& a) { return a.id.ptr==player || (a.id.ptr && pedOf(a.id.ref)==a.id.ptr && m(a).type==a.spec.type && m(a).model==a.spec.model); }
    bool live(const Actor& a) { return same(a) && m(a).hp>0 && !m(a).in; }
    bool canAct(const Actor& a) { return !m(a).down; }
    Status inspect(int) { return {1,0,true}; }
    int weaponModel(int gun) { return gun+250; }
    void loose(const Actor& a) { m(a).objective=0; } void equip(const Actor& a) { m(a).gun=a.spec.gun; } void draw(const Actor&) {} void unarmed(const Actor& a) { m(a).gun=0; }
    void prime(const Actor&,int,int) {} void acknowledge(const Actor&) {} void keep(const Actor&) {}
    void standDown(const Actor& a) { assert(!m(a).leader); m(a).objective=0; }
    void cancelMove(const Actor& a) { m(a).objective=0; m(a).foe=nullptr; m(a).want=nullptr; }
    bool engaged(const Actor& a,const Actor& b) { return m(a).objective==8 && m(a).foe==b.id.ptr; }
    bool hostile(const Actor& a) { return m(a).objective==8; }
    void attack(const Actor& a,const Actor& b) { assert(live(a) && live(b)); m(a).objective=8; m(a).foe=&m(b); }
    Vec position(const Actor& a) { return m(a).p; }
    bool lane(Vec,Vec) { return true; } bool stand(Vec&) { return true; }
    void move(const Actor& a,Vec p) { m(a).objective=25; m(a).goal=p; }
    bool concealed(Vec p,float) { return p.y<static_cast<Man*>(player)->p.y; }          // behind his back
    void undo(const Actor& a) { assert(same(a)); flags[a.id.ref>>8]=0x80; m(a)=Man{}; }
    void flee(const Actor& a,const Actor& b) { m(a).objective=10; m(a).foe=&m(b); }
    bool running(const Actor& a) { return m(a).objective==25; }
};
bool wantModel(Native&,int,bool) { return true; }
struct { bool allow=true; bool detach(Native&,void*) { return allow; } } streetLife;
int runCommand(const Command& c,int local=-1) {
    assert(c.valid);
    unsigned short op; std::memcpy(&op,c.bytes,2);
    int v[2]={0,0}; for(int i=0,o=2;i<2 && o<c.used && c.bytes[o]==1;++i,o+=5) std::memcpy(v+i,c.bytes+o+1,4);
    if(op==0x0164 ) { --blips; return local; }
    if(op==0x0165 || op==0x0168 || op==0x018B) return local;
    Man* m=static_cast<Man*>(pedOf(v[0])); assert(m);
    switch(op) {
        case 0x0187: ++blips; return 100+made++;
        case 0x01DF: assert(v[1]==0); m->leader=&tommy; break;
        case 0x01E0: m->leader=nullptr; break;
        case 0x01D4: m->objective=17; m->want=static_cast<Car*>(vehicle(v[1])); break;
        case 0x01D3: assert(vehicle(v[1])==m->car); if(m->in) { m->in=false; --m->car->used; m->car=nullptr; m->objective=0; } break;
        default: assert(false);
    }
    return local;
}
struct { bool now=false; bool holds(void*) const { return false; } } party;
#include "../Soldiers.inl"
#include "../Leavers.inl"
Pool pool{people,flags,slots};
Native w{&pool,&tommy};
void game(float dt) {
    if(tommy.in) tommy.p=ride.p;
    for(auto& m:people) if(m.hp>0 && !m.down) {
        const auto go=[&](Vec to,float v) { Vec d=to-m.p; const float n=std::sqrt(square(d)); if(n>v*dt) m.p=m.p+d*(v*dt/n); else { m.p=to; return true; } return false; };
        if(m.in) { m.p=m.car->p; continue; }
        if(m.objective==17 && m.want) { if(go(m.want->p,5.f) && m.want->used<m.want->seats) { m.in=true; m.car=m.want; ++m.car->used; m.want=nullptr; } }
        else if(m.objective==25) { if(go(m.goal,5.f)) m.objective=0; }
        else if(m.objective==0 && m.leader && !m.lazy && square(m.leader->p-m.p)>9.f) go(m.leader->p,4.5f);
    }
}
void run(float seconds,const Fight* f=nullptr) { for(int i=0;i<int(seconds*20);++i) { clockMs+=50; game(.05f); soldiers.tick(w,tommy.p,tommy.in,f); } }
void press(Vec look={0,1,0}) { clockMs+=400; soldiers.pick(w,tommy.p,look); }
Man& put(int i,Vec p,int type=13,int model=95) { people[i]=Man{}; people[i].p=people[i].goal=p; people[i].type=type; people[i].model=model; flags[i]=Byte(3+i%5); return people[i]; }
void fresh() { for(auto& f:flags) f=0x80; for(auto& p:people) p=Man{}; tommy=Man{}; tommy.type=0; tommy.model=0; ride=other=Car{}; blips=0; soldiers.reset(); }
int main() {
    // He takes the one he looks at, not the nearest one behind his back.
    fresh();
    put(0,{0,-2,0}); put(1,{0,4,0}); put(2,{1,5,0},13,96); put(3,{2,3,0},8,85); put(4,{0,3,0},13,95).owner=2;
    press(); assert(soldiers.count()==1 && people[1].leader==&tommy && !people[0].leader && people[1].gun==uzi && people[1].hp==200 && blips==1);
    assert(said==L"Soldier 1 of 3 is with you");
    press(); press({0,-1,0}); assert(soldiers.count()==3 && blips==3 && people[2].leader && people[0].leader && !people[3].leader && !people[4].leader);
    put(5,{0,1,0}); press(); assert(soldiers.count()==3 && !people[5].leader);      // full
    // They walk along, and a lazy one is called over.
    people[2].lazy=true;
    tommy.p={0,40,0}; run(16);
    for(int i=0;i<3;++i) assert(square(people[i].p-tommy.p)<9.f*9.f);
    // Into the car, off, and out again.
    people[2].lazy=false;
    ride.p=tommy.p+Vec{3,0,0}; tommy.in=true; tommy.car=&ride; run(9);
    for(int i=0;i<3;++i) assert(people[i].in && people[i].car==&ride);
    ride.v={0,.5f,0}; for(int i=0;i<200;++i) { ride.p.y+=1.f; run(.05f); }
    assert(soldiers.count()==3);
    ride.v={}; tommy.in=false; tommy.car=nullptr; tommy.p=ride.p+Vec{-2,0,0}; run(4);
    for(int i=0;i<3;++i) assert(!people[i].in && people[i].leader==&tommy);
    // A car with one seat: the others stay, and are told so when he is gone.
    ride.seats=1; ride.used=0; tommy.in=true; tommy.car=&ride; run(24);
    int inside=0; for(int i=0;i<3;++i) inside+=people[i].in; assert(inside==1);
    ride.p.y+=200; run(2); assert(soldiers.count()==1 && blips==1);
    tommy.in=false; tommy.car=nullptr; run(4);
    soldiers.release(w); assert(!soldiers.count() && !blips); for(auto& p:people) assert(!p.leader);

    // Somebody goes for the player: they shoot back, not at the police, and
    // come back to his side when it is over.
    fresh(); put(0,{1,2,0}); put(1,{-1,2,0}); press(); press(); assert(soldiers.count()==2);
    Man& foe=put(6,{0,15,0},8,85); foe.objective=8; foe.foe=&tommy;
    Man& cop=put(7,{0,6,0},6,1); cop.objective=8; cop.foe=&tommy;
    Man& calm=put(8,{0,5,0},8,86); (void)calm;
    run(2); for(int i=0;i<2;++i) assert(people[i].objective==8 && people[i].foe==&foe);
    foe.hp=0; run(2); for(int i=0;i<2;++i) assert(people[i].objective==0 && people[i].leader==&tommy);
    // The waves: everybody of theirs is a target and gets a mark on the radar.
    Fight f{}; Random r{7}; Settings c{}; f.planRaid(r,c,clockMs,{"Haitians",8,85});
    for(int i=0;i<3;++i) { Man& e=put(10+i,{float(i)*3,18,0},8,85); f.actors[i].id={&e,(10+i)<<8|flags[10+i]}; f.actors[i].spec.model=85; }
    Actor list[5]; int n=0; soldiers.list(list,n); f.guests(list,n,w.hero());
    run(2,&f); assert(blips==5); for(int i=0;i<2;++i) assert(people[i].objective==8 && people[i].foe->type==8);
    people[10].hp=0; run(1,&f); assert(blips==4);
    run(1); assert(blips==2);
    // One dies, one is sent home, one turns on him.
    people[0].hp=0; run(1); assert(soldiers.count()==1 && blips==1 && said==L"You lost one of your men");
    people[0].p={90,0,0}; tommy.p=people[1].p+Vec{0,-1.5f,0}; press(); assert(!soldiers.count() && !blips && !people[1].leader);
    press(); assert(soldiers.count()==1); people[1].objective=8; people[1].foe=&tommy; run(1); assert(!soldiers.count() && !blips);
    // Not somebody who is busy, and not in an empty street.
    fresh(); put(0,{0,3,0}); streetLife.allow=false; press(); assert(!soldiers.count()); streetLife.allow=true;
    people[0].p={0,30,0}; press(); assert(!soldiers.count() && said==L"None of your crew is close enough");
    // The game reuses the slot for somebody else.
    people[0].p={0,3,0}; press(); assert(soldiers.count()==1); flags[0]=9; run(1); assert(!soldiers.count() && !blips);
    // The block is won. Whoever is seen runs, whoever is not is gone. Others,
    // bodies, drivers, a mission's man and the next block stay as they are.
    {
        fresh(); tommy.p={-945,110,9};
        const Vec o=tommy.p; const auto rel=[&](float x,float y) { return o+Vec{x,y,0}; };
        put(0,rel(3,30),8,85); put(1,rel(0,-30),8,86); put(2,rel(0,-8),8,85); put(3,rel(2,20),13,95); put(4,rel(0,-40),8,85).hp=0;
        put(5,rel(0,-40),8,85).owner=2; put(6,rel(0,-41),8,85).in=true; put(7,rel(1,-40),7,83); put(8,Vec{-945,420,9},8,85); put(9,Vec{-945,-260,9},8,85);
        Man& brave=put(10,rel(4,12),8,85); brave.objective=8; brave.foe=&tommy;
        Leavers l{}; l.begin(3,8);
        for(int i=0;i<400;++i) { clockMs+=50; l.tick(w,tommy.p); }
        assert(people[0].objective==10 && people[2].objective==10 && flags[1]==0x80 && brave.objective==8);
        for(int i:{3,4,5,6,7,8,9}) assert(flags[i]!=0x80 && people[i].objective==0);
        put(11,rel(0,-35),8,85);
        for(int i=0;i<1600;++i) { clockMs+=50; l.tick(w,tommy.p); }
        assert(flags[11]==0x80 && !l.type && wrote=="Turf - Little Haiti cleared: 2 ran, 2 gone");
        put(12,rel(0,-35),8,85); for(int i=0;i<100;++i) { clockMs+=50; l.tick(w,tommy.p); } assert(flags[12]!=0x80);
    }
    std::puts("OK: picking, following, riding along, shooting back, waves on the radar, letting go, a won block empties");
}
#endif
