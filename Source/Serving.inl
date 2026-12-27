// The renderer only handles the two current off-duty peds. Capture their
// clumps on creation and recheck the ped pool and current activity at draw time.
struct Arm : Rig {
    Matrix* palette=nullptr;
    Word hierarchy=0,nodes=0;
    int size=0;
    static void* __cdecl find(void* atomic,void* context) {
        if(!canRead(Word(atomic),0x70) || field<Byte>(atomic,0)!=1) return atomic;
        auto h=at<Word(__cdecl*)(void*)>(art.hierarchy)(atomic);
        if(!canRead(h,0x18)) return atomic;
        int n=read<int>(h+4);
        if(n<15 || n>96) return atomic;
#ifdef WZ_III
        // RenderWare 3.3 keeps the older animation fields in front of the bones.
        if(!canRead(h,0x38)) return atomic;
        auto m=read<Matrix*>(h+0x28);
#else
        auto m=at<Matrix*(__cdecl*)(Word)>(0x646370)(h);
#endif
        MEMORY_BASIC_INFORMATION memory{};
        if((Word(m)&3) || !canRead(Word(m),n*sizeof(Matrix)) ||
            !VirtualQuery(m,&memory,sizeof(memory)) ||
            !(memory.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE|PAGE_WRITECOPY))) return atomic;
        Arm& out=*static_cast<Arm*>(context);
        Word anchor=0;
        for(unsigned offset:{8u,40u}) if(canRead(h+offset,16) && read<Matrix*>(h+offset)==m) {
            anchor=h+offset;
            break;
        }
        if(!anchor || !canRead(read<Word>(anchor+8),16*n)) return atomic;
        if(read<unsigned>(h)&0x4000) {
            Word frame=read<Word>(anchor+12);
            if(!canRead(frame,0x90) || read<Byte>(frame)!=0) return atomic;
            auto transform=at<Matrix*(__cdecl*)(Word)>(art.ltm)(frame);
            if(!canRead(Word(transform),64) || !transform->rigid()) return atomic;
            out.base=*transform;
        }
        out.palette=m; out.size=n; out.hierarchy=h; out.nodes=read<Word>(anchor+8);
        return nullptr;
    }
    // Reads the bones of this clump. False if anything about them is unusual.
    bool attach(void* clump) {
        if(!canRead(Word(clump),40) || field<Byte>(clump,0)!=2) return false;
        using Visit=void*(__cdecl*)(void*,void*(__cdecl*)(void*,void*),void*);
        at<Visit>(art.visit)(clump,&find,this);
        if(!palette) return false;
#ifdef WZ_III
        // The 16 bones of GTA III's people under the numbers the poses use.
        // Hands are one piece there, without fingers of their own.
        constexpr int same[][2]={{1,0},{2,7},{3,8},{5,9},{22,10},{23,11},{24,12},{32,13},{33,14},{34,15},{41,1},{42,2},{43,3},{44,4},{45,5},{46,6}};
        for(const auto& s:same) {
            joints[s[0]]=nullptr;
            for(int i=0;i<size;i++) if(read<int>(nodes+16*i)==s[1]) { if(palette[i].rigid()) joints[s[0]]=palette+i; break; }
        }
#else
        for(int tag:{2,3,4,5,21,22,23,24,25,26,31,32,33,34,35,36}) {
            int i=at<int(__cdecl*)(Word,int)>(0x646390)(hierarchy,tag);
            joints[tag]=i>=0 && i<size && palette[i].rigid()?palette+i:nullptr;
        }
#endif
        return true;
    }
    bool work(void* clump,const Actor& actor,Labor& job,Time now) {
        job.build=Build::of(field<short>(actor.id.ptr,0x5C));
        return attach(clump) && Rig::work(field<Vec>(actor.id.ptr,0x34),field<Vec>(actor.id.ptr,0x14),job,now);
    }
    bool apply(void* clump,const Actor& actor,Serving& prop,Activity activity,int i,Time age,float weight) {
        return hold(clump,actor,prop,activity,i,age,weight,field<Vec>(actor.id.ptr,0x34),field<Vec>(actor.id.ptr,0x14));
    }
    // The same for somebody who is drawn at another place, on his seat.
    bool hold(void* clump,const Actor& actor,Serving& prop,Activity activity,int i,Time age,float weight,Vec where,Vec facing) {
        prop.build=Build::of(field<short>(actor.id.ptr,0x5C));
        return attach(clump) && Rig::apply(where,facing,prop,activity,i,age,weight);
    }
};
struct BreakScene {
    Actor actor[2]{};
    void* clump[2]{};
    Activity kind=Activity::Talk;
    Time born=0;
    int area=0;
    Serving prop[2]{};
    bool rendered[2]{},reported=false;
    void begin(const Actor* pair,Activity k,int interior) {
        *this=BreakScene{};
        kind=k; area=interior; born=clockMs;
        for(int i=0;i<2;i++) {
            actor[i]=pair[i]; clump[i]=field<void*>(actor[i].id.ptr,0x4C);
        }
    }
    void clear() { *this=BreakScene{}; }
    bool active() const {
        return (snack(kind) || kind==Activity::Chess || kind==Activity::Cards) && manager.cfg.enabled && roomNow()==area &&
            !read<Byte>(g.replay) && !read<Byte>(g.userPause) && !read<Byte>(g.codePause) &&
            !missionOrCutscene();
    }
};
BreakScene refreshments{},gameHands{},cornerProps[3]{};
bool snacksHooked=false;
#ifdef WZ_III
// Who sits. Drawn by turning the bones, because the game cannot do it.
struct Seat {
    Actor a{};
    void* clump=nullptr;
    Time since=0,ended=0;
    float hp=0;
    Vec spot{},face{};
    float weight() const { return ended?1.f-ease(float(clockMs-ended)/750.f):ease(float(clockMs-since)/900.f); }
} seats[6]{};
void takeSeat(const Actor& a,Vec spot,Vec face) {
    if(!snacksHooked) return;
    Seat* spare=nullptr;
    for(auto& s:seats) {
        if(s.a.id.ptr==a.id.ptr && s.a.id.ref==a.id.ref) { if(s.ended) { s.ended=0; s.since=clockMs; } s.spot=spot; s.face=face; return; }
        if(!s.a.id.ptr || (s.ended && clockMs-s.ended>800u)) spare=&s;
    }
    if(!spare) return;
    spare->a=a; spare->clump=field<void*>(a.id.ptr,0x4C); spare->since=clockMs; spare->ended=0; spare->hp=field<float>(a.id.ptr,g.health); spare->spot=spot; spare->face=face;
}
void leaveSeat(const Actor& a) { for(auto& s:seats) if(s.a.id.ptr==a.id.ptr && s.a.id.ptr && !s.ended) s.ended=clockMs?clockMs:1u; }
void clearSeats() { for(auto& s:seats) { s.a=Actor{}; s.clump=nullptr; s.since=s.ended=0; } }
#endif
// What one body needs while it is drawn. Bodies are drawn one after another,
// so a single skeleton is enough.
Arm posing{};
struct Pose { Labor* job=nullptr; BreakScene* scene=nullptr; int who=-1; bool ready=false,any=false; };
void openPose() { posing.palette=nullptr; posing.hierarchy=posing.nodes=0; posing.size=posing.count=0; for(auto& j:posing.joints) j=nullptr; posing.base=Matrix{{1,0,0},0,{0,1,0},0,{0,0,1},0,{},0}; }
// Classic Emotes, if it is there: who dances is drawn by that mod, and has put
// down whatever he was holding.
FARPROC fromEmotes(const char* what) {
#ifdef WZ_III
    HMODULE m=GetModuleHandleA("GTAIIIEmotes.asi");
#else
    HMODULE m=GetModuleHandleA("ViceCityEmotes.asi");
#endif
    return m?GetProcAddress(m,what):nullptr;
}
bool atTheParty(void* clump) {
    static int(__cdecl* ask)(void*)=nullptr;
    static int tries=0;
    if(!ask && tries<3) { ++tries; const FARPROC f=fromEmotes("IsDancing"); std::memcpy(&ask,&f,sizeof(f)); }
    return ask && ask(clump);
}
// v0.31. Who dances is not sent anywhere. What he was doing is kept, and goes
// on where it stopped once he is free again.
struct Party {
    bool now=false;                                      // anybody at all
    void look() {
        static int(__cdecl* ask)()=nullptr;
        static int tries=0;
        if(!ask && tries<3) { ++tries; const FARPROC f=fromEmotes("PartyOn"); std::memcpy(&ask,&f,sizeof(f)); }
        now=ask && ask()!=0;
    }
    bool holds(void* ped) const {
        static int(__cdecl* ask)(void*)=nullptr;
        static int tries=0;
        if(!now || !ped) return false;
        if(!ask && tries<3) { ++tries; const FARPROC f=fromEmotes("IsGuest"); std::memcpy(&ask,&f,sizeof(f)); }
        return ask && ask(ped);
    }
} party;
Pose preparePose(void* clump) {
    Pose out{};
    const auto stopped=[] { return !manager.cfg.enabled || read<Byte>(g.replay) || read<Byte>(g.userPause) || read<Byte>(g.codePause) || missionOrCutscene(); };
    for(auto& job:labor) if(clump==job.clump) {
        if(atTheParty(clump)) return out;
        if(job.ended && clockMs-job.ended>400u) { job.act=Act::None; job.ended=0; }
        if(job.act==Act::None || stopped() || roomNow()!=job.area) return out;
        Native world{read<Pool*>(g.pool),at<void*(__cdecl*)()>(g.player)()};
        const auto& a=job.actor;
        if(!poolSlot(world.pool,a.id.ref) || !world.live(a) || field<void*>(a.id.ptr,0x4c)!=clump || !world.canAct(a)) return out;
        const unsigned objective=field<unsigned>(a.id.ptr,0x164);
        if(objective>1 && !(job.act==Act::Haul && objective==unsigned(walkOrder))) return out;
        openPose(); out.any=true; out.job=&job;
        out.ready=job.act==Act::Serve?posing.apply(clump,a,job.cup,job.serve,job.side,clockMs-job.since,job.weight(clockMs)):posing.work(clump,a,job,clockMs);
        return out;
    }
    Vec where{},facing{};
    bool moved=false;
#ifdef WZ_III
    for(auto& s:seats) if(s.a.id.ptr && s.clump==clump && !atTheParty(clump)) {
        const float weight=s.weight();
        if(weight<.004f) { if(s.ended) { s.a=Actor{}; s.clump=nullptr; } break; }
        if(stopped()) break;
        Native world{read<Pool*>(g.pool),at<void*(__cdecl*)()>(g.player)()};
        // Hit: he is up at once, the ragdoll mod takes over from there.
        if(!poolSlot(world.pool,s.a.id.ref) || !world.live(s.a) || field<void*>(s.a.id.ptr,0x4c)!=clump || !world.canAct(s.a) ||
           field<float>(s.a.id.ptr,g.health)<s.hp-.5f || square(field<Vec>(s.a.id.ptr,0x34)-s.spot)>1.9f*1.9f) { s.a=Actor{}; s.clump=nullptr; break; }
        openPose(); out.any=true;
        static bool told=false,failed=false;
        where=field<Vec>(s.a.id.ptr,0x34); where=where+(s.spot-where)*weight;
        facing=weight>.5f?unit(Vec{s.face.x-s.spot.x,s.face.y-s.spot.y,0}):field<Vec>(s.a.id.ptr,0x14);
        moved=true;
        if(posing.attach(clump) && posing.sit(field<Vec>(s.a.id.ptr,0x34),field<Vec>(s.a.id.ptr,0x14),weight,s.spot,s.face)) { if(!told) { told=true; record("Seat pose drawn"); } }
        else if(!failed && weight>.5f) { failed=true; record("Seat pose not possible - this skin has other bones"); }
        break;
    }
#endif
    BreakScene* found=nullptr;
    const Furnishing* board=nullptr;
    int i=-1;
    auto look=[&](BreakScene& s,const Furnishing* set) {
        if(i>=0) return;
        i=clump==s.clump[0]?0:clump==s.clump[1]?1:-1;
        if(i>=0) { found=&s; board=set; }
    };
    look(gameHands,&estateFurniture[0]);
    look(refreshments,nullptr);
    for(int k=0;k<3;k++) look(cornerProps[k],&cornerSets[k]);
    if(i<0 || !found->active() || atTheParty(clump)) return out;
    auto& scene=*found;
    const bool playing=scene.kind==Activity::Cards || scene.kind==Activity::Chess;
    if(playing) {
        if(!board) return out;
        scene.prop[i].reach=board->reach(clockMs,i,scene.prop[i].target);
        if(scene.prop[i].reach<.015f) return out;
    }
    auto& a=scene.actor[i];
    Native world{read<Pool*>(g.pool),at<void*(__cdecl*)()>(g.player)()};
#ifdef WZ_III
    const bool settled=true;
#else
    const bool settled=!(playing || scene.kind==Activity::Pizza) || field<int>(a.id.ptr,0x258)==24;
#endif
    if(!poolSlot(world.pool,a.id.ref) || !world.live(a) || field<void*>(a.id.ptr,0x4c)!=clump || !settled ||
       (!(playing || scene.kind==Activity::Pizza) && !world.canAct(a)) || field<unsigned>(a.id.ptr,0x164)>1) return out;
    if(!out.any) openPose();
    out.any=true; out.scene=&scene; out.who=i;
    if(!moved) { where=field<Vec>(a.id.ptr,0x34); facing=field<Vec>(a.id.ptr,0x14); }
    out.ready=posing.hold(clump,a,scene.prop[i],scene.kind,i,clockMs-scene.born,ease(float(clockMs-scene.born)/450.f),where,facing);
    return out;
}
void finishPose(const Pose& p) {
    if(p.any) posing.restore();
    if(p.job) p.job->rendered=p.ready && p.job->weight(clockMs)>.6f;
    if(p.scene) p.scene->rendered[p.who]=p.ready;
}
#ifdef WZ_III
// CPed::Render, not the clump: the heads and hands of GTA III's people are
// separate pieces that are drawn right after the body, from the same bones.
constexpr Word bodyEntry=0x4D03F0;
using RenderBody=void(__fastcall*)(void*,void*);
RenderBody renderBody{};
void __fastcall drawBody(void* ped,void* edx) {
    void* clump=ped && canRead(Word(ped)+0x4C,4)?field<void*>(ped,0x4C):nullptr;
    if(!clump) { renderBody(ped,edx); return; }
    const Pose p=preparePose(clump);
    renderBody(ped,edx);
    finishPose(p);
}
#else
constexpr Word bodyEntry=0x640CB0;
using RenderBody=void*(__cdecl*)(void*);
RenderBody renderBody{};
void* __cdecl drawBody(void* clump) {
    if(!clump) return renderBody(clump);
    const Pose p=preparePose(clump);
    void* result=renderBody(clump);
    finishPose(p);
    return result;
}
#endif
