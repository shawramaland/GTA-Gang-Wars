// Called with the scene camera and depth buffer still active, before particles.
#include "Serving.inl"
CardTable table{};
using DrawEffects=void(__cdecl*)();
DrawEffects drawEffects{};
bool cardsHooked=false, furnitureHooked=false;
CardTable haze{};          // smoke, drawn last and without touching the depth buffer
CardTable scratch{};       // the corners share one buffer, the venue table keeps its own state
#ifdef WZ_III
// The light GTA III puts on its people (CTimeCycle, read in 0x526520 and 0x526631).
Daylight daylight{};
void readDaylight() {
    daylight=Daylight::of({read<float>(0x8F29B4),read<float>(0x94144C),read<float>(0x942FC0)},
                          {read<float>(0x8F29D8),read<float>(0x940594),read<float>(0x942FAC)});
}
#endif
bool submitMesh(CardTable& table) {
    if(!table.count) return false;
#ifdef WZ_III
    if(daylight.r<.999f || daylight.g<.999f || daylight.b<.999f)
        for(int i=0;i<table.count*4;i++) table.vertices[i].color=daylight.on(table.vertices[i].color);
#endif
    using Transform=void*(__cdecl*)(CardTable::Vertex*,unsigned,void*,unsigned);
    using Render=int(__cdecl*)(int,std::uint16_t*,int);
    if(at<Transform>(art.transform)(table.vertices,unsigned(table.count)*4,nullptr,2|8|16)) {
        bool submitted=at<Render>(art.render)(3,table.indices,table.count*6)!=0;
        at<int(__cdecl*)()>(art.finish)();
        return submitted;
    }
    return false;
}
void drawCorners(Vec eye) {
    for(auto& set:cornerSets) if(set.active) {
        const float d=square(eye-set.center);
        if(d>70*70) continue;
        set.lit=set.kind==Activity::Barrel && [](){ const int h=gameHour(); return h>=19 || h<7; }();
        set.draw(scratch,clockMs,d<17*17);
        if(submitMesh(scratch) && !set.submitted) {
            record(set.kind==Activity::Party?"Corner set drawn - boombox and cooler":
                   set.kind==Activity::Barrel?"Corner set drawn - barrel":"Corner set drawn - card table");
            set.submitted=true;
        }
    }
    scratch.absolute=true; scratch.count=0;
    for(auto& scene:cornerProps) if(scene.active() && snack(scene.kind)) {
        bool any=false;
        for(int i=0;i<2;i++) if(scene.rendered[i]) { scene.prop[i].append(scratch); scene.prop[i].haze(haze,clockMs); any=true; }
        if(any && !scene.reported) {
            record(scene.kind==Activity::Beer?"Corner props drawn - beer":scene.kind==Activity::Smoke?"Corner props drawn - cigarette":"Corner props drawn - coffee");
            scene.reported=true;
        }
    }
    submitMesh(scratch);
}
// The working places: goods, benches, tools, and what is in people's hands.
void drawWorks(Vec eye,int area) {
    for(auto& piece:pieces) if(piece.kind!=Prop::None && piece.area==area && square(eye-piece.ground)<85*85) {
        piece.draw(scratch);
        submitMesh(scratch);
    }
    static bool told=false;
    scratch.absolute=true; scratch.count=0;
    bool any=false;
    for(const auto& job:labor) if(job.rendered && job.area==area && scratch.count<1200) {
        drawHeld(scratch,job,clockMs);
        if(job.act==Act::Serve) job.cup.haze(haze,clockMs);
        any=true;
    }
    if(submitMesh(scratch) && any && !told) { record("Business work poses drawn - tools and goods in hand"); told=true; }
}
void drawTable() {
    bool furnished=false;
    for(const auto& group:estateFurniture) furnished|=group.active;
    for(const auto& group:cornerSets) furnished|=group.active;
    for(const auto& scene:cornerProps) furnished|=snack(scene.kind);
    for(const auto& piece:pieces) furnished|=piece.kind!=Prop::None;
    for(const auto& job:labor) furnished|=job.rendered;
    if(!table.present && !furnished && !snack(refreshments.kind)) return;
    if(!manager.cfg.enabled || read<Byte>(g.userPause) || read<Byte>(g.codePause) ||
       read<Byte>(g.replay) || missionOrCutscene()) return;
    int area=roomNow();
    const Vec eye=read<Vec>(art.eye);
    if(!valid(eye)) return;
    // RenderWare immediate mode. Preserve the current raster, depth, alpha
    // and cull states so other ASIs and the stock effects see the same state.
    using StateFn=int(__cdecl*)(int,void*);
    const auto get=at<StateFn>(art.get),set=at<StateFn>(art.set);
    const int states[]={1,6,8,12,20,10,11};
    constexpr int stateCount=7;
    Word saved[stateCount]{},wanted[]={0,1,1,0,1,5,6};
    for(int i=0;i<stateCount;i++) if(!get(states[i],&saved[i])) return;
    for(int i=0;i<stateCount;i++) set(states[i],at<void*>(wanted[i]));
    haze.absolute=true; haze.count=0; haze.eye=eye;
#ifdef WZ_III
    readDaylight();
#endif
    if(table.present) {
        if(area==0 && manager.wasAllowed && square(eye-table.center)<56*56) {
            table.absolute=false;
            table.build(clockMs);
            submitMesh(table);
        }
    } else {
        // Reuse the bounded vertex buffer, one draw per occupied corner.
        for(auto& group:estateFurniture) if(group.active && group.area==area) {
            float d=square(eye-group.center);
            if(d>53*53) continue;
            group.draw(table,clockMs,d<17*17);
            if(!submitMesh(table)) continue;
            if(!group.submitted) {
                const char* what=group.kind==Activity::Chess?"chess":group.kind==Activity::Cards?"cards":
                    group.kind==Activity::Pizza?"pizza table":"bench";
                char line[96];
                std::snprintf(line,sizeof(line),"Mansion mesh submitted - %s (%s)",what,area?"hall":"grounds");
                record(line);
                group.submitted=true;
            }
            if(group.kind==gameHands.kind && !gameHands.reported &&
               (gameHands.rendered[0] || gameHands.rendered[1])) {
                record(group.kind==Activity::Chess?"Mansion hand pose - chess":"Mansion hand pose - cards");
                gameHands.reported=true;
            }
        }
        if(refreshments.active()) {
            table.absolute=true; table.count=0;
            for(int i=0;i<2;i++) if(refreshments.rendered[i]) refreshments.prop[i].append(table);
            if(submitMesh(table) && !refreshments.reported) {
                const char* what=refreshments.kind==Activity::Cone?"ice cream":
                    refreshments.kind==Activity::Dispatch?"dispatch":
                    refreshments.kind==Activity::Pizza?"pizza":
                    refreshments.kind==Activity::Cocktail?"drinks":"coffee";
                char line[140];
                std::snprintf(line,sizeof(line),"Venue props drawn - live hand pose confirmed (%s, area=%d)",what,area);
                record(line);
                refreshments.reported=true;
            }
        }
    }
    if(area==0) drawCorners(eye);
    drawWorks(eye,area);
    if(haze.count) {
        set(8,at<void*>(0)); set(12,at<void*>(1));
        submitMesh(haze);
    }
    for(int i=stateCount-1;i>=0;i--) set(states[i],at<void*>(saved[i]));
}
void __cdecl drawStreetProps() {
    drawTable();
    refreshments.rendered[0]=refreshments.rendered[1]=false;
    gameHands.rendered[0]=gameHands.rendered[1]=false;
    for(auto& scene:cornerProps) scene.rendered[0]=scene.rendered[1]=false;
    for(auto& job:labor) job.rendered=false;
    drawEffects();
}
// Vice City: at start-up. GTA III: on the first game tick. Skin and Bones and
// other renderer mods may replace that code while the game is still loading, and
// whoever comes last wins. After that, MinHook keeps whatever is there.
void hookBodies() {
    static bool tried=false;
    if(tried || !furnitureHooked || !(manager.cfg.refreshments || manager.cfg.crew)) return;
    tried=true;
    void* render=at<void*>(bodyEntry);
    const MH_STATUS made=MH_CreateHook(render,reinterpret_cast<void*>(&drawBody),reinterpret_cast<void**>(&renderBody));
    if(made==MH_OK) {
        snacksHooked=MH_EnableHook(render)==MH_OK;
        if(!snacksHooked) MH_RemoveHook(render);
    }
    if(!snacksHooked) record("Hand props unavailable - native hangouts only");
#ifdef WZ_III
    else record("Hands and seats connected to the body renderer");
#endif
}
void hookTables() {
    if((!manager.cfg.cards && !manager.cfg.refreshments && !manager.cfg.mansionLife && !manager.cfg.crew) || !manager.cfg.social || !manager.cfg.streetLife) return;
    void* effects=at<void*>(art.effects);
    if(MH_CreateHook(effects,reinterpret_cast<void*>(&drawStreetProps),
            reinterpret_cast<void**>(&drawEffects))==MH_OK) {
        if(MH_EnableHook(effects)==MH_OK) {
            furnitureHooked=true;
            cardsHooked=manager.cfg.cards;
#ifndef WZ_III
            hookBodies();
#endif
            return;
        }
        MH_RemoveHook(effects);
    }
    record("Table renderer unavailable - using conversations");
}
