// Field recovery, v1.70. The active status points to its backing character
// record. Only proceed if the character, exact HP and field gauge agree.
bool RecoveryState(const Mem& m,U save,int actor,Recovery::Snapshot& q){
    if(actor<0||actor>=12||!FieldReady(m,save)||m.ObjName(m.P(save+16))!="ATSaveGame")return false;
    q.world=I(m.h,"ue.world");q.pawn=I(m.h,"ue.pawn");q.save=save;
    U component=m.P(q.pawn+0x7e8),base=save+0x100+actor*0x300;
    if(!Mem::Heap(component)||m.P(component+0xb8)!=q.pawn||m.P(component+0xc0)!=q.world||
       m.ObjName(m.P(component+16))!="ATMainPlayerAttributeComponent")return false;
    q.status=m.P(component+0xc8);
    double cap;
    if(!Mem::Heap(q.status)||m.ObjName(m.P(q.status+16))!="ATPlayerStatusInstance"||
       m.P(q.status+0x388)!=base||!m.Read(q.status+0x28,cap)||!(cap>=1&&cap<=1000000000))return false;
    q.maximum=unsigned(cap);q.life=base+0x2d0;
    U gauge=q.world;
    for(int off:{368,56,0,48,704,1176,968,1232}){
        gauge=m.P(gauge+off);if(!Mem::Heap(gauge))return false;
    }
    q.display=gauge+0x414;
    float hp,maxHp;
    if(m.ObjName(m.P(gauge+16))!="Battle_Gauge_Hp_P_C"||!m.Read(q.life,q.hp)||!q.hp||q.hp>q.maximum||
       !m.Read(q.display,hp)||!m.Read(q.display+4,maxHp)||hp!=float(q.hp)||maxHp!=float(cap))return false;
    const U board=save+0x95620+7*0x204;
    unsigned leader,level;
    if(!m.Read(board+8,leader)||!m.Read(board+4,level)||level>10000)return false;
    // CommunitySkillAdventure ranks 1,4,7,10. Closed boards have no bonus.
    if(leader==unsigned(boards[6].leader))
        q.bonus=level>=300?100:level>=127?20:level>=37?15:10;
    else if(leader||level)return false;
    for(int i=0;i<6;++i)
        if(!m.Read(save+0x1bcec+i*12,q.counts[i])||q.counts[i]>999)return false;
    return true;
}
unsigned RestoreAmount(const Recovery::Snapshot& q,int i){
    constexpr unsigned amounts[]={10000,50000,200000,10,20,30};
    const U base=i<3?amounts[i]*100ULL:U(q.maximum)*amounts[i];
    return std::min(q.maximum-q.hp,unsigned(base*(100+q.bonus)/10000));
}
bool ApplyRecovery(Instance& s,const Mem& m,int actor,int i,const Recovery::Snapshot& q){
    Recovery::Snapshot now;
    if(!RecoveryState(m,q.save,actor,now)||!(now==q)||!q.counts[i])return false;
    unsigned next=q.hp+RestoreAmount(q,i);
    if(next<=q.hp)return false;
    auto h=m.h;
    auto bits=[](float value){unsigned x;std::memcpy(&x,&value,4);return x;};
    struct Word { U addr;unsigned oldValue,newValue; };
    Word words[]={{q.save+0x1bcec+12*i,q.counts[i],q.counts[i]-1},
                  {q.life,q.hp,next},{q.display,bits(float(q.hp)),bits(float(next))}};
    auto same=[&](){return FieldReady(m,q.save)&&U(I(h,"ue.pawn"))==q.pawn&&m.P(q.status+0x388)==q.life-0x2d0;};
    auto check=[&](U addr,unsigned expected){unsigned v;return m.Read(addr,v)&&v==expected;};
    auto put=[&](U addr,unsigned v){return h->write_memory(h->userdata,addr,&v,4)&&check(addr,v);};
    int attempted=0;
    for(auto& w:words){
        if(!same()||!check(w.addr,w.oldValue))break;
        ++attempted;
        if(!put(w.addr,w.newValue))break;
    }
    if(attempted==3&&same()&&std::all_of(words,words+3,[&](auto w){return check(w.addr,w.newValue);}))return true;
    while(attempted){
        auto& w=words[--attempted];
        if(same()&&check(w.addr,w.newValue))put(w.addr,w.oldValue);
        if(!check(w.addr,w.oldValue))s.recovery.blocked=true;
    }
    return false;
}
string HpNumber(unsigned amount){
    auto text=to_string(amount);
    for(int k=int(text.size())-3;k>0;k-=3)text.insert(k,",");
    return text;
}
struct BagItem { int group,slot,id,icon; };
static constexpr BagItem bagItems[]={
#include "kk_bag_rows.inc"
};
string BagArt(int cell,int size){
    return "module:kk:x:AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@"+to_string(cell%6*136)+","+
        to_string(cell/6*136)+",136,136:="+to_string(size)+","+to_string(size);
}
void Inventory(Instance& s,const Mem& m,U save){
    auto h=m.h;
    auto page=h->get_text?h->get_text(h->userdata,"__page"):nullptr;
    if(!page||std::strcmp(page,"items")){s.bagGroup=-1;s.bagPick=0;return;}
    int group=std::clamp(int(I(h,"@flag:bagTab")),0,5);
    if(group!=s.bagGroup){s.bagGroup=group;if(group!=5)s.bagPick=0;s.bagDirty=true;}
    if(s.bagDirty||s.ticks%15==0||s.recovery.command){
        s.bagDirty=false;
        s.bagText.clear();s.bagNumbers.clear();
        unsigned data[768]{};
        static constexpr int offsets[]={0,0xc00,0x1800,0x3000,0x4800};
        int count=0;
        const BagItem* chosen=nullptr;
        if(group>=0&&group<5&&Mem::Heap(save)&&m.Read(save+0x1bce0+offsets[group],data)){
            for(auto& item:bagItems)if(item.group==group&&data[item.slot*3]>0&&data[item.slot*3]<=999){
                if(!chosen||s.bagPick==item.id)chosen=&item;
                string n=to_string(count++);
                s.bagNumbers["bag.id"+n]=item.id;
                s.bagText["bag.num"+n]=Text(92,91,28,'r',"FFF2CD","-","x"+to_string(data[item.slot*3]));
                s.bagText["bag.art"+n]=BagArt(item.icon,90);
                s.bagText["bag.row"+n]=Msg(337,91,32,'l',"FFF4D6","-","Item_"+to_string(item.id)+"_Name");
            }
        }
        s.bagNumbers["bag.count"]=count;
        s.bagNumbers["bag.heal"]=chosen&&!group&&chosen->slot<=6?chosen->slot:0;
        if(chosen){
            s.bagPick=chosen->id;
            string row="Item_"+to_string(chosen->id);
            s.bagText["bag.name"]=Msg(523,76,46,'c',"FFDA57","-",row+"_Name");
            s.bagText["bag.large"]=BagArt(chosen->icon,162);
            s.bagText["bag.desc"]="module:kk:desc:"+row;
            if(group==0&&(chosen->slot<=6||chosen->slot==10)){
                constexpr const char* amounts[]={"10,000 HP","50,000 HP","200,000 HP","10% of max HP","20% of max HP","30% of max HP"};
                string amount=chosen->slot==10?"all HP":amounts[chosen->slot-1];
                s.bagText["bag.desc"]=Text(510,148,32,'c',"FFF4D6","-","Restores "+amount);
            }
            for(int i=0;i<count;++i){
                string n=to_string(i);
                s.bagNumbers["bag.on"+n]=s.bagNumbers["bag.id"+n]==chosen->id;
            }
        }
    }
    for(auto& e:s.bagNumbers)PubI(h,e.first,e.second);
    for(auto& e:s.bagText)PubT(h,e.first,e.second);
}
void RecoveryAction(Instance& s,const Mem& m,U save,int actor){
    auto h=m.h;auto& r=s.recovery;
    int cmd=std::exchange(r.command,0);
    auto page=h->get_text?h->get_text(h->userdata,"__page"):nullptr;
    bool here=page&&!std::strcmp(page,"items");
    if(!here){r.selected=r.notice=0;r.quote={};return;}
    Recovery::Snapshot fresh;
    bool live=!r.blocked&&!I(h,"@flag:cmd.open")&&RecoveryState(m,save,actor,fresh);
    int pick=live?s.bagNumbers["bag.heal"]:0;
    if(pick<1||pick>6||!fresh.counts[pick-1])pick=0;
    if(!live||pick!=r.selected)r.notice=0;
    if(pick&&cmd==pick&&r.selected==pick&&!r.notice&&fresh==r.quote&&RestoreAmount(fresh,pick-1)){
        int i=pick-1;
        unsigned amount=RestoreAmount(fresh,i);
        if(ApplyRecovery(s,m,actor,i,fresh)){
            r.notice=52;
            r.feedback=Text(660,60,33,'c',"B5F46B","-","Recovered "+HpNumber(amount)+" HP");
            live=RecoveryState(m,save,actor,fresh);
        }else live=false;
    }
    r.selected=live?pick:0;
    r.quote=live?fresh:Recovery::Snapshot{};
    if(r.notice>0){--r.notice;PubT(h,"kk.healed",r.feedback);}
    PubI(h,"kk.recover",live&&fresh.hp<fresh.maximum);
    PubI(h,"kk.fullHp",live&&fresh.hp==fresh.maximum);
    PubI(h,"kk.healPick",0);
    PubI(h,"kk.healNotice",r.notice);
    PubI(h,"kk.healError",r.blocked);
    PubI(h,"kk.healthLive",live);
    if(live){
        PubT(h,"kk.healthLine",Text(560,56,31,'l',"FFF2CD","-","HP  "+HpNumber(fresh.hp)+" / "+HpNumber(fresh.maximum)));
        PubT(h,"kk.healBoost",Text(540,50,27,'c',"FFDA57","-",fresh.bonus?
            "Adventure bonus   +"+to_string(fresh.bonus)+"%":"Instant recovery"));
    }
    if(r.selected){
        const unsigned amount=RestoreAmount(fresh,r.selected-1);
        PubT(h,"kk.healPreview",Text(380,49,29,'l',"B5F46B","-","+"+HpNumber(amount)+" HP"));
        PubT(h,"kk.healAfter",Text(550,50,29,'l',"FFF2CD","-","After use   "+HpNumber(fresh.hp+amount)+" HP"));
    }
}
