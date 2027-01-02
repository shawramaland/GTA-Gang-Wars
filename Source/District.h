#pragma once
#include "Properties.h"
#include <cstdio>
#include <cstring>
namespace wz {
#ifndef WZ_III
constexpr Crew districts[]={vercetti,forelli,diaz,{"Haitians",8,85},{"Sharks",9,87},
    {"Cubans",7,83},{"Bikers",12,93}};
#else
constexpr Crew districts[]={{"Mafia",7,10},{"Triads",8,12},{"Diablos",9,14},
    {"Yakuza",10,16},{"Yardies",11,18},{"Cartel",12,20},{"Hoods",13,22}};
#endif
// Fixed areas, so a gang stays where you last saw it. They can change hands.
// `Holdings` remembers who took what; nothing is written into the save.
struct Zone { float x0,y0,x1,y1; };
#ifndef WZ_III
// v0.20: the borders are the ones the game itself names on screen (navig.zon),
// so a block is where the player reads its name. The order is part of the .trf.
constexpr int areaCount=11;
constexpr const char* areaNames[areaCount]={"Starfish Island","Prawn Island","Downtown","Little Haiti",
    "Little Havana","Viceport","Vice Point","Washington Beach","Ocean Beach","Leaf Links","Escobar Airport"};
constexpr Zone zones[areaCount]={
    {-748.206f,-818.266f,-104.505f,-241.467f},{-213.73f,797.605f,163.656f,1243.47f},{-1613.03f,413.128f,-213.73f,1677.32f},
    {-1208.21f,-241.467f,-578.289f,412.66f},{-1208.21f,-898.738f,-748.206f,-241.467f},{-1208.21f,-1779.61f,-253.206f,-898.738f},
    {163.656f,-351.153f,1246.03f,1398.85f},{-103.97f,-930.526f,1246.03f,-351.153f},{-253.206f,-1805.37f,1254.9f,-930.526f},
    {-213.73f,-241.429f,163.656f,797.605f},{-1888.21f,-1779.61f,-1208.21f,230.39f}
};
inline int areaAt(Vec p) {
    int best=0; float near_=1e18f;
    if(p.x>-400.f && p.x< -213.f && p.y>350.f && p.y<797.f) return 9;    // the tip of the golf island
    for(int i=0;i<areaCount;++i) {
        const Zone& z=zones[i];
        const float dx=std::max({z.x0-p.x,p.x-z.x1,0.f}),dy=std::max({z.y0-p.y,p.y-z.y1,0.f}),d=dx*dx+dy*dy;
        if(d<near_) { near_=d; best=i; if(d<=0.f) break; }
    }
    return best;
}
// v0.22: the beach side and the airport have no gangs. The game's own script (main.scm) puts none
// there either: Haitians, Cubans, Bikers and the Sharks of Prawn Island are all.
constexpr Crew nobody{"Nobody",0,0};
constexpr bool calm(int area) { return area>=6 && area<=10; }
inline Crew nativeCrew(int area,bool estate) {
    switch(area) {
        case 0: return estate?vercetti:diaz;
        case 1: return districts[4];                   // Sharks
        case 6: case 7: case 8: case 9: case 10: return nobody;
        case 2: return districts[6];                   // Bikers
        case 3: return districts[3];                   // Haitians
        case 4: return districts[5];          // Cubans
        default: return mob==Mob::Away?diaz:forelli;    // Viceport
    }
}
constexpr int port=5;
#else
// v0.25: the borders of GTA III's own zones (gta3.zon), and in each the gang its
// script (main.scm, 0x015C) lets walk there. Everywhere else the script has none,
// so there is none here either. The first nine keep their numbers in the .trf.
constexpr int areaCount=25;
constexpr const char* areaNames[areaCount]={"Saint Mark's","Chinatown","the Red Light District","Hepburn Heights",
    "Torrington","Newport","Fort Staunton","Wichita Gardens","Cedar Grove","the fish factory",
    "Callahan Point","Atlantic Quays","Portland Harbor","Trenton","Harwood","Portland Beach","Portland View",
    "Aspatria","Bedford Point","Belleville Park","Liberty Campus","Rockford","Francis International","Pike Creek","Cochrane Dam"};
constexpr Zone zones[areaCount]={
    {1065.9f,-512.3f,1388.9f,-78.3f},{745.4f,-908.3f,1065.4f,-463.7f},{745.4f,-463.6f,1065.4f,-282.6f},{745.4f,-282.4f,1065.4f,-78.8f},
    {199.8f,-1672.4f,577.8f,-1059.9f},{200.1f,-1059.2f,615.1f,-412.2f},{239.9f,-411.6f,614.3f,-61.6f},{-811.8f,-268.1f,-371.f,92.7f},
    {-867.2f,93.4f,-266.9f,650.f},{944.2f,-1149.8f,1016.1f,-1076.f},
    {751.68f,-1178.22f,1065.68f,-958.7f},{1065.9f,-1251.5f,1501.9f,-1069.9f},{1363.7f,-1069.7f,1815.7f,-613.6f},{1065.9f,-1069.9f,1363.4f,-742.1f},
    {746.f,-78.2f,1389.f,322.7f},{1389.4f,-613.5f,1797.6f,199.6f},{1066.1f,-741.8f,1363.6f,-512.8f},
    {-225.8f,-412.6f,116.2f,160.5f},{-224.4f,-1672.f,199.6f,-1004.5f},{-121.6f,-1003.1f,199.3f,-413.1f},{117.3f,-411.6f,239.3f,-61.6f},
    {117.2f,-61.1f,615.2f,268.9f},{-1633.f,-1344.7f,-468.6f,-268.4f},{-1407.6f,-268.f,-812.3f,92.8f},{-1394.5f,93.4f,-867.5f,704.5f}
};
inline int areaAt(Vec p) {
    int best=0; float near_=1e18f;
    for(int i=0;i<areaCount;++i) {
        const Zone& z=zones[i];
        const float dx=std::max({z.x0-p.x,p.x-z.x1,0.f}),dy=std::max({z.y0-p.y,p.y-z.y1,0.f}),d=dx*dx+dy*dy;
        if(d<near_) { near_=d; best=i; if(d<=0.f) break; }
    }
    return best;
}
constexpr Crew nobody{"Nobody",0,0};
constexpr bool calm(int area) { return area==2 || area>=10; }
inline Crew nativeCrew(int area,bool) {
    switch(area) {
        case 0: return districts[0];                   // Mafia
        case 1: case 9: return districts[1];           // Triads
        case 3: return districts[2];                   // Diablos
        case 4: return districts[3];                   // Yakuza
        case 5: return districts[4];                   // Yardies
        case 6: case 8: return districts[5];           // Cartel
        case 7: return districts[6];                   // Hoods
        default: return nobody;
    }
}
#endif
struct Holdings {
    int owner[areaCount]{};       // ped type of the gang that took it, 0 = as the story has it
    int losses[areaCount]{};      // street wars the owner lost here in a row
    static const Crew* byType(int type) {
        for(const auto& c:districts) if(c.pedType==type) return &c;
        return nullptr;
    }
    Crew crew(int area,bool estate) const {
        const Crew home=nativeCrew(area,estate);
#ifndef WZ_III
        // Tommy's own island stays his. Without his gang nobody holds for him.
        if(area==0 || calm(area)) return home;
        if(owner[area]==13 && !estate) return home;
        if(owner[area]==10 && mob!=Mob::Away) return home;      // a dead man holds nothing
#else
        if(calm(area)) return home;
#endif
        const Crew* c=owner[area]?byType(owner[area]):nullptr;
        return c?*c:home;
    }
    // Returns true when the block has a new owner.
    bool take(int area,int type,bool estate) {
        if(area<0 || area>=areaCount || !byType(type)) return false;
#ifndef WZ_III
        if(area==0) return false;
#endif
        if(calm(area)) return false;
        losses[area]=0;
        if(crew(area,estate).pedType==type) return false;
        owner[area]=nativeCrew(area,estate).pedType==type?0:type;
        return true;
    }
    // Two street wars lost in a row and the block is gone.
    bool settle(int area,int winner,bool estate) {
        if(area<0 || area>=areaCount || calm(area)) return false;
        if(crew(area,estate).pedType==winner) { losses[area]=0; return false; }
#ifndef WZ_III
        if(winner==10 && mob!=Mob::Away) return false;
        // The last Forellis win nothing any more, and finishing them is up to Tommy.
        if(mob==Mob::Beaten && (winner==11 || (area==port && winner!=13 && crew(area,estate).pedType==11))) return false;
#endif
        if(++losses[area]<2) return false;
        return take(area,winner,estate);
    }
};
#ifndef WZ_III
// Sonny is dead and his men have no street left: that was the end of them.
inline bool mobGone(const Holdings& h,bool estate) {
    if(mob!=Mob::Beaten) return false;
    for(int a=0;a<areaCount;++a) if(h.crew(a,estate).pedType==11) return false;
    return true;
}
#endif
// What changed and when, by the game's own clock, which is part of every save.
// Loading a game gives the blocks as they were at that moment: what was won
// after the save has not happened there. Something new after loading an older
// game replaces what came later.
struct Ledger {
    struct Entry { Time at; int area,owner,losses; };
    static constexpr int most=64;
    Entry list[most]{};
    int n=0;
    Holdings at(Time now) const {
        Holdings h{};
        for(int i=0;i<n;++i) if(list[i].at<=now) { h.owner[list[i].area]=list[i].owner; h.losses[list[i].area]=list[i].losses; }
        return h;
    }
    void erase(int k) { for(int i=k+1;i<n;++i) list[i-1]=list[i]; --n; }
    void note(Time now,const Holdings& h) {
        const Holdings was=at(now);
        for(int a=0;a<areaCount;++a) {
            if(was.owner[a]==h.owner[a] && was.losses[a]==h.losses[a]) continue;
            while(n && list[n-1].at>now) --n;
            if(n==most) {                          // forget the oldest step that a later one has replaced
                int k=0;
                for(int i=0;i<n;++i) { bool later=false; for(int j=i+1;j<n;++j) later|=list[j].area==list[i].area; if(later) { k=i; break; } }
                erase(k);
            }
            list[n++]={now,a,h.owner[a],h.losses[a]};
        }
    }
    int write(char* out,int room) const {
        int m=std::snprintf(out,room,"WarZones turf 2\r\n");
        for(int i=0;i<n && m>0 && m<room;++i)
            m+=std::snprintf(out+m,room-m,"%lu %d %d %d\r\n",static_cast<unsigned long>(list[i].at),list[i].area,list[i].owner,list[i].losses);
        return m>0 && m<room?m:0;
    }
    // Files of v0.21 and older (turf 1) have no times and cannot be placed.
    bool read(const char* text) {
        const char head[]="WarZones turf 2";
        n=0;
        if(std::strncmp(text,head,sizeof(head)-1)) return false;
        const char* p=std::strchr(text,'\n');
        while(p && *++p && n<most) {
            unsigned long t=0; int a=-1,o=0,l=0;
            if(std::sscanf(p,"%lu %d %d %d",&t,&a,&o,&l)==4 && a>=0 && a<areaCount && !calm(a) && (!o || Holdings::byType(o)) &&
               (!n || Time(t)>=list[n-1].at)) list[n++]={Time(t),a,o,std::clamp(l,0,1)};
            p=std::strchr(p,'\n');
        }
        return true;
    }
};
// Vice City zone data: cumulative pedestrian shares of nine gangs (from 0x2E) on
// top of the police share (0x40). Gives the share of the street gangs to one of
// them. Security guards, golfers and the ninth slot keep theirs.
inline void handOver(std::uint16_t* z,int to) {
    std::uint16_t* cum=z+0x2E/2;
    const int base=z[0x40/2];
    if(to<0 || to>6 || to==4) return;
    int share[9],before=base,moved=0;
    for(int i=0;i<9;++i) { share[i]=std::max(0,int(cum[i])-before); before=std::max(before,int(cum[i])); }
    for(int i=0;i<7;++i) if(i!=4) { moved+=share[i]; share[i]=0; }
    share[to]=moved;
    before=base;
    for(int i=0;i<9;++i) { before+=share[i]; cum[i]=std::uint16_t(before); }
}
// The same for the cars: gangs from 0x18 on top of the police share (0x2A), as
// the game's own setter (0x4DCDF0) and car picker (0x426B96) use them. A gang
// without a car of its own leaves the street to ordinary traffic.
inline void handOverCars(std::uint16_t* z,int to,bool hasCar) {
    std::uint16_t* cum=z+0x18/2;
    const int base=z[0x2A/2];
    if(to<0 || to>6 || to==4) return;
    int share[9],before=base,moved=0;
    for(int i=0;i<9;++i) { share[i]=std::max(0,int(cum[i])-before); before=std::max(before,int(cum[i])); }
    for(int i=0;i<7;++i) if(i!=4) { moved+=share[i]; share[i]=0; }
    if(hasCar) share[to]=moved;
    before=base;
    for(int i=0;i<9;++i) { before+=share[i]; cum[i]=std::uint16_t(before); }
}
inline Holdings holdings{};
// v0.21: a property that Tommy has bought is his own block, whoever holds the
// district around it. The blocks end at the streets around the building.
#ifndef WZ_III
struct Block { int site; Zone z; };
constexpr Block blocks[]={
    {Malibu,{440,-125,535,60}},{Factory,{-980,-660,-804,-455}},{2,{-1172,-330,-978,-150}},{3,{-120,840,112,1040}},
    {4,{-1105,-985,-900,-740}},{Depot,{-1058,168,-905,318}},{6,{-800,-1610,-570,-1455}},{7,{20,-1500,135,-1395}},
    {8,{496,1238,566,1308}},{9,{270,341,340,411}},{10,{393,571,463,641}},{11,{53,-840,123,-770}},{12,{-21,-1536,20,-1466}},
    {13,{-595,669,-525,739}},{14,{-870,1272,-800,1342}},{Hotel,{165,-1345,262,-1215}}
};
constexpr int blockCount=sizeof(blocks)/sizeof(blocks[0]);
inline unsigned blocksHeld=0;                      // one bit for each entry above, set while the game runs
inline int blockAt(Vec p) {
    for(int i=0;i<blockCount;++i) if(blocksHeld>>i&1u) {
        const Zone& z=blocks[i].z;
        if(p.x>=z.x0 && p.x<=z.x1 && p.y>=z.y0 && p.y<=z.y1) return i;
    }
    return -1;
}
#else
inline int blockAt(Vec) { return -1; }
#endif
inline Crew turf(Vec p,bool estate) {
#ifndef WZ_III
    if(blockAt(p)>=0) return vercetti;
#endif
    return holdings.crew(areaAt(p),estate);
}
// Nobody walks for a gang here. Tommy's men at his business are not touched.
inline void clearGangs(std::uint16_t* z) {
    for(const int at:{0x2E,0x18}) {
        std::uint16_t* cum=z+at/2;
        int before=z[(at==0x2E?0x40:0x2A)/2],sum=before;
        for(int i=0;i<9;++i) {
            const int s=std::max(0,int(cum[i])-before);
            before=std::max(before,int(cum[i]));
            if(i==4 || i>5) sum+=s;
            cum[i]=std::uint16_t(sum);
        }
    }
}
// Now and then a crew from elsewhere passes through. Not on a block that has
// just been fought for: there you see its new owners and nobody else.
inline Crew passerby(Vec p,Random& rng,int chance,bool estate) {
    if(!turf(p,estate).pedType) return turf(p,estate);
    const bool other=rng.roll(100)<chance && !holdings.owner[areaAt(p)] && blockAt(p)<0;
    return other?districts[rng.roll(7)]:turf(p,estate);
}
// Three of the owners' men killed by the player within a minute start the war.
struct KillWatch {
    int base[24]{};
    bool ready=false;
    Time hits[8]{};
    int n=0,area=-1,type=0;
    void clear() { n=0; }
    // Returns how many count right now.
    int feed(Time now,const int* totals,int here,int host) {
        const bool counting=ready && host>0 && host<24;
        const int fresh=counting?std::clamp(totals[host]-base[host],0,8):0;
        for(int i=0;i<24;++i) base[i]=totals[i];
        ready=true;
        if(here!=area || host!=type) { n=0; area=here; type=host; }
        for(int k=0;k<fresh && n<8;++k) hits[n++]=now;
        int kept=0;
        for(int i=0;i<n;++i) if(now-hits[i]<60000u) hits[kept++]=hits[i];
        n=kept;
        return n;
    }
};
// Places the story already ties to one gang. The nearest pavement is used.
struct Landmark { Vec p; Crew crew; };
#ifndef WZ_III
constexpr Landmark landmarks[]={
    {{-1170,-606,11.6f},{"Cubans",7,83}},
    {{-962,147,9.3f},{"Haitians",8,85}},
    {{-597,653,11.1f},{"Bikers",12,93}}
};
#else
constexpr Landmark landmarks[]={
    {{892.8f,-425.8f,13.9f},{"Mafia",7,10}},       // Luigi's club, although the Red Light District has no gang
    {{1219.6f,-321.f,26.4f},{"Mafia",7,10}}        // Momma's restaurant
};
#endif
constexpr int landmarkCount=sizeof(landmarks)/sizeof(landmarks[0]);
// The story's gang holds its place only as long as it holds the block.
inline Crew landmarkCrew(const Landmark& l,bool estate) { return holdings.owner[areaAt(l.p)]?turf(l.p,estate):l.crew; }
inline Crew neighborhood(Vec p,Random& rng,bool property,bool estate=false) {
#ifndef WZ_III
    if(property) return vercetti;
#else
    (void)property;
#endif
    return passerby(p,rng,18,estate);
}
enum Job { Guard, Outing, Social, Traffic, JobCount };
struct Schedule {
    int cursor=0;
    Time next[JobCount]{};
    int attempts[JobCount]{};
    Crew crew[JobCount]{};
    void start(Time now) {
        *this=Schedule{};
        next[Guard]=now; next[Outing]=now+950;
        next[Social]=now+450; next[Traffic]=now+2600;
    }
    int pick(Time now,const bool* enabled) {
        for(int i=0;i<JobCount;i++) {
            int job=(cursor+i)%JobCount;
            if(enabled[job] && due(now,next[job])) {
                cursor=(job+1)%JobCount;
                return job;
            }
        }
        return -1;
    }
    void later(int job,Time now,Time gap) {
        next[job]=now+gap;
        crew[job]={};
        attempts[job]=0;
    }
};
template<class World>
bool offscreenPair(World& w, Vec player, Vec center,Vec axis,float spacing,Vec* spots,bool fixed,bool faded=false) {
    if(!valid(center) || square(center-player)>60*60 ||
        std::fabs(center.z-player.z)>5.f || !w.lane(center+axis*spacing,center-axis*spacing)) return false;
    for(int i=0;i<2;++i) {
        Vec p=center+axis*(i?-spacing:spacing);
        if(square(p-player)<(fixed?25.f:100.f) || !w.stand(p) || !valid(p) ||
            std::fabs(p.z-center.z)>1.45f || (!faded && !w.concealed(p,1.18f))) return false;
        spots[i]=p;
    }
    return std::fabs(spots[0].z-spots[1].z)<(fixed?.70f:.19f) && w.lane(spots[0],spots[1]);
}
template<class World>
bool pathForTwo(World& w,Vec player,Vec forward,int attempt,Vec& start,Vec& end) {
    Vec f=unit(forward);
    float angle=2.399963f*float(attempt%30);
    Vec radial=f*std::cos(angle)+across(f)*std::sin(angle);
    Vec probe=player+radial*(18.f+float(attempt%5)*4.5f);
    if(!w.node(probe,start,1) || !valid(start) || square(start-player)>49*49 ||
        square(start-player)<12*12 || std::fabs(start.z-player.z)>3.8f) return false;
    Vec aim=unit(player-start);
    if(attempt%3) aim=unit(aim+across(aim)*(attempt%2?1.25f:-1.25f));
    if(!w.node(start+aim*17.f,end,1) || !valid(end)) return false;
    float d=square(end-start);
    if(d<7*7 || d>30*30 || std::fabs(end.z-start.z)>2.35f) return false;
    return w.stand(start) && w.stand(end) && w.lane(start,end);
}
} // namespace wz
