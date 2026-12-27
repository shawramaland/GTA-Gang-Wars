#pragma once
#include "Properties.h"
#include "CardTable.h"
namespace wz {
inline bool snack(Activity a) {
    return a==Activity::Cone || a==Activity::Cocktail || a==Activity::Dispatch || a==Activity::Coffee || a==Activity::Pizza || a==Activity::Beer || a==Activity::Smoke;
}
inline Vec cross3(Vec a,Vec b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline float dot3(Vec a,Vec b) { return dot(a,b)+a.z*b.z; }
inline Vec normal3(Vec p) { return p*(1.f/std::sqrt(std::max(square(p),.000001f))); }
inline float ease(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }
struct Rotation {
    Vec v{};
    float divisor=1;
    bool map(Vec a,Vec b) {
        a=normal3(a); b=normal3(b);
        v=cross3(a,b);
        divisor=1.f+dot3(a,b);
        return divisor>.002f;
    }
    // A turn on the spot. Never a full half turn, that has no short way round.
    static Rotation yaw(float angle) {
        angle=std::clamp(angle,-3.05f,3.05f);
        Rotation r; r.v={0,0,std::sin(angle)}; r.divisor=1.f+std::cos(angle);
        return r;
    }
    Vec operator()(Vec a) const {
        Vec p=cross3(v,a);
        return a+p+cross3(v,p)*(1.f/divisor);
    }
};
// A hand as the game's own skeleton has it: x from the wrist to the knuckles,
// y out of the palm, z along the thumb side of a right hand (a left hand has
// its thumb at -z). The closed fist reaches from the wrist to about x=.125.
struct Palm {
    Vec pos{},x{1,0,0},y{0,1,0},z{0,0,1};
    Vec at(Vec p) const { return pos+x*p.x+y*p.y+z*p.z; }
    // Both directions only have to be roughly at right angles.
    static Palm facing(Vec along,Vec palm) {
        Palm h;
        h.x=normal3(along);
        h.y=normal3(palm-h.x*dot3(palm,h.x));
        h.z=cross3(h.x,h.y);
        return h;
    }
    static Palm mix(const Palm& a,const Palm& b,float t) { return facing(a.x*(1-t)+b.x*t,a.y*(1-t)+b.y*t); }
};
// Props are drawn without lights, so the light of the hour goes into their
// colours. `sky` and `sun` are the game's own ambient and direct light, 0 to 1.
// Fire and embers keep glowing.
struct Daylight {
    float r=1,g=1,b=1;
    static Daylight of(Vec sky,Vec sun) {
        const Vec all=sky+sun*.6f;
        Daylight d{};
        if(!valid(all) || all.x<.05f || all.y<.05f || all.z<.05f || all.x>4.f || all.y>4.f || all.z>4.f) return d;
        d.r=std::min(1.f,all.x/.93f); d.g=std::min(1.f,all.y/.93f); d.b=std::min(1.f,all.z/.93f);
        return d;
    }
    static constexpr bool glows(unsigned rgb) {
        return rgb==0xffd45a || rgb==0xff9a2c || rgb==0xf2601c || rgb==0xb8431a || rgb==0xffa23c || rgb==0xc8501c;
    }
    unsigned on(unsigned argb) const {
        if(glows(argb&0xffffffu)) return argb;
        const auto part=[](unsigned v,float k) { return unsigned(float(v&255u)*k+.5f); };
        return (argb&0xff000000u)|part(argb>>16,r)<<16|part(argb>>8,g)<<8|part(argb,b);
    }
};
// Hands and faces differ between the gangs. Measured on the models the game
// loads; gta3.img lists chef, PGa and PGb twice and the first entry is used.
struct Build {
    float lipUp=0,lipOut=.123f;   // lips from the head bone
    float fist=.060f;             // from the back of the hand to the curled fingers
    float knuckle=.088f;          // wrist to finger bone
    float belly=.235f;            // from the spine bone to the front of the shirt
    static constexpr Build of(int model) {
#ifdef WZ_III
        // gang01 to gang14 of the skinned models, lips read off the face profile.
        switch(model) {
            case 10: return {.011f,.123f,.085f,.092f,.231f};             // Mafia
            case 11: return {.011f,.120f,.055f,.088f,.229f};
            case 12: case 13: return {.023f,.109f,.060f,.088f,.180f};    // Triads
            case 14: case 15: return {.020f,.117f,.070f,.088f,.216f};    // Diablos
            case 16: return {.023f,.109f,.060f,.088f,.185f};             // Yakuza
            case 17: return {.025f,.118f,.060f,.088f,.199f};
            case 18: case 19: return {.018f,.125f,.070f,.088f,.195f};    // Yardies
            case 20: return {.020f,.127f,.048f,.085f,.195f};             // Cartel
            case 21: return {.020f,.127f,.054f,.083f,.195f};
            case 22: return {.025f,.117f,.095f,.090f,.214f};             // Red Jacks
            case 23: return {.021f,.122f,.095f,.090f,.214f};             // Nines
            default: return {.015f,.120f,.062f,.088f,.215f};
        }
#else
        switch(model) {
            case 95: case 96: return {.018f,.118f,.050f,.087f,.233f};   // Vercetti
            case 91: case 92: return {-.003f,.115f,.056f,.097f,.218f};  // security
            case 93: return {-.001f,.125f,.104f,.101f,.341f};           // bikers
            case 94: return {-.004f,.116f,.094f,.088f,.255f};
            case 89: case 90: return {0,.125f,.060f,.088f,.265f};  // Diaz
            default: return {0,.125f,.060f,.088f,.225f};
        }
#endif
    }
    // A place in the hand, written down for a fist .09 deep.
    constexpr Vec fit(Vec p) const { return {p.x*knuckle/.097f,p.y*(.40f+.60f*fist/.09f),p.z}; }
    constexpr Vec pen() const { return {knuckle+.012f,fist-.006f,.034f}; }
};
// How far a rested hand has come up, what the ember does, when he breathes out.
struct Beat { float lift=0,tip=0,glow=0,breath=-1; };
inline Beat beatOf(Activity kind,int member,Time age) {
    Beat b;
    if(kind==Activity::Smoke) {
        // Up, a proper drag, down, and the smoke comes out on the way down.
        const Time period=member?9100u:7700u;
        const float t=float((age+(member?4300u:0u))%period);
        b.lift=ease((t-450)/800)*ease((3250-t)/850);
        b.glow=ease((t-1300)/350)*ease((2550-t)/250);
        if(t>2750 && t<5150) b.breath=(t-2750)*.001f;
        // Two taps to drop the ash.
        if(t>6100 && t<6620) b.tip=std::fabs(std::sin((t-6100)*.01208f));
        return b;
    }
    const Time period=member?9850u:8050u;
    const float t=float((age+(member?4200u:0u))%period);
    b.lift=ease((t-600)/900)*ease((3700-t)/900);
    b.tip=ease((t-1400)/450)*ease((2900-t)/400);
    return b;
}
struct Serving {
    Activity kind=Activity::Talk;
    Vec palm{},axis{},right{},facing{};
    int person=0;
    float lift=0,reach=0;
    Vec target{};
    // v0.15: the prop sits in the hand, and the hand goes where the prop has to
    // be: the filter or the rim to his lips.
    Beat beat{};
    Palm hand{};
    Vec mouth{};
    Build build{};
    static constexpr float open(Activity k) {
        return k==Activity::Smoke?1.02f:k==Activity::Beer?.20f:k==Activity::Pizza?.45f:.42f;
    }
    // Middle of the fist for a glass, between index and middle finger for a cigarette.
    Vec hold(Activity k) const { return build.fit(raw(k)); }
    static Vec raw(Activity k) {
        switch(k) {
            case Activity::Beer: return {.080f,.048f,-.005f};
            case Activity::Cone: return {.084f,.052f,.012f};
            case Activity::Pizza: return {.128f,.066f,.030f};
            case Activity::Dispatch: return {.135f,.050f,.02f};
            default: return {.092f,.060f,.0f};
        }
    }
    static constexpr float filter=.030f,ember=.052f;
    // Where the cigarette goes through the fingers, and which way it points.
    void between(const Palm& h,Vec& through,Vec& out) const {
        const float a=open(Activity::Smoke),c=std::cos(a),s=std::sin(a);
        out=h.x*c-h.y*s;
        const Vec along=h.x*s+h.y*c;
        through=h.at({build.knuckle,0,.016f})+along*(build.fist*.80f)+out*.013f;
    }
    // The hand and the wrist he needs right now.
    void plan(Activity activity,int member,Time age,Vec forward,Vec lips,Vec shoulder,Palm& out) {
        kind=activity; person=member; mouth=lips;
        facing=unit(forward); right=across(facing);
        beat=beatOf(kind,member,age); lift=beat.lift;
        const Vec up{0,0,1};
        const bool board=kind==Activity::Dispatch && !member;
        Palm low,high;
        Vec lowAt=shoulder+facing*.25f-up*.30f-right*.02f,want{};
        if(kind==Activity::Smoke) {
            // Palm to the face, fingers up and across. Lowered: back of the hand up.
            const float a=open(kind),c=std::cos(a),s=std::sin(a);
            const auto grip=[&](Vec stick,Vec fingers) {
                stick=normal3(stick); fingers=normal3(fingers-stick*dot3(fingers,stick));
                return Palm::facing(fingers*s+stick*c,fingers*c-stick*s);
            };
            high=grip(facing*.93f+right*.26f-up*.20f,up*.62f-right*.78f);
            low=grip(right*.62f+up*.62f+facing*.35f,facing*.80f-up*.50f-right*.25f);
            lowAt=shoulder+facing*.21f-up*(.385f+.018f*beat.tip)+right*.05f;
            out=Palm::mix(low,high,ease(lift));
            Vec through{},dir{};
            out.pos={}; between(out,through,dir);
            want=lips-(through-dir*(filter-.006f));
        } else {
            float lean=.05f;
            Vec q=hold(kind);
            Vec rim{};
            switch(kind) {
                case Activity::Beer: lean=.06f+.50f*lift+.62f*beat.tip; rim={0,0,.134f}; break;
                case Activity::Cocktail: lean=.05f+.16f*lift; break;   // through the straw
                case Activity::Cone: lean=.05f+.42f*lift; rim={0,-.030f,.100f}; break;
                case Activity::Pizza: rim={0,-.150f,.0f}; break;
                case Activity::Dispatch: if(board) break; [[fallthrough]];
                default: lean=.05f+.16f*lift+.50f*beat.tip; rim={0,-.043f,.078f}; break;
            }
            const Vec top=up*std::cos(lean)-facing*std::sin(lean);
            if(kind==Activity::Pizza || board) {
                // Fingers across, palm towards him, thumb on top.
                const Vec palmTo=board?up*.55f-facing*.83f:facing*-.96f-right*.10f;
                high=Palm::facing(right*-.95f+facing*.25f,palmTo);
                low=high;
                if(board) { lowAt=shoulder+facing*.27f-up*.22f+right*.03f; }
                else lowAt=shoulder+facing*.33f-up*.20f+right*.03f;
            } else {
                // Fist round the glass: knuckles forward and across, thumb side up.
                const Vec knuckles=facing*.80f-right*.60f;
                const Vec along=normal3(knuckles-top*dot3(knuckles,top));
                high=Palm::facing(along,cross3(top,along));
                low=high;
            }
            out=high; out.pos={};
            const Vec back=normal3(facing-top*dot3(facing,top));
            want=lips-(out.at(q)+back*rim.y+top*rim.z);
            if(kind==Activity::Pizza) want=lips-(out.at(q)+out.y*.140f+out.z*.058f);
            if(kind==Activity::Cocktail) want=lips-(out.at(q)+out.x*.018f-out.y*.013f+out.z*.130f);
            if(board) want=lowAt+up*.05f+facing*.02f;
        }
        out.pos=lowAt+(want-lowAt)*lift;
    }
    // After the arm is solved: the prop follows the hand he really has.
    void settle(const Palm& h) {
        hand=h;
        palm=h.at(hold(kind)); axis=h.z; right=h.x;
        if(kind==Activity::Pizza || (kind==Activity::Dispatch && !person)) right=h.x*-1.f;
    }
    // Cards and chess: the hand goes to the table, nothing is held.
    // The elbow follows an outward arc. Clamp reach to the two measured bone
    // lengths so the hand never pulls either joint out of its socket.
    bool play(Activity activity,int member,Vec forward,Vec head,Vec shoulder,
              Vec elbow,Vec wrist,Vec& bent,Vec& grip) {
        kind=activity;
        person=member;
        facing=unit(forward); right=across(facing);
        float a=std::sqrt(square(elbow-shoulder)),b=std::sqrt(square(wrist-elbow));
        if(!(a>.12f && a<.47f && b>.12f && b<.47f) || square(head-shoulder)>.5f) return false;
        Vec delta=wrist+(target-wrist)*reach-shoulder;
        Vec reach=normal3(delta);
        float length=std::clamp(std::sqrt(square(delta)),std::fabs(a-b)+.018f,a+b-.012f);
        Vec away=right*.60f-Vec{0,0,1};
        Vec prior=elbow-shoulder;
        Vec prev=prior-reach*dot3(prior,reach);
        if(square(prev)>.00001f)
            away=normal3(prev)*(1-this->reach)+away*this->reach;
        Vec pole=normal3(away-reach*dot3(away,reach));
        if(square(pole)<.95f) return false;
        float x=(a*a-b*b+length*length)/(2.f*length);
        bent=shoulder+reach*x+pole*std::sqrt(std::max(0.f,a*a-x*x));
        grip=shoulder+reach*length;
        palm=grip+facing*.053f-right*.036f+Vec{0,0,.014f};
        return valid(palm) && valid(bent);
    }
    // Drifting smoke. Drawn after everything solid.
    void haze(CardTable& mesh,Time now) const {
        if(kind!=Activity::Smoke) return;
        Vec through{},out{};
        between(hand,through,out);
        const Vec tip=through+out*ember;
        const float t=float(now%600000u)*.001f+float(person)*.4f;
        for(int k=0;k<14;k++) {
            const float a=std::fmod(t*.45f+float(k)/14.f,1.f),h=.30f*a;
            // One thread that waves more the higher it gets.
            const Vec sway=right*(.030f*a*std::sin(t*2.1f-17.f*h))+facing*(.020f*a*std::cos(t*1.6f-14.f*h));
            mesh.puff(tip+Vec{0,0,.003f+h}+sway,.009f+.020f*a,0xd2d5d9,.34f*(1.f-a)*ease(a*12.f)*(1.f+.5f*beat.glow));
        }
        if(beat.breath<0) return;
        for(int k=0;k<9;k++) {
            const float a=beat.breath-.105f*float(k);
            if(a<=0 || a>1.45f) continue;
            const float s=a/1.45f,run=.42f*(1.f-(1.f-s)*(1.f-s));
            const Vec q=mouth+facing*(.03f+run)+Vec{0,0,-.03f*s+.11f*s*s}+across(facing)*(.05f*s*std::sin(2.1f*float(k)+float(person)));
            mesh.puff(q,.022f+.100f*s,0xd9dbde,.36f*(1.f-s)*(1.f-s)*ease(a*8.f));
        }
    }
    // Geometry is generated directly in world space. No model slots or world
    // collision objects are needed for a cup, scoop or dispatch board.
    void append(CardTable& mesh) const {
        Vec depth=normal3(cross3(axis,right));
        auto local=[&](float x,float y,float z){return palm+right*x+depth*y+axis*z;};
        auto ring=[&](float low,float high,float r,float s,unsigned color,float x=0,float y=0) {
            Vec bottom=local(x+r,y,low),top=local(x+s,y,high);
            for(int i=1;i<=10;i++) {
                float angle=i*.62831853f,co=std::cos(angle),si=std::sin(angle);
                Vec q=local(x+r*co,y+r*si,low),p=local(x+s*co,y+s*si,high);
                unsigned shade=(i>=6 && i<9)?((color&0xfefefe)>>1):color;
                mesh.quad(bottom,q,p,top,shade);
                bottom=q; top=p;
            }
        };
        if(kind==Activity::Pizza) {
            // Crust in the palm, point facing the mouth.
            auto slice=[&](float x,float y,float z){ return local(x,y,z-.21f*y*lift); };
            mesh.quad(slice(-.070f,.012f,.026f),slice(.07f,.012f,.026f),
                slice(.006f,-.165f,.03f),slice(-.006f,-.165f,.03f),0xffc959);
            mesh.quad(slice(-.071f,.016f,.011f),slice(.071f,.016f,.011f),
                slice(.071f,.016f,.046f),slice(-.071f,.016f,.046f),0xae5027);
            mesh.quad(slice(-.071f,.016f,.046f),slice(.071f,.016f,.046f),
                slice(.068f,-.014f,.027f),slice(-.068f,-.014f,.027f),0xd98232);
            for(int k=0;k<3;k++) {
                float x=(k-1)*.027f,y=k==1?-.086f:-.035f;
                mesh.quad(slice(x-.015f,y,.033f),slice(x,y-.016f,.033f),
                          slice(x+.015f,y,.033f),slice(x,y+.016f,.033f),0xb52b1c);
            }
        } else if(kind==Activity::Dispatch && !person) {
            Vec origin=palm-right*.075f;
            Vec back=normal3(axis*.97f+depth*.18f);
            auto sheet=[&](float l,float r,float b,float t,float z,unsigned ink) {
                Vec p=origin+axis*z;
                mesh.quad(p+right*l+back*b,p+right*r+back*b,p+right*r+back*t,p+right*l+back*t,ink);
            };
            sheet(-.10f,.10f,-.065f,.195f,0,0x99552e);
            sheet(-.088f,.088f,-.05f,.181f,.004f,0xf1e5c9);
            sheet(-.04f,.04f,.16f,.20f,.008f,0x46525c);
            for(int i=0;i<6;i++) sheet(-.07f,i%2?.045f:.073f,.13f-i*.029f,.136f-i*.029f,.008f,0x505363);
        } else if(kind==Activity::Cone) {
            ring(-.071f,.056f,.003f,.046f,0xd78d46);
            for(int i=0;i<4;i++) ring(.002f+i*.016f,.006f+i*.016f,.030f+.005f*i,.031f+.005f*i,0xffce82);
            unsigned flavor=person?0xfc9ea6:0xffedbb;
            ring(.051f,.083f,.044f,.052f,flavor);
            ring(.083f,.111f,.052f,.039f,flavor);
            ring(.111f,.127f,.039f,0,flavor);
        } else if(kind==Activity::Cocktail) {
            ring(-.055f,-.045f,0,.034f,0xd4e9ef);
            ring(-.045f,.068f,.034f,.044f,person?0xeb8538:0xc33d61);
            ring(.068f,.076f,.044f,.045f,0xe7f5ed);
            ring(.075f,.075f,.044f,0,0xffbb66);
            ring(.07f,.135f,.004f,.004f,0xf6e8d0,.018f,-.013f);
            ring(.055f,.082f,.018f,.016f,0x97bb39,-.038f,.005f);
        } else if(kind==Activity::Beer) {
            const unsigned glass=person?0x2f6b3a:0x70401d;
            ring(-.085f,.040f,.030f,.031f,glass);
            ring(-.052f,.012f,.0325f,.0325f,person?0xe9e2c4:0xc9372c);
            ring(.040f,.078f,.031f,.012f,glass);
            ring(.078f,.128f,.012f,.012f,glass);
            ring(.128f,.134f,.014f,0,0xd9c27a);
        } else if(kind==Activity::Smoke) {
            // Between index and middle finger: filter on the palm side.
            Vec through{},out{};
            between(hand,through,out);
            const Vec u=hand.z,w=normal3(cross3(out,u));
            const auto stick=[&](float a,float b,float r,unsigned color) {
                Vec last=u*r;
                for(int k=1;k<=6;k++) {
                    const float q=k*1.0471976f;
                    const Vec next=u*(r*std::cos(q))+w*(r*std::sin(q));
                    mesh.quad(through+out*a+last,through+out*a+next,through+out*b+next,through+out*b+last,k&1?color:color-((color>>3)&0x1f1f1f));
                    last=next;
                }
            };
            stick(-filter,-.006f,.0052f,0xc98a4b);
            stick(-.006f,ember-.008f,.0050f,0xf4f1e8);
            stick(ember-.008f,ember,.0050f,0x8f8b86);
            stick(ember-.003f,ember+.001f,.0052f,beat.glow>.35f?0xffa23c:0xc8501c);
        } else {
            ring(-.057f,.063f,.032f,.044f,0xebd6af);
            ring(-.018f,.022f,.037f,.041f,0xae4935);
            ring(.063f,.079f,.047f,.045f,0xf1ebdd);
            ring(.079f,.08f,.045f,0,0xe2dbc6);
        }
    }
};
} // namespace wz
