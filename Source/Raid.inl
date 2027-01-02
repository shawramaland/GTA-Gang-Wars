// v0.19, included inside Fight. The player killed enough of the gang that owns
// this block. They come for him in three waves, each better armed, and fight
// from cover like any other crew. Team 0 is the gang. Team 1 holds the player
// and his men as targets only: `guest` actors are never given an order here.
void planRaid(Random& rng,const Settings& cfg,Time time,const Crew& owners,int posse=0) {
    { const Fight blank{}; *this=blank; }
    raid=true; host=owners;
    decisions.state=rng.next()|1u;
#ifndef WZ_III
    const bool remains=owners.pedType==11 && mob==Mob::Beaten;      // nobody pays them any more
#else
    const bool remains=false;
#endif
    const int all=std::clamp(remains?cfg.raidSize/2:cfg.raidSize,6,maxOpening+maxReserves-1);
    waveSize[0]=std::max(2,all*4/15);
    waveSize[1]=std::max(2,all*5/15);
    waveSize[2]=all-waveSize[0]-waveSize[1];
    if(posse>0) { hit=true; wave=2; waveSize[0]=std::min(posse,maxOpening); waveSize[1]=waveSize[2]=0; }
    const int n=hit?std::max(waveSize[0],maxGuests):std::max(all,maxGuests);
    count=n*2; opening=n;
    liveLimit=std::clamp(cfg.activeLimit-2,3,7);
    tactics=waves=manual=true;
    stage=Stage::War;
    aim=cfg.accuracy; grit=cfg.toughness;
    since=time;
    const int variant=rng.roll(2);
    for(int i=0;i<n;++i) {
        const int w=hit || i<waveSize[0]?0:i<waveSize[0]+waveSize[1]?1:2;
        const int k=w==0?i:w==1?i-waveSize[0]:i-waveSize[0]-waveSize[1];
        int gun=pistol;
        if(w==0) gun=k==waveSize[0]-1?uzi:pistol;
        if(w==1) gun=k%2?uzi:pistol;
        if(w==2) gun=!remains && cfg.rifles>0 && (k==1 || k==waveSize[2]-1)?rifle:uzi;
#ifdef WZ_III
        const int skin=owners.pedType==13?owners.skin:owners.skin+((i+variant)&1);
#else
        const int skin=owners.skin+((i+variant)&1);
#endif
        actors[i].spec={owners.pedType,skin,gun};
#ifndef WZ_III
        actors[n+i].spec={vercetti.pedType,vercetti.skin,pistol};
#else
        actors[n+i].spec={owners.pedType,owners.skin,pistol};
#endif
    }
}
int guestSlot(int i) const { return side()+i; }
void guests(const Actor* men,int n,const Actor& hero) {
    for(int i=0;i<maxGuests-1;++i) {
        auto& a=actors[guestSlot(i)];
        const Spec was=a.spec;
        a=i<n?men[i]:Actor{};
        if(i>=n) a.spec=was;
        a.guest=true;
    }
    auto& me=actors[guestSlot(maxGuests-1)];
    me=hero; me.guest=true;
}
int quota() const { int n=0; for(int i=0;i<=wave;++i) n+=waveSize[i]; return n; }
// One way in: a screened entrance 20-45 m away and a place to fight from.
template<class World>
bool approachRaid(World& w,Vec player,Vec forward) {
    const int turn=attempts++;
    const float a=2.399963f*float(turn)+decisions.jitter(.35f);
    const Vec f=unit(forward),dir=f*std::cos(a)+across(f)*std::sin(a);
    Vec mid{};
    const Vec probe=player+dir*(21.f+decisions.jitter(5.f));
    if(!w.street(probe,mid) || !valid(mid) || std::fabs(mid.z-player.z)>5.f) return false;
    Vec way=mid-player; way.z=0;
    const float away=std::sqrt(square(way));
    if(away<11.f || away>40.f) return false;
    Vec goal=player+unit(way)*std::min(away,12.5f+decisions.jitter(2.f));
    goal.z=mid.z;
    if(!w.stand(goal) || !valid(goal) || std::fabs(goal.z-player.z)>4.5f || square(goal-player)<9.f*9.f) return false;
    if(turn%60<40 && !w.visible(goal+Vec{0,0,.6f},player+Vec{0,0,.6f})) return false;
    const Vec out=unit(goal-player),flank=across(out)*(turn%2?1.f:-1.f);
    const Vec ways[]={out,unit(out+flank),unit(out-flank),flank,unit(mid-goal+out*.1f)};
    for(const Vec& d:ways) for(float len:{17.f,11.f}) {
        Vec from=goal+d*(len+decisions.jitter(2.5f)),gate{};
        if(!entrance(w,player,0,from,goal,gate)) continue;
        rally[0]=goal; rally[1]=player; gates[0]=gate; gates[1]=player;
        center=(goal+player)*.5f;
        axis=unit(player-goal);
        inward[0]=unit(goal-gate); inward[1]=axis*(-1.f);
        // The old places faced another way.
        for(auto& p:posts) { const Post fresh{}; p=fresh; }
        for(int i=0;i<side();++i) { actors[i].post=-1; actors[i].leg=0; }
        postCount=scans=0; carsKnown=false;
        return true;
    }
    return false;
}
template<class World>
bool placeRaid(World& w,const Frame& f) {
    for(int k=0;k<3;++k) if(approachRaid(w,f.player,f.forward)) { origin=f.player; return true; }
    return false;
}
bool startRaid(Time now) {
    since=opened=now;
    mobilizing=true;
    nextEntry=now+100; arrival[0]=now+500;
    sent[1]=peak[1]=1;
    return true;
}
template<class World>
void deployRaid(World& w,Time now,Vec player) {
    nextEntry=now+140;
    if(sent[0]>=quota() || !due(now,arrival[0]) || square(player-center)>69.f*69.f) return;
    int present=0;
    for(int i=0;i<side();++i) present+=actors[i].id.ptr && w.live(actors[i]);
    peak[0]=std::max(peak[0],present);
    if(present>=liveLimit) return;
    if(!w.room(1)) { arrival[0]=now+700; return; }
    Vec p{},goal{};
    if(!locate(w,player,0,p,goal)) {
        ++stalled; arrival[0]=now+190+decisions.roll(150);
        if(++blocked>=14) { blocked=0; seek=true; }          // he looks right at it: another way in
        return;
    }
    const int i=sent[0];
    auto& a=actors[i];
    if(!w.available(a.spec)) {
        bool found=false;
        for(int k=0;k<side() && !found;++k) if(w.available(actors[k].spec)) { a.spec=actors[k].spec; found=true; }
        if(!found) { arrival[0]=now+650; return; }
    }
    a.id=w.spawn(a.spec,p);
    if(!a.id.ptr || !w.live(a)) {
        if(a.id.ptr) w.undo(a);
        a.id=Identity{};
        arrival[0]=now+550;
        return;
    }
    blocked=0;
    spots[i]=p;
    w.equip(a);
    enlist(w,a);
    send(w,i,goal,now,false);
    ++sent[0];
    peak[0]=std::max(peak[0],present+1);
    arrival[0]=now+(sent[0]%3==0?1900u:320u)+decisions.roll(500);
}
template<class World>
bool updateRaid(World& w,Time now,Vec player) {
    bool alive[capacity]{};
    Vec pos[capacity]{};
    int remaining[2]{};
    for(int i=0;i<total();++i) if(actors[i].id.ptr && !actors[i].retreat && w.live(actors[i])) {
        pos[i]=w.position(actors[i]);
        if(square(pos[i]-player)<70.f*70.f) { alive[i]=true; ++remaining[team(i)]; }
    }
    if(!remaining[1]) return true;                             // the director ends it when he is dead
    if(square(player-rally[1])>20.f*20.f) seek=true;           // he moved on: come from where he is
    if(seek) for(int k=0;k<2 && seek;++k) if(approachRaid(w,player,player-rally[0])) seek=false;
    if(sent[0]>=quota() && remaining[0]<=(wave<2?1:0)) {
        if(wave==2) {
            won=true;
            outcome=hit?"The men they sent are dead":"The player took the block";
            return false;
        }
        if(!waveAt) { waveAt=now+4200u+Time(decisions.roll(2600)); w.wave(*this,wave+1); }
        else if(due(now,waveAt)) {
            ++wave; waveAt=0; seek=true; blocked=0;
            arrival[0]=now+400;
        }
    }
    battle(w,now,alive,pos,remaining);
    return true;
}
