// Included inside Fight so the same AI decisions run in the plugin and test street.
template<class World>
bool callBackup(World& w, Time now, Vec player, const bool* alive, const int* remaining) {
    if(!backup) return false;
    if(relief<0) {
        if(!remaining[0] || !remaining[1] || remaining[0]==remaining[1] || now-opened<3600) return false;
        int losing=remaining[0]<remaining[1]?0:1;
        if(remaining[losing]>=sent[losing] || remaining[losing]>liveLimit-2) return false;
        relief=remaining[0]<remaining[1]?0:1;
        calledAt=now;
        reliefAt=now+1800+decisions.roll(1800);
        w.log("Losing crew called for backup");
    }
    if(!remaining[1-relief]) { backup=false; return false; }
    if(transport && now-calledAt<10500) return true;
    if(!due(now,reliefAt)) return true;
    if(++tries>7 || now-opened>(waves?70000u:30000u) || square(player-center)>58*58) { backup=false; return false; }
    // Delivery seats are reserved in deploy(). A failed delivery can
    // fall back to this path only if no backup car was dispatched.
    int n=std::min(2,liveLimit-remaining[relief]);
    if(n<=0 || !w.room(n)) return true;

    int pick=-1;
    for(int i=0;i<count;++i) if(alive[i] && team(i)!=relief) { pick=i; break; }
    if(pick<0) return false;
    int made=0;
    for(int i=0;i<n;++i) {
        Vec p{},goal{};
        if(!locate(w,player,relief,p,goal) || (made && square(p-spots[count])<3.f)) continue;
        Spec s{};
        for(int j=0;j<side();++j) {
            auto candidate=actors[relief*side()+(i+j)%side()].spec;
            if(candidate.gun!=rifle && w.available(candidate)) { s=candidate; break; }
        }
        if(!s.model) continue;
        Actor a{};
        a.spec=s;
        a.id=w.spawn(s,p);
        if(!a.id.ptr) continue;
        if(!w.live(a)) { w.undo(a); continue; }

        actors[count+made]=a;
        spots[count+made]=p;
        w.equip(a);
        enlist(w,actors[count+made]);
        send(w,count+made,goal,now,false);
        ++made;
    }
    if(made) {
        reinforcements=made;
        backup=false;
        w.log(made==2?"Backup arrived - two on foot":"Backup arrived - one on foot");
    }
    return true;
}

template<class World>
void maneuver(World& w, Actor& a, Vec pos, Vec enemy, Time now) {
    Vec approach=unit(enemy-pos);
    Vec sideStep=across(approach)*(decisions.roll(2)?1.f:-1.f);
    // Test both sides. Vehicle cover blocks the low ray but leaves the
    // building-only view open. Don't send anyone through a wall or a car.
    for(int k=0;k<2;++k) {
        Vec p=pos+sideStep*(k?-3.3f:3.3f)-approach*decisions.jitter(1.25f);
        if(!w.stand(p) || !valid(p) || std::fabs(p.z-pos.z)>1.15f ||
           !w.lane(pos,p) || !w.visible(p,enemy)) continue;
        bool cover=!w.lane(p-Vec{0,0,.40f},enemy);
        if(!cover && (k==0 || decisions.roll(100)>=60)) continue;
        w.move(a,p);
        a.moving=true;
        a.movingUntil=now+(cover?2000:1350);
        return;
    }
    w.duck(a,750+decisions.roll(650));
}

