// №39. Камеры, роли, показания, оттиск и полное восстановление управления.
// Использует вызовы из PosadkaStarletWorld.cpp с заменой объектов UE.
namespace AppraisalWorld
{
namespace X=PosadkaAppraisal;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=AppraisalReview::Start(3);
        if (Fail==1) M.Motel.Appraisal={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Pan;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.StarletParts[X::Needle]->Alive=false;
            if (Fail==7) M.StarletLights[5]->Alive=false;
            if (Fail==8) M.User.View=&M.Other;
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Appraisal={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.User.View==(Fail==8 ? &M.Other:M.User.Pawn));
        Restored(M,true);
        assert(M.AppraisalStops==1 && !M.MarketStops && !M.WarmStops && !M.SpotStops);
    }
}

static unsigned long long Update(APosadkaMode& M)
{
    const int Cut=M.StarletCut,Count=M.User.Cuts;
    assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
    assert(!M.WarmGuest && !M.SpotCars.Num() && M.StarletFriend->Visible && M.StarletPatient->Visible);
    // Момент появления в середине плана не совпадает со сменой камеры.
    // Оттиск должен сразу лечь на стол, а не остаться в начале координат.
    const auto* Mark=M.StarletParts[X::Trace];
    if (Mark->Visible) assert(Near(Mark->Location,{-6.,-30.,100.39}));
    return Verify(M);
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=AppraisalReview::Start(Plan);
    auto& V=N.Appraisal;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty());
    int Shadows=0;
    for (const auto* Light:Lights)
    {
        assert(Light->Visible && Light->Power>0.f);
        Shadows+=Light->Shadows;
    }
    assert(Shadows==2);
    unsigned long long Seen=Verify(M);
    int Active=0,Trace=0,Moving=0;
    for (int Frame=0;Frame<28*Hz;++Frame)
    {
        assert(V.Offer==4-Plan && V.Tea==(Plan==3));
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        for (int I=0;I<X::Total;++I) assert(Props[I]->Visible==X::Show(V,I));
        assert(Props[X::Copy]->Visible==(Plan==2) && Props[X::Mic]->Visible==(Plan==1));
        const bool Print=Plan!=2 && Frame>=9*Hz+1;
        assert(Props[X::Trace]->Visible==Print);
        if (Print) ++Trace;
        if (V.Window()) ++Active;
        const auto Basket=Props[X::Carrier]->Location;
        assert(Near(Props[X::Bronze]->Location,Basket+FVector{0.,0.,1.41}));
        if (V.Now==P::Weigh) assert(Near(Basket,{-2.,0.,116.1}));
        if (V.Now>=P::Choose) assert(Near(Basket,{-2.,34.,100.54}));
        if (V.Now==P::Weigh)
            assert(M.StarletCut==147 && X::Load(V)==1.);
        if (V.Now==P::Alarm) assert(V.Speaker()==X::Voice::Owner && V.Step==(Plan==2 ? 3:2));
        if (V.Now==P::Answer) assert(V.Speaker()==X::Voice::Tsarev && V.Pick==Plan);
        if (V.Now==P::Reply)
            assert(V.Speaker()==(Plan==3 ? X::Voice::Kasper:Plan==1 ? X::Voice::Owner:X::Voice::Utug));
        if (V.Now==P::Close) assert(V.Speaker()==X::Voice::Utug);
        const auto Old=Props[X::Bronze]->Location;
        AppraisalReview::Next(N,Plan,Frame*(120/Hz),Hz);
        Seen|=Update(M);
        if (!Near(Old,Props[X::Bronze]->Location)) ++Moving;
    }
    assert(V.Ready() && V.Pick==Plan && Active==2*Hz/5+1);
    assert(Trace==(Plan==2 ? 0:19*Hz-1) && Moving>Hz);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,28*Hz,M.User.Cuts,Active,Trace,Moving,Seen);
    assert(V.Support()==0.);
    const auto Saved=V.Progress();
    // После повтора в том же помещении не остаётся ни оттиска, ни смещённого лотка.
    N=AppraisalReview::Start(Plan);
    Update(M);
    assert(M.StarletEye==Eye && M.StarletParts==Props && !Props[X::Trace]->Visible);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.AppraisalStops==1);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    Restored(M,Ticking);
    N=AppraisalReview::Start(Plan);
    V.Begin(AppraisalReview::Book(4-Plan,4-Plan),Saved);
    assert(M.StartStarlet() && V.Now==P::Answer && M.StarletEye!=Eye);
    assert(M.StarletParts[X::Trace]->Visible==(Plan!=2) && V.Pick==Plan);
    Verify(M);
    M.StopStarlet();
    assert(M.AppraisalStops==2 && M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}

static unsigned long long Miss(int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=AppraisalReview::Start(3);
    auto& V=N.Appraisal;
    assert(M.StartStarlet());
    unsigned long long Seen=Verify(M);
    const auto StepFrame=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        N.Clock=V.Clock;N.T=V.T;
        Seen|=Update(M);
    };
    for (int I=0;I<24*Hz/5;++I) StepFrame();
    assert(V.Now==P::Weigh && !V.Window());
    StepFrame(0,true);
    assert(V.Now==P::Miss && M.StarletCut==148 && V.Speaker()==X::Voice::Utug);
    StepFrame(0,true);
    assert(V.Now==P::Weigh && !V.Assist);
    for (int I=0;I<16*Hz/5;++I) StepFrame();
    assert(V.Now==P::Miss && M.StarletCut==148);
    StepFrame(2);
    for (int I=0;I<4*Hz;++I) StepFrame();
    assert(V.Window() && V.Assist && V.Support()==1. && X::Angle(V)==78.);
    StepFrame(0,true);
    assert(V.Now==P::Check && M.StarletCut==149);
    assert(V.Support()>.999);
    const auto Saved=V.Progress();
    StepFrame(1);
    for (int I=0;I<Hz;++I) StepFrame();
    assert(M.StarletParts[X::Trace]->Visible && V.Step==1 && V.Support()==0. && M.StarletCut==150);
    M.StopStarlet();
    assert(M.AppraisalStops==1 && M.User.View==M.User.Pawn);
    Restored(M,true);
    N=AppraisalReview::Start(3);
    V.Begin(AppraisalReview::Book(1,1),Saved);
    assert(M.StartStarlet() && V.Now==P::Check && !M.StarletParts[X::Trace]->Visible);
    StepFrame(2);
    assert(V.Now==P::Alarm && V.Step==3 && !M.StarletParts[X::Trace]->Visible);
    M.StopStarlet();
    Restored(M,true);
    return Seen;
}
}

static int AppraisalCases()
{
    AppraisalWorld::Reject();
    std::puts("hz,plan,frames,cuts,window_frames,trace_frames,motion_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=AppraisalWorld::Miss(Hz);
        for (int Plan:{1,2,3}) Seen|=AppraisalWorld::Run(Plan,Hz);
        assert(Seen==0x7ffffu);
    }
    return 0;
}
