// v0.13, included inside Fight. How a crew fights once the shooting starts.
//
// Both games have a flag for a man who keeps his place (command 0x350). With it
// the kill objective never walks him up to the target: he fires a burst, ducks,
// comes up again. Without it everybody strolls towards the enemy while firing,
// which is what every version up to v0.12 looked like. So: find places worth
// holding, run to them, hold, and move on in ones and twos while others fire.
struct Post { Vec at{},via{}; int team=-1,owner=-1; bool cover=false,flank=false; };
static constexpr int maxPosts=34;
Post posts[maxPosts]{};
int postCount=0,scans=0,flanks=0,falls=0,bounds=0;
Time nextPush[2]{};
static constexpr int maxCars=12;
Vec cars[maxCars]{};
int carCount=0;
bool carsKnown=false;

int kept(int t,bool cover,bool flank) const {
    int n=0;
    for(int i=0;i<postCount;++i) n+=posts[i].team==t && (!cover || posts[i].cover) && posts[i].flank==flank;
    return n;
}
template<class World>
void scoutOne(World& w) {
    const int t=raid?0:scans&1,turn=raid?scans:scans/2;
    ++scans;
    const Vec enemy=rally[1-t],ahead=unit(enemy-rally[t]),beside=across(ahead);
    const Vec low{0,0,-.45f},high{0,0,.55f};
    const auto add=[&](Post p,float gap) {
        if(postCount>=maxPosts || !valid(p.at) || std::fabs(p.at.z-center.z)>3.5f) return;
        for(int i=0;i<postCount;++i) if(square(posts[i].at-p.at)<gap*gap) return;
        p.team=t; posts[postCount++]=p;
    };
    if(turn%4==3) {
        // A way round. Out to the side first, then in on their flank.
        if(kept(t,false,true)>=2) return;
        const float s=(turn/4)%2?1.f:-1.f,wide=12.f+decisions.jitter(3.f);
        Post p{};
        p.flank=true;
        p.at=enemy+beside*(s*wide)-ahead*(1.f+decisions.jitter(4.f));
        p.via=rally[t]+beside*(s*(wide+1.5f))-ahead*decisions.jitter(2.f);
        if(!w.stand(p.at) || !w.stand(p.via) || !valid(p.via) || !w.lane(p.via,p.at) || !w.lane(rally[t],p.via) ||
           !w.visible(p.at+high,enemy+high)) return;
        p.cover=!w.lane(p.at+low,p.at+low+unit(enemy-p.at)*2.2f);
        add(p,2.4f);
        return;
    }
    Vec from=rally[t]-ahead*(1.5f+decisions.jitter(8.f))+beside*decisions.jitter(14.f);
    if(turn%2==0) {
        // v0.19: ask where the cars are instead of hoping to run into one.
        if(!carsKnown) { carsKnown=true; carCount=std::clamp(w.parked(center,30.f,cars,maxCars),0,int(maxCars)); }
        if(carCount) {
            const Vec car=cars[(turn/2)%carCount];
            from=car-ahead*(4.6f+decisions.jitter(.5f))+beside*decisions.jitter(1.5f);
        }
    }
    from.z=rally[t].z;
    if(!w.stand(from) || !valid(from)) return;
    // Something waist-high between him and them: a car, a wall, crates, a bench.
    constexpr float reach=7.5f;
    float near_=0,far_=reach;
    if(!w.lane(from+low,from+low+ahead*reach)) {
        for(int k=0;k<5;++k) {
            const float mid=(near_+far_)*.5f;
            (w.lane(from+low,from+low+ahead*mid)?near_:far_)=mid;
        }
        if(near_>.95f) {
            Post p{};
            p.at=from+ahead*(near_-.95f);
            if(w.stand(p.at) && dot(p.at-center,ahead)<-1.f && square(p.at-enemy)<27.f*27.f &&
               !w.lane(p.at+low+beside*.3f,p.at+low+beside*.3f+ahead*2.2f) && !w.lane(p.at+low-beside*.3f,p.at+low-beside*.3f+ahead*2.2f) &&
               w.lane(p.at+high,enemy+high)) { p.cover=true; add(p,1.7f); return; }
        }
    }
    // In the open: still better spread out than in a bunch.
    if(kept(t,false,false)-kept(t,true,false)<(carCount>=3?4:6) && dot(from-center,ahead)<-3.f && w.lane(from+high,enemy+high)) { Post p{}; p.at=from; add(p,3.2f); }
}
template<class World>
void scout(World& w,int tries) { while(tries-->0 && postCount<maxPosts && scans<340) scoutOne(w); }

