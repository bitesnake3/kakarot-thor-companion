// v1.70 field edits. Reconstruct both states before changing any live data.
bool FieldReady(const Mem& m,U save){
    auto h=m.h;
    if(!h->write_memory || !(h->capabilities&EDEN_DSMOD_CAP_WRITE_MEMORY) ||
       !Mem::Heap(save)||I(h,"pc.top")!=0||!Mem::Heap(I(h,"pc.field"))||
       !Mem::Heap(I(h,"ue.pawn"))||I(h,"fight.hero")!=I(h,"ue.pawn")||
       I(h,"fight.world")!=I(h,"ue.world")||I(h,"fight.count")!=0||
       I(h,"fight.enemyVisibility")!=1||!(F(h,"fight.hp")>0))return false;
    U p=I(h,"ue.world");
    for(int offset:{0x170,0x1ed8,0x100}){
        if(!Mem::Heap(p))return false;
        p=m.P(p+offset);
    }
    return p==save;
}
string FieldEdit(Instance& s,const Mem& m,int cmd,int from=-1){
    auto& c=s.community;
    const int i=c.board,j=c.slot;
    const string stale="Board changed. Select the slot again.";
    if(!FieldReady(m,c.save)||c.widget||c.choosing||i<0||i>=7||
       int(I(m.h,"@flag:communityView"))!=i||j<=0||j>=boards[i].count)return stale;
    const auto& b=boards[i];
    int id=cmd==1?c.person:c.preview;
    if(cmd!=3&&cmd!=4&&(!Badge(id)||id<=0||id>=160))return stale;
    if(c.blocked)return "Reload without saving";
    U base=c.save+0x95620+(i+1)*0x204;
    int before[32]{},after[32]{};
    bool used[160]{};
    for(int k=0;k<7;++k){
        if(boards[k].count>31)return stale;
        for(int t=0;t<boards[k].count;++t){
            uint32_t n;
            if(!m.Read(c.save+0x95628+(k+1)*0x204+4*t,n)||n>=160||
               n!=unsigned(c.ids[k][t])||(n&&used[n]))return stale;
            used[n]=true;
            if(k==i)before[t]=after[t]=int(n);
        }
    }
    if(before[0]!=b.leader||before[j]!=c.person)return stale;
    if(cmd==4){
        if(c.panel!=2||c.bank<0||c.bank>1||!std::equal(before,before+b.count,c.baseline.grid))return stale;
        std::copy_n(c.layouts[i][c.bank].grid,b.count,after);
    }else if(cmd==3){
        if(!c.undo||c.undoBoard!=i||!std::equal(before,before+b.count,c.expected))return stale;
        std::copy_n(c.previous,b.count,after);
    }else if(cmd==1){
        if(!before[j]||id!=before[j])return stale;
        after[j]=0;
    }else if(cmd==2&&from>0){
        if(from>=b.count||from==j||before[from]!=id)return stale;
        std::swap(after[j],after[from]);
    }else if(cmd==2&&!used[id]&&std::find(c.pool.begin(),c.pool.end(),id)!=c.pool.end())after[j]=id;
    else return stale;
    bool wasHere[160]{},isHere[160]{};
    for(int t=0;t<b.count;++t)wasHere[before[t]]=true;
    for(int t=0;t<b.count;++t)if(int who=after[t]){
        if(isHere[who]||(used[who]&&!wasHere[who])||!Badge(who))return stale;
        isHere[who]=true;
    }
    if(after[0]!=before[0])return stale;
    auto linked=[&](const Link& link,const int* slots){
        unsigned mask=0;
        for(int n:link.ids)if(n){
            int t=0;while(t<b.count&&slots[t]!=n)++t;
            if(t==b.count)return false;
            mask|=1u<<t;
        }
        unsigned found=mask&-mask;
        for(int k=0;k<6;++k)for(int t=0;t<b.count;++t)
            if(found&(1u<<t))found|=unsigned(b.slots[t].links)&mask;
        return found==mask;
    };
    struct Change{U addr,old,value;size_t size=4;};
    std::vector<Change> changes;
    auto plan=[&](U addr,uint32_t old,uint32_t value){
        uint32_t read;
        if(!m.Read(addr,read)||read!=old)return false;
        if(old!=value)changes.push_back({addr,old,value});
        return true;
    };
    int oldScore=0,newScore=0;
    for(int who=1;who<160;++who){
        if(!wasHere[who]&&!isHere[who])continue;
        U e=Data(m,c.save,who);
        if(!Mem::Heap(e)||m.D(e+4)!=2||m.D(e+0x218)!=unsigned(who==b.leader))return stale;
        float points;
        if(!m.Read(e+0x420+i*4,points)||!(points>=0&&points<=99900))return stale;
        int was=0,now=0,index=0;
        for(const auto& link:links)for(int n:link.ids)if(n==who){
            bool a=linked(link,before),z=linked(link,after);
            if(index>=128||!plan(e+0x21c+4*index,a,z))return stale;
            ++index;
            if(a)was+=link.value;
            if(z)now+=link.value;
            break;
        }
        if(!plan(e+0x18,was,now)||!plan(e+0x81c,wasHere[who]?i+1:0,isHere[who]?i+1:0))return stale;
        if(wasHere[who])oldScore+=int(points/100)+was;
        if(isHere[who])newScore+=int(points/100)+now;
    }
    U mgr=s.game.manager.ptr;
    if(!s.game.Alive(m,s.game.manager)||m.P(mgr+16)!=s.game.k_manager||
       !Mem::Heap(m.P(mgr+32))||m.P(mgr+32)!=m.P(I(m.h,"ue.world")+0x128)||
       m.P(mgr+0x178)==0||m.D(mgr+0x180)>160)return "Waiting for the live board";
    U board=m.P(mgr+0x188+i*8), roster=m.P(mgr+0x178);
    if(!Mem::Heap(board)||!Mem::Heap(roster)||m.P(board+32)!=mgr||
       m.ObjName(m.P(board+16))!="ATCommunityBoard"||
       m.D(board+0x110)!=unsigned(b.count))return stale;
    U cells=m.P(board+0x108);
    if(!Mem::Heap(cells))return stale;
    U names[160]{};
    for(unsigned n=0;n<m.D(mgr+0x180);++n){
        U obj=m.P(roster+8*n);
        if(!Mem::Heap(obj)||m.P(obj+32)!=mgr)continue;
        unsigned key=m.D(obj+0xa0)&65535;
        if(key>0&&key<160&&m.P(obj+0x98)==c.save+0x54618)names[key]=m.P(obj+0x38);
    }

    for(int t=0;t<b.count;++t)
        if((before[t]&&!names[before[t]])||m.P(cells+8*t)!=names[before[t]])return stale;
    auto rank=[&](int score){
        int r=1;
        while(r<10&&score>=b.threshold[r-1])++r;
        return r;
    };
    int prior=rank(oldScore),next=rank(newScore);
    if(prior!=next){
        // v1.70 uses a cached skill row on four boards and a rank alone on three.
        // Resolve the actual names on both sides, never assume absolute FName ids.
        static constexpr const char* classes[]={"ZFighters","Cooking","Training","Develop","Gods","Adult","Adventure"};
        static constexpr const char* rows[]={"ZFighter","","Training","","Gods","","Adventure"};
        U skill=m.P(mgr+0x1c0+8*i);
        const string guard="Rank change  /  Use the game board";
        if(!Mem::Heap(skill)||m.P(skill+32)!=mgr||m.P(skill+0x28)!=board||
           m.ObjName(m.P(skill+16))!=string("ATCommunitySkill")+classes[i]||
           m.P(skill+0x30)!=mgr||m.D(skill+0x38)!=1||m.D(skill+0x40)!=1||
           m.D(skill+0x48)!=0||!plan(skill+0x3c,prior,next))return guard;
        uint32_t key=m.D(skill+0x44);
        if(*rows[i]){
            auto row=[&](int r){return string("CommSkill")+rows[i]+"Rank"+(r<10?"0":"")+to_string(r);};
            int step=int(row(prior).size()+3)/2;
            uint32_t candidate=key+step*(next-prior);
            if(!key||(key>>16)!=(candidate>>16)||m.Name(key)!=row(prior)||m.Name(candidate)!=row(next)||
               !plan(skill+0x44,key,candidate))return guard;
        }else if(key)return guard;
    }
    if(!plan(board+0x11c,prior,next)||!plan(board+0x118,oldScore,newScore)||
       !plan(base+4,oldScore,newScore))return stale;
    for(int t=1;t<b.count;++t)if(before[t]!=after[t]){
        if(after[t]&&!names[after[t]])return stale;
        changes.push_back({cells+8*t,names[before[t]],names[after[t]],8});
        if(!plan(base+8+4*t,before[t],after[t]))return stale;
    }
    if(!FieldReady(m,c.save)||m.P(board+0x108)!=cells)return stale;
    auto h=m.h;
    size_t done=0;
    for(auto& ch:changes){
        U current=0;
        if(!h->read_memory(h->userdata,ch.addr,&current,ch.size)||current!=ch.old||
           !h->write_memory(h->userdata,ch.addr,&ch.value,ch.size))break;
        ++done;
    }
    bool ok=done==changes.size()&&FieldReady(m,c.save)&&m.P(board+0x108)==cells;
    for(auto& ch:changes){
        U current=0;
        if(!h->read_memory(h->userdata,ch.addr,&current,ch.size)||current!=ch.value)ok=false;
    }
    if(!ok){
        while(done){
            auto& ch=changes[--done];
            U current=0;
            if(h->read_memory(h->userdata,ch.addr,&current,ch.size)&&current==ch.value)h->write_memory(h->userdata,ch.addr,&ch.old,ch.size);
        }
        for(auto& ch:changes){
            U current=0;
            if(!h->read_memory(h->userdata,ch.addr,&current,ch.size)||current!=ch.old){c.blocked=true;return "Reload without saving";}
        }
        return "Change cancelled";
    }
    c.lastEdit=std::chrono::steady_clock::now();c.undo=cmd==3?0:1;c.undoBoard=i;c.undoSlot=j;
    std::copy_n(before,b.count,c.previous);std::copy_n(after,b.count,c.expected);
    c.rankUp=cmd!=3&&next>prior?next:0;c.glow=cmd==2||c.rankUp?120:0;c.preview=0;c.person=after[j];c.link=0;
    string verb=cmd==4?"Restored":cmd==3?"Undone":cmd==1?"Removed":from>0?(before[j]?"Swapped":"Moved"):before[j]?"Replaced":"Placed";
    return verb+"   /   Rank "+to_string(next)+"   Lv. "+to_string(newScore);
}
