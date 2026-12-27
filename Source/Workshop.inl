// Vehicles parked at a business. Created like the patrol cars, left standing,
// and handed back to the game when the player leaves.
struct Workshop {
    bool sound(Identity id,int model) const { return id.ptr && vehicle(id.ref)==id.ptr && field<short>(id.ptr,0x5C)==model; }
    Identity create(Native& w,int model,Vec ground,Vec forward) const {
        if(!w.inspect(model).loaded() || !Command(0x00A5).point(ground).valid) return {};
        Identity id{};
        id.ref=runCommand(Command(0x00A5).integer(model).point(ground).output());
        id.ptr=vehicle(id.ref);
        if(!sound(id,model)) return {};
        float heading=std::atan2(-forward.x,forward.y)*57.29577951f;
        if(heading<0.f) heading+=360.f;
        runCommand(Command(0x0175).integer(id.ref).number(heading));
        // The game saves mission vehicles, and most businesses have a save
        // point. Hand it back at once and only ask that it is not cleaned up.
        runCommand(Command(0x01C3).output(),id.ref);
        if(field<Byte>(id.ptr,createdBy)!=1) { runCommand(Command(0x00A6).integer(id.ref)); return {}; }
        pin(id,true);
        return id;
    }
    static constexpr Word createdBy=art.carMade, vehicleFlags=art.carFlags; // Plugin-SDK CVehicle, bIsLocked is bit 3
    static void pin(Identity id,bool on) {
        Byte& flags=*at<Byte*>(Word(id.ptr)+vehicleFlags);
        flags=on?flags|8:flags&~8;
    }
    // Position and direction. False when it is gone, wrecked or being driven.
    bool look(Identity id,int model,Vec& pos,Vec& forward) const {
        if(!sound(id,model)) return false;
        pos=field<Vec>(id.ptr,0x34); forward=field<Vec>(id.ptr,0x14);
        return valid(pos) && valid(forward) && field<float>(id.ptr,road.carHp)>250.f && !field<void*>(id.ptr,road.driver);
    }
    void size(int model,float& half,float& wide) const {
        const Word info=read<Word>(read<Word>(g.modelOperand)+4*model);
        if(!info || !canRead(info+0x1C,4)) return;
        const Word col=read<Word>(info+0x1C);
        if(!canRead(col+0x10,28)) return;
#ifdef WZ_III
        constexpr Word box=0x14;                          // its bounding sphere has a surface as well
#else
        constexpr Word box=0x10;
#endif
        const Vec low=read<Vec>(col+box),high=read<Vec>(col+box+12);
        if(high.y>1.5f && high.y<4.2f && high.x>.6f && high.x<1.7f && low.y< -1.5f) { half=high.y; wide=high.x; }
    }
    // CAutomobile: door 0 is the hood (data at art.doors), node 17 its frame (0x394).
    // Turns the frame about its hinge, the way the game shows an open door.
    bool hood(Identity id,bool up) const {
        if(!id.ptr || vehicle(id.ref)!=id.ptr || !canRead(Word(id.ptr)+art.carNodes,80)) return false;
        const float one=field<float>(id.ptr,art.doors),two=field<float>(id.ptr,art.doors+4);
        const float open=std::fabs(one)>std::fabs(two)?one:two;
        if(field<Byte>(id.ptr,art.doors+9)!=0 || !(std::fabs(open)>.3f && std::fabs(open)<1.65f)) return false;
        const Word frame=field<Word>(id.ptr,art.carNodes+17*4);
        if((frame&3) || !canRead(frame,0x90) || read<Byte>(frame)!=0) return false;
        auto& m=*at<Matrix*>(frame+0x10);
        if(!m.rigid()) return false;
        const float a=up?open:0.f,c=std::cos(a),s=std::sin(a);
        m.right={1,0,0}; m.forward={0,c,s}; m.up={0,-s,c};
        m.flags&=~0x20000u;                               // no longer an identity matrix
        at<void(__thiscall*)(void*)>(art.refresh)(id.ptr);   // CEntity::UpdateRwFrame
        return true;
    }
    // Only an empty vehicle of ours that nobody is looking at.
    void remove(Identity id,int model) const {
        Vec p{},f{};
        if(look(id,model,p,f)) { pin(id,false); runCommand(Command(0x00A6).integer(id.ref)); }
    }
    // Wrecked, or the player sits in it.
    bool wronged(Identity id,int model,const void* player) const {
        if(!sound(id,model)) return true;                       // already burnt out and cleared
        return field<float>(id.ptr,road.carHp)<=250.f || field<void*>(id.ptr,road.driver)==player;
    }
    void handBack(Identity id,int model) const { if(sound(id,model)) pin(id,false); }
};
inline Workshop workshop{};
