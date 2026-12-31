// №71. Переходы камер и возврат к игре, с подменой объектов UE.
namespace RelayWorld
{
namespace X=PosadkaRelay;
static void Reject()
{
    for (int Fail=0;Fail<18;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=RelayReview::Start(1);
        if (Fail==1) M.Motel.Relay={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Console;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail<7) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Relay={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Button]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.RelayStops==1 && !M.MeetStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    N=RelayReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==10 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Held=0,Heard=0,Marked=0;
    double Height=120.;
    for (int I=0;I<RelayReview::Length*Hz;++I)
    {
        const auto& V=N.Relay;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.RelayStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const double Z=Parts[X::Button]->Location.Z;
        Height=std::min(Height,Z);
        if (Z<105.529) {assert(V.Now==X::Phase::Answer && V.Pick==1);++Held;}
        assert(Parts[X::Lamp]->Visible==(V.Pick==1 && X::Sent(V)));
        assert(Parts[X::RecordLamp]->Visible==(V.Pick==2 && X::Sent(V)));
        assert(Parts[X::BandGlow]->Visible && Parts[X::Meter]->Visible);
        const double Y=Parts[X::BandGlow]->Location.Y;
        assert(Y>=-39. && Y<=-23.);
        if (V.Locked) assert(std::abs(Y+31.-8.*(V.Code-2))<1.e-4);
        if (V.Window()) ++Heard;
        if (X::Sent(V)) ++Marked;
        Seen|=Verify(M);
        RelayReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Relay.Ready() && N.Relay.Pick==RelayReview::Pick(Plan));
    assert(N.Relay.Locked && N.Relay.Assisted==(Plan==3));
    assert(N.Relay.Missed==(Plan==2 || Plan==3));
    assert(Heard>=Hz/5 && Marked>=14*Hz);
    if (Plan>=3) assert(!Held);
    else assert(Held>0 && std::abs(Height-104.97)<.002);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,RelayReview::Length*Hz,M.User.Cuts,Held,Heard,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Parts[X::Lamp]->Visible && !Parts[X::RecordLamp]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.RelayStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int RelayCases()
{
    RelayWorld::Reject();
    std::puts("hz,plan,frames,cuts,button_frames,window_frames,record_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=RelayWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<16)-1);
    }
    return 0;
}
