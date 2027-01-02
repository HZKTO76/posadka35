// №51. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace StudioWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=StudioReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Studio={};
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
            if (Fail==8) M.Motel.Studio={};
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
        assert(M.StudioStops==1 && !M.SpotStops && !M.SpareStops);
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
    namespace X=PosadkaStudio;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Starts=0;
    double Last[2]{};
    for (int I=0;I<StudioReview::Length*Hz;++I)
    {
        const auto& V=N.Studio;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && M.StarletPatient->Location.Y<0.);
        for (int J=0;J<5;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Props[X::Phones]->Visible && M.StudioSetReady());
        if (V.Passing() && X::Handoff::Time(V)>1.27 && X::Handoff::Time(V)<1.34)
        {
            auto* Phones=Props[X::Phones];
            const auto Actual=Phones->Location;
            Phones->Location.Z=106.30;assert(!M.StudioSetReady());
            Phones->Location=Actual;Phones->Visible=false;assert(!M.StudioSetReady());
            Phones->Visible=true;assert(M.StudioSetReady());
        }
        assert(Props[X::Card]->Visible==(V.Pick>0 && V.Pick!=2));
        assert(Props[X::Solo]->Visible==(V.Pick==2 || V.Now==X::Phase::Choose));
        for (int J:{0,1})
        {
            const double F=V.Fader(J!=0);
            assert(0.<=F && F<=1. && std::abs(F-Last[J])*Hz<2.74);
            if (F && !Last[J]) ++Starts;
            Last[J]=F;
        }
        Seen|=Verify(M);
        StudioReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(Starts==4 && N.Studio.Ready() && N.Studio.Pick==Plan);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,StudioReview::Length*Hz,M.User.Cuts,N.Studio.Pick,Starts,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.StudioStops==1 && !M.ContractStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int StudioCases()
{
    StudioWorld::Reject();
    std::puts("hz,plan,frames,cuts,pick,faders,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=StudioWorld::Run(Hz,Plan);
        assert(Seen==0xffff);
    }
    return 0;
}
