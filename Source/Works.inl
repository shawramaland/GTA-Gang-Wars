// v0.12. Runs the working day. A layout is found once per business and kept for
// the session, so the guards, the cars and every man are where you left them.
struct Bay { Vec pos{},fwd{}; bool ok=false; };
struct Layout {
    bool started=false,done=false,guarded=false;
    Vec hub{},out{};              // the doorway and the way out of it
    Bay bay[2]{};
    Vec pile{},pile2{},bench{},tools{},film{};
    Vec pileAxis{},pile2Axis{},benchAxis{},toolsAxis{},filmAxis{};
    bool hasPile=false,hasPile2=false,hasBench=false,hasTools=false,hasFilm=false;
    Vec spot[8]{},look[8]{},alt[8]{};
    bool ok[8]{};
    Vec guard[2]{},guardOut{};
    float line=0;                 // guards and ropes, metres out from the marker
    Time retry=0;
    struct { Identity id{}; int model=0; } left[2]{}; // vehicles still standing here from the last visit
};
inline Layout layouts[venueCount+operationCount]{};
struct Hand {
    Actor a{};
    Vec goal{};
    float hp=0;
    Time until=0,ordered=0,limit=0;
    int phase=0,fails=0,crowded=0;
    bool here=false,moving=false;
};
struct Parked { Identity id{}; int model=0; Vec pos{},fwd{}; float half=2.5f,wide=1.f; int busy=0; Time next=0,asked=0; };
struct Works {
    static constexpr int most=8;
    int site=-1,limit=0;
    const Plan* plan=nullptr;
    Hand hands[most]{};
    Crew crew=vercetti;           // who works here
    Time loiter=0,loiterAt=0;     // how long somebody they do not like has been standing there
    bool torched=false,grudge=false; // the player burnt or took what stood here
    Parked cars[2]{};
    Time next=0,arrive=0,paused=0,notice=0,reported=0;
    Random rng{};
    bool told=false;
    Vec seen{},push{};            // where the player was, and how fast he moves
    Time seenAt=0;

    static constexpr float bayHalf=2.85f,bayWide=1.18f;
    static bool hidden(Native& w,Vec player,Vec p,float r) { return w.faded() || GangLife::unseen(w,player,p,r); }

