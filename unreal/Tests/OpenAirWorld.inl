// №48. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace OpenAirWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=OpenAirReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Concert={};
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
            if (Fail==8) M.Motel.Concert={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[3]->Alive=false;
            if (Fail==14) M.StarletParts[1]->Alive=false;
            if (Fail==15) M.StarletLights[5]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.ConcertStops==1 && !M.SpotStops && !M.SpareStops);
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
    assert(Props.Num()==5 && Lights.Num()==7 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Pulses=0;
    for (int I=0;I<36*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Location.Y==-66. && M.StarletFriend->Location.Y==66.);
        assert(Props[0]->Visible && Props[1]->Visible && Props[2]->Visible==(Plan!=2));
        assert(Props[3]->Visible==(Plan!=2) && Props[4]->Visible==(Plan==3));
        for (int J=0;J<7;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (N.Concert.Now==PosadkaOpenAir::Phase::Answer && Lights[5]->Power==Story::Summer[5].Flux) ++Pulses;
        Seen|=Verify(M);
        OpenAirReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(Pulses==3 && N.Concert.Ready() && N.Concert.Hits==3);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,36*Hz,M.User.Cuts,1+(Plan!=2),Pulses,N.Concert.Deal,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.ConcertStops==1 && !M.SpareStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int OpenAirCases()
{
    OpenAirWorld::Reject();
    std::puts("hz,plan,frames,cuts,mics,pulses,deal,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=OpenAirWorld::Run(Hz,Plan);
        assert(Seen==0xfff);
    }
    return 0;
}
