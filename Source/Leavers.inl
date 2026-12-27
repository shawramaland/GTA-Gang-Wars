// v0.20. A block that was just won empties: whoever is left of the old owners
// runs, and the ones nobody can see are gone. Only passers-by the game made by
// itself. Bodies, drivers and people of a mission are never touched.
struct Leavers {
    Time until=0,poll=0;
    int area=-1,type=0,ran=0,left=0;
    int told[48]{};
    void begin(int where,int who) {
        const Leavers fresh{}; *this=fresh;
        area=where; type=who; until=clockMs+90000u;
    }
    void tick(Native& w,Vec player) {
        if(!type || (poll && !due(clockMs,poll))) return;
        poll=clockMs+350;
        if(due(clockMs,until)) {
            char line[120];
            std::snprintf(line,sizeof(line),"Turf - %s cleared: %d ran, %d gone",areaNames[area],ran,left);
            record(line);
            type=0;
            return;
        }
        const Actor hero=w.hero();
        int budget=2;                                      // never many in one tick
        for(int i=0;i<w.pool->size && budget>0;++i) {
            const Byte flag=w.pool->flags[i];
            if(flag&0x80) continue;
            const int handle=i<<8|flag;
            void* p=at<void*(__cdecl*)(int)>(g.getPed)(handle);
            if(!p || p==w.player || field<int>(p,g.pedType)!=type || field<Byte>(p,0x160)!=1 || field<Byte>(p,g.inCar) || !healthy(p)) continue;
            Actor a{}; a.id={p,handle}; a.spec={type,field<short>(p,0x5C),0};
            const Vec q=w.position(a);
            if(!valid(q) || areaAt(q)!=area || !w.live(a)) continue;
            const Vec d=q-player;
            if(square(d)>22.f*22.f && w.concealed(q,1.4f)) { w.undo(a); ++left; --budget; continue; }
            if(w.engaged(a,hero) || !w.canAct(a)) continue;   // he wants to finish it himself
            int& note=told[unsigned(i)%48u];
            if(note==handle+1) continue;
            note=handle+1; ++ran; --budget;
            w.flee(a,hero);
        }
    }
};
