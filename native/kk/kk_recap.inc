// Capture only observed changes in the same encounter, save and character.
void Recap(Instance& s,const game::Mem& m,game::U save,int actor){
    using namespace progress;
    auto h=m.h;auto& r=s.recap;
    auto p=h->get_text?h->get_text(h->userdata,"__page"):nullptr;
    string page=p?p:"";
    auto now=std::chrono::steady_clock::now();
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-r.since).count();
    bool fighting=page=="fight"||I(h,"fight.count")>0;
    int nav=0;
    auto world=U(I(h,"ue.world"));
    const int purse=Purse(s.story.story);
    auto inventory=[&](std::vector<unsigned>& bag){
        constexpr int offsets[]={0,0xc00,0x1800,0x3000,0x4800};
        unsigned data[5][768]{};
        for(int i=0;i<5;++i)if(!m.Read(BagAt(save,purse)+offsets[i],data[i]))return false;
        for(auto& item:bagItems){
            unsigned n=data[item.group][item.slot*3];if(n>999)return false;
            bag.push_back(n);
        }
        return true;
    };
    if(!world||world!=r.world||save!=r.save||actor!=r.actor||F(h,"fight.hp")<=0){
        r={};r.world=world;r.save=save;r.actor=actor;
        if(page=="victory")nav=1;
    }
    if(actor>=0&&actor<12&&Mem::Heap(save)&&world&&F(h,"fight.hp")>0){
        U addr=save+0x100+actor*0x300+0x2c8;
        if(fighting){
            if(!r.active){
                r.active=true;r.pending=false;r.show=false;r.dismiss=false;
                r.valid=m.Read(addr,r.exp)&&m.Read(ZeniAt(save,purse),r.cash);
                r.bag.clear();if(!inventory(r.bag))r.bag.clear();
                r.engaged=false;
            }
            if(I(h,"fight.count")>0&&I(h,"fight.count")<=256)r.engaged=true;
        }else if(r.active){
            r.active=false;r.pending=true;r.since=now;
        }else if(r.pending){
            if(page!="live"){r.pending=false;}
            else if(ms>2500){r.pending=false;nav=r.tab;}
            else if(ms>=350&&FieldReady(m,save)){
                U exp=0;unsigned cash=0;
                if(r.valid&&r.engaged&&m.Read(addr,exp)&&m.Read(ZeniAt(save,purse),cash)&&exp>=r.exp&&cash>=r.cash&&
                   exp<=9999999999ull&&cash<=999999999&&(exp>r.exp||cash>r.cash)){
                    std::vector<unsigned> bag;int items=0;
                    if(!r.bag.empty()&&inventory(bag)&&bag.size()==r.bag.size())
                        for(size_t i=0;i<bag.size();++i)if(bag[i]>r.bag[i])items+=bag[i]-r.bag[i];
                    r.reward=string(exp>r.exp?"EXP   +"+Grouped(exp-r.exp)+"      ":"")+
                        (cash>r.cash?"Zeni   +"+Grouped(cash-r.cash)+"      ":"")+(items?"Items   +"+to_string(items):"");
                    while(!r.reward.empty()&&r.reward.back()==' ')r.reward.pop_back();
                    r.show=true;r.opened=false;r.pending=false;r.since=now;nav=7;
                }else if(ms>=850){r.pending=false;nav=r.tab;}
            }
        }else if(r.show){
            // The page opens a tick or more after kk.nav asks for it. Until then keep asking.
            r.opened|=page=="victory";
            if(!r.opened&&ms<600&&!I(h,"pc.top"))nav=7;
            else if(r.dismiss||ms>3300||I(h,"pc.top")||page!="victory"){
                r.show=false;if(page=="victory")nav=r.tab;
            }
        }else{
            const string tabs[]={"live","items","team","character","story","community"};
            for(int i=0;i<6;++i)if(page==tabs[i])r.tab=i+1;
            if(page=="tree"||page=="know"||page=="roster")r.tab=4;
            if(page=="kits"||page=="lineup")r.tab=3;
            if(page=="victory")nav=r.tab;
        }
    }
    // Pinned or tracked from Story: show it on the map right away.
    if(s.journal.go>0){
        if(page!="story"||nav||I(h,"pc.top"))s.journal.go=0;
        else{--s.journal.go;nav=1;}
    }
    PubI(h,"kk.nav",nav);
    if(r.show){
        PubT(h,"kk.rewards",Text(1110,112,48,'c',"FFF4D6","-",r.reward));
        PubI(h,"kk.remaining",nav==7?3300:std::max(0,3300-int(ms)));
    }
}