    // ---- layout ----------------------------------------------------------
    static float toBay(const Bay& b,Vec p) {
        const Vec d=p-b.pos;
        const float x=std::max(0.f,std::fabs(dot(d,across(b.fwd)))-bayWide),y=std::max(0.f,std::fabs(dot(d,b.fwd))-bayHalf);
        return std::sqrt(x*x+y*y);
    }
    // One guard on each side of the door, on the same line, back to the wall.
    static void findPosts(Native& w,int which,Layout& l) {
        const auto& v=placeOf(which);
        if(const Plan* set=planFor(which)) {
            Vec p[2]={set->guard[0].at(set->guardZ),set->guard[1].at(set->guardZ)};
            if(!w.ground(p[0]) || !w.ground(p[1]) || !valid(p[0]) || !valid(p[1])) return; // not loaded yet
            l.guard[0]=p[0]; l.guard[1]=p[1]; l.guardOut=set->guard[0].dx || set->guard[0].dy?set->guard[0].way():l.out;
            l.line=.9f; l.guarded=true;
            return;
        }
        const Vec side=across(v.out);
        for(float along:{2.1f,2.5f,1.8f,2.9f,3.4f,4.0f}) for(int plain=0;plain<2;plain++) {
            float depth=99.f;
            for(float s:{1.f,-1.f}) for(float d=.4f;d<=6.4f && !plain;d+=.4f) {
                const Vec from=v.front+side*(s*along)+v.out*.4f;
                if(!w.visible(from,from-v.out*d)) { depth=std::min(depth,d); break; }
            }
            const float y=depth>90.f?.6f:.4f-depth+.85f;
            Vec p[2]={v.front+side*along+v.out*y,v.front-side*along+v.out*y};
            if(!w.floor(p[0]) || !w.floor(p[1]) || !valid(p[0]) || !valid(p[1]) ||
               std::fabs(p[0].z-v.front.z)>2.1f || std::fabs(p[1].z-v.front.z)>2.1f) continue;
            const Vec door=v.front+v.out*(std::max(y,0.f)+.9f)+Vec{0,0,.4f};
            if(!w.visible(door,p[0]+v.out*.5f+Vec{0,0,.4f}) || !w.visible(door,p[1]+v.out*.5f+Vec{0,0,.4f})) continue;
            l.guard[0]=p[0]; l.guard[1]=p[1]; l.guardOut=v.out; l.line=y; l.guarded=true;
            char text[170];
            std::snprintf(text,sizeof(text),"Guard posts - %s, %.1f m each side of the door, %s, %.1f %.1f and %.1f %.1f",
                v.name,along,depth>90.f?"no wall behind":"against the wall",p[0].x,p[0].y,p[1].x,p[1].y);
            record(text);
            return;
        }
    }
    static Layout& layoutOf(Native& w,int which) {
        Layout& l=layouts[which>0?which:0];
        if(!l.started) {
            l.started=true;
            l.hub=placeOf(which).front; l.out=placeOf(which).out;
            if(const Plan* set=planFor(which)) { l.hub=set->door.at(set->guardZ); l.out=set->door.way(); }
        }
        if(which<venueCount && !l.guarded && due(clockMs,l.retry)) { findPosts(w,which,l); if(!l.guarded) l.retry=clockMs+1500; }
        return l;
    }
    // Put everything where the plan says. Returns true once the floor is there.
    bool arrange(Native& w,Layout& l) {
        if(l.done) return true;
        if(!due(clockMs,l.retry)) return false;
        l.retry=clockMs+900;
        const Plan& p=*plan;
        int missing=0;
        const auto put=[&](const Mark& m,Vec& at,Vec& axis) {
            if(!m.set()) return false;
            at=m.at(p.z); axis=m.way();
            if(!w.ground(at) || !valid(at) || std::fabs(at.z-p.z)>1.3f) { ++missing; return false; }
            return true;
        };
        for(int b=0;b<p.cars;b++) l.bay[b].ok=put(p.bay[b],l.bay[b].pos,l.bay[b].fwd);
        l.hasPile=put(p.pile,l.pile,l.pileAxis);
        l.hasPile2=put(p.pile2,l.pile2,l.pile2Axis);
        l.hasBench=put(p.bench,l.bench,l.benchAxis);
        l.hasTools=put(p.tools,l.tools,l.toolsAxis);
        l.hasFilm=put(p.film,l.film,l.filmAxis);
        int good=0;
        for(int i=0;i<p.size;i++) { place(w,l,i); good+=l.ok[i]; }
        if(missing || good*3<p.size*2) return false;   // the block is still streaming in
        char text[170];
        std::snprintf(text,sizeof(text),"%s - %s, %s, %s: %d vehicles, %d of %d jobs, %d men at a time",site<venueCount?"Business":"Operation",placeOf(site).name,crew.name,workName(site),
            int(l.bay[0].ok)+int(l.bay[1].ok),good,p.size,limit);
        record(text);
        l.done=true;
        return true;
    }
    int nth(int i) const {
        int n=0;
        for(int k=0;k<i;k++) n+=plan->duty[k].role==plan->duty[i].role && plan->duty[k].bay==plan->duty[i].bay;
        return n;
    }
    void place(Native& w,Layout& l,int i) {
        const Plan& p=*plan;
        const Duty& d=p.duty[i];
        const int k=nth(i);
        Vec& s=l.spot[i];
        l.ok[i]=false;
        switch(d.role) {
            case Role::Engine: case Role::Wash: l.ok[i]=l.bay[d.bay].ok; return;
            case Role::Carry:
                if(!l.hasPile) return;
                l.alt[i]=l.pile+l.pileAxis*.74f+across(l.pileAxis)*(.55f*float(k%3-1));
                l.ok[i]=w.floor(l.alt[i]) && (l.hasPile2 || l.bay[p.cargo?0:d.bay].ok);
                return;
            case Role::Count:
                if(!l.hasBench) return;
                s=l.bench+l.benchAxis*(k%2?-.70f:.70f)+across(l.benchAxis)*(k%2?.25f:-.25f);
                l.look[i]=s+l.benchAxis*(k%2?1.f:-1.f);
                l.ok[i]=w.floor(s);
                return;
            case Role::Run:
                if(!l.hasBench) return;
                s=l.bench+across(l.benchAxis)*1.25f;
                l.look[i]=l.bench; l.alt[i]=d.alt.at(p.z);
                l.ok[i]=w.floor(s) && w.floor(l.alt[i]) && w.visible(s,l.alt[i]);
                return;
            case Role::Film:
                if(!l.hasFilm) return;
                s=l.film+l.filmAxis*.52f;
                l.look[i]=l.film; l.ok[i]=w.floor(s);
                return;
            default:
                if(!d.spot.set()) return;
                s=d.spot.at(p.z);
                l.ok[i]=w.floor(s) && valid(s) && std::fabs(s.z-p.z)<1.3f;
                l.look[i]=s+Vec{d.spot.dx,d.spot.dy,0};
                if(d.role==Role::Roam) { l.alt[i]=d.alt.at(p.z); l.ok[i]=l.ok[i] && w.floor(l.alt[i]); }
                return;
        }
    }
    void furnish(const Layout& l) {
        for(auto& g:pieces) g=Setpiece{};
        const int area=placeOf(site).area;
        const Vec down{0,0,1.02f};
        int n=0;
        const auto put=[&](bool on,Prop k,Vec at,Vec axis,Goods g=Goods::None,float span=0) {
            if(!on || n>=maxPieces) return;
            auto& q=pieces[n++];
            q.kind=k; q.goods=g; q.ground=at-down; q.axis=axis; q.area=area; q.seed=unsigned(site*977+n*131); q.span=span;
        };
        put(l.hasPile,Prop::Pile,l.pile,l.pileAxis,plan->goods);
        put(l.hasPile2,Prop::Pile,l.pile2,l.pile2Axis,plan->goods);
        put(l.hasBench,Prop::Bench,l.bench,l.benchAxis,plan->goods);
        put(l.hasTools,Prop::Tools,l.tools,l.toolsAxis);
        put(l.hasFilm,Prop::Camera,l.film,l.filmAxis);
        if(plan->ropes && l.guarded) {
            Vec door=(l.guard[0]+l.guard[1])*.5f;
            put(true,Prop::Ropes,door,l.out,Goods::None,1.45f);
        }
        for(int b=0;b<2;b++) for(int i=0;i<plan->size;i++) if(plan->duty[i].role==Role::Wash && plan->duty[i].bay==b && l.bay[b].ok) {
            put(true,Prop::Bucket,l.bay[b].pos+across(l.bay[b].fwd)*(bayWide+1.15f)-l.bay[b].fwd*1.9f,l.bay[b].fwd);
            break;
        }
    }

