// №40. Реальный жизненный цикл зала, прослушивание и синхронизация.
// Только объекты UE заменены стендом StarletWorld.cpp.
namespace ProofWorld
{
namespace X=PosadkaProof;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=ProofReview::Start(3);
        if (Fail==1) M.Motel.Proof={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Track2;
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
            if (Fail==10) M.Motel.Proof={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.User.View==(Fail==8 ? &M.Other:M.User.Pawn));
        Restored(M,true);
        assert(M.ProofStops==1 && !M.AppraisalStops && !M.MarketStops && !M.WarmStops && !M.SpotStops);
    }
}

static unsigned long long Update(APosadkaMode& M)
{
    const int Cut=M.StarletCut,Count=M.User.Cuts;
    assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
    assert(!M.WarmGuest && !M.SpotCars.Num() && M.StarletFriend->Visible && M.StarletPatient->Visible);
    return Verify(M);
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=ProofReview::Start(Plan);
    auto& V=N.Proof;
    const bool Ticking=M.Car->Ticking=Plan%2==1;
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
    int Window=0,Moving=0,Lock=0,Played=0,Muted=0;
    for (int Frame=0;Frame<32*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        for (int I=0;I<X::Total;++I)
        {
            bool Visible=true;
            if (I==X::Copy) Visible=Plan==2 || Plan==4;
            if (I==X::MarkSlip) Visible=Plan>=3;
            if (I==X::Mute) Visible=V.Edit==2;
            if (I>=X::Pad1 && I<=X::Pad3)
            {
                const int Item=I-X::Pad1+1;
                Visible=V.Has(Item) || (V.Now==P::Play && V.Clip==Item);
            }
            assert(Props[I]->Visible==Visible);
        }
        if (V.Now==P::Play)
        {
            assert(V.Speaker()==X::Voice::Tape && !V.Has(V.Clip));
            ++Played;
        }
        if (V.Now==P::Hall || V.Now==P::Show || V.Now==P::Close)
            assert(V.Speaker()==X::Voice::Utug);
        if (V.Now==P::Lock)
        {
            assert(V.HeardAll() && V.Step==2 && V.Speaker()==X::Voice::Tsarev);
            for (int I=X::Track2;I<=X::Track3;++I)
                assert(std::abs(Props[I]->Location.Y-Props[X::Track1]->Location.Y)<1.e-5);
            ++Lock;
        }
        if (Plan==4)
        {
            // Контур документа и оттиск не накладываются друг на друга и микшер.
            const auto& Act=Props[X::Copy]->Location;
            const auto& Slip=Props[X::MarkSlip]->Location;
            assert(Act.Y-Slip.Y>15. && Act.Y+7.5<50.5 && Slip.X-5.>14.5);
            assert(Slip.Z-.094>100. && Act.Z>100.);
        }
        const auto Shift=Props[X::Fader]->Location.Y;
        assert(std::abs(Shift-X::Jog(V))<1.e-5);
        if (V.Now==P::Lock && V.T>=1.12 && V.T<=1.2) assert(Shift<-1.72);
        if (V.Now!=P::Lock || V.T>=1.45) assert(Shift==0.);
        Window+=V.Window();
        Muted+=Props[X::Mute]->Visible;
        const auto Old=Props[X::Needle]->Location;
        const auto Angles=Props[X::Needle]->Rotation;
        ProofReview::Next(N,Plan,Frame*(120/Hz),Hz);
        Seen|=Update(M);
        if (!Near(Old,Props[X::Needle]->Location) || Angles.Yaw!=Props[X::Needle]->Rotation.Yaw ||
            Angles.Pitch!=Props[X::Needle]->Rotation.Pitch) ++Moving;
    }
    assert(V.Ready() && V.HeardAll() && V.Pick==std::min(Plan,3) && V.Edit==(Plan>=3 ? 2:1));
    assert(Window==(Plan==4 ? Hz:3*Hz/10) && Lock==3*Hz && Played==96*Hz/10 && Moving>Hz);
    assert(Muted==(Plan>=3 ? 58*Hz/10-1:0));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%05llx\n",Hz,Plan,32*Hz,M.User.Cuts,Played,Window,Lock,Moving,Muted,Seen);
    const auto Saved=V.Progress();
    N=ProofReview::Start(Plan);
    Update(M);
    assert(M.StarletEye==Eye && M.StarletParts==Props && !Props[X::Mute]->Visible);
    for (int I=X::Pad1;I<=X::Pad3;++I) assert(!Props[I]->Visible);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.ProofStops==1);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    Restored(M,Ticking);
    N=ProofReview::Start(Plan);
    V.Begin(Plan==1 ? ProofReview::Book(1,1,3,false):Plan==2 ? ProofReview::Book(2,2,2,false):
        Plan==3 ? ProofReview::Book(3,3,1,true):ProofReview::Book(1,2,1,true),Saved);
    assert(M.StartStarlet() && V.Now==P::Close && V.Progress()==Saved && M.StarletEye!=Eye);
    assert(M.StarletParts[X::Mute]->Visible==(Plan>=3));
    for (int I=X::Pad1;I<=X::Pad3;++I) assert(M.StarletParts[I]->Visible);
    Verify(M);
    M.StopStarlet();
    assert(M.ProofStops==2 && M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}

static unsigned long long Retry(int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=ProofReview::Start(2);
    auto& V=N.Proof;
    V.Begin(ProofReview::Book(2,2,2,false),{7,0,0,0});
    assert(M.StartStarlet() && V.Now==P::Deck);
    unsigned long long Seen=Verify(M);
    const auto StepFrame=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        N.Clock=V.Clock;N.T=V.T;
        Seen|=Update(M);
    };
    StepFrame(0,true);
    StepFrame(1);
    assert(V.Now==P::Wrong && V.Speaker()==X::Voice::Tsarev);
    for (int I=0;I<24*Hz/10;++I) StepFrame();
    assert(V.Now==P::Deck && V.HeardAll());
    StepFrame(3);
    for (int I=0;I<32*Hz/10;++I) StepFrame();
    assert(V.Now==P::Deck && V.HeardAll());
    StepFrame(0,true);
    StepFrame(2);
    for (int I=0;I<22*Hz/10;++I) StepFrame();
    assert(V.Now==P::Retry && V.Speaker()==X::Voice::Tsarev);
    StepFrame(0,true);
    assert(V.Now==P::Sync && !V.Assist);
    StepFrame(0,true);
    assert(V.Now==P::Retry);
    StepFrame(2);
    for (int I=0;I<3*Hz;++I) StepFrame();
    assert(V.Window() && V.Assist);
    StepFrame(0,true);
    assert(V.Now==P::Lock && V.Step==2);
    M.StopStarlet();
    Restored(M,true);
    return Seen;
}
}

static int ProofCases()
{
    ProofWorld::Reject();
    std::puts("hz,plan,frames,cuts,play_frames,window_frames,lock_frames,motion_frames,muted_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=ProofWorld::Retry(Hz);
        for (int Plan:{1,2,3,4}) Seen|=ProofWorld::Run(Plan,Hz);
        std::fprintf(stderr,"ProofWorld %d Hz, shots %05llx\n",Hz,Seen);
    }
    return 0;
}
