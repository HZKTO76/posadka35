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
// Тот же вход, что в репетиции Win64. После успешного нажатия рука
// уже вытянута, с 0.27 до 2.55 с сторож поднимается на 35 см.
static void Help(int Hz)
{
    namespace X=PosadkaCourtesy;
    APosadkaMode M(false);
    auto& N=M.Motel;
    N.Number=55;N.Now=PosadkaStarlet::Step::Bed;
    auto& V=N.Courtesy;
    V.Pick=1;V.Cut(X::Phase::Help);V.Recoil=1.;
    assert(M.StartStarlet() && M.CourtesySetReady());
    auto* Glove=M.StarletParts[X::Set::Count];
    assert(Glove->Visible && Near(Glove->Location,{48.,22.,92.79}));
    const auto RejectChange=[&](auto& Value,auto Bad)
    {
        const auto Saved=Value;
        Value=Bad;
        assert(!M.CourtesySetReady());
        Value=Saved;
        assert(M.CourtesySetReady());
    };
    RejectChange(M.User.View,&M.Other);
    RejectChange(M.User.Pawn,&M.Other);
    RejectChange(M.Car->Ticking,true);
    RejectChange(M.StarletEye->Camera.Registered,false);
    RejectChange(M.StarletEye->Home.Location.X,1.);
    RejectChange(M.StarletCut,-1);
    RejectChange(M.StarletFriend->Utug,false);
    RejectChange(M.StarletPatient->Visible,false);
    RejectChange(M.StarletParts[0]->Owner,&M.Other);
    RejectChange(M.StarletParts[1]->Registered,false);
    RejectChange(M.StarletLights[3]->Visible,false);
    RejectChange(Glove->Visible,false);
    RejectChange(Glove->Location.Z,93.);
    for (int I=1;I<=8*Hz;++I)
    {
        const auto Previous=Glove->Location;
        V.Advance(1./Hz,0,false);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && M.CourtesySetReady());
        Verify(M);
        if (I<3*Hz) assert(Glove->Visible);
        if (I>3*Hz) assert(!Glove->Visible);
        if (I==Hz) RejectChange(Glove->Location,Previous);
        if (I==Hz*13/5) assert(Near(Glove->Location,{33.,22.,127.}));
        if (I==4*Hz) RejectChange(Glove->Visible,true);
        assert(V.Now==(I<8*Hz ? X::Phase::Help:X::Phase::Review));
    }
    assert(V.T==0. && M.User.Cuts==5);
    M.StopStarlet();Restored(M,true);
    assert(!M.CourtesySetReady() && M.User.View==M.Car);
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
        assert(M.CourtesySetReady()==(V.Pick==1 && (V.Now==X::Phase::Help || V.Ready())));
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
        CourtesyWorld::Help(Hz);
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=CourtesyWorld::Run(Hz,Plan);
        assert(Seen==0x7ff);
    }
    return 0;
}
