void Native::face(const Actor& a,Vec p) const {
    Vec d=p-position(a);
    float angle=std::atan2(-d.x,d.y)*57.29577951f;
    if(angle<0) angle+=360.f;
    runCommand(Command(0x0173).integer(a.id.ref).number(angle));
}
void chat(const Actor& a,const Actor& b,unsigned duration) {
#ifdef WZ_III
    constexpr Word address=0x4D3A60;
#else
    constexpr Word address=0x4F6220;
#endif
    at<void(__thiscall*)(void*,void*,unsigned)>(address)(a.id.ptr,b.id.ptr,duration);
}
void hold(const Actor& a,Vec spot) {
    runCommand(Command(0x0194).integer(a.id.ref).point(spot));
}
bool wantModel(Native& w,int model,bool request,bool reserve=false) {
#ifndef WZ_III
    if(reserve) return sceneLoads.want(w,model,request,clockMs);
#else
    (void)reserve;
#endif
    auto s=w.inspect(model);
    if(s.loaded()) return true;
    // Ordinary background traffic and street life stay opportunistic.
    if(request && s.state==0) w.request(model,0);
    return false;
}
struct Pair {
    Actor people[2]{},mark[2]{};
    Vec spot[2]{},end[2]{};
    float health[2]{};
    Time action=0,born=0;
    int site=-1;
    Activity activity=Activity::Talk;
    bool exists=false,atEnd=false,sitting=false;
    // One of the two is dancing: the pair waits for him.
    bool held(const Fight* fight) {
        if(fight || !exists || !(party.holds(people[0].id.ptr) || party.holds(people[1].id.ptr))) return false;
        action=clockMs-10000u; born=std::max(born,clockMs-20000u);
        for(auto& a:people) { a.movingUntil=clockMs+14000; a.ordered=clockMs-1600u; }
        return true;
    }
    bool complete(Native& w) const { return exists && w.live(people[0]) && w.live(people[1]); }
    bool create(Native& w,Spec left,Spec right,bool armed) {
        if(!w.room(4)) return false;
        people[0].spec=left;
        people[1].spec=right;
        for(int i=0;i<2;i++) {
            auto& a=people[i];
            a.id=w.spawn(a.spec,spot[i]);
            if(!a.id.ptr || !w.live(a)) {
                for(int j=i;j>=0;j--) if(people[j].id.ptr) w.undo(people[j]);
                return false;
            }
        }
        for(int i=0;i<2;i++) health[i]=w.hp(people[i]);
        born=action=clockMs;
        exists=true;
        if(armed) for(auto& a:people) w.equip(a);
        return true;
    }
    void release(Native& w) {
        if(!exists) return;
#ifndef WZ_III
        if(sitting) table.present=false;
        if(snack(activity)) refreshments.clear();
#endif
        for(int i=0;i<2;i++) {
            Actor& a=people[i];
            if(!w.live(a)) continue;
#ifndef WZ_III
            if(sitting && field<int>(a.id.ptr,0x258)==24) {
                at<void(__thiscall*)(void*)>(0x4F3130)(a.id.ptr);
                if(w.canAct(a)) runCommand(Command(0x0372).integer(a.id.ref).integer(23).integer(1150));
            }
#endif
            unsigned objective=field<unsigned>(a.id.ptr,0x164);
            if(objective==1 || objective==4 || w.walking(a) ||
               (mark[i].id.ptr && w.same(mark[i]) && w.engaged(a,mark[i]))) w.standDown(a);
        }
        *this=Pair{};
    }
    // Target only combatants enrolled by the war director. No map-wide
    // animosity, wanted-level changes, or player/civilian targeting rules.
    void defend(Native& w,const Fight* fight,bool police) {
        if(!exists || !due(clockMs,action)) return;
        action=clockMs+1100;
        for(int i=0;i<2;i++) {
            auto& a=people[i];
            if(!w.live(a) || !w.canAct(a)) continue;
            if(a.entering) {
                if(square(w.position(a)-spot[i])>.62f*.62f && !due(clockMs,a.movingUntil) &&
                   (w.walking(a) || clockMs-a.ordered<1400)) continue;
                if(w.walking(a)) w.cancelMove(a);
                a.entering=false;
                if(field<unsigned>(a.id.ptr,0x164)==0) hold(a,spot[i]);
            }
            int target=-1;
            float limit=police?37.f*37.f:18.f*18.f;
            if(fight) for(int j=0;j<fight->total();++j) {
                const auto& b=fight->actors[j];
                if(!b.id.ptr || b.retreat || b.guest || a.spec.type==b.spec.type || !w.live(b)) continue;
                Vec p=w.position(b);
                float d=square(p-spot[i]);
                if(d<limit && w.lane(w.position(a),p)) { limit=d; target=j; }
            }
            if(target>=0) {
                auto& rival=fight->actors[target];
                if(!w.engaged(a,rival)) { w.cancelMove(a); w.attack(a,rival); }
                mark[i]=rival;
            } else if(mark[i].id.ptr) {
                if(w.same(mark[i]) && w.engaged(a,mark[i])) w.cancelMove(a);
                mark[i]={};
                if(!police && field<int>(a.id.ptr,0x164)==0) hold(a,spot[i]);
            } else if(!police && field<int>(a.id.ptr,0x164)==0) hold(a,spot[i]);
        }
    }
    void stroll(Native& w) {
        if(!due(clockMs,action)) return;
        bool close=true;
        for(int i=0;i<2;i++) {
            const auto& a=people[i];
            if(!w.canAct(a) || (field<int>(a.id.ptr,0x164)!=0 && !w.walking(a))) return;
            if(square(w.position(a)-(atEnd?end[i]:spot[i]))>2.7f*2.7f) close=false;
        }
        if(!close && !due(clockMs,action+9200)) return;
        atEnd=!atEnd;
        for(int i=0;i<2;i++) w.walk(people[i],atEnd?end[i]:spot[i]);
        action=clockMs+7000;
    }
};
#include "Residents.inl"
#include "GangLife.inl"
#include "Works.inl"
struct StreetLife {
#ifndef WZ_III
    Residents residents{};
#endif
    Pair patrol{},friends{},post{},police{};
    GangLife gangs{};
    Works works{};
#ifdef WZ_III
    bool nearBusiness(Native&,Vec,int metres) const { return metres>0 && works.plan && beside; }
    bool beside=false;                                   // close enough that it is what he sees
#else
    Time peaceAt=0,facingAt=0;
    bool peace=false;
    // No automatic war within earshot of a business he owns.
    bool nearBusiness(Native& w,Vec player,int metres) {
        if(metres<=0) return false;
        if(works.plan) return true;                      // nor where a rival gang is at work
        if(!peaceAt || due(clockMs,peaceAt)) {
            peaceAt=clockMs+1500;
            peace=false;
            for(int i=0;i<venueCount && !peace;i++) if((i<8 || i==Estate) && square(venues[i].front-player)<float(metres*metres) &&
                propertyOwned(i,manager.cfg,[](int k){return read<Byte>(0xA10AFD+k)==1;},i==Estate && w.mansionBlip())) peace=true;
        }
        return peace;
    }
#endif
    Identity car{};
    Schedule schedule{};
    Random rng{};
    Time poll=0,policeAt=0;
    bool initialized=false,responded=false;
    int policeTries=0,venue=-1,sedan=0,roomId=0;
    Time arrived=0;
    bool noPoseLogged=false;
#ifndef WZ_III
    // Take one man out of whatever he belongs to. His place is filled again
    // the usual way. False: he is sitting or on duty indoors, leave him be.
    bool detach(Native& w,void* p) {
        if(residents.holds(p)) return false;
        if(gangs.detach(w,p)) return true;
        for(int i=0;i<2;i++) if(post.exists && post.people[i].id.ptr==p) {
            post.people[i]=Actor{}; post.mark[i]=Actor{};
            schedule.later(Guard,clockMs,25000);
            return true;
        }
        if(works.detach(p)) return true;
        for(Pair* pair:{&patrol,&friends}) if(pair->exists && (pair->people[0].id.ptr==p || pair->people[1].id.ptr==p)) {
            if(pair->sitting) return false;
            const bool walk=pair==&patrol;
            pair->release(w);
            schedule.later(walk?Outing:Social,clockMs,20000);
            return true;
        }
        return true;                                     // one of the game's own
    }
#endif
    bool taxi() const {
#ifndef WZ_III
        return venue==Depot && manager.cfg.cabs;
#else
        return false;
#endif
    }
    bool arrivalQuiet(Vec player) const {
#ifndef WZ_III
        if(initialized && venue==Estate && manager.cfg.mansionLife && manager.cfg.peacefulEstate &&
           player.x> -420 && player.x< -332 && player.y> -640 && player.y< -498 && player.z>7 && player.z<24)
            return true;
        return initialized && venue>=0 && clockMs-arrived<25500 &&
            square(venues[venue].front-player)<72*72;
#else
        (void)player; return false;
#endif
    }
    void release(Native& w) {
#ifndef WZ_III
        residents.release(w);
#endif
        patrol.release(w); friends.release(w); post.release(w); police.release(w);
        gangs.release(w);
        works.close(w);
        reset();
    }
    void reset() {
        *this=StreetLife{};
        gangs.reset();
        works.reset();
#ifndef WZ_III
        table.present=false;
        for(auto& f:estateFurniture) f={};
        gameHands.clear();
        refreshments.clear();
#endif
    }
    void event(Job job,const Crew& c,bool seated=false) const {
        const char* activity=job==Guard?"property guards":job==Traffic?"patrol car":
            job==Outing?"foot patrol":seated?"card table":"conversation";
        const char* place="";
#ifndef WZ_III
        if(venue>=0) place=venues[venue].name;
        if(job==Traffic && taxi()) activity="Kaufman cab patrol";
        if(job==Social) switch(friends.activity) {
            case Activity::Cone: activity="ice cream"; break;
            case Activity::Cocktail: activity="drinks"; break;
            case Activity::Coffee: activity="coffee"; break;
            case Activity::Dispatch: activity="dispatch clipboard and coffee"; break;
            default: break;
        }
#endif
        char line[150];
        std::snprintf(line,sizeof(line),"Street life - %s %s %s",c.name,activity,place);
        record(line);
    }
    bool models(Native& w,Job job,Crew c,int attempt,Spec& l,Spec& r) {
        bool ask=attempt%4==0;
        l={c.pedType,outfit(c,0,0),job==Traffic?uzi:pistol};
        r={c.pedType,outfit(c,1,0),job==Social?pistol:uzi};
#ifndef WZ_III
        if(c.pedType==11) {
            int skins[2]{};
            if(!w.outfits(skins,ask)) return false;
            l.model=skins[0]; r.model=skins[1];
        } else if(c.pedType==13 && job!=Traffic) {
            const int bar=w.barGuy(rng.roll(2),true);
            if(bar && rng.roll(3)<2) (rng.roll(2)?l:r).model=bar;
        }
#endif
        bool reserve=venue>=0;
        bool left=wantModel(w,l.model,ask,reserve);
        bool right=job==Traffic?left:wantModel(w,r.model,ask,reserve);
        if(job==Traffic) {
            if(taxi()) sedan=216;
            else sedan=gangCar(c.pedType);
            if(!sedan || !wantModel(w,sedan,ask,taxi())) left=right=false;
        }
        if(job!=Social) {
            bool first=wantModel(w,w.weaponModel(l.gun),ask,reserve);
            bool second=l.gun==r.gun?first:wantModel(w,w.weaponModel(r.gun),ask,reserve);
            if(job==Guard && attempt>=3 && first!=second) {
                if(first) r.gun=l.gun; else l.gun=r.gun;
            } else if(!first || !second) return false;
        }
        if(job==Guard && left!=right) {
            if(!left) l.model=0;
            if(!right) r.model=0;
            return true;
        }
        if(attempt>=3 && left!=right) {
            if(left) r.model=l.model; else l.model=r.model;
            return true;
        }
        return left && right;
    }
    bool stationed(Native& w,Vec player,int attempt,Spec a,Spec b) {
#ifndef WZ_III
        const Venue& v=venues[venue];
        if(!post.exists) { post.site=venue; post.born=post.action=clockMs; }
        for(int i=0;i<2;i++) {
            Actor& guard=post.people[i];
            if(guard.id.ptr || !(i?b:a).model) continue;
            const Layout& plan=Works::layoutOf(w,venue);
            for(int k=0;k<4;k++) {
                // The same spot every time. The old formula is only a fallback.
                Vec p=plan.guarded?plan.guard[i]:guardPoint(venue,i,attempt*4+k);
                if(square(p-player)<2.6f*2.6f || square(p-player)>68*68 ||
                   !w.standBy(p,nullptr) || !valid(p) || std::fabs(p.z-v.front.z)>2.15f) continue;
                if(post.people[1-i].id.ptr && square(p-post.spot[1-i])<3.f) continue;
                Vec entry=p;
                bool walkIn=!(v.area && w.fadeCoversRoom()) && !w.faded() && !w.concealed(p,1.05f);
                if(walkIn) {
                    if(attempt<3 || v.area==2) continue;
                    // The customer may keep the entrance in view indefinitely.
                    // Walk in from the side, a recessed spot or behind the camera.
                    Vec offset=unit(player-p);
                    if(k==0) offset=across(v.out);
                    if(k==1) offset=across(v.out)*(-1.f);
                    if(k==2) offset=v.out;
                    entry=p+offset*(7.f+float(attempt%5)*2.45f);
                    if(k==3) entry=player+offset*11.f;
                    if(square(entry-player)<7*7 || square(entry-p)>26*26 ||
                        !w.stand(entry) || std::fabs(entry.z-p.z)>1.5f ||
                        !w.concealed(entry,1.12f) || !w.lane(entry,p)) continue;
                }
                guard.spec=i?b:a;
                guard.id=w.spawn(guard.spec,entry);
                if(!guard.id.ptr || !w.live(guard)) {
                    if(guard.id.ptr) w.undo(guard);
                    guard={};
                    break;
                }
                w.assignArea(guard,v.area);
                w.equip(guard);
                if(walkIn) {
                    guard.entering=true;
                    guard.ordered=clockMs;
                    guard.movingUntil=clockMs+16500;
                    w.walk(guard,p);
                } else {
                    w.face(guard,p+(plan.guarded?plan.guardOut:v.out));
                    hold(guard,p);
                }
                post.spot[i]=p;
                post.exists=true;
                char line[140];
                std::snprintf(line,sizeof(line),"Guard posted at %s, model=%d, pos=%.1f %.1f %.1f",
                    v.name,guard.spec.model,p.x,p.y,p.z);
                record(line);
                if(walkIn) record("Guard approaching post on foot");
                break;
            }
        }
        return post.people[0].id.ptr && post.people[1].id.ptr;
#else
        (void)w; (void)player; (void)attempt; (void)a; (void)b;
        return false;
#endif
    }
    bool footGroup(Native& w,Vec player,Vec forward,Job job,int attempt,Spec a,Spec b) {
        Pair group{};
        Vec center{},dest{},axis{};
        bool seats=false,byDoor=false;
#ifndef WZ_III
        if(job==Social && venue>=0) {
            const auto& v=venues[venue];
            group.site=venue;
            group.activity=v.activity;
            if(snack(group.activity) && !snacksHooked) group.activity=Activity::Talk;
            if(group.activity==Activity::Cards && !cardsHooked) group.activity=Activity::Talk;
            seats=group.activity==Activity::Cards;
            axis=attempt%3==2?v.out:across(v.out);
            center=meetingPoint(venue,attempt);
            if(!w.stand(center) || std::fabs(center.z-v.front.z)>1.75f || !worksRoom(center)) return false;
            byDoor=true;
        } else if(job==Social) {
            seats=cardsHooked && rng.roll(100)<62;
            if(seats) group.activity=Activity::Cards;
        }
#endif
        if(!byDoor) {
            if(!pathForTwo(w,player,forward,attempt,center,dest)) return false;
            axis=unit(dest-center);
            if(job==Social) {
                // Keep tables off the pedestrian path and away from traffic.
                Vec roadPoint{};
                if(w.node(center,roadPoint)) {
                    Vec towardRoad=unit(roadPoint-center);
                    Vec normal=across(axis);
                    center=center+normal*(dot(normal,towardRoad)>0?-1.65f:1.65f);
                    if(square(roadPoint-center)<5.f*5.f || !w.stand(center)) return false;
                } else if(seats) return false;
            }
        }
        if(job==Social && square(center-player)<(byDoor?4*4:9*9)) return false;
        bool faded=byDoor && roomId==17 && w.fadeCoversRoom();
        float spacing=job==Outing?1.02f:seats?seatAt:.96f;
        if(!offscreenPair(w,player,center,axis,spacing,group.spot,byDoor,faded)) return false;
        if(job==Outing) {
            for(int i=0;i<2;i++) {
                Vec p=dest+axis*(i?-1.f:1.f)+across(axis)*(i?.4f:-.4f);
                if(!w.stand(p) || !w.lane(group.spot[i],p)) return false;
                group.end[i]=p;
            }
            if(!group.create(w,a,b,true)) return false;
            patrol=group;
            patrol.stroll(w);
            return true;
        }
        if(seats) {
            if(!w.concealed(center,1.65f) || std::fabs(group.spot[0].z-center.z)>.12f ||
                std::fabs(group.spot[1].z-center.z)>.12f) return false;
            for(float s:{-1.f,1.f}) {
                Vec p=center+across(axis)*(.66f*s);
                if(!w.stand(p) || std::fabs(p.z-center.z)>.12f) return false;
            }
        }
        if(!group.create(w,a,b,false)) return false;
        group.sitting=seats;
        group.action=clockMs+2200;
        for(int i=0;i<2;i++) {
            auto& member=group.people[i];
            w.assignArea(member,roomId);
            w.unarmed(member);
            w.face(member,center);
#ifndef WZ_III
            if(snack(group.activity)) {
                runCommand(Command(0x0192).integer(member.id.ref));
            } else if(seats) {
                runCommand(Command(0x0192).integer(member.id.ref));
                runCommand(Command(0x0372).integer(member.id.ref).integer(24).integer(75000));
            } else
#endif
            chat(member,group.people[1-i],26500);
        }
#ifndef WZ_III
        if(snack(group.activity)) {
            noPoseLogged=false;
            refreshments.begin(group.people,group.activity,roomId);
        }
        if(seats) {
            table.center=center-Vec{0,0,1.02f};
            table.axis=axis; table.started=clockMs; table.seed=rng.next(); table.present=true;
        }
#endif
        friends=group;
        return true;
    }
    bool cruise(Native& w,Vec player,Vec forward,int attempt,Spec spec) {
        // Use the road segment itself for orientation. A car emerging from a
        // cross street may be on either side of the camera.
        Vec nearNode{};
        Vec local=player;
#ifndef WZ_III
        if(taxi()) local=venues[Depot].front;
#endif
        if(!spaceForCar()) return false;
        if(!w.node(local,nearNode) && !(taxi() && w.node(player,nearNode))) return false;
        // Far enough that nobody sees it appear, on a lane that really goes there
        // and pointing the way the traffic does. The cabs start by their depot.
        const float angle=2.399963f*float(attempt%30);
        const Vec dir=unit(forward),radial=dir*std::cos(angle)+across(dir)*std::sin(angle);
        const Vec probe=nearNode+radial*((taxi()?24.f:38.f)+float(attempt%5)*(taxi()?4.f:7.f));
        Lane lane{};
        if(!w.lane(probe,nearNode-probe,lane) || std::fabs(lane.at.z-nearNode.z)>(taxi()?3.8f:7.f)) return false;
        const Vec f=lane.dir,side=across(f);
        Vec p{};
        bool fits=false;
        for(float out:{lane.side,2.5f,1.55f}) {
            p=lane.at+side*out+f*2.f+Vec{0,0,.8f};
            fits=w.stand(p) && square(p-player)>=(taxi()?17*17:30*30) && square(p-player)<=(taxi()?56*56:84*84) &&
                w.concealed(p,3.3f) && w.lane(p,p+f*9.f);
            for(float x:{-1.f,1.f}) for(float y:{-1.f,1.f}) if(fits) {
                Vec corner=p+side*(x*.81f)+f*(y*1.9f);
                fits=w.stand(corner) && std::fabs(corner.z-p.z)<=.46f;
            }
            if(fits) break;
        }
        if(!fits) return false;
        float heading=std::atan2(-f.x,f.y)*57.29577951f;
        if(heading<0.f) heading+=360.f;
        DrivePath path{p-Vec{0,0,.96f},f,nearNode,0,heading};
        Support traffic{};
        car=traffic.cruise(w,spec,sedan,path);
        // Bikers ride together, one man on each bike.
        Vec behind=p-f*7.f+side*.5f;
        if(car.ptr && onTwoWheels(sedan) && w.stand(behind) && std::fabs(behind.z-p.z)<.9f && w.concealed(behind,2.6f)) {
            DrivePath second=path; second.start=behind-Vec{0,0,.96f};
            Support pal{}; pal.cruise(w,spec,sedan,second);
        }
        return car.ptr!=nullptr;
    }
    void respond(Native& w,Vec player,const Fight* fight) {
        if(!fight) {
            if(police.exists) police.release(w);
            policeTries=0;
            responded=false;
            policeAt=clockMs;
            return;
        }
        if(responded) { police.defend(w,fight,true); return; }
        // His own war is between him and the game's wanted level.
        if(fight->raid || !manager.cfg.police || fight->stage!=Stage::War || clockMs-fight->opened<1000u*manager.cfg.policeDelay ||
            !due(clockMs,policeAt) || policeTries>=15 || square(player-fight->center)>55*55) return;
        policeAt=clockMs+750;
        ++policeTries;
        int alive[2]{};
        for(int i=0;i<fight->total();i++) {
            const auto& a=fight->actors[i];
            if(!a.retreat && a.id.ptr && w.live(a)) ++alive[fight->team(i)];
        }
        if(!alive[0] || !alive[1] || alive[0]+alive[1]<4 || !w.room(5) ||
            !w.inspect(1).loaded() || !wantModel(w,w.weaponModel(pistol),true)) return;
        Pair response{};
        Vec start{},end{};
        if(!pathForTwo(w,fight->center,fight->axis,policeTries,start,end) ||
            square(start-fight->center)>33*33 ||
            !offscreenPair(w,player,start,unit(end-start),1.05f,response.spot,false)) return;
        // CPopulation takes a cop subtype for PEDTYPE_COP. The resulting street
        // officer uses ped model 1, which is checked before issuing any order.
        for(int i=0;i<2;i++) {
            Actor& a=response.people[i];
            a.spec={6,1,pistol};
            a.id=w.spawn({6,0,pistol},response.spot[i]);
            if(!a.id.ptr || !w.live(a)) {
                for(int k=i;k>=0;k--) if(response.people[k].id.ptr) w.undo(response.people[k]);
                return;
            }
        }
        for(auto& a:response.people) w.equip(a);
        response.exists=responded=true;
        response.action=clockMs;
        police=response;
        police.defend(w,fight,true);
        record("Two police officers responding to prolonged street war");
    }
#ifndef WZ_III
    // Back to the wall, face to the street. Guards who walked in, or came back
    // from a fight, used to keep whatever direction they arrived with.
    void attend(Native& w,const Fight* fight) {
        if(fight || !due(clockMs,facingAt)) return;
        facingAt=clockMs+1700;
        const Vec facing=layouts[venue].guarded?layouts[venue].guardOut:venues[venue].out;
        for(int i=0;i<2;i++) {
            auto& a=post.people[i];
            if(!a.id.ptr || !w.live(a) || !w.canAct(a) || a.entering || w.walking(a) || w.hostile(a)) continue;
            const Vec d=w.position(a)-post.spot[i];
            if(dot(d,d)>.9f*.9f) {
                a.entering=true; a.ordered=clockMs; a.movingUntil=clockMs+14000;
                w.walk(a,post.spot[i]);
            } else if(w.turnedAway(a,facing)) {
                w.face(a,post.spot[i]+facing*4.f);
                hold(a,post.spot[i]);
            }
        }
    }
#endif
    // Everybody this mod has put on the street, except fighters and police.
    bool holds(void* p) const {
        if(gangs.holds(p) || works.holds(p)) return true;
#ifndef WZ_III
        if(residents.holds(p)) return true;
#endif
        for(const Pair* g:{&patrol,&friends,&post}) if(g->exists) for(const auto& a:g->people) if(a.id.ptr==p) return true;
        return false;
    }
    void maintain(Native& w,Vec player,const Fight* fight,bool property) {
        if(post.exists) {
            // A lost guard can be replaced after a pause, even if the other survives.
            if(property && !fight && clockMs-post.born>52000 && !post.complete(w)) {
                for(int i=0;i<2;i++) if(!w.live(post.people[i])) {
                    post.people[i]={}; post.mark[i]={};
                }
                post.born=clockMs;
                schedule.later(Guard,clockMs,0);
            }
            if(!property || post.site!=venue || (!w.live(post.people[0]) && !w.live(post.people[1]))) {
                post.release(w);
                schedule.later(Guard,clockMs,property?49000:1500);
            } else if(!post.held(fight)) {
#ifndef WZ_III
                attend(w,fight);
#endif
                post.defend(w,fight && !fight->faceOff && fight->stage==Stage::War?fight:nullptr,false);
            }
        }
        if(patrol.exists && !patrol.held(fight)) {
            bool stop=!patrol.complete(w) || square(player-patrol.spot[0])>65*65 ||
                clockMs-patrol.born>56000;
            if(!stop && fight && square(w.position(patrol.people[0])-fight->center)<30*30) stop=true;
            if(stop) {
                patrol.release(w); schedule.later(Outing,clockMs,13000);
            } else patrol.stroll(w);
        }
        if(friends.exists && !friends.held(fight)) {
            bool seated=friends.sitting;
            bool stop=!friends.complete(w) || square(player-friends.spot[0])>65*65 ||
                (fight && square(friends.spot[0]-fight->center)<35*35);
            for(int i=0;i<2 && !stop;++i) {
                const auto& a=friends.people[i];
                if(square(w.position(a)-friends.spot[i])>1.15f || w.hp(a)<friends.health[i]) stop=true;
#ifndef WZ_III
                if(seated && clockMs-friends.born>1300 && field<int>(a.id.ptr,0x258)!=24) stop=true;
#endif
            }
#ifndef WZ_III
            if(!stop && snack(friends.activity) && !noPoseLogged && !refreshments.reported &&
               clockMs-friends.born>6000 && square(player-friends.spot[0])<18*18 &&
               !w.concealed(friends.spot[0],1.1f)) {
                noPoseLogged=true;
                record("Venue scene visible but hand pose not confirmed");
            }
#endif
            if(!stop && (seated || snack(friends.activity)) && due(clockMs,friends.action)) {
                // Alternate short glances across the table during a hand.
                int side=rng.roll(2);
                w.glance(friends.people[side],friends.people[1-side]);
                friends.action=clockMs+3200+rng.roll(3200);
            }
            if(stop && seated && clockMs-friends.born<2500u) record("Card game interrupted during seating");
            if(!stop && clockMs-friends.born>(seated?50500u:snack(friends.activity)?64000u:26000u)) {
                stop=!seated || w.concealed(friends.spot[0],2.6f) || clockMs-friends.born>73000;
            }
            if(stop) {
                friends.release(w);
                schedule.later(Social,clockMs,venue>=0?5700:16000);
            }
        }
    }
    bool ownsEstate=false;
    Time estateAt=0;
    bool estateOwned(Native& w) {
#ifndef WZ_III
        if(!estateAt || due(clockMs,estateAt)) {
            estateAt=clockMs+5000;
            Settings story{};
            ownsEstate=propertyOwned(Estate,story,[](int k){return read<Byte>(0xA10AFD+k)==1;},w.mansionBlip());
            unsigned held=0;                       // no gang of his own yet, no blocks
            for(int i=0;i<blockCount && ownsEstate;++i)
                if(propertyOwned(blocks[i].site,story,[](int k){return read<Byte>(0xA10AFD+k)==1;},false)) held|=1u<<i;
            blocksHeld=held;
        }
#else
        (void)w;
#endif
        return ownsEstate;
    }
    void tick(Native& w,Vec player,Vec forward,bool allowed,int area=0) {
        const Settings& cfg=manager.cfg;
        if(!cfg.enabled || !allowed || (!cfg.streetLife && !cfg.police)) {
            if(initialized) release(w);
            return;
        }
        if(initialized && roomId!=area) release(w);
        if(!initialized) {
            roomId=area;
            initialized=true; rng.state=manager.rng.state|1u;
            schedule.start(clockMs); poll=policeAt=clockMs;
        }
        if(!due(clockMs,poll) && !(police.exists && manager.state!=State::Active)) return;
        // Finding work places is done in small steps, so take them quickly.
        poll=clockMs+((area && w.fadeCoversRoom()) || w.faded()?70:works.plan?110:245);
        const Fight* fight=manager.state==State::Active?&manager.fight:nullptr;
        respond(w,player,fight);
        if(!cfg.streetLife) return;
        int site=-1;
#ifndef WZ_III
        site=closestVenue(player,area,[&](int which) {
            return propertyOwned(which,cfg,[](int k){return read<Byte>(0xA10AFD+k)==1;},
                estateSite(which) && w.mansionBlip());
        });
#endif
        if(site!=venue) {
#ifndef WZ_III
            if(residents.started) residents.release(w);
#endif
            venue=site;
            arrived=clockMs;
            if(post.exists) post.release(w);
            if(friends.exists) friends.release(w);
            schedule.later(Guard,clockMs,0);
            schedule.later(Social,clockMs,250);
            if(venue>=0) {
                if(patrol.exists) patrol.release(w);
                schedule.later(Outing,clockMs,1400);
                schedule.crew[Traffic]={};
                schedule.attempts[Traffic]=0;
                sedan=0;
                if(taxi()) schedule.later(Traffic,clockMs,1800);
#ifndef WZ_III
                record(venues[venue].name);
#endif
            } else {
                schedule.crew[Traffic]={};
                schedule.attempts[Traffic]=0;
                sedan=0;
            }
        }
        bool property=venue>=0;
        maintain(w,player,fight,property);
        bool atHome=false;
        int shop=venue; Crew staff=vercetti;
        if(shop<0 && !area && cfg.rivalWork && cfg.crew>0 && manager.speed<24.f) {
            shop=operationNear(player,works.site);
#ifdef WZ_III
            // Joey's garage stands in Trenton, where nobody holds the streets.
            if(shop>=0) { staff=turf(placeOf(shop).front,false); if(!staff.pedType) staff=operationCrew(shop); }
#else
            if(shop>=0) { staff=turf(placeOf(shop).front,estateOwned(w)); if(!staff.pedType || (staff.pedType==11 && !cfg.goons)) shop=-1; }
#endif
        }
        works.tick(w,player,shop,fight,staff);
#ifdef WZ_III
        beside=works.plan && square(player-placeOf(works.site).front)<84.f*84.f;
        gangs.cap=beside?1:9;
#else
        gangs.cap=works.plan && venue<0?1:9;
#endif
#ifndef WZ_III
        atHome=cfg.mansionLife && estateSite(venue);
        if(atHome && residents.tick(w,venue,player,post,rng,fight)) return;
#endif
        bool quiet=manager.state==State::Idle && !atHome;
        const bool estate=estateOwned(w);
        if(cfg.gangLife && !area) gangs.tick(w,player,forward,fight,venue,estate,quiet);
        if(fight && fight->raid) return;                 // nobody else strolls in now
        // A business with its own crew needs no extra strollers or hangouts.
        const bool staffed=works.plan!=nullptr;
        bool nearbyCar=car.ptr && vehicle(car.ref)==car.ptr &&
            square(player-field<Vec>(car.ptr,0x34))<95*95;
        // The beach side has no gangs, only what belongs to his own places.
        const bool peaceful=!property && !turf(player,estate).pedType;
        bool enabled[JobCount]={property && (!post.people[0].id.ptr || !post.people[1].id.ptr) &&
            (!fight || square(player-fight->center)>44*44),
            !peaceful && !staffed && !area && quiet && cfg.foot && !patrol.exists && (property || !cfg.gangLife),
            !peaceful && !staffed && (!area || property) && quiet && cfg.social && !friends.exists && (property || !cfg.gangLife),
            !peaceful && !area && quiet && cfg.cruising && (!nearbyCar || taxi())};
        int slot=schedule.pick(clockMs,enabled);
        if(slot<0 || !w.room(6)) return;
        Job job=Job(slot);
        int attempt=schedule.attempts[job]++;
        Crew& crew=schedule.crew[job];
        if(!crew.name) crew=neighborhood(player,rng,property,estate);
#ifndef WZ_III
        if(!cfg.goons && crew.pedType==11) crew=diaz;
#endif
        Spec a{},b{};
        bool ok=false;
        bool ready=models(w,job,crew,attempt,a,b);
        if(ready) {
            if(job==Guard) ok=stationed(w,player,attempt,a,b);
            else if(job==Traffic) ok=cruise(w,player,forward,attempt,a);
            else ok=footGroup(w,player,forward,job,attempt,a,b);
        }
        if(ok) {
            event(job,crew,friends.sitting);
            schedule.later(job,clockMs,job==Traffic?cfg.cruiseGap*1000u:0);
        } else if(attempt>=17) {
#ifndef WZ_III
            if(property && (job==Guard || job==Social || (job==Traffic && taxi()))) {
                const char* role=job==Guard?"guards":job==Traffic?"cab patrol":"hangout";
                char line[240];
                int n=std::snprintf(line,sizeof(line),"%s - %s waiting for %s",venues[venue].name,role,
                    ready?(job==Traffic?"a clear road":"a screened spot"):"models (state/flags/renderable)");
                if(!ready) {
                    int ids[]={95,job==Traffic?216:96,w.weaponModel(pistol),w.weaponModel(uzi)};
                    for(int id:ids) {
                        if(job==Social && id>96) break;
                        auto s=w.inspect(id);
                        if(n>0 && n<190) n+=std::snprintf(line+n,sizeof(line)-n," %d=%d/%02X/%d",
                            id,s.state,unsigned(s.flags),int(s.renderable));
                    }
                }
                record(line);
            }
#endif
            schedule.later(job,clockMs,job==Guard?2100:5600);
        }
        else schedule.next[job]=clockMs+(job==Guard?480u:360u);
    }
};
StreetLife streetLife{};
