#include "kk_substories.inc"
namespace atlas {
static void readArea(Frame& f,const Mem& m,U save){
    if(!Mem::Heap(save)||m.ObjName(m.P(save+16))!="ATSaveGame"||f.dlc)return;
    uint8_t locks[16]{};
    if(m.Read(save+0xc5850,locks)){
        for(int i=1;i<=16;i++){
            f.area[i].locked=locks[i-1]!=1&&locks[i-1]!=2;
            f.area[i].fresh=locks[i-1]==1;
        }
        f.area[19].locked=f.area[7].locked;
    }
    uint8_t flags[360]{};
    if(m.Read(save+0x51ee8,flags)&&all_of(flags,flags+360,[](auto v){return v<=1;})){
        f.valid=true;
        for(int i=0;i<360;i++){
            auto& r=f.area[medals[i]];r.total++;r.medals+=flags[i];
        }
    }
    // TMap<FName, EFieldMemoriesFoundStatus>, packed entries have a 20-byte stride.
    U t=save+0xdb1b0,base=m.P(t);unsigned count=m.D(t+8);
    if(Mem::Heap(base)&&count&&count<=128&&count<=m.D(t+12)&&!m.D(t+0x34)){
        for(unsigned i=0;i<count;i++){
            U row=base+20*i;
            string id=progress::Name(m,m.P(row));
            int status=m.D(row+8)&255;
            if(status>2)continue;
            for(auto& x:memories)if(id==x.collection){
                auto& r=f.area[region(x.area)];r.mem++;r.found+=status!=0;
                if(status==0)r.bits|=8;
                break;
            }
        }
    }
    for(auto& r:f.area)if(r.medals<r.total)r.bits|=8;
    auto done=progress::Names(m,save+0x50898);
    auto mark=[&](const string& id,int phase,bool main){
        if(id.empty()||find(done.begin(),done.end(),id)!=done.end())return;
        for(auto& q:routes){
            if(id!=q.id||q.first<0||phase<q.first||phase>q.last)continue;
            auto& r=f.area[region(q.area)];
            r.bits|=main?1:2;
            for(auto& c:progress::chapters)if(id==c.id){
                if(main){r.main=c.title;r.level=c.level;}
                else{++r.subs;if(r.sub.empty()){r.sub=c.title;r.sideLevel=c.level;}}
                break;
            }
        }
    };
    string main=progress::Name(m,m.P(save+0x51458));
    mark(main,int(m.D(save+0x51460)),true);
    vector<string> started;
    U a=save+0x508a8,p=m.P(a);count=m.D(a+8);
    if(Mem::Heap(p)&&count<=128&&count<=m.D(a+12))
        for(unsigned i=0;i<count;i++){
            auto id=progress::Name(m,m.P(p+0x48*i));
            started.push_back(id);
            if(id!=main&&id.find("Sub_")==0)mark(id,int(m.D(p+0x48*i+8)),false);
        }
    // Substories nobody has started yet.
    std::function<bool(const char*)> finished=[&](const char* id){return find(done.begin(),done.end(),id)!=done.end();},
        begun=[&](const char* id){return find(started.begin(),started.end(),id)!=started.end();};
    const int now=StoryPoint(main,int(m.D(save+0x51460)));
    // ATSaveGameDragonball.WishedCount: TMap<wish, times>, 16-byte entries.
    U wishes=save+0xcb420+0xc8,entry=m.P(wishes);unsigned made=m.D(wishes+8);
    auto wished=[&](int id){
        if(!Mem::Heap(entry)||made>64||made>m.D(wishes+12))return false;
        for(unsigned i=0;i<made;++i)if(int(m.D(entry+16*i))==id&&m.D(entry+16*i+4)>0&&m.D(entry+16*i+4)<100000)return true;
        return false;
    };
    for(auto& o:offered)if(Startable(o,now,finished,begun,wished)){
        auto& r=f.area[region(o.area)];
        r.bits|=2;++r.subs;
        if(r.sub.empty())for(auto& c:progress::chapters)if(!strcmp(o.id,c.id)){r.sub=c.title;r.sideLevel=c.level;break;}
    }
}
static void targets(Frame& f){
    f.list.clear();
    for(int i=0;i<N;i++){
        const auto& r=f.area[dest[i].area];
        if(f.filter==0||(f.filter==5?r.fresh:(r.bits&(1<<(f.filter-1)))!=0))f.list.push_back(i);
    }
}
constexpr int medalType=101;
const string medalIcon="module:kk:x:AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@680,816,136,136";
void medalPins(Instance& s,const Mem& m,U save,Frame& f,double px,double py){
    if(!f.valid||f.dlc||s.area<1||s.area>16||!Mem::Heap(save))return;
    U gi=m.P(s.currentWorld+0x170),manager=Mem::Heap(gi)?m.P(gi+0x1ee8):0;
    if(!Mem::Heap(manager)||m.P(manager+32)!=m.P(s.currentWorld+0x128)||m.ObjName(m.P(manager+16))!="TreasureManager")return;
    U p=m.P(manager+0xf0);auto n=m.D(manager+0xf8);
    if(!Mem::Heap(p)||n>512||n>m.D(manager+0xfc))return;
    vector<U> items(n);
    if(!n||!m.h->read_memory(m.h->userdata,p,items.data(),n*sizeof(U)))return;
    for(U actor:items){
        if(!Mem::Heap(actor)||m.P(actor+32)!=m.P(s.currentWorld+0x30))continue;
        auto index=m.D(actor+0x394);
        if(index>=360||medals[index]!=s.area||m.ObjName(m.P(actor+16))!="DMedalTreasure_BP_C")continue;
        uint8_t taken=1;double x,y;
        if(!m.Read(save+0x51ee8+index,taken)||taken||!s.game.ActorPos(m,actor,x,y))continue;
        f.hasMedal=true;
        f.pins.push_back({medalType+int(index),int(lround(hypot(px-x,py-y)/91.44)),x,y,"D Medal"});
    }
}
static void collect(Instance& s,Frame& f,const Mem& m,const vector<Slot>& slots,const int* types,double px,double py){
    f.here=home(s.area);f.dlc=s.story.story;f.sel=max(0,f.here);
    f.zone=s.map>=0?kMaps[s.map].name:"";
    U instance=m.P(s.currentWorld+0x170),owner=Mem::Heap(instance)?m.P(instance+0x1ed8):0;
    s.atlas.save=Mem::Heap(owner)?m.P(owner+0x100):0;
    readArea(f,m,s.atlas.save);
    for(int j=0;j<kSlots;j++){
        auto& sl=slots[j];int type=types[j];
        if(!sl.on||type<=0||type>=medalType)continue;
        if(f.here>=0){
            auto& r=f.area[dest[f.here].area];
            r.bits|=type==24?1:type==26?2:type==28?4:0;
        }
        double distance=hypot(px-sl.x,py-sl.y);
        if(!isfinite(distance)||distance>5000000)continue;
        if(any_of(f.pins.begin(),f.pins.end(),[&](const Pin& p){return type==p.type&&hypot(sl.x-p.x,sl.y-p.y)<500;}))continue;
        f.pins.push_back({type,int(lround(distance/91.44)),sl.x,sl.y,sl.title});
    }
    medalPins(s,m,s.atlas.save,f,px,py);
    for(auto& p:f.pins)if(p.type==33||p.type==60)f.hasMemory=true;
    sort(f.pins.begin(),f.pins.end(),[](auto& a,auto& b){return a.yd<b.yd;});
    targets(f);
}
// Areas with a substory to start or to go on with, one bit each. Cheap until the story moves.
unsigned substoryAreas(Instance& s,const Mem& m,U world){
    auto& al=s.alerts;
    U instance=m.P(world+0x170),owner=Mem::Heap(instance)?m.P(instance+0x1ed8):0,save=Mem::Heap(owner)?m.P(owner+0x100):0;
    if(!Mem::Heap(save)||s.story.story){al.seen={};return al.areas=0;}
    if(s.ticks%30!=0&&al.seen[0]==save)return al.areas;
    std::array<U,6> state{save,m.D(save+0x508a0),m.D(save+0x508b0),m.D(save+0xcb420+0xd0),m.P(save+0x51458),m.P(save+0x51460)};
    if(state==al.seen&&s.ticks%600!=0)return al.areas;
    al.seen=state;al.areas=0;
    Frame f;readArea(f,m,save);
    for(int i=1;i<=19;++i)if((f.area[i].bits&2)&&!f.area[i].locked)al.areas|=1u<<i;
    // An open World Map or Area info page follows the change.
    if(s.atlas.f.mode&&!s.atlas.drive)for(int i=1;i<41;++i){
        auto& now=f.area[i];auto& r=s.atlas.f.area[i];
        if(r.subs==now.subs&&r.sub==now.sub)continue;
        r.bits=(r.bits&~2)|(now.bits&2);r.subs=now.subs;r.sub=now.sub;r.sideLevel=now.sideLevel;s.atlas.dirty=true;
    }
    return al.areas;
}
// Compose only on a view change. Text, destination portraits and icons come from the game's paks.
struct Paint {
 kk::Library& lib;kk::Image& img;
 static constexpr int brown=0x492516,dark=0x30170e,gold=0xffdf48,line=0xeab665;
 void rect(int x,int y,int w,int h,int color,int r=0){
    for(int j=0;j<h;++j){
        if(y+j<0||y+j>=img.h)continue;
        int dy=max(0,r-min(j,h-1-j));
        int cut=r-int(sqrt(double(r*r-dy*dy)));
        for(int i=max(0,x+cut);i<min(img.w,x+w-cut);++i){
            auto p=img.rgba.data()+4*((y+j)*img.w+i);
            p[0]=uint8_t(color>>16);p[1]=uint8_t(color>>8);p[2]=uint8_t(color);p[3]=255;
        }
    }
 }
 void paste(int x,int y,const kk::Image& a,bool circle=false){
    for(int j=0;j<a.h;j++)for(int i=0;i<a.w;i++){
        if(i+x<0||j+y<0||i+x>=img.w||j+y>=img.h)continue;
        if(circle&&hypot(i-a.w*.5,j-a.h*.5)>a.w*.5)continue;
        auto q=&a.rgba[4*(a.w*j+i)];if(!q[3])continue;
        auto p=&img.rgba[4*((y+j)*img.w+x+i)];
        for(int k=0;k<3;k++)p[k]=uint8_t((q[k]*q[3]+p[k]*(255-q[3]))/255);
    }
 }
 void label(int x,int y,int w,string s,int px=36,string color="FFF4D6",char align='c',bool outline=false){
    kk::Image t;
    for(char& c:s)if(c==':'||c=='\n')c=' ';
    if(lib.Load("kk:t:"+to_string(w)+":78:"+to_string(px)+":"+align+":"+color+(outline?":O271308:":":-:")+s,t))paste(x,y-39,t);
 }
 void button(int x,int y,int w,string s,bool hot=false,bool off=false){
    rect(x,y,w,88,off?0x896e55:line,44);rect(x+3,y+3,w-6,82,off?0x463b33:hot?gold:brown,41);
    label(x+11,y+44,w-22,s,34,off?"C1ADA0":hot?"38180A":"FFF4D6");
 }
 void icon(int x,int y,int num,int size=54){
    kk::Image a;
    if(lib.Load("kk:x:Micon"+string(num<10?"0":"")+to_string(num)+":="+to_string(size)+","+to_string(size),a))paste(x-size/2,y-size/2,a);
 }
 void face(int x,int y,int i,int size,bool selected){
    rect(x-size/2-6,y-size/2-6,size+12,size+12,selected?gold:line,size/2+6);
    kk::Image a;
    if(lib.Load("kk:x:AT/Content/Art/UI/Map_World/Tex_Icon/Icon_Area"+string(dest[i].icon)+"_00:="+to_string(size)+","+to_string(size),a))paste(x-size/2,y-size/2,a,true);
 }
 void marks(int x,int y,int bits){
    for(int i=0;i<3;i++)if(bits&(1<<i)){icon(x,y,i==0?23:i==1?25:27,53);x+=49;}
 }
 string zone(int area){
    string key="Area_"+string(area<10?"0":"")+to_string(area);
    auto t=lib.Text(key);return t.empty()?"":t;
 }
 // Pages: the middle is a counter, not a button.
 void pager(int page,int pages){
    if(pages<2)return;
    button(30,814,374,"Previous");
    label(433,858,374,"Page "+to_string(page)+" of "+to_string(pages),32,"FFDF62");
    button(836,814,374,"Next");
 }
 void foot(string a,string b,string c,bool hot=true){
    button(30,814,374,a);button(433,814,374,b);button(836,814,374,c,hot);
 }
 bool draw(const Frame& f){
    img.w=1240;img.h=926;img.rgba.resize(1240*926*4);
    rect(0,0,1240,926,dark);rect(0,0,1240,120,0x912508);rect(0,115,1240,5,gold);
    int mode=f.mode,i=f.sel;auto& z=dest[i];auto& r=f.area[z.area];
    string regionName=zone(z.area);
    string title=mode==1?"World Map":mode==2?"Destinations":mode==4?"Nearby":mode==7?"Off-Earth":mode==8?"Area info":z.name;
    label(36,58,490,title,46,"FFE083",'l');
    const char* filters[]={"All","Main story","Substories","Dragon Balls","Collectibles","New"};
    if(mode==1||mode==2||mode==7){
        button(546,14,251,f.filter?string(filters[f.filter]):"Show all",f.filter!=0);
        button(810,14,194,mode==2?"Map":"List");
    }else if(mode==3||mode==8||mode==4){
        button(546,14,251,mode==4?"Area info":"Nearby");
        button(810,14,194,f.dlc?"Local":"World",false,!f.dlc&&!f.open);
    }
    if(mode!=5&&mode!=6)button(1017,14,198,"Close");
    if(mode==1||mode==7){
        kk::Image bg;
        rect(0,120,1240,670,0x203959);
        if(lib.Load("kk:x:Bg_World:@295,88,2210,1000:=1240,565",bg))paste(0,mode==1?132:358,bg);
        int n=0;
        for(int j: f.list){
            if(mode==1?j>=12:j<12||j>=15)continue;
            int x=mode==1?155+310*(j%4):205+413*(j-12);
            int y=mode==1?212+221*(j/4):410;
            auto& info=f.area[dest[j].area];n++;
            face(x,y,j,mode==1?116:182,j==f.here);
            if(j==f.here)icon(x-59,y-40,20,56);
            marks(x+54,y-38,info.bits);
            if(info.fresh)label(x-141,y-50,100,"NEW",26,"FFDB47",'c',true);
            label(x-150,y+(mode==1?96:138),300,dest[j].name,34,j==f.here?"FFDC4B":"FFFFFF",'c',true);
        }
        if(!n){rect(172,337,896,144,dark,24);label(194,408,852,"Nothing here with this filter",38,"FFDC60");}
        rect(0,788,1240,138,dark);
        foot(mode==1?"Off-Earth":"Earth","Nearby","Local map");
        bool more=false;
        for(int j=0;j<15;++j)if((j>=12)==(mode==1)&&(f.area[dest[j].area].bits&2)&&!f.area[dest[j].area].locked)more=true;
        if(more){rect(368,804,34,34,0xfff4d6,17);rect(371,807,28,28,0x2ea8ff,14);}
    }else if(mode==2||mode==4){
        bool near=mode==4;
        int count=int(near?f.pins.size():f.list.size());
        for(int row=0;row<5&&row+f.page*5<count;row++){
            int j=f.page*5+row,y=144+row*128;
            rect(30,y,1180,116,brown,17);
            if(near){
                auto& p=f.pins[j];if(p.type>=medalType){kk::Image coin;if(lib.Load(medalIcon.substr(7)+":=80,80",coin))paste(72,y+18,coin);}else icon(112,y+58,p.type==32||p.type==36?p.type:p.type-1,75);
                auto desc=p.type>=medalType?p.title:lib.Text(p.title);label(201,y+58,531,desc.empty()?"Map pin":desc,39,"FFF1D5",'l');
                label(752,y+58,192,to_string(p.yd)+" yd",32,"FFDC60",'r');
                button(980,y+14,204,"Track",true);
            }else{
                int index=f.list[j];auto& q=f.area[dest[index].area];face(110,y+58,index,94,index==f.here);
                label(189,y+58,355,dest[index].name,36,"FFDE56",'l');
                label(558,y+58,355,zone(dest[index].area),31,"FFF1D5",'l');
                marks(950,y+58,q.bits);label(1096,y+58,98,index==f.here?"Here":"View",28,"BDF883");
            }
        }
        if(!count)label(80,412,1080,near?"Nothing nearby":"No places match this filter");
        pager(f.page+1,max(1,(count+4)/5));
    }else if(mode==3||mode==8){
        bool local=mode==8;
        rect(32,143,1176,188,brown,20);
        if(f.dlc&&mode==8){
            kk::Image logo;if(StoryLogo(lib,"kk:story:"+to_string(f.dlc),logo)){kk::Image mini;mini.w=220;mini.h=120;mini.rgba.resize(220*120*4);for(int y=0;y<120;y++)for(int x=0;x<220;x++)memcpy(&mini.rgba[(y*220+x)*4],&logo.rgba[(y*5500+5*x)*4],4);paste(44,174,mini);}
        }else face(150,237,i,139,i==f.here);
        label(275,206,856,local&&!f.zone.empty()?lib.Text(f.zone):regionName.empty()?z.name:regionName,43,"FFDE55",'l');
        label(275,278,850,f.dlc?"Current story":i==f.here?"Current area":r.locked?"Not unlocked yet":"Area overview",32,"FFF1DA",'l');
        auto quest=[&](int y,int num,string key,int level,bool shown){
            icon(95,y,num,69);
            auto text=key.empty()?string{}:lib.Text(key);
            if(num==25&&!text.empty()&&r.subs>1)text+="   +"+to_string(r.subs-1)+" more";
            label(165,y,849,text.empty()?(shown?(num==23?"Main story objective":"Substory marker"):"No "+string(num==23?"main story here":"substory here")):text,36,shown?"FFF1CF":"C8A98D",'l');
            if(level>0)label(1010,y,164,"Lv. "+to_string(level),31,"FFDF62",'r');
        };
        quest(397,23,r.main,r.level,r.bits&1);quest(496,25,r.sub,r.sideLevel,r.bits&2);
        auto stat=[&](int x,string name,int got,int total){
            rect(x,560,573,184,brown,20);label(x+27,607,513,name,36,"FFF1DA",'l');
            label(x+27,678,513,total?to_string(got)+" / "+to_string(total):"Not counted here",35,got==total&&total?"BEF972":"FFDF65",'l');
            if(total){rect(x+29,717,514,10,dark,5);if(got)rect(x+29,717,514*got/total,10,gold,5);}
        };
        stat(32,"D Medals",r.medals,r.total);stat(635,"Memories",r.found,r.mem);
        if(r.bits&4){icon(1100,250,27,66);}
        if(local){
            button(30,814,374,"Places visited");button(433,814,374,"Find memory",false,!f.hasMemory);
            button(836,814,374,"Find D Medal",f.hasMedal,!f.hasMedal);
        }
        else{button(30,814,374,"World Map");button(433,814,374,"All areas");button(836,814,374,f.travel?"Travel":"Unavailable",f.travel,!f.travel);}
    }else{
        rect(65,215,1110,488,brown,27);
        face(620,265,i,186,true);
        label(94,437,1052,mode==5?"Travel to "+string(z.name)+"?":string(z.name),50,"FFDC56");
        if(mode!=5)label(110,533,1020,"Travelling...",33);
        if(mode==5){button(150,581,420,"Cancel");button(670,581,420,"Travel",true);}
    }
    return true;
 }
};
// v1.70's map controller checks the result of the last dialog in mode 14.
// Only enter that state for an idle, closed dialog with no pending cancel.
// Never write the shared dialog, player position or save data.
bool idleDialog(const Mem& m,U world){
    U gi=m.P(world+0x170);
    U mgr=Mem::Heap(gi)?m.P(gi+0x2090):0;
    U win=Mem::Heap(mgr)?m.P(mgr+0x48):0;
    return Mem::Heap(win)&&m.P(win+32)==gi&&m.ObjName(m.P(win+16))=="Xcmn_Win01_C"&&
        (m.D(win+0xc0)>>24)!=3&&!m.D(win+0x64c)&&!(m.D(win+0x650)&0xff0000)&&!m.D(win+0x658);
}
void transfer(State& a,const Mem& m,U world,U field,int state,int& pulse){
    auto h=m.h;
    U w=m.P(field+0x5f8);
    if(++a.timer>360||w!=a.widget||!Mem::Heap(w)||m.P(w+32)!=m.P(world+0x170)){a.close();return;}
    auto mode=m.D(w+0x510);
    if(a.drive==2){
        if(a.timer>30&&mode==0)a.close();
        return;
    }
    if(a.drive==3){
        if(state==1||(state==4&&!mode)){a.close();return;}
        if(state==2&&++a.stable==40)pulse=5;
        if(a.timer>140)a.close();
        return;
    }
    if((state!=3&&state!=4)||(mode!=6&&mode!=12))return;
    if(++a.stable<12)return;
    auto cancel=[&](){a.drive=3;a.timer=a.stable=0;pulse=5;};
    // Earlier saves have fewer rows. Resolve by the game's destination ID,
    // since the index in a completed save is not necessarily today's index.
    U list=m.P(w+0x4d8);
    unsigned n=m.D(w+0x4e0);
    if(!Mem::Heap(list)||!n||n>25||n>m.D(w+0x4e4)||a.target<0||a.target>=24)return cancel();
    unsigned id=a.target+(a.target>=5),slot=0;
    while(slot<n&&m.D(list+32*slot+28)!=id)++slot;
    if(slot==n)return cancel();
    U row=list+32*slot,item=m.P(row),icon=m.P(row+8);
    if(!Mem::Heap(item)||!Mem::Heap(icon)||m.P(item+40)!=m.P(w+0x478)||
       m.P(item+48)!=icon||m.P(icon+40)!=item||m.ObjName(m.P(icon+16))!="Map_World_Icon_C"||
       !(m.D(row+16)&0x101)||(!m.D(w+0x730)&&!m.D(w+0x720))||(m.D(w+0x518)&255))return cancel();
    if(!idleDialog(m,world)){a.close();return;}
    struct Choice {uint32_t index,selected;} choice{slot,slot};
    const uint64_t accepted=14;
    if(!h->write_memory||!(h->capabilities&EDEN_DSMOD_CAP_WRITE_MEMORY)||
       !h->write_memory(h->userdata,w+0x51c,&choice,sizeof choice)||
       m.D(w+0x510)!=mode||m.D(w+0x51c)!=slot||m.D(w+0x520)!=slot||
       !h->write_memory(h->userdata,w+0x510,&accepted,sizeof accepted))return cancel();
    a.drive=2;a.timer=0;
}
void sample(Instance& s,const Mem& m,const vector<Slot>& slots,const int* types,double px,double py,
            bool page,U world,U field,int state,bool available,int travel){
    auto& a=s.atlas;auto& f=a.f;auto h=m.h;int cmd=exchange(a.command,0);
    bool pad=page&&Mem::Heap(field)&&Mem::Heap(world)&&!s.story.cinematic&&!I(h,"pc.top")&&
        I(h,"fight.count")==0&&I(h,"fight.enemyVisibility")==1&&I(h,"ue.pawn")>0;
    if(!pad||(a.world&&(a.world!=world||a.field!=field))){a.close();cmd=0;}
    int pulse=0;
    if(a.drive){
        transfer(a,m,world,field,state,pulse);
    }else if(cmd==3||(!a.drive&&f.mode&&state!=1&&state!=4&&travel<=0)){
        a.close();
    }else if(cmd==1&&!f.open){
    }else if(f.mode&&f.mode!=4&&f.mode!=8&&!f.open&&!f.dlc){
        a.close();
    }else if(cmd==5&&!f.open&&!f.dlc){
    }else if(cmd==1||cmd==2){
        bool hunt=s.hunting;
        s.endHunt();s.placing=false;s.key_open=false;s.selected=kNone;s.toast_ticks=0;
        const bool open=f.open;
        a.close();a.world=world;a.field=field;f.open=open;
        collect(s,f,m,slots,types,px,py);
        f.mode=cmd==2||f.dlc?8:1;
        if(hunt&&f.mode==1){f.filter=3;targets(f);}
        if(exchange(s.alerts.subsOnly,false)&&f.mode==1){
            f.filter=2;targets(f);
            if(!f.list.empty()&&f.list.front()>=12&&f.list.front()<15)f.mode=7;
        }
        a.dirty=true;
    }else if(f.mode){
        if(f.mode==3&&cmd==34&&f.travel&&available){f.mode=5;a.dirty=true;}
        else if(f.mode==5&&cmd==32){f.mode=3;a.dirty=true;}
        else if(f.mode==5&&travel>220&&f.travel&&available&&s.worldCanvas.slate&&s.worldStep==1){
            a.widget=m.P(field+0x5f8);
            a.target=dest[f.sel].slot;a.drive=1;a.timer=0;f.mode=6;a.dirty=true;
        }else if(cmd){
            int mode=f.mode;int index=cmd-10;
            a.dirty=true;
            if(cmd==4){
                if(mode==4){f.mode=8;f.sel=max(0,f.here);}
                else if(mode==3||mode==8)f.mode=4;
                else {f.filter=(f.filter+1)%6;targets(f);}
                f.page=0;
            }else if(cmd==5){
                f.mode=(mode==1||mode==7)?2:1;f.page=0;
                if(f.dlc)a.close();
            }else if(mode==1||mode==7){
                int choice=mode==1?index:12+index;
                if(cmd==30)f.mode=mode==1?7:1;
                else if(cmd==31){f.mode=4;f.page=0;}
                else if(cmd==32)a.close();
                else if(index>=0&&choice<(mode==1?12:15)&&find(f.list.begin(),f.list.end(),choice)!=f.list.end()){
                    f.sel=choice;f.mode=3;
                }
            }else if(mode==2||mode==4){
                int count=int(mode==2?f.list.size():f.pins.size()),n=max(1,(count+4)/5);
                if(cmd==30||cmd==32)f.page=(f.page+(cmd==30?n-1:1))%n;
                else if(index>=0&&index<5&&f.page*5+index<count){
                    int pos=f.page*5+index;
                    if(mode==2){f.sel=f.list[pos];f.mode=3;}
                    else{
                        auto p=f.pins[pos];
                        if(p.type>=medalType){s.track={p.x,p.y,p.type};s.tracked=0;s.pulses=64;s.medalSave=a.save;}
                        for(int i=0;i<kSlots;i++)if(slots[i].on&&types[i]==p.type&&hypot(slots[i].x-p.x,slots[i].y-p.y)<500){
                            s.track={p.x,p.y,p.type};s.tracked=i;s.pulses=64;s.focusing=false;break;
                        }
                        a.close();
                    }
                }
            }else if(mode==8){
                if(cmd==30){s.sheet=2;s.key_open=true;a.close();}
                if(cmd==32&&f.hasMedal){for(auto& p:f.pins)if(p.type>=medalType){s.track={p.x,p.y,p.type};s.tracked=0;s.pulses=64;s.medalSave=a.save;break;}a.close();}
                if(cmd==31&&f.hasMemory){
                    bool found=false;
                    for(auto& p:f.pins)if(p.type==33||p.type==60){
                        s.track={p.x,p.y,p.type};s.tracked=0;s.pulses=64;found=true;break;
                    }
                    if(!found){s.toast="No memory marker in this area";s.toast_ticks=120;}
                    a.close();
                }
            }else if(mode==3){if(cmd==30)f.mode=1;if(cmd==31)f.mode=2;}
        }
    }
    if(f.mode==3){
        bool ok=available&&!f.dlc&&idleDialog(m,world)&&!f.area[dest[f.sel].area].locked;
        if(f.travel!=ok){f.travel=ok;a.dirty=true;}
    }
    if(f.mode&&a.dirty){
        lock_guard lock(s.mu);
        s.atFrame=f;
        a.key="module:kk:atlas:"+to_string(++s.atSerial);
        a.dirty=false;
    }
    PubI(h,"kk.atStep",a.drive);PubI(h,"kk.at",f.mode);PubI(h,"kk.atDrive",a.drive!=0);
    PubI(h,"kk.atPulse",pulse);PubI(h,"kk.atTravel",f.mode==3&&f.travel);
    PubT(h,"kk.atImage",f.mode?a.key:"");
}
} // atlas
