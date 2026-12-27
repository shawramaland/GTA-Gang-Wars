// Each gang uses a screened entrance and a separate destination on the street.
// No pending slot contains a ped until the visibility and occupancy checks pass.
template<class World>
bool entrance(World& w, Vec player, int teamIndex, Vec candidate, Vec goal, Vec& result) {
    ++entryChecks;
    Vec d=candidate-player;
    if(square(d)<11.f*11.f || square(d)>53.f*53.f || !valid(candidate)) return false;
    if(!w.stand(candidate) || !valid(candidate) || std::fabs(candidate.z-goal.z)>3.2f ||
        std::fabs(candidate.z-player.z)>5.f || square(candidate-goal)>24.f*24.f) return false;
    if(!w.concealed(candidate,1.15f) || !w.lane(candidate,goal)) return false;
    if(teamIndex==1 && square(candidate-gates[0])<7.f*7.f) return false;
    result=candidate;
    return true;
}

// On a long boulevard the view can cover every approach ahead. Let a
// nearby fight break out behind the camera instead of materializing in view.
template<class World>
bool boulevard(World& w, const Frame& f, Random& rng) {
    Vec travel=unit(f.forward);
    Vec mid{};
    Vec probe=f.player-travel*(16.f+rng.jitter(3.f));
    if(!w.street(probe,mid) || !valid(mid) || square(mid-f.player)>32.f*32.f ||
       std::fabs(mid.z-f.player.z)>4.f) return false;
    // A road node can be far along the block. Keep the action within earshot.
    mid=mid*.46f+probe*.54f;
    axis=across(travel);
    float gap=4.2f+rng.jitter(.9f);
    for(int t=0;t<2;++t) {
        Vec p=mid+axis*(t?gap:-gap)+travel*rng.jitter(3.f);
        if(!w.stand(p) || !valid(p) || std::fabs(p.z-f.player.z)>3.5f ||
           square(p-f.player)<9.f*9.f) return false;
        rally[t]=p;
    }
    if(!w.lane(rally[0],rally[1]) || std::fabs(rally[0].z-rally[1].z)>2.f) return false;
    center=(rally[0]+rally[1])*.5f;
    for(int t=0;t<2;++t) {
        bool found=false;
        for(int k=0;k<3 && !found;++k) {
            Vec p=rally[t]-travel*(5.5f+3.f*k+rng.jitter(2.f))+axis*rng.jitter(.95f);
            found=entrance(w,f.player,t,p,rally[t],gates[t]);
        }
        if(!found) return false;
        inward[t]=unit(rally[t]-gates[t]);
    }
    faceOff=false;
    pattern=0;
    return true;
}

