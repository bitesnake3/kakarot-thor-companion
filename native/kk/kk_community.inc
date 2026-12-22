struct Link { const char* name; int number,value,ids[6]; };
#include "kk_links.inc"
const Emblem* Badge(int id){
    for(const auto& e:emblems)if(e.serial==id)return &e;
    return nullptr;
}
int Wrap(int n,int size){return size?((n%size)+size)%size:0;}
U Data(const Mem& m,U save,int id){
    if(!save||id<1||id>141)return 0;
    if(id<128)return save+0x54620+id*0x820;
    U arr=save+0x54618+0x71208;
    if(m.D(arr+8)<=unsigned(id-128)||m.D(arr+8)>128||!Mem::Heap(m.P(arr)))return 0;
    return m.P(arr)+(id-128)*0x820;
}
// Use the transient board while the game is editing. Its SaveGame copy lags the menu.
U BoardWidget(Instance& s,const Mem& m){
    auto& g=s.game;
    U top=U(I(m.h,"pc.top"));
    if(!Mem::Heap(top)||I(m.h,"pc.topVis")!=1||!g.Alive(m,g.community))return 0;
    U w=g.community.ptr;
    if(m.P(w+0x618)!=top || m.P(w+16)!=g.k_community)return 0;
    U ctrl=m.P(w+0xe0),view=m.P(w+0x210);
    if(!Mem::Heap(ctrl)||!Mem::Heap(view)||!m.D(ctrl+8)||!m.D(view+8))return 0;
    return w;
}
int LinkGroup(const Board& b,const Link& l,const int* grid){
            int bits=0;
            for(int who:l.ids)if(who){
                int t=0;while(t<b.count&&grid[t]!=who)++t;
                if(t==b.count)return 0;
                bits|=1<<t;
            }
            int joined=bits&-bits;
            for(int pass=0;pass<6;++pass)for(int t=0;t<b.count;++t)if(joined&(1<<t))joined|=bits&b.slots[t].links;
            return joined==bits?bits:0;
        }
