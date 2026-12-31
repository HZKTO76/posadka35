// №44. Обе роли и движущийся лоток в StartStarlet и UpdateStarlet.
namespace LatchWorld
{
namespace X=PosadkaLatch;
using P=X::Phase;
static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=LatchReview::Start(Plan);
    const auto Start=N;
    auto& V=N.Knock;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty());
    auto Previous=X::Camera(V);
    double Last=80.;
    int Slide=0,Second=0,Answer=0,Tray=0;
    unsigned long long Seen=Verify(M);
    for (int Frame=0;Frame<28*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && !M.StarletPatient->Utug && M.StarletPatient->Location.Y==-69.);
        assert(M.StarletFriend->Visible && M.StarletFriend->Utug && M.StarletFriend->Location.Y==55.);
        for (int I=0;I<Lights.Num();++I)
            assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I<2));
        const auto Shot=X::Camera(V);
        if (Shot.Cut==Previous.Cut)
            assert(std::hypot(Shot.Eye.X-Previous.Eye.X,Shot.Eye.Y-Previous.Eye.Y,Shot.Eye.Z-Previous.Eye.Z)<2.);
        Previous=Shot;
        for (int I=0;I<Props.Num();++I)
        {
            const auto* Part=Props[I];
            assert(Part->Visible && Near(Part->Location,At(X::PiecePosition(V,I))));
            assert(!Part->Rotation.Yaw && !Part->Rotation.Pitch);
        }
        const auto Location=Props[X::Tray]->Location;
        assert(Location.Y==80. && Location.Z==101. && Location.X>=44. && Location.X<=Last);
        assert((Last-Location.X)*Hz<=50.);
        if (Location.X<Last) ++Slide;
        Last=Location.X;
        if (V.Now==P::Tray)
        {
            if (V.T<.6) assert(Location.X==80.);
            if (V.T+1.e-6>=1.8) assert(std::abs(Location.X-44.)<1.e-6);
            ++Tray;
        }
        Second+=V.Now==P::Second;
        Answer+=V.Now==P::Answer;
        LatchReview::Next(N,Plan,Frame*(120/Hz),Hz);
        assert(M.UpdateStarlet());
        Seen|=Verify(M);
    }
    assert(V.Ready() && V.Pick==std::min(Plan,3) && V.Called==(Plan==1) && Last==44.);
    assert(Tray==4*Hz && Answer==6*Hz && Second==(Plan==1 ? 7*Hz/10:0));
    assert(Slide==12*Hz/10);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%03llx\n",Hz,Plan,28*Hz,M.User.Cuts,Second,Answer,Tray,Slide,Seen);
    N=Start;
    assert(M.UpdateStarlet() && !V.Pick && Props[X::Tray]->Location.X==80.);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    assert(M.LatchStops==1 && M.WallStops==1 && !M.LetterStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(false);
        M.Motel=LatchReview::Start(2);
        if (!Fail) M.Motel.Knock={};
        if (Fail==1) M.Stage.FailRoom=true;
        if (Fail==2) M.Stage.FailAt=X::Tray;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail<4) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==4) M.StarletParts[X::Tray]->Alive=false;
            if (Fail==5) M.StarletLights[4]->Alive=false;
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Knock={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Counter]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.LatchStops==1 && M.WallStops==1 && !M.LetterStops);
    }
}
}
static int LatchCases()
{
    LatchWorld::Reject();
    std::puts("hz,plan,frames,cuts,second_frames,answer_frames,tray_frames,slide_frames,cuts_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=LatchWorld::Run(Plan,Hz);
        assert(Seen==0x1ff);
    }
    return 0;
}
