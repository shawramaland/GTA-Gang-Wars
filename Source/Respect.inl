// v0.28, GTA III; v0.32, Vice City. The live side of Respect.h: reads the story and the kills out
// of the game, tells the gangs' men how to take the player, and draws the meters.
// Nothing here writes to the game's scripts, threats, statistics or saves.
#ifdef WZ_III
constexpr Word gangOrders=0x941594,killTotals=0x880DBC,rampageOn=0x95CCB4;
#else
constexpr Word gangOrders=0xA0DA64,killTotals=0x94DB64,rampageOn=0xA10A72;
#endif
#ifndef WZ_III
// To the game the Forellis are the same kind of people as every security guard.
// So they are counted by their two outfits, from its counter of dead by model.
struct MobTally {
    int total=0,slot[2]={-1,-1};
    std::uint16_t seen[2]{};
    void look() {
        for(int i=0;i<2;++i) {
            const int s=sceneLoads.cached[i];
            if(Native::identity(s)!=i) { slot[i]=-1; continue; }
            const std::uint16_t n=read<std::uint16_t>(0x7D8E30+2*s);
            if(slot[i]==s && n>seen[i]) total+=n-seen[i];
            slot[i]=s; seen[i]=n;
        }
    }
} mobTally;
#endif
struct Respect {
    Deeds deeds{};
    Memory memory{};
    Standing now[sideCount]{};
    int value[sideCount]{};
    Feel told[sideCount]{};
    bool loud[sideCount]{};
    int kills[24]{};
    std::uint16_t skins[2]{};
    bool ready=false,counting=false,readable=true,dirty=false,ninesGone=false,allowed=false;
    Time next=0,faded=0,wrote=0,quiet=0;
    // The men they send when he has made himself hated.
    int hitSide=-1,insult=-1;
    Time hitAt=0,hitRest=0;
    Random rng{};
    Crew sent{};
    // For the meters.
    int shown[3]{},shownCount=0;
    Time moved[sideCount]{},popped=0; float from[sideCount]{};
    unsigned lastSet=0;

