// №30. Реальные меши и сигналы из выступления, заглушки только на границе UE.
namespace DelightsWorld
{
namespace D=PosadkaDelights;

static void CheckSet(const APosadkaMode& M)
{
    static const size_t Counts[]{
        D::Set::Room().Indices.size()/3,D::Set::Desk().Indices.size()/3,D::Set::Packet().Indices.size()/3,
        D::Set::Lera().Indices.size()/3,D::Set::Fan(false).Indices.size()/3,D::Set::Fan(true).Indices.size()/3};
    assert(M.StarletParts.Num()==D::Total && M.StarletLights.Num()==10);
    assert(M.StarletRoom->Cast.size()==2 && M.StarletFriend->Visible && !M.StarletPatient->Visible);
    assert(M.StarletPatient->Stamp<0. && Near(M.StarletFriend->Location,{}));
    for (int I=0;I<D::Total;++I)
    {
        const auto* P=M.StarletParts[I];
        assert(P->Owner==M.StarletRoom && P->Registered && P->Visible && P->Triangles==Counts[I]);
    }
}

static void Stop(APosadkaMode& M,bool Ticking)
{
    const int Cuts=M.User.Cuts;
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.User.Cuts==Cuts+1);
    Restored(M,Ticking);
    assert(M.DelightsStops==1 && !M.StepsStops && !M.DawnStops);
}

static void Run(int Hz,int Mix,bool Foot)
{
    APosadkaMode M(Foot);
    const bool Ticking=M.Car->Ticking=!Foot;
    auto& N=M.Motel;
    N=DelightsReview::Start(Mix);
    assert(M.StartStarlet() && !M.StartStarlet());
    assert(M.bStarletPaused==Ticking && M.User.Cuts==1);
    assert(M.StarletCar.Get()==M.Car && M.StarletReturn.Get()==M.User.Pawn);
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Actor=M.StarletFriend;
    CheckSet(M);
    int Shadows=0;
    size_t Triangles=0;
    for (const auto* Lamp:Lights) Shadows+=Lamp->Shadows;
    for (const auto* P:Parts) Triangles+=P->Triangles;
    assert(Shadows==2);
    int Frames=0,Held=0,Flashes=0;
    unsigned long long Shots=0;
    FVector Last{55.,10.,104.};
    bool Lit=false;
    for (int I=0;;I+=120/Hz)
    {
        Shots|=Verify(M);
        assert(M.StarletParts==Parts && M.StarletLights==Lights && M.StarletEye==Eye);
        assert(M.StarletFriend==Actor && Actor->Visible && Actor->Stamp==N.Show.Clock);
        assert(!M.StarletPatient->Visible && M.StarletPatient->Stamp<0.);
        for (const auto* P:Parts) assert(P->Visible && P->Registered && P->Alive);
        for (const auto* Lamp:Lights) assert(Lamp->Visible && Lamp->Registered && Lamp->Power>0.f);
        const auto Here=Parts[D::Envelope]->Location;
        assert(Here.Z==104. && Here.X>=44. && Here.X<=55. && Here.Y>=4. && Here.Y<=25.);
        assert((Here-Last).SizeSquared()*Hz*Hz<42.*42.);
        Last=Here;
        Held+=D::Hand(N.Show).Touch==1.;
        if (N.Show.Now==D::Phase::Choose) assert(Near(Here,{44.,25.,104.}));
        if (N.Show.Now==D::Phase::Show)
        {
            // Свет откликается на каждую из шести долей даже внутри одного плана.
            const bool Bright=Lights[9]->Power>2000.f;
            if (Bright && !Lit) ++Flashes;
            Lit=Bright;
        }
        if (I==DelightsReview::Ticks) break;
        const int Cut=M.StarletCut,Cuts=M.User.Cuts;
        DelightsReview::Next(N,I,Hz,Mix);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Cut!=M.StarletCut));
        ++Frames;
    }
    const auto& V=N.Show;
    assert(V.Review() && V.Mix==Mix && V.Choice==Mix && V.Hits==63 && Flashes==6);
    assert(Frames==27*Hz && Held>3*Hz && M.User.Cuts==13);
    assert(Shots==(Mix==3 ? 0x37ff000000000000ull:0x3bff000000000000ull));
    assert(Near(Last,Mix==1 ? FVector{54.,4.,104.}:FVector{44.,25.,104.}));
    const int Cuts=M.User.Cuts,Choice=V.Choice;
    const unsigned Hits=V.Hits;
    // Полный повтор без пересоздания объектов или остаточного состояния кассы.
    N=DelightsReview::Start(Mix);
    assert(M.UpdateStarlet() && Verify(M)==(1ull<<48) && !V.Hits && !V.Choice);
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1 && M.StarletEye==Eye);
    assert(Parts==M.StarletParts && Lights==M.StarletLights && Actor->Stamp==0.);
    assert(Near(Parts[D::Envelope]->Location,{55.,10.,104.}));
    Stop(M,Ticking);
    std::printf("%d,%d,%d,%u,%d,%d,%d,%016llx,%d,%d,%d,%zu,%.2f,%.2f,%d,%d\n",
        Hz,Foot,Mix,Hits,Choice,Frames,Cuts,Shots,Parts.Num(),Lights.Num(),Shadows,Triangles,Last.X,Last.Y,Held,M.DelightsStops);
}

