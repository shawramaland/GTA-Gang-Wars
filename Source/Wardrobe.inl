// The airport pair live in the extra-character directory. Bind the actual
// stock names before the streaming batch is built. Logical variants 0 and 1
// never reach AddPed, and no civilian models stand in for a missing outfit.
#ifndef WZ_III
    static Word character(int slot) {
        Word models=read<Word>(g.modelOperand);
        if(!models || slot<1 || slot>129 || !canRead(models+slot*4,4)) return 0;
        Word info=read<Word>(models+slot*4);
        if(!info || !canRead(info,0x2c)) return 0;
        return info;
    }
    static int identity(int slot) {
        if(slot<109 || slot>129) return -1;
        Word info=character(slot),ped=character(95);
        if(!info || !ped || read<Byte>(info+0x19)!=read<Byte>(ped+0x19)) return -1;
        const char* label=at<const char*>(info+4);
        if(!_strnicmp(label,"sgoona",21)) return 0;
        if(!_strnicmp(label,"sgoonb",21)) return 1;
        return -1;
    }
    bool freeForCostume(int slot,int variant) const {
        Word info=character(slot),ped=character(95);
        if(!info || !ped || read<Byte>(info+0x19)!=read<Byte>(ped+0x19) ||
           read<unsigned short>(info+0x24)!=0) return false;
        auto s=inspect(slot);
        if(s.state!=0 || s.renderable || (s.flags&2)) return false;
        if(s.flags&ModelBatch::script) {
            auto* h=sceneLoads.find(slot);
            return h && h->costume==variant && identity(slot)==variant;
        }
        const char* label=at<const char*>(info+4);
        if(identity(slot)==variant) return true;
        return !*label || !_strnicmp(label,"special",7);
    }
    void outfitReport(const char* label) const {
        int a=sceneLoads.cached[0],b=sceneLoads.cached[1];
        Status x=identity(a)==0?inspect(a):Status{};
        Status y=identity(b)==1?inspect(b):Status{};
        char line[170];
        std::snprintf(line,sizeof(line),
            "%s - sgoona[%d]=%d/%02X/%d sgoonb[%d]=%d/%02X/%d (state/flags/renderable)",
            label,a,x.state,unsigned(x.flags),int(x.renderable),
            b,y.state,unsigned(y.flags),int(y.renderable));
        record(line);
    }
    bool outfits(int (&slots)[2],bool request) const {
        slots[0]=slots[1]=-1;
        if(!manager.cfg.goons) return false;
        // Keep the door staff, club performers and player slots out of the pool.
        constexpr int choices[]={121,120,119,118,117,116,115,114,113,112,111,110,109,122};
        auto& cached=sceneLoads.cached;
        for(int i=0;i<2;i++) if(identity(cached[i])==i && inspect(cached[i]).loaded())
            slots[i]=cached[i];
        if(slots[0]>0 && slots[1]>0) {
            if(!sceneLoads.announced) outfitReport("Forelli models ready");
            sceneLoads.announced=true;
            return true;
        }
        sceneLoads.announced=false;
        bool search=request && (!sceneLoads.searched || clockMs-sceneLoads.previous>=600);
        if(search) { sceneLoads.previous=clockMs; sceneLoads.searched=true; }
        for(int slot:choices) {
            int i=identity(slot);
            if(i<0 || slots[i]>0) continue;
            auto s=inspect(slot);
            if(s.loaded()) slots[i]=cached[i]=slot;
            else if(s.state>0) cached[i]=slot;
        }
        if(search) {
            using Find=bool(__thiscall*)(void*,const char*,unsigned*,unsigned*);
            using Special=char(__cdecl*)(int,char*,int);
            void* directory=read<void*>(0xA10730);
            for(int i=0;i<2;i++) {
                if(slots[i]>0 || !canRead(Word(directory),12)) continue;
                int old=cached[i];
                if(identity(old)==i && inspect(old).state>0) continue;
                int chosen=-1;
                for(int slot:choices) if(freeForCostume(slot,i)) {
                    if(chosen<0) chosen=slot;
                    if(identity(slot)==i) { chosen=slot; break; }
                }
                char model[12]="sgoona";
                model[5]=char('a'+i);
                unsigned off=0,size=0;
                bool found=at<Find>(0x487220)(directory,model,&off,&size) && size;
                if(found && chosen>=0) {
                    sceneLoads.queue(*this,chosen,i,inspect(chosen),clockMs,[&](int flags) {
                        at<Special>(0x40AA60)(chosen,model,flags);
                        // Check the request as well as the new name. If the
                        // loader only changed the label, queue the same ID.
                        if(identity(chosen)!=i) return;
                        auto s=inspect(chosen);
                        if(s.state==0 || (s.state==2 && !(s.flags&ModelBatch::script)))
                            this->request(chosen,flags);
                    });
                    if(identity(chosen)==i) {
                        cached[i]=chosen;
                        if(inspect(chosen).loaded()) slots[i]=chosen;
                    }
                }
                if(sceneLoads.reports++<4) {
                    char line[128];
                    std::snprintf(line,sizeof(line),"Forelli wardrobe - %s archive=%d free slot=%d bound=%d",
                        model,int(found),chosen,int(chosen>=0 && identity(chosen)==i));
                    record(line);
                }
            }
        }
        if(slots[0]<0 || slots[1]<0) return false;
        outfitReport("Forelli models ready");
        sceneLoads.announced=true;
        return true;
    }
#endif
    bool bound(Spec s) const {
#ifndef WZ_III
        if(s.type==forelli.pedType) return identity(s.model)>=0;
        return s.model<109;
#else
        (void)s;
        return true;
#endif
    }
