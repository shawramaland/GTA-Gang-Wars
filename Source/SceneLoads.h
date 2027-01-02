#pragma once
#include "Models.h"

namespace wz {
#ifndef WZ_III
// VC can discard an ordinary ped request before the next street-life poll.
// Reserve only missing models for the short gap between request and use.
// Requirements are bits shared by the game, scripts and this plugin.
struct SceneLoads {
    struct Hold {
        int id=0, costume=-1;
        Time sent=0;
    };
    Hold held[10]{}; // two Vercetti peds, two guns, one cab, two airport peds and the two from Bar Brawl
    int cached[4]={-1,-1,-1,-1};           // sgoona, sgoonb, dgoona, dgoonc
    Time previous[2]{};
    bool searched[2]{}, announced[2]{};
    int reports=0;
    static constexpr Time lifetime=6500;
    Hold* find(int id) {
        for(auto& h:held) if(h.id==id) return &h;
        return nullptr;
    }
    template<class Game,class Send>
    void queue(Game& w,int id,int costume,Status before,Time now,Send send) {
        if(id<=0 || before.state!=0 || before.renderable) return;
        Hold* h=find(id);
        if(h && (h->costume!=costume || now-h->sent<550)) return;
        if(!h) h=find(0);
        if(!h) return;
        // Never acquire or release an existing game or script requirement.
        bool claim=!(before.flags&6);
        send(ModelBatch::priority|(claim?ModelBatch::script:0));
        if(claim && (w.inspect(id).flags&ModelBatch::script) &&
           (costume<0 || w.identity(id)==costume)) *h={id,costume,now};
    }
    template<class Game>
    bool want(Game& w,int id,bool ask,Time now) {
        auto s=w.inspect(id);
        if(s.loaded()) return true;
        if(ask) queue(w,id,-1,s,now,[&](int flags){w.request(id,flags);});
        return false;
    }
    template<class Game>
    void collect(Game& w,Time now,const ModelBatch& battle,bool stop) {
        for(auto& h:held) {
            if(!h.id || (!stop && now-h.sent<lifetime)) continue;
            // A fight can start while walking away from a venue. Its batch
            // may borrow our held model throughout the opening deployment.
            bool borrowed=false;
            for(int i=0;!stop && i<battle.count;++i) borrowed|=battle.items[i].id==h.id;
            if(borrowed) continue;
            if((h.costume<0 || w.identity(h.id)==h.costume) &&
               (w.inspect(h.id).flags&ModelBatch::script)) w.drop(h.id);
            h={};
        }
        if(stop) {
            for(int& c:cached) c=-1;
            for(int i=0;i<2;++i) searched[i]=announced[i]=false;
        }
    }
};
#endif
} // namespace wz
