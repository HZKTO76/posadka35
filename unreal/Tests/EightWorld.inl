// №57. Реальный адаптер сцены на заглушках компонентов UE.
// Проверяем оба экрана и сэмплер, в том числе смену сигнала без склейки.
namespace EightWorld
{
namespace X=PosadkaEight;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=EightReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<18;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Eight={};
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
            if (Fail==8) M.Motel.Eight={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[4]->Alive=false;
            if (Fail==14) M.StarletParts[5]->Alive=false;
            if (Fail==15) M.StarletLights[5]->Alive=false;
            if (Fail==16) M.StarletParts[19]->Alive=false;
            if (Fail==17) M.StarletLights.pop_back();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.EightStops==1 && !M.BraceStops && !M.CourtesyStops && !M.SpotStops);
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
    assert(Props.Num()==X::Set::Count && Lights.Num()==6 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Pulses=0,Signals=0,Updates=0;
    bool Lit=false;
    for (int I=0;I<EightReview::Length*Hz;++I)
    {
        const auto& V=N.Eight;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(M.StarletPatient->Location.X<37. && M.StarletFriend->Location.X>37.);
        for (int J=0;J<6;++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const bool Flash=Lights[5]->Power>0;
        if (Flash && !Lit) ++Pulses;
        Lit=Flash;
        if (Flash) assert(V.Good && V.Since>.039 && V.Since<.311);
        if (X::Stroke(V)==1.f) assert(Flash);
        for (int J=0;J<6;++J) assert(Props[J]->Visible);
        for (int J=0;J<8;++J) assert(Props[J+6]->Visible==(J<V.Total()));
        const int Cue=X::Set::Cue(V);
        Signals|=1<<Cue;
        for (int J=0;J<3;++J)
        {
            const auto* Phone=Props[14+2*J];
            const auto* Desk=Props[15+2*J];
            assert(Phone->Visible==(Cue==J+1) && Phone->Visible==Desk->Visible);
            if (Phone->Visible)
            {
                const double Slot=(J ? V.Last:V.Total())-3.5;
                assert(std::abs(Phone->Location.Y-1.37*Slot)<.0001);
                assert(std::abs(Desk->Location.Y-3.23*Slot)<.0001);
            }
        }
        Seen|=Verify(M);
        const int Cuts=M.User.Cuts,Previous=M.StarletCut;
        EightReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
        assert(M.User.Cuts==Cuts+int(Previous!=M.StarletCut));
        if (Previous==M.StarletCut && X::Set::Cue(V)!=Cue) ++Updates;
    }
    assert(Updates>0 && Signals==(Plan>=3 ? 15:7) && Pulses==(Plan>=3 ? 10:8));
    assert(N.Eight.Ready() && N.Eight.Pick==EightReview::Choice(Plan));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,EightReview::Length*Hz,M.User.Cuts,N.Eight.Pick,Pulses,Signals,Updates,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    for (int J=6;J<Props.Num();++J) assert(!Props[J]->Visible);
    assert(!Lights[5]->Power);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.EightStops==1 && !M.BraceStops && !M.ContractStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int EightCases()
{
    EightWorld::Reject();
    std::puts("hz,plan,frames,cuts,pick,pulses,signals,within_cut_updates,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=EightWorld::Run(Hz,Plan);
        assert(Seen==0x1ff);
    }
    return 0;
}
