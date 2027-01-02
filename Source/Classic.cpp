// Classic War Zones v0.32 - 32-bit retail 1.0 English interfaces.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <MinHook.h>
#include <cstdio>
#include <cstring>
#include <cstddef>
#include <cwchar>
#include "SceneLoads.h"
#include "Ride.h"
#include "View.h"
#include "CardTable.h"
#include "District.h"
#include "Respect.h"
#ifndef WZ_III
#include "Turfmap.h"
#endif
#include "Leisure.h"
#include "Mansion.h"
#include "Works.h"
#include "Hands.h"

namespace {
using namespace wz;
using Word = std::uintptr_t;
using Byte = std::uint8_t;
struct Contact { Vec point; float pad; Vec normal; float pad2; Byte flags[8]; };
struct Pool { void* objects; Byte* flags; int size; };
static_assert(sizeof(void*)==4 && sizeof(Contact)==0x28 && sizeof(Vec)==12);
struct Map {
    Word signature, population, pool, player, timer, userPause, codePause, cutscene, mission, replay, keys;
    Word health, state, inCar, pedType, dying;
    Word add, remove, getRef, getPed, give, select, objective, clear, wander, kill;
    Word weaponInfo, gunModel, request, streamOperand, modelOperand;
    Word paths, nearest, vertical, sphere, clearLine, inControl;
};
#ifdef WZ_III
constexpr Map g={
    0x5C1E70,0x4F39A0,0x8F2C60,0x4A1150,0x885B48,0x95CD7C,0x95CDB1,0x95CCF5,0x439410,0x95CD5B,0x6E60D0,
    0x2C0,0x224,0x314,0x32C,48,
    0x4F5280,0x4F56F0,0x4A1A80,0x4A1AA0,0x4CF9B0,0x4CFA60,0x4D83E0,0x4D8DF0,0x4D2750,7,
    0x564FD0,0x4C,0x407EA0,0x40A4AD,0x40A597,
    0x8F6754,0x42CC30,0x4B0DE0,0x4B4710,0x4AEAA0,0x4CE6C0
};
using Update=void (__cdecl*)();
constexpr char name[]="GTAIIIWarZones";
constexpr Word releaseModel=0x40A820, loadPriority=0x40A440, modelObject=0x30, helpMessage=0x5051E0;
#else
constexpr Map g={
    0x667BF0,0x53E5F0,0x97F2AC,0x4BC120,0x974B2C,0xA10B36,0xA10B76,0xA10AB2,0x44FE30,0xA10AF6,0x7D15A8,
    0x354,0x244,0x3AC,0x3D4,54,
    0x53B600,0x53B160,0x4C0020,0x4C0000,0x4FFA30,0x4FF8E0,0x521F10,0x521720,0x4FACC0,8,
    0x5D5710,0x54,0x40E310,0x40B6E3,0x40B824,
    0x9B6E5C,0x437150,0x4D8B00,0x4D3F40,0x4DA560,0x501950
};
using Update=void (__cdecl*)(bool);
constexpr char name[]="ViceCityWarZones";
constexpr Word releaseModel=0x40AD60, loadPriority=0x40B5F0, modelObject=0x28, helpMessage=0x55BFC0;
#endif
template<typename T> T at(Word a) { return reinterpret_cast<T>(a); }
template<typename T> T read(Word a) {
    T v;
    std::memcpy(&v,at<const void*>(a),sizeof(T));
    return v;
}
template<typename T> T field(const void* p, Word offset) { return read<T>(Word(p)+offset); }
// Asking Windows is slow (about 5 microseconds) and men with something in their
// hands ask several times per picture, so an answer holds for one clock tick.
bool canRead(Word a, Word bytes) {
    struct Known { Word page=0,end=0; DWORD tick=0; };
    static Known known[256]{};
    static DWORD home=0;                            // the game's own thread
    if(!home) home=GetCurrentThreadId();
    if(a<=65535) return false;
    const DWORD tick=GetTickCount();
    Known mine{};
    auto& k=GetCurrentThreadId()==home?known[(a>>12)&255u]:mine;
    if(k.page!=(a>>12) || k.tick!=tick || !k.end) {
        MEMORY_BASIC_INFORMATION m{};
        k={a>>12,0,tick};
        if(VirtualQuery(at<void*>(a),&m,sizeof(m))==sizeof(m) && m.State==MEM_COMMIT && !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))
            k.end=Word(m.BaseAddress)+Word(m.RegionSize);
    }
    return k.end>a && bytes<=k.end-a;
}
wchar_t ini[MAX_PATH]{}, journal[MAX_PATH]{}, turfFile[MAX_PATH]{}, respectFile[MAX_PATH]{};
bool logging=true;
Time clockMs=0;
Update original{};
Director manager{};
ModelBatch batch{};
#ifndef WZ_III
SceneLoads sceneLoads{};
#endif
// The drawing side of each game, used by the props and the hands.
struct Scenery { Word transform,render,finish,get,set,effects,visit,hierarchy,ltm,eye,hour,doors,carNodes,refresh,carMade,carFlags; };
#ifdef WZ_III
constexpr Scenery art={0x5B6720,0x5B6820,0x5B67F0,0x5A4410,0x5A43C0,0x48E090,0x59EDD0,0x5B1070,0x5A1CE0,0x6FACF8+0x770,0x95CDA6,
    0x2A4,0x37C,0x474330,0x1F4,0x1F5};
constexpr int walkOrder=21;
int roomNow() { return 0; }                           // GTA III has no separate interiors
#else
constexpr Scenery art={0x65AE90,0x65AF90,0x65AF60,0x649BF0,0x649BA0,0x4A6510,0x640D00,0x649950,0x644D80,0x7E4688+0x7D8,0xA10B6B,
    0x2BC,0x394,0x489360,0x1F8,0x1F9};
