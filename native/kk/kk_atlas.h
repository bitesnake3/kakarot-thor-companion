// Read-only world index. Keys refer to assets in the mounted game, never bundled images.
namespace atlas {
using namespace std;
using game::Mem; using game::U;
struct Route {const char* id;int area,first,last;};
struct Memory {const char *id,*collection,*item,*condition;int area;double x,y;};
#include "kk_atlas_gen.inc"
struct Dest {int area,slot;const char *name,*icon;};
// Pnl_Icon_Map slots, v1.70 Earth layout. The game chooses the actual travel point.
constexpr Dest dest[]={
 {8,15,"Korin","08_00"},{10,18,"Darlinge Polynya","10_00"},{9,17,"Kodaiho Lands","09_00"},{1,0,"Olive Village","01_00"},
 {7,14,"West City","07_01"},{4,7,"Blake Bog","04_00"},{19,22,"Capsule Corporation","19_00"},{3,4,"Goku's House","03_00"},
 {6,12,"Nam's Village","06_01"},{14,16,"Kami's Lookout","14_00"},{5,9,"Papaya Town","05_00"},{2,2,"Kame House","02_00"},
 {13,19,"King Kai's Planet","13_00"},{16,20,"Land of the Kais","16_00"},{11,21,"New Namek","11_00"},
 {1,1,"Lucca Village","01_01"},{2,3,"Lacco Village","02_01"},{3,5,"Satan City","03_02"},{3,6,"Yamcha's Hideout","03_03"},
 {4,8,"Gizard Wasteland","04_01"},{5,10,"World Tournament Arena","05_01"},{6,11,"Aloe Outcrop","06_00"},
 {7,13,"Gingertown","07_00"},{8,23,"Korin Tower","20_00"}};
constexpr int N=sizeof(dest)/sizeof(*dest);
int region(int a){return a==20?8:a;}
int home(int area){for(int i=0;i<15;++i)if(dest[i].area==region(area))return i;return -1;}
struct Region {
 bool locked=false,fresh=false;int bits=0,medals=0,total=0,found=0,mem=0;
 string main,sub;int level=0,sideLevel=0,subs=0;
};
struct Pin {int type,yd;double x,y;string title;};
#include "kk_travel.inc"
// The game's 1920x1080 Fast Travel map on the page: its left and right edge are cut off.
inline double mapX(double x){return (x-52)*.6828;}
inline double mapY(double y){return 125+(y-40)*.6828;}
struct Frame {
 int mode=0,sel=0,here=-1,filter=0,page=0,dlc=0;
 bool hasMedal=false,hasMemory=false,travel=false,valid=false,known=false,open=false;
 Region area[41]{};
 vector<Pin> pins;
 vector<int> away;       // rows of places[] of this story, sel counts in here (f.dlc)
 vector<bool> seen;       // the save knows the place
 int layer=1;            // Demon World shown, story 8
 vector<int> list;
 string zone;
};
// Hide just the map canvas. Leave its owning UserWidget ticking so the
// game can finish the transfer and release its own input and pause locks.
struct TravelCanvas {
    game::Ref owner{-1,0};
    U slate=0;
    uint8_t before=0;
    U resolve(const game::Mem& m,const game::State& g,game::Ref ref) const {
        auto w=ref.ptr;
        if(!g.ok||!Mem::Heap(w)||ref.index<0||ref.index>=8000000||!g.Alive(m,ref)||
            int(m.D(w+12))!=ref.index||(m.D(w+8)&0x30))return 0;
        auto name=m.ObjName(m.P(w+16));
        if(name!="Map_World_C"&&name!="Map_M_C"&&name!="Xcmn_Keyhelp_C"&&name!="Xcmn_Header_C")return 0;
        U tree=m.P(w+0x1a8);
        if(!Mem::Heap(tree)||m.P(tree+32)!=w)return 0;
        U root=m.P(tree+40);
        if(!Mem::Heap(root)||m.P(root+32)!=tree||m.ObjName(m.P(root+16))!="CanvasPanel")return 0;
        U p=m.P(w+0xd8),c=m.P(w+0xe0);
        if(!Mem::Heap(p)||!Mem::Heap(c)||c+16!=p||!m.D(c+8)||m.P(root+0xd8)!=p||
           m.P(p+8)!=p||m.P(p+16)!=c||(m.P(p+0x30)&&m.P(p+0x30)!=m.P(w+0xe8)))return 0;
        return p;
    }
    bool set(const Mem& m,const game::State& g,U w=0) {
        auto h=m.h;
        if(!h->write_memory||!(h->capabilities&EDEN_DSMOD_CAP_WRITE_MEMORY))return false;
        uint8_t v=0,hidden=4;
        if(slate){
            if(resolve(m,g,owner)==slate&&m.Read(slate+0x1a0,v)&&v==hidden){
                if(owner.ptr==w)return true;
                if(!h->write_memory(h->userdata,slate+0x1a0,&before,1))return false;
            }
            slate=0;
        }
        if(!Mem::Heap(w))return false;
        game::Ref ref{int(m.D(w+12)),w};
        U p=resolve(m,g,ref);
        if(!p||!m.Read(p+0x1a0,v)||(v!=1&&v!=17&&v!=25)||
           !h->write_memory(h->userdata,p+0x1a0,&hidden,1))return false;
        before=v;owner=ref;slate=p;return true;
    }
};
struct State {
 Frame f;
 int command=0,drive=0,timer=0,stable=0,age=0,target=-1;
 U world=0,field=0,widget=0,dialog=0,save=0;
 int held=0,left=0;      // the pad key of a trip, held for a few ticks
 int place=-1,tries=0;   // row of places[] a trip in a story sold separately goes to
 bool dirty=false;
 string key;unsigned serial=0;
 void close(){*this=State{};}
};
}
