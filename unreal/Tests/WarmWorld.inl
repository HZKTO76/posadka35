// №37. Жизненный цикл сцены, три персонажа и непрерывность после повторов.
// Модель Каспера заменена наблюдателем вызовов. Скиннинг проверяет WarmKasper.cpp.
namespace WarmWorld
{
namespace W=PosadkaWarm;
using P=W::Phase;
static W::Reading Setup(APosadkaMode& M,int Pick=0)
{
    auto B=CheckoutReview::Book();
    assert(B.Record(3,true) && B.Record(1,true) && B.Record(2,true) && B.Record(1,true));
    M.Motel.Number=37;
    M.Motel.Now=Step::Bed;
    M.Motel.Warm.Begin(B,{Pick});
    assert(M.Motel.Warm.CanJoin() && M.Motel.Warm.Pick==Pick);
    return B;
}

static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M);
        if (Fail==1) M.Motel.Warm={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailGuest=true;
        if (Fail==4) M.Stage.FailRig=true;
        if (Fail==5) M.Stage.FailAt=W::Marked;
        if (Fail==6) M.Stage.FailEye=true;
        if (Fail==7) M.User.Refuse=true;
        if (Fail<8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==8) M.WarmGuest->Destroy();
            if (Fail==9) M.WarmGuest->Ready=false;
            if (Fail==10) M.StarletParts[W::Bill]->Alive=false;
            if (Fail==11) M.StarletLights[0]->Alive=false;
            if (Fail==12) M.User.View=&M.Other;
            if (Fail==13) M.Walker=&M.Foot;
            if (Fail==14) M.Motel.Warm={};
            if (Fail==15) M.StarletFriend->Utug=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.WarmStops==1 && M.User.View==(Fail==12 ? &M.Other:M.User.Pawn));
        Restored(M,true);
        assert(M.WarmStops==1);
    }
}

static unsigned long long Run(int Pick,int Hz,bool Retry)
{
    APosadkaMode M(false);
    const auto B=Setup(M);
    auto& N=M.Motel;
    auto& V=N.Warm;
    const bool Ticking=M.Car->Ticking=!Retry;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Guest=M.WarmGuest;
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==W::Total && Lights.Num()==9);
    assert(IsValid(Guest) && !Guest->Ticking && !M.SpotCars.Num());
    assert(Near(Guest->GetActorLocation(),M.StarletRoom->GetActorLocation()+FVector{W::Guest.X,W::Guest.Y,W::Guest.Z}));
    assert(Guest->Home.Rotation.Yaw==W::Guest.Yaw && !Guest->Home.Rotation.Pitch && !Guest->Home.Rotation.Roll);
    for (int I=0;I<Lights.Num();++I)
        assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I==0 || I==5));
    unsigned long long Seen=0;
    int Frames=0,Spoken=0,Marked=0;
    for (;;)
    {
        assert(Frames<30*Hz && M.WarmGuest==Guest && M.Stage.Guests.size()==1 && Guest->Alive);
        assert(Guest->Calls==Frames+1 && Guest->Last.Now==V.Now && Guest->Last.Pick==V.Pick);
        assert(Guest->Last.Clock==V.Clock && Guest->Last.T==V.T && Guest->Last.Hits==V.Hits);
        assert(M.StarletLights==Lights && M.StarletParts==Props && M.StarletEye==Eye);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        Seen|=Verify(M);
        const bool Ink=V.Now==P::Read || V.Now==P::Review;
        assert(Props[W::Bill]->Visible!=Ink && Props[W::Marked]->Visible==Ink);
        assert(Props[W::Refund]->Visible==(V.Pick==2) && Props[W::Mic]->Visible==(V.Pick==3));
        assert(Props[W::Kiosk]->Visible && Props[W::Bronze]->Visible && Props[W::Tea]->Visible && Props[W::Wrap]->Visible);
        if (Guest->Last.KasperSpeaks()) ++Spoken;
        if (Ink) ++Marked;
        ++Frames;
        if (V.Ready()) break;
        const int Cut=M.StarletCut,Count=M.User.Cuts;
        const int Choice=V.Now==P::Choose ? Pick:V.Now==P::Miss && V.T>1. ? 2:0;
        const bool Act=V.Now==P::Wait && (!Retry || V.Assist) && V.T+1.e-6>=V.Centre();
        V.Advance(1./Hz,Choice,Act);
        N.Clock=V.Clock;N.T=V.T;
        assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
    }
    assert(V.Pick==Pick && V.Assist==Retry && Spoken>9*Hz && Marked>3*Hz);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Pick,Retry,Frames,M.User.Cuts,Spoken,Marked,Seen);
    // При переигровке вместо нового актёра возвращаем старый состав на первый план.
    V.Begin(B,{});N.T=N.Clock=0.;
    assert(M.UpdateStarlet() && M.WarmGuest==Guest && M.Stage.Guests.size()==1 && Guest->Last.Now==P::Arrival);
    assert(Props[W::Bill]->Visible && !Props[W::Marked]->Visible && !Props[W::Mic]->Visible && !Props[W::Refund]->Visible);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.WarmStops==1);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    Restored(M,Ticking);
    // Восстановление сохранённого заказа пропускает вступление.
    Setup(M,Pick);
    assert(M.StartStarlet() && M.WarmGuest!=Guest && M.WarmGuest->Last.Now==P::Wait);
    assert(M.WarmGuest->Last.Pick==Pick && M.WarmGuest->Calls==1);
    Verify(M);
    M.StopStarlet();
    assert(M.WarmStops==2 && M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}
}

static int WarmCases()
{
    WarmWorld::Reject();
    std::puts("hz,order37,retry,frames,cuts,kasper_speaking_frames,marked_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Pick:{1,2,3}) for (bool Retry:{false,true}) Seen|=WarmWorld::Run(Pick,Hz,Retry);
        assert(Seen==0x1fffu);
    }
    return 0;
}