    // ---- vehicles --------------------------------------------------------
    void vehicles(Native& w,Vec player,Layout& l) {
        for(int b=0;b<plan->cars;b++) {
            auto& c=cars[b];
            if(c.id.ptr) {
                Vec p{},f{};
                const bool there=workshop.look(c.id,c.model,p,f);
                if(there && square(p-c.pos)<1.1f*1.1f) continue;
                // Somebody took it, or it blew up. The men on it move on.
                if(rival() && square(player-c.pos)<70.f*70.f && workshop.wronged(c.id,c.model,w.hero().id.ptr)) torched=grudge=true;
                workshop.hood(c.id,false);
                workshop.handBack(c.id,c.model);
                for(int i=0;i<limit;i++) if(!grudge && onCar(i) && plan->duty[i].bay==b) leave(w,i);   // or he joins the others in a moment
                c=Parked{};
                c.next=clockMs+75000;
                record("Business vehicle gone - bay empty for a while");
                continue;
            }
            if(!l.bay[b].ok || !manager.cfg.businessCars || !due(clockMs,c.next)) continue;
            c.next=clockMs+500;
            const float bayHalf=plan->bikes?1.15f:Works::bayHalf,bayWide=plan->bikes?.42f:Works::bayWide;
            if(toBay(l.bay[b],player)<(w.faded()?1.3f:3.f) || !spaceForCar()) continue;
            int model=0;
            for(int k=0;k<3 && !model;k++) if(w.inspect(plan->models[(k+b)%3]).loaded()) model=plan->models[(k+b)%3];
#ifdef WZ_III
            // The car the plan wants gets a few seconds to load before another
            // one that happens to be there takes its place.
            if(model!=plan->models[b%3]) {
                wantModel(w,plan->models[b%3],true,true);
                if(!c.asked) c.asked=clockMs;
                if(clockMs-c.asked<5000u) continue;
            }
            c.asked=0;
#endif
            if(!model) { wantModel(w,plan->models[b%3],true,true); continue; }
            if(!hidden(w,player,l.bay[b].pos,3.5f)) continue;
            const Vec f=l.bay[b].fwd,s=across(f);
            bool clear=true;
            Vec at{},to{};
            for(float y:{-1.f,0.f,1.f}) for(float x:{-.8f,.8f}) { Vec q=l.bay[b].pos+f*(y*bayHalf*.85f)+s*(x*bayWide); clear=clear && w.standBy(q,nullptr); }
            if(!clear) {
                auto& old=l.left[b];
                if(workshop.look(old.id,old.model,at,to) && square(at-l.bay[b].pos)<4.f*4.f) {
                    workshop.remove(old.id,old.model); // ours, from last time
                    old.id={};
                    continue;
                }
                if(++c.busy<14) continue;
                // The game, or Tommy, has left a vehicle here. Try again later.
                c.busy=0; c.next=clockMs+20000;
                record("Business bay taken by another vehicle");
                continue;
            }
            c.id=workshop.create(w,model,l.bay[b].pos-Vec{0,0,1.02f},f);
            if(!c.id.ptr) { c.next=clockMs+5000; continue; }
            c.model=model; c.pos=l.bay[b].pos; c.fwd=f;
            Vec p{},g{};
            if(workshop.look(c.id,model,p,g)) { c.pos=p; c.fwd=unit(g); }
            workshop.size(model,c.half,c.wide);
            if(plan->bikes) { c.half=1.1f; c.wide=.34f; }
            const bool up=plan->hood && workshop.hood(c.id,true);
            char text[150];
            std::snprintf(text,sizeof(text),"Business vehicle ready - %s, model %d at %.1f %.1f%s",placeOf(site).name,model,c.pos.x,c.pos.y,
                up?", hood up":plan->hood?", hood stays shut":"");
            record(text);
        }
    }
    bool onCar(int i) const { const Role r=plan->duty[i].role; return r==Role::Engine || r==Role::Wash; }
    bool usable(const Layout& l,int i) const {
        if(!l.ok[i]) return false;
        const Duty d=plan->duty[i];
        if(onCar(i)) return cars[d.bay].id.ptr!=nullptr;
        if(d.role==Role::Carry && plan->cargo && !l.hasPile2) return cars[0].id.ptr!=nullptr;
        if(d.role==Role::Carry && plan->goods==Goods::Tyre) return cars[d.bay].id.ptr || cars[0].id.ptr;
        return true;
    }
    // Where he works, and what he looks at.
    void station(const Layout& l,int i,Vec& at,Vec& look) const {
        const Duty d=plan->duty[i];
        if(onCar(i)) {
            const auto& c=cars[d.bay];
            at=besideCar(c.pos,c.fwd,c.half,c.wide,d.role,nth(i));
            look=d.role==Role::Engine?c.pos+c.fwd*(plan->bikes?.05f:c.half-.85f):at+(c.pos-at)-c.fwd*dot(c.pos-at,c.fwd);
            at.z=l.bay[d.bay].pos.z;
        } else if(d.role==Role::Carry) { at=l.alt[i]; look=l.pile; }
        else { at=l.spot[i]; look=l.look[i]; }
    }
    void dropOff(const Layout& l,int i,Vec& at,Vec& look) const {
        const int k=nth(i);
        if(l.hasPile2) { at=l.pile2+l.pile2Axis*.74f+across(l.pile2Axis)*(.55f*float(k%3-1)); look=l.pile2; return; }
        int b=plan->cargo?0:plan->duty[i].bay;
        if(!cars[b].id.ptr) b=0;
        const auto& c=cars[b];
        if(plan->cargo) { at=besideCar(c.pos,c.fwd,c.half,c.wide,Role::Carry,k); look=at+c.fwd; }
        else { at=c.pos+across(c.fwd)*(c.wide+.70f)+c.fwd*(c.half*.52f+.3f); look=c.pos+c.fwd*(c.half*.52f+.3f); }
        at.z=l.bay[b].pos.z;
    }