template<class World>
bool place(World& w, const Frame& f, Random& rng) {
    if(raid) return placeRaid(w,f);
    int turn=attempts++;
    if(turn>=14 && (turn%5==4 || turn>=48)) return boulevard(w,f,rng);
    Vec face=unit(f.forward), cross=across(face);
    float sign=((turn+lead)%2?1.f:-1.f);
    // Alternate a bend ahead, a crossing on the flank, and a nearer intersection.
    // Prefer an encounter ahead of a moving car. Widen the search on retries.
    int style=(pattern+turn/2)%3;
    float forward=f.driving ? 29.f : 19.f;
    if(style==1) forward=f.driving?18.f:9.f;
    if(style==2) forward=f.driving?22.f:14.f;
    if(turn>=14) forward-=f.driving?7.f:4.f;
    float lateral=style==0?4.f:style==1?17.f:8.f;
    if(turn>=28 && !f.driving) { forward=(turn%4<2?-14.f:6.f); lateral=13.f; }
    Vec probe=f.player+face*(forward+rng.jitter(4.f))+cross*(sign*lateral+rng.jitter(4.f));
    Vec mid{};
    if(!w.street(probe,mid) || !valid(mid) || std::fabs(mid.z-f.player.z)>4.6f) return false;
    Vec delta=mid-f.player;
    if(square(delta)<12.f*12.f || square(delta)>46.f*46.f ||
       (f.driving && dot(delta,face)<7.f)) return false;
    // Don't insist the two crews be visible to the player. Require a short
    // open line between their destinations so they can actually engage.
    axis=(style==1 || (turn%5==4 && !driveBy))?face:cross;
    axis=unit(axis+across(axis)*rng.jitter(.46f));
    float gap=(driveBy?8.5f:7.3f)+rng.jitter(1.1f);
    if(turn>22) gap-=1.5f;
    for(int t=0;t<2;++t) {
        Vec p=mid+axis*((t?1.f:-1.f)*gap)+across(axis)*rng.jitter(2.4f);
        if(!w.stand(p) || !valid(p) || std::fabs(p.z-f.player.z)>4.4f ||
           square(p-f.player)<8.f*8.f) return false;
        rally[t]=p;
    }
    if(std::fabs(rally[0].z-rally[1].z)>2.6f || !w.lane(rally[0],rally[1])) return false;
    center=(rally[0]+rally[1])*.5f;
    if(square(center-f.player)>32.f*32.f &&
       !w.visible(f.player+Vec{0,0,.7f},center+Vec{0,0,.6f})) return false;
    if(pattern!=0 && !f.driving && turn<4 && !f.request && w.concealed(center,1.f)) return false;
    for(int t=0;t<2;++t) {
        Vec outward=axis*(t?1.f:-1.f);
        Vec sideways=across(outward)*(rng.roll(2)?1.f:-1.f);
        Vec dirs[]={outward,unit(outward+sideways*1.4f),unit(outward-sideways*1.5f),
                    unit(outward-face*1.8f),unit(outward*.48f-face),sideways};
        bool found=false;
        for(int k=0;k<6 && !found;++k) {
            float length=(k==0?5.5f:k<3?10.f:k==3?15.f:k==4?19.f:12.f)+rng.jitter(2.f);
            Vec p=rally[t]+dirs[k]*length;
            if(dot(p-center,outward)<1.5f) continue;
            found=entrance(w,f.player,t,p,rally[t],gates[t]);
        }
        if(!found) return false;
        inward[t]=unit(rally[t]-gates[t]);
    }
    return true;
}

template<class World>
void send(World& w,int i,Vec goal,Time now,bool engage) {
    auto& a=actors[i];
    a.nextAction=now+2600+decisions.roll(3700);
    a.ordered=now;
    if(engage) {
        a.target=team(i)==0?side():0;
        w.attack(a,actors[a.target]);
        return;
    }
    a.destination=goal;
    a.entering=a.moving=true;
    float length=std::sqrt(square(spots[i]-goal));
    const bool stroll=stage==Stage::Standoff && length<15.f;
    a.movingUntil=now+Time(stroll?std::clamp(length*820.f,1500.f,12500.f):std::clamp(length*230.f,750.f,4350.f))+decisions.roll(350);
    if(stroll || (faceOff && now-since<3000)) w.walk(a,goal);
    else w.move(a,goal);
}

template<class World>
bool start(World& w,Time now) {
    if(raid) return startRaid(now);
    if(!w.room(2)) return false;
    for(int t=0;t<2;++t) {
        int i=t*side();
        auto& a=actors[i];
        spots[i]=gates[t];
        a.id=w.spawn(a.spec,spots[i]);
        if(!a.id.ptr || !w.live(a)) {
            for(int j=t;j>=0;--j) if(actors[j*side()].id.ptr) w.undo(actors[j*side()]);
            return false;
        }
    }
    // Only the two scouts are created here. All other actors arrive on later frames.
    since=now;
    if(stage==Stage::War) opened=now;
    bool hot=stage==Stage::War && pattern==0 && square(gates[0]-gates[1])<31.f*31.f && w.lane(gates[0],gates[1]);
    for(int t=0;t<2;++t) {
        int i=t*side();
        w.equip(actors[i]);
        enlist(w,actors[i]);
        send(w,i,rally[t],now,hot);
        sent[t]=peak[t]=1;
        arrival[t]=now+110+decisions.roll(135)+(lead==t?0:260);
    }
    mobilizing=true;
    nextEntry=now+100;
    return true;
}

