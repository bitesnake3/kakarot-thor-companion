// Loads the module like the emulator does and runs it against a host with no game behind it.
#include <dlfcn.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include "core/mods/dsmod_module_abi.h"
#include "core/mods/dsmod_module_extensions.h"
static std::map<std::string,int64_t> I;static std::map<std::string,std::string> T;static int mode=0,reads=0,writes=0;static std::mt19937_64 rng(7);
static EdenDsmodBool rd(void*,uint64_t a,void* o,size_t n){++reads;if(mode==0)return 0;auto p=(uint8_t*)o;
  for(size_t i=0;i<n;++i)p[i]=mode==1?0:uint8_t(rng());
  if(mode==3&&n==8){uint64_t v=0x200000000ull+(rng()%0x1000000)*8;std::memcpy(o,&v,8);}return 1;}
int main(int c,char** v){
  void* so=dlopen(v[1],RTLD_NOW|RTLD_LOCAL);if(!so){puts(dlerror());return 1;}
  auto gm=(EdenDsmodGetModuleFn)dlsym(so,"eden_dsmod_get_module");auto ge=(EdenDsmodGetExtensionsFn)dlsym(so,"eden_dsmod_get_extensions");assert(gm&&ge);
  assert(!gm(99,1));auto m=gm(EDEN_DSMOD_MODULE_ABI_VERSION,EDEN_DSMOD_MODULE_ABI_HASH);assert(m);
  auto x=ge(EDEN_DSMOD_EXT_VERSION,EDEN_DSMOD_EXT_HASH);printf("module %s title %016lx ext %d\n",m->name,m->title_id,x!=nullptr);
  assert(m->supports_build("E99DFFA39354B6068F8E7C984C77BC8400000000000000000000000000000000"));
  assert(!m->supports_build("E99DFFA39354B606"));assert(!m->supports_build("E99DFFA39354B6068F8E7C984C77BC84"));
  assert(!m->supports_build("E99DFFA39354B6068F8E7C984C77BC8500000000000000000000000000000000"));assert(!m->supports_build("")&&!m->supports_build(nullptr));
  EdenDsmodHostApi h{};h.abi_version=EDEN_DSMOD_MODULE_ABI_VERSION;h.struct_size=sizeof h;h.abi_hash=EDEN_DSMOD_MODULE_ABI_HASH;h.capabilities=~0ull;h.title_id=m->title_id;h.main_base=0x80000000;h.main_size=0x8000000;
  h.get_tick=[](void*)->uint64_t{static uint64_t t;return ++t;};h.get_heap_begin=[](void*)->uint64_t{return 0x100000000;};h.get_heap_end=[](void*)->uint64_t{return 0x300000000;};
  h.is_mapped=[](void*,uint64_t,uint64_t)->EdenDsmodBool{return mode!=0;};h.read_memory=rd;h.get_read_pointer=[](void*,uint64_t,size_t)->const uint8_t*{return nullptr;};
  h.write_memory=[](void*,uint64_t,const void*,size_t)->EdenDsmodBool{++writes;return 1;};h.log=[](void*,uint32_t,const char* s){printf("log %s\n",s);};
  h.begin_output=[](void*){};h.end_output=[](void*){};h.publish_i64=[](void*,const char* n,int64_t v){I[n]=v;};h.publish_f64=[](void*,const char*,double){};
  h.publish_text=[](void*,const char* n,const char* v){T[n]=v;};h.publish_address=[](void*,const char*,uint64_t){};h.publish_map=[](void*,const EdenDsmodMapFrame*){};
  h.read_romfs=[](void*,const char*,uint64_t,void*,size_t)->size_t{return 0;};
  h.get_i64=[](void*,const char* n,int64_t f)->int64_t{auto i=I.find(n);return i==I.end()?f:i->second;};h.get_f64=[](void*,const char*,double f){return f;};
  h.get_text=[](void*,const char* n)->const char*{static const char* pg[]={"live","items","character","story","community","fight"};static int k;return std::strcmp(n,"__page")?nullptr:pg[(++k/3000)%6];};
  assert(!m->create(&h,"{}"));   // no build ID yet
  static const uint8_t id[]={0xE9,0x9D,0xFF,0xA3,0x93,0x54,0xB6,0x06,0x8F,0x8E,0x7C,0x98,0x4C,0x77,0xBC,0x84};std::memcpy(h.build_id,id,sizeof id);
  auto bad=h;bad.abi_hash=1;assert(!m->create(&bad,"{}"));
  for(mode=0;mode<4;++mode){void* i=m->create(&h,"{}");assert(i);int w=writes;
    for(int t=0;t<2500;++t){m->sample(i,&h);m->tick(i,&h);}
    for(int t=0;t<60;++t)m->tick(i,&h);
    int got=0;for(auto k:{"kk:p:190:Micon29","kk:cn:80:2:1","kk:t:300:60:30:l:FFFFFF:-:Test","junk","","kk:x:","kk:cn:-5:9:9"})got+=x->load_image(i,&h,k,nullptr,[](void*,uint32_t,uint32_t,const uint8_t*,size_t){});
    for(auto a:{"mod:none","kk:zoom","","tap.LA"})x->on_action(i,a,3);
    m->destroy(i);printf("mode %d: %d values, %d texts, %d reads, %d writes, %d pictures\n",mode,int(I.size()),int(T.size()),reads,writes-w,got);I.clear();T.clear();reads=0;}
  puts("smoke ok");}
