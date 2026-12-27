// An in-memory stand-in for the two game adapters. Test the same car lifecycle
// and opcode encoder that run in the plugin without invoking the game itself.
#include "../Models.h"
#include "../Ride.h"
#include <cassert>
#include <cstdio>
using namespace wz;
using Byte=unsigned char;
struct Person {
    bool alive=true;
    int model=0,type=0,script=2;
    bool seated=true;
    Vec pos{};
};
struct Scene {
    int identity=5; // keep mock car and seat addresses distinct
    Person riders[2],foes[4];
    Vec pos{},velocity{},f{0,1,0};
    int sedan=-1;
    int released=0,returned=0,bullets=0,exits=0,aboard=0,painted=0;
    bool mission=false,car=false,stop=false,blocked=false,missing=false,noCar=false;
    void* driver=nullptr;
    void* passenger=nullptr;
};
Scene scene{};
int wanted=0;                       // the one car this gang drives
Time clockMs=0;
struct { int driver=600,velocity=700,carHp=710; } road;
struct { int pedType=750,inCar=770; } g;
template<class T> T field(void* obj,int off) {
    if constexpr(std::is_same_v<T,void*>) {
        assert(obj==&scene && (off==road.driver || off==road.driver+4));
        return off==road.driver?scene.driver:scene.passenger;
    } else if constexpr(std::is_same_v<T,Vec>) {
        if(obj!=&scene) return static_cast<Person*>(obj)->pos;
        return off==0x14?scene.f:off==0x34?scene.pos:scene.velocity;
    } else {
        if(obj==&scene) return off==0x5C?scene.sedan:1000;
        auto p=static_cast<Person*>(obj);
        return off==g.pedType?p->type:off==0x5C?p->model:off==0x160?p->script:int(p->seated);
    }
}
bool healthy(void* p){ return static_cast<Person*>(p)->alive; }
bool stayAboard(void* p){ auto& m=*static_cast<Person*>(p); assert(p==scene.passenger && m.seated && m.script==2); m.script=1; ++scene.aboard; ++scene.released; return true; }
bool missionOrCutscene(){return scene.mission;}
bool canExitCombatPose(void*){return true;}
bool spaceForCar(){return !scene.noCar;}
void movingRound(Vec start,Vec end,int) {
    assert(!scene.mission && scene.passenger && scene.driver && dot(scene.velocity,scene.f)>0);
    assert(valid(start) && valid(end) && dot(end-start,across(scene.f))>0);
    ++scene.bullets;
}
void* vehicle(int h) { return h==5 && scene.car?&scene:nullptr; }
void record(const char*){}
void notice(const wchar_t*){}
struct Native {
    Status inspect(int) { return {1,0,true}; }
    void request(int,int) {}
    void drop(int) {}
    bool node(Vec p,Vec& dest) { dest=p; return true; }
    bool stand(Vec& p) { p.z=1; return !scene.blocked; }
    bool concealed(Vec,float) { return !scene.blocked; }
    bool visible(Vec,Vec){return true;}
    bool lane(Vec,Vec){return !scene.blocked;}
    bool lane(Vec p,Vec want,Lane& l){l.at=p;l.dir=unit(want);return !scene.blocked;}
    bool available(Spec){return true;}
    bool room(int) {return true;}
    bool live(const Actor& a){return healthy(a.id.ptr) && !field<Byte>(a.id.ptr,g.inCar);}
    Vec position(const Actor& a){return field<Vec>(a.id.ptr,0x34);}
    void equip(const Actor& a){assert(a.spec.gun==uzi);}
};
void* passengerRef(const Native&,int h){return h==6 || h==7?&scene.riders[h-6]:nullptr;}
int runCommand(const Command& c,int local=-1) {
    assert(c.valid);
    int ip=0;
    auto get=[&](auto value) {
        assert(ip+int(sizeof(value))<=c.used);
        std::memcpy(&value,c.bytes+ip,sizeof(value)); ip+=sizeof(value); return value;
    };
    int op=get(std::uint16_t{});
    auto integer=[&](){ assert(get(Byte{})==1); return get(int{}); };
    auto number=[&](){ assert(get(Byte{})==6);
#ifdef WZ_III
        return float(get(std::int16_t{}))/16.f;
#else
        return get(float{});
#endif
    };
    auto point=[&](){return Vec{number(),number(),number()};};
    auto output=[&](){assert(get(Byte{})==3);assert(get(std::uint16_t{})==0);};
    int answer=-1;
    if(op==0xA5) {
        scene.sedan=integer(); assert(scene.sedan==wanted); scene.pos=point(); output(); scene.car=true; answer=5;
    } else if(op==0x01C3) {
        output(); assert(local==5); ++scene.returned;
    } else if(op==0x01C2) {
        output(); assert(local==6 || local==7); ++scene.released;
        scene.riders[local-6].script=1;
    } else if(op==0x01D3) {
        int who=integer(); assert(who==6 || who==7); assert(integer()==5); ++scene.exits;
    } else {
        assert(integer()==5);
        if(op==0x129 || op==0x1C8) {
            int seat=op==0x129?0:1;
            auto& p=scene.riders[seat];
            p.type=integer(); p.model=integer();
            if(seat) assert(integer()==0);
            output();
            if(!seat || !scene.missing) {
                answer=6+seat;
                if(!seat) scene.driver=&p; else scene.passenger=&p;
            }
        } else if(op==0x175) {
            float angle=number()*.017453293f;
            scene.f={-std::sin(angle),std::cos(angle),0};
        } else if(op==0xA7 || op==0x2C2) {
            assert(valid(point()));
        } else if(op==0xAD) {
            assert(number()>0.f);
        } else if(op==0xAE) {
            int drivingStyle=integer(); assert(drivingStyle==2 || drivingStyle==0);
        } else if(op==0x229) {
            assert(!integer() && !integer()); ++scene.painted;
        } else if(op==0xA9) {
            scene.stop=true;
        } else assert(op==0xA8);
    }
    assert(ip==c.used);
    return answer;
}
#include "../Support.inl"
int main() {
    for(int mode=0;mode<10;++mode) {
        scene=Scene{};
        clockMs=400;
        Native world{};
        Fight b{};
        b.count=4; b.axis={1,0,0}; b.center={0,30,1}; b.since=b.calledAt=clockMs;
        b.transport=b.backup=mode==1;
        b.relief=0;
        b.driveBy=!b.transport;
        scene.blocked=mode==2;
        scene.missing=mode==3;
        scene.noCar=mode==4;
        for(int i=0;i<4;++i) {
            auto& p=scene.foes[i];
            p.seated=false; p.pos={i<2?-8.f:8.f,29.f+float(i%2)*2.f,1};
            b.actors[i].spec={7+i/2,10+i,uzi};
            b.actors[i].id={&p,10+i};
        }
        Vec player{16,0,1};
        support.begin(world,b);
        wanted=gangCar(b.actors[b.side()*support.team].spec.type);
        assert(wanted && support.sedan==wanted);
        support.tick(world,b,player);
        for(int t=1;t<=200 && !support.ended;++t) {
            clockMs+=50;
            if(t==1) {
                scene.pos={0.f,30.f,1.f};
                scene.velocity=scene.f*.11f;
                if(mode==5) scene.mission=true;
                if(mode==6) scene.velocity={};
                if(mode==7) scene.passenger=nullptr;
                if(mode==8) scene.riders[0].alive=false;
                if(mode==9) scene.car=false; // recycled car handle
            }
            if(scene.stop) scene.velocity={};
            if(scene.exits==2) for(auto& p:scene.riders) p.seated=false;
            support.tick(world,b,player);
        }
        assert(support.ended);
        assert(scene.bullets==(mode==0?9:0));
        // Nobody is put out on the road when the car simply drives on.
        if(mode==0 || mode==5 || mode==6) assert(scene.aboard==1);
        if(mode==1) assert(!scene.aboard);
        if(mode==1) assert(b.reinforcements==2 && !b.backup && scene.exits==2 && !b.transport);
        if(mode==3) assert(scene.released==1);
        if(mode!=2 && mode!=3 && mode!=4) assert(scene.released==2);
        assert(scene.returned==((mode==2||mode==4||mode==9)?0:1));
    }
    for(int type=7;type<=13;++type) for(bool missing:{false,true}) {
        scene=Scene{};
        scene.missing=missing;
        Native world{};
        DrivePath path{{1,2,1},{1,0,0},{10,2,1},0,270};
        Support car{};
        wanted=gangCar(type);
        const bool bike=onTwoWheels(wanted);
        auto id=car.cruise(world,{type,10,uzi},wanted,path);
        assert(bool(id.ptr)==(!missing || bike) && scene.returned==1 && scene.released==(missing||bike?1:2));
        assert(scene.aboard==int(!missing && !bike) && !scene.stop);
#ifndef WZ_III
        assert(scene.painted==int(type==13) && bike==(type==12));
        for(int other=7;other<type;++other) assert(gangCar(other)!=wanted);
#endif
        assert(!scene.bullets && !scene.exits);
    }
    std::puts("OK: moving bursts, reinforcement car exits, road blocked, pool full, missing seats, driver death, mission, recycled handles");
}