    // ---- men -------------------------------------------------------------
    bool rival() const { return crew.pedType!=vercetti.pedType; }
    // Somebody laid hands on their business: all of them, at once.
    void angry(Native& w,const char* why) {
        const Actor hero=w.hero();
        for(int i=0;i<most;i++) if(hands[i].a.id.ptr && w.live(hands[i].a)) { w.cancelMove(hands[i].a); w.draw(hands[i].a); w.attack(hands[i].a,hero); }
        for(int i=0;i<most;i++) leave(w,i);
        paused=clockMs+60000;
        record(why);
    }
    // v0.28. Friends may look around. Others are told once, and enemies not at all.
    bool unwelcome(Native& w,Vec player) {
        const Feel f=feeling(crew.pedType,crew.skin);
        if(f>=Feel::Neutral || !w.playerOnFoot()) { loiter=0; return false; }
        float best=1e9f; int who=-1;
        for(int i=0;i<most;i++) if(hands[i].a.id.ptr && w.live(hands[i].a)) {
            const float d=square(w.position(hands[i].a)-player);
            if(d<best) { best=d; who=i; }
        }
        if(who<0) return false;
        const Vec p=w.position(hands[who].a);
        const bool seen_=std::fabs(p.z-player.z)<4.f && w.visible(p+Vec{0,0,.6f},player+Vec{0,0,.6f});
        if(f==Feel::Hated) {
            if(best>24.f*24.f || !seen_) return false;
            angry(w,"Operation - they know the player, they attack");
            paused=clockMs+120000;
            return true;
        }
        const Time dt=std::min<Time>(clockMs-loiterAt,500u),before=loiter;
        loiterAt=clockMs;
        if(best<8.f*8.f && seen_) loiter+=dt; else loiter=loiter>dt/2?loiter-dt/2:0;
        if(before<2600u && loiter>=2600u) {
            wchar_t text[96]{}; int n=0;
            for(const char* s:{crew.name,": this is their place. Keep walking"}) while(*s && n<94) text[n++]=wchar_t(static_cast<unsigned char>(*s++));
            ::notice(text);
            w.cancelMove(hands[who].a); w.face(hands[who].a,player); w.taunt(hands[who].a,1800);
        }
        if(loiter<8000) return false;
        loiter=0;
        angry(w,"Operation - the player stayed too long, they attack");
        paused=clockMs+120000;
        return true;
    }
    int working() const { int n=0; for(const auto& h:hands) n+=h.a.id.ptr!=nullptr; return n; }
    void leave(Native& w,int i) {
        auto& h=hands[i];
        labor[i]=Labor{};
        if(h.a.id.ptr && w.live(h.a) && !w.hostile(h.a)) w.standDown(h.a);
        h=Hand{};
    }
    void settle(Native& w,int i,Vec look) {
        auto& h=hands[i];
        if(w.walking(h.a)) w.cancelMove(h.a);
        h.here=true; h.moving=false; h.fails=0;
        w.face(h.a,look);
        w.stay(h.a);
    }
    void go(Native& w,int i,Vec p) {
        auto& h=hands[i];
        h.goal=p; h.moving=true; h.here=false; h.ordered=clockMs;
        const Vec d=p-w.position(h.a);
        h.limit=clockMs+Time(std::sqrt(square(d))*1150.f)+7000u;
        w.walk(h.a,p);
    }
    // 0 on the way, 1 arrived, -1 gave up
    int travel(Native& w,int i) {
        auto& h=hands[i];
        const Vec d=w.position(h.a)-h.goal;
        const float off=dot(d,d);
        const bool walking=w.walking(h.a);
        if(off<.55f*.55f || (!walking && clockMs-h.ordered>900 && off<1.15f*1.15f)) return 1;
        if(due(clockMs,h.limit)) return -1;
        if(!walking && clockMs-h.ordered>1500) {
            if(++h.fails>4) return -1;
            h.ordered=clockMs;
            w.walk(h.a,h.goal);
        }
        return 0;
    }
    bool join(Native& w,Vec player,const Layout& l,int i) {
        const bool ask=true;
        int skin=crew.skin+(i&1),other=crew.skin+((i+1)&1);
#ifdef WZ_III
        if(crew.pedType==13) skin=other=crew.skin;         // D-Ice's men: Red Jacks only
#else
        if(crew.pedType==11) {
            int two[2];
            if(!w.outfits(two,ask)) return false;
            skin=two[i&1]; other=two[(i+1)&1];
        } else if(crew.pedType==13) {
            const int bar=w.barGuy(i/3,ask);
            if(bar && i%3==2) skin=bar;
        }
#endif
        const bool gun=wantModel(w,w.weaponModel(pistol),ask,true),mine=wantModel(w,skin,ask,true),spare=wantModel(w,other,ask,true);
        if(!gun || (!mine && !spare) || !w.room(14)) return false;
        Vec at{},look{};
        station(l,i,at,look);
        Vec from=at;
        const int area=placeOf(site).area;
        // Someone else may be standing there for a moment.
        const void* ride=onCar(i)?cars[plan->duty[i].bay].id.ptr:nullptr;
        if(!w.standBy(from,const_cast<void*>(ride))) return false;
        bool direct=hidden(w,player,from,1.15f) && square(from-player)>2.5f*2.5f;
        if(!direct) {
            bool found=false;
            for(int k=0;k<5 && !found;k++) {
                const float a=float(rng.roll(628))*.01f;
                from=at+Vec{std::cos(a),std::sin(a),0}*((area?4.f:9.f)+float(k)*(area?2.f:3.4f));
                if(!area && !w.node(from,from,1)) continue;
                found=w.standBy(from,nullptr) && valid(from) && std::fabs(from.z-at.z)<1.8f && square(from-player)>6.f*6.f &&
                    hidden(w,player,from,1.15f) && w.visible(from+Vec{0,0,.3f},at+Vec{0,0,.3f});
            }
            if(!found) return false;
        }
        auto& h=hands[i];
        h=Hand{};
        h.a.spec={crew.pedType,mine?skin:other,pistol};
        h.a.id=w.spawn(h.a.spec,from);
        if(!h.a.id.ptr || !w.live(h.a)) { if(h.a.id.ptr) w.undo(h.a); h=Hand{}; return false; }
        w.assignArea(h.a,area);
        w.equip(h.a);
        w.unarmed(h.a);
        h.hp=w.hp(h.a);
        auto& r=labor[i];
        r=Labor{};
        r.actor=h.a; r.clump=field<void*>(h.a.id.ptr,0x4C); r.area=area; r.side=i&1; r.seed=unsigned(i*37+site*11);
        if(direct) { settle(w,i,look); h.phase=0; h.until=clockMs+200+rng.roll(1500); begin(w,l,i); }
        else { h.phase=-1; go(w,i,at); }
        return true;
    }
    // At his post, start of the routine.
    void begin(Native& w,const Layout& l,int i) {
        auto& h=hands[i];
        auto& r=labor[i];
        Vec at{},look{};
        station(l,i,at,look);
        settle(w,i,look);
        h.phase=1;
        const int area=placeOf(site).area;
        switch(plan->duty[i].role) {
            case Role::Engine: r.order(Act::Repair,clockMs); h.until=clockMs+9000+rng.roll(9000); break;
            case Role::Wash: r.order(Act::Polish,clockMs); h.until=clockMs+6500+rng.roll(5000); break;
            case Role::Carry: r.load=Goods::None; r.order(Act::Lift,clockMs); h.until=clockMs+liftTime; break;
            case Role::Run: r.load=Goods::None; r.order(Act::Give,clockMs); h.until=clockMs+1100; break;
            case Role::Count: r.order(Act::Count,clockMs); h.until=clockMs+11000+rng.roll(12000); break;
            case Role::Clip: r.order(Act::Write,clockMs); h.until=clockMs+6000+rng.roll(6000); break;
            case Role::Film: r.order(Act::Film,clockMs); h.until=clockMs+14000+rng.roll(14000); break;
            case Role::Bouncer: r.order(Act::Guard,clockMs); h.until=clockMs+5000+rng.roll(6000); break;
            case Role::Smoke: case Role::Drink: case Role::Coffee:
                r.serve=plan->duty[i].role==Role::Smoke?Activity::Smoke:plan->duty[i].role==Role::Coffee?Activity::Coffee:
                    area || classy(site)?Activity::Cocktail:Activity::Beer;
                if(manager.cfg.refreshments) r.order(Act::Serve,clockMs);
                h.until=clockMs+5000+rng.roll(6000);
                break;
            case Role::Roam: r.order(Act::None,clockMs); h.until=clockMs+2600+rng.roll(4200); break;
        }
    }
    // Would this walk cut across the way in and out?
    static bool crosses(const Layout& l,Vec a,Vec b) {
        for(int k=0;k<operationCount;k++) if(&l==&layouts[venueCount+k]) return false;   // nobody's front door
        const Vec side=across(l.out);
        const float p=dot(a-l.hub,side),q=dot(b-l.hub,side);
        if(p*q>=0) return false;
        const float along=dot(a+(b-a)*(p/(p-q))-l.hub,l.out);
        return along>-13.f && along<11.f;
    }
    void routine(Native& w,Vec player,const Layout& l,int i) {
        auto& h=hands[i];
        auto& r=labor[i];
        if(!w.canAct(h.a) || w.hostile(h.a)) { r.order(Act::None,clockMs); return; }
        const Role role=plan->duty[i].role;
        Vec at{},look{};
        station(l,i,at,look);
        if(h.moving) {
            const int got=travel(w,i);
            if(!got) return;
            if(got<0) { leave(w,i); arrive=clockMs+6000; return; }  // blocked: he leaves, someone else comes
            h.moving=false;
            if(h.phase<=0) { begin(w,l,i); return; }
        }
        if(h.phase==1 && h.here) {
            const Vec d=w.position(h.a)-at;
            if(dot(d,d)>1.5f*1.5f) { r.order(Act::None,clockMs); h.phase=0; go(w,i,at); return; }
        }
        // Things that happen in the middle of a lift.
        if((role==Role::Carry || role==Role::Run) && !h.moving) {
            const bool taking=h.phase==1;
            const Goods what=role==Role::Run?Goods::Bag:plan->goods;
            const Time mid=role==Role::Run?500u:liftTime/2;
            if(taking && r.load==Goods::None && clockMs-r.since>=mid) { r.load=what; r.seed+=5; }
            if(h.phase==3 && r.load!=Goods::None && clockMs-r.since>=mid) r.load=Goods::None;
        }
        if(h.phase==2 || h.phase==4 || h.phase==6) {
            // Just arrived with something, or to fetch something.
            Vec to{},face{};
            if(role==Role::Carry) dropOff(l,i,to,face);
            else if(role==Role::Run) face=l.alt[i]+(l.alt[i]-l.hub);
            else if(role==Role::Clip) face=h.goal+(l.bay[0].ok?l.bay[0].pos-h.goal:l.hub-h.goal);
            else if(role==Role::Roam) face=h.goal+(h.goal-at);
            else face=l.tools;
            settle(w,i,face);
            ++h.phase;
            if(role==Role::Carry) { r.order(Act::Lift,clockMs); r.since=clockMs; h.until=clockMs+liftTime; }
            else if(role==Role::Run) { r.order(Act::Give,clockMs); r.since=clockMs; h.until=clockMs+1400; }
            else if(role==Role::Clip) { r.order(Act::Write,clockMs); h.until=clockMs+6000+rng.roll(6000); }
            else if(role==Role::Roam) { h.until=clockMs+3000+rng.roll(5200); }
            else { r.order(Act::Lift,clockMs); r.since=clockMs; h.until=clockMs+liftTime; }
            return;
        }
        // Tommy is walking into him: a step to the side, back a moment later.
        const Vec gap=w.position(h.a)-player;
        const bool pushing=h.here && dot(gap,gap)<1.05f*1.05f && std::fabs(gap.z)<1.2f && dot(push,push)>.7f*.7f && dot(push,gap)>0;
        h.crowded=pushing?h.crowded+1:0;
        if(h.crowded>=2 && !h.moving) {
            const Vec f=unit(push),s=across(f)*(dot(gap,across(f))<0?-1.f:1.f);
            for(float t:{1.35f,-1.35f}) {
                Vec q=w.position(h.a)+s*t;
                if(!w.standBy(q,nullptr) || !w.visible(w.position(h.a),q)) continue;
                r.load=Goods::None; r.order(Act::None,clockMs);
                h.crowded=0; h.phase=10; h.until=clockMs+3200; go(w,i,q);
                return;
            }
        }
        if(!due(clockMs,h.until)) return;
        if(h.phase==10) { h.phase=0; go(w,i,at); return; }
        if(due(clockMs,notice) && square(player-w.position(h.a))<4.6f*4.6f && role!=Role::Carry) {
            notice=clockMs+5200+rng.roll(5200);
            w.acknowledge(h.a);
        }
        const int dice=rng.roll(100);
        switch(role) {
            case Role::Engine:
                if(h.phase==1 && dice<40 && l.hasTools && !(plan->bikes && plan->duty[i].bay) && !crosses(l,at,l.tools)) {
                    const Vec t=l.tools+l.toolsAxis*.86f+across(l.toolsAxis)*(.32f*float(i%3-1));
                    r.order(Act::None,clockMs); h.phase=2; go(w,i,t);
                } else if(h.phase==1 && dice<70) { r.order(Act::Brow,clockMs); h.phase=7; h.until=clockMs+1900; }
                else if(h.phase==1) { r.order(Act::None,clockMs); w.taunt(h.a,2600); h.phase=7; h.until=clockMs+3000; }
                else { r.order(Act::None,clockMs); if(h.phase==3) { h.phase=0; go(w,i,at); } else begin(w,l,i); }
                break;
            case Role::Wash:
                if(h.phase==1 && dice<62) {
                    // Along the car, always on his own side of it.
                    const auto& c=cars[plan->duty[i].bay];
                    Vec q=at+c.fwd*(float(rng.roll(3)-1)*std::min(1.2f,c.half*.5f));
                    r.order(Act::None,clockMs); h.phase=8; go(w,i,q);
                } else if(h.phase==8) {
                    const auto& c=cars[plan->duty[i].bay];
                    settle(w,i,w.position(h.a)+(c.pos-at)-c.fwd*dot(c.pos-at,c.fwd));
                    r.order(Act::Polish,clockMs); h.phase=9; h.until=clockMs+6000+rng.roll(5000);
                } else if(h.phase==9 || h.phase==1) { r.order(Act::None,clockMs); r.order(Act::Brow,clockMs); h.phase=7; h.until=clockMs+1800; }
                else { r.order(Act::None,clockMs); h.phase=0; go(w,i,at); }
                break;
            case Role::Carry:
                if(h.phase==1) { r.load=plan->goods; Vec to{},f{}; dropOff(l,i,to,f); r.order(Act::Haul,clockMs); h.phase=2; go(w,i,to); }
                else { r.load=Goods::None; r.order(Act::None,clockMs); h.phase=0; go(w,i,at); }
                break;
            case Role::Run:
                if(h.phase==1) { r.load=Goods::Bag; r.order(Act::Haul,clockMs); h.phase=2; go(w,i,l.alt[i]); }
                else if(h.phase==3) { r.load=Goods::None; r.order(Act::None,clockMs); w.taunt(h.a,2200); h.phase=5; h.until=clockMs+2600+rng.roll(5200); }
                else { h.phase=0; go(w,i,at); }
                break;
            case Role::Count:
                if(h.phase==1) { r.order(dice<55?Act::Brow:Act::None,clockMs); if(dice>=55) w.taunt(h.a,2200); h.phase=7; h.until=clockMs+2300; }
                else begin(w,l,i);
                break;
            case Role::Clip: {
                // The foreman goes round the men who are working.
                if(h.phase!=1 && dice<45) { r.order(Act::None,clockMs); h.phase=0; go(w,i,at); break; }
                const int first=rng.roll(limit);
                for(int k=0;k<limit;k++) {
                    const int j=(first+k)%limit;
                    const Role o=plan->duty[j].role;
                    if(j==i || !hands[j].a.id.ptr || !hands[j].here || (o!=Role::Engine && o!=Role::Count && o!=Role::Wash && o!=Role::Film && o!=Role::Run)) continue;
                    Vec his{},f{};
                    station(l,j,his,f);
                    Vec q=his+unit(his-f)*1.5f+across(unit(his-f))*(rng.roll(2)?.7f:-.7f);
                    if(crosses(l,w.position(h.a),q) || !w.standBy(q,nullptr) || std::fabs(q.z-his.z)>.8f || !w.visible(w.position(h.a)+Vec{0,0,.3f},q+Vec{0,0,.3f})) continue;
                    r.order(Act::None,clockMs); h.phase=2; go(w,i,q);
                    return;
                }
                w.taunt(h.a,1800); h.until=clockMs+5000+rng.roll(5000);
                break;
            }
            case Role::Film: h.until=clockMs+9000+rng.roll(9000); break;
            case Role::Bouncer: {
                const float a=rng.jitter(.75f);
                const Vec f=unit(look-at);
                w.face(h.a,square(player-at)<9.f*9.f && dice<55?player:at+f*std::cos(a)+across(f)*std::sin(a));
                w.stay(h.a);
                h.until=clockMs+4200+rng.roll(6500);
                break;
            }
            case Role::Smoke: case Role::Drink: case Role::Coffee:
                if(dice<45) w.taunt(h.a,1500+rng.roll(1500));
                else for(int j=0;j<limit;j++) if(j!=i && hands[j].a.id.ptr && w.live(hands[j].a) && square(l.spot[j]-l.look[i])<.3f) { w.glance(h.a,hands[j].a); break; }
                h.until=clockMs+4200+rng.roll(5600);
                break;
            case Role::Roam:
                if(h.phase==1) { h.phase=2; go(w,i,l.alt[i]); } else { h.phase=0; go(w,i,at); }
                break;
        }
    }
    void close(Native& w) {
        for(int i=0;i<most;i++) leave(w,i);
        for(int b=0;b<2;b++) {
            auto& c=cars[b];
            if(c.id.ptr) {
                Vec p{},f{};
                const bool parked=workshop.look(c.id,c.model,p,f) && square(p-c.pos)<1.1f*1.1f;
                if(parked && square(p-seen)>9.f*9.f && GangLife::unseen(w,seen,p,3.4f)) workshop.remove(c.id,c.model);
                else {
                    workshop.hood(c.id,false);
                    workshop.handBack(c.id,c.model);
                    if(parked && site>=0) layouts[site].left[b]={c.id,c.model};
                }
            }
            c=Parked{};
        }
        for(auto& g:pieces) g=Setpiece{};
        site=-1; plan=nullptr; limit=0; told=false; crew=vercetti;
    }
    void reset() {
        blank(*this);
        for(auto& l:labor) l=Labor{};
        for(auto& g:pieces) g=Setpiece{};
    }
    bool detach(void* p) {
        for(int i=0;i<most;i++) if(hands[i].a.id.ptr==p) {
            labor[i]=Labor{};
            const Hand fresh{}; hands[i]=fresh;
            arrive=clockMs+15000;
            return true;
        }
        return false;
    }
    void presence(Native& w) { for(auto& h:hands) if(h.a.id.ptr) w.keep(h.a); }
    Time turn=0;
    bool holds(void* p) const { for(const auto& h:hands) if(h.a.id.ptr==p) return true; return false; }
    void tick(Native& w,Vec player,int venue,const Fight* fight,const Crew& staff=vercetti) {
        const auto& cfg=manager.cfg;
        const Plan* want=venue>=0 && cfg.crew>0?planFor(venue):nullptr;
        if(want!=plan || (want && (venue!=site || staff.pedType!=crew.pedType))) {
            if(plan) close(w);
            if(!want) return;
            plan=want; site=venue; crew=staff;
            limit=std::min({cfg.crew,plan->size,int(most)});
            rng.state=(manager.rng.state*1664525u+unsigned(site)*7919u)|1u;
            reported=0; seen=player;
            next=arrive=notice=clockMs;
        }
        if(seenAt && clockMs-seenAt>40u) { push=(player-seen)*(1000.f/float(clockMs-seenAt)); push.z=0; if(dot(push,push)>144.f) push={}; }
        if(!seenAt || clockMs-seenAt>40u) { seen=player; seenAt=clockMs; }
        if(!plan || !due(clockMs,next)) return;
        next=clockMs+100;
        if(clockMs-turn>1000u) turn=clockMs;
        // No heroes. A war next door sends them inside until it is over.
        if(fight && square(fight->center-placeOf(site).front)<62.f*62.f) {
            if(working()) { for(int i=0;i<most;i++) leave(w,i); record("Business - crew cleared out, war too close"); }
            paused=clockMs+20000;
            return;
        }
        Layout& l=layoutOf(w,site);
        if(!arrange(w,l)) return;
        if(!told) { told=true; furnish(l); }
        vehicles(w,player,l);
        bool hurt=false;
        for(int i=0;i<limit;i++) {
            auto& h=hands[i];
            if(!h.a.id.ptr) continue;
            if(!w.live(h.a)) { hurt|=w.same(h.a); labor[i]=Labor{}; h=Hand{}; continue; }
            hurt|=w.hp(h.a)<h.hp-1.f;
        }
        if((hurt || grudge) && !fight && rival() && square(player-placeOf(site).front)<60.f*60.f) {
            grudge=false;
            angry(w,hurt?"Operation - crew attacked, they fight back":"Operation - their vehicle is gone, they fight back");
            return;
        }
        if(hurt) {
            for(int i=0;i<most;i++) if(hands[i].a.id.ptr) { w.draw(hands[i].a); leave(w,i); }
            paused=clockMs+45000;
            record("Business - crew attacked");
            return;
        }
        if(!fight && cfg.respect && rival() && unwelcome(w,player)) return;
        for(int i=0;i<limit;i++) if(hands[i].a.id.ptr) {
            auto& h=hands[i];
            if(party.holds(h.a.id.ptr)) {
                const Time t=clockMs-turn;
                h.until+=t; h.limit=clockMs+20000; h.fails=0; h.ordered=clockMs-1600u; labor[i].since+=t;
                continue;
            }
            routine(w,player,l,i);
        }
        turn=clockMs;
        if(!due(clockMs,paused) || !due(clockMs,arrive) || !w.room(16)) return;
        // Out of sight the whole crew is there at once, otherwise one by one.
        arrive=clockMs+(w.faded()?0u:180u);
        int added=0;
        for(int i=0;i<limit && added<(w.faded()?4:2);i++)
            if(!hands[i].a.id.ptr && usable(l,i) && join(w,player,l,i)) ++added;
        if(!added) arrive=clockMs+420;
        const int n=working();
        if(n>=std::min(limit,4) && !reported) reported=clockMs+6000;
        if(reported && reported!=1u && due(clockMs,reported)) {
            char text[130];
            std::snprintf(text,sizeof(text),"Business - %s, %d of %d men at work, %s",placeOf(site).name,n,limit,workName(site));
            record(text);
            reported=1u;
        }
    }
};
// Everybody at a business is already accounted for: no corners or hangouts on top.
bool worksRoom(Vec p) {
    if(manager.cfg.crew>0 && manager.cfg.rivalWork) for(const auto& o:operations) if(square(o.front-p)<42.f*42.f) return false;
    if(manager.cfg.crew>0) for(const auto& l:layouts) if(l.started && l.done && square(l.hub-p)<45.f*45.f) return false;
    return true;
}