template<class World>
bool locate(World& w, Vec player, int t, Vec& p, Vec& goal) {
    Vec cross=across(inward[t]);
    // Recheck the actual camera and collisions for every arrival. A player
    // turning toward an entrance can force a new approach or delay a wave.
    for(int k=0;k<(stalled>=3?6:4);++k) {
        float width=k<2?4.5f:9.5f;
        Vec seed=gates[t]+cross*decisions.jitter(width)+inward[t]*decisions.jitter(4.8f);
        if(k==3) seed=rally[t]+unit((rally[t]-center)+cross*decisions.jitter(11.f))*(9.f+decisions.jitter(5.f));
        if(k>=4) {
            // A camera turn or a parked car may close the original approach.
            Vec flank=axis*(t?1.f:-1.f);
            Vec edge=across(flank)*(k==4?1.f:-1.f);
            seed=rally[t]+flank*(3.f+decisions.jitter(4.f))+edge*(16.f+decisions.jitter(4.f));
        }
        if(dot(seed-center,axis)*(t?1.f:-1.f)<1.f) continue;
        goal=rally[t]+cross*decisions.jitter(4.8f)+inward[t]*decisions.jitter(2.1f);
        if(!w.stand(goal) || !valid(goal) || square(goal-player)<6.f*6.f || std::fabs(goal.z-center.z)>3.f ||
           dot(goal-center,axis)*(t?1.f:-1.f)<1.f) continue;
        if(square(seed-goal)<2.4f*2.4f) continue;
        if(!entrance(w,player,t,seed,goal,p)) continue;
        bool occupied=false;
        for(int j=0;j<total();++j) if(actors[j].id.ptr && w.live(actors[j]) &&
            square(w.position(actors[j])-p)<1.65f*1.65f) { occupied=true; break; }
        if(!occupied) return true;
    }
    return false;
}

template<class World>
void deploy(World& w, Time now, Vec player) {
    if(raid) { deployRaid(w,now,player); return; }
    nextEntry=now+115;
    if(stage==Stage::Aftermath) { mobilizing=false; return; }
    if(stage==Stage::War && now-opened>(waves?72000u:34000u)) {
        mobilizing=false;
        return;
    }
    // v0.9: too far to place anyone, but the player may turn round. The
    // director ends the fight at 100 m; until then only pause the arrivals.
    if(square(player-center)>69.f*69.f) { nextEntry=now+400; return; }
    int present[2]{};
    for(int j=0;j<total();++j) if(actors[j].id.ptr && w.live(actors[j]))
        ++present[team(j)];
    for(int t=0;t<2;++t) {
        peak[t]=std::max(peak[t],present[t]);
        int held=transport && relief==t && backup ? 2:0;
        if(!due(now,arrival[t]) || sent[t]>=side() || present[t]>=limit()-held) continue;
        if(stage==Stage::Standoff && sent[t]>=front) continue;
        // Pause a head start caused by a blocked gate. Never replace honest losses.
        if(sent[1-t]<opening && sent[t]>=sent[1-t]+2 && present[t]>present[1-t]) continue;
        bool later=sent[t]>=opening;
        if(later && now-opened<10500u && present[t]>1) continue;
        if(!w.room(1)) { arrival[t]=now+750; continue; }
        Vec p{},goal{};
        if(!locate(w,player,t,p,goal)) {
            ++stalled; arrival[t]=now+170+decisions.roll(130);
            continue;
        }
        int i=t*side()+sent[t];
        auto& a=actors[i];
        if(!w.available(a.spec)) {
            // The district can unload a variant after the opening group.
            Spec replacement{};
            for(int k=0;k<side();++k) {
                auto alt=actors[t*side()+k].spec;
                if(w.available(alt)) { replacement=alt; break; }
            }
            if(!replacement.model) { arrival[t]=now+650; continue; }
            a.spec=replacement;
        }
        a.id=w.spawn(a.spec,p);
        if(!a.id.ptr || !w.live(a)) {
            if(a.id.ptr) w.undo(a);
            a.id=Identity{};
            arrival[t]=now+550;
            continue;
        }
        spots[i]=p;
        w.equip(a);
        enlist(w,a);
        send(w,i,goal,now,false);
        ++sent[t];
        peak[t]=std::max(peak[t],present[t]+1);
        Time delay=later?Time(650+decisions.roll(800)):Time(160+decisions.roll(170));
        if(!later && sent[t]%4==0) delay+=420+decisions.roll(460);
        if(stage==Stage::Standoff) delay+=Time(320+decisions.roll(900));
        else if(waves) {
            // Word gets around. The rest turn up three at a time, sooner if
            // their crew is about to lose the street.
            const bool pause=(sent[t]-front)%3==0;
            delay=pause ? (present[t]<=2?1300u:4200u)+decisions.roll(3000) : 260u+decisions.roll(360);
        }
        arrival[t]=now+delay;
    }
    if(sent[0]==side() && sent[1]==side()) mobilizing=false;
}
