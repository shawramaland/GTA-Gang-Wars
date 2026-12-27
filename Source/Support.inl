struct Support {
    Identity car{},driver{},passenger{};
    Spec crew{};
    int sedan=0,attempt=0;
    bool claimed=false,started=false,ended=false,activated=false,delivery=false;
    bool braking=false,unloading=false;
    Time step=0,departed=0;
    Burst burst{};
    Random scatter{};
    int team=0;
    void begin(Native& w, Fight& b,bool backupRide=false) {
        *this=Support{};
        activated=true;
        delivery=backupRide || (b.transport && !b.driveBy);
        scatter.state=clockMs|1u;
        step=clockMs;
        // Whoever comes, comes in his own gang's car or not at all.
        team=delivery?b.relief:scatter.roll(2);
        if(team<0 || team>1) team=0;
        sedan=gangCar(b.actors[b.side()*team].spec.type);
        Status model=w.inspect(sedan);
        if(model.state>=0 && !model.loaded()) {
            const bool ours=!(model.flags&ModelBatch::script);
            w.request(sedan,ModelBatch::priority|(ours?ModelBatch::script:0));
            claimed=ours && (w.inspect(sedan).flags&ModelBatch::script);
        }
        record(delivery?"Reinforcement car requested":"Drive-by requested - looking for a clear road");
    }
    void unpin(Native& w) {
        if(claimed && (w.inspect(sedan).flags&ModelBatch::script)) w.drop(sedan);
        claimed=false;
    }
    bool sameCar() const {
        return car.ptr && vehicle(car.ref)==car.ptr && field<short>(car.ptr,0x5C)==sedan;
    }
    bool ours(const Native& w,Identity id) const {
        return id.ptr && passengerRef(w,id.ref)==id.ptr && field<short>(id.ptr,0x5C)==crew.model &&
            field<int>(id.ptr,g.pedType)==crew.type;
    }
    void handBack(Native& w) {
        // Hand back only the entities created for this encounter. No deletion
        // or teleportation of a moving vehicle, an occupied seat or a corpse.
        if(ours(w,passenger) && field<Byte>(passenger.ptr,0x160)==2) {
            const bool seated=field<Byte>(passenger.ptr,g.inCar) && sameCar() && !unloading &&
                field<void*>(car.ptr,road.driver+4)==passenger.ptr;
            if(!seated || !stayAboard(passenger.ptr)) runCommand(Command(0x01C2).output(),passenger.ref);
        }
        if(ours(w,driver) && field<Byte>(driver.ptr,0x160)==2) runCommand(Command(0x01C2).output(),driver.ref);
        if(sameCar()) runCommand(Command(0x01C3).output(),car.ref);
    }
    void finish(Native& w,Fight& b) {
        if(ended || !activated) return;
        ended=true;
        unpin(w);
        bool stillCar=sameCar();
        if(started && !unloading && stillCar && ours(w,driver) && healthy(driver.ptr) &&
            field<void*>(car.ptr,road.driver)==driver.ptr && field<float>(car.ptr,road.carHp)>250 &&
            !missionOrCutscene()) {
            runCommand(Command(0x00AD).integer(car.ref).number(44.f));
            runCommand(Command(0x00A8).integer(car.ref));
        }
        handBack(w);
        if(delivery) {
            b.transport=false;
            if(started) b.backup=false;
            record(!started?"Car unavailable - try on foot":b.reinforcements?
                   "Car backup joined on foot":"Car backup ended without dismount");
        } else if(!started) {
            record("Drive-by skipped - no suitable car, occupants or clear route");
            if(b.carKey) notice(L"War Zones - No clear drive-by. Foot fight only");
        } else {
            char text[110];
            std::snprintf(text,sizeof(text),"Drive-by ended - %d moving shots",burst.shots);
            record(text);
        }
    }
    bool occupied(Native& w) const {
        return sameCar() && ours(w,driver) && ours(w,passenger) &&
            healthy(driver.ptr) && healthy(passenger.ptr) &&
            field<void*>(car.ptr,road.driver)==driver.ptr &&
            field<void*>(car.ptr,road.driver+4)==passenger.ptr &&
            field<Byte>(driver.ptr,g.inCar) && field<Byte>(passenger.ptr,g.inCar) &&
            field<float>(car.ptr,road.carHp)>250.f;
    }
    bool seat(Native& w,const DrivePath& path,bool alone=false) {
        if(!Command(0x00A5).point(path.start).valid) return false;
        car.ref=runCommand(Command(0x00A5).integer(sedan).point(path.start).output());
        car.ptr=vehicle(car.ref);
        if(!sameCar() || field<void*>(car.ptr,road.driver) || field<void*>(car.ptr,road.driver+4)) return false;
        runCommand(Command(0x0175).integer(car.ref).number(path.heading));
#ifndef WZ_III
        if(crew.type==13) runCommand(Command(0x0229).integer(car.ref).integer(0).integer(0));    // Tommy's Admirals are black
#endif
        driver.ref=runCommand(Command(0x0129).integer(car.ref).integer(crew.type).integer(crew.model).output());
        driver.ptr=passengerRef(w,driver.ref);
        if(!ours(w,driver) || field<void*>(car.ptr,road.driver)!=driver.ptr) return false;
        if(alone) return true;
        passenger.ref=runCommand(Command(0x01C8).integer(car.ref).integer(crew.type).integer(crew.model).integer(0).output());
        passenger.ptr=passengerRef(w,passenger.ref);
        if(!occupied(w)) return false;
        Actor rider{};
        rider.spec=crew;
        rider.id=passenger;
        w.equip(rider);
        return true;
    }
    // A cruising pair gets a traffic route and is immediately handed to the game.
    // No shooting loop, chase target, script ownership or cleanup timer.
    Identity cruise(Native& w,Spec spec,int model,const DrivePath& path) {
        crew=spec;
        sedan=model;
        if(!w.room(4) || !spaceForCar() || !w.inspect(sedan).loaded() || !w.available(crew)) return {};
        bool ok=seat(w,path,onTwoWheels(sedan));
        if(ok) {
            runCommand(Command(0x00A8).integer(car.ref));
            runCommand(Command(0x00AE).integer(car.ref).integer(0));
            runCommand(Command(0x00AD).integer(car.ref).number(19.f));
        }
        handBack(w);
        return ok?car:Identity{};
    }
    bool launch(Native& w,Fight& b,const DrivePath& path) {
        if(!w.room(2) || !spaceForCar() || !w.inspect(sedan).loaded()) return false;
        if(!delivery && path.crew!=team) return false;
        for(int i=0;i<b.side();++i) {
            Spec s=b.actors[b.side()*team+i].spec;
            s.gun=uzi;
            if(w.available(s)) { crew=s; break; }
        }
        if(!crew.model || !Command(0x00A7).point(path.destination).valid) return false;
        if(!seat(w,path)) return false;
        Vec destination=delivery ? path.destination-path.forward*27.f : path.destination;
        // To the side of the road, not in the middle of it, if there is room.
        if(delivery) {
            Vec kerb=destination+across(path.forward)*1.7f;
            if(w.stand(kerb) && std::fabs(kerb.z-destination.z)<1.4f) destination={kerb.x,kerb.y,destination.z};
        }
        runCommand(Command(delivery?0x02C2:0x00A7).integer(car.ref).point(destination));
        runCommand(Command(0x00AE).integer(car.ref).integer(2));
        runCommand(Command(0x00AD).integer(car.ref).number(delivery?29.f:36.f));
        started=true;
        departed=clockMs;
        unpin(w);
        record(delivery?"Reinforcement car dispatched":"Drive-by car dispatched with driver and front passenger");
        if(b.carKey) notice(L"War Zones - Support car rolling in");
        return true;
    }
    void join(Native& w,Fight& b,Identity& id) {
        if(!ours(w,id) || !healthy(id.ptr) || field<Byte>(id.ptr,g.inCar) ||
            !canExitCombatPose(id.ptr) || b.reinforcements>=2) return;
        Actor a{};
        a.id=id;
        a.spec=crew;
        if(field<Byte>(id.ptr,0x160)==2) runCommand(Command(0x01C2).output(),id.ref);
        if(!w.live(a) || !w.available(crew)) return;
        int index=b.total();
        // The game, not a teleport, determines when an occupant has exited.
        a.target=-1;
        a.ordered=clockMs;
        a.nextAction=clockMs+2300;
        b.actors[index]=a;
        b.spots[index]=w.position(a);
        w.equip(a);
        ++b.reinforcements;
        id=Identity{};
    }
    void dropOff(Native& w,Fight& b) {
        if(!b.backup || !sameCar() || clockMs-b.calledAt>9500 || field<float>(car.ptr,road.carHp)<=250.f) {
            finish(w,b); return;
        }
        if(unloading) {
            join(w,b,passenger);
            join(w,b,driver);
            if(b.reinforcements==2) finish(w,b);
            return;
        }
        if(!occupied(w)) { finish(w,b); return; }
        Vec pos=field<Vec>(car.ptr,0x34);
        if(!valid(pos) || square(pos-b.center)>36*36) { finish(w,b); return; }
        if(!braking && (square(pos-b.center)<9*9 || clockMs-departed>3400)) {
            runCommand(Command(0x00A9).integer(car.ref));
            braking=true;
        }
        if(braking && square(field<Vec>(car.ptr,road.velocity))<.0025f) {
            for(Identity id:{passenger,driver})
                runCommand(Command(0x01D3).integer(id.ref).integer(car.ref));
            unloading=true;
            record("Reinforcement car stopped - occupants ordered out");
        }
    }
    void tick(Native& w,Fight& b,Vec player) {
        if(ended || !due(clockMs,step)) return;
        if(missionOrCutscene()) { finish(w,b); return; }
        if(!sedan) { finish(w,b); return; }
        step=clockMs+(started?50:130);
        if(!started) {
            if(clockMs-(delivery?b.calledAt:b.opened)>(delivery?2100u:3900u) || attempt>=(delivery?17:34) || square(player-b.center)>62*62) { finish(w,b); return; }
            if(!w.inspect(sedan).loaded()) return;
            DrivePath path{};
            // Only the side that called gets out of its own car.
            bool found=false;
            for(int i=0;i<(delivery?1:2) && !found;++i) found=approach(w,b,player,attempt++,path) && (delivery || path.crew==team);
            if(!found) return;
            if(!launch(w,b,path)) finish(w,b);
            return;
        }
        if(delivery) { dropOff(w,b); return; }
        if(clockMs-departed>8500 || !occupied(w)) { finish(w,b); return; }
        Vec pos=field<Vec>(car.ptr,0x34);
        Vec f=unit(field<Vec>(car.ptr,0x14));
        Vec right=across(f);
        if(!valid(pos) || square(pos-b.center)>42*42 || dot(pos-b.center,f)>14.f || burst.shots>=9) {
            finish(w,b);
            return;
        }
        if(!burst.ready(clockMs,field<Vec>(car.ptr,road.velocity),f)) return;
        Vec muzzle=pos+right*(onTwoWheels(sedan)?.55f:1.31f)+f*.35f+Vec{0,0,.43f};
        int target=burst.opponent(w,b,team,muzzle,right);
        if(target<0) return;
        Vec aim=w.position(b.actors[target])+Vec{scatter.jitter(.61f),scatter.jitter(.61f),.18f+scatter.jitter(.37f)};
        Vec line=aim-muzzle;
        float u=std::clamp(dot(player-muzzle,line)/std::max(.01f,dot(line,line)),0.f,1.f);
        if(square(player-(muzzle+line*u))<2.5f*2.5f || !w.lane(muzzle,aim)) return;
        movingRound(muzzle,aim,burst.shots);
        burst.fired(clockMs);
    }
};
Support support{},reliefCar{};
