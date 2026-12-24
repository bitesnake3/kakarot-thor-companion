// Message row with a skill's name. Some skills share the name of another one.
static std::string SkillRow(const std::string& id) {
#define NAME(skill,row) if(id==skill)return row;
#include "kk_names_gen.inc"
#undef NAME
    return "MSG_"+id;
}
// v1.70. Progress reads only. Field edits are isolated in kk_field_board.inc.
namespace progress {
using game::U;
using game::Mem;
using std::string;
using std::to_string;
struct Goal {const char* id;int phase;const char* item;int slot,num,icon,total;};
struct Reward {const char *id,*item;int num,more,zeni;};
#include "kk_story_gen.inc"
struct Chapter {const char *id,*title,*summary; int episode,level;};
struct Phase {const char *id,*title,*body; int phase;};
struct AwayQuest {int story,sub;const char *id,*title,*summary;int level;};
struct Emblem {int serial; const char *name,*face;};
struct Socket {int x,y,links;};
struct Board {int leader,count,bg,threshold[9];const char* bonus[10]; Socket slots[40];};
struct Node {int actor,page,cell;const char *id,*skill;int level,need,cost[6],gate; const char* title;
    int kind=-1;  // stories sold separately: 0 melee, 1 ki, 2 form, 3 support, 4 passive
};
#include "kk_progress_gen.inc"
struct Dependency {const char *parent,*child;int level;};
static constexpr Dependency successors[]={
#include "kk_next.inc"
};

#include "kk_community.inc"

string Name(const Mem& m,U pair){
    if(!pair)return {};
    auto id=m.Name(uint32_t(pair));
    if(pair>>32)id+="_"+to_string((pair>>32)-1);
    return id;
}
std::vector<string> Names(const Mem& m,U a){
    std::vector<string> out;
    U p=m.P(a);unsigned count=m.D(a+8);
    if(!Mem::Heap(p)||count>2048||count>m.D(a+12))return out;
    for(unsigned i=0;i<count;++i)out.push_back(Name(m,m.P(p+i*8)));
    return out;
}
// Save records 0-11 are the main story's fighters, 12-39 those of the stories sold separately.
bool HasTree(int actor){
    if(actor<0||actor>=40)return false;
    static const auto have=[]{std::array<bool,40> a{};for(auto& n:nodes)a[size_t(n.actor)]=true;return a;}();
    return have[size_t(actor)];
}
#include "kk_plan.inc"
#include "kk_quests_gen.inc"
// ATSaveGameProgress.GameProgress +0x1610: main story, the first three stories together, then one each.
constexpr U CurrentQuest(int story){return 0x51458+(story<=0?0:story<=3?0xc:0xc*U(story-2));}
// The quest every story ends on; the player roams freely from then on.
bool StoryOver(const string& id){
    for(auto last:{"DLC_03_04001","DLC_04_04001","DLC_05_03001","DLC_06_04001","DLC_07_03000","DLC_07_03001","DLC_08_03001"})if(id==last)return true;
    return false;
}
void ReadProgress(Instance& s,const Mem& m,U save,int actor){
    auto PubI=[&](auto*,string key,int value){s.progressInts[key]=value;};
    auto PubT=[&](auto*,string key,string value){s.progressText[key]=value;};
    auto h=m.h;
    if(!Mem::Heap(save))save=0;
    auto flag=[&](const char* key){return std::max(0,int(I(h,key)));};
    auto label=[&](string key,string text,int w,int size=34,const char* color="FFF4D6"){
        PubT(h,"kk."+key,Text(w,72,size,'l',color,"-",text));
    };
    auto message=[&](string key,string row,int w,int size=34){
        PubT(h,"kk."+key,row.empty()?"":Msg(w,72,size,'l',"FFF4D6","-",row));
    };
    // ATSaveGameProgress.GameProgress: every story sold separately has its own current quest and phase.
    const int story=s.story.story;
    U live=save+CurrentQuest(story);
    string main=save?Name(m,m.P(live)):"";
    int mode=flag("@flag:questView");
    std::vector<string> list;
    static const auto away=[]{std::array<std::map<string,Chapter>,9> a;
        for(auto& q:awayQuests)a[size_t(q.story)][q.id]={q.id,q.title,q.summary,0,q.level};
        return a;}();
    auto chapter=[&](const string& id)->const Chapter*{
        if(story>0&&story<9){auto it=away[size_t(story)].find(id);return it==away[size_t(story)].end()?nullptr:&it->second;}
        for(auto& list:away)if(list.count(id))return nullptr;
        for(auto& c:chapters)if(c.id==id)return &c;
        return nullptr;
    };
    auto side=[&](const string& id){return story?id.rfind("Sub_",0)==0:id.find("_MAIN_")==string::npos;};
    auto done=save?Names(m,save+0x50898):std::vector<string>{};
    bool clear=std::find(done.begin(),done.end(),"C04_EVT_MAIN_08004")!=done.end();
    if(story>=3)clear=StoryOver(main);
    else if(story)clear=story==2&&std::find(done.begin(),done.end(),"DLC_02_01007")!=done.end();
    const bool over=clear&&(story||main=="C04_EVT_MAIN_08004");
    if(mode==2){
        std::map<string,int> seen;
        for(auto it=done.rbegin();it!=done.rend();++it){
            auto c=chapter(*it);
            if(!c||!*c->title)continue;
            auto& index=seen[c->title];
            if(!index){list.push_back(*it);index=int(list.size());}
            else if(*c->summary&&!*chapter(list[index-1])->summary)list[index-1]=*it;
        }
    }else if(mode==1 && save){
        U a=save+0x508a8,p=m.P(a);
        unsigned count=m.D(a+8);
        if(Mem::Heap(p)&&count<=128&&count<=m.D(a+12))
            for(unsigned i=0;i<count;++i){
                string id=Name(m,m.P(p+i*0x48));
                if(id!=main && side(id) && chapter(id) && *chapter(id)->title && std::find(list.begin(),list.end(),id)==list.end())list.push_back(id);
            }
    }else if(mode==0 && chapter(main) && !over)list.push_back(main);
#ifdef KK_PROBE
    static std::map<string,int> sample;sample.clear();   // test only: "kk-quests" holds "id phase" lines that count as active
    if(mode!=2)if(std::ifstream f("kk-quests");f.good()){string q;int ph;while(f>>q>>ph)if(chapter(q)){if(!mode&&!list.empty())break;list.push_back(q);sample[q]=ph;}}
#endif
    auto& jr=s.journal;
    if(jr.pickMode!=mode){jr.pickMode=mode;jr.pick.clear();jr.choose=-1;}
    if(int n=std::exchange(jr.choose,-1);n>=0&&n<int(list.size()))jr.pick=list[size_t(n)];
    int pos=0;
    for(size_t i=0;i<list.size();++i)if(list[i]==jr.pick)pos=int(i);
    s.questText.clear();s.questNumbers.clear();
    for(size_t i=0;i<list.size()&&i<160;++i){
        auto q=chapter(list[i]);const string k=to_string(i);const bool on=int(i)==pos;
        s.questNumbers["kk.qx"+k]=int(i);s.questNumbers["kk.qo"+k]=on;
        s.questText["kk.qn"+k]=Msg(336,48,28,'l',on?"5A3A02":"FFF9EA","-",q->title);
        s.questText["kk.ql"+k]=Text(336,32,22,'l',on?"8A5A10":"FFE98A","-",q->level>0?"Lv. "+to_string(q->level):q->episode>0?"Episode "+to_string(q->episode):mode==2?"Completed":"In progress");
    }
    string id=list.empty()?"":list[pos];
    auto c=chapter(id);
    int phase=mode==0 && save?int(m.D(live+8)):0;
    if(mode==1 && c){
        U a=save+0x508a8,p=m.P(a);
        for(unsigned i=0;Mem::Heap(p) && i<std::min(128u,m.D(a+8));++i)
            if(Name(m,m.P(p+i*0x48))==id)phase=int(m.D(p+i*0x48+8));
    }
#ifdef KK_PROBE
    if(sample.count(id))phase=sample[id];
#endif
    const Phase* selected=nullptr;
    auto choose=[&](const Phase& row){if(row.id==id && (mode==2||row.phase<=phase) && (!selected||row.phase>selected->phase))selected=&row;};
    if(c&&story)for(auto& row:awayPhases)choose(row);
    else if(c)for(auto& row:phases)choose(row);
    PubI(h,"kk.quests",list.size());
    if(save&&s.ticks%5==0){
        U a=save+0x508a8,p=m.P(a);unsigned count=m.D(a+8);int subs=0;
        if(Mem::Heap(p)&&count<=128&&count<=m.D(a+12))
            for(unsigned i=0;i<count;++i){
                string sub=Name(m,m.P(p+i*0x48));
                subs+=sub!=main&&side(sub)&&chapter(sub)&&*chapter(sub)->title;
            }
        s.alerts.quests=subs;
    }
    auto put=[&](string key,int w,int ht,int size,char align,const char* color,string text){PubT(h,"kk."+key,Text(w,ht,size,align,color,"-",text));};
    auto row=[&](string key,int w,int ht,int size,const char* color,string msg){PubT(h,"kk."+key,msg.empty()?"":Msg(w,ht,size,'l',color,"-",msg));};
    put("qCount",200,44,26,'r',"FFE9C0",list.empty()?"":to_string(list.size()));
    put("episode",660,44,28,'l',"FFE98A",c?(mode==2?"Completed":mode?"In progress":"Main story")+string(c->episode>0?"   /   Episode "+to_string(c->episode):"")+(c->level>0?"     Lv. "+to_string(c->level):""):mode==1?"Substories":clear?"Free roam":"");
    if(c && *c->title)row("chapter",676,56,36,"471A07",c->title);
    else put("chapter",676,56,36,'l',"471A07",mode==1?"No active substories":mode==2?"No completed episodes":clear?(story?"Story complete":"Main story complete"):"No active objective");
    row("objective",660,56,32,"FFF9EA",selected?selected->title:"");
    if(!c&&mode==1)put("objective",660,56,30,'l',"FFF9EA","Visit a blue marker to start one.");
    if(c&&mode==2&&!*c->summary&&!selected)put("objective",660,56,32,'l',"FFF9EA","Episode complete");
    string body=mode!=2 && selected && *selected->body?selected->body:c?c->summary:"";
    if(!c && mode==0 && clear){
        std::map<string,bool> sub;
        for(auto& d:done)if(d.rfind("Sub_",0)==0&&chapter(d)&&*chapter(d)->title)sub[chapter(d)->title]=true;
        put("objective",660,56,32,'l',"FFF9EA",to_string(sub.size())+" substories completed");
    }
    PubT(h,"kk.instructions",body.empty()?"":"module:kk:paragraph:"+body);

    auto& pin=s.journal;
    if(pin.save!=save){pin={};pin.save=save;}
    if(!pin.id.empty()){
        bool active=pin.sub?false:pin.id==main&&!over;
        int current=active?int(m.D(live+8)):-1;
        if(pin.sub&&save){
            U a=save+0x508a8,p=m.P(a);
            unsigned size=m.D(a+8);
            if(Mem::Heap(p)&&size<=128&&size<=m.D(a+12))
                for(unsigned i=0;i<size;++i)if(Name(m,m.P(p+i*0x48))==pin.id){active=true;current=m.D(p+i*0x48+8);break;}
        }
        if(!active||current!=pin.phase)pin.id.clear();
    }
    if(pin.toggle&&pin.shown==id&&pin.seen==phase&&c&&mode!=2){
        pin.id=pin.id==id?"":id;pin.sub=mode==1;pin.phase=phase;
        pin.caption=selected&&*selected->body?selected->body:c->title;
        if(!pin.id.empty()){  // the map opens with this objective in view, not an older marker
            pin.go=40;s.endHunt();s.tracked=s.selected=kNone;s.key_open=s.placing=false;
        }
    }
    pin.toggle=false;pin.shown=id;pin.seen=phase;
    PubI(h,"kk.pinned",!pin.id.empty()&&pin.id==id);
    auto goalCount=[&](const Goal& goal){
        uint32_t n=0;
        return goal.slot&&m.Read(BagAt(save,Purse(s.story.story))+0x19c8+(goal.slot-38)*12,n)&&n<=999?int(n):-1;
    };
    int rows=0;
    pin.source=0;pin.amount="";
    auto bring=[&](const Goal& g){
        if(pin.id==g.id&&pin.phase==g.phase&&pin.amount.empty()){
            int have=goalCount(g);
            if(have>=0)pin.amount="Bag   "+to_string(have)+" / "+to_string(g.num);
        }
        if(mode==2||id!=g.id||g.phase!=phase||rows>=3)return;
        int have=goalCount(g);
        string k=to_string(rows++);
        row("itemGoal"+k,390,48,28,"FFF9EA",g.item);
        put("itemCount"+k,270,48,27,'r',have>=g.num?"CFFF8E":"FFE98A",have<0?"Need   "+to_string(g.num):"In bag   "+to_string(have)+" / "+to_string(g.num));
        if(have>=0&&have<g.num&&!pin.source)pin.source=g.icon==2?5:g.icon==1?6:0;
    };
    if(story)for(auto& g:awayGoals)bring(g);
    else for(auto& g:goals)bring(g);
    PubI(h,"kk.goalCount",rows);
    const Reward* reward=nullptr;
    for(auto& row:advertised)if(id==row.id){reward=&row;break;}
    if(!reward)for(auto& row:awayRewards)if(id==row.id){reward=&row;break;}
    PubI(h,"kk.rewardOn",reward!=nullptr);
    if(reward){
        row("rewardItem",390,48,28,"FFF9EA",reward->item);
        put("rewardCount",270,48,26,'r',"FFE98A","x "+to_string(reward->num)+(reward->more?"    + "+to_string(reward->more)+" more":"")+(reward->zeni?"    "+to_string(reward->zeni)+" Zeni":""));
    }
    int pick=flag("@flag:communityView"),active=-1;
    for(int i=0;i<7;++i){
        bool open=save && m.D(save+0x95628+(i+1)*0x204)==unsigned(boards[i].leader);
        PubI(h,"kk.open"+to_string(i),open);
        if(open && (active<0 || pick==i))active=i;
    }
    ReadBoards(s,m,save,active);
    PubI(h,"kk.board",active);
    if(active<0)Detail(s,m,active,"");
    if(active>=0){
        const auto& b=boards[active];
        auto& community=s.community;
        int lv=community.level[active],rank=1;
        while(rank<10 && lv>=b.threshold[rank-1])++rank;
        string key="module:kk:board:"+to_string(active);
        int filled=0;
        for(int j=0;j<b.count;++j){
            unsigned serial=community.ids[active][j];
            if(serial>255)serial=0;
            key+=":"+to_string(j==community.slot&&community.preview?unsigned(community.preview):serial);
            filled+=serial!=0;
        }
        PubT(h,"kk.layout",Detail(s,m,active,key));
        PubT(h,"cm.head",Text(400,56,37,'l',"471A07","-","Rank "+to_string(rank)));
        PubT(h,"cm.lead",Text(300,56,32,'r',"471A07","-","Level "+to_string(lv)));
        label("rank","Rank "+to_string(rank)+"     Lv. "+to_string(lv),404,41,"FFDA57");
        label("points",rank==10?"Maximum rank":to_string(b.threshold[rank-1]-lv)+" points to rank "+to_string(rank+1),404,30);
        label("members",to_string(filled)+" / "+to_string(b.count)+"   Soul Emblems",650,32);
        int r=flag("@flag:bonusPick");
        if(!r || r>10)r=rank;
        PubI(h,"kk.bonusRank",r);
        label("tier","Rank "+to_string(r)+(r<=rank?"   /   Active":"   /   Locked"),410,32,r<=rank?"B5F46B":"FFDA57");
        message("bonus",b.bonus[r-1],411,33);
        label("target",r>1?"Required level   "+to_string(b.threshold[r-2]):"Base bonus",408,29);
    }else for(auto key:{"layout","rank","points","members","tier","bonus","target"})PubT(h,string("kk.")+key,"");

    int states[25]={},rawPick=s.touch.pick,pickTree=rawPick%10000,page=pickTree/100,count=0;
    const Node* chosen=nullptr;
    const Node* requirement=nullptr;
    const Node* nextSkill=nullptr;
    int path[25]{},remaining=0;
    if(save&&HasTree(actor)){
        U base=save+0x100+actor*0x300;
        auto open=Names(m,base+0xf0),learned=Names(m,base+0x100);
        if(!open.empty()||!learned.empty())
            for(auto& n:nodes)if(n.actor==actor)count=std::max(count,n.page+1);
        if(count)for(auto& n:nodes)if(n.actor==actor && n.page==page%count){
            if(!chosen || n.cell+1==pickTree%100)chosen=&n;
            states[n.cell]=std::find(learned.begin(),learned.end(),n.id)!=learned.end()?3:
                std::find(open.begin(),open.end(),n.id)!=open.end()?2:1;
            string skill=n.skill;
            int icon=skill.rfind("P_",0)==0?2:skill.find("_C_")!=string::npos||skill=="C011A_S_SKL004"?0:skill=="C011A_S_SKL003"?5:1;
            PubT(h,"kk.treeIcon"+to_string(n.cell),"module:kk:x:Icon_Skill00:@"+to_string(icon%3*100)+","+to_string(icon/3*100)+",100,100:=46,46");
        }
        if(rawPick==20000)UpgradeList(s,m,save,actor,learned);
        if(chosen){
            PathPlan route;
            route.visit(*chosen,learned);
            for(auto p:route.steps)if(p!=chosen&&p->page==chosen->page&&unsigned(p->cell)<25)path[p->cell]=2;
            if(rawPick>=10000&&rawPick<20000&&h->get_text&&h->get_text(h->userdata,"__page")&&!std::strcmp(h->get_text(h->userdata,"__page"),"tree"))Budget(s,m,save,*chosen,route);
        }
        // Follow the actual skill table, including dependencies on other pages.
        if(chosen)for(const auto& edge:successors){
            bool parent=!std::strcmp(edge.child,chosen->id);
            if(!parent&&std::strcmp(edge.parent,chosen->id))continue;
            const char* target=parent?edge.parent:edge.child;
            for(const auto& n:nodes)if(n.actor==actor&&!std::strcmp(n.id,target)){
                bool owned=std::find(learned.begin(),learned.end(),n.id)!=learned.end();
                if(n.page==chosen->page&&unsigned(n.cell)<25)
                    path[n.cell]=parent?(owned?1:2):3;
                if(parent&&!owned){
                    if(!requirement)requirement=&n;
                    ++remaining;
                }
                if(!parent&&!owned&&(!nextSkill||n.level<nextSkill->level))nextSkill=&n;
                break;
            }
        }
    }
    for(int i=0;i<25;++i)PubI(h,"kk.path"+to_string(i),path[i]);
    auto jump=requirement?requirement:chosen&&states[chosen->cell]==3?nextSkill:nullptr;
    PubI(h,"kk.branch",jump?jump->page*100+jump->cell+1:0);
    PubI(h,"kk.parents",remaining);
    PubT(h,"kk.branchLabel",jump?Text(321,62,27,'c',"FFF4D6","-",
        string(requirement?"Requires":"Next skill")+"   /   P. "+to_string(jump->page+1)+"   Lv. "+to_string(jump->level)):"");
    for(int i=0;i<25;++i)PubI(h,"kk.node"+to_string(i),states[i]);
    PubI(h,"kk.pages",count);
    PubI(h,"kk.treeActor",actor);
    PubI(h,"kk.cell",chosen?chosen->cell:-1);
    PubI(h,"kk.state",chosen?states[chosen->cell]:0);
    PubI(h,"kk.rankNode",chosen?chosen->level:0);
    PubI(h,"kk.need",chosen?chosen->need:0);
    PubI(h,"kk.gated",chosen?chosen->gate:0);
    for(int i=0;i<6;++i)PubI(h,"kk.orbs"+to_string(i),chosen?chosen->cost[i]:0);
    PubT(h,"kk.description",chosen?string("module:kk:desc:")+chosen->title:"");
    PubT(h,"kk.nodeName",chosen&&*chosen->title?Msg(506,76,37,'l',"FFDA57","-",chosen->title):Text(506,76,33,'l',"FFDA57","-","Skill upgrade"));
}
#include "kk_learn.inc"
#include "kk_recovery.inc"
void Costs(Instance& s,const Mem& m,const U* held){  // the four attacks in play, A X Y B
    auto& g=s.game;
    if(g.Alive(m,g.skill)){
        U rows=m.P(g.skill.ptr+0x30);
        unsigned n=m.D(g.skill.ptr+0x38);
        // The game can fill this table again in the same place, with the same number of rows but every row
        // somewhere else (seen after a change of area on the Thor: Goku had the attacks of enemies). So the
        // address and the count prove nothing: compare all of it twice a second.
        if(Mem::Heap(rows)&&n && n<=8192 && (rows!=s.skillRows || n!=s.skillCount || s.skillWorld!=s.currentWorld || s.ticks-s.skillAt>=30)){
            std::vector<U> now(size_t(n)*3);   // name, data, hash
            if(m.h->read_memory(m.h->userdata,rows,now.data(),now.size()*sizeof(U))){
                s.skillAt=s.ticks;s.skillWorld=s.currentWorld;
                if(rows!=s.skillRows||now!=s.skillImage){
                    s.costs.clear();s.skillRow.clear();
                    for(size_t i=0;i<now.size();i+=3)if(now[i] && Mem::Heap(now[i+1]))s.costs[now[i]]=now[i+1];
                    s.skillRows=rows;s.skillCount=n;s.skillImage=std::move(now);
                }
            }
        }
    }else {s.skillRows=0;s.skillImage.clear();s.costs.clear();s.skillRow.clear();}
#ifdef KK_PROBE
    // Test of the above: "kk-shuffle" makes the remembered rows wrong and keeps them so until it is gone.
    if(FILE* f=std::fopen("kk-shuffle","r")){
        std::fclose(f);
        if(!s.costs.empty()&&s.skillImage.size()>1&&s.skillImage[1]){
            std::vector<U> v;for(auto& e:s.costs)v.push_back(e.second);
            size_t i=0;for(auto& e:s.costs)e.second=v[(i+++v.size()/3)%v.size()];
            s.skillImage[1]=0;s.skillRow.clear();
        }
        s.skillAt=s.ticks;
    }
#endif
    double ki=F(m.h,"fight.ki");
    auto page=m.h->get_text?m.h->get_text(m.h->userdata,"__page"):nullptr;
    bool combat=page&&!std::strcmp(page,"fight");
    for(int i=0;i<4;++i){
        auto it=s.costs.find(held[i]);
        float cost=0;
        if(it!=s.costs.end())m.Read(it->second+0x1c,cost);
        string k(1,"AXYB"[i]);
        if(!std::isfinite(cost)||cost<0 || cost>100000)cost=0;
        PubI(m.h,"kk.cost"+k,int(std::ceil(cost)));
        PubT(m.h,"kk.n.c"+k,Text(150,40,25,'l',combat&&cost>0&&ki<cost?"FF9A7E":"8FE9FF","o1d0b04",cost>0?"Ki "+to_string(int(std::ceil(cost))):""));
        PubT(m.h,"kk.n.k"+k,Text(110,60,31,'r',"A9EEFF","s1d0b04",cost>0?to_string(int(std::ceil(cost))):""));
        bool low=cost>0 && ki<cost;
        if(!combat||low)s.readyTicks[i]=0;
        else if(s.kiLow[i])s.readyTicks[i]=26;
        else if(s.readyTicks[i])--s.readyTicks[i];
        s.kiLow[i]=low && combat;
        PubI(m.h,"kk.ready"+k,s.readyTicks[i]>0);
        PubI(m.h,"kk.noKi"+k,low);
    }
}
// Fit the opaque content of the game's padded HUD textures.
bool Fit(kk::Image& src,int size,bool portrait){
    int l=src.w,t=src.h,r=-1,b=-1;
    for(int y=0;y<src.h;++y)for(int x=0;x<src.w;++x)if(src.rgba[4*(y*src.w+x)+3]>24){
        l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
    }
    if(r<l||b<t)return false;
    kk::Image out{size,size,std::vector<uint8_t>(4*size*size)};
    const double scale=double(std::max(r-l+1,b-t+1))/(size*(portrait?1.04:0.97));
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){
        int u=int(std::round((l+r)*.5+(x-(size-1)*.5)*scale));
        int v=int(std::round((t+b)*.5+(y-(size-1)*.5)*scale));
        if(u<l||u>r||v<t||v>b)continue;
        std::copy_n(&src.rgba[4*(v*src.w+u)],4,&out.rgba[4*(y*size+x)]);
    }
    src=std::move(out);return true;
}
bool Draw(kk::Library& lib,const string& key,kk::Image& img){
    if(key.rfind("kk:badge:",0)==0){
        int id=0,size=0;
        if(std::sscanf(key.c_str(),"kk:badge:%d:%d",&id,&size)!=2||size<16||size>256)return false;
        auto e=Badge(id);
        return e&&lib.Load(string("kk:x:Ev_")+e->face+"_00_00",img)&&Fit(img,size,true);
    }
    if(key.rfind("kk:partners:",0)==0){
        img={378,148,std::vector<uint8_t>(378*148*4)};
        int ids[5]={};
        int count=std::sscanf(key.c_str(),"kk:partners:%d:%d:%d:%d:%d",ids,ids+1,ids+2,ids+3,ids+4);
        if(count<1)return false;
        auto paste=[&](kk::Image& a,int x,int y){
            if(x<0||y<0||x+a.w>img.w||y+a.h>img.h)return;
            for(int r=0;r<a.h;++r)std::copy_n(&a.rgba[4*r*a.w],4*a.w,&img.rgba[4*((y+r)*378+x)]);
        };
        int width=378/count;
        for(int i=0;i<count;++i){
            auto e=Badge(ids[i]);if(!e)continue;
            kk::Image face,caption;
            int size=std::min(94,width-4);
            if(Draw(lib,Portrait(ids[i],size).substr(7),face))paste(face,i*width+(width-size)/2,96-size);
            if(lib.Load(Msg(width-3,45,25,'c',"FFF4D6","-",e->name).substr(7),caption))paste(caption,i*width,98);
        }
        return true;
    }
    if(key.rfind("kk:logo:",0)==0 && key.size()==9 && key[8]>='0' && key[8]<='6'){
        int cell=key[8]-'0';
        return lib.Load("kk:x:Icon_Group00:@"+to_string(cell%5*200)+","+to_string(cell/5*200)+",200,200",img)&&Fit(img,98,false);
    }
    if(key.rfind("kk:desc:",0)==0){
        string row=key.substr(8);
        if(row.rfind("ComboLevelUP",0)==0)row="ComboLevelUP";
        if(row.size()>5 && row.substr(row.size()-5)=="_Name")row.resize(row.size()-5);
        bool item=row.rfind("Item_",0)==0;
        string content=lib.Text(row+(item?"_Desc":"_Detail"));

        if(content.empty() && row=="ZCW_DIALINE_FUSION")content="Fuse Goten and Trunks to fight as Gotenks for a limited time.";
        if(content.empty()&&row=="MSG_C001A_S_SKL019")content="Fire an enhanced Kamehameha straight at your target.";
        if(!item&&content.empty())content="Check the in-game skill tree for this upgrade's effects.";
        auto replace=[&](const string& from,const string& to){
            size_t at;
            while((at=content.find(from))!=string::npos)content.replace(at,from.size(),to);
        };
        replace("+<var 1>% to ","Increases ");
        replace("-<var 1>% to ","Reduces ");
        replace(" by <var 1>%","");
        replace(" by <var 2>%","");
        replace("with <var 2> or more hits","with enough hits");
        replace("<var 1>%","a level-dependent amount");
        replace("<var 2>%","a level-dependent amount");
        string text;bool tag=false;
        for(char c:content){
            if(c=='<')tag=true;
            else if(c=='>')tag=false;
            else if(!tag)text+=(c=='\n'||c=='\r')?' ':c;
        }
        img={510,148,std::vector<uint8_t>(510*148*4)};
        int lines=text.size()>132?5:4,h=148/lines;
        size_t width=std::max<size_t>(33,(text.size()+lines-1)/lines+3);
        for(int j=0;j<lines && !text.empty();++j){
            size_t end=text.size()>width && j+1<lines?text.rfind(' ',width):text.size();
            if(end==string::npos||!end)end=text.size();
            kk::Image line;
            if(lib.Load(Text(510,h,h-7,'l',"FFEDD0","-",text.substr(0,end)).substr(7),line)&&line.w==510&&line.h==h)
                std::copy(line.rgba.begin(),line.rgba.end(),img.rgba.begin()+j*510*h*4);
            text.erase(0,end+1);
        }
        return true;
    }
    if(key.rfind("kk:paragraph:",0)==0){
        string text;
        bool tag=false;
        for(char ch:lib.Text(key.substr(13))){
            if(ch=='<')tag=true;
            else if(ch=='>')tag=false;
            else if(!tag)text+=ch=='\n'||ch=='\r'?' ':ch;
        }
        if(text.empty())return false;
        img={660,185,std::vector<uint8_t>(660*185*4)};
        for(int j=0;j<5 && !text.empty();++j){
            auto len=text.size()>44 && j<4?text.rfind(' ',44):text.size();
            if(len==string::npos||!len)len=text.size();
            kk::Image line;
            if(lib.Load(Text(660,37,28,'l',"FFE9C0","-",text.substr(0,len)).substr(7),line) && line.w==660 && line.h==37)
                std::copy(line.rgba.begin(),line.rgba.end(),img.rgba.begin()+j*660*37*4);
            text.erase(0,len+1);
        }
        return true;
    }
    if(key.rfind("kk:board:",0)!=0)return lib.Load(key,img);
    const char* p=key.c_str()+9;
    auto number=[&](){int n=0;while(*p>='0'&&*p<='9'&&n<100000000)n=n*10+*p++-'0';if(*p==':')++p;return n;};
    int i=number();if(i>=7)return false;
    auto& b=boards[i];
    if(!lib.Load("kk:x:Bg_Commu0"+to_string(b.bg)+":@0,55,1080,810:=684,513",img)||img.w!=684||img.h!=513)return false;
    int x[40],y[40],xmin=100,ymin=100,xmax=0,ymax=0;
    for(int j=0;j<b.count;++j){
        auto a=b.slots[j];xmin=std::min(xmin,a.x);xmax=std::max(xmax,a.x);ymin=std::min(ymin,a.y);ymax=std::max(ymax,a.y);
    }
    for(int j=0;j<b.count;++j){
        x[j]=57+570*(b.slots[j].x-xmin)/std::max(1,xmax-xmin);
        y[j]=57+399*(b.slots[j].y-ymin)/std::max(1,ymax-ymin);
    }
    // Spread crowded clusters without changing socket identities or links.
    for(int pass=0;pass<24;++pass)for(int j=0;j<b.count;++j)for(int k=j+1;k<b.count;++k){
        int dx=x[k]-x[j],dy=y[k]-y[j];
        double dist=std::hypot(dx,dy);
        if(dist<1||dist>=96)continue;
        double offset=(96-dist)*.5/dist;
        int u=int(std::round(dx*offset)),v=int(std::round(dy*offset));
        x[j]=std::clamp(x[j]-u,57,626); y[j]=std::clamp(y[j]-v,57,455);
        x[k]=std::clamp(x[k]+u,48,635); y[k]=std::clamp(y[k]+v,48,464);
    }
    auto disk=[&](int u,int v,int r,int col){
        for(int a=-r;a<=r;++a)for(int d=-r;d<=r;++d)if(a*a+d*d<=r*r&&unsigned(u+a)<684&&unsigned(v+d)<513){
            auto q=&img.rgba[4*((v+d)*684+u+a)];q[0]=col>>16;q[1]=col>>8;q[2]=col;q[3]=255;
        }
    };
    for(int j=0;j<b.count;++j)for(int k=j+1;k<b.count;++k)if(b.slots[j].links&(1<<k))
        for(int t=0;t<=400;++t)disk(x[j]+(x[k]-x[j])*t/400,y[j]+(y[k]-y[j])*t/400,3,0x542718);
    int ids[40],radius[40];
    for(int j=0;j<b.count;++j){
        ids[j]=number();
        radius[j]=ids[j]?(j?43:51):15;
    }
    int selected=number()-1,mask=number(),linked=number();
    int lost=number(),other=number()-1,snap=number(),changed=number(),compatible=number();
    for(int j=0;j<b.count;++j)for(int k=j+1;k<b.count;++k)
        if((lost&(1<<j))&&(lost&(1<<k))&&(b.slots[j].links&(1<<k)))
            for(int t=0;t<=360;t+=20)disk(x[j]+(x[k]-x[j])*t/360,y[j]+(y[k]-y[j])*t/360,5,0xff634c);
    int accent=linked==5?0xffad46:linked>=4?0xeaffb2:linked>=2?0xb2ff6d:linked?0x74ef33:0x53e1ff;
    for(int j=0;j<b.count;++j)for(int k=j+1;k<b.count;++k)
        if((mask&(1<<k))&&(mask&(1<<j))&&(b.slots[j].links&(1<<k)))
            for(int t=0;t<=360;t+=linked==5?20:1)disk(x[j]+(x[k]-x[j])*t/360,y[j]+(y[k]-y[j])*t/360,linked==5?5:linked?3+linked*2:5,accent);
    // Preserve the layout while allowing neighbouring emblems to share space.
    for(int j=0;j<b.count;++j)for(int k=j+1;k<b.count;++k){
        int space=int(std::hypot(x[j]-x[k],y[j]-y[k]))-10;
        if(radius[j]+radius[k]>space){
            int left=space*radius[j]/(radius[j]+radius[k]);
            radius[j]=std::max(8,left);radius[k]=std::max(8,space-left);
        }
    }
    for(int j=0;j<b.count;++j){
        int id=ids[j],r=radius[j];
        if(compatible&(1<<j))disk(x[j],y[j],r+11,0x7dff4c);
        if(changed&(1<<j))disk(x[j],y[j],r+10,0xffef39);
        if(j==other||j==selected){
            if(snap&&!id){
                disk(x[j],y[j],40,0x57280d);
                disk(x[j],y[j],36,0xffdd47);
                disk(x[j],y[j],29,0x5b361a);
                r=20;
            }
            if(snap&&id)r=std::min(43,r+(snap==3?-6:snap==2?4:1));
            if(snap&&id)disk(x[j],y[j],r+(snap==2?10:7),j==other?0x78e5ff:0xffdf48);
        }
        int color=j==selected?0xffffff:mask&(1<<j)?accent:0x391b10;
        disk(x[j],y[j],r+4,color);
        if(j==selected || (mask&(1<<j)))disk(x[j],y[j],r+1,0x281309);
        disk(x[j],y[j],r+1,id?0xffde70:0xb2896a);
        if(!id){
            for(int t=-8;t<=8;++t){disk(x[j]+t,y[j],2,0xfff4d6);disk(x[j],y[j]+t,2,0xfff4d6);}
            continue;
        }
        disk(x[j],y[j],r-3,j?0xf39a32:0xe35a14);
        int d=r-3,sz=2*d+1;
        kk::Image face;
        string name;
        for(auto& e:emblems)if(id==e.serial){
            if(*e.face && lib.Load(string("kk:x:Ev_")+e.face+"_00_00",face)&&Fit(face,sz,true))break;
            name=lib.Text(e.name);break;
        }
        if(face.w!=sz||face.h!=sz){
            if(name.empty())name="Z";
            lib.Load(Text(sz,sz,22,'c',"391B10","-",name).substr(7),face);
        }
        if(face.w!=sz||face.h!=sz)continue;
        for(int a=-d;a<=d;++a)for(int u=-d;u<=d;++u){
            if(a*a+u*u>d*d)continue;
            auto src=&face.rgba[((d+a)*sz+d+u)*4],dst=&img.rgba[((y[j]+a)*684+x[j]+u)*4];
            for(int c=0;c<3;++c)dst[c]=(src[c]*src[3]+dst[c]*(255-src[3]))/255;
        }
    }
    return true;
}
}
