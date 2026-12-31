// №69. Переходы камер и возврат к игре, с подменой объектов UE.
namespace AirliftWorld
{
namespace X=PosadkaAirlift;
static void Reject()
{
    for (auto P:{X::Phase::Board,X::Phase::Ride})
    {
        APosadkaMode M(false);
        M.Motel.Airlift.Cut(P);
        assert(!M.Motel.Active());
        M.StopStarlet();
        assert(M.AirliftStops==1 && !M.Motel.Airlift.Active());
    }
    for (int Fail=0;Fail<21;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=AirliftReview::Start(1);
        if (Fail==1) M.Motel.Airlift={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Equipment;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<7) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Airlift={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Handle]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            if (Fail==19) M.Motel.Airlift.Now=X::Phase::Board;
            if (Fail==20) M.Motel.Airlift.Now=X::Phase::Ride;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.AirliftStops==1 && !M.MeetStops && !M.StudioStops);
        if (Fail==14) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    auto& N=M.Motel;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    N=AirliftReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Held=0,Heard=0,Marked=0;
    double Height=120.;
    for (int I=0;I<AirliftReview::Length*Hz;++I)
    {
        const auto& V=N.Airlift;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(!M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.AirliftStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const double Z=Parts[X::Handle]->Location.Z;
        Height=std::min(Height,Z);
        if (Z<111.799) {assert(X::Hold(V)==1.f && V.Copy);++Held;}
        if (V.Now==X::Phase::Sweep)
        {
            assert(Parts[X::Lamp]->Visible && Parts[X::Target]->Visible);
            assert(Parts[X::Lamp]->Location.Y==X::Slot(V.Lit()));
            assert(Parts[X::Target]->Location.Y==X::Slot(V.Code));
            if (V.Window()) ++Heard;
        }
        else assert(!Parts[X::Lamp]->Visible);
        if (Parts[X::Ink]->Visible)
        {
            assert(V.Copy && Parts[X::Stencil]->Visible);
            const auto A=Parts[X::Stencil]->Location,B=Parts[X::Ink]->Location;
            assert(A.X==B.X && A.Y==B.Y);
            ++Marked;
        }
        Seen|=Verify(M);
        AirliftReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Airlift.Ready() && N.Airlift.Pick==AirliftReview::Pick(Plan));
    if (Plan==4) assert(!Held && Heard==Hz/5 && !Marked && !Parts[X::Stencil]->Visible);
    else assert(Held>0 && Heard==Hz/5 && Marked>Hz*20 && std::abs(Height-108.94)<.0001);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,AirliftReview::Length*Hz,M.User.Cuts,Held,Heard,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Parts[X::Lamp]->Visible && !Parts[X::Ink]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.AirliftStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int AirliftCases()
{
    AirliftWorld::Reject();
    std::puts("hz,plan,frames,cuts,punch_frames,window_frames,ink_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=AirliftWorld::Run(Plan,Hz);
        APosadkaMode M(false);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=AirliftReview::Start(3);
        auto& V=M.Motel.Airlift;
        V.Cut(PosadkaAirlift::Phase::Sweep);
        assert(M.StartStarlet());
        for (int I=0;I<6*Hz;++I)
        {
            V.Advance(1./Hz,I==Hz*3 ? 3:0,I==0);
            assert(M.UpdateStarlet());
            Seen|=Verify(M);
        }
        assert(V.Assist && V.Copy && V.Missed);
        M.StopStarlet();Restored(M,true);
        assert(Seen==(1ull<<19)-1);
    }
    return 0;
}
