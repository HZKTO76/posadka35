// №28. Те же реальные Start/Update/Stop, другой реквизит и история.
// Оба исхода считают первую долю. Во втором пропускаем ответную.
static void RunDawn(int Hz,int Route,int Outcome)
{
    using PosadkaDawn::Phase;
    APosadkaMode M(false);
    const bool Ticking=M.Car->Ticking=Outcome==0;
    auto& N=M.Motel;
    N=DawnReview::Start(Route);
    auto& V=N.Trip;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Camera=M.StarletEye;
    const auto* Pack=Parts[Story::Reception];
    const auto* Bird=Parts[Story::Bird];
    assert(Pack->Triangles==PosadkaDawn::Parcel::Pack(Route).Indices.size()/3);
    assert(M.StarletRoom->Cast.size()==2 && M.StarletReturn.Get()==M.Car && M.StarletCar.Get()==M.Car);
    assert(M.bStarletPaused==Ticking && M.User.Cuts==1);
    const float Initial=Lights[5]->Power;
    assert(std::abs(Initial-517.5f)<.001f);
    float LastFlux=Initial;
    double BirdHeight=79.8;
    unsigned long long Seen=0;
    int Frames=0;
    for (;;)
    {
        Seen|=Verify(M);
        assert(M.StarletParts==Parts && M.StarletLights==Lights && M.StarletEye==Camera);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(Near(M.StarletPatient->Location,{0.,0.,-25.}) && Near(M.StarletFriend->Location,{-97.,-19.,0.}));
        assert(Near(Pack->Location,{112.,49.,76.02}) && Pack->Rotation.Yaw==0.);
        for (int I=0;I<Story::Parts;++I)
            assert(Parts[I]->Visible==(I==Story::Reception || I==Story::Suite || I==Story::Memo ||
                                      (I==Story::Bird && V.Now>=Phase::Bird)));
        if (Bird->Visible)
        {
            // Птица опускается один раз. T сбрасывается при каждой смене реплики.
            const auto P=Bird->Location;
            assert(P.X==104. && P.Y==14. && P.Z>=76. && P.Z<=BirdHeight && Bird->Rotation.Yaw==-21.);
            if (V.Now!=Phase::Bird || V.T>=.24) assert(P.Z==76.);
            BirdHeight=P.Z;
        }
        int Active=0;
        for (const auto* L:Lights) Active+=L->Visible && L->Power>0.f;
        assert(Active==5 && Lights[5]->Power>=LastFlux && Lights[5]->Power<=697.501f);
        LastFlux=Lights[5]->Power;
        if (V.Ready()) break;
        assert(Frames<Hz*DawnReview::Ticks/120);
        const int Last=M.StarletCut,Cuts=M.User.Cuts;
        DawnReview::Next(N,Frames*(120/Hz),Hz,Outcome);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Last!=M.StarletCut));
        ++Frames;
    }
    assert(Frames==24*Hz && V.Route==Route && V.Notes==2-Outcome && !V.Silent);
    assert(V.Missed==bool(Outcome) && V.Duet()==!Outcome);
    assert(Seen==((Outcome ? 0xfffull:0x1fffull)<<20) && M.User.Cuts==13-Outcome);
    assert(std::abs(LastFlux-697.5f)<.001f && BirdHeight==76.);
    std::printf("%d,%d,%d,%d,%d,%d,%09llx,%zu,%.1f,%.1f\n",
        Hz,Route,V.Notes,V.Duet(),Frames,M.User.Cuts,Seen,Pack->Triangles,Initial,LastFlux);

    // Повтор оставляет ту же посылку и тех же героев. Камера и свет в начале сцены.
    V.Room();
    N.T=N.Clock=0.;
    assert(M.UpdateStarlet() && Verify(M)==(1ull<<31));
    assert(M.StarletParts==Parts && M.StarletEye==Camera && !Bird->Visible && Lights[5]->Power==Initial);
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1 && !V.Notes && !V.Missed);
    const int Cuts=M.User.Cuts;
    M.StopStarlet();
    assert(M.User.View==M.Car && M.User.Cuts==Cuts+1);
    Restored(M,Ticking);
    assert(M.DawnStops==1);
}

static int DawnCases()
{
    Failures(true);
    // До прибытия, пешком, в движении или с битым номером доставки съёмку не начинать.
    for (int I=0;I<5;++I)
    {
        APosadkaMode M(I==0);
        M.Motel=DawnReview::Start(1);
        auto& V=M.Motel.Trip;
        if (I==1) M.Suitable=false;
        if (I==2) V.Cut(PosadkaDawn::Phase::Home);
        if (I==3) V.Route=0;
        if (I==4) V.Route=5;
        assert(!M.StartStarlet() && M.Stage.Rooms.empty() && M.Stage.Cameras.empty());
        M.StopStarlet();
        assert(M.User.View==M.User.Pawn && !M.User.Cuts);
        Restored(M,true);
    }
    std::puts("hz,route,notes,duet,frames,cuts,shot_mask_hex,pack_triangles,window_start_lm,window_end_lm");
    for (int Hz:{30,60,120}) for (int Route=1;Route<=4;++Route) for (int Outcome:{0,1})
        RunDawn(Hz,Route,Outcome);
    return 0;
}
