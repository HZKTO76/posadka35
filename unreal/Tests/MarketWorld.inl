// №38. Вход в ряды, самостоятельное сравнение вывесок, домофон и выход.
// Из PosadkaStarletWorld.cpp в стенд попадают все вызовы создания и очистки.
namespace MarketWorld
{
namespace X=PosadkaMarket;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=MarketReview::Start(3);
        if (Fail==1) M.Motel.Market={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Sketch;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.StarletParts[X::Recorder]->Alive=false;
            if (Fail==7) M.StarletLights[3]->Alive=false;
            if (Fail==8) M.User.View=&M.Other;
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Market={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.User.View==(Fail==8 ? &M.Other:M.User.Pawn));
        Restored(M,true);
        assert(M.MarketStops==1 && !M.WarmStops && !M.SpotStops);
    }
}

static unsigned long long Update(APosadkaMode& M)
{
    const int Cut=M.StarletCut,Count=M.User.Cuts;
    assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
    assert(!M.WarmGuest && !M.SpotCars.Num() && M.StarletFriend->Visible && M.StarletPatient->Visible);
    return Verify(M);
}

static unsigned long long Run(int Plan,bool Utug,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=MarketReview::Start(Plan,Utug);
    auto& V=N.Market;
    const bool Ticking=M.Car->Ticking=!Utug;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty());
    for (int I=0;I<Lights.Num();++I)
        assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I==3 || I==4));
    int Active=0,CopyFrames=0;
    unsigned long long Seen=Verify(M);
    for (int Frame=0;Frame<32*Hz;++Frame)
    {
        assert(V.Clue==Plan && V.Partner==Utug && M.StarletEye==Eye);
        assert(M.StarletLights==Lights && M.StarletParts==Props);
        assert(Props[X::Row]->Visible && Props[X::Counter]->Visible && Props[X::Sketch]->Visible);
        assert(Props[X::Refund]->Visible==(Plan==2));
        assert(Props[X::Recorder]->Visible==(Plan==3));
        assert(Props[X::Copy]->Visible==(Plan==2 && (V.Now==P::Deal || V.Now==P::Review)));
        if (Props[X::Copy]->Visible) ++CopyFrames;
        if (V.Window()) ++Active;
        if (V.Now==P::Inspect) assert(M.StarletCut==130+V.Focus && V.Speaker()==V.Lead());
        if (V.Now==P::Arrival && V.T>=1.2) assert(M.StarletCut==(Utug ? 125:126));
        if (V.Now==P::Request) assert(V.Speaker()==X::Voice::Utug && M.StarletCut==139);
        if (V.Now==P::Deal) assert(V.Speaker()==X::Voice::Tsarev);
        MarketReview::Next(N,Plan,Frame*(120/Hz),Hz);
        Seen|=Update(M);
    }
    assert(V.Ready() && V.Seen==7 && V.Pick==Plan && Active==3*Hz/10);
    assert(CopyFrames==(Plan==2 ? 62*Hz/10-1:0));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,Utug,32*Hz,M.User.Cuts,Active,CopyFrames,Seen);
    const auto Saved=V.Progress();
    N=MarketReview::Start(Plan,Utug);
    Update(M);
    assert(M.StarletEye==Eye && M.StarletParts==Props && !Props[X::Copy]->Visible);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.MarketStops==1);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    Restored(M,Ticking);
    // Заказ восстановлен с начала вызова, без чужой камеры и старой копии оценки.
    N=MarketReview::Start(Plan,Utug);
    V.Begin(MarketReview::Book(Plan),Saved,Utug);
    assert(M.StartStarlet() && V.Now==P::Buzzer && M.StarletCut==137 && M.StarletEye!=Eye);
    assert(!M.StarletParts[X::Copy]->Visible && V.Partner==Utug && V.Pick==Plan);
    Verify(M);
    M.StopStarlet();
    assert(M.MarketStops==2 && M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}

static unsigned long long Detour(bool Utug,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=MarketReview::Start(3,Utug);
    auto& V=N.Market;
    V.Begin(MarketReview::Book(3),{1,0},Utug);
    assert(M.StartStarlet() && V.Now==P::Search);
    unsigned long long Seen=Verify(M);
    const auto StepFrame=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        N.Clock=V.Clock;N.T=V.T;
        Seen|=Update(M);
    };
    const auto Inspect=[&](int Index)
    {
        StepFrame(Index);
        for (int I=0;I<3*Hz/5;++I) StepFrame();
        assert(V.Inspected() && V.Has(Index));
        StepFrame(0,true);
    };
    Inspect(Utug ? 1:3);
    assert(V.Now==P::Wrong && V.Speaker()==V.Friend() && M.StarletCut==(Utug ? 135:134));
    for (int I=0;I<18*Hz/10;++I) StepFrame();
    assert(V.Now==P::Search);
    Inspect(2);
    assert(V.Now==P::Choose);
    StepFrame(1);
    assert(V.Now==P::Buzzer);
    // Один друг ошибается сразу, второй пропускает вызов целиком.
    if (Utug) StepFrame(0,true);
    else for (int I=0;I<35*Hz/10;++I) StepFrame();
    assert(V.Now==P::Miss && M.StarletCut==(Utug ? 135:134));
    StepFrame(2);
    for (int I=0;I<4*Hz;++I) StepFrame();
    assert(V.Window() && V.Assist);
    StepFrame(0,true);
    assert(V.Now==P::Knock && M.StarletCut==138);
    M.StopStarlet();
    assert(M.MarketStops==1 && M.User.View==M.User.Pawn);
    Restored(M,true);
    return Seen;
}
}

static int MarketCases()
{
    MarketWorld::Reject();
    std::puts("hz,plan,utug,frames,cuts,window_frames,copy_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (bool Utug:{false,true})
        {
            Seen|=MarketWorld::Detour(Utug,Hz);
            for (int Plan:{1,2,3}) Seen|=MarketWorld::Run(Plan,Utug,Hz);
        }
        assert(Seen==0xfffffu);
    }
    return 0;
}
