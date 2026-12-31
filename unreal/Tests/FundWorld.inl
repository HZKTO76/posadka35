// №59. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace FundWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=FundReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Pool={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=2;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Pool={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[3]->Alive=false;
            if (Fail==14) M.StarletParts[1]->Alive=false;
            if (Fail==15) M.StarletLights[4]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.FundStops==1 && !M.AdvanceStops && !M.SpotStops && !M.SpareStops);
        if (Fail==6) assert(M.User.View==&M.Other);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    namespace X=PosadkaFund;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    double Last=32.;
    for (int I=0;I<FundReview::Length*Hz;++I)
    {
        const auto& V=N.Pool;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && M.StarletPatient->Location.Y<0.);
        for (int J=0;J<5;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const bool Charged=V.Now==X::Phase::Review || (V.Now==X::Phase::Answer && V.T+1.e-6>=.68);
        for (int J=X::Save;J<=X::Share;++J)
            assert(Props[J]->Visible==(J==X::Save+(Charged ? Plan-1:0)));
        const auto Y=Props[X::Key]->Location.Y;
        assert(std::abs(Y-Props[X::Ledger]->Location.Y)<.001);
        assert(std::abs(Y-Last)*Hz<15.01 && (Y-Last)*(Plan==1 ? 1.:-1.)>=-.0001);
        if (V.Now==X::Phase::Review) assert(std::abs(Y-(Plan==1 ? 44.:23.))<.001);
        else if (V.Now!=X::Phase::Answer || V.T<=2.4) assert(std::abs(Y-32.)<.001);
        Last=Y;
        Seen|=Verify(M);
        FundReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Pool.Ready() && N.Pool.Pick==Plan);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,FundReview::Length*Hz,M.User.Cuts,N.Pool.Pick,N.Pool.Amount(),Seen);
    // Вернуться от согласованной суммы к выбору без повторной загрузки.
    N.Pool.Advance(1./Hz,1,false,false);
    assert(N.Pool.Now==X::Phase::Choose && !N.Pool.Pick && M.UpdateStarlet());
    assert(Props[X::Save]->Visible && !Props[X::Club]->Visible && !Props[X::Share]->Visible);
    assert(Props[X::Key]->Location.Y==32. && Props[X::Ledger]->Location.Y==32.);
    Verify(M);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.FundStops==1 && !M.ContractStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int FundCases()
{
    FundWorld::Reject();
    std::puts("hz,plan,frames,cuts,pick,dollars,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=FundWorld::Run(Hz,Plan);
        assert(Seen==0x7ff);
    }
    return 0;
}
