// ATSaveGame.Item.DragonballItems: seven DragonballItem records, distinct
// from DLC5 and the pre-replay backup. Num is zero-based, -1 before unlock.
unsigned DragonBalls(const game::Mem& m,game::U save) {
    struct Record { int32_t number,area; uint8_t spawned,pad[23]; };
    static_assert(sizeof(Record)==32);
    Record items[7]{};
    bool valid=game::Mem::Heap(save)&&m.Read(save+0x4f8f0,items);
    unsigned mask=0;
    if(valid)for(const auto& item:items){
        if(item.number<0||item.number>=7||item.area!=-1||item.spawned)continue;
        mask|=1u<<item.number;
    }
    for(int i=0;i<7;++i){
        int collected=(mask>>i)&1;
        PubI(m.h,"db.ball"+std::to_string(i),collected);
    }
    return valid?mask:128;
}

// Native art is composed on demand, then cached by the host.
bool BallImage(kk::Library& lib,const std::string& key,kk::Image& img){
    int index=0,on=0;
    if(std::sscanf(key.c_str(),"kk:ball:%d:%d",&index,&on)!=2||index<0||index>=7)return false;
    constexpr int size=54;
    kk::Image stars,shine;
    if(!lib.Load(std::string("kk:x:DB01_Base0")+(on?"0":"1")+":=54,54",img)||
       !lib.Load("kk:x:DB01_Star0"+std::to_string(index)+":=48,48",stars)||
       !lib.Load("kk:x:DB01_Hlight00:=54,54",shine))return false;
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){
        int pos=4*(y*size+x);
        auto* pixel=img.rgba.data()+pos;
        double edge=std::clamp(26.6-std::hypot(x-26.5,y-26.5),0.,1.);
        auto* star=(x>=3&&x<51&&y>=3&&y<51)?stars.rgba.data()+4*((y-3)*48+x-3):nullptr;
        double a=star?star[3]/255.:0.;
        for(int c=0;c<3;++c){
            double value=pixel[c];
            if(star)value+=(double(on?star[c]:34)-value)*a;
            if(on)value+=(255-value)*shine.rgba[pos+3]/255.;
            pixel[c]=uint8_t(value);
        }
        pixel[3]=uint8_t(edge*255);
    }
    return true;
}
