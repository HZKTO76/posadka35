// №68. Переходы камер и возврат к игре, с подменой объектов UE.
namespace LeftWorld
{
namespace X=PosadkaLeft;
static void Reject()
{
    for (int Fail=0;Fail<19;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Motel=LeftReview::Start(1);
        if (Fail==1) M.Motel.Left={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Receiver;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<7) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Left={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::LeftKey]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.LeftStops==1 && !M.MeetStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static void Monitor(int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=LeftReview::Start(3);
    auto& V=N.Left;
    auto B=LeftReview::Book(3);
    B.Choice[12]=3;
    V.Begin(B,{});
    const auto Step=[&](int Digit=0,bool E=false)
    {
        V.Advance(1./Hz,Digit,E);N.Clock=V.Clock;N.T=V.T;
    };
    for (int I=0;I<12*Hz && V.Now!=X::Phase::Desk;++I) Step();
    Step(V.Match);
    for (int I=0;I<6*Hz && V.Now!=X::Phase::Desk;++I) Step();
    Step(0,true);
    assert(V.Both && V.Now==X::Phase::Choose && M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Saved=V.Progress();
    for (int Expected:{2,1})
    {
        Step(0,true);
        bool On=false;
        int Count=0;
        for (int I=0;I<2*Hz;++I)
        {
            assert(M.UpdateStarlet() && M.StarletParts==Parts && V.Progress()==Saved);
            assert(!Parts[X::ReturnLamp]->Visible && !V.Audible() && X::Camera(V).Cut==534);
            const bool Lit=Parts[X::TrackLamp]->Visible;
            if (!On && Lit)
            {
                const double Delay=V.T-(Count ? 1.2:.4);
                assert(Delay>0. && Delay<.05);
                ++Count;
            }
            On=Lit;
            Step();
        }
        assert(Count==Expected && !On);
    }
    M.StopStarlet();Restored(M,true);
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    N=LeftReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==7 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Held=0,Heard=0,Pulses=0,Sent=0;
    double LastY=-100.;
    bool On=false,Out=false;
    for (int I=0;I<LeftReview::Length*Hz;++I)
    {
        const auto& V=N.Left;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && !M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.LeftStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::RightKey]->Location.X==47.);
        const double X0=Parts[X::LeftKey]->Location.X;
        assert(X0>=47. && X0<=59.);
        if (X0>47.) {assert(X::Controls::Grip(V)>=.999f);++Held;}
        if (V.Now==X::Phase::Listen)
        {
            assert(Parts[X::Cursor]->Visible && Parts[X::TrackLamp]->Visible);
            const auto P=Parts[X::Cursor]->Location;
            assert(P.X==61.-6.*(V.Match-1) && P.Y>LastY);
            LastY=P.Y;++Heard;
        }
        else assert(!Parts[X::Cursor]->Visible);
        if (V.Now==X::Phase::Verse)
        {
            if (Parts[X::ReturnLamp]->Visible && !Out)
            {
                const double Delay=V.T-2.*X::Seconds-(Sent ? 1.2:.4);
                assert(V.Pick==3 && Delay>0. && Delay<.05 && X::Camera(V).Cut==540);
                ++Sent;
            }
            Out=Parts[X::ReturnLamp]->Visible;
        }
        if (V.Now==X::Phase::Reply)
        {
            if (Parts[X::ReturnLamp]->Visible && !On) ++Pulses;
            On=Parts[X::ReturnLamp]->Visible;
        }
        Seen|=Verify(M);
        LeftReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Left.Ready() && N.Left.Pick==LeftReview::Pick(Plan));
    assert(Sent==(Plan==3 ? 2:Plan==4 ? 1:0));
    assert(Held>Hz*3 && Heard==Hz*24/5 && Pulses==(Plan==2 ? 1:2));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,LeftReview::Length*Hz,M.User.Cuts,Held,Heard,Sent,Pulses,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Parts[X::TrackLamp]->Visible && !Parts[X::ReturnLamp]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.LeftStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int LeftCases()
{
    LeftWorld::Reject();
    std::puts("hz,plan,frames,cuts,fader_frames,playing_frames,sent,signals,shots_hex");
    for (int Hz:{30,60,120})
    {
        LeftWorld::Monitor(Hz);
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=LeftWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<21)-1);
    }
    return 0;
}