constexpr int walkOrder=24;
int roomNow() { return read<int>(0x978810); }
#endif
// Hour of the in-game clock. Cosmetic only: fires are lit after dark.
int gameHour() {
    const int h=read<Byte>(art.hour);
    return h<24?h:12;
}
void notice(const wchar_t* message) {
    if(!manager.cfg.messages || read<Byte>(g.cutscene)) return;
    static wchar_t text[96]{};
    std::wcsncpy(text,message,95);
#ifdef WZ_III
    at<void(__cdecl*)(wchar_t*,bool)>(helpMessage)(text,true);
#else
    at<void(__cdecl*)(const wchar_t*,bool,bool)>(helpMessage)(text,true,false);
#endif
}
void record(const char* msg) {
    if(!logging || !*journal) return;
    static HANDLE file=INVALID_HANDLE_VALUE;       // opened once, closed by Windows
    if(file==INVALID_HANDLE_VALUE) file=CreateFileW(journal,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,
        OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return;
    char line[384];
    int n=std::snprintf(line,sizeof(line),"[%10lu] %s\r\n",static_cast<unsigned long>(clockMs),msg);
    DWORD out=0;
    if(n>0 && n<int(sizeof(line))) WriteFile(file,line,n,&out,nullptr);
}
int option(const wchar_t* key,int fallback,int lo,int hi) {
    if(!*ini) return fallback;
    return std::clamp(int(GetPrivateProfileIntW(L"WarZones",key,fallback,ini)),lo,hi);
}
// Who took which block. A small text file next to the plugin, never the save.
Ledger ledger{};
void saveTurf() {
    ledger.note(clockMs,holdings);
    if(!manager.cfg.keepTurf || !*turfFile) return;
    static char text[4096];
    const int n=ledger.write(text,sizeof(text));
    if(!n) return;
    HANDLE f=CreateFileW(turfFile,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) { record("Turf file could not be written"); return; }
    DWORD out=0;
    WriteFile(f,text,n,&out,nullptr);
    CloseHandle(f);
}
void loadTurf() {
    if(!manager.cfg.keepTurf || !*turfFile) return;
    HANDLE f=CreateFileW(turfFile,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return;
    static char text[4096]{};
    DWORD got=0;
    const bool ok=ReadFile(f,text,sizeof(text)-1,&got,nullptr)!=0;
    CloseHandle(f);
    if(ok && got<sizeof(text)) { text[got]=0; if(!ledger.read(text)) record("Turf file of an older version - blocks start as in the story"); }
}
#ifndef WZ_III
bool forellisWanted=true;           // the setting; cfg.goons also knows whether any are left
#endif
void configure(HMODULE self) {
    DWORD length=GetModuleFileNameW(self,ini,MAX_PATH);
    if(length<5 || length>=MAX_PATH) { *ini=0; return; }
    std::wcscpy(ini+length-4,L".ini");
    std::wcscpy(journal,ini);
    std::wcscpy(journal+length-4,L".log");
    std::wcscpy(turfFile,ini);
    std::wcscpy(turfFile+length-4,L".trf");
    std::wcscpy(respectFile,ini);
    std::wcscpy(respectFile+length-4,L".rsp");
    Settings& c=manager.cfg;
    c.enabled=option(L"Enabled",1,0,1)!=0;
    c.automatic=option(L"Automatic",1,0,1)!=0;
    c.size=option(L"CrewSize",c.size,2,maxOpening);
    c.varied=option(L"VariableCrews",1,0,1)!=0;
    c.maximum=option(L"MaxCrew",c.maximum,2,maxOpening);
    c.minimum=option(L"MinCrew",c.minimum,2,c.maximum);
    c.activeLimit=option(L"LivePerCrew",c.activeLimit,2,maxOpening);
    c.reserves=option(L"Reserves",c.reserves,0,maxReserves);
    c.blockDistance=option(L"NewBlockWar",c.blockDistance,0,600);
    c.localGap=option(L"SameSpotDelay",c.localGap,0,300);
    c.reinforcements=option(L"BackupChance",c.reinforcements,0,100);
    c.rideChance=option(L"BackupCarChance",c.rideChance,0,100);
    c.driveChance=option(L"DriveByChance",c.driveChance,0,100);
    c.driveKey=option(L"DriveByKey",c.driveKey,0,254);
    c.streetLife=option(L"StreetLife",1,0,1)!=0;
    c.foot=option(L"FootPatrols",1,0,1)!=0;
    c.cruising=option(L"PatrolCars",1,0,1)!=0;
    c.social=option(L"Hangouts",1,0,1)!=0;
    c.posts=option(L"PropertyGuards",1,0,2);
    c.cards=option(L"CardTables",1,0,1)!=0;
    c.mansionLife=option(L"MansionLife",1,0,1)!=0;
    c.mansionGroups=option(L"MansionPairs",2,0,3);
    c.peacefulEstate=option(L"QuietEstate",1,0,1)!=0;
    c.refreshments=option(L"Refreshments",1,0,1)!=0;
    c.cabs=option(L"KaufmanCabs",1,0,1)!=0;
    c.homes=option(L"SafehouseGuards",1,0,1)!=0;
#ifdef WZ_III
    c.goons=true;                                          // number 11 is the Yardies here, not the Forellis
#else
    c.goons=forellisWanted=option(L"ForelliSkins",1,0,1)!=0;
    c.barCrew=option(L"BarBrawlCrew",1,0,1)!=0;
#endif
    c.standoffs=option(L"Standoffs",1,0,1)!=0;
    c.police=option(L"PoliceResponse",1,0,1)!=0;
    c.cruiseGap=option(L"PatrolCarGap",35,20,180);
    c.policeDelay=option(L"PoliceDelay",22,12,90);
    c.tactics=option(L"Tactics",1,0,1)!=0;
    c.rifles=option(L"RifleChance",c.rifles,0,100);
    // New names on purpose: an INI kept from v0.9 or older still holds the
    // short timers that made wars pop up every half minute.
    c.initial=option(L"FirstWarDelay",c.initial,3,300);
    // v0.19: rarer, because the player can start his own. Names changed again.
    c.minGap=option(L"CalmMin",c.minGap,8,900);
    c.maxGap=option(L"CalmMax",std::max(c.maxGap,c.minGap),c.minGap,1200);
    c.takeTurf=option(L"TakeTurf",1,0,1)!=0;
    c.raidKills=option(L"KillsForWar",c.raidKills,2,8);
    c.raidSize=option(L"WaveTotal",c.raidSize,6,maxOpening+maxReserves-1);
    c.warnings=option(L"RivalWarnings",1,0,1)!=0;
    c.keepTurf=option(L"KeepTurf",1,0,1)!=0;
    c.respect=option(L"Respect",1,0,1)!=0;
    c.respectMeters=option(L"RespectMeters",1,0,2);
    c.gangHits=option(L"GangHits",1,0,1)!=0;
    c.turfMap=option(L"TurfMap",1,0,1)!=0;
    c.rivalWork=option(L"GangOperations",1,0,1)!=0;
    c.warnedWar=option(L"WarBuildUp",1,0,1)!=0;
    c.soldiers=option(L"Soldiers",c.soldiers,0,5);
    c.soldierKey=option(L"SoldierKey",c.soldierKey,0,254);
    c.buildUp=option(L"BuildUp",c.buildUp,0,40);
    c.backOff=option(L"BackOffChance",c.backOff,0,100);
    c.front=option(L"FirstGroup",c.front,2,maxOpening);
    c.aftermath=option(L"Aftermath",c.aftermath,0,40);
    c.accuracy=option(L"FighterAccuracy",c.accuracy,5,100);
    c.toughness=option(L"FighterHealth",c.toughness,50,400);
    c.turfWars=option(L"TurfWars",1,0,1)!=0;
    c.gangLife=option(L"GangLife",1,0,1)!=0;
    c.corners=option(L"GangCorners",c.corners,0,3);
    c.walkers=option(L"GangWalkers",c.walkers,0,2);
    c.lifeMembers=option(L"GangLifeMembers",c.lifeMembers,3,26);
    c.crew=option(L"MenPerBusiness",c.crew,0,8);
    c.businessCars=option(L"BusinessCars",1,0,1)!=0;
    c.businessPeace=option(L"BusinessPeace",c.businessPeace,0,400);
    c.duration=option(L"MaxShootout",c.duration,15,240);
    c.slowSpeed=(option(L"WarMaxSpeedKmh",32,0,200)*10+18)/36;
    c.requestKey=option(L"RequestKey",c.requestKey,0,254);
    c.toggleKey=option(L"ToggleKey",c.toggleKey,0,254);
    c.altRequest=option(L"BackupRequestKey",c.altRequest,0,254);
    c.altToggle=option(L"BackupToggleKey",c.altToggle,0,254);
    c.messages=option(L"Messages",1,0,1)!=0;
    c.manualPump=option(L"ManualPriorityLoad",1,0,1)!=0;
    logging=option(L"Logging",1,0,1)!=0;
    manager.rng.state=GetTickCount()|1u;
}
bool healthy(void* p) {
    if(!p) return false;
    auto state=field<unsigned>(p,g.state);
    float hp=field<float>(p,g.health);
    return state!=g.dying && state!=g.dying+1 && hp>0 && std::isfinite(hp);
}
struct Kept { void* ptr=nullptr; int ref=-1; bool seen=false; };
struct Native {
    Pool* pool{};
    void* player{};
    void log(const char* msg) const { record(msg); }
    void streamReport() const {
        char buf[300];
        int n=std::snprintf(buf,sizeof(buf),"Models after %d polls (ID=state/flags/renderable)",batch.passes);
        for(int i=0;i<batch.count && n>0 && n<225;++i) {
            const auto& m=batch.items[i];
            n+=std::snprintf(buf+n,sizeof(buf)-n," %d=%d/%02X/%d",m.id,m.status.state,
                             unsigned(m.status.flags),int(m.status.renderable));
        }
        record(buf);
    }
    static void compose(wchar_t* text,int room,const char* a,const char* b="",const char* c="") {
        int n=0;
        for(const char* s:{a,b,c}) while(*s && n<room-1) text[n++]=wchar_t(static_cast<unsigned char>(*s++));
        text[n]=0;
    }
    // Told between two waves, and when the first one is on its way.
    void wave(const Fight& b,int number) const {
        wchar_t text[96]{};
        char line[120];
        if(number==0) compose(text,96,"Here they come. This is war for ",areaNames[areaAt(b.origin)]);
        else compose(text,96,number==1?"They bring more men. Second wave":"The last wave brings the heavy guns");
        notice(text);
        std::snprintf(line,sizeof(line),"Player war - wave %d of 3, %s, %d men",number+1,b.host.name,b.waveSize[std::clamp(number,0,2)]);
        record(line);
    }
    void report(const Fight& b) const {
        streamReport();
        if(b.raid) {
            char line[170];
            std::snprintf(line,sizeof(line),"Player war - %s in %s, %d men, at %.1f %.1f %.1f, entry checks=%d",
                b.host.name,areaNames[areaAt(b.origin)],b.waveSize[0]+b.waveSize[1]+b.waveSize[2],b.origin.x,b.origin.y,b.origin.z,b.entryChecks);
            record(line);
            if(!b.hit) wave(b,0);
            return;
        }
        const Rivalry& pair=pairs[b.pairIndex];
#ifndef WZ_III
        if(b.actors[0].spec.type==11 || b.actors[b.side()].spec.type==11)
            record("Forelli - verified airport crew sgoona / sgoonb");
#endif
        if(batch.simplified) record("Used available same-gang skin or basic weapon");
        // Automatic wars speak for themselves: you see the crews face each other.
#ifndef WZ_III
        // Only when it is about something: a block the player has won.
        const int where=areaAt(b.center);
        if(!b.manual && holdings.owner[where]==vercetti.pedType) {
            const int other=b.actors[b.actors[0].spec.type==vercetti.pedType?b.side():0].spec.type;
            wchar_t text[96]{};
            compose(text,96,other==nativeCrew(where,true).pedType?"They want it back: ":"Somebody wants your block: ",areaNames[where]);
            notice(text);
        }
#endif
        if(b.stage==Stage::Standoff && b.manual) {
            wchar_t text[96]{};
            int n=0;
            auto put=[&](const char* s) { while(*s && n<94) text[n++]=wchar_t(static_cast<unsigned char>(*s++)); };
            put("Trouble nearby - ");
            put(pair.a.name); put(" vs "); put(pair.b.name);
            notice(text);
        } else if(b.manual) notice(L"War Zones - Crews moving in nearby");
        int count[3]{};
        for(int i=0;i<b.count;++i) {
            int weapon=b.actors[i].spec.gun;
            ++count[weapon==pistol?0:weapon==uzi?1:2];
        }
        char buf[240];
        std::snprintf(buf,sizeof(buf),"%s vs %s, planned %dv%d +%d reserves per crew at %.1f %.1f %.1f, pistols=%d Uzi=%d rifles=%d, %s, entry checks=%d",
            pair.a.name,pair.b.name,b.opening,b.opening,b.side()-b.opening,b.center.x,b.center.y,b.center.z,
            count[0],count[1],count[2],b.manual?"manual":"ambient",b.entryChecks);
        log(buf);
    }
    void diagnose(const Fight& b) const {
        streamReport();
        if(b.raid) { if(!b.hit) notice(L"They thought better of it"); }
        else if(b.manual) {
            if(!b.attempts || pendingModel) notice(L"War Zones - Models unavailable. Check log");
            else if(b.attempts>=54) notice(L"War Zones - Look toward a junction and retry");
            else notice(L"War Zones - Could not create both crews");
        }
        int free=0;
        for(int i=0;i<pool->size;++i) free+=(pool->flags[i]&0x80)!=0;
        char text[280];
        const auto& a=b.actors[0].spec;
        const auto& c=b.actors[b.side()].spec;
        Vec origin=field<Vec>(player,0x34);
        std::snprintf(text,sizeof(text),
            "Free slots=%d, probes=%d, player=(%.1f %.1f %.1f), skins=%d/%d, last pending model=%d",
            free,b.attempts,origin.x,origin.y,origin.z,a.model,c.model,pendingModel);
        log(text);
    }
    bool room(int n) const {
        int free=0;
        for(int i=0;i<pool->size;++i) if((pool->flags[i]&0x80) && ++free>=n+10) return true;
        return false;
    }
    // The player as a target. Nobody ever gives him an order.
    static constexpr int heroRef=-7;
    Actor hero() const {
        Actor a{};
        a.id={player,heroRef};
        a.spec={field<int>(player,g.pedType),field<short>(player,0x5C),0};
        a.guest=true;
        return a;
    }
    bool playerOnFoot() const { return healthy(player) && !field<Byte>(player,g.inCar); }
    bool isHero(const Actor& a) const { return a.id.ref==heroRef && a.id.ptr && a.id.ptr==player; }
    bool same(const Actor& a) const {
        if(isHero(a)) return true;
        int ref=a.id.ref;
        void* p=a.id.ptr;
        if(!p || p==player || ref<0 || (ref>>8)>=pool->size || (ref&0x80) ||
           pool->flags[ref>>8] != Byte(ref) || at<void*(__cdecl*)(int)>(g.getPed)(ref)!=p) return false;
        const Byte owner=field<Byte>(p,0x160);
        if(owner!=1 && !(owner==2 && kept(p))) return false;
        return field<short>(p,0x5C)==a.spec.model &&
               field<int>(p,g.pedType)==a.spec.type;
    }
    bool live(const Actor& a) const {
        if(isHero(a)) return healthy(player);          // also behind the wheel
        return same(a) && healthy(a.id.ptr) && !field<Byte>(a.id.ptr,g.inCar);
    }
    // The game deletes random pedestrians that are far away or behind the
    // camera, GTA III from about 25 m. Whole crews vanished as they arrived.
    // While a member is out there he is marked as in use, and handed back as
    // soon as he is near, in view, dead, or no longer ours. Nearby peds keep
    // the ordinary mark, so other mods and the police treat them as usual.
    inline static Kept keeps[80]{};
    static bool kept(void* p) {
        for(const auto& k:keeps) if(k.ptr==p) return true;
        return false;
    }
    void keep(const Actor& a) const {
        if(isHero(a) || !live(a)) return;
        const Vec p=position(a);
        const float d=square(p-field<Vec>(player,0x34));
        const bool want=d>17.f*17.f && d<108.f*108.f && (d>42.f*42.f || outOfFrame(p));
        if(!want) return;                                // sweep() hands him back
        Kept* open=nullptr;
        for(auto& k:keeps) {
            if(k.ptr==a.id.ptr) { k.seen=true; return; }
            if(!k.ptr && !open) open=&k;
        }
        if(!open || field<Byte>(a.id.ptr,0x160)!=1) return;
        *open={a.id.ptr,a.id.ref,true};
        *at<Byte*>(Word(a.id.ptr)+0x160)=2;
    }
    void sweep() const {
        for(auto& k:keeps) if(k.ptr) {
            const int slot=k.ref>>8;
            const bool same=k.ref>=0 && slot<pool->size && !(k.ref&0x80) && pool->flags[slot]==Byte(k.ref) &&
                at<void*(__cdecl*)(int)>(g.getPed)(k.ref)==k.ptr;
            if(!same) { k=Kept{}; continue; }
            if(k.seen && healthy(k.ptr)) { k.seen=false; continue; }
            if(field<Byte>(k.ptr,0x160)==2) *at<Byte*>(Word(k.ptr)+0x160)=1;
            k=Kept{};
        }
    }
    bool canAct(const Actor& a) const { return at<bool(__thiscall*)(void*)>(g.inControl)(a.id.ptr); }
    Vec position(const Actor& a) const { return field<Vec>(a.id.ptr,0x34); }
    inline static int pendingModel=0;
    int weaponModel(int gun) const {
        auto info=at<void*(__cdecl*)(int)>(g.weaponInfo)(gun);
        return info?field<int>(info,g.gunModel):-1;
    }
    Status inspect(int id) const {
        if(id<1 || id>=4096) return {};
        Word stream=read<Word>(g.streamOperand), models=read<Word>(g.modelOperand);
        Word status=stream+0x14*id+8, entry=models+4*id;
        if(!stream || !models || !canRead(status,2) || !canRead(entry,4)) return {};
        Word info=read<Word>(entry);
        if(!info || !canRead(info+modelObject,sizeof(Word))) return {};
        // In these games the clump (ped) and first atomic (weapon) begin
        // at the same offset after the base model information.
        return {read<Byte>(status),read<Byte>(status+1),read<Word>(info+modelObject)!=0};
    }
    void request(int model,int flags) const {
        at<void(__cdecl*)(int,int)>(g.request)(model,flags);
    }
    void drop(int model) const { at<void(__cdecl*)(int)>(releaseModel)(model); }
    void pump() const {
        record("Manual request - one priority-only streaming pass");
        at<void(__cdecl*)(bool)>(loadPriority)(true);
    }
    #include "Wardrobe.inl"
    bool ready(Fight& b) const {
#ifndef WZ_III
        // Every third of Tommy's men is one of the two from Bar Brawl, if they are here
        // in time. A lost slot sends everybody back to his usual clothes.
        for(int t=0;t<2 && !b.raid;++t) if(b.actors[t*b.side()].spec.type==vercetti.pedType) {
            if(batch.passes) {
                bool lost=false;
                for(int k=0;k<b.side();++k) { const Spec& s=b.actors[t*b.side()+k].spec; lost|=s.model>=109 && !(bound(s) && inspect(s.model).loaded()); }
                if(!lost) continue;
                batch.close(*this);
                for(int k=0;k<b.side();++k) { Spec& s=b.actors[t*b.side()+k].spec; if(s.model>=109) s.model=vercetti.skin+(k&1); }
            } else {
                int two[2];
                if(!outfits(two,true,2) && manager.cfg.barCrew && clockMs-b.since<900) return false;
                for(int k=2;k<b.side();k+=3) {
                    const int bar=two[(k/3)&1]>0?two[(k/3)&1]:two[~(k/3)&1];
                    if(bar>0) b.actors[t*b.side()+k].spec.model=bar;
                }
            }
        }
        bool hasMob=b.actors[0].spec.type==11 || b.actors[b.side()].spec.type==11;
        if(hasMob && batch.passes) {
            // A mission or skin plugin can recycle a special slot between
            // placement probes. Never request the new occupant as a fighter.
            for(int i=0;i<2;++i) {
                int slot=sceneLoads.cached[i];
                if(identity(slot)==i && inspect(slot).loaded()) continue;
                batch.close(*this);
                for(int j=0;j<b.count;++j)
                    if(b.actors[j].spec.type==forelli.pedType) b.actors[j].spec.model=j&1;
                break;
            }
        }
        if(hasMob && !batch.passes) {
            int skins[2]{};
            if(outfits(skins,true)) {
                for(int i=0;i<b.count;++i) {
                    Spec& s=b.actors[i].spec;
                    if(s.type==forelli.pedType) s.model=skins[s.model&1];
                }
            } else {
                if(clockMs-b.since<3200 || b.raid) return false;
                outfitReport("Forelli timeout");
                record("Forelli deferred - missing airport pair, selecting other gangs");
                Settings other=manager.cfg;
                other.goons=false;
                b.plan(manager.rng,other,b.manual,clockMs,b.pairIndex,b.opening,0,b.carKey);
            }
        }
#endif
        bool ok=batch.ready(*this,b,clockMs,manager.cfg.manualPump);
        pendingModel=0;
        if(!ok) {
            for(int i=0;i<batch.count;++i)
                if(!batch.items[i].status.loaded()) pendingModel=batch.items[i].id;
        }
        if(batch.passes==1 || batch.passes==12) streamReport();
        return ok;
    }
    bool node(Vec probe,Vec& out,Byte kind=0) const {
        // Get the nearest road node, then check every actual standing and shooting position.
#ifdef WZ_III
        using Nearest=int(__thiscall*)(void*,Vec,Byte,float,bool,bool);
        int id=at<Nearest>(g.nearest)(at<void*>(g.paths),probe,kind,17.f,true,true);
        if(id<0 || id>=4930) return false;
        out=read<Vec>(g.paths+id*0x20);
#else
        using Nearest=int(__thiscall*)(void*,Vec,Byte,float,bool,bool,bool,bool);
        int id=at<Nearest>(g.nearest)(at<void*>(g.paths),probe,kind,17.f,true,true,false,false);
        if(id<0 || id>=9650) return false;
        Word base=g.paths+id*0x14;
        out={read<short>(base+4)*.125f,read<short>(base+6)*.125f,read<short>(base+8)*.125f};
#endif
        if(square(out-probe)>19.f*19.f) return false;
        return true;
    }
    // The same nearest node, with the traffic lane that leaves it.
    bool lane(Vec probe,Vec want,Lane& out) const {
#ifdef WZ_III
        using Nearest=int(__thiscall*)(void*,Vec,Byte,float,bool,bool);
        const int id=at<Nearest>(g.nearest)(at<void*>(g.paths),probe,0,17.f,true,true);
#else
        using Nearest=int(__thiscall*)(void*,Vec,Byte,float,bool,bool,bool,bool);
        const int id=at<Nearest>(g.nearest)(at<void*>(g.paths),probe,0,17.f,true,true,false,false);
#endif
        return pickLane(at<const Byte*>(g.paths),id,want,out) && square(out.at-probe)<=19.f*19.f;
    }
    bool street(Vec probe,Vec& out) const {
        if(!node(probe,out)) return false;
        // Vary the center along the street on repeated attempts.
        out=out+(probe-out)*.37f;
        return true;
    }
    // The game's searches read past their own grid at the north and east edge
    // of the map. Nothing is asked about places out there.
    static bool onMap(const Vec& p) {
#ifdef WZ_III
        constexpr float west=-2000,east=2000;
#else
        constexpr float west=-2400,east=1600;
#endif
        return p.x>west+4 && p.x<east-4 && p.y>-1996 && p.y<1996;
    }
    bool stand(Vec& p) const {
        if(!onMap(p)) return false;
        Contact hit{};
        void* building=nullptr;
        using Ray=bool(__cdecl*)(const Vec&,float,Contact&,void*&,bool,bool,bool,bool,bool,bool,void*);
        Vec from=p+Vec{0,0,2.7f};
        if(!at<Ray>(g.vertical)(from,p.z-3.5f,hit,building,true,false,false,false,false,false,nullptr)
            || !building || !valid(hit.point) || !(hit.normal.z>.80f) || square(hit.point-p)>13.f) return false;
        p=hit.point+Vec{0,0,1.02f};
        using Sphere=void*(__cdecl*)(Vec,float,void*,bool,bool,bool,bool,bool,bool);
        return !at<Sphere>(g.sphere)(p,.82f,nullptr,true,true,true,true,true,false);
    }
    // The ground itself, whatever happens to be parked or standing there now.
    bool floor(Vec& p) const { return ground(p) && !blockedBy(p,.42f,nullptr,false); }
    // Room for one man, next to a wall or a vehicle he is working on.
    bool standBy(Vec& p,void* beside) const { return ground(p) && !blockedBy(p,.36f,beside,true); }
    bool ground(Vec& p) const {
        if(!onMap(p)) return false;
        Contact hit{};
        void* building=nullptr;
        using Ray=bool(__cdecl*)(const Vec&,float,Contact&,void*&,bool,bool,bool,bool,bool,bool,void*);
        const Vec from=p+Vec{0,0,1.5f};
        if(!at<Ray>(g.vertical)(from,p.z-3.5f,hit,building,true,false,false,false,false,false,nullptr)
            || !building || !valid(hit.point) || !(hit.normal.z>.86f) || square(hit.point-p)>13.f) return false;
        p=hit.point+Vec{0,0,1.02f};
        return true;
    }
    bool blockedBy(Vec p,float r,void* skip,bool traffic) const {
        if(!onMap(p)) return true;
        using Sphere=void*(__cdecl*)(Vec,float,void*,bool,bool,bool,bool,bool,bool);
        return at<Sphere>(g.sphere)(p,r,skip,true,traffic,traffic,true,true,false)!=nullptr;
    }
    bool turnedAway(const Actor& a,Vec wanted) const {
        const Vec f=field<Vec>(a.id.ptr,0x14);
        return valid(f) && dot(unit(f),wanted)<.35f;
    }
    // The whole screen is dark, as after loading a game or leaving a house.
    bool faded() const {
#ifdef WZ_III
        return false;
#else
        const float fade=read<float>(0x7E4688+0x910);
        return fade>=250.f && fade<=255.5f;
#endif
    }
    bool line(const Vec& a,const Vec& b,bool cars) const {
        if(!onMap(a) || !onMap(b)) return false;
        using Clear=bool(__cdecl*)(const Vec&,const Vec&,bool,bool,bool,bool,bool,bool,bool);
        return at<Clear>(g.clearLine)(a,b,true,cars,false,true,true,false,false);
    }
    bool visible(Vec a,Vec b) const { return line(a,b,false); }
    bool lane(Vec a,Vec b) const { return line(a,b,true); }
    bool outOfFrame(Vec p) const {
#ifdef WZ_III
        constexpr Word project=0x51C3A0,rsGlobal=0x8F4360;
#else
        constexpr Word project=0x5778B0,rsGlobal=0x9B48D8;
#endif
        Vec screen{};
        float w=0,h=0;
        using Projection=bool(__cdecl*)(const Vec&,Vec*,float*,float*,bool);
        if(!at<Projection>(project)(p,&screen,&w,&h,false)) return true;
        return outsideFrame(screen,read<int>(rsGlobal+4),read<int>(rsGlobal+8),.6f);
    }
    bool concealed(Vec p,float radius) const {
#ifdef WZ_III
        constexpr Word project=0x51C3A0,rsGlobal=0x8F4360,eyeAddress=0x6FACF8+0x770;
#else
        constexpr Word project=0x5778B0,rsGlobal=0x9B48D8,eyeAddress=0x7E4688+0x7D8;
#endif
        int width=read<int>(rsGlobal+4),height=read<int>(rsGlobal+8);
        Vec screen{},eye=read<Vec>(eyeAddress);
        if(!valid(eye) || square(eye-field<Vec>(player,0x34))>40.f*40.f) eye=field<Vec>(player,0x34)+Vec{0,0,.9f};
        float w=0,h=0;
        // Far clipping is disabled. A failed projection here is behind the near plane.
        using Projection=bool(__cdecl*)(const Vec&,Vec*,float*,float*,bool);
        bool front=at<Projection>(project)(p,&screen,&w,&h,false);
        if(!front && square(eye-p)>100.f) return true;
        if(front && outsideFrame(screen,width,height,radius)) return true;
        return blockedView(eye,p,radius,[this](Vec a,Vec b){return visible(a,b);});
    }
    Identity spawn(const Spec& s,const Vec& where) const {
        if(!bound(s)) return {};
#ifdef WZ_III
        auto p=at<void*(__cdecl*)(int,unsigned,const Vec&)>(g.add)(s.type,s.model,where);
#else
        if(s.model>=109 && !inspect(s.model).loaded()) return {};
        auto p=at<void*(__cdecl*)(int,unsigned,const Vec&,int)>(g.add)(s.type,s.model,where,0);
#endif
        return {p,p?at<int(__cdecl*)(void*)>(g.getRef)(p):-1};
    }
    void assignArea(const Actor& a,int area) const {
#ifndef WZ_III
        // Only on a newly created ambient guest in the currently active room.
        if((area==17 || area==2) && read<int>(0x978810)==area && live(a))
            *at<Byte*>(Word(a.id.ptr)+0x5f)=Byte(area);
#else
        (void)a; (void)area;
#endif
    }
    bool fadeCoversRoom() const {
#ifdef WZ_III
        return false;
#else
        float fade=read<float>(0x7E4688+0x910);
        int area=read<int>(0x978810);
        return fade>=250.f && fade<=255.5f && (area==2 || area==17);
#endif
    }
    bool mansionBlip() const {
#ifndef WZ_III
        for(int i=0;i<100;i++) {
            Word trace=0x7d7d38+0x38*i;
            if(!read<Byte>(trace+0x27)) continue;
            int sprite=read<unsigned short>(trace+0x34);
            if(sprite!=29 && sprite!=19) continue;
            Vec p=read<Vec>(trace+0x18);
            if(valid(p) && square(p-venues[Estate].front)<85*85) return true;
        }
#endif
        return false;
    }
    void undo(const Actor& a) const {
        // Only called within the same population tick as AddPed, before AI or damage.
        if(same(a)) at<void(__cdecl*)(void*)>(g.remove)(a.id.ptr);
    }
    void glance(const Actor& a,const Actor& b) const {
#ifndef WZ_III
        if(!live(a) || !live(b) || field<unsigned>(a.id.ptr,0x164)>1) return;
        at<void(__thiscall*)(void*,void*,bool,bool)>(0x50BB70)(a.id.ptr,b.id.ptr,false,true);
        at<void(__thiscall*)(void*,unsigned)>(0x4FCAF0)(a.id.ptr,1150);
#else
        (void)a; (void)b;
#endif
    }
    void acknowledge(const Actor& a) const {
#ifndef WZ_III
        if(!player || !live(a) || !healthy(player) || field<unsigned>(a.id.ptr,0x164)>4) return;
        at<void(__thiscall*)(void*,void*,bool,bool)>(0x50BB70)(a.id.ptr,player,false,true);
        at<void(__thiscall*)(void*,unsigned)>(0x4FCAF0)(a.id.ptr,1300);
#else
        (void)a;
#endif
    }
    void unarmed(const Actor& a) const {
        at<void(__thiscall*)(void*,int)>(g.select)(a.id.ptr,0);
    }
    void equip(const Actor& a) const {
        int gun=a.spec.gun;
        unsigned ammo=gun==pistol?72:gun==uzi?180:90;
#ifdef WZ_III
        at<unsigned(__thiscall*)(void*,int,unsigned)>(g.give)(a.id.ptr,gun,ammo);
#else
        at<void(__thiscall*)(void*,int,unsigned,bool)>(g.give)(a.id.ptr,gun,ammo,true);
#endif
        at<void(__thiscall*)(void*,int)>(g.select)(a.id.ptr,gun);
    }
    void draw(const Actor& a) const { at<void(__thiscall*)(void*,int)>(g.select)(a.id.ptr,a.spec.gun); }
    // Fighters only: aim a little worse, last a little longer.
    void prime(const Actor& a,int aim,int grit) const;
    void taunt(const Actor& a,int ms) const;
    void stay(const Actor& a) const;
    // Keep his place while he shoots: burst, duck, up again.
    void hold(const Actor& a,bool on) const;
    void loose(const Actor& a) const { hold(a,false); cancelMove(a); }
    // Cars standing still, to hide behind.
    int parked(Vec c,float r,Vec* out,int most) const;
    void heed(const Actor& a,bool on) const;
    bool assailant(int type,Actor& out) const;
    void wave(const Actor& a) const;
    bool hostile(const Actor& a) const { return field<unsigned>(a.id.ptr,0x164)==g.kill; }
    void attack(const Actor& a,const Actor& b) const {
        if(a.spec.type!=b.spec.type && live(a) && live(b))
            at<void(__thiscall*)(void*,int,void*)>(g.objective)(a.id.ptr,g.kill,b.id.ptr);
    }
    bool engaged(const Actor& a,const Actor& b) const {
        return field<unsigned>(a.id.ptr,0x164)==g.kill && field<void*>(a.id.ptr,0x16C)==b.id.ptr;
    }
    bool available(Spec s) const {
        return bound(s) && inspect(s.model).loaded() && inspect(weaponModel(s.gun)).loaded();
    }
    float hp(const Actor& a) const { return field<float>(a.id.ptr,g.health); }
    void walk(const Actor& a,Vec p) const {
        cancelMove(a);
        using Go=void(__thiscall*)(void*,int,Vec);
#ifdef WZ_III
        at<Go>(0x4D8A90)(a.id.ptr,21,p);
#else
        at<Go>(0x521840)(a.id.ptr,24,p);
#endif
    }
    void face(const Actor& a,Vec p) const;
    bool walking(const Actor& a) const {
        return field<unsigned>(a.id.ptr,0x164)==(g.kill==7?21u:24u);
    }
    bool running(const Actor& a) const {
        constexpr unsigned runToArea=g.kill==7?22:25;
        return field<unsigned>(a.id.ptr,0x164)==runToArea;
    }
    void cancelMove(const Actor& a) const { at<void(__thiscall*)(void*)>(g.clear)(a.id.ptr); }
    void move(const Actor& a,Vec p) const {
        cancelMove(a);
        using Run=void(__thiscall*)(void*,int,Vec);
#ifdef WZ_III
        at<Run>(0x4D8A90)(a.id.ptr,22,p);
#else
        at<Run>(0x521840)(a.id.ptr,25,p);
#endif
    }
    void duck(const Actor& a,int ms) const {
#ifdef WZ_III
        at<void(__thiscall*)(void*,unsigned)>(0x4E4920)(a.id.ptr,ms);
#else
        at<void(__thiscall*)(void*,unsigned,bool)>(0x512C10)(a.id.ptr,ms,true);
#endif
    }
    void flee(const Actor& a,const Actor& enemy) const {
        cancelMove(a);
        at<void(__thiscall*)(void*,int,void*)>(g.objective)(a.id.ptr,g.kill+2,enemy.id.ptr);
    }
    void standDown(const Actor& a) const {
        at<void(__thiscall*)(void*)>(g.clear)(a.id.ptr);
        // Let normal population logic take over. Never remove a live encounter or a corpse.
        if(!live(a) || !canAct(a) || field<unsigned>(a.id.ptr,0x164)!=0) return;
#ifdef WZ_III
        at<bool(__thiscall*)(void*,char)>(g.wander)(a.id.ptr,static_cast<char>(a.id.ref&7));
#else
        at<void(__thiscall*)(void*,char)>(g.wander)(a.id.ptr,static_cast<char>(a.id.ref&7));
#endif
    }
};
#include "Motorcade.inl"
void Native::prime(const Actor& a,int aim,int grit) const {
    if(aim>0) runCommand(Command(0x02E2).integer(a.id.ref).integer(aim));
    const float hp=field<float>(a.id.ptr,g.health);
    if(grit!=100 && hp>0.f && hp<=200.f) *at<float*>(Word(a.id.ptr)+g.health)=hp*float(grit)*.01f;
}
// The stock talking gesture, both games.
void Native::taunt(const Actor& a,int ms) const { runCommand(Command(0x0372).integer(a.id.ref).integer(19).integer(ms)); }
// One arm up, the way they stop a taxi (state 16).
void Native::wave(const Actor& a) const { runCommand(Command(0x0372).integer(a.id.ref).integer(16).integer(1400)); }
// Whether the game's gang AI may pick a fight by itself.
void Native::heed(const Actor& a,bool on) const { runCommand(Command(0x0291).integer(a.id.ref).integer(on)); }
void Native::hold(const Actor& a,bool on) const { runCommand(Command(0x0350).integer(a.id.ref).integer(on)); }
int Native::parked(Vec c,float r,Vec* out,int most) const {
    Pool* cars=read<Pool*>(road.vehicles);
    if(!cars || !cars->flags || cars->size<=0 || cars->size>4096) return 0;
    int n=0;
    for(int i=0;i<cars->size && n<most;++i) {
        const Byte flag=cars->flags[i];
        if(flag&0x80) continue;
        void* p=at<void*(__cdecl*)(int)>(road.getCar)(i<<8|flag);
        if(!p) continue;
        const Vec q=field<Vec>(p,0x34);
        if(!valid(q) || std::fabs(q.z-c.z)>3.f || dot(q-c,q-c)>r*r || square(field<Vec>(p,road.velocity))>.0016f ||
           field<float>(p,road.carHp)<400.f) continue;          // moving, or about to blow up
        out[n++]=q;
    }
    return n;
}
void Native::stay(const Actor& a) const { runCommand(Command(0x0192).integer(a.id.ref)); }
#ifdef WZ_III
constexpr int vercettiType=0;
#else
constexpr int vercettiType=13;
#endif
#include "Render.inl"
#include "Workshop.inl"
#include "Respect.inl"
#include "Street.inl"
#include "Soldiers.inl"
#ifndef WZ_III
// The game asks here which gangs walk in a zone. In a block that changed hands
// the answer names the new owners. A copy is changed, never the zone itself,
// so the save game keeps the story's gangs.
using ZoneInfo=void(__cdecl*)(const Vec*,std::uint16_t*);
ZoneInfo originalZone=nullptr;
bool zoneHooked=false;
void __cdecl zoneInfo(const Vec* p,std::uint16_t* z) {
    originalZone(p,z);
    if(!manager.cfg.enabled || !manager.cfg.takeTurf || !p || !z) return;
    const int area=areaAt(*p);
    const bool his=blockAt(*p)>=0;
    if(!his && calm(area)) { clearGangs(z); return; }
    if(!holdings.owner[area] && !his) return;
    const bool estate=streetLife.ownsEstate;
    const int type=his?vercetti.pedType:holdings.crew(area,estate).pedType;
    if(type==11 || type==nativeCrew(area,estate).pedType) return;      // the airport Forellis have no street models
    handOver(z,type-7);
    // The gang's own car, if it has one and its men fit in it.
    const int car=type>=7 && type<=13?read<int>(0x7D9250+24*(type-7)):-1;
    handOverCars(z,type-7,car>=130 && car<=236);
}
#endif
bool edge(int key, bool focus, bool& held) {
    bool native=key>=VK_F1 && key<=VK_F12 && read<short>(g.keys+2*(key-VK_F1))!=0;
    if(key>='A' && key<='Z') native=read<short>(g.keys+0x18+2*key)!=0;
    bool down=key && focus && (native || (GetAsyncKeyState(key)&0x8000));
    bool press=down && !held;
    held=down;
    return press;
}
// What this add-on itself costs, for the log.
struct Cost {
    double sum=0,worst=0; unsigned n=0;
    static double ms() {
        static double unit=0;
        if(unit==0) { LARGE_INTEGER f{}; if(QueryPerformanceFrequency(&f) && f.QuadPart>0) unit=1000.0/double(f.QuadPart); }
        // The game keeps the FPU at single precision: ticks since boot do not fit.
        static long long begin=0;
        LARGE_INTEGER t{}; QueryPerformanceCounter(&t);
        if(!begin) begin=t.QuadPart;
        const long long part=t.QuadPart-begin;
        return double(int(part&0xfffff))*unit+double(int((part>>20)&0x3ff))*1048576.0*unit;
    }
    void add(double v) { sum+=v; worst=std::max(worst,v); ++n; }
} cost;
// As it reads in a sentence.
const char* crewThe(int type) {
#ifndef WZ_III
    switch(type) { case 7: return "the Cubans"; case 8: return "the Haitians"; case 9: return "the Sharks";
        case 10: return "Diaz"; case 11: return "the Forellis"; case 12: return "the Bikers"; case 13: return "Tommy"; }
#else
    switch(type) { case 7: return "the Mafia"; case 8: return "the Triads"; case 9: return "the Diablos"; case 10: return "the Yakuza";
        case 11: return "the Yardies"; case 12: return "the Cartel"; case 13: return "the Hoods"; }
#endif
    return "nobody";
}
const char* crewName(int type) { const Crew* c=Holdings::byType(type); return c?c->name:"Nobody"; }
#ifndef WZ_III
// v0.23: a war does not fall from the sky. After the first dead man the corners
// near by draw, after the second they shout for the others, and the third (or
// their car on fire) makes the call. Then there is a quarter of a minute to
// find a wall and put the soldiers there before the first of them arrive.
struct Alarm {
    Crew host{};
    int area=-1;
    Vec origin{};
    Time until=0;
    bool on() const { return area>=0; }
} alarm_{};
KillWatch killWatch{};
#include "Leavers.inl"
Leavers leavers{};
#include "Turfmap.inl"
Time raidRest=0,watchNext=0,welcomeQuiet=0;       // cleared with every loaded game: the clock jumps
// The game counts the player's kills by kind of pedestrian. Three of the gang
// that owns this block within a minute, and they come for him.
const Crew* provoked(Native& w,Vec pos,bool allowed) {
    static Crew host{};
    if(watchNext && !due(clockMs,watchNext)) return nullptr;
    watchNext=clockMs+200;
    const auto& c=manager.cfg;
    int totals[24]{};
    for(int i=0;i<23;++i) totals[i]=read<int>(0x94DB64+4*i);
    totals[11]=mobTally.total;
    const bool estate=streetLife.estateOwned(w);
    const int area=areaAt(pos);
    host=holdings.crew(area,estate);        // on his own block it is still about the district around it
    const bool open=c.enabled && c.takeTurf && allowed && estate && host.pedType && host.pedType!=vercetti.pedType && (host.pedType!=11 || c.goons) &&
        !(manager.state==State::Active && manager.fight.raid) && (!raidRest || due(clockMs,raidRest));
    wchar_t text[96]{};
    char line[150];
    if(alarm_.on()) {
        if(!open || square(pos-alarm_.origin)>110.f*110.f || host.pedType!=alarm_.host.pedType) {
            Native::compose(text,96,"They did not find you. ",areaNames[alarm_.area]," stays as it is");
            if(allowed) notice(text);
            record("Player war - called off, he left before they came");
            alarm_=Alarm{}; killWatch.clear();
            return nullptr;
        }
        killWatch.feed(clockMs,totals,area,0);
        streetLife.gangs.alert(w,area,host.pedType);              // nobody calms down now
        if(!due(clockMs,alarm_.until)) return nullptr;
        host=alarm_.host; alarm_=Alarm{}; killWatch.clear();
        return &host;
    }
    const int before=killWatch.n;
    const int n=killWatch.feed(clockMs,totals,area,open?host.pedType:0);
    const bool burnt=streetLife.works.torched;
    streetLife.works.torched=false;
    if(!open) return nullptr;
    if(n>=c.raidKills || burnt) {
        killWatch.clear();
        if(!c.warnedWar) return &host;
        const Time wait=12000u+Time(manager.rng.roll(3000));
        const Alarm next{host,area,pos,clockMs+wait}; alarm_=next;
        streetLife.gangs.alert(w,area,host.pedType);
        Native::compose(text,96,burnt?"That was their ride. ":"They made the call. ","More are on the way. Get behind something");
        notice(text);
        std::snprintf(line,sizeof(line),"Player war - %s called everybody to %s, %s, first men in %lu ms",host.name,areaNames[area],burnt?"vehicle gone":"three dead",static_cast<unsigned long>(wait));
        record(line);
        return nullptr;
    }
    if(n>before) {
        streetLife.gangs.alert(w,area,host.pedType);
        if(n==c.raidKills-1) {
            Native::compose(text,96,"They shout for backup. One more and it is war for ",areaNames[area]);
            notice(text);
        }
    }
    return nullptr;
}
// Tells whose block you walk into: every block once, and again whenever its
// owner has changed. A block that changed hands is named each time.
int heard[areaCount]{};                             // ped type last told, cleared with every loaded game
unsigned blocksTold=0;
void welcome(Vec pos) {
    static int last=-1;
    static Time since=0;
    const int area=areaAt(pos),block=blockAt(pos),place=block>=0?areaCount+block:area;
    if(place!=last) { last=place; since=clockMs; return; }
    if(!since || clockMs-since<2500u) return;         // not while he drives along a border
    if(manager.state==State::Active || (welcomeQuiet && !due(clockMs,welcomeQuiet))) return;
    const bool estate=streetLife.ownsEstate;
    const int type=holdings.crew(area,estate).pedType;
    since=0;
    if(block>=0) {
        // His own place in somebody else's district.
        if(type==vercetti.pedType || blocksTold>>block&1u) return;
        blocksTold|=1u<<block;
        welcomeQuiet=clockMs+30000;
        char line[96]; wchar_t text[96]{};
        if(!type) std::snprintf(line,sizeof(line),"This block is yours");
        else std::snprintf(line,sizeof(line),"This block is yours. The rest of %s belongs to %s",areaNames[area],crewThe(type));
        Native::compose(text,96,line);
        notice(text);
        return;
    }
    if(!type) return;
    if(heard[area]==type && !holdings.owner[area]) return;
    heard[area]=type;
    welcomeQuiet=clockMs+30000;
    wchar_t text[96]{};
    if(type==vercetti.pedType) Native::compose(text,96,areaNames[area]," is yours");
    else Native::compose(text,96,areaNames[area]," belongs to ",crewThe(type));
    notice(text);
}
#endif
// The winner gets the block.
void settleTurf(Native& w,const Fight& b) {
    if(!manager.cfg.takeTurf) return;
    char line[150]; wchar_t text[96]{};
    const bool estate=streetLife.ownsEstate;
#ifndef WZ_III
    if(b.raid && b.hit) {
        // Men they sent after him. The block was never at stake.
        raidRest=clockMs+20000u;
        killWatch.clear();
        std::snprintf(line,sizeof(line),"Respect - their men are %s, %d came",b.won?"dead":"gone",b.sent[0]+b.reinforcements);
        record(line);
        return;
    }
    if(b.raid) {
        const int area=areaAt(b.origin);
        raidRest=clockMs+(b.won?20000u:60000u);
        killWatch.clear();
        if(b.won) {
            holdings.take(area,vercetti.pedType,estate);
            streetLife.gangs.evict(w,area,b.host.pedType);
            leavers.begin(area,b.host.pedType);
            heard[area]=vercetti.pedType;
            saveTurf();
            if(b.host.pedType==11 && mobGone(holdings,estate)) {
                Native::compose(text,96,areaNames[area]," is yours. That was the last of the Forellis. Save to keep it");
                record("Turf - the Forellis are finished");
            } else Native::compose(text,96,areaNames[area]," is yours, and what they run there. Save to keep it");
        } else if(healthy(w.player)) Native::compose(text,96,areaNames[area]," stays with ",crewThe(b.host.pedType));
        if(*text) notice(text);
        std::snprintf(line,sizeof(line),"Player war - %s after wave %d, %s, %d of %d men came, soldiers left=%d",
            b.won?"won":"lost",b.wave+1,areaNames[area],b.sent[0],b.waveSize[0]+b.waveSize[1]+b.waveSize[2],soldiers.count());
        record(line);
        return;
    }
#else
    (void)w;
    if(b.raid) {
        std::snprintf(line,sizeof(line),"Respect - their men are %s, %d came",b.won?"dead":"gone",b.sent[0]+b.reinforcements);
        record(line);
        return;
    }
#endif
    if(b.winner<0 || b.pairIndex<0) return;
    const int area=areaAt(b.center),type=b.actors[b.winner*b.side()].spec.type;
    if(holdings.settle(area,type,estate)) {
        if(type==vercettiType) Native::compose(text,96,"Your men took over ",areaNames[area]);
        else {
            Native::compose(text,96,crewThe(type)," took over ",areaNames[area]);
            if(text[0]=='t') text[0]='T';
        }
        notice(text);
        std::snprintf(line,sizeof(line),"Turf - %s took over %s",crewName(type),areaNames[area]);
        record(line);
    }
    saveTurf();
}
#ifndef WZ_III
// Diaz until "Rub Out", then the Forellis, and after "Keep Your Friends Close"
// whoever is left of them, until Tommy has taken their last street.
void followMob() {
    mobTally.look();
    const auto flag=[](std::uint16_t f) { return read<int>(road.space+f); };
    const int diazDead=flag(rubOut),sonnyDead=flag(keepFriends);
    // Another main.scm may keep something else there.
    const bool known=(diazDead==0 || diazDead==1) && (sonnyDead==0 || sonnyDead==1);
    const Mob now=!forellisWanted || !known || !diazDead?Mob::Away:sonnyDead?Mob::Beaten:Mob::Moved;
    if(now!=mob) {
        mob=now;
        if(mob!=Mob::Away) record(mob==Mob::Moved?"Turf - the Forellis hold Viceport now":"Turf - Sonny is dead, what is left of his men holds Viceport");
    }
    if(manager.state==State::Idle) manager.cfg.goons=forellisWanted && !mobGone(holdings,streetLife.ownsEstate);
}
#endif
void gameTick(bool generate) {
    static bool wasRequest=false, wasToggle=false, wasAltRequest=false, wasAltToggle=false, first=true;
    static void* lastObjects=nullptr;
    static void* lastPlayer=nullptr;
    static Vec previous{};
    static Time sampled=0;
    static Vec heading{};
    clockMs=read<Time>(g.timer);
    if(first) {
        record("Population update connected"); first=false;
#ifdef WZ_III
        hookBodies();
#endif
    }
    DWORD process=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&process);
    bool focus=(process==GetCurrentProcessId());
    const auto& c=manager.cfg;
    bool primaryRequest=edge(c.requestKey,focus,wasRequest);
    bool primaryToggle=edge(c.toggleKey,focus,wasToggle);
    bool backupRequest=edge(c.altRequest,focus,wasAltRequest);
    bool backupToggle=edge(c.altToggle,focus,wasAltToggle);
    bool toggle=primaryToggle || backupToggle;
    static bool carHeld=false;
    static Time previousKey=0;
    bool carRequest=edge(c.driveKey,focus,carHeld) && !toggle;
    bool request=(primaryRequest || backupRequest || carRequest) && !toggle;
#ifndef WZ_III
    static bool soldierHeld=false;
    const bool soldierPress=edge(c.soldierKey,focus,soldierHeld) && !toggle && !request;
#endif
    // Native keys can repeat while held, especially with keyboard overlays.
    if((request || toggle) && previousKey && clockMs-previousKey<350) request=toggle=carRequest=false;
    if(request || toggle) previousKey=clockMs;
    if(request || toggle) {
        char key[100];
        std::snprintf(key,sizeof(key),"%s key received (VK %d)",toggle?"Toggle":"Request",
            toggle?(primaryToggle?c.toggleKey:c.altToggle):(carRequest?c.driveKey:(primaryRequest?c.requestKey:c.altRequest)));
        record(key);
    }
    if(read<Byte>(g.userPause) || read<Byte>(g.codePause) || read<Byte>(g.replay)) {
        if(request || toggle) record("Key skipped during pause or replay");
        return;
    }
    Pool* pool=read<Pool*>(g.pool);
    if(!pool || !pool->objects || !pool->flags || pool->size<16 || pool->size>65536) {
        lastObjects=nullptr;
        return;
    }
    auto player=at<void*(__cdecl*)()>(g.player)();
    if(!player) { lastPlayer=nullptr; return; }
    Vec pos=field<Vec>(player,0x34);
    if(!valid(pos)) return;
    Vec forward=field<Vec>(player,0x14);
    Native world{pool,player};
    if(lastObjects!=pool->objects || lastPlayer!=player || clockMs-manager.last>30000u) {
        if(lastObjects==pool->objects && clockMs-manager.last<=30000u) {
            if(manager.state==State::Active) {
                support.finish(world,manager.fight);
                reliefCar.finish(world,manager.fight);
                manager.fight.release(world);
            }
            streetLife.release(world);
#ifndef WZ_III
            soldiers.release(world,"Soldiers sent home");
#endif
            batch.close(world);
#ifndef WZ_III
            sceneLoads.collect(world,clockMs,batch,true);
#endif
        } else {
            // A new world may have entirely different model ownership.
            batch=ModelBatch{};
#ifndef WZ_III
            sceneLoads=SceneLoads{};
#endif
        }
        streetLife.reset();
#ifndef WZ_III
        soldiers.reset();
        mob=Mob::Away; killWatch=KillWatch{};
        raidRest=watchNext=welcomeQuiet=0;
        alarm_=Alarm{};
        leavers=Leavers{};
        for(int& h:heard) h=0;
        blocksTold=blocksHeld=0;
#endif
        if(lastObjects==pool->objects) world.sweep(); else for(auto& k:Native::keeps) k={};
        support=reliefCar=Support{};
        manager.reset(clockMs);
        holdings=ledger.at(clockMs);                    // the blocks as they were in this save
        respect.begin();
        {
            char line[200]; int m=std::snprintf(line,sizeof(line),"Turf - in this game:");
            for(int i=0;i<areaCount && m>0 && m<150;++i) if(holdings.owner[i]) m+=std::snprintf(line+m,sizeof(line)-m," %s=%s",areaNames[i],crewName(holdings.owner[i]));
            record(line);
        }
        lastObjects=pool->objects;
        lastPlayer=player;
        sampled=clockMs;
        previous=pos;
        heading=forward;
    }
#ifndef WZ_III
    followMob();
#endif
    bool driving=field<Byte>(player,g.inCar)!=0;
    if(clockMs-sampled>=165) {
        Vec delta=pos-previous;
        heading=(driving && dot(delta,delta)>.16f && square(delta)<400.f)?delta:forward;
        sampled=clockMs;
        previous=pos;
    }
    int area=0;
#ifndef WZ_III
    area=read<int>(0x978810);
#endif
    bool freeRoam=healthy(player) && !read<Byte>(g.cutscene) &&
        !at<bool(__cdecl*)()>(g.mission)() && valid(forward);
    bool allowed=area==0 && freeRoam;
    if(!generate && allowed && manager.state==State::Idle && !request && !toggle) {
        streetLife.gangs.presence(world);
        streetLife.works.presence(world);
#ifndef WZ_III
        soldiers.presence(world);
#endif
        world.sweep();
#ifndef WZ_III
        sceneLoads.collect(world,clockMs,batch,!c.enabled);
#endif
        return;
    }
    if(toggle) notice(c.enabled?L"War Zones - OFF":L"War Zones - ON");
    if(request) {
        if(!c.enabled) notice(L"War Zones - OFF. Enable it first");
        else if(!allowed) notice(L"War Zones - Go outside in free roam");
        else if(manager.state==State::Active) notice(L"War Zones - Fight already active nearby");
        else if(carRequest) notice(L"War Zones - Looking for a drive-by route");
        else notice(L"War Zones - Loading crews");
    }
    party.look();
    State before=manager.state;
    // Give a newly seated pair one hand before an automatic encounter. A
    // manual war still starts immediately. Driving on cancels the courtesy.
    const auto& social=streetLife.friends;
    bool firstHand=social.exists && social.sitting && clockMs-social.born<22000 &&
        square(social.spot[0]-pos)<50*50;
    const Crew* raid=nullptr;
    int posse=0;                                     // only these come, and the block is not at stake
    const int hostType=streetLife.venue>=0?vercettiType:turf(pos,streetLife.ownsEstate).pedType;
    const auto alert=[](int side) {
        const Actor me=Native{read<Pool*>(g.pool),at<void*(__cdecl*)()>(g.player)()}.hero();
        Native w{read<Pool*>(g.pool),me.id.ptr};
        const Crew c=sideCrew(side);
        streetLife.gangs.alert(w,areaAt(field<Vec>(me.id.ptr,0x34)),c.pedType,c.pedType==13?c.skin:0);
    };
    // Burning or stealing what stands at their place is an insult as well.
    const auto& place=streetLife.works;
    const int burnt=place.torched?sideOf(place.crew.pedType,place.crew.skin):-1;
#ifndef WZ_III
    const Crew* hit=respect.tick(pos,allowed,burnt,alert,manager.state==State::Active && manager.fight.raid,streetLife.ownsEstate);
    raid=provoked(world,pos,allowed);
    if(!raid && hit && !alarm_.on()) { raid=hit; posse=3; }
    if(manager.state==State::Active && manager.fight.raid) {
        Actor list[Soldiers::most]{}; int n=0;
        soldiers.list(list,n);
        manager.fight.guests(list,n,world.hero());
    }
#else
    {
        streetLife.works.torched=false;
        raid=respect.tick(pos,allowed,burnt,alert);
        if(raid) posse=3;
        if(manager.state==State::Active && manager.fight.raid) manager.fight.guests(nullptr,0,world.hero());
    }
#endif
    manager.tick(world,clockMs,{pos,driving?heading:forward,driving,allowed,request,toggle,carRequest,firstHand || party.now || streetLife.arrivalQuiet(pos),
        allowed && (calm(areaAt(pos)) || streetLife.nearBusiness(world,pos,c.businessPeace)),
        hostType,raid,posse});
    if(manager.state==State::Active) {
        auto& b=manager.fight;
        if(before!=State::Active) support=reliefCar=Support{};
        bool readyForCar=!b.raid && b.driveBy && b.stage==Stage::War && (clockMs-b.opened>=1200 || (b.sent[0]>=3 && b.sent[1]>=3));
        if(!support.activated && readyForCar)
            support.begin(world,b);
        if(support.activated && !support.ended) support.tick(world,b,pos);
        if(b.raid) {
            // The first wave: one carload rolls up while the others come on foot.
            if(!reliefCar.activated && (b.wave==0 || b.hit) && !b.reinforcements && clockMs-b.opened>=900u) {
                b.transport=b.backup=true; b.relief=0; b.calledAt=clockMs; b.reliefAt=clockMs+3600000u;
                reliefCar.begin(world,b,true);
            }
            if(reliefCar.ended) b.backup=b.transport=false;
        } else if(!reliefCar.activated && b.transport && b.relief>=0 && b.backup)
            reliefCar.begin(world,b,true);
        if(reliefCar.activated && !reliefCar.ended) reliefCar.tick(world,b,pos);
        static Time nextCount=0;
        if(before!=State::Active) nextCount=clockMs+5000;
        if(due(clockMs,nextCount)) {
            char message[240];
            std::snprintf(message,sizeof(message),"Street war - deployed=%d/%d, peak by crew=%d/%d, delayed entries=%d, this add-on takes %.2f ms per tick, %.2f at most",
                b.sent[0],b.sent[1],b.peak[0],b.peak[1],b.stalled,cost.n?cost.sum/cost.n:0.0,cost.worst);
            cost={};
            record(message);
            nextCount=clockMs+10000;
        }
    } else if(before==State::Active) {
        support.finish(world,manager.fight);
        reliefCar.finish(world,manager.fight);
        const auto& b=manager.fight;
        int cover=0; for(int i=0;i<b.postCount;++i) cover+=b.posts[i].cover;
        char info[320];
        std::snprintf(info,sizeof(info),"Fight duration=%lu ms after %lu ms of build-up, deployed=%d/%d, peak by crew=%d/%d, delayed=%d, tactical actions=%d, backup=%d, places=%d (cover %d), flanks=%d, pushes=%d, fell back=%d",
            static_cast<unsigned long>(b.opened?clockMs-b.opened:0),static_cast<unsigned long>((b.opened?b.opened:clockMs)-b.since),b.sent[0],b.sent[1],b.peak[0],b.peak[1],b.stalled,b.maneuvers,b.reinforcements,b.postCount,cover,b.flanks,b.bounds,b.falls);
        record(info);
        settleTurf(world,b);
    }
    // Keep temporarily requested assets available during the opening run-in.
    bool protect=manager.state==State::Active && manager.fight.mobilizing &&
        !manager.fight.openingDone() && clockMs-manager.fight.since<(manager.fight.waves?95000u:12000u);
    if(manager.state!=State::Loading && !protect && batch.count) batch.close(world);
    bool neighborhoodActive=freeRoam && (area==0 || area==17 || (area==2 && c.mansionLife));
    streetLife.tick(world,pos,driving?heading:forward,neighborhoodActive,area);
    if(freeRoam) {
        if(manager.state==State::Active)
            for(int i=0;i<manager.fight.total();++i) if(manager.fight.actors[i].id.ptr && !manager.fight.actors[i].retreat)
                world.keep(manager.fight.actors[i]);
        streetLife.gangs.presence(world);
        streetLife.works.presence(world);
#ifndef WZ_III
        soldiers.presence(world);
#endif
    }
#ifndef WZ_III
    if(freeRoam && area==0) {
        const Fight* now_=manager.state==State::Active?&manager.fight:nullptr;
        if(soldierPress) {
            if(!c.enabled || !c.soldiers) {}
            else if(!streetLife.estateOwned(world)) notice(L"You have no crew yet. Take over the mansion first");
            else soldiers.pick(world,pos,forward);
        }
        soldiers.tick(world,pos,driving,now_);
        if(!c.enabled) soldiers.release(world,"Soldiers sent home");
        else { leavers.tick(world,pos); welcome(pos); }
    } else if(!freeRoam) soldiers.release(world,"Soldiers sent home - mission or cutscene");
    else soldiers.clearFoes();
#endif
    world.sweep();
#ifndef WZ_III
    sceneLoads.collect(world,clockMs,batch,!c.enabled || !neighborhoodActive);
#endif
}
#ifdef WZ_III
void __cdecl afterPopulation() { original(); const double t=Cost::ms(); gameTick(true); cost.add(Cost::ms()-t); }
#else
void __cdecl afterPopulation(bool generate) { original(generate); const double t=Cost::ms(); gameTick(generate); cost.add(Cost::ms()-t); }
#endif
void install(HMODULE self) {
    configure(self);
    auto exe=GetModuleHandleW(nullptr);
    MEMORY_BASIC_INFORMATION fn{};
    if(Word(exe)!=0x400000 || !canRead(g.signature,4) || read<unsigned>(g.signature)!=0x53E58955 ||
       !VirtualQuery(at<void*>(g.population),&fn,sizeof(fn)) || fn.AllocationBase!=exe ||
       !(fn.Protect & (PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)) ||
       !canRead(g.pool,4) || !canRead(g.timer,4)) {
        record("Unsupported executable. Requires matching 1.0 English PC game.");
        return;
    }
    if(MH_Initialize()!=MH_OK) { record("Hook initialization failed"); return; }
    void* code=at<void*>(g.population);
    if(MH_CreateHook(code,reinterpret_cast<void*>(&afterPopulation),reinterpret_cast<void**>(&original))!=MH_OK) {
        record("Population hook unavailable");
        MH_Uninitialize();
        return;
    }
    // The update hook remains installed until process exit. F8 switches all scheduling off.
    HMODULE pin{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(self),&pin) || MH_EnableHook(code)!=MH_OK) {
        record("Population hook could not start");
        MH_RemoveHook(code);
        MH_Uninitialize();
        return;
    }
    hookTables();
#ifndef WZ_III
    {
        // Only if the function looks exactly as expected.
        const Byte want[]={0x53,0x56,0x57,0x83,0xEC,0x10,0x8B,0x7C,0x24,0x20,0x6A,0x01,0x57};
        void* fn2=at<void*>(0x4DC500);
        if(manager.cfg.takeTurf && canRead(0x4DC500,sizeof(want)) && !std::memcmp(fn2,want,sizeof(want)) &&
           MH_CreateHook(fn2,reinterpret_cast<void*>(&zoneInfo),reinterpret_cast<void**>(&originalZone))==MH_OK)
            zoneHooked=MH_EnableHook(fn2)==MH_OK;
        // The radar and the map in the pause menu, under the same condition.
        const Byte blips[]={0x53,0x55,0x83,0xEC,0x20,0x80,0x3D,0xF5,0x46,0x7E,0x00,0x01,0x74};
        void* fn3=at<void*>(0x4C4200);
        if(manager.cfg.turfMap && canRead(0x4C4200,sizeof(blips)) && !std::memcmp(fn3,blips,sizeof(blips)) &&
           MH_CreateHook(fn3,reinterpret_cast<void*>(&drawBlips),reinterpret_cast<void**>(&originalBlips))==MH_OK)
            turfMap.ready=MH_EnableHook(fn3)==MH_OK;
    }
#endif
    loadTurf();
    if(manager.cfg.respect) {
        respect.load();
        if(manager.cfg.respectMeters && !hookHud()) record("Respect - no meters, something else draws the screen");
    }
    auto& s=manager.cfg;
    char buf[240];
    std::snprintf(buf,sizeof(buf),"%s v0.33 loaded. Enabled=%d automatic=%d size=%d-%d rifle=%d backup=%d transport=%d driveBy=%d tactics=%d request=%d/%d toggle=%d/%d carKey=%d",
        name,int(s.enabled),int(s.automatic),s.varied?s.minimum:s.size,s.varied?s.maximum:s.size,
        s.rifles,s.reinforcements,s.rideChance,s.driveChance,int(s.tactics),s.requestKey,s.altRequest,s.toggleKey,s.altToggle,s.driveKey);
    record(buf);
    std::snprintf(buf,sizeof(buf),"War pacing - build-up=%d s first group=%d aftermath=%d s quiet=%d-%d s first=%d s turf=%d aim=%d health=%d%%",
        s.buildUp,s.front,s.aftermath,s.minGap,s.maxGap,s.initial,int(s.turfWars),s.accuracy,s.toughness);
    record(buf);
    std::snprintf(buf,sizeof(buf),"Gang life=%d corners=%d walking crews=%d members=%d",int(s.gangLife),s.corners,s.walkers,s.lifeMembers);
    record(buf);
    std::snprintf(buf,sizeof(buf),"Business crews=%d vehicles=%d wars keep %d m away",s.crew,int(s.businessCars),s.businessPeace);
    record(buf);
    std::snprintf(buf,sizeof(buf),"Turf - take=%d kills=%d men=%d warnings=%d soldiers=%d key=%d, changes on file=%d",int(s.takeTurf),s.raidKills,s.raidSize,
        int(s.warnings),s.soldiers,s.soldierKey,ledger.n);
    record(buf);
#ifndef WZ_III
    if(s.turfMap && !turfMap.ready) record("Turf - the radar cannot be coloured with this exe");
    if(s.takeTurf && !zoneHooked) record("Turf - the game's own pedestrians keep the story's gangs");
#endif
    std::snprintf(buf,sizeof(buf),"Street life=%d foot=%d cars=%d hangouts=%d police=%d",
        int(s.streetLife),int(s.foot),int(s.cruising),int(s.social),int(s.police));
    record(buf);
    std::snprintf(buf,sizeof(buf),"Respect=%d meters=%d hits=%d, moments on file=%d",int(s.respect),int(s.respectMeters),int(s.gangHits),respect.memory.n);
    record(buf);
#ifndef WZ_III
    std::snprintf(buf,sizeof(buf),"Vice City - property guards=%d Forelli skins=%d Bar Brawl crew=%d card renderer=%d props=%d",
        s.posts,int(s.goons),int(s.barCrew),int(cardsHooked),int(snacksHooked));
    record(buf);
    std::snprintf(buf,sizeof(buf),"Mansion life=%d leisure pairs=%d quiet estate=%d furniture=%d",
        int(s.mansionLife),s.mansionGroups,int(s.peacefulEstate),int(furnitureHooked));
    record(buf);
#else
    std::snprintf(buf,sizeof(buf),"GTA III - gang operations=%d furniture=%d card tables=%d",
        int(s.rivalWork),int(furnitureHooked),int(cardsHooked));
    record(buf);
#endif
}
} // namespace
// For Classic Emotes: how a gang feels about the player, -2 hated to 2 respected.
extern "C" __declspec(dllexport) int __cdecl GangMood(int type,int skin) {
    if(!manager.cfg.enabled || !manager.cfg.respect || !respect.ready || sideOf(type,skin)<0) return 0;
#ifndef WZ_III
    if(type==11 && Native::identity(skin)!=0 && Native::identity(skin)!=1) return 0;      // a security guard
#endif
    switch(feeling(type,skin)) { case Feel::Hated: return -2; case Feel::Disliked: return -1; case Feel::Neutral: return 0; case Feel::Liked: return 1; default: return 2; }
}
// Tommy's men, the gangs on their corners, guards and workers: they may be
// taken away from what they are doing, because it goes on afterwards.
extern "C" __declspec(dllexport) int __cdecl IsCrew(void* ped) {
    if(!ped || !manager.cfg.enabled) return 0;
#ifndef WZ_III
    if(soldiers.holds(ped)) return 1;
#endif
    return streetLife.holds(ped);
}
BOOL WINAPI DllMain(HMODULE self,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        install(self);
    }
    return TRUE;
}