void vacate(int i) {
    if(actors[i].post>=0) posts[actors[i].post].owner=-1;
    actors[i].post=-1; actors[i].posted=false; actors[i].leg=0;
}
template<class World>
void loosen(World& w,Actor& a) { if(a.held) { w.hold(a,false); a.held=false; } }
template<class World>
void goTo(World& w,int i,Vec p,Time now,Vec pos) {
    auto& a=actors[i];
    loosen(w,a);
    w.move(a,p);
    a.moving=true; a.ordered=now; a.target=-1;
    a.movingUntil=now+1500u+Time(std::sqrt(square(p-pos))*230.f);
}
// mood: 0 the best place around, 1 closer to them, -1 back to safety, 2 round the side
template<class World>
bool take(World& w,int i,int mood,Time now,const Vec* pos,const bool* alive) {
    auto& a=actors[i];
    const int t=team(i);
    float nearest=1e8f; Vec foe=rally[1-t];
    for(int j=0;j<total();++j) if(alive[j] && team(j)!=t) { const float d=square(pos[j]-pos[i]); if(d<nearest) { nearest=d; foe=pos[j]; } }
    const float here=std::sqrt(nearest),want=a.spec.gun==rifle?21.f:mood<0?24.f:12.5f;
    int best=-1; float score=1e8f;
    for(int k=0;k<postCount;++k) {
        const auto& p=posts[k];
        if(p.team!=t || p.owner>=0 || k==a.post || p.flank!=(mood==2)) continue;
        const float to=std::sqrt(square(p.at-foe)),walk=std::sqrt(square(p.at-pos[i]));
        if(to<5.5f || walk>26.f || (mood==1 && to>here-2.5f) || (mood==-1 && (to<here+2.f || !p.cover))) continue;
        const float s=walk*(mood==2?.2f:.7f)+std::fabs(to-want)*.8f-(p.cover?9.f:0.f)+decisions.roll(100)*.02f;
        if(s<score) { score=s; best=k; }
    }
    if(best<0) return false;
    vacate(i);
    posts[best].owner=i; a.post=best; a.leg=posts[best].flank?1:0;
    goTo(w,i,a.leg?posts[best].via:posts[best].at,now,pos[i]);
    return true;
}
template<class World>
int foeFor(World& w,int i,const bool* alive,const Vec* pos,bool& clear) {
    int near3[3]={-1,-1,-1}; float rank[3]={1e8f,1e8f,1e8f};
    for(int j=0;j<total();++j) if(alive[j] && team(j)!=team(i)) {
        float cost=square(pos[j]-pos[i]); int who=j;
        // Not everybody on the same man.
        for(int k=0;k<total();++k) if(k!=i && alive[k] && team(k)==team(i) && actors[k].target==j) cost+=45.f;
        for(int k=0;k<3;++k) if(cost<rank[k]) { std::swap(cost,rank[k]); std::swap(who,near3[k]); }
    }
    clear=false;
    for(int j:near3) if(j>=0 && w.lane(pos[i]+Vec{0,0,.55f},pos[j]+Vec{0,0,.45f})) { clear=true; return j; }
    return near3[0];
}
// Fire from here and stay here.
template<class World>
void digIn(World& w,int i,int foe,Time now) {
    auto& a=actors[i];
    w.attack(a,actors[foe]);
    if(!a.held) { w.hold(a,true); a.held=true; }
    a.target=foe; a.ordered=now; a.moving=false;
}
template<class World>
void battle(World& w,Time now,const bool* alive,const Vec* pos,const int* remaining) {
    scout(w,postCount<16?3:1);
    for(int k=0;k<postCount;++k) if(posts[k].owner>=0 && (!alive[posts[k].owner] || actors[posts[k].owner].post!=k)) posts[k].owner=-1;
    int moving[2]{},shooting[2]{};
    for(int i=0;i<total();++i) if(alive[i] && !actors[i].guest) (actors[i].moving || actors[i].entering?moving:shooting)[team(i)]++;
    for(int i=0;i<total();++i) if(alive[i] && !actors[i].guest) {
        auto& a=actors[i];
        const int t=team(i);
        if(!w.canAct(a)) { a.posted=false; a.target=-1; a.moving=false; a.seen=now; continue; }  // down or stumbling: start over
        if(!due(now,a.engageAt)) continue;
        if(a.entering) {
            if(square(pos[i]-a.destination)>=2.4f*2.4f && !due(now,a.movingUntil) && (now-a.ordered<900 || w.running(a))) continue;
            a.entering=a.moving=false;
            if(w.running(a) || w.walking(a)) w.cancelMove(a);
        }
        const float hp=w.hp(a);
        const bool hurt=hp<a.last-1.f; a.last=hp;
        if(a.moving && a.post>=0) {
            const Vec goal=a.leg?posts[a.post].via:posts[a.post].at;
            const float off=square(pos[i]-goal);
            if(a.leg && off<2.6f*2.6f) { a.leg=0; goTo(w,i,posts[a.post].at,now,pos[i]); continue; }
            const bool there=off<1.2f*1.2f,late=due(now,a.movingUntil) || (now-a.ordered>900 && !w.running(a));
            if(!there && !late) continue;
            w.cancelMove(a);
            a.moving=false; a.posted=true; a.seen=now; a.since=now; a.target=-1;
            if(off>3.f*3.f) vacate(i);                    // never got there; fight from here
            else if(a.shaken) { a.shaken=false; w.duck(a,1700+decisions.roll(1500)); a.engageAt=now+1500; continue; }
        }
        // The first seconds: a third of them cover the others.
        if(a.post<0 && !a.posted && !(a.stays && now-opened<2600u)) {
            if((i%side())%4==1 && remaining[t]>=4 && moving[t]<4 && take(w,i,2,now,pos,alive)) { ++flanks; ++moving[t]; continue; }
            if(take(w,i,0,now,pos,alive)) { ++moving[t]; continue; }
        }
        // Badly hit: back behind something, catch his breath, carry on.
        if(hurt && a.full>1.f && hp<a.full*.40f && !a.fell && remaining[t]>1 && take(w,i,-1,now,pos,alive)) { a.fell=a.shaken=true; ++falls; ++maneuvers; continue; }
        const bool open_=a.post<0 || !posts[a.post].cover;
        if(hurt && open_ && now-a.since>1500u && moving[t]<3 && decisions.roll(100)<45 && take(w,i,0,now,pos,alive)) { ++moving[t]; ++maneuvers; continue; }
        // One or two push up while the rest keep firing.
        if(a.posted && due(now,nextPush[t]) && now-a.since>4200u && moving[t]<2 && shooting[t]>=2 && a.spec.gun!=rifle &&
           remaining[t]+1>=remaining[1-t] && decisions.roll(3)==0 && take(w,i,1,now,pos,alive)) {
            nextPush[t]=now+3200+decisions.roll(4200); ++moving[t]; ++bounds; ++maneuvers; continue;
        }
        const bool lost=a.target<0 || !alive[a.target];
        const bool idle=!lost && !w.engaged(a,actors[a.target]);
        if(!lost && !idle && now-a.checked<1300u) continue;
        a.checked=now;
        bool clear=false;
        const int foe=foeFor(w,i,alive,pos,clear);
        if(foe<0) continue;
        if(clear) a.seen=now;
        else if(now-a.seen>5200u) {
            // Nobody to shoot at from here. Move, or as a last resort go and look.
            a.seen=now;
            if(take(w,i,1,now,pos,alive) || take(w,i,2,now,pos,alive) || take(w,i,0,now,pos,alive)) { ++moving[t]; continue; }
            loosen(w,a); vacate(i); w.attack(a,actors[foe]); a.target=foe; a.ordered=now; a.posted=true; a.since=now; continue;
        }
        if(lost || idle || (clear && foe!=a.target && now-a.ordered>4000u) || (clear && !a.held)) { a.posted=true; if(!a.since) a.since=now; digIn(w,i,foe,now); }
    }
}
