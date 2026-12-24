// Travel in the stories sold separately. Numbers read from the running game (v1.70).
// Stories 1-6: rows of the game's own World Map (Map_World_C), id at +28 of a row. key: Icon_Area picture.
// Stories 7, 8: DestinationIconList of Shop_Fasttravel_C, key: its name there; x, y on its 1920x1080 map.
struct Place {int story,layer,id;const char *name,*area,*key;short x,y;};
constexpr Place places[]={
 {3,1,1,"West City","","07_01",0,0},{3,1,3,"Gingertown","","07_00",0,0},{3,1,8,"Orange City","","03_02",0,0},{3,1,6,"Goku's House","","03_00",0,0},
 {3,1,9,"Yamcha's Hideout","","03_03",0,0},{3,1,5,"Lacco Village","","02_01",0,0},{3,1,4,"Kame House","","02_00",0,0},{3,1,11,"Nam's Village","","06_01",0,0},{3,1,10,"Aloe Outcrop","","06_00",0,0},
 {5,1,2,"West City","","07_01",0,0},{5,1,3,"Capsule Corporation","","19_00",0,0},{5,1,4,"Goku's House","","03_00",0,0},{5,1,5,"Yamcha's Hideout","","03_03",0,0},{5,1,1,"World Tournament Arena","","05_01",0,0},
 {6,1,10,"West City","","07_01",0,0},{6,1,11,"Capsule Corporation","","19_00",0,0},{6,1,9,"Gingertown","","07_00",0,0},{6,1,3,"Satan City","","03_02",0,0},
 {6,1,6,"Gizard Wasteland","","04_01",0,0},{6,1,5,"Blake Bog","","04_00",0,0},{6,1,4,"Yamcha's Hideout","","03_03",0,0},{6,1,2,"Goku's House","","03_00",0,0},
 {6,1,7,"Papaya Town","","05_00",0,0},{6,1,8,"World Tournament Arena","","05_01",0,0},{6,1,1,"Lacco Village","","02_01",0,0},{6,1,0,"Kame House","","02_00",0,0},
 {7,1,0,"Landing Point","Third Demon World (West)","FastTravelDestination_01",400,815},{7,1,0,"Front of Kadan Castle","Third Demon World (West)","FastTravelDestination_02",625,570},
 {7,1,0,"Mountain Settlement","Third Demon World (West)","FastTravelDestination_03",660,445},{7,1,0,"Fossil Zone Drive-In","Third Demon World (West)","FastTravelDestination_05",865,240},
 {7,1,0,"Volcanic Zone Drive-In","Third Demon World (East)","FastTravelDestination_06",920,195},{7,1,0,"Cape Overlooking Remote Island","Third Demon World (East)","FastTravelDestination_07",955,140},
 {7,1,0,"Remote Island Waterfall Basin","Third Demon World (East)","FastTravelDestination_08",885,100},{7,1,0,"Volcanic Zone Center","Third Demon World (East)","FastTravelDestination_09",1015,195},
 {7,1,0,"Near the Cliffs","Third Demon World (East)","FastTravelDestination_10",1160,110},{7,1,0,"Great Fiend Flower Habitat","Third Demon World (East)","FastTravelDestination_11",1180,90},
 {7,1,0,"Volcanic Zone Village","Third Demon World (East)","FastTravelDestination_12",1135,295},{7,1,0,"Minotaur's Cave","Third Demon World (East)","FastTravelDestination_13",1232,285},
 {7,1,0,"Dilapidated Settlement","Third Demon World (East)","FastTravelDestination_14",1385,465},{7,1,0,"Settlement With Spring","Third Demon World (East)","FastTravelDestination_15",1250,520},
 {7,1,0,"Ravine Drive-In","Third Demon World (East)","FastTravelDestination_16",1043,543},{7,1,0,"Mountain Settlement","Third Demon World (East)","FastTravelDestination_17",947,552},
 {7,1,0,"Secret Valley Entrance","Third Demon World (East)","FastTravelDestination_18",1187,575},{7,1,0,"Secret Valley","Third Demon World (East)","FastTravelDestination_19",1235,585},
 {7,1,0,"Tamagami Town","Third Demon World","FastTravelDestination_20",1700,780},
 {8,1,0,"Landing Point","Around the Frontline Base","FastTravelDemonRealmDestination_03",225,800},{8,1,0,"Rocky Settlement","Around the Frontline Base","FastTravelDemonRealmDestination_04",330,685},
 {8,1,0,"Outside the Frontline Base","Around the Frontline Base","FastTravelDemonRealmDestination_05",340,610},{8,1,0,"Dead Tree Lake","Around the Frontline Base","FastTravelDemonRealmDestination_06",605,330},
 {8,1,0,"Giant Cave Settlement","Around the Frontline Base","FastTravelDemonRealmDestination_07",720,260},{8,1,0,"Cliff With View of the Demon King Palace","Around the Frontline Base","FastTravelDemonRealmDestination_08",1015,265},
 {8,1,0,"Oparu District","First Demon World","FastTravelDemonRealmDestination_09",1420,660},{8,1,0,"Demon King Palace","First Demon World","FastTravelDemonRealmDestination_10",1520,310},
 {8,2,0,"Tamagami Point","Second Demon World","",732,300},{8,2,1,"Planet Namek","Second Demon World","",1212,300}};
// FastTravelDestinationParam_DLC7 and _DLC8: quest and phase from which a place is open, and the platform that
// has to be used first. In the second part everything opens with the free roam after the story.
struct Opens {const char *quest;int phase;const char* platform;};
constexpr Opens opens(const Place& p){
    if(p.story==8)return {"DLC_08_03001",0,""};
    if(p.story!=7)return {"",0,""};
    const int n=(p.key[22]-'0')*10+p.key[23]-'0';
    const char* by=n==7||n==8?"07":n==9?"09":n==10||n==11?"10":n==12?"12":n==14?"14":n==16||n==17?"16":n==18||n==19?"18":"";
    if(n==20)return {"DLC_07_02005",0,by};
    if(n>=13)return {"DLC_07_02004",n==15?17:9,by};
    return {"DLC_07_02002",5,by};
}
static_assert(opens(places[size(places)-1]).phase==0);