static void Replay(int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=DelightsReview::At(1,18*120);
    auto& V=N.Show;
    assert(V.Now==D::Phase::Choose && M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Envelope=Parts[D::Envelope];
    assert(Near(Envelope->Location,{44.,25.,104.}));
    for (int I=0;I<Hz*10;++I)
    {
        const auto Last=Envelope->Location;
        V.Advance(1./Hz,{I==0,0});
        N.T=V.T;N.Clock=V.Clock;
        assert(V.Replay && !V.Hits && !V.Tried && M.UpdateStarlet());
        Verify(M);
        assert(Parts==M.StarletParts && Lights==M.StarletLights);
        const auto Here=Envelope->Location;
        assert((Here-Last).SizeSquared()*Hz*Hz<42.*42.);
        if (I>=Hz && I<8*Hz) assert(Near(Here,{55.,10.,104.}));
    }
    assert(V.Now==D::Phase::Choose && Near(Envelope->Location,{44.,25.,104.}));
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1);
    Stop(M,true);
}

static void Interruptions()
{
    Failures(false,false,true);
    for (int I=0;I<D::Total;++I)
    {
        APosadkaMode M;
        M.Motel=DelightsReview::Start(1);
        M.Stage.FailAt=I;
        assert(!M.StartStarlet());
        M.StopStarlet();
        assert(M.DelightsStops==1 && M.User.View==M.User.Pawn);
        Restored(M,true);
    }
    for (int At:{1,4,8,12,17,18,20,23,26})
    {
        APosadkaMode M(At%2!=0);
        M.Motel=DelightsReview::At(1,At*120);
        assert(M.StartStarlet());
        Verify(M);
        Stop(M,true);
    }
    APosadkaMode M(false);
    M.Motel=DelightsReview::Start(2);
    M.Motel.Show={};
    assert(!M.StartStarlet() && M.Stage.Rooms.empty());
    M.StopStarlet();
    Restored(M,true);
    M.Motel=DelightsReview::Start(2);
    assert(M.StartStarlet());
    M.StarletLights.pop_back();
    assert(!M.UpdateStarlet());
    const int Cuts=M.User.Cuts;
    M.StopStarlet(false);
    assert(Cuts==M.User.Cuts);
    Restored(M,false);
}
}

static int DelightsCases()
{
    DelightsWorld::Interruptions();
    std::puts("hz,foot,mix,hits,choice,frames,cuts,shot_mask_hex,parts,lights,shadows,triangles,envelope_x_cm,envelope_y_cm,held_frames,stops");
    for (int Hz:{30,60,120})
    {
        DelightsWorld::Replay(Hz);
        for (bool Foot:{false,true}) for (int Mix:{1,2,3}) DelightsWorld::Run(Hz,Mix,Foot);
    }
    return 0;
}
