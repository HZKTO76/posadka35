// №55. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace CourtesyWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=CourtesyReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Courtesy={};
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
            if (Fail==8) M.Motel.Courtesy={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[2]->Alive=false;
            if (Fail==14) M.StarletParts[1]->Alive=false;
            if (Fail==15) M.StarletLights[4]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.CourtesyStops==1 && !M.SpotStops && !M.SpareStops);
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
    namespace X=PosadkaCourtesy;
    assert(Props.Num()==X::Set::Count+1 && Lights.Num()==5 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Starts=0;
    for (int I=0;I<CourtesyReview::Length*Hz;++I)
    {
        const auto& V=N.Courtesy;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && M.StarletPatient->Location.Y<0.);
        for (int J=0;J<5;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (V.Now==X::Phase::Slip && !V.T) ++Starts;
        assert(Props[X::Set::Count]->Visible==X::Hand::Visible(V));
        assert(Lights[2]->Power>0.f && Lights[4]->Power>0.f);
        if (V.Now==X::Phase::Entry)
            assert(Lights[0]->Power>0 && Lights[1]->Power>0 && !Lights[3]->Power);
        if (V.Now>X::Phase::Blackout)
            assert(!Lights[0]->Power && !Lights[1]->Power && Lights[3]->Power>0);
        Seen|=Verify(M);
        CourtesyReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(Starts==(Plan>=3 ? 1:0) && N.Courtesy.Ready() && N.Courtesy.Pick==CourtesyReview::Choice(Plan));
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,CourtesyReview::Length*Hz,M.User.Cuts,N.Courtesy.Pick,Starts,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.CourtesyStops==1 && !M.ContractStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int CourtesyCases()
{
    CourtesyWorld::Reject();
    std::puts("hz,plan,frames,cuts,pick,misses,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=CourtesyWorld::Run(Hz,Plan);
        assert(Seen==0x7ff);
    }
    return 0;
}
