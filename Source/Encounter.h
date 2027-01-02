#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wz {
using Time = std::uint32_t;
struct Vec { float x, y, z; };
inline Vec operator+(Vec a, Vec b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
inline Vec operator-(Vec a, Vec b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline Vec operator*(Vec a, float s) { return {a.x*s,a.y*s,a.z*s}; }
inline Vec across(Vec a) { return {a.y,-a.x,0}; }
inline float dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y; }
inline float square(Vec a) { return dot(a,a)+a.z*a.z; }
inline Vec unit(Vec a) {
    float n = dot(a,a);
    return n>0.00001f ? Vec{a.x,a.y,0}*(1.f/std::sqrt(n)) : Vec{0,1,0};
}
inline bool valid(Vec a) { return square(a)<1.0e9f; }
inline bool due(Time now, Time when) { return (now-when)<0x80000000u; }
struct Random {
    Time state=1;
    Time next() { state ^= state<<13; state ^= state>>17; state ^= state<<5; return state; }
    int roll(int n) { return static_cast<int>(next()%n); }
    float jitter(float half) { return half*(roll(2001)-1000)*.001f; }
};
struct Settings {
    bool enabled=true, automatic=true;
    int size=10, rifles=62, initial=40, minGap=150, maxGap=300, duration=110;
    int minimum=10, activeLimit=8, reserves=4, localGap=60, blockDistance=0;
    // v0.19: wars the player starts himself, and what the winner gets.
    int raidKills=3, raidSize=15, soldiers=3, soldierKey='G';
    bool takeTurf=true, warnings=true, keepTurf=true, turfMap=true, rivalWork=true, warnedWar=true;
    int respectMeters=1; bool respect=true, gangHits=true; // v0.28, GTA III
    // v0.10: a war builds up, comes in waves and leaves an aftermath.
    int buildUp=13;               // seconds of standoff before the first shot. 0 = shoot on arrival
    int backOff=10;               // percent of automatic standoffs that cool down
    int front=6;                  // members per crew in the standoff, the rest join in waves
    int aftermath=11;             // seconds the winners hold the street
    int accuracy=40, toughness=150; // fighters only: 0-100 aim, percent of normal health
    bool turfWars=true;           // the gang that owns the block is always one of the two
    bool gangLife=true;
    int corners=2, walkers=1, lifeMembers=16;
    // v0.11: men at work at each Vercetti business, and the distance wars keep.
    int crew=6, businessPeace=150;
    bool businessCars=true;
    int slowSpeed=9;              // m/s: automatic wars wait until the player is slower. 0 = never wait
    int requestKey=0x75, toggleKey=0x77, altRequest='K', altToggle='L';
    bool messages=true, manualPump=true;
    bool varied=true, tactics=true;
    bool streetLife=true, foot=true, cruising=true, social=true, cards=true;
    bool goons=true, barCrew=true, standoffs=true, police=true;
    bool refreshments=true, cabs=true, homes=true;
    bool mansionLife=true,peacefulEstate=true;
    int mansionGroups=2;
    int posts=1, cruiseGap=35, policeDelay=22;
    int maximum=12, reinforcements=85, driveChance=30, rideChance=35, driveKey='M';
};
struct Crew { const char* name; int pedType, skin; };
struct Frame {
    Vec player, forward;
    bool driving, allowed, request, toggle, car=false, handInProgress=false;
    bool peace=false;             // too close to one of the player's businesses
    int host=0;                   // ped type of the gang that owns this block, 0 = nobody
    const Crew* raid=nullptr;     // the player just picked a fight with this gang
    int posse=0;                  // only this many come, and the block is not at stake
};
// Two outfits per gang, mixed. The two "Hoods" outfits of GTA III are the Red
// Jacks and the Nines, who are enemies, so a group of Hoods wears one colour.
inline int outfit(const Crew& c,int man,int group) {
#ifdef WZ_III
    // D-Ice's Red Jacks fight the Cartel. The Nines sell its SPANK.
    if(c.pedType==13) { (void)group; return c.skin; }
#else
    (void)group;
#endif
    return c.skin+(man&1);
}
// How many of a gang carry an SMG, in percent. Ped types mean other gangs in the
// other game, so each has its own list. GTA III's is what its script hands out
// (0x0237): Uzis for the Yakuza, the Cartel and the Hoods, pistols for the rest.
constexpr int smgShare(int type) {
#ifdef WZ_III
    return type==13?72:type==10 || type==12?60:24;
#else
    return type==9 || type==12?72:38;                   // Sharks and Bikers
#endif
}
struct Rivalry { Crew a,b; };
#ifdef WZ_III
constexpr Rivalry pairs[]={
    {{"Mafia",7,10},{"Triads",8,12}},
    {{"Diablos",9,14},{"Mafia",7,10}},
    {{"Yakuza",10,16},{"Cartel",12,20}},
    {{"Yardies",11,18},{"Diablos",9,14}},           // v0.28: the Cartel are their partners
    {{"Hoods",13,22},{"Cartel",12,20}},
    {{"Mafia",7,10},{"Cartel",12,20}},
    {{"Triads",8,12},{"Diablos",9,14}},
    {{"Yakuza",10,16},{"Yardies",11,18}}
};
constexpr int pistol=2, uzi=3, rifle=5;
#else
// v0.33. Where the story is with Sonny Forelli. His men move into Viceport when
// Diaz is dead, and what is left of them stays there when Sonny is.
enum class Mob { Away, Moved, Beaten };
inline Mob mob=Mob::Away;
constexpr Crew diaz{"Diaz",10,89}, forelli{"Forelli",11,0}, vercetti{"Vercetti",13,95};
constexpr Rivalry pairs[]={
    {{"Cubans",7,83},{"Haitians",8,85}},
    {{"Sharks",9,87},{"Bikers",12,93}},
    {{"Sharks",9,87},{"Cubans",7,83}},
    {{"Bikers",12,93},{"Haitians",8,85}},
    {vercetti,forelli}, {diaz,vercetti}, {forelli,diaz},
    {diaz,{"Cubans",7,83}}, {forelli,{"Sharks",9,87}}, {vercetti,{"Bikers",12,93}}
};
constexpr int pistol=17, uzi=23, rifle=27;
#endif
constexpr int maxOpening=16, maxReserves=8;
constexpr int capacity=2*(maxOpening+maxReserves)+2;
struct Spec { int type, model, gun; };
struct Identity { void* ptr=nullptr; int ref=-1; };
struct Actor {
    Spec spec{};
    Identity id{};
    int target=-1;
    Time ordered=0, nextAction=0, movingUntil=0;
    bool moving=false, retreat=false, entering=false;
    Vec destination{};
    Time engageAt=0;              // nobody reacts to the first shot in the same instant
    float full=0;                 // health on arrival, to notice a hit during a standoff
    bool settled=false, drawn=false, patient=false;
    // v0.13: the place he holds, and what he has been through.
    int post=-1, leg=0;
    bool posted=false, held=false, shaken=false, fell=false, stays=false;
    float last=0;
    Time since=0, seen=0, checked=0;
    bool guest=false;             // the player or one of his men: a target, never ordered around here
};
enum class Stage { Standoff, War, Aftermath };
struct Fight {
    Actor actors[capacity]{};
    Vec spots[capacity]{}, center{};
    int count=0, pairIndex=-1, attempts=0;
    int opening=0, liveLimit=0, sent[2]{}, peak[2]{}, stalled=0, entryChecks=0;
    int pattern=0, lead=0;
    Time arrival[2]{}, nextEntry=0;
    Vec gates[2]{}, rally[2]{}, inward[2]{};
    bool mobilizing=false, faceOff=false;
    Stage stage=Stage::War;
    bool waves=false, cooling=false;
    int front=0, aim=0, grit=100, holdFor=0, winner=-1, backOff=0;
    Time tension=0, opened=0, nextGesture=0, holdUntil=0;
    const char* outcome=nullptr;
    // How many of each crew may be on the street in this stage.
    int limit() const { return stage==Stage::Standoff ? std::min(front,liveLimit) : liveLimit; }
    bool openingDone() const { return sent[0]>=opening && sent[1]>=opening; }
    bool manual=false, tactics=false, backup=false, driveBy=false, carKey=false, transport=false;
    int reinforcements=0, relief=-1, tries=0, maneuvers=0;
    Time reliefAt=0, calledAt=0;
    Vec axis{};
    Random decisions{};
    int total() const { return count+reinforcements; }
    int team(int i) const { return i<count ? int(i>=side()) : relief; }
    // v0.19: the owners of a block against the player, in three waves.
    bool raid=false, won=false, seek=false, hit=false;
    Crew host{};
    int wave=0, waveSize[3]{}, blocked=0;
    Time waveAt=0;
    Vec origin{};
    static constexpr int maxGuests=6;     // his men first, he himself last
    Time since=0;
    int side() const { return count/2; }
    // Opening strength and reserves are separate from the simultaneous actor budget.
    void plan(Random& rng, const Settings& cfg, bool requested, Time time, int prior, int previousSize=0, int dry=0, bool forceCar=false, int host=0) {
        { const Fight blank{}; *this=blank; }
        const int hi=std::clamp(cfg.maximum,2,maxOpening);
        const int lo=std::clamp(cfg.minimum,2,hi);
        int n=cfg.varied ? lo+rng.roll(hi-lo+1) : std::clamp(cfg.size,2,maxOpening);
        if(cfg.varied && hi>lo && n==previousSize) n=(n==hi ? lo : n+1);
        if(cfg.varied && n==2 && hi>=3 && dry>=2 && cfg.rifles>0) n=3;
        opening=n;
        count=(opening+std::clamp(cfg.reserves,0,maxReserves))*2;
        liveLimit=std::min(opening,std::clamp(cfg.activeLimit,2,maxOpening));
        pattern=rng.roll(3);
        lead=rng.roll(2);
        tactics=cfg.tactics;
        backup=rng.roll(100)<cfg.reinforcements;
        driveBy=forceCar || rng.roll(100)<cfg.driveChance;
        carKey=forceCar;
        faceOff=cfg.standoffs && !driveBy && pattern==2;
        transport=backup && rng.roll(100)<cfg.rideChance;
        decisions.state=rng.next()|1u;
        manual=requested;
        since=time;
        constexpr int num=sizeof(pairs)/sizeof(pairs[0]);
        pairIndex=prior<0 ? rng.roll(num) : (prior+1+rng.roll(num-1))%num;
#ifndef WZ_III
        if(!cfg.goons) while(pairs[pairIndex].a.pedType==11 || pairs[pairIndex].b.pedType==11)
            pairIndex=(pairIndex+1)%num;
#endif
        if(host && cfg.turfWars) {
            // Somebody comes to this block for the gang that lives here.
            int fits[num],n0=0;
            for(int i=0;i<num;++i) if((pairs[i].a.pedType==host || pairs[i].b.pedType==host) &&
                (cfg.goons || host==11 || (pairs[i].a.pedType!=11 && pairs[i].b.pedType!=11)) && i!=prior) fits[n0++]=i;
            if(n0) pairIndex=fits[rng.roll(n0)];
        }
        auto pair=pairs[pairIndex];
        if(rng.roll(2)) std::swap(pair.a,pair.b);
        if(host && cfg.turfWars && pair.b.pedType==host) std::swap(pair.a,pair.b);
        aim=cfg.accuracy; grit=cfg.toughness;
        if(cfg.buildUp>0) {
            waves=true;
            stage=Stage::Standoff;
            faceOff=false;
            if(pattern==0) pattern=1;
            front=std::clamp(cfg.front,2,opening);
            // A key press shows the same build-up, just shorter.
            int ms=cfg.buildUp*(800+rng.roll(500));
            tension=Time(forceCar?std::min(ms,5500):requested?ms*6/10:ms);
            backOff=requested?0:cfg.backOff;
            holdFor=cfg.aftermath*(800+rng.roll(450));
        }
        int heavy = n>=3 && cfg.rifles>0 && (dry>=2 || rng.roll(100)<cfg.rifles) ? rng.roll(2) : -1;
        for(int team=0;team<2;++team) {
            auto crew=team ? pair.b : pair.a;
            int variant=rng.roll(2);
            // Some crews favor SMGs. Always retain both basic weapon types.
            int guns[maxOpening+maxReserves]={pistol,uzi};
            const int smgChance=smgShare(crew.pedType);
            for(int k=2;k<side();++k) guns[k]=rng.roll(100)<smgChance?uzi:pistol;
            if(heavy==team) guns[2]=rifle;
            if(n>=8 && heavy>=0 && cfg.rifles>0 && (team!=heavy || rng.roll(100)<35))
                guns[n-1]=rifle;
            for(int k=n-1;k>0;--k) std::swap(guns[k],guns[rng.roll(k+1)]);
            for(int k=0;k<side();++k)
                actors[team*side()+k].spec={crew.pedType,outfit(crew,k+variant,variant),guns[k]};
        }
    }
    #include "Raid.inl"
    #include "Entrances.inl"
    #include "Cover.inl"
    #include "Tactics.inl"
    #include "Standoff.inl"
    template<class World>
    void release(World& w) {
        for(int i=0;i<total();++i) {
            auto& a=actors[i];
            if(a.guest) continue;
            if(a.patient && a.id.ptr && w.live(a)) { w.heed(a,true); a.patient=false; }
            if(a.id.ptr && w.live(a)) loosen(w,a);
            if(a.id.ptr && !a.retreat && w.live(a) && ((waves && (a.settled || a.entering)) || (a.moving && (w.running(a) || w.walking(a))) ||
                    (a.target>=0 && w.engaged(a,actors[a.target])))) w.standDown(a);
        }
    }
};
enum class State { Idle, Loading, Active };
struct Director {
    Settings cfg{};
    Random rng{};
    Fight fight{};
    State state=State::Idle;
    Time next=0, step=0, last=0, lastEnd=0, quietUntil=0;
    int prior=-1, previousSize=0, dry=0;
    Vec lastArea{};
    bool cruiseEligible=false;
    bool initialized=false, wasAllowed=false, hasArea=false;
    // v0.9: how fast the player is going, from its own position.
    Vec lastPlayer{};
    Time sampled=0;
    float speed=0;
    bool tracked=false, passing=false;
    void measure(Time now,Vec p) {
        const Time dt=now-sampled;
        if(tracked && dt<100u) return;
        Vec d=p-lastPlayer; d.z=0;
        const float raw=std::sqrt(square(d))*1000.f/float(dt?dt:1);
        // A respawn, a teleport or a long pause is not driving.
        if(!tracked || dt>2000u || raw>90.f) speed=0;
        else speed+=(raw-speed)*std::min(1.f,float(dt)*.0016f);
        lastPlayer=p; sampled=now; tracked=true;
    }
    bool tooFast() const { return cfg.slowSpeed>0 && speed>float(cfg.slowSpeed); }
    void reset(Time now) {
        state=State::Idle;
        fight=Fight{};
        initialized=true;
        wasAllowed=false;
        hasArea=cruiseEligible=false;
        step=last=quietUntil=now;
        next=now+1000u*cfg.initial;
    }
    template<class World>
    void stop(World& w, Time now, const char* reason) {
        if(state==State::Active) {
            fight.release(w);
            // A manual fight leaves the automatic timer running. Allow a
            // short cleanup interval even if an automatic search is overdue.
            if(!fight.manual) {
                hasArea=cruiseEligible=true;
                lastEnd=now;
                lastArea=fight.center;
                next=now+1000u*(cfg.minGap+rng.roll(1+cfg.maxGap-cfg.minGap));
            }
            quietUntil=now+7500;
        } else {
            quietUntil=now+2800;
            if(!fight.manual) { next=now+4000+rng.roll(3500); cruiseEligible=false; }
        }
        w.log(reason);
        step=now;
        state=State::Idle;
    }
    template<class World>
    void tick(World& w, Time now, const Frame& f) {
        if(!initialized || now-last>30000u) reset(now);
        last=now;
        measure(now,f.player);
        if(f.toggle) {
            cfg.enabled=!cfg.enabled;
            w.log(cfg.enabled ? "Enabled" : "Disabled");
        }
        if(!cfg.enabled || !f.allowed) {
            if(state!=State::Idle) stop(w,now,"Encounter interrupted");
            wasAllowed=false;
            if(f.request) w.log("Request skipped. Need enabled, outdoor free roam.");
            return;
        }
        if(!wasAllowed) { next=now+1000u*cfg.initial; wasAllowed=true; cruiseEligible=false; }
        if(f.car && state==State::Loading) { fight.driveBy=fight.carKey=true; fight.faceOff=false; }
        if(f.raid && !(state!=State::Idle && fight.raid)) {
            // He started it: nothing else is going on until this is settled.
            if(state!=State::Idle) stop(w,now,"Encounter gave way to the player's war");
            fight.planRaid(rng,cfg,now,*f.raid,f.posse);
            state=State::Loading;
            step=now;
            w.log(f.posse?"They come for the player":"The player started a war");
        }
        if(f.request && state==State::Loading && !fight.manual) {
            // Promote the same pending encounter instead of stacking another one.
            fight.manual=true;
            fight.attempts=0;
            fight.since=step=now;
            w.log("Manual request took over pending search");
        } else if(f.request && state!=State::Idle) w.log("Encounter already pending or active");
        if(state==State::Idle) {
            bool newBlock=cruiseEligible && cfg.blockDistance>0 && now-lastEnd>=11500 &&
                square(f.player-lastArea)>float(cfg.blockDistance*cfg.blockDistance);
            if(!f.request && f.handInProgress) return;
            if(!f.request && f.peace) {
                // And no war the moment you walk off the premises.
                if(due(now+20000u,next)) next=now+20000u;
                return;
            }
            if(!f.request && (!cfg.automatic || (!newBlock && !due(now,next)) || !due(now,quietUntil))) return;
            // Two crews set up on foot within about 45 m. Someone driving past is
            // out of range before the second pair arrives (six of the eight
            // finished fights in the v0.7 log), so keep the war for when they slow.
            if(!f.request && tooFast()) {
                if(!passing) { w.log("War ready - waiting for the player to slow down"); passing=true; }
                return;
            }
            passing=false;
            if(!f.request && hasArea && now-lastEnd<1000u*cfg.localGap && square(f.player-lastArea)<36.f*36.f) return;
            fight.plan(rng,cfg,f.request,now,prior,previousSize,dry,f.car,f.host);
            state=State::Loading;
            step=now;
            w.log(f.request?"Manual request":newBlock?"Automatic encounter - new block":"Automatic encounter");
        }
        if(state==State::Active) {
            if(fight.raid) {
                if(square(f.player-fight.origin)>120.f*120.f) { stop(w,now,"Player left the block"); return; }
                if(now-fight.opened>=420000u) { stop(w,now,"The block went quiet"); return; }
            } else if(square(f.player-fight.center)>100.f*100.f) { stop(w,now,"Player left"); return; }
            if(!fight.raid && fight.stage==Stage::War && now-fight.opened>=cfg.duration*1000u) { stop(w,now,"Both crews pulled back"); return; }
            if(fight.mobilizing && due(now,fight.nextEntry)) fight.deploy(w,now,f.player);
        }
        if(!due(now,step)) return;
        if(state==State::Loading) {
            step=now+78;
            if(now-fight.since>=(fight.raid?16000u:8500u)) {
                w.diagnose(fight);
                stop(w,now,"Timed out waiting for models or street");
                return;
            }
            if(!w.ready(fight)) return;
            if(!fight.manual && tooFast()) return;   // sped up again while the models loaded
            if(!fight.place(w,f,rng)) {
                if(fight.attempts>=(fight.raid?150:54)) { w.diagnose(fight); stop(w,now,"No concealed approaches nearby"); }
                return;
            }
            if(!fight.start(w,now)) { w.diagnose(fight); stop(w,now,"Ped pool busy or spawn failed"); return; }
            if(!fight.raid) {
                prior=fight.pairIndex;
                previousSize=fight.opening;
                dry=std::min(2,dry+1);
                for(int i=0;i<fight.count;++i) if(fight.actors[i].spec.gun==rifle) dry=0;
            }
            state=State::Active;
            w.report(fight);
            step=now+450;
        } else {
            step=now+450;
            if(!fight.update(w,now,f.player)) stop(w,now,!fight.raid && square(f.player-fight.center)>62.f*62.f ? "Player drove on" : fight.outcome ? fight.outcome : "Fight resolved");
        }
    }
};
} // namespace wz