    static bool passed(std::uint16_t flag) { return read<int>(road.space+flag)==1; }
    // The game's own standing order: bit 0 of what a gang attacks is the player.
    static bool hunted(int side) {
#ifdef WZ_III
        const int number=side==Nines?13:7+side;
        if(side==Nines) return false;
#else
        if(side==Forellis) return false;                // that order is about security guards
        const int number=sideType(side);
#endif
        const Word type=read<Word>(gangOrders+4*number);
        return canRead(type+0x18,4) && (read<unsigned>(type+0x18)&1u);
    }
    void load() {
        if(!manager.cfg.keepTurf || !*respectFile) return;
        HANDLE f=CreateFileW(respectFile,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE) return;
        static char text[8192]{};
        DWORD got=0;
        const bool ok=ReadFile(f,text,sizeof(text)-1,&got,nullptr)!=0;
        CloseHandle(f);
        if(ok && got<sizeof(text)) { text[got]=0; memory.read(text); }
    }
    void save() {
        dirty=false; wrote=clockMs;
        memory.note(clockMs,deeds);
        if(!manager.cfg.keepTurf || !*respectFile) return;
        static char text[8192];
        const int n=memory.write(text,sizeof(text));
        if(!n) return;
        HANDLE f=CreateFileW(respectFile,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE) return;
        DWORD out=0;
        WriteFile(f,text,n,&out,nullptr);
        CloseHandle(f);
    }
    // A game was loaded or started.
    void begin() {
        deeds=memory.at(clockMs);
        ready=counting=dirty=allowed=false;
        next=0; faded=wrote=quiet=clockMs; hitSide=insult=-1; hitAt=hitRest=0; shownCount=0;
        for(Time& t:moved) t=0;
        popped=0; lastSet=0;
        for(bool& b:loud) b=false;
        rng.state=manager.rng.state*2246822519u|1u;
    }
    Feel feel(int side) const {
        return side<0 || !ready || !manager.cfg.respect || !manager.cfg.enabled?Feel::Neutral:feelAt(value[side]);
    }
    void wrong(int side,float weight) {
        if(side<0) return;
        deeds.wrong(side,weight);
        for(int s=0;s<sideCount;++s) if(s==side || bond(s,side)) {
            if(now[s].foe) continue;
            loud[s]=true;
        }
        dirty=true;
    }
    void readStory() {
        bool good=true;
        for(const auto& t:story) { const int v=read<int>(road.space+t.flag); good&=v==0 || v==1; }
        if(!good && readable) record("Respect - this main.scm keeps its story somewhere else, only the game's own orders are used");
        readable=good;
#ifdef WZ_III
        ninesGone=readable && passed(rumble);
#endif
        for(int s=0;s<sideCount;++s)
            now[s]=standing(s,[&](std::uint16_t f) { return readable && passed(f); },[](int side) { return hunted(side); });
    }
    static const wchar_t* words(Feel f,Feel before) {
        switch(f) {
            case Feel::Hated: return L": they want you dead";
            case Feel::Disliked: return before==Feel::Hated?L": they let it go, but stay out of their way":L": they don't want you around";
            case Feel::Neutral: return before<Feel::Neutral?L": it's forgotten":L": you're nobody special to them";
            case Feel::Liked: return before==Feel::Respected?L": they still like you, but watch it":L": they like you. You can walk their streets";
            default: return L": you're one of theirs. They will fight next to you";
        }
    }
    void tell() {
        if(!allowed || (quiet && !due(clockMs,quiet))) return;
        for(int s=0;s<sideCount;++s) {
            const Feel f=feelAt(value[s]);
            if(f==told[s]) { loud[s]=false; continue; }
            if(!loud[s] && !(f>told[s] && told[s]==Feel::Hated)) { told[s]=f; continue; }
            wchar_t text[96]{}; int n=0;
            for(const char* c=sideNames[s];*c;) text[n++]=wchar_t(static_cast<unsigned char>(*c++));
            for(const wchar_t* c=words(f,told[s]);*c && n<94;) text[n++]=*c++;
            notice(text);
            char line[120];
            std::snprintf(line,sizeof(line),"Respect - %s now %d (story %d%s)",sideNames[s],value[s],now[s].base,now[s].foe?", enemies":"");
            record(line);
            told[s]=f; loud[s]=false; quiet=clockMs+7000;
            return;
        }
    }
    void report() const {
        char line[260]; int m=std::snprintf(line,sizeof(line),"Respect - in this game:");
        for(int s=0;s<sideCount && m>0 && m<220;++s) m+=std::snprintf(line+m,sizeof(line)-m," %s=%d%s",sideNames[s],value[s],now[s].foe?"!":"");
        record(line);
    }
    // Returns the gang whose men come for him now.
    const Crew* tick(Vec pos,bool free,int burnt,void(*alert)(int),bool war=false,bool estate=false) {
        if(burnt>=0) insult=burnt;                         // it happens in one tick, and not every tick is ours
        const bool back=free && !allowed;
        allowed=free;
        if(back) { counting=false; quiet=std::max(quiet,clockMs+5000); }        // a mission has just ended: let its own text go first
        if(!manager.cfg.respect) { ready=false; return nullptr; }
        if(next && !due(clockMs,next)) return nullptr;
        next=clockMs+200;
#ifndef WZ_III
        // Some missions set every gang on him for as long as they last.
        if(!free && ready) { counting=false; return nullptr; }
#endif
        readStory();
        int totals[24]{};
        for(int i=0;i<19;++i) totals[i]=read<int>(killTotals+4*i);
#ifdef WZ_III
        const std::uint16_t models[2]={read<std::uint16_t>(0x6EDBE0+2*22),read<std::uint16_t>(0x6EDBE0+2*23)};
#else
        const std::uint16_t models[2]{};
        totals[11]=mobTally.total;
#endif
        const bool rampage=read<std::uint16_t>(rampageOn)==1;
        // What a mission or a rampage asks for is not his choice.
        if(counting && ready && free && !rampage) for(int s=0;s<sideCount;++s) {
            int n=0;
#ifdef WZ_III
            if(s>=Jacks) { const int k=s-Jacks; n=models[k]>=skins[k]?models[k]-skins[k]:0; }
            else n=totals[7+s]-kills[7+s];
#else
            n=totals[sideType(s)]-kills[sideType(s)];
#endif
            n=std::clamp(n,0,6);
            if(!n) continue;
            const bool hated=feelAt(value[s])==Feel::Hated && !now[s].foe;
            // In a war for the block men fall on both sides. It counts, but not like murder.
            wrong(s,(war?2.f:12.f)*float(n));
            alert(s);
            if(hated && hitSide<0 && (!hitRest || due(clockMs,hitRest))) send(s);
        }
        for(int i=0;i<24;++i) kills[i]=totals[i];
        skins[0]=models[0]; skins[1]=models[1];
        counting=free;
        if(insult>=0 && ready) wrong(insult,20.f);
        insult=-1;
        if(clockMs-faded>=5000u) { if(clockMs-faded<60000u) deeds.fade(float(clockMs-faded)*.001f); faded=clockMs; }
        deeds.settle(now);
        const bool first=!ready;
        for(int s=0;s<sideCount;++s) {
            const int v=deeds.value(s,now[s]);
            // The story moved on.
            if(!first && std::abs(v-value[s])>=3) {
                loud[s]=true;
                // The part that comes or goes is shown for a moment, then the bar catches up.
                if(!moved[s] || clockMs-moved[s]>catchUp) from[s]=float(value[s]);
                moved[s]=clockMs;
            }
            const bool turned=!first && !now[s].foe && feelAt(v)==Feel::Hated && feelAt(value[s])!=Feel::Hated;
            value[s]=v;
            if(first) told[s]=feelAt(v);
            else if(turned && now[s].base>-60 && hitSide<0 && (!hitRest || due(clockMs,hitRest))) send(s);
        }
        ready=true;
        if(first) report();
        shownCount=around(pos,holdings,ninesGone,shown,170.f,estate);
        unsigned set=0; for(int i=0;i<shownCount;++i) set|=1u<<shown[i];
        if(set&~lastSet) popped=clockMs;                // another gang's streets begin
        lastSet=set;
        tell();
        if(dirty && clockMs-wrote>=4000u) save();
        if(hitSide<0) return nullptr;
        if(feelAt(value[hitSide])!=Feel::Hated || now[hitSide].foe) { hitSide=-1; return nullptr; }
        if(!free || !due(clockMs,hitAt) || manager.state!=State::Idle || manager.tooFast()) return nullptr;
        sent=sideCrew(hitSide);
        hitSide=-1; hitRest=clockMs+480000u;
        wchar_t text[96]{};
        Native::compose(text,96,sent.name,": they found you. Watch your back");
        notice(text);
        record("Respect - a gang sends its men after the player");
        return &sent;
    }
    void send(int side) {
        if(!manager.cfg.gangHits) return;
        hitSide=side;
        hitAt=clockMs+18000u+Time(rng.roll(16000));
    }

