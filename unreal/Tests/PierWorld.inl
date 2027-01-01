// №75. Переходы камер и возврат к игре, с подменой объектов UE.
namespace PierWorld
{
namespace X=PosadkaPier;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=PierReview::Start(1);
        if (Fail==1) M.Motel.Pier={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::PlaneWing;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Pier={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Buoy]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.PierStops==1 && !M.MeetStops && !M.StudioStops);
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
    N=PierReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Air=0,Return=0,Grip=0;
    for (int I=0;I<PierReview::Length*Hz;++I)
    {
        const auto& V=N.Pier;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && !M.PierStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (V.Now==X::Phase::Cast)
        {
            assert(Parts[X::Buoy]->Visible);
            assert(std::abs(Parts[X::Buoy]->Location.X-100.*V.Ring.Travel())<.001);
            assert(std::abs(Parts[X::Buoy]->Location.Z-100.*V.Ring.Elevation())<.001);
            Air+=V.Ring.Now==PosadkaLifebuoy::Phase::Air;
            Return+=V.Ring.Now==PosadkaLifebuoy::Phase::Haul;
        }
        if (V.Now==X::Phase::Grip) {assert(V.Ring.Caught() && V.Hurt);++Grip;}
        if (V.Ready()) assert(Parts[X::Phone]->Visible==V.Mechanic);
        Seen|=Verify(M);
        PierReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Pier.Ready() && N.Pier.Pick==(Plan<=2 ? 2:1));
    assert(bool(Air)==(Plan<=2) && bool(Return)==(Plan==2));
    assert(Grip==(Plan<=2 ? 13*Hz/5:0));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,PierReview::Length*Hz,M.User.Cuts,Air,Return,Grip,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.PierStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int PierCases()
{
    PierWorld::Reject();
    std::puts("hz,plan,frames,cuts,air_frames,return_frames,grip_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=PierWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<14)-1);
    }
    return 0;
}
