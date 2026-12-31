// №49. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace ContractWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=ContractReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Contract={};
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
            if (Fail==8) M.Motel.Contract={};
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
        assert(M.ContractStops==1 && !M.SpotStops && !M.SpareStops);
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
    namespace X=PosadkaContract;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Seals=0;
    for (int I=0;I<41*Hz;++I)
    {
        const auto& V=N.Contract;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible==(Plan!=2 && 2*I>=61*Hz));
        assert(M.StarletFriend->Visible && Props[X::Phone]->Visible==(Plan!=2));
        assert(Props[X::Ink]->Visible==(Plan!=2 && 2*I>=45*Hz));
        assert(Props[X::FirstSign]->Visible==(I>=33*Hz));
        assert(Props[X::SecondSign]->Visible==(Plan!=2 && I>=35*Hz));
        for (int J=0;J<5;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (2*I==45*Hz)
        {
            const auto Z=X::Place(V,X::Press).Z;
            assert(std::abs(Z-(Plan==2 ? 96.:96.08))<1.e-5);
            if (Plan!=2) assert(std::abs(X::Place(V,X::Ink).X-75.)<1.e-5);
            ++Seals;
        }
        Seen|=Verify(M);
        ContractReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(Seals==1 && N.Contract.Ready() && N.Contract.Pick==Plan);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,41*Hz,M.User.Cuts,1+(Plan!=2),N.Contract.Stamped,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Props[X::Ink]->Visible && !Props[X::FirstSign]->Visible && !Props[X::SecondSign]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.ContractStops==1 && !M.SpareStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int ContractCases()
{
    ContractWorld::Reject();
    std::puts("hz,plan,frames,cuts,signatures,stamp,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=ContractWorld::Run(Hz,Plan);
        assert(Seen==0xffff);
    }
    return 0;
}
