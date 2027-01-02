bool worksRoom(Vec p);
// v0.10. Every gang has corners of its own. A corner is a fixed place on the
// map with a crew that hangs there, so the same people are on the same block
// when you come back. The same in both games since v0.25.
// Plain "x=T{}" on these nested types crashes the MinGW 13 compiler.
template<class T> void blank(T& x) { const T fresh{}; x=fresh; }
struct Member {
    Actor a{};
    Vec spot{};
    float hp=0;
    Time next=0;
    Actor mark{};
    bool here=false,seated=false,lookout=false,runner=false,away=false,drawn=false;
};
enum class Scene { Circle, Party, Cards, Barrel, Deal };
struct Corner {
    static constexpr int most=6;
    bool active=false,props=false,fighting=false,full=false;
    int key=0,wanted=0,slot=0;
    Crew crew{};
    Scene scene=Scene::Circle;
    Vec center{},axis{},street{};
    Member m[most]{};
    unsigned seed=0;
    Time born=0,arrive=0,turnover=0,stare=0;
    // v0.19: how much of the player they have had. 1 they look, 2 guns, 3 they shoot.
    float nerve=0;
    int mood=0;
    Time nerveAt=0,moodAt=0,look=0;
    int present() const { int n=0; for(const auto& x:m) n+=x.a.id.ptr!=nullptr; return n; }
};
struct Walkers {
    static constexpr int most=4;
    bool held=false;
    bool active=false,resting=false;
    Crew crew{};
    Member m[most]{};
    int count=0;
    Vec to{},dir{};
    Time born=0,leg=0,look=0;
};
struct GangLife {
    static constexpr int maxCorners=3,maxWalkers=2;
    Corner corners[maxCorners]{};
    Walkers walks[maxWalkers]{};
    struct Skip { int key=0; Time until=0; } skipped[24]{};
    int skipAt=0,probe=0,attempt=0,walkTry=0;
    int trying=0;
    bool watchful=false,onFoot=true;   // rivals mind the player, and he is not in a car
    Time nextSurvey=0,nextWalk=0;
    Random rng{};
    bool started=false;

    static unsigned mix(int x,int y) {
        unsigned h=unsigned(x)*0x9E3779B1u ^ unsigned(y)*0x85EBCA77u;
        h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15;
        return h;
    }
    int population() const {
        int n=0;
        for(const auto& c:corners) n+=c.active?std::max(c.present(),c.wanted):0;
        for(const auto& g:walks) n+=g.active?g.count:0;
        return n;
    }
    bool skip(int key) const {
        for(const auto& s:skipped) if(s.key==key && !due(clockMs,s.until)) return true;
        return false;
    }
    void avoid(int key,Time ms) {
        for(auto& s:skipped) if(s.key==key) { s.until=clockMs+ms; return; }
        skipped[skipAt]={key,clockMs+ms};
        skipAt=(skipAt+1)%24;
    }
    // Out of view, or as far away as the game itself lets people appear.
    static bool unseen(Native& w,Vec player,Vec p,float r=1.18f) {
        return square(p-player)>52.f*52.f || w.concealed(p,r);
    }
    static void idle(const Actor& a) { runCommand(Command(0x0192).integer(a.id.ref)); }
    // Either of the two outfits will do. A crew never waits for the second one.
    bool dress(Native& w,const Crew& c,int variant,bool ask,Spec& out) {
        int skins[2]={c.skin,c.skin+1};
#ifdef WZ_III
        // Red Jacks and Nines both count as Hoods and hate each other: every
        // group is all of one colour.
        if(c.pedType==13) skins[0]=skins[1]=c.skin+(ninesLeft()?variant>>8&1:0);   // the Nines are gone after "Rumble"
#else
        if(c.pedType==11 && !w.outfits(skins,ask)) return false;
        const int bar=c.pedType==13?w.barGuy(rng.roll(2),ask):0;
#endif
        const bool gun=wantModel(w,w.weaponModel(pistol),ask);
#ifndef WZ_III
        if(gun && bar && (variant&255)%3==2) { out={c.pedType,bar,pistol}; return true; }    // every third man
#endif
        const bool ready[2]={wantModel(w,skins[0],ask),wantModel(w,skins[1],ask)};
        if(!gun || (!ready[0] && !ready[1])) return false;
        variant&=1;
        if(!ready[variant]) variant^=1;
        out={c.pedType,skins[variant],pistol};
        return true;
    }
    bool enter(Native& w,Member& m,const Spec& s,Vec p) {
        if(!w.room(8)) return false;
        m.a=Actor{};
        m.a.spec=s;
        m.a.id=w.spawn(s,p);
        if(!m.a.id.ptr || !w.live(m.a)) {
            if(m.a.id.ptr) w.undo(m.a);
            m.a=Actor{};
            return false;
        }
        w.equip(m.a);
        w.unarmed(m.a);
        m.hp=w.hp(m.a);
        m.drawn=m.here=m.away=false;
        m.mark=Actor{};
        return true;
    }
    static void rise(Native& w,Member& m) {
#ifndef WZ_III
        if(m.seated && m.here && w.live(m.a) && field<int>(m.a.id.ptr,0x258)==24) {
            at<void(__thiscall*)(void*)>(0x4F3130)(m.a.id.ptr);
            if(w.canAct(m.a)) runCommand(Command(0x0372).integer(m.a.id.ref).integer(23).integer(1150));
        }
#else
        (void)w;
        if(m.seated && m.a.id.ptr) leaveSeat(m.a);
#endif
    }
    static void leave(Native& w,Member& m) {
        if(m.a.id.ptr && w.live(m.a)) {
            rise(w,m);
            // Someone who is already in a fight of his own keeps going.
            if(!w.hostile(m.a) || m.mark.id.ptr) w.standDown(m.a);
        }
        m.a=Actor{};
        m.here=m.away=m.drawn=false;
        m.mark=Actor{};
    }
    void close(Native& w,Corner& c,Time pause) {
        if(!c.active) return;
        handsOff(c);
        for(auto& m:c.m) leave(w,m);
        if(pause) avoid(c.key,pause);
        const int slot=c.slot;
        blank(c);
        c.slot=slot;
    }
    void close(Native& w,Walkers& g) {
        for(auto& m:g.m) leave(w,m);
        blank(g);
    }
    void release(Native& w) {
        for(auto& c:corners) close(w,c,0);
        for(auto& g:walks) if(g.active) close(w,g);
        reset();
    }
    void reset() {
        blank(*this);
        for(int i=0;i<maxCorners;i++) { cornerProps[i].clear(); cornerSets[i]={}; }
#ifdef WZ_III
        clearSeats();
#endif
    }
    void handsOff(Corner& c) {
        c.props=false;
        cornerProps[c.slot].clear();
    }
    // Far or unseen members would be deleted by the game's own cleanup.
    void presence(Native& w) {
        for(auto& c:corners) if(c.active) for(auto& m:c.m) if(m.a.id.ptr) w.keep(m.a);
        for(auto& g:walks) if(g.active) for(auto& m:g.m) if(m.a.id.ptr) w.keep(m.a);
    }

