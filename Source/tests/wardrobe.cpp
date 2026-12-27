// Mock the extra character directory and the streaming table without a game.
#include "../SceneLoads.h"
#include <cstring>
#include <strings.h>
#include <cassert>
#include <cstdio>
using namespace wz;
#ifndef WZ_III
#define __thiscall
#define __cdecl
#define _strnicmp strncasecmp
using Byte=unsigned char;
using Word=std::uintptr_t;
struct {Word modelOperand=0x80000;} g;
Time clockMs=1600;
Director manager{};
SceneLoads sceneLoads{};
int released[130]{},requeues=0;
struct Info { char name[21]="special"; int refs=0; Status state{0,0,false}; };
Info models[130]{};
int loads=0;
bool missing=false;
bool canRead(Word p,Word) { return p>0; }
template<class T> T read(Word loc) {
    if constexpr(std::is_same_v<T,void*>) {
        assert(loc==0xA10730);
        return models;
    } else {
        if(loc==g.modelOperand) return T(0x1000);
        if(loc>=0x1000 && loc<0x1000+4*130) return T(0x10000+(loc-0x1000)*16);
        int slot=(loc-0x10000)/64;
        assert(slot>=0 && slot<130);
        return T(loc%64==0x19?7:models[slot].refs);
    }
}
void record(const char*) {}
bool find(void*,const char* name,unsigned*,unsigned* n) {
    assert(!std::strcmp(name,"sgoona") || !std::strcmp(name,"sgoonb"));
    *n=2048;
    return !missing;
}
char special(int slot,char* name,int flags) {
    assert(slot!=121 && slot!=120 && slot!=119 && slot>=109 && slot<123);
    assert(flags==20);
    std::strcpy(models[slot].name,name);
    // One loader binds the second name without enqueuing the DFF.
    if(name[5]=='a') models[slot].state={2,flags,false};
    ++loads;
    return 1;
}
template<class T> T at(Word where) {
    if constexpr(std::is_same_v<T,const char*>) return models[(where-0x10000)/64].name;
    else if constexpr(std::is_same_v<T,decltype(&find)>) { assert(where==0x487220);return find; }
    else { assert(where==0x40AA60);return special; }
}
struct Native {
    Status inspect(int slot) const { assert(slot>=109 && slot<130);return models[slot].state; }
    void request(int slot,int flags) const {
        assert(flags==20 && identity(slot)==1);
        models[slot].state={2,flags,false};
        ++requeues;
    }
    void drop(int slot) const {
        assert(models[slot].state.flags&4);
        models[slot].state.flags&=~4;
        ++released[slot];
    }
#include "../Wardrobe.inl"
};
#endif
int main() {
#ifndef WZ_III
    Native w{};
    int out[2]{};
    models[121].refs=1;
    models[120].state.flags=4;
    std::strcpy(models[119].name,"bounca");
    missing=true;
    assert(!w.outfits(out,true) && loads==0);
    missing=false; clockMs+=750;
    assert(!w.outfits(out,true) && loads==2);
    assert(requeues==1 && !w.outfits(out,false));
    // Slow, staggered requests. The first must survive until its partner is ready.
    int left=sceneLoads.cached[0],right=sceneLoads.cached[1];
    assert(left!=right && left>0 && right>0);
    clockMs+=700;
    assert(!w.outfits(out,true) && loads==2);
    for(int id:{left,right}) {
        clockMs+=850;
        auto& m=models[id].state;
        m=(m.flags&4)?Status{1,4,true}:Status{0,0,false};
        if(id==left) assert(!w.outfits(out,true) && loads==2);
    }
    assert(w.outfits(out,true) && out[0]!=out[1]);
    assert(!w.bound({11,68,pistol}) && !w.bound({11,69,pistol}));
    assert(w.bound({11,out[0],pistol}) && w.bound({11,out[1],uzi}));
    int recycled=out[0];
    std::strcpy(models[recycled].name,"another");
    assert(!w.bound({11,recycled,pistol}) && !w.outfits(out,false));
    ModelBatch batch{};
    batch.include(right);
    clockMs+=SceneLoads::lifetime;
    sceneLoads.collect(w,clockMs,batch,false);
    assert(!released[left] && !released[right]); // recycled slot and borrowed outfit
    batch.close(w);
    sceneLoads.collect(w,clockMs,batch,false);
    assert(released[right]==1 && !released[left] && !released[120]);
    sceneLoads.collect(w,clockMs,batch,true);
    assert(!sceneLoads.searched && sceneLoads.cached[0]==-1);
    manager.cfg.goons=false;
    Random rng{124};
    for(int i=0;i<100;i++) {
        Fight b{};b.plan(rng,manager.cfg,false,clockMs,-1);
        for(int j=0;j<b.count;j++) assert(b.actors[j].spec.type!=11);
    }
    std::puts("OK: airport pair, busy slots, delayed loading, recycled bindings and no suits");
#endif
}
