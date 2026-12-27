#include <array>
#include "../Models.h"
#include <cassert>
#include <cstdio>
using namespace wz;

// Engine substitute for testing priority requests, stalled jobs and shared flags.
struct Streaming {
    Status st[256]{};
    int requested[256]{}, released[256]{}, pumps=0;
    bool wait=false;
    Streaming() { for(auto& m:st) m={0,0,false}; }
    Status inspect(int id) { assert(id>0 && id<256); return st[id]; }
    int weaponModel(int w) { return 200+ModelBatch::index(w); }
    void request(int id,int f) {
        assert((f&16)!=0);
        ++requested[id];
        st[id].flags|=f;
        st[id].state=2;
    }
    void complete(int id) {
        auto& m=st[id];
        // Missing, unclaimed traffic is evicted by this simulated streamer.
        if(m.flags&4) m={1,m.flags&~16,true};
        else m={0,0,false};
    }
    void pump() {
        ++pumps;
        if(!wait) for(int id=1;id<256;++id) if(st[id].flags&16) complete(id);
    }
    void drop(int id) {
        assert(st[id].flags&4);
        st[id].flags&=~4;
        ++released[id];
    }
};
Fight planned(int a,int b,bool manual=true) {
    Fight q{};
    q.count=6; q.manual=manual;
    for(int i=0;i<6;++i) {
        int skin=i<3?a:b;
        if(i%3==1) skin+=(skin&1)?1:-1;
        q.actors[i].spec={i<3?7:8,skin,i%3==0?pistol:i%3==1?uzi:rifle};
    }
    return q;
}
int main() {
    // The two reported VC manual pairs lost variant 83 or 93. Verify each
    // also works if the only usable variant is the secondary one.
    for(auto data:{std::array<int,3>{88,84,83},{85,94,93},{94,86,85},{84,87,88},{83,85,83}}) {
        Streaming s{};
        ModelBatch batch{};
        Fight q=planned(data[0],data[1]);
        int missing=data[2];
        assert(!batch.ready(s,q,0,true));
        assert(!batch.ready(s,q,100,true));
        for(int id=1;id<256;++id) if(id!=missing && s.requested[id]) s.complete(id);
        assert(!batch.ready(s,q,310,true));
        assert(batch.ready(s,q,600,true));
        assert(batch.simplified && !s.pumps);
        for(int i=0;i<6;++i) {
            auto spec=q.actors[i].spec;
            assert(spec.model!=missing && s.inspect(spec.model).loaded());
            assert(s.inspect(s.weaponModel(spec.gun)).loaded());
        }
        // An evicted fallback must be replaceable by the original variant on
        // the next collision probe.
        s.complete(missing);
        int other=missing%2?missing+1:missing-1;
        s.st[other].renderable=false;
        assert(batch.ready(s,q,700,true));
        for(int i=0;i<6;++i) assert(q.actors[i].spec.model!=other);
        batch.close(s);
        for(int id=1;id<256;++id) assert(s.requested[id]==s.released[id]);
    }
    {
        Streaming s{};
        ModelBatch batch{};
        Fight q=planned(83,85);
        s.st[83]={1,4,true}; // Resident script model
        s.st[85]={2,4,false}; // Another script's pending model
        s.st[200]={1,2,true}; // Resident game asset
        for(int i=0;i<10;++i) assert(!batch.ready(s,q,i*100,true));
        assert(batch.ready(s,q,1000,true));
        assert(s.pumps==1 && !batch.simplified && !s.requested[83] && !s.requested[200]);
        batch.close(s);
        assert(!s.released[83] && !s.released[85] && !s.released[200] && s.released[86]==1);
    }
    for(int i=0;i<3;++i) {
        Streaming s{};
        ModelBatch batch{};
        s.wait=true;
        Fight q=planned(85,93,i!=0);
        for(Time t=0;t<8500;t+=100) assert(!batch.ready(s,q,t,i!=1));
        assert(s.pumps==(i==2?1:0));
        batch.close(s);
        for(int id=1;id<256;++id) assert(s.requested[id]==s.released[id]);
    }
    {
        Streaming s{};
        ModelBatch batch{};
        Fight q=planned(83,85);
        for(auto& m:s.st) m={1,0,true};
        s.st[202].renderable=false;
        assert(!batch.ready(s,q,0,true));
        assert(batch.ready(s,q,650,true));
        for(int i=0;i<6;++i) assert(q.actors[i].spec.gun!=rifle);
        s.st[83].renderable=false; s.st[84].renderable=false;
        assert(!batch.ready(s,q,1000,true));
        batch.close(s);
    }
    std::puts("OK: missing variants, weapon fallback, blocked teams, priority pass and shared ownership");
}
