// Read the HUD's localized text rather than the selected Story tab entry.
void ReadObjective(Instance& s,const game::Mem& m,bool viewing,int yards) {
    const auto h=m.h;
    auto field=game::U(I(h,"pc.field"));
    auto panel=game::Mem::Heap(field)?m.P(field+0x638):0;
    if(!viewing||!game::Mem::Heap(panel))panel=0;
    if(s.objectiveRef.ptr!=panel || s.ticks%12==0){
        s.objective.clear();
        s.objectiveRef={-1,0};
        if(panel && m.ObjName(m.P(panel+16))=="Quest_Navi_C"){
            s.objectiveRef={int(m.D(panel+12)),panel};
            auto read=[&](game::U widget){
                if(!game::Mem::Heap(widget))return std::string();
                auto core=m.P(widget+0x4c0);
                if(!game::Mem::Heap(core))return std::string();
                auto f=m.P(core+0x128);
                return game::Mem::Heap(f)?PaletteString<384>(m,f+40):std::string();
            };
            s.objective=read(m.P(panel+0x428));
            if(s.objective.empty())s.objective=read(m.P(panel+0x3f8));
        }
    }
    auto& pin=s.journal;
    bool pinned=viewing&&!pin.id.empty();
    bool sub=pinned&&pin.sub&&!pin.caption.empty();
    bool show=viewing && (!s.objective.empty()||sub||(pinned&&!pin.caption.empty()));
    PubI(h,"kk.subPin",sub);
    auto amount=pin.amount;
    if(pinned&&!sub&&amount.empty()&&yards>=0)amount=std::to_string(yards)+" yd";
    PubT(h,"kk.progressBag",pinned&&!amount.empty()?Text(260,60,28,'r',"FFDA57","-",amount):"");
    PubI(h,"kk.bagCounter",pinned&&!amount.empty());
    // The Map tab has all of this itself: the banner goes with the radar, and so does the notice
    // below it (field +0x7b8, the red book and its "COMPLETE!" strip).
    s.questHud.Update(s.game,m,viewing,s.objectiveRef);
    {
        const auto at=viewing&&game::Mem::Heap(field)?m.P(field+0x7b8):0;
        const bool there=game::Mem::Heap(at);
        s.notice.Update(s.game,m,there,there?game::Ref{int(m.D(at+12)),at}:game::Ref{-1,0});
    }
    PubI(h,"kk.hasObjective",show);
    int w=pinned&&!amount.empty()?770:1040;
    PubT(h,"kk.mapObjective",!show?"":sub||s.objective.empty()?Msg(w,60,33,'l',"FFF5DD","-",pin.caption):Text(w,60,35,'q',"FFF5DD","s210C04",s.objective));
}
