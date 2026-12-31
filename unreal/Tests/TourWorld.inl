// №62. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace TourWorld
{
namespace X=PosadkaTour;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=TourReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<18;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Tour={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Stamp;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Tour={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Cell]->Alive=false;
            if (Fail==14) M.StarletParts[X::Stamp]->Alive=false;
            if (Fail==15) M.StarletLights[1]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.TourStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
    // SpawnActorDeferred есть у Каспера, в ресторане работают только два героя.
    // Обе ошибки создания гостя должны отпускать сцену для следующего запуска.
    for (bool Rig:{false,true})
    {
        APosadkaMode M(false);
        WarmWorld::Setup(M);
        M.Stage.FailGuest=!Rig;M.Stage.FailRig=Rig;
        assert(!M.StartStarlet());
        M.StopStarlet();Restored(M,true);
        assert(M.WarmStops==1 && !M.TourStops);
        Setup(M,3);
        assert(M.StartStarlet());
        Verify(M);
        M.StopStarlet();Restored(M,true);
        assert(M.WarmStops==1 && M.TourStops==1);
    }
}
static void Reopen()
{
    for (int Plan:{1,2,3}) for (int Slip:{0,1,2})
    {
        APosadkaMode M(false);
        Setup(M,Plan);
        auto& V=M.Motel.Tour;
        V.Begin(TourReview::Book(Plan),{Plan==2 ? 3:7,Plan,Slip,true});
        assert(V.Now==(Slip==0 ? V.Answer():Slip==1 ? X::Phase::Torn:X::Phase::Lost));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.StarletParts[X::Imprint]->Visible==(Slip==1));
        assert(M.StarletParts[X::Smudge]->Visible==(Slip==2));
        assert(M.StarletParts[X::Booking]->Visible==(!Slip || Plan!=3));
        M.StopStarlet();Restored(M,true);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Tour;
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Props.Num()==X::Total && Lights.Num()==4 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    double Last=77.08;
    int Hits=0;
    for (int I=0;I<TourReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(M.StarletPatient->Location.Y<0. && M.StarletFriend->Location.Y>0.);
        assert(!N.Lobby() && !M.TourStops);
        for (int J=0;J<4;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (V.Now==X::Phase::Joint && V.Part()==2)
            assert(!Props[X::Booking]->Visible && M.StarletCut==406);
        if (Plan!=3 || I*120/Hz<4536) assert(Props[X::Booking]->Visible);
        else assert(!Props[X::Booking]->Visible);
        assert(Props[X::Imprint]->Visible==(V.Slip==1));
        assert(Props[X::Smudge]->Visible==(V.Slip==2));
        const auto P=Props[X::Stamp]->Location;
        assert(P.X==50. && P.Y==62. && P.Z>=74.07999 && P.Z<=77.08001);
        assert(std::abs(P.Z-Last)*Hz<=15.01);
        if (V.OnBeat()) assert(std::abs(P.Z-74.08)<.00001);
        if (V.Now!=X::Phase::Stamp) assert(std::abs(P.Z-77.08)<.00001);
        else if (std::abs(V.T-X::Take::Beat)<.00001) ++Hits;
        Last=P.Z;
        Seen|=Verify(M);
        TourReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(V.Ready() && V.Pick==Plan && V.Found && V.Seen==(Plan==2 ? 3:7));
    assert(Hits==1 && V.Slip==(Plan==2 ? 2:1));
    std::printf("%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,TourReview::Length*Hz,M.User.Cuts,V.Pick,V.Slip,Seen);
    // Повтор и смена решения снимают штамп, не пересоздавая весь ресторан.
    V.Advance(1./Hz,0,false,true);
    N.T=V.T;N.Clock=V.Clock;
    assert(V.Now==X::Phase::Decide && !V.Pick && !V.Slip && V.Found);
    assert(M.UpdateStarlet() && Props[X::Booking]->Visible && !Props[X::Imprint]->Visible && !Props[X::Smudge]->Visible);
    Verify(M);
    N=Start;assert(M.UpdateStarlet() && M.StarletParts==Props);Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.TourStops==1 && !M.SuiteStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int TourCases()
{
    TourWorld::Reject();
    TourWorld::Reopen();
    std::puts("hz,plan,frames,cuts,pick,slip,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=TourWorld::Run(Hz,Plan);
        assert(Seen==0x3ffff);
    }
    return 0;
}
