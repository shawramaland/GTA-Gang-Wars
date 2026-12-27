#pragma once
#include "Works.h"
// The skeleton as the renderer hands it over, and what the arms do with it.
// No game memory here, so the same code poses his models in the test tools.
namespace wz {
struct Matrix {
    Vec right; unsigned flags;
    Vec forward; unsigned pad1;
    Vec up; unsigned pad2;
    Vec pos; unsigned pad3;
    Vec vector(Vec v) const { return right*v.x+forward*v.y+up*v.z; }
    Vec inverse(Vec v) const { return {dot3(v,right),dot3(v,forward),dot3(v,up)}; }
    bool rigid() const {
        return valid(pos) && std::fabs(square(right)-1)<.09f && std::fabs(square(forward)-1)<.09f &&
               std::fabs(square(up)-1)<.09f && std::fabs(dot3(right,up))<.10f;
    }
};
static_assert(sizeof(Matrix)==64);
struct Rig {
    struct Bone { Matrix* dest=nullptr; Matrix saved{}; } bones[128]{};
    int count=0;
    Matrix* joints[48]{};         // by bone tag, null if missing or not rigid
    Matrix base{{1,0,0},0,{0,1,0},0,{0,0,1},0,{},0};
    Matrix* bone(int tag) const { return tag>=0 && tag<48?joints[tag]:nullptr; }
    Vec world(Vec p) const { return base.pos+base.vector(p); }
    void move(Matrix* m,Vec target,const Rotation& rotate) {
        bones[count++]={m,*m};
        for(Vec* axis:{&m->right,&m->forward,&m->up})
            *axis=base.inverse(rotate(base.vector(*axis)));
        m->pos=base.inverse(target-base.pos);
    }
    static bool given(Vec v) { return square(v)>.01f; }
    Palm now(const Matrix* m) const { return {world(m->pos),base.vector(m->right),base.vector(m->forward),base.vector(m->up)}; }
    void put(Matrix* m,const Palm& h) {
        bones[count++]={m,*m};
        m->right=base.inverse(h.x); m->forward=base.inverse(h.y); m->up=base.inverse(h.z);
        m->pos=base.inverse(h.pos-base.pos);
    }
    // One arm to a wrist position. The hand turns to `want` if there is one,
    // else it stays in line with the forearm. Fingers open by an angle.
    bool reach(int side,Vec goal,Vec hint,const Palm* want,float turn,float open,Palm& out) {
        Matrix *s=bone(side?32:22),*e=bone(side?33:23),*h=bone(side?34:24);
        if(!s || !e || !h || s==e || e==h || s==h) return false;
        const Vec shoulder=world(s->pos),elbow=world(e->pos),wrist=world(h->pos);
        Vec bent{},grip{};
        if(!limb(shoulder,elbow,wrist,goal,hint,bent,grip)) return false;
        Rotation top{},lower{};
        if(!top.map(elbow-shoulder,bent-shoulder) || !lower.map(wrist-elbow,grip-bent)) return false;
        const Palm old=now(h);
        Palm hand{grip,lower(old.x),lower(old.y),lower(old.z)};
        if(want && turn>.001f) { hand=Palm::mix(hand,*want,turn); hand.pos=grip; }
        // Fingers and thumb keep their place in the hand.
        struct { Matrix* m; Palm h; } finger[2]{};
        int fingers=0;
        for(int tag:{side?35:25,side?36:26}) {
            Matrix* m=bone(tag);
            if(!m || m==h || m==e || m==s) continue;
            const Palm f=now(m);
            if(square(f.pos-wrist)>.09f) continue;
            const auto in=[&](Vec v) { return hand.x*dot3(v,old.x)+hand.y*dot3(v,old.y)+hand.z*dot3(v,old.z); };
            Palm g{grip+in(f.pos-wrist),in(f.x),in(f.y),in(f.z)};
            if(tag%10==5 && open*turn>.001f) {
                const float c=std::cos(open*turn),sn=std::sin(open*turn);
                const auto spin=[&](Vec v) { return v*c-cross3(hand.z,v)*sn+hand.z*(dot3(hand.z,v)*(1.f-c)); };
                g.x=spin(g.x); g.y=spin(g.y); g.z=spin(g.z);
            }
            finger[fingers++]={m,g};
        }
        move(s,shoulder,top);
        move(e,bent,lower);
        put(h,hand);
        for(int i=0;i<fingers;i++) put(finger[i].m,finger[i].h);
        out=hand;
        return true;
    }
    void nod(float angle,Vec forward) {
        Matrix* h=bone(5);
        if(!h || std::fabs(angle)<.005f) return;
        Rotation down{};
        if(down.map({0,0,1},forward*std::sin(angle)+Vec{0,0,std::cos(angle)})) move(h,world(h->pos),down);
    }
    // Bend at the waist in two steps, then set each working arm.
    bool work(Vec pos,Vec forward,Labor& job,Time now) {
        constexpr int torso[]={2,3,4,5,21,22,23,24,25,26,31,32,33,34,35,36};
        Matrix *arm[2][3]={{bone(22),bone(23),bone(24)},{bone(32),bone(33),bone(34)}},*spine=bone(2),*chest=bone(3);
        for(auto& side:arm) for(Matrix* m:side) if(!m) return false;
        if(!valid(forward) || !spine || !chest || spine==chest || !(square(world(chest->pos)-pos)<2.1f)) return false;
        forward=unit(forward);
        const Vec right=across(forward);
        const float weight=job.weight(now);
        const Limbs pose=laborPose(job.act,now-job.since,job.seed);
        if(std::fabs(pose.bend*weight)>.01f) for(int part=0;part<2;part++) {
            const float a=pose.bend*weight*.5f;
            Rotation lean{};
            if(!lean.map({0,0,1},forward*std::sin(a)+Vec{0,0,std::cos(a)})) return false;
            const Vec pivot=world((part?chest:spine)->pos);
            Matrix* seen[16]{};
            int n=0;
            for(int tag:torso) {
                if(part && tag==2) continue;
                Matrix* m=bone(tag);
                bool again=!m;
                for(int i=0;i<n;i++) again|=seen[i]==m;
                if(again) continue;
                seen[n++]=m;
                move(m,pivot+lean(world(m->pos)-pivot),lean);
            }
        }
        if(job.act==Act::Write) job.pad.at(now-job.since,job.seed);
        nod((pose.nod-.30f*job.pad.glance*(job.act==Act::Write?1.f:0.f))*weight,forward);
        const auto body=[&](Vec q,float out) { return right*(q.x*out)+forward*q.y+Vec{0,0,q.z}; };
        if(job.act==Act::Write) {
            // The board is in front of the chest, a little to the left. The left
            // hand carries it from below, the right hand follows the pen.
            const Vec middle=(world(arm[0][0]->pos)+world(arm[1][0]->pos))*.5f;
            job.pad.settle(middle+forward*.335f-right*.055f-Vec{0,0,.235f},right,forward);
        }
        Vec fold[2]{};
        if(job.act==Act::Guard) {
            // The idle animation twists the shoulders by about 16 degrees and
            // turns the head back again. Folded hands on top of that never look
            // straight, so he squares up first. The head keeps its direction.
            for(int part=0;part<2;part++) {
                Vec line=world(arm[0][0]->pos)-world(arm[1][0]->pos); line.z=0;
                line=normal3(line);
                const Vec wanted=normal3(line+(right-line)*(weight*(part?1.f:.5f)));
                Rotation turn{};
                if(dot3(line,right)<.5f || !turn.map(line,wanted)) break;
                const Vec pivot=world((part?chest:spine)->pos);
                Matrix* seen[16]{};
                int n=0;
                for(int tag:torso) {
                    if(part && tag==2) continue;
                    Matrix* m=bone(tag);
                    bool again=!m;
                    for(int i=0;i<n;i++) again|=seen[i]==m;
                    if(again) continue;
                    seen[n++]=m;
                    const Vec to=pivot+turn(world(m->pos)-pivot);
                    move(m,to,tag==5?Rotation{}:turn);
                }
            }
            // Both hands on the middle line, as low as the arms reach.
            const Vec middle=(world(arm[0][0]->pos)+world(arm[1][0]->pos))*.5f,back=world(spine->pos);
            const Vec centre=middle-forward*dot3(middle-back,forward);
            float height=back.z-.05f;
            for(int side=0;side<2;side++) {
                const float out=side?-1.f:1.f;
                const Vec a=world(arm[side][0]->pos),b=world(arm[side][1]->pos),c=world(arm[side][2]->pos);
                fold[side]=centre+forward*(job.build.belly+(side?.026f:.034f+.50f*job.build.fist))+right*(out*.060f);
                const Vec flat{fold[side].x-a.x,fold[side].y-a.y,0};
                const float reach=.970f*(std::sqrt(square(b-a))+std::sqrt(square(c-b)));
                height=std::max(height,a.z-std::sqrt(std::max(.01f,reach*reach-square(flat))));
            }
            fold[0].z=height+.010f; fold[1].z=height;
        }
        for(int side=0;side<2;side++) {
            const float out=side?-1.f:1.f;
            Matrix *s=arm[side][0],*e=arm[side][1],*h=arm[side][2];
            const Vec shoulder=world(s->pos),elbow=world(e->pos),wrist=world(h->pos);
            Vec grip=wrist;
            Palm done=this->now(h);
            if(side?pose.useLeft:pose.useRight) {
                Vec target=shoulder+body(side?pose.left:pose.right,out);
                const Vec along=side?pose.alongL:pose.alongR,palm=side?pose.palmL:pose.palmR;
                Palm want{};
                bool turned=given(along);
                float open=side?pose.openL:pose.openR;
                if(turned) want=Palm::facing(body(along,out),body(palm,out));
                Vec wide=right*(.62f*out)-Vec{0,0,1};
                if(job.act==Act::Haul || job.act==Act::Lift) {
                    // Flat hands on both sides of what he carries.
                    const float inside=dot3(shoulder-(world(arm[0][0]->pos)+world(arm[1][0]->pos))*.5f,right)*out;
                    target=target+right*((halfWidth(job.load)+.018f+.32f*job.build.fist-inside+.02f)*out);
                    want=Palm::facing(forward*.96f-Vec{0,0,.28f},right*(-.93f*out)+Vec{0,0,.36f});
                    turned=true; open=1.2f;
                    wide=right*(.9f*out)-Vec{0,0,1};
                }
                if(job.act==Act::Guard) {
                    // Hands folded in front of the belt, the right one on top.
                    // Measured from the spine: he stands a little turned, so
                    // from the shoulders one arm used to go through him.
                    target=fold[side];
                    want=Palm::facing(right*(-.66f*out)-Vec{0,0,.75f},forward*-1.f);
                    turned=true; open=.55f;
                    wide=right*out-forward*.15f;
                }
                if(job.act==Act::Write) {
                    const Pad& p=job.pad;
                    turned=true;
                    if(side) {
                        want=Palm::facing(right*.96f+p.up*.18f,p.normal);
                        open=1.25f;
                        target=p.centre-right*.150f-p.up*.070f-p.normal*(.022f+.30f*job.build.fist);
                    } else {
                        want=Palm::facing(p.up*.80f-right*.52f-p.normal*.30f,right*-.80f-p.up*.45f-p.normal*.45f);
                        open=.18f;
                        target=p.nib+p.pen*.066f-(want.at(job.build.pen())-want.pos);
                    }
                    wide=right*(.85f*out)-Vec{0,0,1};
                }
                const Vec goal=wrist+(target-wrist)*weight;
                // Keep the elbow where the walk has it until the pose takes over.
                const Vec line=normal3(goal-shoulder);
                Vec own=(elbow-shoulder)-line*dot3(elbow-shoulder,line);
                own=square(own)>.0001f?normal3(own):right*out;
                const Vec hint=own*(1.f-weight)+wide*weight;
                if(!reach(side,goal,hint,turned?&want:nullptr,weight,open,done)) continue;
                grip=done.pos;
            }
            job.palms[side]=done;
            (side?job.left:job.right)=grip+forward*.055f;
        }
        job.facing=forward; job.across_=right;
        return true;
    }
    // GTA III has no animation for sitting. The hips go back and down onto the
    // seat with everything above them, the feet stay on the floor in front.
    // 1 hips, 41-43 right thigh, calf and foot, 44-46 left.
    // `spot` is the standing place in front of the seat and `face` what he looks
    // at. He is drawn exactly there, even if the game stopped him half a step
    // short or he has turned his head and shoulders to somebody else.
    bool sit(Vec pos,Vec forward,float weight,Vec spot,Vec face) {
        constexpr int upper[]={1,2,3,4,5,21,22,23,24,25,26,31,32,33,34,35,36},lower[]={41,42,43,44,45,46};
        Matrix* leg[2][3]={{bone(41),bone(42),bone(43)},{bone(44),bone(45),bone(46)}};
        for(auto& side:leg) for(Matrix* m:side) if(!m) return false;
        if(!bone(1) || !valid(forward) || !valid(spot) || weight<.004f) return false;
        forward=unit(forward);
        if(square((world(leg[0][0]->pos)+world(leg[1][0]->pos))*.5f-pos)>.36f) return false;
        const Vec want=unit(Vec{face.x-spot.x,face.y-spot.y,0});
        const Vec slide=(spot-pos)*weight;
        const Rotation turn=Rotation::yaw(std::atan2(forward.x*want.y-forward.y*want.x,dot(forward,want))*weight);
        for(int tag:upper) if(Matrix* m=bone(tag)) move(m,pos+slide+turn(world(m->pos)-pos),turn);
        for(int tag:lower) move(bone(tag),pos+slide+turn(world(bone(tag)->pos)-pos),turn);
        pos=pos+slide; forward=unit(turn(forward));
        const Vec right=across(forward),ground=pos-Vec{0,0,1.02f};
        const Vec middle=(world(leg[0][0]->pos)+world(leg[1][0]->pos))*.5f;
        const Vec seat=ground-forward*(hipsBack-.02f)+Vec{0,0,seatTop+.085f};
        const Vec shift=(seat-middle)*weight;
        Palm foot[2]{}; Vec knee[2]{},ankle[2]{},hip[2]{};
        for(int s=0;s<2;s++) { hip[s]=world(leg[s][0]->pos); knee[s]=world(leg[s][1]->pos); foot[s]=now(leg[s][2]); ankle[s]=foot[s].pos; }
        Vec bent[2]{},down[2]{}; Rotation thigh[2]{},calf[2]{};
        for(int s=0;s<2;s++) {
            const float out=s?-1.f:1.f;
            const Vec to=hip[s]+shift;
            const Vec floor_=seat+forward*(s?.400f:.455f)+right*(.155f*out);
            const Vec rest{floor_.x,floor_.y,ground.z+.095f};
            const Vec goal=ankle[s]+(rest-ankle[s])*weight;
            const Vec hint=forward+Vec{0,0,.35f}+right*(.20f*out);
            if(!limb(to,knee[s]+shift,ankle[s]+shift,goal,hint,bent[s],down[s])) return false;
            if(!thigh[s].map(knee[s]-hip[s],bent[s]-to) || !calf[s].map(ankle[s]-knee[s],down[s]-bent[s])) return false;
        }
        for(int tag:upper) if(Matrix* m=bone(tag)) move(m,world(m->pos)+shift,Rotation{});
        for(int s=0;s<2;s++) {
            move(leg[s][0],hip[s]+shift,thigh[s]);
            move(leg[s][1],bent[s],calf[s]);
            foot[s].pos=down[s];
            put(leg[s][2],foot[s]);
        }
        // He sits up. GTA III's out-of-breath idle bends double, which only
        // makes sense for somebody on his feet.
        if(Matrix *spine=bone(2),*head=bone(5); spine && head) {
            const Vec pivot=world(spine->pos),line=normal3(world(head->pos)-pivot);
            const float lean=std::acos(std::clamp(line.z,-1.f,1.f)),most=.16f;
            Rotation up{};
            if(lean>most) {
                Vec flat{line.x,line.y,0}; flat=normal3(flat);
                const float to=lean+(most-lean)*weight;
                if(up.map(line,flat*std::sin(to)+Vec{0,0,std::cos(to)}))
                    for(int tag:upper) if(tag>2) if(Matrix* m=bone(tag)) move(m,pivot+up(world(m->pos)-pivot),up);
                // The head was looking up to see ahead. Level it again.
                const Vec nose=base.vector(head->forward);
                if(nose.z>.10f) {
                    Vec ahead{nose.x,nose.y,0}; ahead=normal3(ahead);
                    Rotation nod_{};
                    if(nod_.map(nose,normal3(nose*(1.f-weight)+ahead*weight))) move(head,world(head->pos),nod_);
                }
            }
        }
        // Arms that just hang down would go through the seat: hands on the thighs.
        for(int side=0;side<2;side++) {
            Matrix *a=bone(side?32:22),*e=bone(side?33:23),*h=bone(side?34:24);
            if(!a || !e || !h) continue;
            const float out=side?-1.f:1.f;
            const Vec wrist=world(h->pos),thighTop=hip[side]+shift;
            const float w=weight*ease((ground.z+seatTop+.34f-wrist.z)/.16f);
            if(w<.004f) continue;
            const Vec rest=thighTop+(bent[side]-thighTop)*(side?.60f:.52f)+Vec{0,0,.105f}+right*(.015f*out);
            const Palm flat=Palm::facing(forward*.94f-right*(.26f*out)-Vec{0,0,.12f},Vec{0,0,-1}-right*(.18f*out));
            Palm done{};
            reach(side,wrist+(rest-wrist)*w,right*(.70f*out)-Vec{0,0,1}-forward*.25f,&flat,w,.6f,done);
        }
        return true;
    }
    void restore() {
        while(count) { auto& b=bones[--count]; *b.dest=b.saved; }
    }
    // One hand with something in it. `weight` eases him in and out of it.
    bool apply(Vec pos,Vec forward,Serving& prop,Activity activity,int i,Time age,float weight=1.f) {
        Matrix *h=bone(5),*s=bone(22),*e=bone(23),*w=bone(24);
        if(!h || !s || !e || !w || s==e || e==w || s==w) return false;
        const Vec head=world(h->pos),shoulder=world(s->pos),elbow=world(e->pos),wrist=world(w->pos);
        if(!valid(forward) || !(square(head-pos)<2.1f)) return false;
        forward=unit(forward);
        if(activity==Activity::Cards || activity==Activity::Chess) {
            Vec bent{},grip{};
            if(!prop.play(activity,i,forward,head,shoulder,elbow,wrist,bent,grip)) return false;
            Palm done{};
            return reach(0,grip,bent-shoulder,nullptr,0,0,done);
        }
        const Beat beat=beatOf(activity,i,age);
        if(activity==Activity::Dispatch && !i) nod(.26f*weight,forward);
        else if(activity==Activity::Beer || activity==Activity::Coffee || activity==Activity::Cocktail || activity==Activity::Dispatch)
            nod(-.20f*beat.tip*weight,forward);
        // The mouth goes with the head, wherever the game has him looking.
        const Palm face=now(h);
        const bool upright=face.x.z>.5f && dot3(face.y,forward)>.2f;
        const Vec mouth=upright?head+face.x*prop.build.lipUp+face.y*prop.build.lipOut:head+forward*prop.build.lipOut+Vec{0,0,prop.build.lipUp};
        Palm want{},done{};
        prop.plan(activity,i,age,forward,mouth,shoulder,want);
        const Vec right=across(forward),goal=wrist+(want.pos-wrist)*weight;
        const Vec line=normal3(goal-shoulder);
        Vec own=(elbow-shoulder)-line*dot3(elbow-shoulder,line);
        own=square(own)>.0001f?normal3(own):right;
        const Vec hint=own*(1.f-weight)+(right*(.55f+.25f*prop.lift)-Vec{0,0,1})*weight;
        if(!reach(0,goal,hint,&want,weight,Serving::open(activity),done)) return false;
        prop.settle(done);
        return valid(prop.palm);
    }
};
} // namespace wz
