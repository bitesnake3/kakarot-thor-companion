// Persist two node indices per flag. Never persist process-local FNames.
void Kits(Instance& s,const game::Mem& m,game::U save,int actor){
    using namespace progress;
    auto h=m.h;
    int cmd=std::exchange(s.kitRequest,0);
    auto page=h->get_text?h->get_text(h->userdata,"__page"):nullptr;
    if(!page||std::strcmp(page,"kits")){PubI(h,"kk.kitReady",0);s.kitTicks=s.kitView=0;return;}
    static_assert(std::size(attacks)<128&&std::size(transformations)<32&&std::size(nodes)<2048);
    U base=save+0x100+actor*0x300;
    using Set=std::array<U,16>;
    Set live{};
    auto read=[&](Set& v){return h->read_memory(h->userdata,base,v.data(),32)&&h->read_memory(h->userdata,base+0x150,v.data()+4,32)&&h->read_memory(h->userdata,base+0x110,v.data()+8,64);};
    bool ready=actor>=0&&actor<12&&FieldReady(m,save)&&m.ObjName(m.P(save+16))=="ATSaveGame"&&
        m.D(base+0x2c0)>0&&m.D(base+0x2c0)<=999&&read(live);
    int limit=ready?std::clamp(int(m.D(base+0x2c0)/10)+1,3,8):0;
    int words[6]={0,(actor+1)*1048576,4194304,4194304,4194304,4194304};
    auto kind=[](int i){return i>=8?2:i/4;};
    auto nameAt=[](int g,int i)->string{
        if(!i)return "";
        if(g==2&&i>=1200&&i<1400){
            int num=i%100;
            return string(i<1300?"P_Z":"P_P")+(num<10?"0":"")+to_string(num)+"_SKL001";
        }
        if(g==2)return i<=int(std::size(nodes))&&string(nodes[i-1].skill).rfind("P_",0)==0?nodes[i-1].skill:"";
        if(i>int(g?std::size(transformations):std::size(attacks)))return "";
        return g?transformations[i-1]:attacks[i-1];
    };
    auto encode=[&](int g,const string& id){
        if(g==2){for(size_t i=0;i<std::size(nodes);++i)if(nodes[i].actor==actor&&id==nodes[i].skill)return int(i+1);}
        else for(int i=1;!nameAt(g,i).empty();++i)if(id==nameAt(g,i))return i;
        if(g==2&&id.size()==12){
            int num=std::atoi(id.c_str()+3);
            int extra=(id[2]=='Z'?1200:1300)+num;
            if(num>=0&&num<100&&nameAt(g,extra)==id)return extra;
        }
        return 0;
    };
    std::map<string,U> valid[3];
    std::map<U,string> names;
    auto name=[&](U key){if(!key)return string();if(!names.count(key))names[key]=Name(m,key);return names[key];};
    for(int j=0;ready&&j<16;++j)if(live[j]){
        int g=kind(j);string id=name(live[j]);int ix=encode(g,id);
        if(!ix||j>=8+limit){ready=false;break;}
        valid[g][id]=live[j];
        if(g==2)words[2+(j-8)/2]|=ix<<(11*(j%2));
        else words[g]|=ix<<((j%4)*(g?5:7));
    }
    const string parts[]={"Moves","Forms","P0","P1","P2","P3"};
    PubI(h,"kk.kitReady",ready);
    for(int j=0;j<6;++j)PubI(h,"kk.kit"+parts[j],words[j]);
    auto notify=[&](string msg){s.kitStatus=msg;s.kitTicks=150;};
    if(cmd==4||!ready||s.kitBase!=base){s.kitView=0;s.kitBase=base;}
    if(cmd==1||cmd==2){s.kitView=cmd;s.kitOffset=0;s.kitBefore=live;s.kitTicks=0;}
    if(s.kitView&&live!=s.kitBefore){s.kitView=0;notify("Current setup changed. Preview again.");}
    if(s.kitView&&ready&&(cmd||s.ticks%15==0)){
        auto learned=Names(m,base+0x100);
        for(auto& n:nodes)if(n.actor==actor&&std::find(learned.begin(),learned.end(),n.id)!=learned.end()){
            int g=string(n.skill).rfind("P_",0)==0?2:FormNode(n);
            valid[g].emplace(n.skill,0);
        }
        // Extra Know-How rows may be supplied by the update, absent from
        // the static layout. Match their actual acquired node and table key.
        auto tree=s.game.treeTable;
        if(s.game.Alive(m,tree)){
            struct Row{U id,ptr,hash;};
            unsigned n=m.D(tree.ptr+56);
            U data=m.P(tree.ptr+48);
            if(n&&n<=4096&&Mem::Heap(data)){
                std::vector<Row> rows(n);
                if(h->read_memory(h->userdata,data,rows.data(),n*sizeof(Row))){
                    for(auto& row:rows)if(row.id&&Mem::Heap(row.ptr)){
                        U pair=m.P(row.ptr+0x1c);
                        if(s.passives.count(pair)&&std::find(learned.begin(),learned.end(),name(row.id))!=learned.end())
                            valid[2][name(pair)]=pair;
                    }
                }
            }
        }
        for(int g=0;g<3;++g)for(auto& it:g==2?s.passives:s.costs){
            auto found=valid[g].find(name(it.first));if(found!=valid[g].end())found->second=it.first;
        }
    }
    auto label=[&](string id,int w,int height,const char* color){
        string special=id.empty()?"Empty":id=="C001A_S_SKL018"?"Potara":id=="C001A_S_SKL019"?"Transcendent Kamehameha":
          id=="C002A_S_SKL002_LB"?"Ultimate Rapid-Fire Ki Wave":id=="C028A_S_SKL006_LB"?"Limit Breaker Masenko":"";
        if(id=="C003A_S_SKL013")id="C001A_S_SKL014";
        if(id=="C003A_S_SKL014")id="C001A_S_SKL015";
        if(id=="C036A_S_SKL003")id="C028A_S_SKL002";
        string title="MSG_"+id;
        if(id.rfind("P_",0)==0){
            if(s.passiveTitles.count(id))title=s.passiveTitles.at(id);
            else for(auto& n:nodes)if(id==n.skill&&*n.title){title=n.title;break;}
        }
        return special.empty()?Msg(w,height,29,'c',color,"-",title):Text(w,height,29,'c',color,"-",special);
    };
    for(int bank=1;bank<=2;++bank){
        string k=bank==1?"kitA":"kitB";
        int w[6];for(int j=0;j<6;++j)w[j]=int(I(h,("@flag:"+k+parts[j]).c_str()));
        if(w[1]<=0){PubI(h,"kk."+k,0);continue;}
        bool legacy=!w[2]&&!w[3]&&!w[4]&&!w[5];
        bool same=(w[1]>>20)==actor+1,ok=ready&&same;
        int num=0;
        for(int j=2;j<6;++j){
            if(!legacy&&w[j]>>22!=1)ok=false;
            num+=!!(w[j]&2047)+!!((w[j]>>11)&2047);
        }
        bool equipped=ready&&std::equal(w,w+(legacy?2:6),words);
        PubI(h,"kk."+k,!same?2:equipped?3:1);
        PubT(h,"kk."+k+"Info",Text(530,45,26,'c',"A5F564","-",legacy?"Know-How unchanged":"Know-How  "+to_string(num)));
        bool review=bank==s.kitView;
        if(review&&!cmd&&s.ticks%15)continue;
        Set after{};std::vector<int> diff;std::map<unsigned,bool> groups;
        for(int j=0;j<(review?16:8);++j){
            int g=kind(j);
            int ix=g==2?(w[2+(j-8)/2]>>(11*(j%2)))&2047:(w[g]>>((j%4)*(g?5:7)))&(g?31:127);
            auto id=nameAt(g,ix);
            if(j<8){
                constexpr int order[]={2,0,1,3};
                PubT(h,"kk."+k+to_string(4*g+order[j%4]),label(id,518,50,!ix?"A98B7D":g?"FFDA57":"FFF2D8"));
            }
            if(!review)continue;
            if(legacy&&g==2){after[j]=live[j];continue;}
            if(ix){
                after[j]=valid[g][id];
                if(!after[j]||j>=8+limit||std::find(after.begin()+4*g,after.begin()+j,after[j])!=after.begin()+j)ok=false;
                if(g==2){
                    auto it=s.passives.find(after[j]);unsigned group=0;
                    if(it==s.passives.end()||!m.Read(it->second+0x60,group)||(group&&groups[group]))ok=false;
                    if(group)groups[group]=true;
                    if(id.rfind("P_Z20",0)==0){if(groups[~0u])ok=false;groups[~0u]=true;}
                }
            }
            if(after[j]!=live[j])diff.push_back(j);
        }
        if(!review)continue;
        if(cmd==bank)s.kitAfter=after;
        if(s.kitAfter!=after||diff.empty())ok=false;
        int pages=std::max(1,int(diff.size()+3)/4);
        s.kitOffset=(s.kitOffset+pages+(cmd==5?-1:cmd==6?1:0))%pages;
        auto& t=s.progressText;auto& v=s.progressInts;
        v["kk.applyKit"]=ok;v["kk.kitMore"]=pages>1;
        t["kk.kitTitle"]=Text(1030,70,34,'c',ok?"FFDA57":"FFAD79","-",string("Set ")+(bank==1?"A":"B")+(ok?"    /    "+to_string(diff.size())+(diff.size()==1?" change":" changes")+(pages>1?"    /    "+to_string(s.kitOffset+1)+" of "+to_string(pages):""):"    /    Unavailable skills"));
        for(int r=0;r<4;++r){
            int i=s.kitOffset*4+r;string key="kk.diff"+to_string(r);
            v[key]=i<int(diff.size());if(i>=int(diff.size()))continue;
            int j=diff[i];constexpr int order[]={3,1,2,4};
            t[key+"Slot"]=Text(253,75,26,'c',"FFDA57","-",string(j>=8?"Know-How ":j>=4?"Form ":"Attack ")+to_string(j>=8?j-7:order[j%4]));
            t[key+"From"]=label(name(live[j]),390,75,"FFF2D8");
            t[key+"To"]=label(name(after[j]),390,75,"A5F564");
        }
        if(cmd!=3)continue;
        Set check{};
        s.kitView=0;
        if(!ok||!FieldReady(m,save)||!read(check)||check!=live){notify("Set unavailable. No changes applied.");continue;}
        auto write=[&](int g,const Set& v){return h->write_memory(h->userdata,base+(g==2?0x110:g?0x150:0),v.data()+4*g,g==2?64:32);};
        if(write(0,after)&&write(1,after)&&(legacy||write(2,after))&&read(check)&&check==after&&FieldReady(m,save)){notify("Loadout equipped");continue;}
        if(read(check)&&FieldReady(m,save))for(int g=0;g<(legacy?2:3);++g)if(std::equal(check.begin()+4*g,check.begin()+(g==2?16:4*g+4),after.begin()+4*g))write(g,live);
        notify(read(check)&&check==live?"No changes applied":"Reload without saving");
    }
    PubI(h,"kk.kitView",s.kitView);
    if(s.kitTicks>0)--s.kitTicks;
    PubT(h,"kk.kitNotice",Text(1084,43,25,'c',"FFDA57","-",s.kitTicks?s.kitStatus:s.kitView?"":"White names are Super Attacks, gold names are Transformations"));
}
