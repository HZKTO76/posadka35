// №64. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace CinemaWorld
{
namespace X=PosadkaCinema;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=CinemaReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<18;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Cinema={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Signer;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Cinema={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Music]->Alive=false;
            if (Fail==14) M.StarletParts[X::Signer]->Alive=false;
            if (Fail==15) M.StarletLights[1]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.CinemaStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}
static unsigned long long Recover()
{
    unsigned long long Seen=0;
    // Промах на каждой дорожке. После помощи повторный промах
    // не должен потерять найденный фрагмент и положение движка.
    for (int Plan:{1,2})
    {
        APosadkaMode M(false);
        Setup(M,Plan);
        auto& N=M.Motel;
        N=CinemaReview::At(Plan,8.);
        auto& V=N.Cinema;
        assert(V.Now==X::Phase::Play && !V.Hit && M.StartStarlet());
        const auto Parts=M.StarletParts;
        const auto Change=[&](int Key=0,bool E=false)
        {
            V.Advance(.05,Key,E);
            N.T=V.T;N.Clock=V.Clock;
            assert(M.UpdateStarlet() && M.StarletParts==Parts);
            Seen|=Verify(M);
        };
        for (int I=0;I<144;++I) Change();
        assert(V.Now==X::Phase::Desk && V.Missed==V.Bit() && !V.Seen);
        Change(1);
        assert(V.Assist && V.Now==X::Phase::Play);
        for (int I=0;I<192;++I) Change();
        assert(V.Now==X::Phase::Desk && V.Seen==V.Bit() && !V.Clean && !V.Missed);
        const auto Locked=Parts[X::Signer]->Location;
        Change(0,true);
        assert(!V.Assist && V.Now==X::Phase::Play);
        for (int I=0;I<96;++I) Change();
        assert(V.Now==X::Phase::Miss && M.StarletCut==452 && !V.Missed);
        assert(Near(Locked,Parts[X::Signer]->Location));
        assert(Parts[V.Friend ? X::Mirror:X::Music]->Location.X==48.);
        for (int I=0;I<48;++I) Change();
        assert(V.Now==X::Phase::Desk && Near(Locked,Parts[X::Signer]->Location));
        M.StopStarlet();Restored(M,true);
        assert(M.CinemaStops==1 && !M.SoloStops);
    }
    return Seen;
}
static void Reopen()
{
    for (int Plan:{1,2,3}) for (bool Done:{false,true})
    {
        APosadkaMode M(false);
        Setup(M,Plan);
        auto& V=M.Motel.Cinema;
        V.Begin(CinemaReview::Book(Plan),{Done ? 3:2,Done ? 3:0,true,Done ? Plan:0,0});
        assert(V.Now==(Done ? X::Phase::Export:X::Phase::Desk));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.StarletParts[X::Stop]->Visible && M.StarletParts[X::Unit+3]->Visible &&
            M.StarletParts[X::Decimal+6]->Visible && M.StarletParts[X::Mirror]->Location.X==48.);
        M.StopStarlet();Restored(M,true);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Cinema;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Beats=0;
    for (int I=0;I<CinemaReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(M.StarletPatient->Location.Y<0. && M.StarletFriend->Location.Y>0.);
        assert(!N.Lobby() && !M.CinemaStops);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2 || J==5));
        const int D=int(X::Tape(V)*10.+.00001);
        assert(D>=0 && D<=48);
        for (int J=X::Unit;J<X::Total;++J)
            assert(Parts[J]->Visible==(J==X::Unit+D/10 || J==X::Decimal+D%10));
        assert(Parts[X::Disk]->Rotation.Pitch==-90.);
        if (V.Now==X::Phase::Play)
        {
            assert(Parts[X::Stop]->Visible==(V.Friend && V.Hit));
            if (std::abs(V.T-V.Beat())<.0001)
            {
                assert(V.Hit && (V.Friend ? M.StarletCut==451:M.StarletCut==448));
                ++Beats;
            }
            if (V.Friend && V.Hit)
                assert(!Parts[X::Glint]->Visible && D==36 && M.StarletCut==451);
        }
        Seen|=Verify(M);
        CinemaReview::Next(N,Plan,I*120/Hz,Hz);
        const int LastCut=M.StarletCut,Counter=M.User.Cuts;
        assert(M.UpdateStarlet());
        assert(M.User.Cuts==Counter+int(LastCut!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Plan && V.Seen==3 && V.Clean==3 && Beats==2);
    std::printf("%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,CinemaReview::Length*Hz,M.User.Cuts,V.Pick,V.Shared,Seen);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.CinemaStops==1 && !M.SoloStops);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int CinemaCases()
{
    CinemaWorld::Reject();
    CinemaWorld::Reopen();
    const auto Retry=CinemaWorld::Recover();
    std::puts("hz,plan,frames,cuts,pick,shared,shots_hex");
    for (int Hz:{30,60,120})
    {
        auto Seen=Retry;
        for (int Plan:{1,2,3}) Seen|=CinemaWorld::Run(Hz,Plan);
        assert(Seen==0x1fffff);
    }
    return 0;
}
