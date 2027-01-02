// №37. Жизненный цикл сцены, три персонажа и непрерывность после повторов.
// Модель Каспера заменена наблюдателем вызовов. Скиннинг проверяет WarmKasper.cpp.
#include "WarmReview.h"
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

static void ReelCases(int Hz,int Slot)
{
    UPosadkaHero::Wardrobe=Slot;
    namespace X=PosadkaWarm;
    using P=X::Phase;
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=WarmReview::Start(1);
    auto& V=N.Warm;
    assert(M.StartStarlet());
    const auto* Lens=M.StarletEye;
    const auto* U=M.StarletFriend;
    assert(M.StarletPatient->Outfit==0 && U->Outfit==Slot);
    UPosadkaHero::Wardrobe=0;
    const auto* Guest=M.WarmGuest;
    unsigned long long Seen=0;
    int Moving=0,Frames=0,Notices=0,Lifted=0,Rotated=0;
    bool Full=false;
    while (V.Now!=P::Wait)
    {
        assert(U->Outfit==Slot);
        assert(++Frames<Hz*43 && U==M.StarletFriend && Lens==M.StarletEye && Guest==M.WarmGuest);
        const int Cut=M.StarletCut,Calls=M.User.Cuts;
        V.Advance(1./Hz,V.Now==P::Edit ? 3:0,V.Now==P::Choose);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && M.User.Cuts==Calls+int(Cut!=M.StarletCut));
        if (!V.Filming()) continue;
        Seen|=Verify(M);
        const auto& Props=M.StarletParts;
        assert(Props[X::Interior]->Visible==(V.Now==P::Watch));
        assert(!Props[X::Bill]->Visible && !Props[X::Bronze]->Visible);
        for (const int Piece:{X::Fob,X::Blade})
            assert(Props[Piece]->Visible==(V.Now<=P::Call));
        if (V.Now==P::Call)
        {
            const auto F=Props[X::Fob]->Location;
            const auto Key=Props[X::Blade]->Location;
            const auto Joint=X::KeyMotion::Rotate(X::KeyMotion::Pivot,float(Props[X::Fob]->Rotation.Yaw-90.));
            assert(Props[X::Fob]->Rotation.Yaw==Props[X::Blade]->Rotation.Yaw);
            assert(Near(Key,F+FVector{Joint.X,Joint.Y,Joint.Z}));
            if (V.T<=X::KeyMotion::Off) assert(Near(F,FVector{18.,-56.,X::KeyMotion::OnTable.Z}));
            if (V.T>=2.5) assert(F.Z>112. && Props[X::Blade]->Rotation.Pitch>60.);
            Lifted+=F.Z>103.03;
            Rotated+=Props[X::Blade]->Rotation.Pitch>1.;
        }
        if (V.Now==P::Unbox)
        {
            const double D=X::Slide(V);
            assert(D>=0. && D<=12. && Props[X::Basket]->Visible);
            Moving+=D>0. && D<12.;
            Full|=D==12.;
        }
        if (V.Now==P::Watch)
        {
            assert(!Props[X::Kiosk]->Visible && !Props[X::Mobile]->Visible);
            Notices+=*V.Who()!=0;
            assert(!V.KasperSpeaks() && V.Speaker()==X::Voice::None);
        }
    }
    assert(Lifted>Hz && Rotated>Hz && Rotated<Lifted);
    assert(V.Pick==3 && Seen==((1ull<<14)-1)*8192 && Full && Moving>Hz && Notices>2*Hz);
    assert(M.StarletParts[X::Kiosk]->Visible && !M.StarletParts[X::Interior]->Visible);
    Verify(M);
    // Прокрутить до поднятого ключа, повторить с того же актёра,
    // затем ещё раз выйти на тот же кадр. Никакой накопленной фазы.
    const auto PoseAt=[&](P Phase,double T)
    {
        V.Cut(Phase);
        V.T=N.T=T;
        assert(M.UpdateStarlet());
        Verify(M);
    };
    const auto* Fob=M.StarletParts[X::Fob];
    const auto* Blade=M.StarletParts[X::Blade];
    const double At=std::floor(2.572*Hz)/Hz;
    PoseAt(P::Call,At);
    const auto Raised=Blade->Location;
    const auto Pitch=Blade->Rotation.Pitch;
    assert(Fob->Location.Z>115. && Pitch>60.);
    N=WarmReview::Start(1);
    assert(M.UpdateStarlet() && !Fob->Visible && !Blade->Visible);
    PoseAt(P::Greeting,0.);
    assert(Fob->Visible && Blade->Visible && !Blade->Rotation.Pitch);
    assert(Near(Fob->Location,FVector{18.,-56.,X::KeyMotion::OnTable.Z}));
    PoseAt(P::Call,At);
    assert(Near(Blade->Location,Raised) && Blade->Rotation.Pitch==Pitch);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.WarmStops==1);
    std::fprintf(stderr,"Reel %d Hz frames=%d cuts=14 basket=%d chat=%d lift=%d swing=%d\n",Hz,Frames,Moving,Notices,Lifted,Rotated);
}

static int WarmCases()
{
    WarmWorld::Reject();
    std::puts("hz,order37,retry,frames,cuts,kasper_speaking_frames,marked_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        for (int Slot=0;Slot<4;++Slot) ReelCases(Hz,Slot);
        unsigned long long Seen=0;
        for (int Pick:{1,2,3}) for (bool Retry:{false,true}) Seen|=WarmWorld::Run(Pick,Hz,Retry);
        assert(Seen==0x1fffu);
    }
    return 0;
}
