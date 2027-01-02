#pragma once
#include "Encounter.h"

namespace wz {
struct Status {
    int state=-1, flags=0;
    bool renderable=false;
    bool loaded() const { return state==1 && renderable; }
};

// Engine flags are shared bits, not reference counts. Only release a script
// requirement we added to a previously unclaimed, missing model.
struct ModelBatch {
    static constexpr int script=4, priority=16;
    struct Entry {
        int id=0;
        bool asked=false, claimed=false;
        Time sent=0;
        Status status{};
    };
    static constexpr int room=10;
    Entry items[room]{};  // two variants on each side, the two from Bar Brawl, up to three weapons
    int count=0;
    int gunId[3]{};
    Spec planned[capacity]{};
    bool pumped=false, simplified=false;
    int passes=0;
    static int index(int gun) { return gun==pistol ? 0 : gun==uzi ? 1 : 2; }
    bool include(int id) {
        if(id<1 || id>=4096) return false;
        for(int i=0;i<count;++i) if(items[i].id==id) return true;
        if(count==room) return false;
        items[count++].id=id;
        return true;
    }
    bool has(int id) const {
        for(int i=0;i<count;++i) if(items[i].id==id) return items[i].status.loaded();
        return false;
    }
    template<class Game> void close(Game& game) {
        for(int i=0;i<count;++i) {
            auto& m=items[i];
            if(m.claimed && (game.inspect(m.id).flags&script)) game.drop(m.id);
        }
        *this=ModelBatch{};
    }
    template<class Game> void begin(Game& game,const Fight& b) {
        // One member of each gang and basic firearms get first priority.
        include(b.actors[0].spec.model);
        include(b.actors[b.side()].spec.model);
        gunId[0]=game.weaponModel(pistol);
        gunId[1]=game.weaponModel(uzi);
        include(gunId[0]);
        include(gunId[1]);
        for(int i=0;i<b.count;++i) {
            auto s=planned[i]=b.actors[i].spec;
            include(s.model);
            if(s.gun==rifle && !gunId[2]) {
                gunId[2]=game.weaponModel(rifle);
                include(gunId[2]);
            }
        }
    }
    // Choose substitutes only within the planned gangs. Never commit a
    // partially resolved loadout, even if streaming changes between probes.
    bool resolve(Fight& b, bool fallback) {
        Spec final[capacity]{};
        bool changed=false;
        for(int i=0;i<b.count;++i) {
            Spec s=planned[i];
            if(!has(s.model)) {
                if(!fallback) return false;
                int start=(i/b.side())*b.side();
                for(int j=start;j<start+b.side();++j) {
                    auto other=planned[j];
                    if(other.type==s.type && has(other.model)) { s.model=other.model; break; }
                }
                if(!has(s.model)) return false;
                changed=true;
            }
            if(!has(gunId[index(s.gun)])) {
                if(!fallback) return false;
                if(has(gunId[0])) s.gun=pistol;
                else if(has(gunId[1])) s.gun=uzi;
                else return false;
                changed=true;
            }
            final[i]=s;
        }
        for(int i=0;i<b.count;++i) b.actors[i].spec=final[i];
        simplified=changed;
        return true;
    }
    template<class Game> bool ready(Game& game,Fight& b,Time now,bool allowPump) {
        if(!count) begin(game,b);
        ++passes;
        int budget=4;
        bool outstanding=false;
        for(int i=0;i<count;++i) {
            auto& m=items[i];
            m.status=game.inspect(m.id);
            if(m.status.loaded() || m.status.state<0 || m.status.state>4) continue;
            if(m.status.state!=1 && budget && (!m.asked || (m.status.state==0 && now-m.sent>=380))) {
                // Request unclaimed models as temporarily script-required.
                // Already shared or pinned requests receive priority only.
                bool own=m.claimed || !(m.status.flags&script);
                game.request(m.id,priority|(own?script:0));
                m.asked=true;
                m.sent=now;
                m.status=game.inspect(m.id);
                m.claimed|=own && bool(m.status.flags&script);
                --budget;
            }
            outstanding|=m.asked && !m.status.loaded() && (m.status.flags&priority);
        }
        Time elapsed=now-b.since;
        if(resolve(b,elapsed>=550)) return true;
        // Only an explicit key request may ask for a one-time priority-only
        // drain. Ambient encounters always stream in the background.
        if(allowPump && b.manual && !pumped && elapsed>=950 && outstanding) {
            pumped=true;
            game.pump();
            for(int i=0;i<count;++i) items[i].status=game.inspect(items[i].id);
            return resolve(b,true);
        }
        return false;
    }
};
} // namespace wz