    // ---- the meters ------------------------------------------------------
#ifdef WZ_III
    // Made of what the game's own screen is made of: the font, the outline and
    // the colours of money, health and stars, and the bar that missions use for
    // damage. They come up like the name of a district and go away again.
    static constexpr Time catchUp=1600,stay=7000;
    struct Vertex { float x,y,z,w; unsigned color; float u,v; };
    static void state(int what,unsigned v) { at<int(__cdecl*)(int,unsigned)>(art.set)(what,v); }
    static void box(float x0,float y0,float x1,float y1,unsigned rgb,float a) {
        if(x1-x0<.5f) return;
        const float z=at<float(__cdecl*)()>(0x5A43A0)(),w=read<float>(0x880DB4);
        const unsigned c=unsigned(std::clamp(a,0.f,255.f))<<24|rgb;
        Vertex v[4]={{x0,y0,z,w,c,0,0},{x0,y1,z,w,c,0,0},{x1,y0,z,w,c,0,0},{x1,y1,z,w,c,0,0}};
        at<int(__cdecl*)(int,void*,int)>(0x5A4430)(4,v,4);
    }
    // The numbers behind the game's own layout. The widescreen fix points them
    // somewhere else, so they are looked up where the game looks them up.
    static float operand(Word code,Byte op,Byte mod,float normal) {
        if(read<Byte>(code)!=op || read<Byte>(code+1)!=mod) return normal;
        const Word where=read<Word>(code+2);
        if(!canRead(where,4)) return normal;
        const float v=read<float>(where);
        return std::isfinite(v) && v>normal*.2f && v<normal*5.f?v:normal;
    }
    static unsigned tint(Feel f) {
        switch(f) {
            case Feel::Hated: return 0x9E2A1E;
            case Feel::Disliked: return 0xBA6532;          // health
            case Feel::Neutral: return 0xC1A478;           // stars and the clock
            case Feel::Liked: return 0x7C8C5F;             // armour
            default: return 0x8CB05A;
        }
    }
    static void print(float x,float y,const char* s,float a,unsigned rgb) {
        wchar_t text[24]{};
        // Capitals are the upright half of this font.
        for(int i=0;i<23 && s[i];++i) text[i]=wchar_t(s[i]>='a' && s[i]<='z'?s[i]-32:s[i]);
        const Byte v[4]={Byte(rgb>>16),Byte(rgb>>8),Byte(rgb),Byte(std::clamp(a,0.f,255.f))};
        at<void(__cdecl*)(const Byte*)>(0x501BD0)(v);
        at<void(__cdecl*)(float,float,wchar_t*)>(0x500F50)(x,y,text);
    }
    void draw() {
        const auto& c=manager.cfg;
        if(!c.enabled || !c.respect || !c.respectMeters || !ready || !allowed) return;
        if(read<Byte>(0x95CD89)!=1 || read<Byte>(0x6FAD68) || read<Byte>(g.cutscene) || read<Byte>(g.replay) || read<Byte>(g.userPause)) return;
        const Time t=read<Time>(g.timer);
        const auto since=[&](Time when) { return when && t>=when?t-when:when?0u:0xFFFFFFFFu; };
        // Whoever changed his mind comes first, then the gangs of these streets.
        int list[3]{},n=0;
        Time newest=since(popped);
        for(int s=0;s<sideCount && n<3;++s) if(since(moved[s])<stay) { list[n++]=s; newest=std::min(newest,since(moved[s])); }
        if(c.respectMeters>1) newest=400;
        if(newest>=stay) return;
        for(int i=0;i<shownCount && n<3;++i) {
            bool in=false; for(int k=0;k<n;++k) in|=list[k]==shown[i];
            if(!in) list[n++]=shown[i];
        }
        if(!n) return;
        std::sort(list,list+n);
        const float in_=std::min(1.f,float(since(popped))/350.f),out=std::min(1.f,float(stay-newest)/900.f);
        const float fade=c.respectMeters>1?1.f:newest==since(popped)?std::min(in_,out):out;
        const float w=float(read<int>(0x8F436C)),h=float(read<int>(0x8F4370));
        if(!(w>=320.f && h>=200.f && w<16384.f && h<16384.f)) return;
        // As wide as the radar and right above it, text in the size of the rest.
        const float ry=h*operand(0x4A508B,0xD8,0x0D,1.f/448.f),left=operand(0x4A5075,0xD8,0x05,40.f);
        const float wide=w*operand(0x4A5055,0xD8,0x0D,1.f/640.f)*94.f,roof=h-ry*123.f;
        const float ux=w*operand(0x506B5E,0xD8,0x0D,1.f/640.f),uy=h*operand(0x506B48,0xD8,0x0D,1.f/448.f);
        const float line_=std::max(1.f,std::floor(h/540.f+.5f)),tall=std::floor(6.f*uy+.5f),row=std::floor(28.f*uy+.5f);
        const float top=std::floor(roof-7.f*uy-row*float(n));
        Byte kept[0x38]; std::memcpy(kept,at<const void*>(0x8F317C),sizeof(kept));
        const unsigned kinds[]={1,6,7,8,10,11,12,14};
        unsigned was[8]{};
        for(int i=0;i<8;++i) at<int(__cdecl*)(int,unsigned*)>(art.get)(int(kinds[i]),&was[i]);
        state(1,0); state(6,0); state(8,0); state(7,2); state(14,0); state(12,1); state(10,5); state(11,6);
        for(int i=0;i<n;++i) {
            const int s=list[i];
            const float y=top+row*float(i)+row-tall-line_*2.f,now_=(float(value[s])+100.f)*.005f;
            const Time age=since(moved[s]);
            float old=now_;
            if(age<catchUp) { old=(from[s]+100.f)*.005f; if(age>900u) old+=(now_-old)*float(age-900u)/float(catchUp-900u); }
            const unsigned ink=tint(feelAt(value[s]));
            box(left-line_,y-line_,left+wide+line_,y+tall+line_,0,255.f*fade);
            box(left,y,left+wide,y+tall,ink,80.f*fade);      // the mission bar has 80 of 255 behind it
            box(left,y,left+wide*std::min(old,now_),y+tall,ink,255.f*fade);
            if(std::fabs(old-now_)>.004f) box(left+wide*std::min(old,now_),y,left+wide*std::max(old,now_),y+tall,now_>old?0xE6DCAA:0xD23222,255.f*fade);
        }
        for(int i=0;i<8;++i) state(int(kinds[i]),was[i]);
        at<void(__cdecl*)()>(0x501CF0)();                       // no box behind it
        at<void(__cdecl*)()>(0x501C80)();                       // not justified
        at<void(__cdecl*)()>(0x501CB0)();                       // not centred
        at<void(__cdecl*)()>(0x501D70)();                       // from the left
        at<void(__cdecl*)()>(0x501DA0)();                       // proportional
        at<void(__cdecl*)(int)>(0x501DB0)(2);                   // the font of money and the clock
        at<void(__cdecl*)(float,float)>(0x501B80)(ux*.49f,uy*.84f);
        for(int i=0;i<n;++i) {
            const float y=top+row*float(i);
            for(int k=0;k<8;++k) {
                constexpr signed char dx[]={-1,0,1,-1,1,-1,0,1},dy[]={-1,-1,-1,0,0,1,1,1};
                print(left+line_*float(dx[k]),y+line_*float(dy[k]),sideNames[list[i]],255.f*fade*fade,0);
            }
            print(left,y,sideNames[list[i]],255.f*fade,0xC1A478);
        }
        std::memcpy(at<void*>(0x8F317C),kept,sizeof(kept));
    }
#else
    // v0.32, Vice City: health pink for the names, the clock's blue for the bar, and
    // the font of money and time. As wide as the radar and right above it.
    static constexpr Time catchUp=1600,stay=7000;
    struct Vertex { float x,y,z,w; unsigned color; float u,v; };
    static void state(int what,unsigned v) { at<int(__cdecl*)(int,unsigned)>(art.set)(what,v); }
    static void box(float x0,float y0,float x1,float y1,unsigned rgb,float a) {
        if(x1-x0<.5f) return;
        const float z=read<float>(0x97F05C),w=read<float>(0x94DB54);
        const unsigned c=unsigned(std::clamp(a,0.f,255.f))<<24|rgb;
        Vertex v[6]={{x0,y1,z,w,c,0,0},{x1,y1,z,w,c,0,0},{x1,y0,z,w,c,0,0},{x0,y1,z,w,c,0,0},{x1,y0,z,w,c,0,0},{x0,y0,z,w,c,0,0}};
        at<int(__cdecl*)(int,void*,int)>(0x649C10)(3,v,6);
    }
    // Where the radar is, from the operands of the game's own code: a widescreen
    // fix points those somewhere else, and then this follows it.
    static bool operand(Word code,Byte op,Byte mod,float& out) {
        if(read<Byte>(code)!=op || read<Byte>(code+1)!=mod) return false;
        const Word where=read<Word>(code+2);
        if(!canRead(where,4)) return false;
        out=read<float>(where);
        return std::isfinite(out);
    }
    static bool radar(float width,float height,float& left,float& wide,float& roof) {
        float sx,w,h1,h2,x,sy,h,v1,v2,down;
        if(!operand(0x4C5927,0xD8,0x0D,sx) || !operand(0x4C592D,0xD8,0x0D,w) || !operand(0x4C5939,0xD8,0x0D,h1) || !operand(0x4C5941,0xD8,0x0D,h2) ||
           !operand(0x4C5947,0xD8,0x05,x) || !operand(0x4C595B,0xD8,0x0D,sy) || !operand(0x4C5963,0xD9,0x05,h) || !operand(0x4C5973,0xD8,0x0D,v1) ||
           !operand(0x4C597B,0xD8,0x0D,v2) || !operand(0x4C5981,0xD9,0x05,down)) return false;
        const float rx=width*sx*w*h1,cx=width*sx*w*h2+x,ry=height*sy*h*v1,cy=height*sy*h*v2+height-down*height*sy;
        left=cx-rx; wide=rx*2.f; roof=cy-ry;
        return std::isfinite(left+wide+roof) && wide>width*.04f && wide<width*.5f && left>-wide*.2f && left+wide<width && roof>height*.35f && roof<height;
    }
    static unsigned tint(Feel f) {
        switch(f) {
            case Feel::Hated: return 0xD21432;
            case Feel::Disliked: return 0xFF7A3C;
            case Feel::Neutral: return 0x61C2F7;           // the clock
            case Feel::Liked: return 0x00CF85;             // money
            default: return 0x7DF05A;
        }
    }
    static void print(float x,float y,const char* s,float a,unsigned rgb) {
        wchar_t text[24]{};
        for(int i=0;i<23 && s[i];++i) text[i]=wchar_t(static_cast<unsigned char>(s[i]));
        const Byte v[4]={Byte(rgb>>16),Byte(rgb>>8),Byte(rgb),Byte(std::clamp(a,0.f,255.f))},dark[4]={0,0,0,v[3]};
        at<void(__cdecl*)(const Byte*)>(0x550170)(v);
        at<void(__cdecl*)(const Byte*)>(0x54FF30)(dark);       // the shadow follows the last colour
        at<void(__cdecl*)(float,float,const wchar_t*)>(0x551040)(x,y,text);
    }
    void draw() {
        const auto& c=manager.cfg;
        if(!c.enabled || !c.respect || !c.respectMeters || !ready || !allowed) return;
        // As the game's own screen asks, and never over a menu or a cutscene.
        if(read<Byte>(0xA10B45)!=1 || read<Byte>(0x7E46F5) || read<Byte>(0x869665) || read<Byte>(g.cutscene) || read<Byte>(g.replay) ||
           read<Byte>(g.userPause) || read<Byte>(g.codePause)) return;
        const Time t=read<Time>(g.timer);
        const auto since=[&](Time when) { return when && t>=when?t-when:when?0u:0xFFFFFFFFu; };
        // Whoever changed his mind comes first, then the gangs of these streets.
        int list[3]{},n=0;
        Time newest=since(popped);
        for(int s=0;s<sideCount && n<3;++s) if(since(moved[s])<stay) { list[n++]=s; newest=std::min(newest,since(moved[s])); }
        if(c.respectMeters>1) newest=400;
        if(newest>=stay) return;
        for(int i=0;i<shownCount && n<3;++i) {
            bool in=false; for(int k=0;k<n;++k) in|=list[k]==shown[i];
            if(!in) list[n++]=shown[i];
        }
        if(!n) return;
        std::sort(list,list+n);
        const float in_=std::min(1.f,float(since(popped))/350.f),out=std::min(1.f,float(stay-newest)/900.f);
        const float fade=c.respectMeters>1?1.f:newest==since(popped)?std::min(in_,out):out;
        const float w=float(read<int>(0x9B48E4)),h=float(read<int>(0x9B48E8));
        if(!(w>=320.f && h>=200.f && w<16384.f && h<16384.f)) return;
        float left=0,wide=0,roof=0;
        const bool found=radar(w,h,left,wide,roof);
        if(!toldMeters) {
            toldMeters=true;
            char line[150];
            std::snprintf(line,sizeof(line),"Respect - meters %s, left %.0f wide %.0f above %.0f, screen %.0fx%.0f",found?"ready":"without a radar to follow",left,wide,roof,w,h);
            record(line);
        }
        if(!found) { left=w*.06f; wide=h*.2f; roof=h*.74f; }
        const float ux=h/480.f,uy=h/448.f;
        const float line_=std::max(1.f,std::floor(h/540.f+.5f)),tall=std::floor(6.f*uy+.5f),row=std::floor(23.f*uy+.5f);
        const float top=std::floor(roof-9.f*uy-row*float(n));
        Byte kept[0x48]; std::memcpy(kept,at<const void*>(0x97F820),sizeof(kept));
        const unsigned kinds[]={1,6,7,8,10,11,12,14};
        unsigned was[8]{};
        for(int i=0;i<8;++i) at<int(__cdecl*)(int,unsigned*)>(art.get)(int(kinds[i]),&was[i]);
        state(1,0); state(6,0); state(8,0); state(7,2); state(14,0); state(12,1); state(10,5); state(11,6);
        for(int i=0;i<n;++i) {
            const int s=list[i];
            const float y=top+row*float(i)+row-tall-line_*2.f,now_=(float(value[s])+100.f)*.005f;
            const Time age=since(moved[s]);
            float old=now_;
            if(age<catchUp) { old=(from[s]+100.f)*.005f; if(age>900u) old+=(now_-old)*float(age-900u)/float(catchUp-900u); }
            const unsigned ink=tint(feelAt(value[s]));
            box(left-line_,y-line_,left+wide+line_,y+tall+line_,0,255.f*fade);
            box(left,y,left+wide,y+tall,ink,80.f*fade);
            box(left,y,left+wide*std::min(old,now_),y+tall,ink,255.f*fade);
            if(std::fabs(old-now_)>.004f) box(left+wide*std::min(old,now_),y,left+wide*std::max(old,now_),y+tall,now_>old?0xF4E15B:0xFFFFFF,255.f*fade);
        }
        for(int i=0;i<8;++i) state(int(kinds[i]),was[i]);
        *at<float*>(0x97F844)=255.f;                            // no fade of somebody else on the names
        at<void(__cdecl*)()>(0x5500D0)();                       // no box behind it
        at<void(__cdecl*)()>(0x550080)();                       // not justified
        at<void(__cdecl*)()>(0x550020)();                       // proportional
        at<void(__cdecl*)(float)>(0x550100)(w);
        at<void(__cdecl*)(float)>(0x5500F0)(w);
        at<void(__cdecl*)()>(0x550040)();                       // from the left
        at<void(__cdecl*)(int)>(0x54FFE0)(2);                   // the font of money and the clock
        at<void(__cdecl*)(int)>(0x54FF20)(int(line_));
        at<void(__cdecl*)(float,float)>(0x550230)(ux*.38f,uy*.74f);      // a bit more than half of the money
        for(int i=0;i<n;++i) print(left,top+row*float(i),sideNames[list[i]],255.f*fade,0xFF96E1);
        std::memcpy(at<void*>(0x97F820),kept,sizeof(kept));
    }
    bool toldMeters=false;
#endif
} respect;
using Hud=void(__cdecl*)();
Hud originalHud=nullptr;
void __cdecl drawHud() { originalHud(); respect.draw(); }
bool hookHud() {
#ifdef WZ_III
    constexpr Word hud=0x5052A0;
    const Byte want[]={0x53,0x56,0x57,0x55,0x81,0xEC,0x78,0x04};
#else
    constexpr Word hud=0x557320;
    const Byte want[]={0x53,0x56,0x57,0x55,0x81,0xEC,0x10,0x05};
#endif
    void* fn=at<void*>(hud);
    if(!canRead(hud,sizeof(want)) || (std::memcmp(fn,want,sizeof(want)) && read<Byte>(hud)!=0xE9)) return false;
    return MH_CreateHook(fn,reinterpret_cast<void*>(&drawHud),reinterpret_cast<void**>(&originalHud))==MH_OK && MH_EnableHook(fn)==MH_OK;
}
Feel feeling(int type,int skin) { return respect.feel(sideOf(type,skin)); }
#ifdef WZ_III
bool ninesLeft() { return !respect.ninesGone; }
#endif
// Somebody who is after the player, and does not belong to these people.
bool Native::assailant(int type,Actor& out) const {
    const Vec me=field<Vec>(player,0x34);
    float best=36.f*36.f;
    bool found=false;
    for(int i=0;i<pool->size;++i) {
        const Byte flag=pool->flags[i];
        if(flag&0x80) continue;
        const int ref=i<<8|flag;
        void* p=at<void*(__cdecl*)(int)>(g.getPed)(ref);
        if(!p || p==player || field<unsigned>(p,0x164)!=g.kill || field<void*>(p,0x16C)!=player || !healthy(p)) continue;
        const int t=field<int>(p,g.pedType);
        if(t<7 || t>13 || t==type || t==vercettiType || field<Byte>(p,g.inCar)) continue;
        const float d=square(field<Vec>(p,0x34)-me);
        if(d>=best) continue;
        best=d; found=true;
        out=Actor{};
        out.id={p,ref}; out.spec={t,field<short>(p,0x5C),0};
    }
    return found;
}
