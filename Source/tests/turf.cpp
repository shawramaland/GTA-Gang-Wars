// Who owns a block, what starts a war, and the answer given to the game.
#include "../District.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace wz;
int main() {
#ifndef WZ_III
    constexpr int b1=13,b2=8,d2=2;
#else
    constexpr int b1=13,b2=12,d2=5;
#endif
    for(int i=0;i<areaCount;++i) assert(calm(i)?!nativeCrew(i,true).pedType:Holdings::byType(nativeCrew(i,false).pedType)!=nullptr);
    Holdings h{};
    const int a=4,home=nativeCrew(a,true).pedType;
    int other=0; for(const auto& c:districts) if(c.pedType!=home) other=c.pedType;
    // One lost street war is not the end, two in a row are. A win resets it.
    assert(!h.settle(a,other,true) && h.crew(a,true).pedType==home);
    assert(!h.settle(a,home,true));
    assert(!h.settle(a,other,true) && h.settle(a,other,true) && h.crew(a,true).pedType==other);
    assert(!h.settle(a,home,true) && h.settle(a,home,true) && h.owner[a]==0);
#ifndef WZ_III
    assert(!h.take(0,9,true) && h.crew(0,true).pedType==13 && h.crew(0,false).pedType==10);   // the island is Tommy's
    assert(h.take(3,13,true) && h.crew(3,true).pedType==13);
    assert(h.crew(3,false).pedType==8);                                                      // a new game: no Vercettis yet
    assert(!h.take(3,13,true));
#else
    assert(h.take(0,9,true) && h.crew(0,true).pedType==9);
    // Where the game's own script puts them, at places everybody knows.
    const struct { float x,y; int gang; } known[]={{1219,-321,7},{960,-700,8},{975,-1112,8},{940,-230,9},{459,-1413,10},{372,-560,11},
        {420,-240,12},{-443,-6,13},{-600,300,12},{892,-425,0},{1190,-870,0},{0,-700,0},{0,-1300,0},{1455,-187,0},{-1000,-800,0},{-1100,400,0},{-1100,0,0}};
    for(const auto& k:known) assert(nativeCrew(areaAt({k.x,k.y,10}),false).pedType==k.gang);
    assert(!h.take(2,7,true) && !h.take(13,7,true) && !h.settle(18,7,true));
    for(const auto& l:landmarks) assert(landmarkCrew(l,false).pedType==7);
#endif
    // The blocks go with the save game. Two wins after the save, then it is loaded.
    {
        Ledger l{}; Holdings now{}; const Time save=41609796;
        assert(now.take(3,b1,true)); l.note(save-9000000,now);
        assert(now.take(4,b2,true)); l.note(save+296758,now);
        now.losses[d2]=1; l.note(save+368855,now);
        assert(l.n==3);
        char text[4096]; assert(l.write(text,sizeof(text))>0);
        Ledger back{}; assert(back.read(text) && back.n==3);
        const Holdings old=back.at(save),late=back.at(save+400000),fresh=back.at(5000);
        assert(old.owner[3]==b1 && !old.owner[4] && !old.losses[d2]);
        assert(late.owner[3]==b1 && late.owner[4]==b2 && late.losses[d2]==1);
        for(int o:fresh.owner) assert(!o);
        // Looking at the older game changes nothing. Winning there replaces what came later.
        back.note(save+1000,old); assert(back.n==3);
        Holdings other=old; assert(other.take(d2,b1,true)); back.note(save+2000,other);
        assert(back.n==2 && back.at(save+400000).owner[d2]==b1 && !back.at(save+400000).owner[4]);
        // Hundreds of changes still fit, and the present stays right.
        Holdings many{}; Time t=save;
        for(int k=0;k<900;++k) { t+=1000; const int a=k%5; many.losses[a]^=1; if(k%7==0) many.owner[a]=many.owner[a]?0:b2; l.note(t,many);
            const Holdings q=l.at(t); for(int a2=0;a2<areaCount;++a2) assert(q.owner[a2]==many.owner[a2] && q.losses[a2]==many.losses[a2]); }
        assert(l.n<=Ledger::most && l.write(text,sizeof(text))>0);
        assert(!back.read("") && !back.read("WarZones turf 1\n3 13 0\n") && !back.n && back.read("WarZones turf 2\n5 99 5 1\n6 3 77 0\nx y\n") && !back.n);
    }

    KillWatch k{}; int t[24]{}; t[7]=50;
    assert(k.feed(1000,t,4,7)==0);                          // kills from before do not count
    t[7]=51; assert(k.feed(2000,t,4,7)==1);
    t[8]=9;  assert(k.feed(3000,t,4,7)==1);                 // another gang
    t[7]=52; assert(k.feed(50000,t,4,7)==2);
    t[7]=53; assert(k.feed(70000,t,4,7)==2);                // the first is over a minute old
    t[7]=54; assert(k.feed(71000,t,4,7)==3);
    assert(k.feed(72000,t,5,7)==0);                         // next block, new count
    t[7]=0;  assert(k.feed(73000,t,5,7)==0);                // a game was loaded
    t[7]=2;  assert(k.feed(74000,t,5,0)==0 && k.feed(75000,t,5,7)==0);

    // Zone data: shares of nine gangs on top of the police share.
    for(int to:{0,1,2,3,5,6}) {
        std::uint16_t z[0x44/2]; for(int i=0;i<0x22;++i) z[i]=std::uint16_t(7000+i);
        const int share[9]={0,120,40,0,30,10,0,15,5}; int c=60; z[0x20]=60;
        for(int i=0;i<9;++i) { c+=share[i]; z[0x17+i]=std::uint16_t(c); }
        const int end=c; std::uint16_t was[0x22]; std::memcpy(was,z,sizeof(z));
        handOver(z,to);
        int before=60; for(int i=0;i<9;++i) { const int s=z[0x17+i]-before; before=z[0x17+i]; assert(s==(i==4||i>6?share[i]:i==to?170:0)); }
        assert(before==end && z[0x20]==60);
        for(int i=0;i<0x22;++i) if(i<0x17 || i>0x1F) assert(z[i]==was[i]);
    }
    std::uint16_t z[0x22]{}; handOver(z,6); for(auto v:z) assert(!v);
#ifndef WZ_III
    // v0.33: Viceport follows the story.
    { Holdings v{}; mob=Mob::Away;
      assert(areaAt({-950,-1398,11})==port && v.crew(port,true).pedType==10);
      mob=Mob::Moved; assert(v.crew(port,true).pedType==11 && !mobGone(v,true));
      for(int i=0;i<5;++i) assert(!v.settle(port,10,true) && !v.settle(2,10,true));                // Diaz is dead
      { Holdings o{}; o.owner[2]=10; assert(o.crew(2,true).pedType==12); mob=Mob::Away; assert(o.crew(2,true).pedType==10); mob=Mob::Moved; }
      assert(!v.settle(port,9,true) && v.settle(port,9,true) && v.crew(port,true).pedType==9);     // others may still take it
      assert(!v.settle(port,11,true) && v.settle(port,11,true) && !v.owner[port]);                 // and they may take it back
      mob=Mob::Beaten; for(int i=0;i<5;++i) assert(!v.settle(port,9,true) && !v.settle(4,11,true));  // the rest is for Tommy
      assert(!mobGone(v,true) && v.take(port,13,true) && mobGone(v,true) && v.crew(port,true).pedType==13);
      for(int i=0;i<5;++i) assert(!v.settle(port,11,true));
      { Holdings o=v; o.owner[3]=11; assert(!mobGone(o,true)); }
      // What he took before they came stays his.
      Holdings mine{}; mob=Mob::Away; assert(mine.take(port,13,true)); mob=Mob::Moved; assert(mine.crew(port,true).pedType==13); mob=Mob::Beaten; assert(mine.crew(port,true).pedType==13);
      Random r{77}; Settings c{}; Fight f{}; c.raidSize=15;
      mob=Mob::Moved; f.planRaid(r,c,1000,forelli); const int full=f.waveSize[0]+f.waveSize[1]+f.waveSize[2];
      mob=Mob::Beaten; f.planRaid(r,c,1000,forelli); const int rest=f.waveSize[0]+f.waveSize[1]+f.waveSize[2];
      assert(full==15 && rest==7); for(int i=0;i<f.side();++i) assert(f.actors[i].spec.gun!=rifle && f.actors[i].spec.type==11);
      f.planRaid(r,c,1000,{"Sharks",9,87}); assert(f.waveSize[0]+f.waveSize[1]+f.waveSize[2]==15);
      mob=Mob::Away; }
#endif
    std::puts("OK: turf changes hands, follows the save game, three kills start it, zone shares add up");
}
