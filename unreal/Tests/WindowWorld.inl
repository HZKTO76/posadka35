// №50. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace WindowWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=WindowReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Window={};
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
            if (Fail==8) M.Motel.Window={};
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
        assert(M.WindowStops==1 && !M.SpotStops && !M.SpareStops);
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
    namespace X=PosadkaWindow;
    assert(Props.Num()==X::Total && Lights.Num()==5 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Shifts=0;
    bool Moving=false;
    double Last=X::Place(N.Window,X::Slider).X;
    for (int I=0;I<40*Hz;++I)
    {
        const auto& V=N.Window;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && M.StarletPatient->Location.Y<0.);
        for (const auto* Part:Props) assert(Part->Visible);
        for (int J=0;J<5;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const double Xpos=X::Place(V,X::Slider).X;
        assert(std::abs(Xpos-Last)*Hz<38. && Xpos>=55. && Xpos<=67.);
        if (V.Moving() && !Moving) ++Shifts;
        Last=Xpos;Moving=V.Moving();
        if (I==13*Hz) assert(V.Now==X::Phase::Wrong && !V.Checked);
        if (I==19*Hz) assert(V.Now==X::Phase::Proof && V.Row==V.Target());
        Seen|=Verify(M);
        WindowReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(Shifts==(Plan==1 ? 2:1) && N.Window.Ready() && N.Window.Pick==Plan);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,40*Hz,M.User.Cuts,N.Window.TicketNo(),Shifts,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.WindowStops==1 && !M.ContractStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int WindowCases()
{
    WindowWorld::Reject();
    std::puts("hz,plan,frames,cuts,number,shifts,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) Seen|=WindowWorld::Run(Hz,Plan);
        assert(Seen==0xffff);
    }
    return 0;
}