    // ---- where -----------------------------------------------------------
    struct Site { Vec p{}; int key=0,size=0,scene=-1; Crew crew{}; unsigned seed=0; bool exact=false; };
    static Vec slotAt(const Corner& c,int i) {
        const bool seats=c.scene==Scene::Party || c.scene==Scene::Cards;
        const Vec side=across(c.axis);
        if(i==c.wanted-1 && c.wanted>=4) // the lookout stands apart, towards the street
            return c.center+c.street*2.9f+side*(c.seed&64?1.5f:-1.5f);
        if(seats) {
            if(i<2) return c.center+c.axis*((i?-1.f:1.f)*(c.scene==Scene::Cards?seatAt:crateAt));
            constexpr float turn[]={1.57f,-1.57f,.72f,3.86f};
            const float a=turn[(i-2)&3];
            return c.center+(c.axis*std::cos(a)+side*std::sin(a))*1.72f;
        }
        const int n=std::max(2,c.wanted-(c.wanted>=4?1:0));
        const float a=6.2831853f*float(i)/float(n)+float(c.seed%97)*.0648f;
        const float r=c.scene==Scene::Barrel?1.22f:1.02f+.09f*float(n);
        return c.center+(c.axis*std::cos(a)+side*std::sin(a))*r;
    }
    bool site(Native&,Vec player,Vec forward,int index,int venue,bool owned,Site& out) const {
#ifndef WZ_III
        if(index==0) {
            if(manager.cfg.crew>0 || venue<0 || estateSite(venue) || venues[venue].area) return false;
            const auto& v=venues[venue];
            const unsigned h=mix(venue,771);
            out.p=v.front+across(v.out)*((h&1?1.f:-1.f)*(11.5f+float(attempt%4)*1.7f))+v.out*(1.5f+float(attempt%3)*1.3f);
            out.key=90001+venue; out.crew=vercetti; out.size=5; out.seed=h; out.exact=true;
            return true;
        }
#else
        (void)venue;
        if(index==0) return false;
#endif
        if(index<=landmarkCount) {
            const auto& l=landmarks[index-1];
            Vec d=l.p-player;
            if(dot(d,d)>78.f*78.f) return false;
            out.p=l.p; out.p.z=player.z+std::clamp(l.p.z-player.z,-8.f,8.f);
            out.key=80001+index; out.crew=landmarkCrew(l,owned); out.size=6; out.seed=mix(index,4099);
            return true;
        }
        constexpr float cell=58.f;
        const Vec lead=player+unit(forward)*14.f;
        const int k=index-1-landmarkCount;
        // Nine blocks, the one you are walking into first.
        constexpr int ring[9][2]={{0,0},{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
        if(k>=9) return false;
        const int cx=int(std::floor(lead.x/cell))+ring[k][0],cy=int(std::floor(lead.y/cell))+ring[k][1];
        const unsigned h=mix(cx,cy);
#ifdef WZ_III
        constexpr int hills=8;                          // Cedar Grove: villas, and here and there a man of the Cartel
#else
        constexpr int hills=-1;
#endif
        if(h%100>=74) return false;                     // some blocks stay empty
        out.p={(float(cx)+.22f+.56f*float((h>>8)&255)/255.f)*cell,(float(cy)+.22f+.56f*float((h>>16)&255)/255.f)*cell,player.z};
        out.key=int((unsigned(cx+512)&1023u)<<10 | (unsigned(cy+512)&1023u))+1;
        out.crew=turf(out.p,owned);
        if(!out.crew.pedType) return false;             // a district without gangs
        if(areaAt(out.p)==hills && h%100>=34) return false;
        out.size=4+int((h>>5)%3);
#ifndef WZ_III
        if(out.crew.pedType==11 && mob==Mob::Beaten) { if(h%100>=20) return false; out.size=3; }    // what is left of them
#endif
        out.seed=h;
        return true;
    }
    static Scene pickScene(const Crew& crew,unsigned seed,bool night) {
        const int r=int((seed>>11)%100);
        if(!furnitureHooked) return r<34?Scene::Deal:Scene::Circle;
#ifdef WZ_III
        // Each gang the way the story has it: Mafia and Yakuza at the card table,
        // Diablos and Yardies round the boombox, the Cartel does business.
        const int type=crew.pedType;
        const int music=type==9?40:type==11?38:type==13?34:type==12?16:type==7?12:type==8?14:10;
        const int cards=type==7?34:type==10?34:type==8?30:type==12?16:type==9?10:12;
        const int fire=type==13?20:type==12?16:type==8?6:type==10?4:10;
        const int deal=type==11?24:type==12?28:type==13?20:10;
        int at=music+(night?8:0);
        if(r<at && snacksHooked) return Scene::Party;
        at+=cards;
        if(r<at && cardsHooked && snacksHooked) return Scene::Cards;
        at+=fire+(night?10:0);
        if(r<at) return Scene::Barrel;
        return r<at+deal?Scene::Deal:Scene::Circle;
#else
        const bool party=crew.pedType==9 || crew.pedType==12; // Sharks and Bikers drink more
        if(r<(party?40:26)+(night?12:0)) return Scene::Party;
        if(r<58 && cardsHooked) return Scene::Cards;
        if(r<72+(night?8:0)) return Scene::Barrel;
        if(r<86) return Scene::Deal;
        return Scene::Circle;
#endif
    }
    bool survey(Native& w,Vec player,const Site& s,Corner& c) {
        Vec p=s.p;
        if(!s.exact) {
            if(attempt) { const float a=2.399963f*float(attempt); p=p+Vec{std::cos(a),std::sin(a),0}*(5.f+2.f*float(attempt)); }
            if(!w.node(p,p,1) || !valid(p)) return false;
        }
        const float d=square(p-player);
        if(d<13.f*13.f || d>74.f*74.f || std::fabs(p.z-player.z)>9.f) return false;
        for(const auto& o:corners) if(o.active && square(o.center-p)<30.f*30.f) return false;
        c.key=s.key; c.crew=s.crew; c.seed=s.seed;
        c.axis=unit(Vec{std::cos(float(s.seed%628)*.01f),std::sin(float(s.seed%628)*.01f),0});
        c.street=across(c.axis);
        Vec road{},next{};
        if(w.node(p+c.axis*13.f,next,1) && valid(next) && dot(next-p,next-p)>16.f) c.axis=unit(next-p);
        if(w.node(p,road) && valid(road) && dot(road-p,road-p)>1.f) {
            c.street=unit(road-p);
            if(!s.exact) p=p-c.street*1.75f;                 // off the walking line
            if(dot(road-p,road-p)<4.6f*4.6f) return false;    // never in traffic
        }
        if(!w.stand(p) || !valid(p)) return false;
        if(!worksRoom(p)) return false;
        c.center=p;
        const int budget=manager.cfg.lifeMembers-population();
        c.wanted=std::min({s.size,Corner::most,budget});
        if(c.wanted<3) return false;
        c.scene=pickScene(c.crew,s.seed,night());
        int good=0;
        bool seats=true;
        for(int i=0;i<c.wanted;i++) {
            Vec q=slotAt(c,i);
            const bool ok=w.stand(q) && valid(q) && std::fabs(q.z-p.z)<.45f && w.lane(p,q);
            if(i<2 && (!ok || std::fabs(q.z-p.z)>.14f)) seats=false;
            c.m[i].spot=q;
            if(!ok) { c.m[i].spot={}; continue; }
            ++good;
        }
        if(!seats && (c.scene==Scene::Party || c.scene==Scene::Cards || c.scene==Scene::Barrel)) {
            // A slope: no furniture here. Try again as a plain group.
            c.scene=Scene::Circle; good=0;
            for(int i=0;i<c.wanted;i++) {
                Vec q=slotAt(c,i);
                if(w.stand(q) && valid(q) && std::fabs(q.z-p.z)<.6f && w.lane(p,q)) { c.m[i].spot=q; ++good; }
                else c.m[i].spot={};
            }
        }
        if(good<3) return false;
        // Furniture may only appear out of sight, people can always walk in.
        if(c.scene!=Scene::Circle && c.scene!=Scene::Deal && !unseen(w,player,p,2.2f)) return false;
        const bool sit=c.scene==Scene::Party || c.scene==Scene::Cards;
        for(int i=0;i<Corner::most;i++) {
            c.m[i].seated=sit && i<2;
            c.m[i].lookout=c.wanted>=4 && i==c.wanted-1;
            c.m[i].runner=c.scene==Scene::Deal && i==1;
        }
        return true;
    }
    static bool night() {
        const int hour=gameHour();
        return hour>=20 || hour<6;
    }

    // ---- one member ------------------------------------------------------
    void settle(Native& w,Corner& c,Member& m) {
        if(w.walking(m.a) || w.running(m.a)) w.cancelMove(m.a);
        m.here=true;
        w.face(m.a,m.lookout?m.spot+c.street:c.center);
        idle(m.a);
#ifdef WZ_III
        if(m.seated) takeSeat(m.a,m.spot,c.center);
#else
        if(m.seated) runCommand(Command(0x0372).integer(m.a.id.ref).integer(24).integer(600000));
#endif
        m.next=clockMs+500+rng.roll(1800);
    }
    bool join(Native& w,Vec player,Corner& c,int i) {
        Member& m=c.m[i];
        if(!valid(m.spot) || square(m.spot)<.01f) return false;
        Spec s{};
        if(!dress(w,c.crew,(i+int(c.seed&1))|int(c.seed>>9&1)<<8,true,s)) return false;
        Vec p=m.spot;
        if(!w.stand(p)) return false;
        if(unseen(w,player,p)) {
            if(!enter(w,m,s,p)) return false;
            settle(w,c,m);
            return true;
        }
        // The player is looking at the corner: come from round the block.
        for(int k=0;k<4;k++) {
            const float a=float(rng.roll(628))*.01f;
            Vec from=c.center+Vec{std::cos(a),std::sin(a),0}*(13.f+float(k)*4.5f);
            if(!w.node(from,from,1) || !w.stand(from) || !valid(from)) continue;
            const float d=square(from-m.spot);
            if(d<7.f*7.f || d>38.f*38.f || square(from-player)<11.f*11.f || std::fabs(from.z-m.spot.z)>3.f ||
               !unseen(w,player,from) || !w.lane(from,m.spot)) continue;
            if(!enter(w,m,s,from)) return false;
            m.a.ordered=clockMs;
            m.a.movingUntil=clockMs+Time(std::sqrt(d)*900.f)+4000u;
            w.walk(m.a,m.spot);
            return true;
        }
        return false;
    }
    void routine(Native& w,Vec player,Corner& c,int i) {
        Member& m=c.m[i];
        if(!w.canAct(m.a)) return;
        const Vec p=w.position(m.a);
        const bool moving=w.walking(m.a);
        const float off=dot(p-m.spot,p-m.spot);
        if(!m.here) {
#ifdef WZ_III
            // To a seat he walks all the way. If something keeps him a step
            // away for good, the pose takes him that last step.
            const float near2=m.seated?.40f*.40f:1.05f*1.05f,far2=m.seated?1.3f*1.3f:2.4f*2.4f;
#else
            constexpr float near2=1.05f*1.05f,far2=2.4f*2.4f;
#endif
            if(off<near2 || (off<far2 && !moving && clockMs-m.a.ordered>1200)) { settle(w,c,m); return; }
            if(due(clockMs,m.a.movingUntil)) { leave(w,m); return; }      // stuck on the way, let him go
            if(!moving && clockMs-m.a.ordered>1200) { m.a.ordered=clockMs; w.walk(m.a,m.spot); }
            return;
        }
        if(m.away) {
            if(!moving && clockMs-m.a.ordered>3800) { m.away=m.here=false; m.a.ordered=clockMs; m.a.movingUntil=clockMs+22000; w.walk(m.a,m.spot); }
            return;
        }
#ifdef WZ_III
        if(m.seated && off>1.4f*1.4f) { leaveSeat(m.a); m.here=false; m.a.ordered=clockMs; m.a.movingUntil=clockMs+16000; w.walk(m.a,m.spot); return; }
#endif
        if(off>2.1f*2.1f && !moving) { m.here=false; m.a.ordered=clockMs; m.a.movingUntil=clockMs+16000; w.walk(m.a,m.spot); return; }
        if(!due(clockMs,m.next)) return;
        const Time gap=3200+rng.roll(6200);
        m.next=clockMs+gap;
        const bool close_=square(player-p)<6.5f*6.5f && std::fabs(player.z-p.z)<2.f;
        if(m.seated) {
#ifndef WZ_III
            if(field<int>(m.a.id.ptr,0x258)!=24) { settle(w,c,m); return; }
#endif
            const int j=i^1;
            if(c.m[j].a.id.ptr && w.live(c.m[j].a)) w.glance(m.a,c.m[j].a);
            return;
        }
        if(close_ && due(clockMs,c.stare)) {
            // They notice you. Somebody turns round and says something.
            c.stare=clockMs+7000+rng.roll(9000);
            w.cancelMove(m.a);
            w.face(m.a,player);
            idle(m.a);
            w.acknowledge(m.a);
            // A friend gets a raised hand, everybody else a word.
            if(feeling(c.crew.pedType,skinOf(c))>=Feel::Liked) w.wave(m.a);
            else
            w.taunt(m.a,1700+rng.roll(1200));
            m.next=clockMs+3600;
            return;
        }
        if(m.lookout) {
            w.cancelMove(m.a);
            const float turn=rng.jitter(1.25f);
            const Vec look=c.street*std::cos(turn)+across(c.street)*std::sin(turn);
            w.face(m.a,p+(square(player-p)<14.f*14.f && rng.roll(2)?unit(player-p):look)*5.f);
            idle(m.a);
            return;
        }
        if(m.runner && rng.roll(100)<45) {
            // Meets somebody down the pavement and comes back.
            Vec goal=c.center+c.axis*((rng.roll(2)?1.f:-1.f)*(8.f+float(rng.roll(40))*.1f));
            if(w.stand(goal) && std::fabs(goal.z-p.z)<1.4f && w.lane(p,goal)) {
                m.away=true; m.a.ordered=clockMs;
                w.walk(m.a,goal);
                return;
            }
        }
        const int act=rng.roll(100);
        if(act<62) {
            const int first=rng.roll(Corner::most);
            for(int k=0;k<Corner::most;k++) {
                const int j=(first+k)%Corner::most;
                Member& o=c.m[j];
                if(j==i || !o.a.id.ptr || !o.here || o.away || o.lookout || o.seated || !w.live(o.a) || !w.canAct(o.a)) continue;
                w.cancelMove(m.a); w.cancelMove(o.a);
                chat(m.a,o.a,gap+2600); chat(o.a,m.a,gap+2600);
                o.next=clockMs+gap/2+rng.roll(3000);
                return;
            }
        }
        w.cancelMove(m.a);
        w.face(m.a,c.center);
        idle(m.a);
        if(act<86) w.taunt(m.a,1500+rng.roll(1600));
    }

    // One of theirs was shot in this district. Whoever hangs out near draws.
    void alert(Native& w,int area,int type,int skin=0) {
        (void)skin;
#ifdef WZ_III
        if(!watchful) return;
#else
        if(!watchful && !(manager.cfg.respect && manager.cfg.warnings)) return;
#endif
        for(auto& c:corners) {
            if(!c.active || c.crew.pedType!=type || c.mood>2 || areaAt(c.center)!=area) continue;
#ifdef WZ_III
            if(skin && skinOf(c)!=skin) continue;                 // Red Jacks and Nines do not mourn each other
#endif
            if(c.mood==2) { c.nerve=std::max(c.nerve,9000.f); continue; }
            handsOff(c);
            c.mood=2; c.moodAt=clockMs; c.nerve=std::max(c.nerve,10500.f); c.nerveAt=clockMs;
            for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) { rise(w,m); m.next=clockMs+200+rng.roll(1300); m.here=true; m.away=false; }
        }
    }
    bool detach(Native& w,void* p) {
        for(auto& c:corners) if(c.active) for(int i=0;i<Corner::most;i++) if(c.m[i].a.id.ptr==p) {
            Member& m=c.m[i];
            rise(w,m);
            if(i<2) handsOff(c);
            const Vec spot=m.spot; const bool seat=m.seated,out=m.lookout,run=m.runner;
            const Member fresh{}; m=fresh;
            m.spot=spot; m.seated=seat; m.lookout=out; m.runner=run;
            c.arrive=clockMs+14000;
            return true;
        }
        for(auto& g_:walks) if(g_.active) for(auto& m:g_.m) if(m.a.id.ptr==p) { m.a=Actor{}; return true; }
        return false;
    }
    // The block has changed hands: whoever is left of the old owners goes.
    void evict(Native& w,int area,int type) {
        for(auto& c:corners) if(c.active && c.crew.pedType==type && areaAt(c.center)==area) close(w,c,20000);
        for(auto& g_:walks) if(g_.active && g_.crew.pedType==type) close(w,g_);
        for(auto& s:skipped) if(s.until) s.until=clockMs+6000;
        trying=0; attempt=0;
    }
    // Rivals do not like Tommy hanging around. They look, then they show the
    // guns, and only then they use them. Walking off settles it every time.
    // Returns true while the corner has no eyes for anything else.
    bool resent(Native& w,Vec player,Corner& c,bool watched) {
        const Time dt=std::min<Time>(clockMs-c.nerveAt,900u);
        const bool first=!c.nerveAt;
        c.nerveAt=clockMs;
        if(first) return false;
        float nearest=1e9f; int who[2]={-1,-1}; float away[2]={1e9f,1e9f};
        for(int i=0;i<Corner::most;i++) {
            auto& m=c.m[i];
            if(!m.a.id.ptr || !w.live(m.a)) continue;
            const Vec d=w.position(m.a)-player;
            const float s=std::fabs(d.z)>2.2f?1e9f:std::sqrt(dot(d,d));
            nearest=std::min(nearest,s);
            if(s<away[0]) { away[1]=away[0]; who[1]=who[0]; away[0]=s; who[0]=i; }
            else if(s<away[1]) { away[1]=s; who[1]=i; }
        }
        if(c.mood==3) {
            const Actor hero=w.hero();
            if(!watched || nearest>50.f || !w.live(hero) || clockMs-c.moodAt>70000u) { c.mood=0; c.nerve=0; calm(w,c); return true; }
            for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) {
                m.hp=w.hp(m.a);
                if(!w.canAct(m.a) || w.engaged(m.a,hero)) continue;
                w.cancelMove(m.a); w.attack(m.a,hero); m.mark=hero;
            }
            return true;
        }
        if(watched && nearest<4.4f) c.nerve+=float(dt);
        else c.nerve=std::max(0.f,c.nerve-float(dt)*(nearest>13.f?2.5f:.8f));
        if(c.mood==2) {
            if(c.nerve<4200.f || !watched) { c.mood=0; calm(w,c); record("Gang life - rivals calmed down"); return true; }
            if(c.nerve>=13500.f) {
                c.mood=3; c.moodAt=clockMs;
                record("Gang life - rivals had enough, they attack the player");
                return true;
            }
            for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a) && w.canAct(m.a) && due(clockMs,m.next)) {
                m.next=clockMs+1500+rng.roll(1700);
                w.cancelMove(m.a); w.face(m.a,player); idle(m.a);
                if(!m.drawn) { w.draw(m.a); m.drawn=true; }
                if(rng.roll(3)==0) w.taunt(m.a,1300);
            }
            return true;
        }
        if(c.mood==0 && c.nerve>=2600.f) {
            c.mood=1;
            for(int i:who) if(i>=0 && !c.m[i].seated && w.canAct(c.m[i].a)) {
                auto& m=c.m[i];
                w.cancelMove(m.a); w.face(m.a,player); idle(m.a); w.acknowledge(m.a); w.taunt(m.a,1900);
                m.next=clockMs+4200;
            }
        }
        if(c.mood==1 && c.nerve<600.f) c.mood=0;
        if(c.mood==1 && c.nerve>=7600.f) {
            c.mood=2; c.moodAt=clockMs;
            handsOff(c);
            for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) { rise(w,m); m.next=clockMs+150+rng.roll(1100); m.here=true; m.away=false; }
            wchar_t text[80]{}; int n=0;
            const auto put=[&](const char* s) { while(*s && n<78) text[n++]=wchar_t(static_cast<unsigned char>(*s++)); };
            put(nameOf(c));
            put(" want you gone. Walk away or pay for it");
            notice(text);
            record("Gang life - rivals pulled their guns, warning the player");
            return true;
        }
        return false;
    }
    // v0.28. What they think of the player. Red Jacks and Nines are asked apart.
