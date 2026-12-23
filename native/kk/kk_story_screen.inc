// Switch v1.70. QuestProgress.PlayingDlcId is the active story, unlike
// PreviouslyPlayedDlcId or the per-story quest history retained on return.
static int StoryId(const std::string& id){
    if(id=="DLC_Beerus"||id=="DLC_Bills")return 1;
    if(id=="DLC_Freezer")return 2;
    if(id=="DLC_Trunks")return 3;
    for(int i=1;i<=8;++i)if(id=="DLC_Story_0"+std::to_string(i))return i;
    return 0;
}
void Instance::StoryScreen::Update(const game::Mem& m,const game::State& g,game::U world,int ticks){
    using game::Mem;
    auto ptr=[&](game::U p,int off){return Mem::Heap(p)?m.P(p+off):0;};
    auto instance=ptr(world,0x170);
    auto pc=ptr(ptr(ptr(instance,0x38),0),0x30);
    // The normal camera stays active in prerendered story movies.
    // Only accept the active demo list belonging to this world's game mode.
    cinematic=encounter=false;
    auto demo=g.demo.ptr;
    auto mode=ptr(world,0x128);
    if(g.ok&&Mem::Heap(mode)&&Mem::Heap(demo)&&g.Alive(m,g.demo)&&
       m.P(demo+16)==g.k_demo&&m.P(demo+32)==mode){
        struct { game::U data; int32_t count,capacity; } playing{};
        if(m.Read(demo+0x138,playing)&&Mem::Heap(playing.data)&&playing.count>0&&
           playing.count<=playing.capacity&&playing.capacity<=1024&&m.D(playing.data))
            cinematic=true;
    }
    if(!cinematic&&Mem::Heap(pc)){
        auto target=ptr(ptr(pc,0x2c8),0x10c0);
        auto cls=ptr(target,16);
        if(Mem::Heap(cls)){
            auto name=m.ObjName(cls);
            encounter=name=="ViewActorEncounter";
            cinematic=name=="CameraActorIngameDemo"||name=="CineCameraActor"||
                      name=="ViewActorTalkFocus"||name=="ViewActorCookDemo"||
                      name=="ViewActorSubQuest";
        }
    }
    if(ticks%6==0){
        auto save=ptr(ptr(instance,0x1ed8),0x100);
        game::U key=0;
        if(Mem::Heap(save)&&m.ObjName(ptr(save,16))=="ATSaveGame"&&
           m.Read(save+0x4fe48+0xa50+0x364,key)){
            auto id=progress::Name(m,key);
            if(!key||!id.empty())story=StoryId(id);
        }
        auto pcClass=ptr(pc,16);
        if(Mem::Heap(pcClass)&&m.ObjName(pcClass)=="ATTitleController")story=0;
    }
    PubI(m.h,"kk.scene",cinematic);
    PubI(m.h,"kk.storyId",story);
    PubT(m.h,"kk.storyLogo","module:kk:story:"+std::to_string(story));
}

bool StoryLogo(kk::Library& lib,const std::string& key,kk::Image& img){
    if(key.size()!=10||key[9]<'0'||key[9]>'8')return false;
    int story=key[9]-'0';
    if(story>=3){
        const char* crops[]={"12,8,1336,596","166,4,1053,632","181,4,1023,632",
                             "155,10,1074,606","0,28,1356,608","168,28,1072,608"};
        if(lib.Load("kk:x:Lang_Chap_Logo0"+std::to_string(story+1)+":@"+crops[story-3]+":=1100,600",img))return true;
    }
    // Lang_Logo is the Project AT placeholder. Only the first two stories
    // lack chapter artwork. Set their subtitles using the game's Latin font.
    if(!lib.Load("kk:x:Reg_Logo:@50,36,1490,520:=1100,600",img))return false;
    if(story==1||story==2){
        kk::Image label;
        if(lib.Load("kk:t:1100:110:53:c:FFEA86:O381604:A NEW POWER AWAKENS   PART "+std::to_string(story),label)&&label.w==1100&&label.h==110){
            auto stride=1100*4;
            std::memmove(img.rgba.data(),img.rgba.data()+stride*45,stride*445);
            std::fill(img.rgba.begin()+stride*445,img.rgba.end(),0);
            std::copy(label.rgba.begin(),label.rgba.end(),img.rgba.begin()+stride*450);
        }
    }
    return true;
}
