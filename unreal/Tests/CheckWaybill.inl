// Draw the actual view through the same Canvas stand as the film in the DK.
// Each exported frame is the result of input and Tick, including the exposure.
static void CheckWaybill(APosadkaMode& m,int w,int h)
{
    using Slip=PosadkaStory::Waybill;
    auto& s=m.Order;
    const auto shot=[&](const std::string& name)
    {
        APosadkaHud hud(w,h,name);
        hud.forms=true;
        hud.DrawWaybill(m,w/hud.Unit,h/hud.Unit);
        hud.expect(s.Hint());
        assert(hud.fades==int(s.Reverse() && s.Contrast()>0.));
        assert(hud.photos.size()==std::size_t(hud.fades+1));
        if (s.Marks&1) hud.expect("Гром    ·    киоск");
        if (s.Marks&2) hud.expect("00:12    ·    Х 713");
    };
    s.Start();
    constexpr int Hz=30;
    for (int frame=0;frame<12*Hz;++frame)
    {
        const int arrow=frame==26 || frame==72 ? 1:0;
        const bool press=frame==34 || frame==85 || frame==185 || frame==290;
        const bool down=(frame>=185 && frame<209) || (frame>=290 && frame<314);
        const int direction=frame>=147 && frame<174 ? -1:frame>=218 && frame<269 ? 1:arrow;
        assert(!s.Tick(1./Hz,direction,arrow,press,press || down,frame==125,false,false,[]{return true;}));
        if (frame==44) {assert(s.Mismatch && s.Index==1); shot("bill_wrong");}
        if (frame==100) {assert(s.Step==Slip::Phase::Pass); shot("bill_match");}
        if (frame==140) {assert(s.Reverse() && s.Angle==0.); shot("bill_neutral");}
        if (frame==191) {assert(s.Lit()==1 && s.Progress>0); shot("bill_left");}
        if (frame==320) {assert(s.Step==Slip::Phase::Proof); shot("bill_proof");}
        const bool exportFrame=w==1280 && std::getenv("P35_WAYBILL_CLIP");
        shot(exportFrame ? "bill"+std::to_string(frame):"");
    }
    assert(s.Tick(1./Hz,0,false,true,true,false,false,false,[]{return false;}));
    assert(s.Copied && !s.Open());
    s={};
    for (int count:{0,2,7,-1})
    {
        APosadkaMode loaded;
        auto& images=loaded.WaybillFrames;
        images.count=count<0 ? 2:count;
        images.items[0].value.index=5;
        images.items[1].value.index=6;
        if (count<0) images.items[1].enabled=false;
        APosadkaHud hud(w,h,count==2 ? "bill_square":"");
        hud.forms=true;
        const float width=w/hud.Unit,height=h/hud.Unit;
        const float right=.5f*(width+std::min(width,2.39f*height));
        const float top=std::max(66.f,(height-width/2.39f)*.5f+8.f);
        assert(top+338<=height-32-146);
        hud.DrawWaybillProof(loaded,right,top);
        assert(hud.photos.size()==(count==2 ? 2u:0u));
        if (count!=2) hud.expect("Гром    ·    киоск    /    00:12    ·    Х 713");
    }
}