template<class World>
bool update(World& w, Time now, Vec player) {
    if(raid) return updateRaid(w,now,player);
    bool alive[capacity]{};
    int remaining[2]{};
    Vec pos[capacity]{};
    for(int i=0;i<total();++i) {
        if(actors[i].id.ptr && !actors[i].retreat && w.live(actors[i])) {
            pos[i]=w.position(actors[i]);
            if(square(pos[i]-center)<65.f*65.f) { alive[i]=true; ++remaining[team(i)]; }
        }
    }
    if(stage==Stage::Standoff) return brood(w,now,player,alive,pos,remaining);
    if(stage==Stage::Aftermath) return holdStreet(w,now,player,alive,pos);
    // Reserve arrivals keep a fight alive through short losses or culling.
    for(int t=0;t<2;++t) {
        peak[t]=std::max(peak[t],remaining[t]);
        if(remaining[t]==0 && mobilizing && sent[t]<side()) arrival[t]=now;
    }
    const bool canReturn=mobilizing && (remaining[0] || sent[0]<side()) &&
                         (remaining[1] || sent[1]<side());
    if(!remaining[0] && !remaining[1]) return canReturn;
    if(waves && rout(w,now,alive,pos,remaining)) return true;
    // A slower opening lets both pairs approach and square up. Break on casualties.
    if(faceOff && (remaining[0]<sent[0] || remaining[1]<sent[1])) faceOff=false;
    if(faceOff && now-since<3600u && remaining[0] && remaining[1]) {
        for(int i=0;i<count;++i) if(alive[i] && actors[i].entering &&
            square(pos[i]-actors[i].destination)<2.4f*2.4f && w.canAct(actors[i])) {
            w.cancelMove(actors[i]);
            w.face(actors[i],rally[1-team(i)]);
            actors[i].entering=actors[i].moving=false;
        }
        return true;
    }
    faceOff=false;
    bool pending=callBackup(w,now,player,alive,remaining);
    if(!remaining[0] || !remaining[1]) {
        if(pending || canReturn) return true;
        return waves && settleDown(now,remaining[0]?0:1);
    }
    if(waves && tactics) { battle(w,now,alive,pos,remaining); return true; }
    bool acted=false;
    for(int i=0;i<total();++i) if(alive[i]) {
        auto& a=actors[i];
        int t=team(i);
        if(!w.canAct(a) || !due(now,a.engageAt)) continue;
        if(a.entering) {
            bool arrived=square(pos[i]-a.destination)<2.4f*2.4f;
            if(!arrived && !due(now,a.movingUntil) && (now-a.ordered<900 || w.running(a))) continue;
            a.entering=false;
        }
        bool lost=a.target<0 || !alive[a.target];
        bool resume=a.moving;
        if(resume) {
            if(!lost && !due(now,a.movingUntil) && w.running(a)) continue;
            if(w.running(a) || w.walking(a)) w.cancelMove(a);
            a.moving=false;
        }
        if(tactics && !lost && !resume && !acted && due(now,a.nextAction)) {
            a.nextAction=now+4200+decisions.roll(4200);
            if((!mobilizing || sent[t]==side()) && remaining[t]==1 && remaining[1-t]>=2 && !pending && w.hp(a)<36.f && decisions.roll(100)<60) {
                w.flee(a,actors[a.target]);
                a.retreat=true;
                alive[i]=false;
                --remaining[t];
                w.log("Wounded survivor broke away");
                return waves && settleDown(now,1-t);
            }
            if(remaining[t]>1 && square(pos[i]-pos[a.target])>5*5 && w.engaged(a,actors[a.target])) {
                maneuver(w,a,pos[i],pos[a.target],now);
                ++maneuvers;
                acted=true;
                continue;
            }
        }
        if(!lost && !resume && (now-a.ordered<2200 || w.engaged(a,actors[a.target]))) continue;
        // Rank using distances, then ray-test only the closest three.
        int nearest[3]={-1,-1,-1};
        float rank[3]={1.e8f,1.e8f,1.e8f};
        for(int j=0;j<total();++j) if(alive[j] && team(j)!=t) {
            float cost=square(pos[j]-pos[i]);
            int candidate=j;
            for(int k=0;k<3;++k) if(cost<rank[k]) {
                std::swap(cost,rank[k]);
                std::swap(candidate,nearest[k]);
            }
        }
        int pick=nearest[0];
        for(int j:nearest) if(j>=0 && w.lane(pos[i],pos[j])) { pick=j; break; }
        if(pick>=0) {
            w.attack(a,actors[pick]);
            a.target=pick;
            a.ordered=now;
        }
    }
    return true;
}
