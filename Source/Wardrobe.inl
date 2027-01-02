// The airport pair live in the extra-character directory. Bind the actual
// stock names before the streaming batch is built. Logical variants 0 and 1
// never reach AddPed, and no civilian models stand in for a missing outfit.
// v0.33: 2 and 3 are the two men Tommy takes along in "Bar Brawl".
#ifndef WZ_III
    static Word character(int slot) {
        Word models=read<Word>(g.modelOperand);
        if(!models || slot<1 || slot>129 || !canRead(models+slot*4,4)) return 0;
        Word info=read<Word>(models+slot*4);
        if(!info || !canRead(info,0x2c)) return 0;
        return info;
    }
    static constexpr const char* costumes[4]={"sgoona","sgoonb","dgoona","dgoonc"};
    static int identity(int slot) {
        if(slot<109 || slot>129) return -1;
        Word info=character(slot),ped=character(95);
        if(!info || !ped || read<Byte>(info+0x19)!=read<Byte>(ped+0x19)) return -1;
        const char* label=at<const char*>(info+4);
        for(int i=0;i<4;++i) if(!_strnicmp(label,costumes[i],21)) return i;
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
    void outfitReport(const char* label,int first=0) const {
        int a=sceneLoads.cached[first],b=sceneLoads.cached[first+1];
        Status x=identity(a)==first?inspect(a):Status{};
        Status y=identity(b)==first+1?inspect(b):Status{};
        char line[170];
        std::snprintf(line,sizeof(line),
            "%s - %s[%d]=%d/%02X/%d %s[%d]=%d/%02X/%d (state/flags/renderable)",
            label,costumes[first],a,x.state,unsigned(x.flags),int(x.renderable),
            costumes[first+1],b,y.state,unsigned(y.flags),int(y.renderable));
        record(line);
    }
    // first 0: the Forellis, both or nobody. 2: the men from Bar Brawl, any of them.
    bool outfits(int (&slots)[2],bool request,int first=0) const {
        slots[0]=slots[1]=-1;
        if(first?!manager.cfg.barCrew:!manager.cfg.goons) return false;
        const int pair=first/2;
        const char* ready=first?"Bar Brawl models ready":"Forelli models ready";
        // Keep the door staff, club performers and player slots out of the pool.
        constexpr int choices[]={121,120,119,118,117,116,115,114,113,112,111,110,109,122};
        int* const cached=sceneLoads.cached+first;
        for(int i=0;i<2;i++) if(identity(cached[i])==first+i && inspect(cached[i]).loaded())
            slots[i]=cached[i];
        if(slots[0]>0 && slots[1]>0) {
            if(!sceneLoads.announced[pair]) outfitReport(ready,first);
            sceneLoads.announced[pair]=true;
            return true;
        }
        sceneLoads.announced[pair]=false;
        bool search=request && (!sceneLoads.searched[pair] || clockMs-sceneLoads.previous[pair]>=600);
        if(search) { sceneLoads.previous[pair]=clockMs; sceneLoads.searched[pair]=true; }
        for(int slot:choices) {
            int i=identity(slot)-first;
            if(i<0 || i>1 || slots[i]>0) continue;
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
                if(identity(old)==first+i && inspect(old).state>0) continue;
                int chosen=-1;
                for(int slot:choices) if(freeForCostume(slot,first+i)) {
                    if(chosen<0) chosen=slot;
                    if(identity(slot)==first+i) { chosen=slot; break; }
                }
                char model[12]{};
                std::strcpy(model,costumes[first+i]);
                unsigned off=0,size=0;
                bool found=at<Find>(0x487220)(directory,model,&off,&size) && size;
                if(found && chosen>=0) {
                    sceneLoads.queue(*this,chosen,first+i,inspect(chosen),clockMs,[&](int flags) {
                        at<Special>(0x40AA60)(chosen,model,flags);
                        // Check the request as well as the new name. If the
                        // loader only changed the label, queue the same ID.
                        if(identity(chosen)!=first+i) return;
                        auto s=inspect(chosen);
                        if(s.state==0 || (s.state==2 && !(s.flags&ModelBatch::script)))
                            this->request(chosen,flags);
                    });
                    if(identity(chosen)==first+i) {
                        cached[i]=chosen;
                        if(inspect(chosen).loaded()) slots[i]=chosen;
                    }
                }
                if(sceneLoads.reports++<8) {
                    char line[128];
                    std::snprintf(line,sizeof(line),"Wardrobe - %s archive=%d free slot=%d bound=%d",
                        model,int(found),chosen,int(chosen>=0 && identity(chosen)==first+i));
                    record(line);
                }
            }
        }
        if(slots[0]<0 || slots[1]<0) return false;
        outfitReport(ready,first);
        sceneLoads.announced[pair]=true;
        return true;
    }
    // One of the two from Bar Brawl for one of Tommy's men. 0 while neither is loaded:
    // then it is one of the usual ones, nobody waits for these.
    int barGuy(int which,bool ask) const {
        int slots[2];
        outfits(slots,ask,2);
        const int a=slots[which&1],b=slots[~which&1];
        return a>0?a:b>0?b:0;
    }
    // Whether this model is one of Tommy's own people.
    static bool vercettiSkin(int model) { return model==95 || model==96 || identity(model)>=2; }
#endif
    bool bound(Spec s) const {
#ifndef WZ_III
        const int who=identity(s.model);
        if(s.type==forelli.pedType) return who==0 || who==1;
        return s.model<109 || (s.type==vercetti.pedType && who>=2);
#else
        (void)s;
        return true;
#endif
    }
