#pragma once
#include "Encounter.h"
namespace wz {
enum class Activity { Talk, Cards, Cocktail, Cone, Dispatch, Coffee, Chess, Pizza, Bench, Beer, Smoke, Party, Barrel };
struct Venue {
    const char* name;
    int flag;
    Vec front, out;
    Activity activity=Activity::Talk;
    int area=0;
};
#ifndef WZ_III
constexpr int Malibu=0, Factory=1, Depot=5, Estate=15, Hotel=16, Bar=17, Hall=18;
inline bool estateSite(int site) { return site==Estate || site==Hall; }
constexpr Venue venues[]={
    {"Malibu Club",0,{493.6f,-80.4f,11.4f},{.707107f,-.707107f,0},Activity::Cocktail},
    {"Cherry Popper",3,{-863.4f,-572.0f,11.1f},{1,0,0},Activity::Cone},
    {"Print Works",1,{-1059.6f,-274.5f,11.4f},{0,-1,0},Activity::Coffee},
    {"InterGlobal Films",2,{15.2f,962.6f,10.9f},{0,-1,0},Activity::Cards},
    {"Sunshine Autos",4,{-1007.3f,-869.9f,12.8f},{1,0,0},Activity::Coffee},
    {"Kaufman Cabs",5,{-1011.7f,203.9f,11.2f},{-1,0,0},Activity::Dispatch},
    {"Boatyard",6,{-685.8f,-1495.6f,12.5f},{0,1,0},Activity::Cards},
    {"Pole Position",7,{99.5f,-1468.5f,10.4f},{1,0,0},Activity::Cocktail},
    {"3321 Vice Point",8,{531.4f,1273.7f,17.6f},{0,-1,0}},
    {"Links View",9,{304.5f,376.3f,12.7f},{1,0,0}},
    {"El Swanko Casa",10,{428.4f,605.9f,12.2f},{-1,0,0}},
    {"1102 Washington Street",11,{88.5f,-804.7f,11.2f},{0,-1,0}},
    {"Ocean Heights",12,{14,-1500.7f,12.7f},{0,1,0}},
    {"Skumole Shack",13,{-560.1f,703.6f,20.5f},{1,0,0}},
    {"Hyman Condo",14,{-834.8f,1306.9f,11},{0,-1,0}},
    {"Vercetti Estate",-1,{-378.5f,-551.3f,18.2f},{0,-1,0},Activity::Cards},
    {"Ocean View Hotel",-2,{209.5f,-1288.9f,12.4f},{1,0,0},Activity::Coffee},
    {"Malibu bar",0,{467.35f,-56.60f,10.6f},{.707107f,-.707107f,0},Activity::Cocktail,17},
    {"Vercetti Mansion hall",-1,{-378.5f,-565.1f,19.6f},{0,1,0},Activity::Chess,2}
};
constexpr int venueCount=sizeof(venues)/sizeof(venues[0]);
template<class ReadFlag>
bool propertyOwned(int site,const Settings& cfg,ReadFlag flag,bool hasEstate) {
    if(!cfg.posts || site<0 || site>=venueCount) return false;
    int prop=venues[site].flag;
    if((prop>=8 || site==Hotel) && !cfg.homes) return false;
    if(cfg.posts==2 || site==Hotel) return true;
    if(estateSite(site)) {
        if(hasEstate) return true;
        // In the retail story buying a business requires control of the estate.
        for(int i=0;i<8;i++) if(flag(i)) return true;
        return false;
    }
    return prop>=0 && flag(prop);
}
template<class Owned>
int closestVenue(Vec p,int area,Owned owned) {
    float best=73.f*73.f;
    int result=-1;
    for(int i=0;i<venueCount;i++) {
        auto& v=venues[i];
        if(v.area!=area) continue;
        if(i==Hall) {
            if(p.x> -418 && p.x< -318 && p.y> -612 && p.y< -550 && p.z>7 && p.z<40 && owned(i)) return i;
            continue;
        }
        if(i==Estate && p.x> -422 && p.x< -331 && p.y> -643 && p.y< -495 &&
            p.z>7 && p.z<24 && owned(i)) return i;
        float d=square(p-v.front);
        if(d>=best || std::fabs(p.z-v.front.z)>8.f || !owned(i)) continue;
        best=d; result=i;
    }
    return result;
}
inline Vec guardPoint(int site,int side,int turn) {
    auto& v=venues[site];
    if(site==Hall) {
        Vec anchor=side?Vec{-373.5f,-564.8f,19.65f}:Vec{-383.7f,-565.3f,19.65f};
        return anchor+Vec{(side?1.f:-1.f)*float(turn%4)*.61f,-float((turn/4)%4)*.72f,0};
    }
    if(site==Bar) return (side?Vec{487.6f,-73.6f,10.6f}:Vec{485.9f,-76.6f,10.6f})
        -v.out*(.43f*float(turn%6));
    float sign=side?-1.f:1.f;
    float along=(turn%5)*1.04f+2.65f;
    float out=float((turn/3)%4)*.91f+.38f;
    if(turn%7==6) out=-1.2f;
    return v.front+across(v.out)*(along*sign)+v.out*out;
}
inline Vec meetingPoint(int site,int turn) {
    auto& v=venues[site];
    if(site==Bar) {
        constexpr Vec spots[]={{467.1f,-56.9f,10.5f},{465.1f,-57.4f,10.6f},
            {468.5f,-57.5f,10.5f},{464.9f,-55.95f,10.6f},{469.7f,-55.7f,10.6f},
            {466.5f,-58.3f,10.5f},{470.7f,-57.2f,10.5f},{468.3f,-59.0f,10.5f}};
        return spots[turn%8];
    }
    if(site==Depot && turn%3==0) return {-999.5f,193.f+float(turn%5),11.3f};
    return v.front+across(v.out)*((turn%2?1.f:-1.f)*(6.75f+float(turn%4)*1.20f))
        +v.out*(float(turn%5)*.74f-1.48f);
}
#else
// GTA III: Claude owns no businesses and has no gang. The working crews all
// belong to the gangs of the story.
constexpr Crew vercetti{"nobody",0,0};
constexpr Venue venues[1]={{"",-1,{},{}}};
constexpr int venueCount=0;
inline bool estateSite(int) { return false; }
#endif
} // namespace wz
