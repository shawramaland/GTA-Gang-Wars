// v0.20, Vice City. The game draws its blips in one function (0x4C4200), on the
// radar as well as on the map in the pause menu. The turf goes down just before
// them, so blips, the player's arrow and the radar frame stay on top of it.
struct TurfMap {
    struct Vertex { float x,y,z,w; unsigned color; float u,v; };
    static constexpr int most=300;
    Vertex buffer[most]{};
    int used=0;
    bool ready=false,told=false,toldMenu=false;
    static void state(int what,unsigned value) { at<int(__cdecl*)(int,unsigned)>(0x649BA0)(what,value); }
    void flush() {
        if(used) at<int(__cdecl*)(int,void*,int)>(0x649C10)(3,buffer,used);
        used=0;
    }
    void fan(const Flat* p,int n,unsigned color) {
        if(used+(n-2)*3>most) flush();
        const float z=read<float>(0x97F05C),w=read<float>(0x94DB54);
        for(int i=1;i+1<n;++i) for(const Flat* q:{p,p+i,p+i+1}) buffer[used++]={q->x,q->y,z,w,color,0,0};
    }
    // The numbers are taken from the operands of the game's own code. Widescreen
    // fixes point those somewhere else, and then this follows them.
    static bool operand(Word code,Byte op,Byte mod,float& out,bool whole=false) {
        if(read<Byte>(code)!=op || read<Byte>(code+1)!=mod) return false;
        const Word where=read<Word>(code+2);
        if(!canRead(where,4)) return false;
        out=whole?float(read<int>(where)):read<float>(where);
        return std::isfinite(out);
    }
    static bool look(bool menu,Lens& l) {
        l.origin={read<float>(0x704734),read<float>(0x704738)};
        l.range=read<float>(0x974BEC);
        l.s=read<float>(0x70483C); l.c=read<float>(0x704840);
        const float width=float(read<int>(0x9B48E4)),height=float(read<int>(0x9B48E8));
        l.round=!menu;
        if(menu) {
            float a,b,c,d,x,y,sx,sy,size;
            if(!operand(0x4C58B7,0xD9,0x05,size) || !operand(0x4C58BF,0xD9,0x05,a) || !operand(0x4C58C9,0xD9,0x05,b) || !operand(0x4C58D1,0xD8,0x05,x) ||
               !operand(0x4C58DF,0xD8,0x0D,sx) || !operand(0x4C58EB,0xD9,0x05,c) || !operand(0x4C58F7,0xD9,0x05,d) || !operand(0x4C58FF,0xD8,0x2D,y) ||
               !operand(0x4C590D,0xD8,0x0D,sy)) return false;
            l.s=0; l.c=1;
            l.rx=a*size*width*sx; l.cx=(b*size+x)*width*sx;
            l.ry=c*size*height*sy; l.cy=(y-d*size)*height*sy;
        } else {
            float sx,w,h1,h2,left,sy,h,v1,v2,down;
            if(!operand(0x4C5927,0xD8,0x0D,sx) || !operand(0x4C592D,0xD8,0x0D,w) || !operand(0x4C5939,0xD8,0x0D,h1) || !operand(0x4C5941,0xD8,0x0D,h2) ||
               !operand(0x4C5947,0xD8,0x05,left) || !operand(0x4C595B,0xD8,0x0D,sy) || !operand(0x4C5963,0xD9,0x05,h) || !operand(0x4C5973,0xD8,0x0D,v1) ||
               !operand(0x4C597B,0xD8,0x0D,v2) || !operand(0x4C5981,0xD9,0x05,down)) return false;
            l.rx=width*sx*w*h1; l.cx=width*sx*w*h2+left;
            l.ry=height*sy*h*v1; l.cy=height*sy*h*v2+height-down*height*sy;
        }
        return l.sane(width,height);
    }
    static void setColor(Word fn,Ink c,Byte a) { const Byte v[4]={c.r,c.g,c.b,a}; at<void(__cdecl*)(const Byte*)>(fn)(v); }
    static void print(float x,float y,const char* s,Ink ink) {
        wchar_t text[48]{};
        for(int i=0;i<47 && s[i];++i) text[i]=wchar_t(static_cast<unsigned char>(s[i]));
        setColor(0x550170,ink,255);
        setColor(0x54FF30,{0,0,0},255);                    // the shadow follows the last colour
        at<void(__cdecl*)(float,float,const wchar_t*)>(0x551040)(x,y,text);
    }
    // Names of the districts, and which colour is whose.
    void words(const Lens& l,int contested) {
        const float w=float(read<int>(0x9B48E4)),h=float(read<int>(0x9B48E8)),ux=h/480.f,uy=h/448.f;
        // The game's own text settings are put back afterwards.
        Byte kept[0x48]; std::memcpy(kept,at<const void*>(0x97F820),sizeof(kept));
        at<void(__cdecl*)()>(0x5500D0)();                      // no box behind it
        at<void(__cdecl*)()>(0x550080)();
        at<void(__cdecl*)()>(0x550020)();                      // proportional
        at<void(__cdecl*)(float)>(0x550100)(w);
        at<void(__cdecl*)(float)>(0x5500F0)(w);
        at<void(__cdecl*)(int)>(0x54FFE0)(1);
        at<void(__cdecl*)(int)>(0x54FF20)(1);
        at<void(__cdecl*)(float,float)>(0x550230)(ux*.38f,uy*.8f);
        at<void(__cdecl*)()>(0x550120)();                      // centred
        const bool estate=streetLife.ownsEstate;
        for(int i=0;i<areaCount;++i) {
            const Flat p=l.screen(l.turn(labels[i].x,labels[i].y));
            if(p.x<w*.05f || p.x>w*.95f || p.y<h*.06f || p.y>h*.9f) continue;
            print(p.x,p.y-uy*6.f,areaNames[i],i==contested?Ink{255,240,120}:Ink{255,255,255});
        }
        at<void(__cdecl*)()>(0x550040)();                      // from the left again
        float y=h*.36f; const float x=w*.045f;
        for(const Crew& c:{vercetti,districts[3],districts[5],diaz,districts[4],districts[6],forelli}) {
            int blocks=0;
            for(int i=0;i<areaCount;++i) blocks+=holdings.crew(i,estate).pedType==c.pedType;
            // His bought blocks in districts of others.
            int extra=0;
            if(c.pedType==vercetti.pedType) for(int i=0;i<blockCount;++i) if(wz::blocksHeld>>i&1u) {
                const Zone& z=wz::blocks[i].z;
                extra+=holdings.crew(areaAt({(z.x0+z.x1)*.5f,(z.y0+z.y1)*.5f,0}),estate).pedType!=c.pedType;
            }
            if(!blocks && !extra) continue;
            const Ink k=gangInk(c.pedType);
            const float s=uy*9.f;
            const Flat dark[4]={{x-uy,y+s+uy},{x+s+uy,y+s+uy},{x+s+uy,y-uy},{x-uy,y-uy}},box[4]={{x,y+s},{x+s,y+s},{x+s,y},{x,y}};
            plain();
            fan(dark,4,0xFF000000u);
            fan(box,4,0xFF000000u|unsigned(k.r)<<16|unsigned(k.g)<<8|k.b);
            flush();
            char line[48];
            if(extra) std::snprintf(line,sizeof(line),"Yours  %d + %d %s",blocks,extra,extra==1?"property":"properties");
            else std::snprintf(line,sizeof(line),"%s  %d",c.pedType==vercetti.pedType?"Yours":c.name,blocks);
            print(x+s+uy*6.f,y-uy*2.f,line,{255,255,255});
            y+=uy*15.f;
        }
        std::memcpy(at<void*>(0x97F820),kept,sizeof(kept));
    }
    static void plain() {
        state(1,0);                 // no texture
        state(6,0); state(8,0);     // no depth
        state(7,2); state(0xE,0);
        state(0xC,1); state(0xA,5); state(0xB,6);
    }
    // Which block is being fought for right now, -1 if none.
    static int fought() {
        if(alarm_.on()) return alarm_.area;                     // they are on their way
        if(manager.state!=State::Active || manager.fight.stage==Stage::Aftermath) return -1;
        if(manager.fight.raid && manager.fight.hit) return -1;  // a few men after him, not after the block
        return areaAt(manager.fight.raid?manager.fight.origin:manager.fight.center);
    }
    void draw() {
        const auto& c=manager.cfg;
        if(!c.enabled || !c.turfMap || !at<void*(__cdecl*)()>(g.player)()) return;
        if(read<Byte>(0x7E46F5)==1 || !read<Byte>(0xA10B45) || read<Byte>(0xA10B2A)==2) return;      // as the game asks
        const bool menu=read<Byte>(0x869665)!=0;
        if(!menu && read<int>(0x978810)!=0) return;                     // indoors the radar shows no streets
        Lens l{};
        const bool good=look(menu,l);
        bool& said=menu?toldMenu:told;
        if(!said) {
            said=true;
            char line[200];
            std::snprintf(line,sizeof(line),"Turf map - %s %s, centre %.1f %.1f radius %.1f %.1f range %.0f at %.0f %.0f, screen %dx%d",
                menu?"menu":"radar",good?"ready":"not readable, left alone",l.cx,l.cy,l.rx,l.ry,l.range,l.origin.x,l.origin.y,read<int>(0x9B48E4),read<int>(0x9B48E8));
            record(line);
        }
        if(!good) return;
        const bool estate=streetLife.ownsEstate;
        const int hot=fought();
        const float beat=.5f+.5f*std::sin(float(GetTickCount()%1000u)*.0062831853f);
        unsigned tint[areaCount+1];
        for(int i=0;i<areaCount;++i) {
            if(calm(i) && i!=hot) { tint[i]=0; continue; }     // no gangs, no colour
            Ink k=gangInk(holdings.crew(i,estate).pedType);
            float a=menu?105.f:72.f;
            if(i==hot) {
                // It flashes between the two sides.
                const auto& f=manager.fight;
                const int other=f.raid || alarm_.on()?vercetti.pedType:f.actors[f.actors[0].spec.type==holdings.crew(i,estate).pedType?f.side():0].spec.type;
                if(beat>.5f) k=gangInk(other);
                a=60.f+std::fabs(beat-.5f)*2.f*110.f;
            }
            tint[i]=unsigned(a)<<24|unsigned(k.r)<<16|unsigned(k.g)<<8|k.b;
        }
        const Ink own=gangInk(vercetti.pedType);
        tint[areaCount]=unsigned(menu?105:72)<<24|unsigned(own.r)<<16|unsigned(own.g)<<8|own.b;
        plain();
        used=0;
        paintTurf(l,[&](int area,const Flat* p,int n) { if(tint[area]) fan(p,n,tint[area]); });
        flush();
        if(menu) words(l,hot);
    }
} turfMap;
using Blips=void(__cdecl*)();
Blips originalBlips=nullptr;
void __cdecl drawBlips() { turfMap.draw(); originalBlips(); }
