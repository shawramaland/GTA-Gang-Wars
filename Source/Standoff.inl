// Included inside Fight. What happens before the first shot and after the last.
template<class World>
void enlist(World& w,Actor& a) {
    w.prime(a,aim,grit);
    a.full=w.hp(a);
    a.drawn=true;
    if(stage==Stage::Standoff) { w.unarmed(a); a.drawn=false; w.heed(a,false); a.patient=true; }
    else if(waves) a.engageAt=0;
}

// The first shot. One crew starts it, everyone else takes a moment to react.
template<class World>
void open(World& w,Time now,const bool* alive,const char* why) {
    stage=Stage::War;
    opened=now;
    int order[2]{};
    for(int i=0;i<total();++i) if(alive[i]) {
        auto& a=actors[i];
        const int t=team(i),place=order[t]++;
        if(!a.drawn) { w.draw(a); a.drawn=true; }
        if(a.patient) { w.heed(a,true); a.patient=false; }
        if(a.settled || a.entering) w.cancelMove(a);
        a.entering=a.moving=false;
        a.target=-1;
        a.engageAt=now+Time((t==lead?0:350)+place*(90+decisions.roll(140))+decisions.roll(260));
        if(t==lead && !place) a.engageAt=now;
        a.stays=place%3==0;     // fires from where he stands while the others run for cover
        a.nextAction=a.engageAt+1700+decisions.roll(3600);
        a.last=w.hp(a); a.seen=now;
    }
    for(int t=0;t<2;++t) arrival[t]=now+3600+decisions.roll(3200);
    w.log(why);
}

// Two crews on the same street, no shooting yet. They walk up, line up, talk
// back, and pull their guns out one at a time.
template<class World>
bool brood(World& w,Time now,Vec player,const bool* alive,const Vec* pos,const int* remaining) {
    scout(w,2);     // both sides look for cover while they still talk
    int ready[2]{};
    bool provoked=false;
    const Time age=now-since;
    for(int i=0;i<total();++i) {
        auto& a=actors[i];
        if(!a.id.ptr || a.retreat) continue;
        const int t=team(i);
        if(!alive[i]) { provoked|=w.same(a); continue; }
        if(w.hp(a)<a.full-1.5f) provoked=true;
        if(!w.canAct(a)) continue;
        if(w.hostile(a)) {
            // The game's own gang AI jumped the gun. Hold him back at first.
            if(age>tension*6u/10u) provoked=true;
            else { w.cancelMove(a); w.stay(a); a.entering=a.moving=false; a.settled=true; }
        }
        if(a.entering) {
            const bool there=square(pos[i]-a.destination)<1.9f*1.9f;
            if(!there && !due(now,a.movingUntil) && (now-a.ordered<900 || w.running(a) || w.walking(a))) continue;
            w.cancelMove(a);
            a.entering=a.moving=false;
            a.settled=true;
            w.face(a,rally[1-t]+(pos[i]-rally[t])*.4f);
            w.stay(a);
        }
        ++ready[t];
        if(!a.drawn && age>tension*(55u+Time(i*7%36))/100u) {
            a.drawn=true;
            w.draw(a);
        }
    }
    // Somebody already got hurt, or the player walked into the middle armed.
    if(provoked) { open(w,now,alive,"Standoff broken early - shots fired"); return true; }
    if(!remaining[0] || !remaining[1]) { open(w,now,alive,"Standoff broken early - shots fired"); return true; }
    if(due(now,nextGesture)) {
        // One at a time, and never the same rhythm. Both sides answer each other.
        nextGesture=now+650+decisions.roll(1250);
        const int first=decisions.roll(total());
        for(int k=0;k<total();++k) {
            const int i=(first+k)%total();
            auto& a=actors[i];
            if(!alive[i] || !a.settled || !w.canAct(a)) continue;
            const int t=team(i);
            w.face(a,square(player-pos[i])<4.5f*4.5f && decisions.roll(3)==0 ? player : rally[1-t]);
            w.taunt(a,1500+decisions.roll(1300));
            ++maneuvers;
            break;
        }
    }
    const int need=std::min(3,front);
    const bool assembled=ready[0]>=need && ready[1]>=need;
    if(age<tension || (!assembled && age<tension+9000u)) return true;
    if(decisions.roll(100)<backOff) {
        outcome="Crews stared each other down and backed off";
        cooling=true;
        return false;
    }
    open(w,now,alive,"Standoff over - shots fired");
    return true;
}

