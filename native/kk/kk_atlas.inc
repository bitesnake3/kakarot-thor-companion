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
// Is this Fast Travel place open at this point of its story?
bool opened(const Mem& m,U save,const Place& p,const vector<string>& used){
    const auto need=opens(p);
    if(!*need.quest)return true;
    if(!Mem::Heap(save))return false;
    const U at=save+progress::CurrentQuest(p.story);const string now=progress::Name(m,m.P(at));
    if(now.rfind("DLC_0",0)!=0||now<need.quest||(now==need.quest&&int(m.D(at+8))<need.phase))return false;
    return !*need.platform||find(used.begin(),used.end(),string("FastTravelDestination_")+need.platform)!=used.end();
}
// Is any place open? Before that the game's area map has no Fast Travel at all.
bool fastOpen(Instance& s,const Mem& m,U world){
    if(s.story.story<7)return false;
    if(s.ticks%20!=0&&s.fastWorld==world)return s.fastOpen;
    s.fastWorld=world;s.fastOpen=false;
    U gi=m.P(world+0x170),owner=Mem::Heap(gi)?m.P(gi+0x1ed8):0,save=Mem::Heap(owner)?m.P(owner+0x100):0;
    for(const auto& p:places)if(p.story==s.story.story&&opened(m,save,p,{}))s.fastOpen=true;
    return s.fastOpen;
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
    if(f.dlc){
        f.away.clear();f.seen.clear();f.sel=0;f.layer=1;
        vector<string> known;
        if(f.dlc>=7&&Mem::Heap(s.atlas.save))known=progress::Names(m,s.atlas.save+0x2de8b8);   // ATSaveGameFastTravel: platforms used
        for(int i=0;i<int(size(places));++i)if(places[i].story==f.dlc){
            f.away.push_back(i);
            f.seen.push_back(f.dlc<7||opened(m,s.atlas.save,places[i],known));
        }
        // The Demon World the player is in comes first.
        if(f.dlc==8)for(int i=0;i<int(f.away.size());++i){
            const auto& q=places[f.away[size_t(i)]];
            if(q.layer==2&&s.map>=0&&kMaps[s.map].key==(q.id?43:42)){f.layer=2;f.sel=i;}
        }
    }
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
    for(int i=1;i<=19;++i)if((f.area[i].bits&2)&&!f.area[i].locked){al.areas|=1u<<i;al.subs[size_t(i)]=f.area[i].subs;}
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
 // Smooth shapes in the look of companion/chrome.py: a gradient from top to bottom inside a convex outline.
 struct P{float x,y;};
 void poly(const vector<P>& p,int top,int bottom,float alpha=1){
    float y0=1e9f,y1=-1e9f;for(auto& a:p){y0=min(y0,a.y);y1=max(y1,a.y);}
    vector<float> cover(size_t(img.w));
    for(int y=max(0,int(floor(y0)));y<min(img.h,int(ceil(y1)));++y){
        fill(cover.begin(),cover.end(),0.f);
        for(int k=0;k<4;++k){
            const float yy=y+(k+.5f)/4;float l=1e9f,h=-1e9f;
            for(size_t i=0;i<p.size();++i){
                const P a=p[i],b=p[(i+1)%p.size()];
                if((a.y<=yy)==(b.y<=yy))continue;
                const float x=a.x+(yy-a.y)*(b.x-a.x)/(b.y-a.y);l=min(l,x);h=max(h,x);
            }
            if(h<=l)continue;
            for(int x=max(0,int(l));x<min(img.w,int(ceil(h)));++x)cover[size_t(x)]+=max(0.f,min(h,x+1.f)-max(l,float(x)))/4;
        }
        const float t=clamp((y+.5f-y0)/max(1.f,y1-y0),0.f,1.f);
        for(int x=0;x<img.w;++x)if(cover[size_t(x)]>0){
            const float a=min(1.f,cover[size_t(x)])*alpha;auto q=&img.rgba[4*(size_t(y)*img.w+x)];
            for(int c=0;c<3;++c){const int sh=16-8*c;const float v=float(top>>sh&255)*(1-t)+float(bottom>>sh&255)*t;q[c]=uint8_t(lround(q[c]+(v-q[c])*a));}
            q[3]=255;
        }
    }
 }
 void box(float x,float y,float w,float h,int top,int bottom,float alpha=1){poly({{x,y},{x+w,y},{x+w,y+h},{x,y+h}},top,bottom,alpha);}
 void disc(float cx,float cy,float r,int color,float alpha=1){
    for(int y=max(0,int(cy-r-1));y<min(img.h,int(cy+r+2));++y)for(int x=max(0,int(cx-r-1));x<min(img.w,int(cx+r+2));++x){
        const float a=clamp(r+.5f-hypot(x+.5f-cx,y+.5f-cy),0.f,1.f)*alpha;if(a<=0)continue;
        auto q=&img.rgba[4*(size_t(y)*img.w+x)];for(int c=0;c<3;++c)q[c]=uint8_t(lround(q[c]+(float(color>>(16-8*c)&255)-q[c])*a));q[3]=255;
    }
 }
 void hexa(float x,float y,float w,float h,int edge,int top,int bottom,float t=4){
    const float k=min(26.f,h*.28f);
    auto pts=[&](float n,float dy){return vector<P>{{x+k+n*.7f,y+n+dy},{x+w-k-n*.7f,y+n+dy},{x+w-n*1.6f,y+h/2+dy},{x+w-k-n*.7f,y+h-n+dy},{x+k+n*.7f,y+h-n+dy},{x+n*1.6f,y+h/2+dy}};};
    poly(pts(0,4),0x1d0a04,0x1d0a04,.6f);poly(pts(0,0),edge,edge);poly(pts(t,0),top,bottom);
    box(x+k+6,y+t+1,w-2*k-12,2,0xffffff,0xffffff,.45f);
 }
 void button(int x,int y,int w,string s,bool hot=false,bool off=false){
    if(hot&&!off)hexa(x,y,w,85,0xfffbd0,0xfff27a,0xf6b91a);
    else if(off)hexa(x,y,w,85,0x8b7466,0x5b4a42,0x3f322c);
    else hexa(x,y,w,85,0xf28a3e,0x7a3014,0x4b1b0b);
    label(x+16,y+42,w-32,s,33,off?"C9B8AA":hot?"4A2A02":"FFF6DD");
 }
 void row(int x,int y,int w,int h){box(x,y,w,h,0x1d0a04,0x1d0a04,.5f);box(x,y,w,h-3,0xc65f18,0xae4e10);box(x,y,w,2,0xffb45e,0xffb45e,.6f);}
 void sheet(int x,int y,int w,int h){box(x,y,w,h,0x7d2c0b,0x7d2c0b);box(x+2,y+2,w-4,h-4,0xee6a2c,0xee6a2c);box(x+6,y+6,w-12,h-12,0x4e3a31,0x6b574b);}
 void dim(int y,int h,int color,float a){box(0,y,1240,h,color,color,a);}
 void field(){  // the warm dark field of the other pages, with light from the middle
    for(int y=0;y<img.h;++y)for(int x=0;x<img.w;++x){
        const float t=min(1.f,hypot((x-860)/900.f,(y-430)/760.f));auto q=&img.rgba[4*(size_t(y)*img.w+x)];
        q[0]=uint8_t(122-85*t);q[1]=uint8_t(44-32*t);q[2]=uint8_t(18-11*t);q[3]=255;
    }
 }
 void head(){
    box(0,0,1240,118,0xe9642b,0xc9480f);box(0,118,1240,7,0x33200c,0x33200c);
    kk::Image c;if(lib.Load("kk:x:Xcmn_Cloud04:=430,199",c))paste(-205,-92,c);
 }
 // Where you are, on the left of the head.
 void place(string small,string big,int w){
    kk::Image a;if(lib.Load("kk:x:Micon20:=62,62",a))paste(158,30,a);
    if(big.size()>20){label(228,60,w,big,34,"FFF9EA",'l',true);return;}   // two lines, no room for more
    label(228,33,w,small,25,"FFE9A8",'l',true);label(228,78,w,big,40,"FFF9EA",'l',true);
 }
 void icon(int x,int y,int num,int size=54){
    kk::Image a;
    if(lib.Load("kk:x:Micon"+string(num<10?"0":"")+to_string(num)+":="+to_string(size)+","+to_string(size),a))paste(x-size/2,y-size/2,a);
 }
 // A round picture in the frame of the game's World Map.
 void portrait(int x,int y,const string& key,int size,bool selected,bool dark=false){
    if(selected)for(int i=0;i<8;++i)disc(x,y,size/2+22-i*1.5f,0xfff02a,.10f);
    disc(x,y+4,size/2+10,0x1d0a04,.45f);disc(x,y,size/2+9,0x2b1206);disc(x,y,size/2+6,selected?0xfff02a:0xf2d79c);
    kk::Image a;const int n=size+4;
    if(!lib.Load("kk:x:"+key+":="+to_string(n)+","+to_string(n),a))return;
    for(int j=0;j<n;++j)for(int i=0;i<n;++i){
        const int X=x-n/2+i,Y=y-n/2+j;if(X<0||Y<0||X>=img.w||Y>=img.h)continue;
        auto q=&a.rgba[4*(size_t(n)*j+i)];const float v=clamp(size/2+.5f-hypot(X+.5f-x,Y+.5f-y),0.f,1.f)*q[3]/255.f;if(v<=0)continue;
        auto p=&img.rgba[4*(size_t(Y)*img.w+X)];const float g=dark?(q[0]+q[1]+q[2])/3.f*.45f:0;
        for(int k=0;k<3;++k)p[k]=uint8_t(lround(p[k]+((dark?g:q[k])-p[k])*v));
    }
 }
 void face(int x,int y,int i,int size,bool selected,bool dark=false){portrait(x,y,"AT/Content/Art/UI/Map_World/Tex_Icon/Icon_Area"+string(dest[i].icon)+"_00",size,selected,dark);}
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
    label(433,858,374,"Page "+to_string(page)+" of "+to_string(pages),32,"FFE98A");
    button(836,814,374,"Next");
 }
 void footer(){sheet(16,764,1208,156);}
 // Travel in the stories sold separately: the World Map, or the game's own Fast Travel map.
 void away(const Frame& f){
    const bool demon=f.dlc>=7;
    const auto& pick=places[f.away[size_t(f.sel)]];
    const string zoneName=f.zone.empty()?"":lib.Text(f.zone);
    if(f.mode==2){
        field();head();place("Travel to","Places",300);button(810,17,194,"Map");button(1017,17,198,"Close");
        const int n=int(f.away.size());
        for(int k=0;k<5&&f.page*5+k<n;++k){
            const int j=f.page*5+k,y=144+k*128;const auto& q=places[f.away[size_t(j)]];
            row(30,y,1180,116);
            portrait(104,y+56,demon?(q.layer==2?string(q.id?"Area_Fast_Travel_02_D08":"Area_Fast_Travel_01_D08"):string(f.dlc==7?"Icon_Fast_Travel":"Icon_Fast_Travel_D08")):"AT/Content/Art/UI/Map_World/Tex_Icon/Icon_Area"+string(q.key)+"_00",84,false,!f.seen[size_t(j)]);
            label(180,y+(*q.area?40:56),760,q.name,36,"FFF9EA",'l',true);if(*q.area)label(180,y+84,760,q.area,25,"FFE9A8",'l');
            label(960,y+56,220,f.seen[size_t(j)]?"Show":"Not open",28,f.seen[size_t(j)]?"FFE98A":"D8CFC6",'r');
        }
        pager(f.page+1,max(1,(n+4)/5));return;
    }
    kk::Image bg;box(0,120,1240,641,0x203959,0x203959);box(0,761,1240,165,0x4a1c0b,0x250c05);
    if(demon){   // drawn 1920x1080 by the game, stored smaller
        const string map="kk:x:"+string(f.dlc==7?"BG_Fasttravel_Map":"BG_Fast_Travel_Map_D08");kk::Image all;
        if(lib.Load(map,all)&&all.w>0){
            auto at=[&](int v){return to_string(int(lround(v*all.w/1920.)));};
            if(lib.Load(map+":@"+at(52)+","+at(40)+","+at(1816)+","+at(931)+":=1240,636",bg))paste(0,125,bg);
        }
    }
    else if(lib.Load("kk:x:Bg_World:@480,88,1794,920:=1240,636",bg))paste(0,125,bg);
    if(f.layer==2)dim(125,636,0x1c1a3a,.55f);
    head();place(demon?"Fast Travel from":"You are in",zoneName.empty()?"Here":zoneName,560);
    if(demon)button(830,17,180,"List");
    button(1017,17,208,"Close");
    if(f.dlc==8){button(20,137,250,"First World",f.layer==1);button(278,137,270,"Second World",f.layer==2);}
    if(demon){
        for(int pass=0;pass<2;++pass)for(int j=0;j<int(f.away.size());++j){
            const auto& q=places[f.away[size_t(j)]];if(q.layer!=f.layer||(j==f.sel)!=(pass==1))continue;
            const int x=int(mapX(q.x)),y=int(mapY(q.y));
            if(q.layer==2){portrait(x,y+30,q.id?"Area_Fast_Travel_02_D08":"Area_Fast_Travel_01_D08",176,j==f.sel);label(x-190,y+146,380,q.name,34,j==f.sel?"FFF02A":"FFF9EA",'c',true);continue;}
            if(j==f.sel){for(int i=0;i<8;++i)disc(x,y,40-i*2,0xfff02a,.13f);disc(x,y,31,0xfff02a);disc(x,y,27,0x4b1b0b);}
            kk::Image pin;const int n=j==f.sel?58:50;
            if(lib.Load("kk:x:"+string(f.dlc==7?"Icon_Fast_Travel":"Icon_Fast_Travel_D08")+":="+to_string(n)+","+to_string(n),pin)){
                if(!f.seen[size_t(j)])for(size_t k=0;k<pin.rgba.size();k+=4){const int g=(pin.rgba[k]+pin.rgba[k+1]+pin.rgba[k+2])/3;pin.rgba[k]=pin.rgba[k+1]=pin.rgba[k+2]=uint8_t(g*3/4);}
                paste(x-n/2,y-n/2,pin);
            }
        }
    }else for(int j=0;j<int(f.away.size())&&j<12;++j){
        const auto& q=places[f.away[size_t(j)]];const int x=155+310*(j%4),y=204+212*(j/4);
        portrait(x,y,"AT/Content/Art/UI/Map_World/Tex_Icon/Icon_Area"+string(q.key)+"_00",116,j==f.sel);
        label(x-152,y+88,304,q.name,31,j==f.sel?"FFF02A":"FFF9EA",'c',true);
    }
    footer();
    label(48,814,820,pick.name,38,"FFE12A",'l',true);
    label(48,872,820,!f.seen[size_t(f.sel)]?"Not open yet":*pick.area?pick.area:"Tap a place, then Travel here",27,"FFE9C0",'l');
    button(896,800,306,f.travel?"Travel here":"Not now",f.travel,!f.travel);
 }
 bool draw(const Frame& f){
    img.w=1240;img.h=926;img.rgba.assign(1240*926*4,255);
    const int mode=f.mode,i=f.sel;
    if(f.dlc&&mode==6){
        field();sheet(65,215,1110,488);const auto& q=places[f.away[size_t(i)]];
        portrait(620,330,f.dlc<7?"AT/Content/Art/UI/Map_World/Tex_Icon/Icon_Area"+string(q.key)+"_00":q.layer==2?string(q.id?"Area_Fast_Travel_02_D08":"Area_Fast_Travel_01_D08"):string(f.dlc==7?"Icon_Fast_Travel":"Icon_Fast_Travel_D08"),186,true);
        label(94,500,1052,q.name,50,"FFE12A",'c',true);label(110,585,1020,"Travelling...",34);return true;
    }
    if(f.dlc&&mode!=8&&mode!=4){away(f);return true;}
    auto& z=dest[i];auto& r=f.area[z.area];
    string regionName=zone(z.area);
    const char* filters[]={"Show all","Main story","Substories","Dragon Balls","Collectibles","New"};
    const string hereName=!f.zone.empty()?lib.Text(f.zone):f.here>=0?dest[f.here].name:"";
    if(mode==1||mode==7){
        kk::Image bg;box(0,120,1240,641,0x203959,0x203959);box(0,761,1240,165,0x4a1c0b,0x250c05);
        if(lib.Load("kk:x:Bg_World:@480,88,1794,920:=1240,636",bg))paste(0,125,bg);
        if(mode==7)dim(125,636,0x0c1230,.62f);
        head();place("You are in",hereName.empty()?"Here":hereName,330);
        button(572,17,240,filters[f.filter],f.filter!=0);button(822,17,176,"List");button(1008,17,216,"Local map");
        int n=0;
        for(int j: f.list){
            if(mode==1?j>=12:j<12||j>=15)continue;
            const int x=mode==1?155+310*(j%4):205+413*(j-12),y=mode==1?204+212*(j/4):410;
            auto& info=f.area[dest[j].area];n++;
            face(x,y,j,mode==1?116:190,j==f.sel,info.locked);
            if(j==f.here){kk::Image me;if(lib.Load("kk:x:Micon20:=54,54",me))paste(x-84,y-64,me);}
            marks(x+50,y-42,info.bits);
            if(info.fresh)label(x-141,y-50,100,"NEW",26,"FFDB47",'c',true);
            label(x-152,y+(mode==1?88:142),304,dest[j].name,mode==1?31:36,j==f.sel?"FFF02A":"FFF9EA",'c',true);
        }
        if(!n){sheet(172,337,896,144);label(194,408,852,"Nothing here with this filter",36,"FFE98A");}
        footer();
        label(48,808,400,z.name,38,"FFE12A",'l',true);
        string line=r.locked?"Not unlocked yet":r.subs?to_string(r.subs)+(r.subs==1?" side quest":" side quests"):r.total?"D Medals "+to_string(r.medals)+" / "+to_string(r.total):regionName;
        label(48,860,400,line,27,r.subs&&!r.locked?"8FDCFF":"FFE9C0",'l');
        if(r.subs&&r.total&&!r.locked)label(48,893,400,"D Medals "+to_string(r.medals)+" / "+to_string(r.total),22,"FFE9C0",'l');
        button(456,800,216,mode==1?"Off-Earth":"Earth");button(680,800,206,"Details");
        button(894,800,312,f.travel?"Travel here":r.locked?"Locked":"Not now",f.travel,!f.travel);
        bool more=false;
        for(int j=0;j<15;++j)if((j>=12)==(mode==1)&&(f.area[dest[j].area].bits&2)&&!f.area[dest[j].area].locked)more=true;
        if(more){disc(656,808,17,0xfff4d6);disc(656,808,13,0x2ea8ff);}
        return true;
    }
    field();head();
    if(mode==2||mode==4){
        bool near=mode==4;
        place(near?"Around you":"World Map",near?"Nearby":"Places",300);
        if(near)button(546,17,251,"Area info");else button(546,17,251,filters[f.filter],f.filter!=0);
        if(near)button(810,17,194,f.dlc?"Local":"World",false,!f.dlc&&!f.open);else button(810,17,194,"Map");
        button(1017,17,198,"Close");
        int count=int(near?f.pins.size():f.list.size());
        for(int k=0;k<5&&k+f.page*5<count;k++){
            int j=f.page*5+k,y=144+k*128;
            row(30,y,1180,116);
            if(near){
                auto& p=f.pins[j];if(p.type>=medalType){kk::Image coin;if(lib.Load(medalIcon.substr(7)+":=80,80",coin))paste(72,y+18,coin);}else icon(112,y+58,p.type==32||p.type==36?p.type:p.type-1,75);
                auto desc=p.type>=medalType?p.title:lib.Text(p.title);label(201,y+58,531,desc.empty()?"Map pin":desc,37,"FFF9EA",'l',true);
                label(752,y+58,192,to_string(p.yd)+" yd",32,"FFE98A",'r');
                button(980,y+14,204,"Track",true);
            }else{
                int index=f.list[j];auto& q=f.area[dest[index].area];face(104,y+56,index,86,false,q.locked);
                label(180,y+56,370,dest[index].name,35,"FFF9EA",'l',true);
                label(565,y+56,345,zone(dest[index].area),29,"FFE9A8",'l');
                marks(950,y+58,q.bits);label(1080,y+56,104,index==f.here?"Here":"Show",28,"FFE98A",'r');
            }
        }
        if(!count)label(80,412,1080,near?"Nothing nearby":"No places match this filter");
        pager(f.page+1,max(1,(count+4)/5));
    }else if(mode==3||mode==8){
        bool local=mode==8;
        const string big=local&&!f.zone.empty()?lib.Text(f.zone):regionName.empty()?z.name:regionName;
        place(f.dlc?"Current story":i==f.here?"You are in":r.locked?"Not unlocked yet":z.name,big,310);
        button(546,17,251,"Nearby");button(810,17,194,f.dlc?"Local":"World",false,!f.dlc&&!f.open);button(1017,17,198,"Close");
        auto quest=[&](int y,int num,string key,int level,bool shown){
            row(32,y,1176,112);icon(96,y+55,num,74);
            auto text=key.empty()?string{}:lib.Text(key);
            if(num==25&&!text.empty()&&r.subs>1)text+="   +"+to_string(r.subs-1)+" more";
            label(165,y+55,840,text.empty()?(shown?(num==23?"Main story objective":"Substory marker"):"No "+string(num==23?"main story here":"substory here")):text,35,shown?"FFF9EA":"E8CDB0",'l',shown);
            if(level>0)label(1010,y+55,170,"Lv. "+to_string(level),31,"FFE98A",'r');
        };
        sheet(32,146,1176,154);
        if(f.dlc&&local){
            kk::Image logo;if(StoryLogo(lib,"kk:story:"+to_string(f.dlc),logo)){kk::Image mini;mini.w=220;mini.h=120;mini.rgba.resize(220*120*4);for(int y=0;y<120;y++)for(int x=0;x<220;x++)memcpy(&mini.rgba[(y*220+x)*4],&logo.rgba[(y*5500+5*x)*4],4);paste(56,162,mini);}
        }else face(130,222,i,112,i==f.here);
        label(300,192,850,big,42,"FFE12A",'l',true);
        label(300,252,800,f.dlc?"Current story":i==f.here?"Current area":r.locked?"Not unlocked yet":"Area overview",30,"FFE9C0",'l');
        if(r.bits&4)icon(1130,222,27,76);
        quest(318,23,r.main,r.level,r.bits&1);quest(440,25,r.sub,r.sideLevel,r.bits&2);
        auto stat=[&](int x,string name,int got,int total){
            sheet(x,568,573,196);box(x+6,574,561,56,0xf37a35,0xe4581f);label(x+27,602,513,name,33,"471A07",'l');
            label(x+27,674,513,total?to_string(got)+" / "+to_string(total):"Not counted here",38,got==total&&total?"BEF972":"FFF9EA",'l',true);
            if(total){box(x+27,718,518,22,0xf1dfa6,0xf1dfa6);box(x+30,721,512,16,0x1d120c,0x1d120c);if(got)box(x+30,721,512.f*got/total,16,0xffe98a,0xf7a51a);}
        };
        stat(32,"D Medals",r.medals,r.total);stat(635,"Memories",r.found,r.mem);
        if(local){
            button(30,814,374,"Places visited");button(433,814,374,"Find memory",false,!f.hasMemory);
            button(836,814,374,"Find D Medal",f.hasMedal,!f.hasMedal);
        }
        else{button(30,814,374,"World Map");button(433,814,374,"All areas");button(836,814,374,f.travel?"Travel here":"Not now",f.travel,!f.travel);}
    }else{
        sheet(65,215,1110,488);
        face(620,330,i,186,true);
        label(94,500,1052,z.name,50,"FFE12A",'c',true);
        label(110,585,1020,"Travelling...",34);
    }
    return true;
 }
};
// v1.70's map controller checks the result of the last dialog in mode 14.
// Only enter that state for an idle, closed dialog with no pending cancel.
// Never write an open dialog, player position or save data.
// Backing out of any question leaves "cancelled" (+0x652) and the row (+0x658) behind in the closed dialog
// until the next question. That is no reason to refuse a trip: closedDialog() allows it, and transfer()
// clears the two right before the map controller looks at them.
bool idleDialog(const Mem& m,U world){
    U gi=m.P(world+0x170);
    U mgr=Mem::Heap(gi)?m.P(gi+0x2090):0;
    U win=Mem::Heap(mgr)?m.P(mgr+0x48):0;
    return Mem::Heap(win)&&m.P(win+32)==gi&&m.ObjName(m.P(win+16))=="Xcmn_Win01_C"&&
        (m.D(win+0xc0)>>24)!=3&&!m.D(win+0x64c)&&!(m.D(win+0x650)&0xff0000)&&!m.D(win+0x658);
}
U closedDialog(const Mem& m,U world){
    U gi=m.P(world+0x170),mgr=Mem::Heap(gi)?m.P(gi+0x2090):0,win=Mem::Heap(mgr)?m.P(mgr+0x48):0;
    return Mem::Heap(win)&&m.P(win+32)==gi&&m.ObjName(m.P(win+16))=="Xcmn_Win01_C"&&(m.D(win+0xc0)>>24)!=3&&!m.D(win+0x64c)?win:0;
}
void transfer(Instance& s,const Mem& m,U world,U field,int state,int& pulse){
    auto h=m.h;auto& a=s.atlas;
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
    if(!Mem::Heap(list)||!n||n>25||n>m.D(w+0x4e4)||a.target<0||a.target>=25)return cancel();
    unsigned id=unsigned(a.target),slot=0;
    while(slot<n&&m.D(list+32*slot+28)!=id)++slot;
    if(slot==n){s.toast="That place is not open yet";s.toast_ticks=180;return cancel();}
    U row=list+32*slot,item=m.P(row),icon=m.P(row+8);
    if(!Mem::Heap(item)||!Mem::Heap(icon)||m.P(item+40)!=m.P(w+0x478)||
       m.P(item+48)!=icon||m.P(icon+40)!=item||m.ObjName(m.P(icon+16))!="Map_World_Icon_C"||
       !(m.D(row+16)&0x101)||(!m.D(w+0x730)&&!m.D(w+0x720))||(m.D(w+0x518)&255))return cancel();
    if(!idleDialog(m,world)){
        const uint8_t none=0;const uint32_t first=0;const U win=closedDialog(m,world);
        if(!win||!h->write_memory||!h->write_memory(h->userdata,win+0x652,&none,1)||!h->write_memory(h->userdata,win+0x658,&first,4)||!idleDialog(m,world))return cancel();
    }
    struct Choice {uint32_t index,selected;} choice{slot,slot};
    const uint64_t accepted=14;
    if(!h->write_memory||!(h->capabilities&EDEN_DSMOD_CAP_WRITE_MEMORY)||
       !h->write_memory(h->userdata,w+0x51c,&choice,sizeof choice)||
       m.D(w+0x510)!=mode||m.D(w+0x51c)!=slot||m.D(w+0x520)!=slot||
       !h->write_memory(h->userdata,w+0x510,&accepted,sizeof accepted))return cancel();
    a.drive=2;a.timer=0;
}
// The Demon Realm: AT_UIFastTravelMap (field +0x860). It takes the chosen row from memory, like the cursor
// would set it, and then asks and checks everything itself; the answers go through the pad.
//   +0x5b0 2 = ready   +0x5b7 something is chosen   +0x5c0, +0x5c4 row in the first world, +0x69c in the second
//   +0x5f0 rows of 0x48 bytes, name at +0x10        +0x688 world shown, 3 while it asks       +0x5a0 second world, row at +0x430
//   dialog +0x658: 1 No, 0 Yes
U askWindow(const Mem& m,U world){U gi=m.P(world+0x170),g=Mem::Heap(gi)?m.P(gi+0x2090):0;return Mem::Heap(g)?m.P(g+0x48):0;}
void demonTravel(Instance& s,const Mem& m,U world,U field,int state,int& pulse){
    auto& a=s.atlas;auto h=m.h;
    const U w=m.P(field+0x860),win=askWindow(m,world);
    const bool open=Mem::Heap(w)&&m.ObjName(m.P(w+16))=="Shop_Fasttravel_C",asking=Mem::Heap(win)&&(m.D(win+0xc0)>>24)==3&&m.D(win+0x64c)==3;
    auto step=[&](int next,int key=0){a.drive=next;a.stable=a.tries=0;pulse=key;if(next==14)a.timer=0;};
    if(++a.timer>900){a.close();return;}
    if(a.drive==14){   // back out, one B at a time, until the field is there again
        if(!open&&(state==1||state==4)){if(++a.stable>12)a.close();return;}
        if(++a.stable%45==20)pulse=5;
        return;
    }
    if(a.drive==13){if(!open||a.stable++>240)a.close();return;}
    if(!open){   // X on the area map, again if it came too early
        if(state==2&&s.worldStep!=1&&++a.stable%50==0){
            if(a.stable<150)pulse=4;
            else{s.toast="Fast Travel is not possible right now";s.toast_ticks=180;step(14);}
        }else if(a.timer>420)step(14);
        return;
    }
    const auto& q=places[a.place];
    if(a.drive==10){
        if(m.D(w+0x5b0)!=2||m.D(w+0x688)>2||asking){a.stable=min(a.stable,0);return;}
        if(++a.stable<14)return;
        if(int(m.D(w+0x688))!=q.layer){if(++a.tries>3)return step(14);a.stable=-70;pulse=4;return;}
        int row=q.id;
        if(q.layer==1){
            const U list=m.P(w+0x5f0);const int n=int(m.D(w+0x5f8));row=-1;
            if(Mem::Heap(list)&&n>0&&n<=40)for(int i=0;i<n;++i)if(progress::Name(m,m.P(list+0x48*unsigned(i)+0x10))==q.key)row=i;
        }
        if(row<0){s.toast="You have not been there yet";s.toast_ticks=180;return step(14);}
        const uint8_t yes=1;const int both[2]={row,row};const U sub=m.P(w+0x5a0);
        bool put=h->write_memory&&(h->capabilities&EDEN_DSMOD_CAP_WRITE_MEMORY);
        if(q.layer==1)put=put&&h->write_memory(h->userdata,w+0x5c0,both,8);
        else put=put&&Mem::Heap(sub)&&h->write_memory(h->userdata,w+0x69c,&row,4)&&h->write_memory(h->userdata,sub+0x430,&row,4);
        if(!put||!h->write_memory(h->userdata,w+0x5b7,&yes,1))return step(14);
        return step(11,3);
    }
    if(a.drive==11){
        if(!asking){if(++a.stable>240)step(14);else if(a.stable%60==0)pulse=3;return;}
        if(++a.tries<10)return;
        if(m.D(win+0x658)==0)return step(12);
        if((a.tries-10)%40==0)pulse=6;
        if(a.tries>200)step(14);
        return;
    }
    if(a.drive==12){   // "Yes" is lit
        if(!asking)return step(13);
        if(m.D(win+0x658))return step(11);
        if(++a.stable==6)pulse=3;
        if(a.stable>160)step(14);
    }
}
void sample(Instance& s,const Mem& m,const vector<Slot>& slots,const int* types,double px,double py,
            bool page,U world,U field,int state,bool available,int travel){  // available: a trip can start now
    auto& a=s.atlas;auto& f=a.f;auto h=m.h;int cmd=exchange(a.command,0);
    bool pad=page&&Mem::Heap(field)&&Mem::Heap(world)&&!s.story.cinematic&&!I(h,"pc.top")&&
        I(h,"fight.count")==0&&NoFoe(h)&&I(h,"ue.pawn")>0;
    if(!pad||(a.world&&(a.world!=world||a.field!=field))){a.close();cmd=0;}
    int pulse=0;
    if(a.drive){
        if(a.drive>=10)demonTravel(s,m,world,field,state,pulse);else transfer(s,m,world,field,state,pulse);
    }else if(cmd==3||(!a.drive&&f.mode&&state!=1&&state!=4&&travel<=0)){
        a.close();
    }else if(cmd==1&&!f.open&&s.story.story<7){
    }else if(f.mode&&f.mode!=4&&f.mode!=8&&!f.open&&f.dlc<7){
        a.close();
    }else if(cmd==5&&!f.open&&!f.dlc){
    }else if(cmd==1||cmd==2){
        bool hunt=s.hunting;
        s.endHunt();s.placing=false;s.key_open=false;s.selected=kNone;s.toast_ticks=0;
        const bool open=f.open;
        a.close();a.world=world;a.field=field;f.open=open;
        collect(s,f,m,slots,types,px,py);
        f.mode=cmd==2||(f.dlc&&f.away.empty())?8:f.dlc>=7?9:1;
        if(hunt&&f.mode==1){f.filter=3;targets(f);}
        if(exchange(s.alerts.subsOnly,false)&&f.mode==1){
            f.filter=2;targets(f);
            if(!f.list.empty()&&f.list.front()>=12&&f.list.front()<15)f.mode=7;
        }
        a.dirty=true;
    }else if(f.mode){
        if(f.travel&&travel>220&&available&&s.worldStep==1&&(f.mode==1||f.mode==3||f.mode==7||f.mode==9)){
            a.timer=a.stable=a.tries=0;
            if(f.dlc)a.place=f.away[size_t(f.sel)];
            if(f.dlc>=7)a.drive=10;
            else if(s.worldCanvas.slate){a.widget=m.P(field+0x5f8);a.target=f.dlc?places[a.place].id:dest[f.sel].slot+(dest[f.sel].slot>=5);a.drive=1;}
            if(a.drive){f.mode=6;a.dirty=true;}
        }else if(cmd){
            int mode=f.mode;int index=cmd-10;
            a.dirty=true;
            if(f.dlc&&(mode==1||mode==2||mode==9)){
                const int n=int(f.away.size()),home=f.dlc>=7?9:1;
                if(cmd==5){f.mode=mode==2?home:2;f.page=mode==2?0:f.sel/5;}
                else if(cmd==32&&mode!=2)a.close();
                else if((cmd==35||cmd==36)&&f.dlc==8){
                    f.layer=cmd-34;for(int j=n;j--;)if(places[f.away[size_t(j)]].layer==f.layer)f.sel=j;
                }else if(cmd==60&&mode==9){   // a tap on the map: the closest place
                    double best=95;
                    for(int j=0;j<n;++j){
                        const auto& q=places[f.away[size_t(j)]];if(q.layer!=f.layer)continue;
                        const double d=hypot(mapX(q.x)-s.press.sx,mapY(q.y)+(q.layer==2?30:0)-s.press.sy)*(q.layer==2?.7:1);
                        if(d<best){best=d;f.sel=j;}
                    }
                }else if(mode==1&&index>=0&&index<n&&index<12)f.sel=index;
                else if(mode==2){
                    const int pages=max(1,(n+4)/5);
                    if(cmd==30||cmd==32)f.page=(f.page+(cmd==30?pages-1:1))%pages;
                    else if(index>=0&&index<5&&f.page*5+index<n){f.sel=f.page*5+index;f.layer=places[f.away[size_t(f.sel)]].layer;f.mode=home;}
                }
            }else if(cmd==4){
                if(mode==4){f.mode=8;f.sel=max(0,f.here);}
                else if(mode==3||mode==8)f.mode=4;
                else {f.filter=(f.filter+1)%6;targets(f);}
                f.page=0;
            }else if(cmd==5){
                f.mode=(mode==1||mode==7)?2:1;f.page=0;
                if(f.dlc)a.close();
                if(f.mode==1&&f.sel>=12&&f.sel<15)f.mode=7;
            }else if(mode==1||mode==7){
                int choice=mode==1?index:12+index;
                if(cmd==30){f.mode=mode==1?7:1;f.sel=f.mode==7?12:max(0,min(f.here,11));}
                else if(cmd==31)f.mode=3;
                else if(cmd==32)a.close();
                else if(index>=0&&choice<(mode==1?12:15)&&find(f.list.begin(),f.list.end(),choice)!=f.list.end()){
                    f.sel=choice;
                }
            }else if(mode==2||mode==4){
                int count=int(mode==2?f.list.size():f.pins.size()),n=max(1,(count+4)/5);
                if(cmd==30||cmd==32)f.page=(f.page+(cmd==30?n-1:1))%n;
                else if(index>=0&&index<5&&f.page*5+index<count){
                    int pos=f.page*5+index;
                    if(mode==2){f.sel=f.list[pos];f.mode=f.sel<12?1:f.sel<15?7:3;}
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
            }else if(mode==3){if(cmd==30)f.mode=f.sel>=12&&f.sel<15?7:1;if(cmd==31)f.mode=2;}
        }
    }
    if(pulse){a.held=pulse;a.left=2;}else if(a.left>0){--a.left;pulse=a.held;}
    if(f.mode==1||f.mode==3||f.mode==7||f.mode==9){
        bool ok=available&&closedDialog(m,world)&&(f.dlc?!f.away.empty()&&f.seen[size_t(f.sel)]:!f.area[dest[f.sel].area].locked);
        if(f.travel!=ok){f.travel=ok;a.dirty=true;}
    }
    if(f.mode&&a.dirty){
        lock_guard lock(s.mu);
        s.atFrame=f;
        a.key="module:kk:atlas:"+to_string(++s.atSerial);
        a.dirty=false;
    }
    PubI(h,"kk.atStep",a.drive);PubI(h,"kk.at",f.mode);PubI(h,"kk.atDrive",a.drive!=0);
    PubI(h,"kk.atPulse",pulse);PubI(h,"kk.atTravel",f.travel&&(f.mode==1||f.mode==3||f.mode==7||f.mode==9));
    PubI(h,"kk.atWorlds",f.mode==9&&f.dlc==8);PubI(h,"kk.atMain",(f.mode==1||f.mode==7)&&!f.dlc);PubI(h,"kk.atAway",(f.mode==1||f.mode==9)&&f.dlc);
    PubT(h,"kk.atImage",f.mode?a.key:"");
}
} // atlas
