// The whole story of GTA III, mission by mission, as the gangs see it.
#include "../Respect.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace wz;
#ifdef WZ_III
struct Game {
    std::set<int> done; std::set<int> orders{Cartel}; Deeds d{};
    Standing st(int s) const { return standing(s,[&](std::uint16_t f){ return done.count(f)>0; },[&](int k){ return orders.count(k)>0; }); }
    int v(int s) { Standing n[sideCount]; for(int i=0;i<sideCount;++i) n[i]=st(i); d.settle(n); return d.value(s,n[s]); }
    Feel f(int s) { return feelAt(v(s)); }
    void play(std::vector<int> m) { for(int x:m) done.insert(x); }
    void kill(int s,int n=1) { for(int i=0;i<n;++i) { d.wrong(s,12); v(s); } }
};
#endif
int main() {
#ifdef WZ_III
    Game g;
    // The first minute: only the Cartel, Catalina's people, want him dead.
    for(int s=0;s<sideCount;++s) assert(g.f(s)==(s==Cartel?Feel::Hated:Feel::Neutral));
    // Nobody gets ahead of the story, however many Triads he shoots for the Mafia.
    g.kill(Triads,20); assert(g.f(Mafia)==Feel::Neutral && g.f(Triads)==Feel::Hated);
    { Game h; h.kill(Cartel,50); assert(h.f(Yakuza)==Feel::Neutral && h.f(Cartel)==Feel::Hated); }
    // Working for Luigi, Joey and Toni.
    { Game a; a.play({992,996,1000,1004,1008}); assert(a.f(Mafia)==Feel::Liked && a.f(Diablos)==Feel::Disliked);
      a.play({1016,1020}); assert(a.f(Triads)==Feel::Disliked && !a.st(Triads).foe);
      a.play({1024,1028,1032,1036,1044}); assert(a.f(Mafia)==Feel::Respected && a.f(Triads)==Feel::Disliked);
      a.play({1048}); a.orders.insert(Triads); assert(a.f(Triads)==Feel::Hated && a.st(Triads).foe);     // The Pick-Up
      a.play({1052,1056,1060,1068,1072,1076,1080}); assert(a.v(Mafia)>=80);
      // Shooting his own bosses' men costs respect, but they still need him.
      a.kill(Mafia,30); assert(a.f(Mafia)==Feel::Neutral || a.f(Mafia)==Feel::Disliked); assert(a.f(Mafia)!=Feel::Hated);
      a.d.fade(100000); a.play({1084}); assert(a.f(Mafia)==Feel::Disliked);                                                  // Last Requests
      a.kill(Triads,50); assert(a.f(Mafia)==Feel::Disliked);
      a.play({1264}); a.orders.insert(Mafia); a.kill(Triads,50);
      assert(a.st(Mafia).foe && a.v(Mafia)==-100 && a.f(Yakuza)==Feel::Liked);                             // Sayonara Salvatore
      a.play({1268,1272,1276,1280,1316,1320,1324,1328,1332}); assert(a.f(Yakuza)==Feel::Respected);
      // Kenji dies in "Waka-Gashira Wipeout!" and the Yakuza blame the Cartel.
      a.play({1340,1344,1348}); assert(a.f(Yakuza)==Feel::Respected);
      // El Burro. His last job clears the mark of the first one.
      a.play({1112,1116,1120}); const int before=a.v(Diablos); a.done.erase(1112); a.play({1124}); assert(a.v(Diablos)>before && a.f(Diablos)!=Feel::Neutral);
      a.play({1356,1360}); a.orders.insert(Diablos); assert(a.st(Diablos).foe && a.f(Yardies)==Feel::Liked); // Uzi Rider
      a.play({1364}); assert(a.f(Yardies)==Feel::Respected);
      a.done.erase(1356); a.play({1368}); a.orders.insert(Yardies); assert(a.v(Yardies)==-100);            // Kingdom Come
      a.play({1436}); assert(a.f(Nines)==Feel::Disliked && a.f(Jacks)==Feel::Neutral);
      a.play({1440,1444,1448,1452}); assert(a.f(Nines)==Feel::Hated && a.f(Jacks)==Feel::Respected);
      a.kill(Jacks,40); a.kill(Yakuza,40);
      assert(!a.st(Yakuza).foe && !a.st(Jacks).foe);                                                       // these two never turn on him
      assert(a.f(Yakuza)!=Feel::Hated && a.f(Jacks)!=Feel::Hated);
      int foes=0; for(int s=0;s<sideCount;++s) foes+=a.st(s).foe; assert(foes==5);
      // No amount of blood makes an enemy of the story like him.
      a.kill(Nines,50); a.kill(Cartel,50); for(int s:{Mafia,Triads,Diablos,Yardies,Cartel}) assert(a.v(s)==-100);
      // The order in the game alone is enough, also when the flags cannot be read.
      Game b; b.orders.insert(Yakuza); assert(b.v(Yakuza)==-100); }
    // Two dead and they mind, five and they shoot on sight. Forgotten in time.
    { Game a; a.kill(Yakuza,1); assert(a.f(Yakuza)==Feel::Neutral); a.kill(Yakuza,1); assert(a.f(Yakuza)==Feel::Disliked);
      a.kill(Yakuza,3); assert(a.f(Yakuza)==Feel::Hated); a.d.fade(300); assert(a.f(Yakuza)==Feel::Disliked); a.d.fade(6000); assert(a.v(Yakuza)==0); }
    // Relations: the same both ways, and nobody is in league with those the story sets against him.
    for(int a=0;a<sideCount;++a) for(int b=0;b<sideCount;++b) { assert(bond(a,b)==bond(b,a)); if(a==b) assert(!bond(a,b)); }
    assert(bond(Mafia,Triads)==2 && bond(Yardies,Cartel)<0 && bond(Yakuza,Cartel)==2 && bond(Diablos,Yardies)==2 && bond(Jacks,Nines)==2 && bond(Triads,Cartel)<0);
    for(const auto& p:pairs) assert(bond(sideOf(p.a.pedType,p.a.skin),sideOf(p.b.pedType,p.b.skin))>0);  // wars only between enemies
    for(int s=0;s<sideCount;++s) { const Crew c=sideCrew(s); assert(sideOf(c.pedType,c.skin)==s); }
    assert(sideOf(7,11)==Mafia && sideOf(13,22)==Jacks && sideOf(13,23)==Nines && sideOf(4,1)<0 && sideOf(0,0)<0);
    // It goes with the save game.
    { Memory m; Deeds d{}; d.street[Yakuza]=-50; m.note(1000000,d); d.street[Yakuza]=-70; d.street[Mafia]=12; m.note(2000000,d);
      char text[8192]; assert(m.write(text,sizeof(text))>0); Memory b; assert(b.read(text) && b.n==2);
      assert(b.at(500000).street[Yakuza]==0 && b.at(1000000).street[Yakuza]==-50 && b.at(2000000).street[Mafia]==12);
      assert(b.at(1090000).street[Yakuza]==-49);
      b.note(1500000,d); assert(b.n==2 && b.at(9000000).street[Yakuza]>-70);
      Time t=3000000; for(int i=0;i<3000;++i) { t+=7000; d.street[i%8]=float(i%90-45); b.note(t,d); for(int s=0;s<sideCount;++s) assert(std::fabs(b.at(t).street[s]-d.street[s])<.51f); }
      assert(b.n<=Memory::most && b.write(text,sizeof(text))>0);
      assert(!b.read("") && !b.read("nonsense") && !b.n && b.read("WarZones respect 1\n5 1 2\nx\n") && !b.n); }
    // The meters: who is near.
    { Holdings h{}; int o[3];
      assert(around({1219,-321,10},h,false,o)>=1 && o[0]==Mafia);
      int n=around({960,-700,10},h,false,o); assert(n>=1 && o[0]==Triads);
      n=around({-443,-6,10},h,false,o); assert(n>=2 && o[0]==Jacks && o[1]==Nines);
      n=around({-443,-6,10},h,true,o); for(int i=0;i<n;++i) assert(o[i]!=Nines);
      assert(around({-1000,-800,10},h,false,o)==0); }
    std::puts("OK: respect follows the story from the first mission to the last");
#endif
}