bool settleDown(Time now,int side) {
    if(holdFor<=0) return false;
    stage=Stage::Aftermath;
    winner=side;
    mobilizing=false;
    holdUntil=now+Time(holdFor);
    nextGesture=now+900;
    for(auto& a:actors) { a.settled=false; a.engageAt=now+400+decisions.roll(2400); }
    return true;
}

// A crew that has nobody left to call does not stand there until the last man.
template<class World>
bool rout(World& w,Time now,bool* alive,const Vec* pos,int* remaining) {
    if(now-opened<9000u) return false;
    for(int t=0;t<2;++t) {
        const bool spent=!mobilizing || sent[t]>=side();
        if(!spent || (backup && relief!=1-t) || !remaining[t] || remaining[t]>2 || peak[t]<4 ||
           remaining[1-t]<remaining[t]+2 || decisions.roll(100)>=22) continue;
        for(int i=0;i<total();++i) if(alive[i] && team(i)==t) {
            int closest=-1;
            float best=1e8f;
            for(int j=0;j<total();++j) if(alive[j] && team(j)!=t) {
                const float d=square(pos[j]-pos[i]);
                if(d<best) { best=d; closest=j; }
            }
            if(closest<0 || !w.canAct(actors[i])) continue;
            loosen(w,actors[i]);
            w.flee(actors[i],actors[closest]);
            actors[i].retreat=true;
            alive[i]=false;
        }
        w.log("Losing crew broke and ran");
        return settleDown(now,1-t);
    }
    return false;
}

// The winners stay for a bit: lower the guns, look at the damage, talk.
template<class World>
bool holdStreet(World& w,Time now,Vec player,const bool* alive,const Vec* pos) {
    (void)player;
    int left=0;
    for(int i=0;i<total();++i) if(alive[i]) {
        auto& a=actors[i];
        ++left;
        if(!w.canAct(a) || !due(now,a.engageAt)) continue;
        if(a.settled && w.hostile(a)) continue; // hit by someone else: the game handles it
        if(!a.settled) {
            loosen(w,a);
            w.cancelMove(a);
            a.settled=true;
            a.target=-1;
            // Every other man walks up to where the other crew stood.
            if(i%2) {
                Vec p=center+unit(pos[i]-center)*(1.8f+decisions.jitter(1.1f))+across(axis)*decisions.jitter(4.f);
                if(w.stand(p) && w.lane(pos[i],p)) { w.walk(a,p); a.entering=true; a.movingUntil=now+5200; continue; }
            }
            a.entering=false;
            w.face(a,center);
            w.stay(a);
        } else if(a.entering && (due(now,a.movingUntil) || !w.walking(a))) {
            a.entering=false;
            if(w.walking(a)) w.cancelMove(a);
            w.face(a,center);
            w.stay(a);
        }
        if(a.drawn && holdUntil-now<Time(holdFor/2)) { a.drawn=false; w.unarmed(a); }
    }
    if(!left || due(now,holdUntil)) return false;
    if(due(now,nextGesture)) {
        nextGesture=now+900+decisions.roll(1500);
        const int first=decisions.roll(total());
        for(int k=0;k<total();++k) {
            const int i=(first+k)%total();
            if(!alive[i] || !actors[i].settled || actors[i].entering || !w.canAct(actors[i])) continue;
            w.taunt(actors[i],1400+decisions.roll(1400));
            break;
        }
    }
    return true;
}
