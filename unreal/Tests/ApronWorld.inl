// №73. Переходы камер и возврат к игре, с подменой объектов UE.
namespace ApronWorld
{
namespace X=PosadkaApron;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=ApronReview::Start(1);
        if (Fail==1) M.Motel.Apron={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Desk;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Apron={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Pointer]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.ApronStops==1 && !M.MeetStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    N=ApronReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Held=0,Heard=0,Marked=0,Bursts=0;
    bool LastFlash=false;
    double LastPitch=-90.;
    for (int I=0;I<ApronReview::Length*Hz;++I)
    {
        const auto& V=N.Apron;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && !M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.ApronStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Pointer]->Visible && Parts[X::Pointer]->Rotation.Yaw==90.);
        const double Pitch=Parts[X::Pointer]->Rotation.Pitch;
        assert(Pitch>=-180. && Pitch<=0. && std::abs(Pitch-LastPitch)*Hz<=301.);
        LastPitch=Pitch;
        if (V.Guided) assert(V.Right() && Pitch==(V.Side==1 ? -180.:0.));
        if (V.Now==X::Phase::Turn) ++Held;
        if (V.Window()) ++Heard;
        assert(Parts[X::Button]->Visible && Parts[X::Button]->Location.Z<=104.71);
        assert(Parts[X::Lamp]->Visible==V.Window());
        assert(Parts[X::GuideLamp]->Visible==(V.Side!=0 && V.Right() && (V.Now!=X::Phase::Turn || V.T>=.98)));
        const bool Lit=Lights[7]->Power>0.;
        if (Lit)
        {
            if (!LastFlash) ++Bursts;
            ++Marked;
            assert(V.Now==X::Phase::Call && V.Part()==1 && V.T>2.71 && V.T<3.131);
        }
        LastFlash=Lit;
        Seen|=Verify(M);
        ApronReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Apron.Ready() && N.Apron.Pick==ApronReview::Pick(Plan));
    assert(N.Apron.Mute==(Plan%2 ? 1:2) && N.Apron.Guided && N.Apron.WasWrong==(Plan==4));
    assert(Heard>=Hz/3 && Held*5==(Plan==4 ? 12:6)*Hz && Bursts==3 && Marked>=Hz/4);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,ApronReview::Length*Hz,M.User.Cuts,Held,Heard,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Parts[X::Pointer]->Rotation.Pitch==-90. && !Parts[X::Lamp]->Visible && Lights[7]->Power==0.);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.ApronStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int ApronCases()
{
    ApronWorld::Reject();
    std::puts("hz,plan,frames,cuts,turn_frames,window_frames,flash_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=ApronWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<16)-1);
    }
    return 0;
}