void ReadBoards(Instance& s,const Mem& m,U save,int active){
    auto& c=s.community;
    U w=BoardWidget(s,m),mgr=w?m.P(w+0x5f8):0;
    if(c.save!=save||c.board!=active){
        c.clear();c.undo=0;c.save=save;c.board=active;c.step=0;
    }
    c.widget=w;
    c.serial.clear();
    if(Mem::Heap(mgr)){
        U array=m.P(mgr+0x178);
        int count=int(m.D(mgr+0x180));
        if(Mem::Heap(array)&&count>0&&count<=160){
            for(int i=0;i<count;++i){
                U obj=m.P(array+i*8);
                if(!Mem::Heap(obj))continue;
                int id=int(m.D(obj+0xa0)&65535);
                if(id>0 && id<160)c.serial[m.P(obj+0x38)]=id;
            }
        }
    }
    bool used[160]={};
    for(int i=0;i<7;++i){
        U base=save+0x95620+(i+1)*0x204;
        U gameBoard=Mem::Heap(mgr)?m.P(mgr+0x188+i*8):0;
        U slots=Mem::Heap(gameBoard)?m.P(gameBoard+0x108):0;
        bool live=Mem::Heap(slots)&&int(m.D(gameBoard+0x110))==boards[i].count && c.serial.count(m.P(slots));
        c.level[i]=save?int(m.D(live?gameBoard+0x118:base+4)):0;
        for(int j=0;j<boards[i].count;++j){
            auto key=live?m.P(slots+8*j):0;
            int id=live?(c.serial.count(key)?c.serial[key]:0):save?int(m.D(base+8+j*4)):0;
            if(id<0||id>=160)id=0;
            c.ids[i][j]=id;used[id]=true;
        }
    }
    auto page=m.h->get_text?m.h->get_text(m.h->userdata,"__page"):nullptr;
    if(active<0||!page||std::strcmp(page,"community")){c.pool.clear();return;}
    if(c.slot>=0&&c.person!=c.ids[active][c.slot]){
        c.person=c.ids[active][c.slot];c.preview=c.link=0;c.choosing=false;
    }
    c.pool.clear();
    for(const auto& e:emblems){
        int id=e.serial;
        U data=Data(m,save,id);
        if(!data || m.D(data+4)!=2)continue;
        float skill=0;
        m.Read(data+0x41c+(active+1)*4,skill);
        c.points[id]=skill>=0&&skill<=99900?int(skill/100):0;
        if(!used[id]&&!m.D(data+0x218))c.pool.push_back(id);
    }
    auto& potential=c.potential;std::fill_n(potential,160,0);
    // Score the net board change. Charge every lost member bonus, then add
    // only bonuses whose entire group connects through this particular socket.
    auto& b=boards[active];auto grid=c.ids[active];
    int loss[32]{},gain[160][32]{},pos[160]{};
    for(int t=0;t<b.count;++t)if(grid[t])pos[grid[t]]=t+1;
    for(auto& l:links){
        int missing=0,bits=0,count=0;
        for(int n:l.ids)if(n){
            ++count;
            if(n>=160){missing=-1;break;}
            if(pos[n])bits|=1<<(pos[n]-1);
            else if(missing){missing=-1;break;}
            else missing=n;
        }
        if(missing<0)continue;
        if(!missing){
            if(LinkGroup(b,l,grid))for(int t=1;t<b.count;++t)if(bits&(1<<t))loss[t]+=count*l.value;
        }else for(int t=1;t<b.count;++t)if(!(bits&(1<<t))&&(b.slots[t].links&bits)){
            int trial[32];std::copy_n(grid,b.count,trial);trial[t]=missing;
            if(LinkGroup(b,l,trial))gain[missing][t]+=count*l.value;
        }
    }
    for(int who:c.pool){
        potential[who]=-100000;
        for(int t=1;t<b.count;++t){
            if(c.slot>0&&c.slot<b.count&&!grid[c.slot]&&t!=c.slot)continue;
            int score=c.points[who]+gain[who][t]-loss[t]-c.points[grid[t]];
            if(score>potential[who]||(score==potential[who]&&!grid[t]&&grid[c.best[who]])){
                potential[who]=score;c.best[who]=t;
            }
        }
    }
    std::stable_sort(c.pool.begin(),c.pool.end(),[&](int a,int b){return potential[a]!=potential[b]?potential[a]>potential[b]:c.points[a]>c.points[b];});
    if(c.preview && std::find(c.pool.begin(),c.pool.end(),c.preview)==c.pool.end())c.preview=0;
}
#include "kk_field_board.inc"
#include "kk_touchspots.inc"
void CommunityPad(Instance& s,const Mem& m){
    auto h=m.h;auto& c=s.community;
    bool field=!BoardWidget(s,m)&&!c.widget&&FieldReady(m,c.save);
    PubI(h,"cm.field",field);
    auto page=h->get_text?h->get_text(h->userdata,"__page"):nullptr;
    bool here=page&&!std::strcmp(page,"community")&&c.board>=0&&c.board<7&&I(h,"@flag:communityView")==c.board;
    auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-c.lastEdit).count();
    if(c.undo&&elapsed>=5000){c.undo=0;c.dirty=true;if(!c.panel)c.note.clear();}
    if(c.glow>0){
        int next=std::max(0,120-int(elapsed*120/2000));
        if(next/10!=c.glow/10||!next)c.dirty=true;
        c.glow=next;
    }
    int cursor=here?std::max(0,int(I(h,"@flag:cm.cursor"))):0;
    if(c.drop>=0)cursor=0;
    int payload=cursor>>18,hover=-1;
    int x=((cursor>>9)&511)*4+2,y=(cursor&511)*4+2;
    if(here&&payload>0&&payload<360&&payload%200>0&&payload%200<160&&Badge(payload%200)){
        for(int t=1;t<boards[c.board].count;++t){
            auto p=touchSpots[c.board][t];
            if(std::abs(x-p[0])<37&&std::abs(y-p[1])<37)hover=t;
        }
    }
    if(hover!=c.hover||payload!=c.dragged){c.hover=hover;c.dragged=payload;c.dirty=true;}
    int op=std::exchange(c.layoutRequest,0);
    if(!here&&c.panel)c.clear();
    if(here&&op){
        int i=c.board;const auto& b=boards[i];
        if(op==1){c.clear();c.panel=1;return;}
        if(op==7){c.clear();return;}
        if(!field||!c.panel||c.ids[i][0]!=b.leader){c.clear();c.note="Return to the field";return;}
        if(op==2||op==3){
            if(c.panel!=1)return;
            for(int j=0;j<b.count;++j)if(unsigned(c.ids[i][j])!=m.D(c.save+0x95628+(i+1)*0x204+j*4)){
                c.note="Board changed";return;
            }
            std::copy_n(c.ids[i],b.count,c.layouts[i][op-2].grid);
            c.note=op==2?"Set A saved":"Set B saved";return;
        }
        if(op==4||op==5){
            if(!c.layouts[i][op-4].grid[0])return;
            std::copy_n(c.ids[i],b.count,c.baseline.grid);
            c.bank=op-4;c.panel=2;c.note.clear();return;
        }
        if(op==6&&c.panel==2){
            c.slot=1;c.person=c.ids[i][1];
            auto status=FieldEdit(s,m,4);
            c.panel=0;c.bank=-1;c.note=status;c.dirty=true;return;
        }
    }
    int request=std::exchange(c.fieldRequest,0),target=std::exchange(c.drop,-1),raw=std::exchange(c.dropId,0);
    if(!here||(!request&&target<0))return;
    c.clear();
    if(!field){c.note="Return to the field to edit";return;}
    if(request==3&&c.undo&&c.undoBoard==c.board){
        c.slot=c.undoSlot;c.person=c.ids[c.board][c.slot];c.note=FieldEdit(s,m,3);
    }else if(target>=0&&target/100==c.board){
        int j=target%100,from=-1,id=raw;
        if(raw>200){
            id-=200;
            for(int t=1;t<boards[c.board].count;++t)if(c.ids[c.board][t]==id)from=t;
            if(from<1||from==j)return;
        }
        c.slot=j==99?from:j;
        if(c.slot<=0||c.slot>=boards[c.board].count)return;
        c.person=c.ids[c.board][c.slot];c.preview=j==99?0:id;
        c.note=FieldEdit(s,m,j==99?1:2,from);c.preview=0;
    }
}
string Portrait(int id,int size){
    auto e=Badge(id);
    return e?"module:kk:badge:"+to_string(id)+":"+to_string(size):"";
}
string Detail(Instance& s,const Mem& m,int active,string key){
    auto& c=s.community;auto h=m.h;
    auto set=[&](string name,int v){s.progressInts["cm."+name]=v;};
    auto put=[&](string name,string v){s.progressText["cm."+name]=v;};
    auto title=[&](string name,string v,int w,int ht,int px,const char* col="FFF4D6"){
        put(name,Text(w,ht,px,'c',col,"-",v));
    };
    put("moving",c.dragged>200?Portrait(c.dragged-200,146):"");
    set("layouts",active>=0?c.panel:0);
    set("previewing",0);set("emptyPick",active>=0&&c.slot>0&&!c.person);
    bool open=active>=0&&c.details&&(c.person||c.preview);
    set("detail",open);set("chooser",active>=0&&!open&&!c.stats&&!c.panel);
    set("stats",active>=0&&c.stats);set("undo",c.undo>0&&!c.panel);
    set("poolSize",int(c.pool.size()));set("none",c.pool.empty()&&!open&&!c.stats&&!c.panel&&active>=0);
    bool up=active>=0&&c.rankUp>0&&c.glow>0&&!c.dragged&&!c.panel;
    set("rankUp",up);
    if(up){
        title("upTitle","Rank up!   "+to_string(c.rankUp),390,48,34,"FFE15D");
        put("upBonus",Msg(390,51,28,'c',"FFFFFF","-",boards[active].bonus[c.rankUp-1]));
    }
    if(active<0)return key+":0:0:0";
    auto& b=boards[active];
    for(int t=1;t<b.count;++t){
        int id=c.ids[active][t];
        set("carry"+to_string(t),id?200+id:0);
        put("socket"+to_string(t),Portrait(id,72));
    }
    int rank=1,lv=c.level[active];while(rank<10&&lv>=b.threshold[rank-1])++rank;
    string status="Rank "+to_string(rank)+"    Lv. "+to_string(lv)+(rank<10?"    /    "+to_string(b.threshold[rank-1]-lv)+" to next rank":"    /    MAX");
    title("notice",c.note.empty()?status:c.note,531,64,28,"FFDA57");
    // Every fighter would lower the score: say so instead of listing them as best.
    const bool better=!c.pool.empty()&&c.potential[c.pool[0]]>0;
    title("bestTitle",better||c.pool.empty()?"Best placements":"Already the best",228,49,26,better||c.pool.empty()?"FFDA57":"A5F564");
    {
        for(int k=0;k<int(c.pool.size());++k){
            string n=to_string(k);int ix=k;
            int who=ix<int(c.pool.size())?c.pool[ix]:0;
            set("has"+n,who>0);set("id"+n,who);
            auto e=Badge(who);
            put("pic"+n,Portrait(who,94));
            put("name"+n,e?Msg(211,42,28,'c',"FFF4D6","-",e->name):"");
            int score=c.potential[who];
            int projected=1;
            while(projected<10&&lv+score>=b.threshold[projected-1])++projected;
            string delta=string(score>0?"+":"")+to_string(score);
            title("value"+n,delta+(projected!=rank?" / Rank "+to_string(projected):std::abs(score)==1?" pt":" pts"),171,55,24,projected>rank?"FFDA57":score>0?"A5F564":score<0?"FFAB79":"FFDA57");
        }
    }
    if(c.panel){
        auto current=c.ids[active];
        for(int k=0;k<2;++k){
            auto grid=c.layouts[active][k].grid;
            bool stored=grid[0]==b.leader;
            bool same=stored&&std::equal(grid,grid+b.count,current);
            set("stored"+to_string(k),stored&&!same);
            title("bank"+to_string(k),string(k?"Set B":"Set A")+(same?"    /    Current":stored?"    /    Saved":"    /    Empty"),378,62,32,"FFDA57");
        }
        if(c.panel==1)return key+":0:0:0";
        auto grid=c.layouts[active][c.bank].grid;
        int changed=0,delta=0,added=0,removed=0,mask=0,lost=0,n=0;
        string issue;int unavailable=0;
        string shown="module:kk:board:"+to_string(active);
        for(int t=0;t<b.count;++t){
            int who=grid[t];
            shown+=":"+to_string(who);
            if(who!=current[t]){changed|=1<<t;++n;delta+=c.points[who]-c.points[current[t]];}
            if(who&&std::find(current,current+b.count,who)==current+b.count&&
                std::find(c.pool.begin(),c.pool.end(),who)==c.pool.end()){
                unavailable=who;
                issue=" unavailable";
                static constexpr const char* boardNames[]={"Z Warrior","Cooking","Training","Development","Gods","Adult","Adventure"};
                for(int i=0;i<7;++i)if(i!=active&&std::find(c.ids[i],c.ids[i]+boards[i].count,who)!=c.ids[i]+boards[i].count)issue=string(" on ")+boardNames[i];
            }
        }
        for(auto& l:links){
            int old=LinkGroup(b,l,current),now=LinkGroup(b,l,grid);
            if(!old&&now){mask|=now;++added;}
            if(old&&!now){lost|=old;++removed;}
            for(int id:l.ids)if(id)delta+=((now!=0)-(old!=0))*l.value;
        }
        int next=1;while(next<10&&lv+delta>=b.threshold[next-1])++next;
        if(!std::equal(current,current+b.count,c.baseline.grid)){issue="Board changed";unavailable=0;}
        if(!FieldReady(m,c.save)){issue="Return to the field";unavailable=0;}
        set("restorable",issue.empty()&&n>0);
        title("review",c.bank?"Restore Set B?":"Restore Set A?",378,62,35,"FFDA57");
        title("changes",n==1?"1 change":to_string(n)+" changes",378,60,30);
        title("links",to_string(added)+(added==1?" link gained":" links gained")+"   /   "+to_string(removed)+" lost",378,60,28,removed?"FF966F":"AEFF69");
        title("result","Rank "+to_string(rank)+(rank==next?" unchanged":" > "+to_string(next)),378,60,33,"FFDA57");
        if(unavailable&&Badge(unavailable))put("level",Msg(378,60,29,'c',"FF9979","-",string(Badge(unavailable)->name)+"|"+issue));
        else title("level",issue.empty()?"Lv. "+to_string(lv)+" > "+to_string(lv+delta):issue,378,60,30,issue.empty()?"FFFFFF":"FF9979");
        return shown+":0:"+to_string(mask)+":1:"+to_string(lost)+":0:0:"+to_string(changed);
    }
    if(!open&&!c.stats&&c.slot>0&&!c.person&&!c.dragged&&!c.pool.empty()){
        title("notice","Best here   "+string(c.potential[c.pool[0]]>0?"+":"")+to_string(c.potential[c.pool[0]])+" pts",531,64,30,"A5FF74");
        return key+":"+to_string(c.slot+1)+":0:0:0:0:1";
    }
    bool hovering=c.hover>0&&c.hover<b.count&&c.dragged>0&&c.dragged%200<160;
    if(!hovering&&c.dragged>0&&c.dragged<160&&c.best[c.dragged]>0&&c.best[c.dragged]<b.count){
        int t=c.best[c.dragged];
        title("notice","Best spot   /   Lv. "+to_string(lv+c.potential[c.dragged]),531,64,28,"FFDA57");
        // Highlight every socket that completes a link for this emblem.
        int compatible=0,trial[32];std::copy_n(c.ids[active],b.count,trial);
        for(int j=1;j<b.count;++j){
            trial[j]=c.dragged;
            for(auto& l:links)if(LinkGroup(b,l,trial)&(1<<j)){compatible|=1<<j;break;}
            trial[j]=c.ids[active][j];
        }
        return key+":"+to_string(t+1)+":0:0:0:0:1:0:"+to_string(compatible);
    }
    if(!open&&!c.glow&&!hovering)return key+":0:0:0";
    int j=hovering?c.hover:std::max(c.slot,0);
    int id=hovering?c.dragged%200:c.preview?c.preview:c.person;
    int simulated[32];std::copy_n(c.ids[active],b.count,simulated);
    int source=-1;
    if(hovering&&c.dragged>200)for(int t=1;t<b.count;++t)if(simulated[t]==id){source=t;simulated[t]=simulated[j];}
    for(int t=1;t<b.count;++t)if(hovering&&(t==source||t==j))put("socket"+to_string(t),"");
    if(hovering)simulated[j]=id;
    if(hovering){
        int lost=0,gain=0,delta=0,bonus=0;
        const Link *plus=nullptr,*minus=nullptr;int wins=0,losses=0;
        for(int t=0;t<b.count;++t){
            int old=c.ids[active][t],now=simulated[t];
            if(old!=now)delta+=c.points[now]-c.points[old];
        }
        int emblemDelta=delta;
        for(auto& l:links){
            int old=LinkGroup(b,l,c.ids[active]),now=LinkGroup(b,l,simulated);
            if(old&&!now){lost|=old;minus=&l;++losses;}
            if(!old&&now){gain|=now;plus=&l;++wins;}
            if(now&(1<<j)){bonus+=l.value;gain|=now;}
            for(int n:l.ids)if(n)delta+=((now!=0)-(old!=0))*l.value;
        }
        int next=1;while(next<10&&lv+delta>=b.threshold[next-1])++next;
        bool guard=next!=rank&&!FieldReady(m,c.save);
        string mode=source>0?(c.ids[active][j]?"Swap":"Move"):c.ids[active][j]?"Replace":"Place";
        string hint=guard?"Use game board":mode+"   "+(delta>0?"+":"")+to_string(delta)+(std::abs(delta)==1?" pt":" pts");
        title("notice",hint+"   /   Rank "+to_string(rank)+(rank==next?"":" > "+to_string(next)),531,64,28,guard||delta<0?"FFAD68":"AEFF69");
        set("previewing",!open&&!c.stats);
        auto sign=[](int v){return string(v>0?"+":"")+to_string(v);};
        title("project","Emblem "+sign(emblemDelta)+"   /   Links "+sign(delta-emblemDelta),390,48,27,delta<0?"FF9172":"AEFF69");
        auto change=minus?minus:plus;
        if(wins+losses>1)title("impact",to_string(wins)+" links gained  /  "+to_string(losses)+" lost",390,51,26,losses?"FF9172":"AEFF69");
        else if(change)put("impact",Msg(390,51,27,'c',minus?"FF9172":"AEFF69","-",string(change->name)+"|  "+(minus?"-":"+")+to_string(change->value)+" each"));
        else title("impact","No link changes",390,51,26);
        key="module:kk:board:"+to_string(active);
        for(int t=0;t<b.count;++t)key+=":"+to_string(simulated[t]);
        return key+":"+to_string(j+1)+":"+to_string(gain)+":"+to_string(guard?5:1)+":"+to_string(lost)+":"+to_string(source+1)+":1";
    }
    const auto* badge=Badge(id);
    put("face",Portrait(id,110));
    if(badge)put("title",Msg(378,56,37,'c',"FFDA57","-",badge->name));
    else title("title","Empty socket",378,56,35,"FFDA57");
    std::vector<const Link*> options;
    if(id)for(auto& l:links)for(int n:l.ids)if(n==id){options.push_back(&l);break;}
    if((hovering||c.glow>0)&&id){
        for(size_t index=0;index<options.size();++index){
            int bits=0,joined=1<<j;bool ok=true;
            for(int who:options[index]->ids)if(who){
                int t=0;while(t<boards[active].count&&simulated[t]!=who)++t;
                if(t==boards[active].count){ok=false;break;}bits|=1<<t;
            }
            if(!ok)continue;
            for(int z=0;z<6;++z)for(int t=0;t<boards[active].count;++t)
                if(joined&(1<<t))joined|=boards[active].slots[t].links&bits;
            if(joined==bits){c.link=int(index);break;}
        }
    }
    c.link=Wrap(c.link,int(options.size()));
    int mask=0,count=0,found=0;
    auto link=options.empty()?nullptr:options[c.link];
    set("many",options.size()>1);set("hasLink",link!=nullptr);
    string names;
    if(link){
        put("link",Msg(376,52,29,'c',"FFF4D6","-",link->name));
        for(int n:link->ids)if(n){
            ++count;
            for(int t=0;t<boards[active].count;++t)if(simulated[t]==n){
                mask|=1<<t;++found;break;
            }
            if(n!=id && Badge(n))names+=":"+to_string(n);
        }
    }else title("link",id?"No team bonuses":"Choose a Soul Emblem",376,52,28);
    int joined=1<<j;
    for(int k=0;k<count;++k)for(int t=0;t<boards[active].count;++t)
        if(joined&(1<<t))joined|=boards[active].slots[t].links&mask;
    bool connected=!c.preview&&link && count==found && joined==mask;
    title("bonus",link?string(connected?(c.preview?"Would link":"Active"):"Unlinked")+"   +"+to_string(link->value)+" each":"",375,48,27,connected?"A5F564":"FFCA77");
    title("number",link?to_string(c.link+1)+" / "+to_string(options.size()):"",120,62,26);
    if(!id){
        title("bonus",to_string(c.pool.size())+" available",375,48,27,"FFDA57");
        for(int t=0;t<std::min(3,int(c.pool.size()));++t)names+=":"+to_string(c.pool[t]);
    }
    put("partners",names.empty()?"":"module:kk:partners"+names);
    if(connected&&(hovering||c.glow))title("notice",string(hovering?"Team bonus":"Linked")+"   +"+to_string(link->value)+" each   /   Rank "+to_string(rank),531,64,26,"A5F564");
    int snap=c.glow>=110?3:c.glow>=100?2:c.glow>=90?1:0;
    return key+":"+to_string(j+1)+":"+to_string(mask)+":"+to_string(connected?1+(c.glow>0?std::abs((c.glow/10)%6-3):0):0)+":0:0:"+to_string(snap);
}
