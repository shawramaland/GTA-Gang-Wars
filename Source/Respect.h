#pragma once
// v0.28, GTA III. Respect, after GTA 2, but told by the story: the missions that
// are done decide how a gang feels about the player and how far that can move.
// What he does on the street only moves it inside those limits.
#include "District.h"
namespace wz {
#ifdef WZ_III
// One for each gang of the game, and the Hoods in the two halves D-Ice talks about.
enum Side { Mafia, Triads, Diablos, Yakuza, Yardies, Cartel, Jacks, Nines, sideCount };
constexpr const char* sideNames[sideCount]={"Mafia","Triads","Diablos","Yakuza","Yardies","Cartel","Red Jacks","Nines"};
constexpr int ninesSkin=23;
constexpr int sideOf(int type,int skin) {
    return type<7 || type>13?-1:type==13 && skin==ninesSkin?int(Nines):type-7;
}
constexpr Crew sideCrew(int s) { return s==Nines?Crew{"Nines",13,ninesSkin}:Crew{sideNames[s],7+s,10+2*s}; }
enum class Feel { Hated, Disliked, Neutral, Liked, Respected };
constexpr Feel feelAt(int v) {
    return v<=-60?Feel::Hated:v<=-20?Feel::Disliked:v<25?Feel::Neutral:v<60?Feel::Liked:Feel::Respected;
}
// Where main.scm keeps "this mission has been passed": the offset of the global,
// and what that mission means to whom. Only read, never written.
struct Step { std::uint16_t flag; signed char side,change; };
constexpr Step story[]={
    // Luigi, Joey, Toni and Salvatore: working your way up in the Leone family.
    {992,Mafia,6},{996,Mafia,5},{1000,Mafia,5},{1004,Mafia,6},{1008,Mafia,5},
    {1016,Mafia,5},{1020,Mafia,5},{1024,Mafia,5},{1028,Mafia,5},{1032,Mafia,5},{1036,Mafia,5},
    {1044,Mafia,5},{1048,Mafia,5},{1052,Mafia,5},{1056,Mafia,5},{1060,Mafia,5},
    {1068,Mafia,4},{1072,Mafia,4},{1076,Mafia,4},{1080,Mafia,4},
    {1004,Diablos,-20},                             // Pump-Action Pimp
    {1020,Triads,-20},{1044,Triads,-15},{1048,Triads,-60}, // Chunky Lee Chong, the laundry, The Pick-Up
    {1120,Triads,-60},{1056,Triads,-60},{1060,Triads,-60}, // Trial By Fire, Triads and Tribulations, Blow Fish
    {1112,Diablos,14},{1116,Diablos,14},{1120,Diablos,16},{1124,Diablos,32},   // El Burro. His last job clears the mark of his first
    {1264,Yakuza,30},{1268,Yakuza,6},{1272,Yakuza,6},{1276,Yakuza,6},{1280,Yakuza,6}, // Asuka, from Sayonara Salvatore
    {1316,Yakuza,7},{1320,Yakuza,7},{1324,Yakuza,7},{1328,Yakuza,7},{1332,Yakuza,7},  // Kenji
    {1416,Yakuza,5},{1420,Yakuza,5},{1424,Yakuza,5},
    {1356,Yardies,25},{1360,Yardies,25},{1364,Yardies,20},                      // King Courtney
    {1436,Jacks,20},{1440,Jacks,15},{1444,Jacks,15},{1448,Jacks,15},{1452,Jacks,25},  // D-Ice
    {1436,Nines,-35},{1440,Nines,-20},{1444,Nines,-15}
};
constexpr std::uint16_t lastRequests=1084,sayonara=1264,uziRider=1360,kingdomCome=1368,rumble=1452,pickUp=1048,trialByFire=1120;
struct Standing { int base=0,lo=-100,hi=20; bool foe=false; };
// `passed` answers for a flag, `hunted` for the game's own order to that gang to
// attack the player on sight. That order is always the last word.
template<class Passed,class Hunted>
Standing standing(int side,Passed&& passed,Hunted&& hunted) {
    Standing s{};
    bool known=false;
    for(const auto& t:story) if(t.side==side && passed(t.flag)) { s.base+=t.change; known|=t.change>0; }
    s.base=std::clamp(s.base,-100,90);
    s.foe=side==Cartel || hunted(side) || (side==Mafia && passed(sayonara)) || (side==Triads && (passed(pickUp) || passed(trialByFire))) ||
        (side==Diablos && passed(uziRider)) || (side==Yardies && passed(kingdomCome));
    if(s.foe) return {-100,-100,-100,true};
    // Salvatore wants him dead, but his men do not know yet.
    if(side==Mafia && passed(lastRequests)) return {-35,-100,-25,false};
    // Nobody makes friends ahead of the story, and the Nines know who D-Ice's man is.
    s.hi=std::min(100,s.base+(known?35:20));
    if(side==Nines && passed(1436)) s.hi=-21;
    // A boss who still needs him holds his men back.
    if(s.base>=25) s.lo=-45;
    return s;
}
// Who is who in Liberty City. 2 at war, 1 rivals, -1 they do business together.
constexpr int bond(int a,int b) {
    if(a>b) { const int t=a; a=b; b=t; }
    if(a==Mafia) return b==Triads || b==Cartel?2:b==Diablos?1:0;
    if(a==Triads) return b==Diablos?1:b==Cartel?-1:0;
    if(a==Diablos) return b==Yardies?2:0;
    if(a==Yakuza) return b==Cartel?2:b==Yardies?1:0;
    if(a==Yardies) return b==Cartel?-1:0;
    if(a==Cartel) return b==Jacks?1:b==Nines?-1:0;
    return a==Jacks && b==Nines?2:0;
}
struct Deeds {
    float street[sideCount]{};                      // his own doing, on top of the story
    // One of theirs killed, or one of their vehicles burnt.
    void wrong(int victim,float weight) {
        for(int s=0;s<sideCount;++s) {
            const int b=s==victim?0:bond(s,victim);
            street[s]+=s==victim?-weight:b==2?weight*.42f:b==1?weight*.25f:b<0?-weight*.25f:0.f;
        }
    }
    void settle(const Standing* now) {
        for(int s=0;s<sideCount;++s)
            street[s]=now[s].foe?0.f:std::clamp(street[s],float(now[s].lo-now[s].base),float(now[s].hi-now[s].base));
    }
    // People forget, slowly: one point in a minute and a half.
    void fade(float seconds) {
        for(float& v:street) { const float d=seconds/90.f; v=v>0?std::max(0.f,v-d):std::min(0.f,v+d); }
    }
    int value(int s,const Standing& n) const { return n.foe?-100:std::clamp(int(std::lround(float(n.base)+street[s])),n.lo,n.hi); }
};
// His deeds by the clock of the game, like the blocks: loading a save brings
// back what the gangs knew at that moment.
struct Memory {
    struct Entry { Time at; short v[sideCount]; };
    static constexpr int most=96;
    Entry list[most]{};
    int n=0;
    Deeds at(Time now) const {
        Deeds d{};
        int k=-1;
        for(int i=0;i<n;++i) if(list[i].at<=now) k=i;
        if(k<0) return d;
        for(int s=0;s<sideCount;++s) d.street[s]=list[k].v[s];
        d.fade(float(now-list[k].at)*.001f);
        return d;
    }
    void note(Time now,const Deeds& d) {
        while(n && list[n-1].at>now) --n;
        if(n>1 && now-list[n-1].at<15000u && now-list[n-2].at<15000u) --n;
        if(n==most) { int k=0; for(int i=0;i<n;++i) if(i>=most/2 || i%2) list[k++]=list[i]; n=k; }
        Entry e{now,{}};
        for(int s=0;s<sideCount;++s) e.v[s]=short(std::lround(d.street[s]));
        list[n++]=e;
    }
    int write(char* out,int room) const {
        int m=std::snprintf(out,room,"WarZones respect 1\r\n");
        for(int i=0;i<n && m>0 && m<room;++i) {
            m+=std::snprintf(out+m,room-m,"%lu",static_cast<unsigned long>(list[i].at));
            for(int s=0;s<sideCount && m<room;++s) m+=std::snprintf(out+m,room-m," %d",int(list[i].v[s]));
            if(m<room) m+=std::snprintf(out+m,room-m,"\r\n");
        }
        return m>0 && m<room?m:0;
    }
    bool read(const char* text) {
        const char head[]="WarZones respect 1";
        n=0;
        if(std::strncmp(text,head,sizeof(head)-1)) return false;
        const char* p=std::strchr(text,'\n');
        while(p && *++p && n<most) {
            unsigned long t=0; int v[sideCount]{};
            if(std::sscanf(p,"%lu %d %d %d %d %d %d %d %d",&t,v,v+1,v+2,v+3,v+4,v+5,v+6,v+7)==1+sideCount && (!n || Time(t)>=list[n-1].at)) {
                list[n].at=Time(t);
                for(int s=0;s<sideCount;++s) list[n].v[s]=short(std::clamp(v[s],-200,200));
                ++n;
            }
            p=std::strchr(p,'\n');
        }
        return true;
    }
};
// The gangs whose streets are close, nearest first. At most three.
inline int around(Vec p,const Holdings& h,bool ninesGone,int* out,float reach=170.f) {
    float d[sideCount]; for(float& x:d) x=1e9f;
    for(int i=0;i<areaCount;++i) {
        const int t=h.crew(i,false).pedType;
        if(!t) continue;
        const Zone& z=zones[i];
        const float dx=std::max({z.x0-p.x,p.x-z.x1,0.f}),dy=std::max({z.y0-p.y,p.y-z.y1,0.f}),q=std::sqrt(dx*dx+dy*dy);
        const int s=t-7;
        d[s]=std::min(d[s],q);
        if(s==Jacks && !ninesGone) d[Nines]=std::min(d[Nines],q+.5f);
    }
    int n=0;
    while(n<3) {
        int k=0; for(int s=1;s<sideCount;++s) if(d[s]<d[k]) k=s;
        if(d[k]>reach) break;
        out[n++]=k; d[k]=1e9f;
    }
    return n;
}
#else
enum class Feel { Hated, Disliked, Neutral, Liked, Respected };
#endif
} // namespace wz
