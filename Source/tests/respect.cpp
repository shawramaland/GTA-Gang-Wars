// The whole story of both games, mission by mission, as the gangs see it.
#include "../Respect.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace wz;
struct Game {
#ifdef WZ_III
    std::set<int> done; std::set<int> orders{Cartel}; Deeds d{};
#else
    std::set<int> done; std::set<int> orders; Deeds d{};
#endif
    Standing st(int s) const { return standing(s,[&](std::uint16_t f){ return done.count(f)>0; },[&](int k){ return orders.count(k)>0; }); }
    int v(int s) { Standing n[sideCount]; for(int i=0;i<sideCount;++i) n[i]=st(i); d.settle(n); return d.value(s,n[s]); }
    Feel f(int s) { return feelAt(v(s)); }
    void play(std::vector<int> m) { for(int x:m) done.insert(x); }
    void kill(int s,int n=1) { for(int i=0;i<n;++i) { d.wrong(s,12); v(s); } }
};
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
#else
    // Nobody minds Tommy when he gets off the plane, and nobody loves him.
    { Game g; for(int s=0;s<sideCount;++s) assert(g.f(s)==Feel::Neutral && !g.st(s).foe);
      g.kill(Haitians,30); assert(g.f(Cubans)==Feel::Neutral); g.kill(Bikers,30); assert(g.f(Sharks)==Feel::Liked); } // the Sharks have no story
    // Diaz, from Guardian Angels to Rub Out.
    { Game a; a.play({924,940}); assert(a.f(DiazMen)==Feel::Liked); a.play({944}); assert(a.f(Sharks)==Feel::Disliked);
      a.play({948,952}); assert(a.f(DiazMen)==Feel::Liked || a.f(DiazMen)==Feel::Respected); a.play({968}); assert(a.f(DiazMen)==Feel::Disliked && !a.st(DiazMen).foe);
      a.kill(DiazMen,40); assert(a.f(DiazMen)==Feel::Disliked);                                   // still no shooting on sight before the mission
      a.play({956}); assert(a.st(DiazMen).foe && a.v(DiazMen)==-100); a.kill(Cubans,50); assert(a.v(DiazMen)==-100); }
    // Cubans and Haitians in the order the script offers them, whatever he shoots in between.
    for(int dead=0;dead<2;++dead) {
        Game a; const std::vector<int> order{1116,1120,1136,1140,1144,1124,1128};
        for(int m:order) {
            // The boss's own people never hunt him before his last job is done.
            if(dead) { a.kill(Cubans,25); a.kill(Haitians,25); }
            assert(a.f(Cubans)!=Feel::Hated && a.f(Haitians)!=Feel::Hated);
            if(!dead) assert(a.f(Cubans)>=Feel::Neutral && a.f(Haitians)>=Feel::Neutral);
            a.play({m});
        }
        assert(a.st(Haitians).foe && a.v(Haitians)==-100 && !a.st(Cubans).foe);
        if(!dead) { assert(a.f(Cubans)==Feel::Respected); a.kill(Cubans,12); assert(a.f(Cubans)==Feel::Hated); a.d.fade(20000); assert(a.f(Cubans)==Feel::Respected); }
    }
    { Game a; a.play({1120,1136,1140,1144}); assert(a.f(Haitians)==Feel::Liked); }
    // Mitch Baker.
    { Game a; a.play({1100}); assert(a.f(Bikers)==Feel::Neutral); a.play({1104}); assert(a.f(Bikers)==Feel::Liked); a.play({1108}); assert(a.f(Bikers)==Feel::Respected);
      a.kill(Bikers,2); assert(a.f(Bikers)==Feel::Liked); a.kill(Bikers,12); assert(a.f(Bikers)==Feel::Hated); }
    // A war for the block: fifteen men at two points each, after three at twelve.
    { Game a; a.play({1100,1104,1108,956,1120,1128}); a.kill(Sharks,3); for(int i=0;i<15;++i) { a.d.wrong(Sharks,2); a.v(Sharks); }
      assert(a.f(Sharks)==Feel::Hated); a.d.fade(900); assert(a.f(Sharks)==Feel::Disliked); }
    // Sonny: nobody in the city cares, then cold, then war, and it stays that way.
    { Game a; a.play({924,940,944,948,952,968}); assert(a.v(Forellis)==0); a.play({956}); assert(a.f(Forellis)==Feel::Disliked && !a.st(Forellis).foe);
      a.kill(Forellis,40); assert(a.f(Forellis)==Feel::Disliked && a.v(Forellis)==-45); a.d.fade(9000);
      a.kill(DiazMen,60); assert(a.f(Forellis)==Feel::Disliked);                            // no friends there
      a.play({1076}); assert(a.st(Forellis).foe && a.v(Forellis)==-100); a.play({1080}); assert(a.st(Forellis).foe);
      Game early; early.kill(Forellis,40); assert(early.f(Forellis)==Feel::Disliked); }
    // The game's own order is the last word.
    { Game a; a.play({1100,1104,1108}); a.orders.insert(Bikers); assert(a.v(Bikers)==-100); }
    for(int a=0;a<sideCount;++a) for(int b=0;b<sideCount;++b) { assert(bond(a,b)==bond(b,a)); if(a==b) assert(!bond(a,b)); }
    for(const auto& p:pairs) { const int a=sideOf(p.a.pedType,0),b=sideOf(p.b.pedType,0); if(a>=0 && b>=0) assert(bond(a,b)>0); }  // wars only between enemies
    for(int s=0;s<sideCount;++s) { const Crew c=sideCrew(s); assert(sideOf(c.pedType,c.skin)==s && sideType(s)==c.pedType); bool found=false; for(const auto& d:districts) found|=d.pedType==c.pedType && d.skin==c.skin; assert(found); }
    for(int t:{0,4,6,13,14,-1}) assert(sideOf(t,0)<0);
    { Memory m; Deeds d{}; d.street[Haitians]=-50; m.note(1000000,d); d.street[Haitians]=-70; d.street[Bikers]=12; m.note(2000000,d);
      char text[8192]; assert(m.write(text,sizeof(text))>0); Memory b; assert(b.read(text) && b.n==2 && b.at(2000000).street[Bikers]==12 && b.at(1000000).street[Haitians]==-50);
      assert(!b.read("nonsense") && b.read("WarZones respect 1\n5 1 2\nx\n") && !b.n);
      // A file of v0.32 has no Forellis yet, with and without the end of a Windows line.
      assert(b.read("WarZones respect 1\r\n500 -10 20 -30 40 -50\r\n900 1 2 3 4 5\r\n") && b.n==2);
      assert(b.at(500).street[Bikers]==-50 && b.at(500).street[Forellis]==0 && b.at(900).street[Cubans]==1);
      assert(b.read("WarZones respect 1\n500 -10 20 -30 40 -50\n900 1 2 3 4 5 -60") && b.n==2 && b.at(500).street[Forellis]==0 && b.at(900).street[Forellis]==-60); }
    { Holdings h{}; int o[3];
      mob=Mob::Moved; assert(around({-900,-1400,10},h,false,o,170.f,true)>=1 && o[0]==Forellis);
      mob=Mob::Away; assert(around({-900,-1400,10},h,false,o,170.f,true)>=1 && o[0]==DiazMen);
      int n=around({-950,110,10},h,false,o); assert(n>=1 && o[0]==Haitians);
      n=around({-1000,-600,10},h,false,o); assert(n>=1 && o[0]==Cubans);
      n=around({-30,1000,10},h,false,o); assert(n>=1 && o[0]==Sharks);
      n=around({-600,1000,10},h,false,o); assert(n>=1 && o[0]==Bikers);
      n=around({-400,-550,20},h,false,o,170.f,false); assert(n>=1 && o[0]==DiazMen);                // the mansion before and after
      n=around({-400,-550,20},h,false,o,170.f,true); for(int i=0;i<n;++i) assert(o[i]!=DiazMen);
      h.take(4,13,true); n=around({-1000,-600,10},h,false,o,170.f,true); for(int i=0;i<n;++i) assert(o[i]!=Cubans);
      assert(around({480,-1000,10},h,false,o,170.f,true)==0); }
    std::puts("OK: Vice City's gangs follow its story as well");
#endif
}
