"""Offline checks for the actual v1.23 field/battle transitions, with synthetic observations."""
from pathlib import Path
kk=Path("native/kk")
def chunk(name,a,b):
 s=(kk/name).read_text()
 i=s.index(a)
 return s[i:s.index(b,i)]
out=r"""
#include <string>
#include <vector>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <cstring>
using namespace std;
using U=uint64_t;
namespace game {using U=uint64_t;}
"""+(kk/'kk_purse.inc').read_text()+r"""
namespace progress {}
struct Instance {
"""+chunk('kk_module.cpp','    struct Recap {','    int kitView')+r"""
 struct { int go=0; } journal;
 struct { int story=0; } story;
};
string page;
struct Host {
 void* userdata=nullptr;
 const char* (*get_text)(void*,const char*)=[](void*,const char*){return page.c_str();};
}host;
U expNow=1000;
int enemies=0,hp=100,nav=0;
bool field=true;
string reward;
U I(Host*,string k){return k=="ue.world"?123:k=="fight.count"?enemies:0;}
double F(Host*,string){return hp;}
void PubI(Host*,string k,int value){if(k=="kk.nav")nav=value;}
void PubT(Host*,string,string value){reward=value;}
string Text(int,int,int,char,const char*,const char*,string s){return s;}
struct {int group,slot;} bagItems[]={{0,1}};
namespace game {
struct Mem {
 Host* h=&host;
 static bool Heap(U v){return v!=0;}
 template<class T>bool Read(U,T& v)const{memset(&v,0,sizeof v);return true;}
 bool Read(U,U& v)const{v=expNow;return true;}
};
}
using game::Mem;
bool FieldReady(const game::Mem&,U){return field;}
std::string Grouped(uint64_t n){return std::to_string(n);}
"""+(kk/'kk_recap.inc').read_text()+r"""
int main(){
 Instance s;game::Mem m;
 auto run=[&](string p,int wait=0){
  page=p;s.recap.since-=chrono::milliseconds(wait);
  Recap(s,m,100,0);return nav;
 };
 auto start=[&](){run("community");enemies=1;run("fight");enemies=0;run("live");};
 start();expNow+=240;
 assert(run("live",400)==7&&reward.find("+240")!=string::npos);
 assert(run("victory",3350)==6);
 start();assert(run("live",1000)==6);
 start();hp=0;expNow+=11;assert(run("live",440)!=7);hp=100;
 start();expNow+=22;run("fight",500);assert(!nav);
 run("live");field=false;assert(run("live",2600)!=7);field=true;
 start();expNow+=33;assert(run("live",400)==7);s.recap.dismiss=true;assert(run("victory")==6);
 // The page opens a few ticks after nav asks for it (1.23.0 to 1.26.1 gave up on the next tick).
 start();expNow+=44;assert(run("live",400)==7);assert(run("live",16)==7);assert(run("live",100)==7);
 assert(run("victory")==0);assert(run("victory",1000)==0);assert(run("victory",2600)==6);
 start();expNow+=55;assert(run("live",400)==7);assert(run("live",700)!=7);assert(run("live",16)!=7);
 // Pinning from Story asks for the Map tab until it is open, then lets go. A fight wins.
 run("live",5000);run("story");assert(!nav);
 s.journal.go=40;assert(run("story")==1);assert(run("story")==1);assert(run("live")==0);assert(!s.journal.go);assert(run("story")==0);
 s.journal.go=40;for(int i=0;i<40;++i)assert(run("story")==1);assert(run("story")==0);
 s.journal.go=40;enemies=1;assert(run("fight")==0);assert(!s.journal.go);enemies=0;
 puts("Rewards, loss, new wave, transition, dismissal and prior tab verified.");
}
"""
Path("build/test_features.cpp").write_text(out)
