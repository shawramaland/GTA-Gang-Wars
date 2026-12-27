// Vehicle and ped commands share a temporary, unlinked
// CRunningScript and its own local variable. No mission thread is modified.
struct RoadAPI {
    Word process, space, params, vehicles, getCar, driver, carHp, velocity, bullet, particle, trace;
    int flash;
    Word crowd;                      // how many people the scripts own
};
#ifdef WZ_III
constexpr RoadAPI road={0x439500,0x74B248,0x6ED460,0x9430DC,0x4A1AE0,0x1A4,0x200,0x78,
                        0x563B00,0x50D140,0x518E90,12,0x8F5F70};
#else
constexpr RoadAPI road={0x44FBE0,0x821280,0x7D7438,0xA0FDE4,0x4BFFC0,0x1A8,0x204,0x70,
                        0x5C9BB0,0x5648F0,0x573910,15,0x9B5F70};
#endif

int runCommand(const Command& cmd,int local=-1) {
    if(!cmd.valid) return -1;
    struct alignas(4) Thread {
        Byte links[8]{};
        char label[8]={'W','Z','o','n','e','s',0,0};
        Word offset{};
        Byte stack[28]{};
        int locals[16]{};
        Byte state[24]{};
    } script{};
    static_assert(sizeof(Thread)==0x88 && offsetof(Thread,locals)==0x30 && offsetof(Thread,offset)==0x10);
    script.offset=Word(cmd.bytes)-road.space;
    script.locals[0]=local;
    int saved[8];
    std::memcpy(saved,at<void*>(road.params),sizeof(saved));
    at<char(__thiscall*)(Thread*)>(road.process)(&script);
    std::memcpy(at<void*>(road.params),saved,sizeof(saved));
    return script.locals[0];
}
bool poolSlot(Pool* pool,int handle) {
    return pool && pool->flags && pool->size>0 && pool->size<=65536 && handle>=0 &&
        !(handle&0x80) && (handle>>8)<pool->size && pool->flags[handle>>8]==Byte(handle);
}
void* vehicle(int handle) {
    if(!poolSlot(read<Pool*>(road.vehicles),handle)) return nullptr;
    return at<void*(__cdecl*)(int)>(road.getCar)(handle);
}
bool spaceForCar() {
    Pool* pool=read<Pool*>(road.vehicles);
    if(!pool || !pool->flags || pool->size<=0 || pool->size>65536) return false;
    int free=0;
    for(int i=0;i<pool->size;++i) if((pool->flags[i]&0x80) && ++free>=7) return true;
    return false;
}
void* passengerRef(const Native& w,int handle) {
    if(!poolSlot(w.pool,handle)) return nullptr;
    void* p=at<void*(__cdecl*)(int)>(g.getPed)(handle);
    return p==w.player?nullptr:p;
}

// The stock "no longer needed" command sends a passenger out of the car, even in
// the middle of the road. This gives him back to the game and leaves him seated.
bool stayAboard(void* man) {
    if(field<Byte>(man,0x160)!=2) return false;
    *at<Byte*>(Word(man)+0x160)=1;
    int& crowd=*at<int*>(road.crowd);
    if(crowd>0) --crowd;
    return true;
}
bool missionOrCutscene() {
    return read<Byte>(g.cutscene) || at<bool(__cdecl*)()>(g.mission)();
}
bool canExitCombatPose(void* actor) {
    return at<bool(__thiscall*)(void*)>(g.inControl)(actor);
}
void movingRound(Vec muzzle,Vec aim,int shots) {
    Vec line=aim-muzzle;
    // The game's single-round command handles geometry and hit detection.
    // No health writes and no player-only drive-by input or aiming.
    Vec end=aim+line*.07f;
    Vec flash=unit(line)*.045f;
    using Particle=void*(__cdecl*)(int,const Vec&,const Vec&,void*,float,int,int,int,int);
    at<Particle>(road.particle)(road.flash,muzzle,flash,nullptr,.21f,0,0,0,65);
    if(shots%2==0) {
#ifdef WZ_III
        at<void(__cdecl*)(Vec*,Vec*)>(road.trace)(&muzzle,&aim);
#else
        at<void(__cdecl*)(Vec*,Vec*,float,unsigned,Byte)>(road.trace)(&muzzle,&aim,.025f,80,145);
#endif
    }
    at<void(__cdecl*)(Vec*,Vec*,int)>(road.bullet)(&muzzle,&end,12);
}
#include "Support.inl"