#ifdef WZ_III
    static int skinOf(const Corner& c) { return c.crew.skin+(c.crew.pedType==13 && ninesLeft()?int(c.seed>>9&1):0); }
    static const char* nameOf(const Corner& c) { return c.crew.pedType==13?(skinOf(c)==c.crew.skin?"Red Jacks":"Nines"):c.crew.name; }
#else
    static int skinOf(const Corner& c) { return c.crew.skin; }
    static const char* nameOf(const Corner& c) { return c.crew.name; }
#endif
    bool sees(Native& w,Vec player,const Actor& a,float r) {
        const Vec p=w.position(a);
        return square(p-player)<r*r && std::fabs(p.z-player.z)<5.f && w.visible(p+Vec{0,0,.6f},player+Vec{0,0,.6f});
    }
    // Returns true while the corner has no eyes for anything else.
    bool reacts(Native& w,Vec player,Corner& c) {
        const Feel f=feeling(c.crew.pedType,skinOf(c));
        if(c.mood==2 || c.mood==3) return resent(w,player,c,onFoot);
        if(c.mood==4 || f==Feel::Respected) return standBy(w,c);
        if(f==Feel::Disliked) return resent(w,player,c,onFoot);
#ifndef WZ_III
        // Once he runs a gang himself, even those who do not mind him keep an eye on him.
        if(f==Feel::Neutral && watchful) return resent(w,player,c,onFoot);
#endif
        c.nerve=0; c.nerveAt=clockMs;
        c.mood=0;
        if(f!=Feel::Hated || !onFoot || !due(clockMs,c.look)) return false;
        c.look=clockMs+300;
        for(const auto& m:c.m) if(m.a.id.ptr && w.live(m.a) && sees(w,player,m.a,26.f)) {
            // They know the face. No warning.
            c.mood=3; c.moodAt=clockMs; c.nerve=13500.f;
            handsOff(c);
            for(auto& o:c.m) if(o.a.id.ptr && w.live(o.a)) { rise(w,o); o.here=true; o.away=false; if(!o.drawn) { w.draw(o.a); o.drawn=true; } }
            char line[110];
            std::snprintf(line,sizeof(line),"Gang life - %s recognised the player, they attack",nameOf(c));
            record(line);
            return true;
        }
        return false;
    }
    // One of theirs is under fire. They step in, and go back when it is over.
    bool standBy(Native& w,Corner& c) {
        Actor foe{};
        if(due(clockMs,c.look)) {
            c.look=clockMs+350;
            if(w.assailant(c.crew.pedType,foe) && square(w.position(foe)-c.center)<34.f*34.f) {
                if(c.mood!=4) {
                    handsOff(c);
                    record("Gang life - they fight next to the player");
                    for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) { rise(w,m); m.here=true; m.away=false; m.next=clockMs+rng.roll(700); }
                }
                c.mood=4; c.moodAt=clockMs;
                for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a) && w.canAct(m.a) && due(clockMs,m.next)) {
                    m.hp=w.hp(m.a);
                    if(!m.drawn) { w.draw(m.a); m.drawn=true; }
                    if(w.hostile(m.a) && m.mark.id.ptr && w.live(m.mark)) continue;
                    w.cancelMove(m.a); w.attack(m.a,foe); m.mark=foe;
                }
            }
        }
        if(c.mood!=4) return false;
        for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) m.hp=w.hp(m.a);
        if(clockMs-c.moodAt>4500u) { c.mood=0; calm(w,c); }
        return true;
    }

    // ---- trouble ---------------------------------------------------------
    // The crew that lives here backs its own side. Everybody else clears off.
    void backUp(Native& w,Corner& c,const Fight& f) {
        const int side=f.actors[0].spec.type==c.crew.pedType?0:f.actors[f.side()].spec.type==c.crew.pedType?1:-1;
        if(side<0) return;
        const Vec front=f.rally[1-side];
        for(auto& m:c.m) {
            if(!m.a.id.ptr || !w.live(m.a) || !w.canAct(m.a) || !due(clockMs,m.next)) continue;
            m.next=clockMs+900+rng.roll(900);
            if(f.stage==Stage::Standoff) {
                w.cancelMove(m.a);
                m.here=true; m.away=false;
                w.face(m.a,front);
                idle(m.a);
                if(rng.roll(3)==0) w.taunt(m.a,1500);
                continue;
            }
            if(!m.drawn) { w.draw(m.a); m.drawn=true; m.next+=rng.roll(700); }
            int pick=-1;
            float best=34.f*34.f;
            const Vec p=w.position(m.a);
            for(int j=0;j<f.total();j++) {
                const auto& e=f.actors[j];
                if(!e.id.ptr || e.retreat || f.team(j)==side || !w.live(e)) continue;
                const Vec q=w.position(e);
                const float d=square(q-p);
                if(d<best && w.lane(p,q)) { best=d; pick=j; }
            }
            if(pick<0) continue;
            if(!w.engaged(m.a,f.actors[pick])) { w.cancelMove(m.a); w.attack(m.a,f.actors[pick]); }
            m.mark=f.actors[pick];
        }
    }
    void calm(Native& w,Corner& c) {
        c.fighting=false;
        for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a)) {
            w.cancelMove(m.a);
            if(m.drawn) { w.unarmed(m.a); m.drawn=false; }
            m.mark=Actor{};
            m.hp=w.hp(m.a);
            m.away=false; m.here=false;
            m.a.ordered=clockMs; m.a.movingUntil=clockMs+20000;
            w.walk(m.a,m.spot);
        }
    }
    void corner(Native& w,Vec player,Corner& c,const Fight* fight) {
        const float away2=square(player-c.center);
        if(away2>92.f*92.f) { close(w,c,0); return; }
        bool hurt=false;
        for(auto& m:c.m) {
            if(!m.a.id.ptr) continue;
            if(!w.live(m.a)) { hurt|=w.same(m.a); m.a=Actor{}; m.here=m.away=false; continue; }
            if(w.hp(m.a)<m.hp-1.f) hurt=true;
        }
        const float reach=fight?square(fight->center-c.center):1e9f;
        const bool ours=fight && (fight->actors[0].spec.type==c.crew.pedType ||
            fight->actors[fight->side()].spec.type==c.crew.pedType);
        if(fight && ours && reach<42.f*42.f && fight->stage!=Stage::Aftermath) {
            if(!c.fighting) { c.fighting=true; handsOff(c); for(auto& m:c.m) { rise(w,m); m.next=clockMs+rng.roll(1400); } }
            backUp(w,c,*fight);
            if(!c.present()) close(w,c,90000);
            return;
        }
        if(c.fighting) calm(w,c);
        else if(hurt && c.mood<3) {
            // Somebody attacked the corner. Guns out, then the game's own
            // gang behaviour decides whether they fight or scatter.
            for(auto& m:c.m) if(m.a.id.ptr && w.live(m.a) && !m.drawn) { w.draw(m.a); m.drawn=true; }
            record("Gang life - corner attacked");
            close(w,c,75000);
            return;
        }
        if(fight && reach<27.f*27.f && fight->stage==Stage::War) { close(w,c,45000); return; }
#ifndef WZ_III
        if(!fight && c.crew.pedType!=vercetti.pedType &&
           (manager.cfg.respect && sideOf(c.crew.pedType,c.crew.skin)>=0?reacts(w,player,c):watchful && resent(w,player,c,onFoot))) {
            if(!c.present()) close(w,c,75000);
            return;
        }
#else
        if(!fight && manager.cfg.respect && reacts(w,player,c)) {
            if(!c.present()) close(w,c,75000);
            return;
        }
#endif
        for(int i=0;i<c.wanted;i++) if(c.m[i].a.id.ptr) {
            Member& m=c.m[i];
            if(party.holds(m.a.id.ptr)) {
                // Afterwards he walks back to his place, however long it took.
                m.a.movingUntil=clockMs+16000; m.a.ordered=clockMs-1500u; m.next=clockMs+700+rng.roll(1400);
                c.turnover=std::max(c.turnover,clockMs+9000u);
                continue;
            }
            routine(w,player,c,i);
        }
        int here=0;
        for(const auto& m:c.m) here+=m.a.id.ptr && m.here;
        if(!c.props && !c.fighting && c.m[0].here && c.m[1].here) {
            c.props=true;
            fillHands(c);
        } else if(c.props && (!c.m[0].a.id.ptr || !c.m[1].a.id.ptr)) handsOff(c);
        // Fill the corner, then let people come and go.
        if(due(clockMs,c.arrive) && !fight) {
            c.arrive=clockMs+(c.full?2600u:260u);
            for(int i=0;i<c.wanted;i++) if(!c.m[i].a.id.ptr && square(c.m[i].spot)>.01f) {
                if(!join(w,player,c,i)) { c.arrive+=500; }
                break;
            }
        }
        int slots=0;
        for(int i=0;i<c.wanted;i++) slots+=square(c.m[i].spot)>.01f;
        if(!c.full && here>=std::min(3,slots)) {
            c.full=true;
            c.turnover=clockMs+24000+rng.roll(26000);
            char line[150];
            constexpr const char* what[]={"talking","party","card game","barrel","dealing"};
            std::snprintf(line,sizeof(line),"Gang life - %s corner, %s, %d of %d members at %.1f %.1f %.1f",
                c.crew.name,what[int(c.scene)],here,slots,c.center.x,c.center.y,c.center.z);
            record(line);
        }
        if(c.full && due(clockMs,c.turnover) && c.present()==slots && slots>=4) {
            // One of them heads off. Someone else drops by a little later.
            for(int k=0;k<8;k++) {
                Member& m=c.m[rng.roll(c.wanted)];
                if(!m.a.id.ptr || !m.here || m.seated || m.lookout || m.away) continue;
                leave(w,m);
                break;
            }
            c.turnover=clockMs+26000+rng.roll(30000);
            c.arrive=clockMs+7000+rng.roll(9000);
        }
    }
    // Only called while the spot is out of view.
    void furnish(const Corner& c) {
        auto& f=cornerSets[c.slot];
        f=Furnishing{};
        const Activity set=c.scene==Scene::Party?Activity::Party:c.scene==Scene::Cards?Activity::Cards:
            c.scene==Scene::Barrel?Activity::Barrel:Activity::Talk;
        if(set==Activity::Talk) return;
        f.center=c.center-Vec{0,0,1.02f}; f.axis=c.axis; f.born=clockMs; f.seed=c.seed; f.kind=set; f.active=true;
    }
    void fillHands(Corner& c) {
        const Actor pair[2]={c.m[0].a,c.m[1].a};
        Activity hand=Activity::Beer;
        switch(c.scene) {
            case Scene::Party: break;
            case Scene::Cards: hand=Activity::Cards; break;
            case Scene::Barrel: case Scene::Deal: hand=Activity::Smoke; break;
            case Scene::Circle: hand=(c.seed>>20)%3==0?Activity::Coffee:(c.seed>>20)%3==1?Activity::Beer:Activity::Smoke; break;
        }
        if(snacksHooked && manager.cfg.refreshments) cornerProps[c.slot].begin(pair,hand,0);
    }

    // ---- on the move -----------------------------------------------------
    static Vec rank(const Walkers& g,int i) {
        constexpr float back[]={0,1.15f,1.35f,2.5f},side[]={.35f,-.75f,1.05f,.05f};
        return g.dir*(-back[i])+across(g.dir)*side[i];
    }
    void march(Native& w,Walkers& g) {
        g.resting=false;
        g.leg=clockMs;
        for(int i=0;i<g.count;i++) if(g.m[i].a.id.ptr && w.canAct(g.m[i].a)) w.walk(g.m[i].a,g.to+rank(g,i));
    }
    bool setOut(Native& w,Vec player,Vec forward,Walkers& g,bool owned,bool home) {
        (void)home;
        Vec from{},to{};
        if(!pathForTwo(w,player,forward,walkTry,from,to)) return false;
        g.dir=unit(to-from); g.to=to;
        g.crew=passerby(from,rng,14,owned);
#ifndef WZ_III
        if(home) g.crew=vercetti;
#endif
        if(!g.crew.pedType) return false;
#ifndef WZ_III
        if(!manager.cfg.goons && g.crew.pedType==11) g.crew=diaz;
#endif
        const int side=rng.roll(2)<<8;
        const int size=std::min({3+rng.roll(2),Walkers::most,manager.cfg.lifeMembers-population()});
        if(size<2) return false;
        Spec s[Walkers::most]{};
        Vec p[Walkers::most]{};
        int n=0;
        for(int i=0;i<size;i++) {
            if(!dress(w,g.crew,i|side,true,s[n])) return false;
            p[n]=from+rank(g,i);
            if(!w.stand(p[n]) || std::fabs(p[n].z-from.z)>1.f || !unseen(w,player,p[n]) || (i && !w.lane(from,p[n]))) continue;
            ++n;
        }
        if(n<2) return false;
        for(int i=0;i<n;i++) if(enter(w,g.m[g.count],s[i],p[i])) ++g.count;
        if(g.count<2) { for(auto& m:g.m) leave(w,m); g.count=0; return false; }
        g.active=true;
        g.born=clockMs;
        march(w,g);
        char line[96];
        std::snprintf(line,sizeof(line),"Gang life - %s crew of %d walking",g.crew.name,g.count);
        record(line);
        return true;
    }
    void walk(Native& w,Vec player,Walkers& g,const Fight* fight) {
        int alive=0,lead=-1;
        bool hurt=false;
        for(int i=0;i<g.count;i++) {
            auto& m=g.m[i];
            if(!m.a.id.ptr) continue;
            if(!w.live(m.a)) { hurt|=w.same(m.a); m.a=Actor{}; continue; }
            hurt|=w.hp(m.a)<m.hp-1.f;
            if(lead<0) lead=i;
            ++alive;
        }
        if(alive<2 || hurt) { close(w,g); return; }
        const Vec p=w.position(g.m[lead].a);
        const float away2=square(p-player);
        if(away2>84.f*84.f || (clockMs-g.born>150000u && unseen(w,player,p)) ||
           (fight && square(fight->center-p)<32.f*32.f)) { close(w,g); return; }
        if(!w.canAct(g.m[lead].a)) return;
        if(!fight && onFoot && due(clockMs,g.look)) {
            g.look=clockMs+300;
            if(feeling(g.m[lead].a.spec.type,g.m[lead].a.spec.model)==Feel::Hated && sees(w,player,g.m[lead].a,22.f)) {
                const Actor hero=w.hero();
                for(auto& m:g.m) if(m.a.id.ptr && w.live(m.a) && w.canAct(m.a)) { w.cancelMove(m.a); w.draw(m.a); w.attack(m.a,hero); }
                record("Gang life - a walking crew recognised the player, they attack");
                close(w,g);
                return;
            }
        }
        bool dancing=false;
        for(const auto& m:g.m) dancing|=party.holds(m.a.id.ptr);
        if(dancing) { g.held=true; g.born=std::max(g.born,clockMs-60000u); return; }
        if(g.held) { g.held=false; march(w,g); return; }
        const Vec goal=g.to+rank(g,lead);
        const bool there=dot(p-goal,p-goal)<2.4f*2.4f;
        if(g.resting) { if(clockMs-g.leg<4200u) return; }
        else if(!there && clockMs-g.leg<17000u) return;
        else if(rng.roll(100)<34) {
            // Stop on the pavement for a word, then carry on.
            g.resting=true; g.leg=clockMs;
            for(int i=0;i<g.count;i++) if(g.m[i].a.id.ptr && w.live(g.m[i].a) && w.canAct(g.m[i].a)) {
                auto& o=g.m[i==lead?(lead+1)%g.count:lead];
                if(!o.a.id.ptr || !w.live(o.a)) continue;
                w.cancelMove(g.m[i].a);
                chat(g.m[i].a,o.a,5200);
            }
            return;
        }
        constexpr float turn[]={0,.6f,-.6f,1.57f,-1.57f,3.14f};
        for(float a:turn) {
            const Vec d=g.dir*std::cos(a)+across(g.dir)*std::sin(a);
            Vec q{};
            if(!w.node(g.to+d*(17.f+rng.jitter(3.f)),q,1) || !valid(q)) continue;
            const float len=dot(q-g.to,q-g.to);
            if(len<7.f*7.f || len>32.f*32.f || std::fabs(q.z-g.to.z)>2.6f || !w.lane(g.to+Vec{0,0,.4f},q+Vec{0,0,.4f})) continue;
            g.dir=unit(q-g.to); g.to=q;
            march(w,g);
            return;
        }
        close(w,g); // dead end: they split up
    }
    bool holds(void* p) const {
        for(const auto& c:corners) if(c.active) for(const auto& m:c.m) if(m.a.id.ptr==p) return true;
        for(const auto& g:walks) if(g.active) for(const auto& m:g.m) if(m.a.id.ptr==p) return true;
        return false;
    }
    // Called a few times a second while the street is live.
    int cap=9;                    // fewer hangouts while one of the gang's own places is running next to him
    void tick(Native& w,Vec player,Vec forward,const Fight* fight,int venue,bool owned,bool quiet) {
        const auto& cfg=manager.cfg;
#ifndef WZ_III
        watchful=cfg.warnings && owned;
#else
        watchful=cfg.respect && cfg.warnings;
#endif
        onFoot=w.playerOnFoot();
        if(!started) {
            started=true; rng.state=manager.rng.state*2654435761u|1u;
            nextSurvey=clockMs+600; nextWalk=clockMs+3500;
            for(int i=0;i<maxCorners;i++) corners[i].slot=i;
        }
        for(auto& c:corners) if(c.active) corner(w,player,c,fight);
        for(auto& g:walks) if(g.active) walk(w,player,g,fight);
        // An abandoned table or barrel is cleared once nobody is looking.
        for(int i=0;i<maxCorners;i++) if(!corners[i].active && cornerSets[i].active &&
            unseen(w,player,cornerSets[i].center+Vec{0,0,1},2.2f)) cornerSets[i]={};
        if(!quiet || manager.speed>24.f || !w.room(12)) return;
        if(due(clockMs,nextSurvey)) {
            nextSurvey=clockMs+240;
            Corner* open=nullptr;
            int busy=0;
            for(int i=0;i<maxCorners;i++) {
                auto& c=corners[i];
                busy+=c.active;
                bool vacant=!c.active;
                vacant=vacant && !cornerSets[i].active;
                if(vacant && !open) open=&c;
            }
            if(open && busy<std::min(cfg.corners,cap) && cfg.lifeMembers-population()>=3) {
                Site s{};
                const int count=10+landmarkCount;
                bool usable=site(w,player,forward,probe,venue,owned,s) && !skip(s.key);
                for(auto& c:corners) if(c.active && c.key==s.key) usable=false;
#ifndef WZ_III
                // Rivals do not hang out next to one of his businesses, and his own
                // men are already at work there.
                const bool his=s.crew.pedType==vercetti.pedType;
                if(venue>=0 && (!his || cfg.crew>0) && square(s.p-venues[venue].front)<62.f*62.f) usable=false;
                if(his) {
                    s.size=std::min(s.size,3);
                    for(auto& c:corners) if(c.active && c.crew.pedType==vercetti.pedType) usable=false;
                }
#endif
#ifndef WZ_III
                if(!cfg.goons && s.crew.pedType==11) s.crew=diaz;
#endif
                if(usable) {
                    if(trying!=s.key) { trying=s.key; attempt=0; }
                    const int slot=open->slot;
                    Spec any{};
                    // Models first, so the geometry checks are not wasted.
                    const bool ready=dress(w,s.crew,int(s.seed>>9&1)<<8,attempt%3==0,any);
                    if(ready) { blank(*open); open->slot=slot; }
                    if(ready && survey(w,player,s,*open)) {
                        open->active=true;
                        open->born=open->arrive=clockMs;
                        furnish(*open);
                        attempt=0; probe=0;
                        return;
                    }
                    if(ready) { blank(*open); open->slot=slot; }
                    if(++attempt<(ready?6:14)) return;
                    avoid(s.key,ready?22000:9000);
                    attempt=0;
                }
                if(++probe>=count) { probe=0; nextSurvey=clockMs+1500; }
            }
        }
        if(due(clockMs,nextWalk)) {
            nextWalk=clockMs+420;
            int busy=0;
            Walkers* open=nullptr;
            for(auto& g:walks) { busy+=g.active; if(!g.active && !open) open=&g; }
            if(open && busy<cfg.walkers && !(venue>=0 && cfg.crew>0)) {
                Walkers g{};
                if(setOut(w,player,forward,g,owned,venue>=0)) { *open=g; walkTry=0; nextWalk=clockMs+18000+rng.roll(16000); }
                else if(++walkTry>=20) { walkTry=0; nextWalk=clockMs+7000; }
            }
        }
    }
};
