#ifndef WZ_III
// v0.19. The player picks men of his own gang off the street. They follow him,
// ride along and shoot whoever shoots at him. The following itself is the
// game's own "set player as leader" command, the one its missions use.
struct Radar {
    static int add(const Actor& a,int colour) {
        const int blip=runCommand(Command(0x0187).integer(a.id.ref).output());
        if(blip==-1) return -1;
        runCommand(Command(0x0165).integer(blip).integer(colour));
        runCommand(Command(0x018B).integer(blip).integer(2));   // the map only, no arrow over the head
        runCommand(Command(0x0168).integer(blip).integer(2));
        return blip;
    }
    static void drop(int& blip) { if(blip!=-1) runCommand(Command(0x0164).integer(blip)); blip=-1; }
};
struct Soldiers {
    static constexpr int most=5;
    struct Man {
        Actor a{},mark{};
        int blip=-1,tries=0;
        Time next=0,stuckAt=0,armed=0;
        Vec was{};
        bool led=false;
    } men[most]{};
    int foes[capacity]{};         // radar marks of the wave
    Time poll=0;
    bool clean=false;
    int count() const { int n=0; for(const auto& m:men) n+=m.a.id.ptr!=nullptr; return n; }
    static bool well(Native& w,const Actor& a) { return w.same(a) && healthy(a.id.ptr); }
    static bool riding(const Actor& a) { return field<Byte>(a.id.ptr,g.inCar)!=0; }
    void list(Actor* out,int& n) const { n=0; for(const auto& m:men) if(m.a.id.ptr) out[n++]=m.a; }
    void presence(Native& w) { for(auto& m:men) if(m.a.id.ptr) w.keep(m.a); }
    bool holds(void* p) const { for(const auto& m:men) if(m.a.id.ptr==p) return true; return false; }
    void reset() { const Soldiers fresh{}; *this=fresh; wipe(); }
    void wipe() { for(int& b:foes) b=-1; clean=true; }
    static void lead(Native& w,Man& m) {
        w.cancelMove(m.a);
        runCommand(Command(0x01DF).integer(m.a.id.ref).integer(0));
        m.led=true;
    }
    void part(Native& w,Man& m) {
        Radar::drop(m.blip);
        if(well(w,m.a)) {
            runCommand(Command(0x01E0).integer(m.a.id.ref));
            if(!riding(m.a)) { w.cancelMove(m.a); w.unarmed(m.a); w.standDown(m.a); }
            else if(void* his=field<void*>(m.a.id.ptr,0x3A8)) {
                const int ref=at<int(__cdecl*)(void*)>(0x4BFFE0)(his);     // gets out where he is
                if(vehicle(ref)==his) runCommand(Command(0x01D3).integer(m.a.id.ref).integer(ref));
            }
        }
        const Man fresh{}; m=fresh;
    }
    void release(Native& w,const char* why=nullptr) {
        const int n=count();
        for(auto& m:men) if(m.a.id.ptr) part(w,m);
        clearFoes();
        if(n && why) record(why);
    }
    // One key: a free man close by joins, one of yours goes back.
    void pick(Native& w,Vec player,Vec forward) {
        const int limit=std::min(manager.cfg.soldiers,int(most));
        void* best=nullptr; int ref=-1; float score=1e9f,ownScore=1e9f; Man* mine=nullptr; bool facing=false;
        const Vec look=unit(forward);
        for(int i=0;i<w.pool->size;++i) {
            const Byte flag=w.pool->flags[i];
            if(flag&0x80) continue;
            const int handle=i<<8|flag;
            void* p=at<void*(__cdecl*)(int)>(g.getPed)(handle);
            if(!p || p==w.player || field<int>(p,g.pedType)!=vercetti.pedType || !healthy(p) || field<Byte>(p,g.inCar)) continue;
            const Byte owner=field<Byte>(p,0x160);
            if(owner!=1 && !(owner==2 && Native::kept(p))) continue;        // a mission's man
            const int model=field<short>(p,0x5C);
            if(!Native::vercettiSkin(model)) continue;
            const Vec at_=field<Vec>(p,0x34),d=at_-player;
            const float far_=std::sqrt(square(d));
            if(far_>8.f || std::fabs(d.z)>2.2f) continue;
            // Whoever you are looking at, not just the nearest.
            const float toward=dot(unit(d),look),s=far_+(1.f-toward)*4.f;
            Man* own=nullptr;
            for(auto& m:men) if(m.a.id.ptr==p) own=&m;
            if(own) {
                if(s<ownScore && toward>.5f) { ownScore=s; mine=own; facing=far_<2.6f && toward>.95f; }
            } else if(s<score && (toward>.1f || far_<2.5f)) { score=s; best=p; ref=handle; }
        }
        // A free man comes first, unless you stand right in front of your own.
        if(best && mine && !facing) mine=nullptr;
        if(!best && !mine) { notice(count()?L"Look at one of your men, within a few steps":L"None of your crew is close enough"); return; }
        if(mine) { part(w,*mine); notice(L"He goes back to his own business"); record("Soldier dismissed"); return; }
        if(count()>=limit) { notice(L"You already have enough men with you"); return; }
        if(!streetLife.detach(w,best)) { notice(L"He stays where he is"); return; }
        Man* slot=nullptr;
        for(auto& m:men) if(!m.a.id.ptr && !slot) slot=&m;
        if(!slot) return;
        const Man fresh{}; *slot=fresh;
        Man& m=*slot;
        m.a.id={best,ref};
        m.a.spec={vercetti.pedType,field<short>(best,0x5C),pistol};
        if(w.inspect(w.weaponModel(uzi)).loaded()) m.a.spec.gun=uzi;
        else if(!w.inspect(w.weaponModel(pistol)).loaded()) wantModel(w,w.weaponModel(pistol),true);
        if(!w.live(m.a)) { m=fresh; return; }
        w.loose(m.a);
        *at<float*>(Word(best)+g.health)=200.f;
        w.equip(m.a);
        w.prime(m.a,std::max(55,manager.cfg.accuracy),100);
        m.armed=clockMs;
        lead(w,m);
        w.acknowledge(m.a);
        m.blip=Radar::add(m.a,1);
        m.was=w.position(m.a); m.stuckAt=clockMs;
        wchar_t text[64]{};
        wchar_t base[]=L"Soldier 0 of 0 is with you";
        base[8]=wchar_t(L'0'+count()); base[13]=wchar_t(L'0'+limit);
        std::wcsncpy(text,base,63);
        notice(text);
        char line[110];
        std::snprintf(line,sizeof(line),"Soldier joined, model %d with %s, %d of %d",m.a.spec.model,m.a.spec.gun==uzi?"an Uzi":"a pistol",count(),limit);
        record(line);
    }
    // Everybody nearby who is out to kill the player. Police are left alone.
    int threats(Native& w,Vec player,Actor* out,int room) const {
        int n=0;
        for(int i=0;i<w.pool->size && n<room;++i) {
            const Byte flag=w.pool->flags[i];
            if(flag&0x80) continue;
            const int handle=i<<8|flag;
            void* p=at<void*(__cdecl*)(int)>(g.getPed)(handle);
            if(!p || p==w.player || field<unsigned>(p,0x164)!=g.kill || field<void*>(p,0x16C)!=w.player || !healthy(p)) continue;
            const int type=field<int>(p,g.pedType);
            if(type==6 || type==vercetti.pedType || (field<Byte>(p,0x160)==2 && !Native::kept(p))) continue;
            if(square(field<Vec>(p,0x34)-player)>36.f*36.f || field<Byte>(p,g.inCar)) continue;
            out[n].id={p,handle};
            out[n].spec={type,field<short>(p,0x5C),0};
            ++n;
        }
        return n;
    }
    void clearFoes() { if(clean) return; for(int& b:foes) Radar::drop(b); clean=true; }
    void marks(Native& w,const Fight* fight) {
        if(!fight || !fight->raid) { clearFoes(); return; }
        clean=false;
        for(int i=0;i<fight->side() && i<capacity;++i) {
            const auto& a=fight->actors[i];
            const bool up=a.id.ptr && !a.retreat && w.live(a);
            if(up && foes[i]==-1) foes[i]=Radar::add(a,0);
            else if(!up && foes[i]!=-1) Radar::drop(foes[i]);
        }
    }
    void tick(Native& w,Vec player,bool driving,const Fight* fight) {
        if(!due(clockMs,poll) && poll) return;
        poll=clockMs+260;
        marks(w,fight);
        if(!count()) return;
        void* car=driving?field<void*>(w.player,0x3A8):nullptr;
        const int carRef=car?at<int(__cdecl*)(void*)>(0x4BFFE0)(car):-1;
        const bool usable=car && vehicle(carRef)==car;
        const float carSpeed=usable?std::sqrt(square(field<Vec>(car,road.velocity)))*50.f:0;
        Actor enemy[24]{};
        int n=0;
        if(fight && fight->stage==Stage::War) for(int i=0;i<fight->total() && n<16;++i) {
            const auto& e=fight->actors[i];
            if(!e.guest && !e.retreat && e.id.ptr && e.spec.type!=vercetti.pedType && w.live(e) && (fight->raid || w.hostile(e))) enemy[n++]=e;
        }
        n+=threats(w,player,enemy+n,24-n);
        int order=0;
        for(auto& m:men) {
            if(!m.a.id.ptr) continue;
            const int place=order++;
            if(!well(w,m.a)) {
                const bool died=w.same(m.a);
                Radar::drop(m.blip);
                const Man fresh{}; m=fresh;
                record(died?"Soldier killed":"Soldier lost - the game removed him");
                if(died) notice(L"You lost one of your men");
                continue;
            }
            const Vec p=field<Vec>(m.a.id.ptr,0x34);
            const float away=std::sqrt(square(p-player));
            if(away>95.f) { part(w,m); notice(L"One of your men stayed behind"); record("Soldier left behind"); continue; }
            if(party.holds(m.a.id.ptr)) { m.led=false; m.stuckAt=clockMs; m.was=p; continue; }
            if(!due(clockMs,m.next)) continue;
            m.next=clockMs+420+place*60;
            if(riding(m.a)) {
                if(!driving) {
                    void* his=field<void*>(m.a.id.ptr,0x3A8);
                    const int ref=his?at<int(__cdecl*)(void*)>(0x4BFFE0)(his):-1;
                    if(his && vehicle(ref)==his) runCommand(Command(0x01D3).integer(m.a.id.ref).integer(ref));
                    m.led=false; m.next=clockMs+2400;
                }
                m.stuckAt=clockMs; m.tries=0;
                continue;
            }
            if(!w.canAct(m.a)) { m.stuckAt=clockMs; continue; }        // down, stumbling, getting in
            if(w.engaged(m.a,w.hero())) { part(w,m); notice(L"He has had enough of you"); record("Soldier turned on the player"); continue; }
            if(driving) {
                m.mark=Actor{};
                if(usable && carSpeed<4.f && away<28.f && m.tries<4) {
                    ++m.tries;
                    w.cancelMove(m.a);
                    runCommand(Command(0x01D4).integer(m.a.id.ref).integer(carRef));
                    m.led=false; m.next=clockMs+4200;
                }
                m.stuckAt=clockMs; m.was=p;
                continue;
            }
            m.tries=0;
            // Fight: the nearest one he can see, but not at the other end of the street.
            int target=-1; float best=32.f*32.f;
            for(int i=0;i<n && away<30.f;++i) {
                const Vec q=w.position(enemy[i]);
                const float d=square(q-p)+(w.engaged(m.a,enemy[i])?-36.f:0.f);
                if(d<best && w.lane(p+Vec{0,0,.5f},q+Vec{0,0,.4f})) { best=d; target=i; }
            }
            if(target>=0) {
                if(clockMs-m.armed>45000u) { w.equip(m.a); m.armed=clockMs; }
                if(!w.engaged(m.a,enemy[target])) { w.cancelMove(m.a); w.draw(m.a); w.attack(m.a,enemy[target]); }
                m.mark=enemy[target]; m.led=false;
                m.stuckAt=clockMs; m.was=p;
                continue;
            }
            if(m.mark.id.ptr) { m.mark=Actor{}; m.led=false; }
            if(!m.led || field<unsigned>(m.a.id.ptr,0x184)!=unsigned(Word(w.player))) {
                if(!(w.running(m.a) && away>5.f && clockMs-m.stuckAt<3500u)) { lead(w,m); m.stuckAt=clockMs; m.was=p; }
                continue;
            }
            // The game's follow gives up now and then. Call him over.
            if(away<7.f || square(p-m.was)>1.2f*1.2f) { m.stuckAt=clockMs; m.was=p; continue; }
            if(clockMs-m.stuckAt>2200u) {
                Vec back=player+unit(p-player)*(2.6f+float(place)*.8f);
                if(w.stand(back)) { w.move(m.a,back); m.led=false; }
                m.stuckAt=clockMs;
            }
        }
    }
};
Soldiers soldiers{};
#endif
