#ifndef WZ_III
// The front court, rear garden and the hall have different levels. Never use a
// roadside node to populate the house or put furniture across a loading marker.
struct Residents {
    Pair leisure[3]{},rover{};
    bool holds(void* p) const {
        for(const Pair* g:{&leisure[0],&leisure[1],&leisure[2],&rover}) if(g->exists && (g->people[0].id.ptr==p || g->people[1].id.ptr==p)) return true;
        return false;
    }
    Time next[4]{},noticeAt=0,patrolCheck=0,restUntil=0;
    int probes[4]{},cursor=0;
    bool started=false,resting=false;
    static bool inside(int site) { return site==Hall; }
    static bool garden(int site,Vec player) { return site==Estate && player.y< -589.f; }
    // Table, food and couch each have their own places. The couch also has a
    // direction: its back is to a wall or a hedge, never to the room.
    static Vec spot(int site,Vec player,int role,int turn) {
        static constexpr Vec hall[3][4]={
            {{-389.6f,-569.4f,19.6f},{-389.4f,-574.6f,19.6f},{-393.2f,-569.4f,19.6f},{-387.2f,-576.4f,19.6f}},
            {{-367.6f,-569.4f,19.6f},{-368.0f,-574.6f,19.6f},{-364.0f,-568.8f,19.6f},{-370.2f,-576.2f,19.6f}},
            {{-391.2f,-582.2f,19.6f},{-370.4f,-582.2f,19.6f},{-386.4f,-582.2f,19.6f},{-374.6f,-582.2f,19.6f}}
        };
        static constexpr Vec court[3][4]={
            {{-399.0f,-526.0f,12.7f},{-402.4f,-530.6f,12.7f},{-398.4f,-521.6f,12.7f},{-394.6f,-526.8f,12.7f}},
            {{-365.8f,-527.6f,12.7f},{-365.8f,-531.0f,12.7f},{-365.8f,-524.6f,12.7f},{-364.6f,-534.8f,12.7f}},
            {{-401.4f,-538.7f,12.7f},{-398.2f,-538.7f,12.7f},{-404.6f,-538.7f,12.7f},{-394.8f,-538.7f,12.7f}}
        };
        static constexpr Vec rear[3][4]={
            {{-393,-614,11.5f},{-398,-607,11.5f},{-390,-620,11.5f},{-386,-609,11.5f}},
            {{-364,-609,10.6f},{-369,-616,10.6f},{-361,-602,11.5f},{-370,-606,10.6f}},
            {{-394,-620,11.4f},{-365,-620,10.6f},{-398,-613,11.5f},{-367,-600,10.6f}}
        };
        const int k=turn%4;
        const Vec p=inside(site)?hall[role][k]:garden(site,player)?rear[role][k]:court[role][k];
        constexpr Vec adjust[]={{0,0,0},{.7f,0,0},{-.7f,0,0}};
        return p+adjust[(turn/4)%3];
    }
    static bool screen(Native& w,Vec p,float radius,int area) {
        return (area==2 && w.fadeCoversRoom()) || w.concealed(p,radius);
    }
    static bool clearFloor(Native& w,Vec& p,float height,float delta) {
        return w.stand(p) && valid(p) && std::fabs(p.z-height)<delta;
    }
    bool clearOfFurniture(Vec p,float gap) const {
        for(const auto& f:estateFurniture)
            if(f.active && square(p-f.center)<gap*gap) return false;
        return true;
    }
    void stop(Native& w,int i,Time delay) {
        if(i==3) { rover.release(w); resting=false; }
        else {
            if(i==0) gameHands.clear();
            estateFurniture[i]={};
            leisure[i].release(w);
        }
        next[i]=clockMs+delay;
        probes[i]=0;
    }
    void release(Native& w) {
        for(int i=0;i<4;i++) stop(w,i,0);
        *this=Residents{};
    }
    void logPlace(const char* action,Vec p) const {
        char line[150];
        std::snprintf(line,sizeof(line),"Mansion - %s at %.1f %.1f %.1f",action,p.x,p.y,p.z);
        record(line);
    }
    bool settle(Native& w,int site,Vec player,int role,int turn,Spec a,Spec b,Random& rng) {
        int area=venues[site].area;
        Vec center=spot(site,player,role,turn);
        if(!clearOfFurniture(center,4.7f) || square(center-player)<4.2f*4.2f ||
           square(center-player)>51*51 || !clearFloor(w,center,center.z,1.35f) ||
           !screen(w,center,1.9f,area)) return false;
        bool bench=role==2;
        Vec axis=(turn/2)%2?Vec{1,0,0}:Vec{0,1,0};
        if(bench) {
            axis={-1,0,0};                             // back to the south wall, facing north
            if(garden(site,player) && dot(player-center,across(axis))<0) axis=axis*(-1);
        }
        Pair group{};
        group.site=site;
        group.activity=role==0?(area==2?Activity::Chess:Activity::Cards):
                       role==1?Activity::Pizza:Activity::Bench;
        for(int i=0;i<2;i++) {
            // A man on the couch stands in front of it, his hips come down behind him.
            Vec p=center+axis*((i?-1.f:1.f)*(bench?.60f:seatAt))+across(axis)*(bench?hipsBack:0.f);
            if(!clearFloor(w,p,center.z,.12f) || !screen(w,p,1.10f,area)) return false;
            group.spot[i]=p;
        }
        if(!w.lane(group.spot[0],group.spot[1])) return false;
        if(!bench) for(float dir:{-1.f,1.f}) {         // room for the stools
            Vec p=center+axis*((seatAt+hipsBack+.1f)*dir);
            if(!clearFloor(w,p,center.z,.12f)) return false;
        }
        // Test edges of the footprint, not only the centers of the two seats.
        for(float dir:{-1.f,1.f}) {
            if(bench && dir<0) continue;               // that side is the wall
            Vec p=center+across(axis)*(bench?1.1f:.68f*dir);
            if(!clearFloor(w,p,center.z,.13f) || !w.lane(center,p)) return false;
        }
        if(!group.create(w,a,b,false)) return false;
        group.sitting=true;
        group.action=clockMs+1300+rng.roll(3900);
        for(int i=0;i<2;i++) {
            auto& m=group.people[i];
            w.assignArea(m,area);
            w.unarmed(m);
            w.face(m,bench?group.spot[i]+across(axis):center);
            runCommand(Command(0x0192).integer(m.id.ref));
            runCommand(Command(0x0372).integer(m.id.ref).integer(24).integer(600000));
        }
        leisure[role]=group;
        auto& set=estateFurniture[role];
        set={center-Vec{0,0,1.02f},axis,clockMs,rng.next(),area,group.activity,true};
        if(role==0 && snacksHooked) gameHands.begin(group.people,group.activity,area);
        if(role==1 && snacksHooked) refreshments.begin(group.people,Activity::Pizza,area);
        logPlace(role==0?(area?"chess":"cards"):role==1?"pizza break":"bench",center);
        return true;
    }
    bool patrol(Native& w,int site,Vec player,int turn,Spec a,Spec b) {
        struct Route { Vec start,finish; };
        static constexpr Route hall[]={
            {{-368.8f,-559.5f,27.6f},{-350.8f,-559.6f,27.6f}},
            {{-393.6f,-565.8f,27.5f},{-393.6f,-559.2f,27.5f}},
            {{-335.7f,-563.5f,27.5f},{-335.7f,-576.7f,27.5f}},
            {{-387.0f,-558.4f,27.5f},{-371.0f,-558.4f,27.5f}},
            {{-393.6f,-559.2f,27.5f},{-393.6f,-565.8f,27.5f}}
        };
        static constexpr Route yard[]={
            {{-355.0f,-519.0f,12.7f},{-363.6f,-516.6f,12.7f}},
            {{-404.0f,-523.4f,12.7f},{-394.6f,-518.8f,12.7f}},
            {{-392.8f,-536.4f,12.7f},{-404.0f,-534.8f,12.7f}},
            {{-344.0f,-520.0f,12.7f},{-355.0f,-519.0f,12.7f}}
        };
        static constexpr Route pool[]={
            {{-363.9f,-610.2f,10.6f},{-370,-617.5f,10.6f}},
            {{-393,-616.5f,11.9f},{-397,-604.5f,11.9f}},
            {{-371,-605,10.6f},{-363,-597,10.6f}}
        };
        int idx=turn/2;
        Route r=inside(site)?hall[idx%5]:garden(site,player)?pool[idx%3]:yard[idx%4];
        if(turn%2) std::swap(r.start,r.finish);
        Vec forward=unit(r.finish-r.start);
        if(turn>=10) {
            Vec change=across(forward)*((turn%4<2)?1.1f:-1.1f);
            r.start=r.start+change; r.finish=r.finish+change;
        }
        int area=venues[site].area;
        Pair group{};
        if(square(player-r.start)>51*51 || square(player-r.start)<5*5) return false;
        for(int i=0;i<2;i++) {
            // Stagger the two walkers along the passage, leaving the sides clear.
            Vec trail=forward*(i?-1.f:1.f)+across(forward)*(i?.21f:-.21f);
            Vec p=r.start+trail,q=r.finish+trail;
            if(!clearFloor(w,p,r.start.z,1.3f) || !screen(w,p,1.18f,area) ||
               !clearFloor(w,q,r.finish.z,1.3f) || std::fabs(p.z-q.z)>.65f || !w.lane(p,q)) return false;
            for(int k=0;k<=6;k++) {
                Vec step=p+(q-p)*(float(k)/6);
                if(!clearOfFurniture(step,2.1f)) return false;
                if(k && k<6 && !clearFloor(w,step,step.z,.29f)) return false;
            }
            group.spot[i]=p; group.end[i]=q;
        }
        if(!group.create(w,a,b,true)) return false;
        for(auto& m:group.people) w.assignArea(m,area);
        rover=group;
        rover.atEnd=true;
        resting=false;
        patrolCheck=clockMs+1000;
        for(int i=0;i<2;i++) w.walk(rover.people[i],rover.end[i]);
        logPlace("patrol",rover.spot[0]);
        return true;
    }
    void walkShift(Native& w,Random& rng) {
        if(!due(clockMs,patrolCheck)) return;
        patrolCheck=clockMs+780;
        bool there=true;
        for(int i=0;i<2;i++) {
            const auto& m=rover.people[i];
            if(!w.canAct(m) || (field<unsigned>(m.id.ptr,0x164)!=0 && !w.walking(m))) return;
            Vec p=rover.atEnd?rover.end[i]:rover.spot[i];
            if(square(w.position(m)-p)>2.25f*2.25f) there=false;
        }
        if(!resting) {
            if(!there && clockMs-rover.action<18000) return;
            for(auto& a:rover.people) if(w.walking(a)) w.cancelMove(a);
            resting=true;
            restUntil=clockMs+1700+rng.roll(3700);
            int turn=rng.roll(2);
            w.glance(rover.people[turn],rover.people[1-turn]);
            return;
        }
        if(!due(clockMs,restUntil)) return;
        rover.atEnd=!rover.atEnd;
        rover.action=clockMs; resting=false;
        for(int i=0;i<2;i++) w.walk(rover.people[i],rover.atEnd?rover.end[i]:rover.spot[i]);
    }
    void greet(Native& w,Vec player,Pair& group,Random& rng) {
        if(!due(clockMs,noticeAt) || !group.exists) return;
        for(auto& a:group.people) {
            if(!w.live(a)) continue;
            Vec p=w.position(a);
            if(square(player-p)>5.5f*5.5f || std::fabs(p.z-player.z)>1.55f || !w.lane(p,player)) continue;
            w.acknowledge(a);
            noticeAt=clockMs+8700+rng.roll(5700);
            return;
        }
    }
    // Returns true when this poll used the population budget for a new pair.
    bool tick(Native& w,int site,Vec player,Pair& post,Random& rng,const Fight* fight) {
        const auto& c=manager.cfg;
        if(!started) {
            started=true; noticeAt=clockMs;
            for(auto& t:next) t=clockMs;
        }
        if(!fight) greet(w,player,post,rng);
        for(int i=0;i<4;i++) {
            Pair& g=i==3?rover:leisure[i];
            if(!g.exists) continue;
            if(!fight && (party.holds(g.people[0].id.ptr) || party.holds(g.people[1].id.ptr))) {
                g.action=i==3?clockMs-20000u:clockMs+1500; patrolCheck=clockMs+500; restUntil=clockMs+800;
                continue;
            }
            bool danger=fight && square(fight->center-g.spot[0])<40*40;
            bool gone=danger || !g.complete(w) || square(player-g.spot[0])>62*62;
            for(int j=0;j<2 && !gone;j++) {
                auto& a=g.people[j];
                gone=w.hp(a)<g.health[j];
                if(i!=3) gone|=square(w.position(a)-g.spot[j])>1.1f ||
                    (clockMs-g.born>1600 && field<int>(a.id.ptr,0x258)!=24);
            }
            if(gone) { stop(w,i,danger?18000:5500); continue; }
            if(!fight) greet(w,player,g,rng);
            if(i==3) { walkShift(w,rng); continue; }
            if(due(clockMs,g.action)) {
                int turn=rng.roll(2);
                w.glance(g.people[turn],g.people[1-turn]);
                g.action=clockMs+3300+rng.roll(6000);
            }
            auto& set=estateFurniture[i];
            // Change games only while the table is out of sight.
            if(i==0 && clockMs-set.born>67000 && w.concealed(set.center+Vec{0,0,1},2.f)) {
                set.kind=set.kind==Activity::Cards?Activity::Chess:Activity::Cards;
                set.born=clockMs; set.seed=rng.next(); set.submitted=false;
                g.activity=set.kind;
                if(snacksHooked) gameHands.begin(g.people,g.activity,set.area);
                record(set.kind==Activity::Chess?"Mansion - set up chess":"Mansion - dealing cards");
            }
        }
        if(manager.state!=State::Idle || !w.room(7)) return false;
        int seated=0;
        for(const auto& g:leisure) seated+=g.exists;
        const bool more=c.social && seated<c.mansionGroups; // any of the three, this many at once
        bool enabled[]={more && cardsHooked,more && c.refreshments && furnitureHooked,more && furnitureHooked,c.foot};
        for(int j=0;j<4;j++) {
            int role=(cursor+j)%4;
            if(!enabled[role] || (role==3?rover:leisure[role]).exists || !due(clockMs,next[role])) continue;
            cursor=(role+1)%4;
            int turn=probes[role]++;
            Spec left{13,95,pistol},right{13,96,uzi};
            bool ask=turn%4==0;
            bool ready=wantModel(w,95,ask,true);
            ready=wantModel(w,96,ask,true) && ready;
            if(role==3) {
                ready=wantModel(w,w.weaponModel(pistol),ask,true) && ready;
                ready=wantModel(w,w.weaponModel(uzi),ask,true) && ready;
            }
            if(!ready) { next[role]=clockMs+440; return false; }
            // Two in three pairs have one of the men from Bar Brawl: one man in three.
            const int bar=w.barGuy(rng.roll(2),true);
            if(bar && rng.roll(3)<2) (rng.roll(2)?left:right).model=bar;
            if(rng.roll(2)) std::swap(left,right);
            bool ok=role==3?patrol(w,site,player,turn,left,right):
                settle(w,site,player,role,turn,left,right,rng);
            if(!ok) {
                next[role]=clockMs+(turn%20==19?3600:240);
                if(turn==19) record("Mansion - waiting for clear ground outside camera view");
            }
            return ok;
        }
        return false;
    }
};
#endif
