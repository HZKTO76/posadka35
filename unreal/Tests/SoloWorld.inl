// №63. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace SoloWorld
{
namespace X=PosadkaSolo;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=SoloReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<18;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Solo={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Guest;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Solo={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Phone]->Alive=false;
            if (Fail==14) M.StarletParts[X::Guest]->Alive=false;
            if (Fail==15) M.StarletLights[1]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.SoloStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}
static unsigned long long Recover()
{
    unsigned long long Seen=0;
    // Потеря каждого из трёх сигналов. Утюг забирает отсчёт после кнопки 1.
    for (int Hit=0;Hit<3;++Hit)
    {
        APosadkaMode M(false);
        Setup(M,3);
        auto& N=M.Motel;
        N=SoloReview::At(3,17.6+X::Take::Beat(Hit)-.45);
        auto& V=N.Solo;
        assert(V.Now==X::Phase::Live && V.Hits==Hit && M.StartStarlet());
        const auto Parts=M.StarletParts;
        const auto Change=[&](int Key)
        {
            V.Advance(.05,Key,false);
            N.T=V.T;N.Clock=V.Clock;
            assert(M.UpdateStarlet() && M.StarletParts==Parts);
            Seen|=Verify(M);
        };
        for (int J=0;J<65;++J) Change(0);
        assert(V.Now==X::Phase::Retry && M.StarletCut==432);
        Change(1);
        assert(V.Assist && !V.Shared && V.Now==X::Phase::Count);
        for (int J=0;J<585;++J) Change(0);
        assert(V.Ready() && V.Shared && V.Hits==3 && Parts[X::Channel]->Visible);
        Change(2);
        assert(V.Now==X::Phase::Choose && !Parts[X::Channel]->Visible && Parts[X::Counter]->Visible);
        M.StopStarlet();Restored(M,true);
        assert(M.SoloStops==1 && !M.TourStops);
    }
    return Seen;
}
static void Reopen()
{
    for (int Plan:{1,2,3}) for (bool Done:{false,true})
    {
        APosadkaMode M(false);
        Setup(M,Plan);
        auto& V=M.Motel.Solo;
        V.Begin(SoloReview::Book(Plan),{Plan,Done,Done && Plan!=1,false});
        assert(V.Now==(Done ? X::Phase::Verse:X::Phase::Count));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.StarletParts[X::Ticket]->Visible==(Plan!=2));
        assert(M.StarletParts[X::Channel]->Visible==(Done && Plan!=1));
        M.StopStarlet();Restored(M,true);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Solo;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Beats=0;
    double Last=54.;
    for (int I=0;I<SoloReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(M.StarletPatient->Location.Y<0. && M.StarletFriend->Location.Y>0.);
        assert(!N.Lobby() && !M.SoloStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Channel]->Visible==(I*120/Hz>=2508 && Plan!=1));
        assert(Parts[X::Ticket]->Visible==(Plan!=2));
        int Screens=0;
        for (int J=X::Counter;J<=X::Ring;++J) Screens+=Parts[J]->Visible;
        assert(Screens==1);
        assert(Parts[X::Ring]->Visible==(V.Now==X::Phase::Call || V.Ready()));
        const double Arm=Parts[X::Left]->Rotation.Pitch;
        assert(std::abs(Arm-Last)*Hz<122.);
        Last=Arm;
        if (V.Now==X::Phase::Till && std::abs(V.T-3.25)<.02)
            assert((Arm<12.)==(Plan==3));
        if (V.Now==X::Phase::Live)
        {
            assert(M.StarletCut==430);
            for (int J=0;J<3;++J) if (std::abs(V.T-X::Take::Beat(J))<.0001)
            {
                const auto Power=Lights[J==1 ? 6:5]->Power;
                assert(Power>600. && Power>Lights[J==1 ? 5:6]->Power*2.);
                ++Beats;
            }
        }
        Seen|=Verify(M);
        SoloReview::Next(N,Plan,I*120/Hz,Hz);
        const int LastCut=M.StarletCut,Counter=M.User.Cuts;
        assert(M.UpdateStarlet());
        assert(M.User.Cuts==Counter+int(LastCut!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Plan && V.Hits==3 && V.Shared==(Plan!=1) && Beats==3);
    std::printf("%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,SoloReview::Length*Hz,M.User.Cuts,V.Pick,V.Shared,Seen);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.SoloStops==1 && !M.TourStops);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int SoloCases()
{
    SoloWorld::Reject();
    SoloWorld::Reopen();
    const auto Retry=SoloWorld::Recover();
    std::puts("hz,plan,frames,cuts,pick,shared,shots_hex");
    for (int Hz:{30,60,120})
    {
        auto Seen=Retry;
        for (int Plan:{1,2,3}) Seen|=SoloWorld::Run(Hz,Plan);
        assert(Seen==0x1fffff);
    }
    return 0;
}
