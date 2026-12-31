// №72. Переходы камер и возврат к игре, с подменой объектов UE.
namespace CargoWorld
{
namespace X=PosadkaCargo;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=CargoReview::Start(1);
        if (Fail==1) M.Motel.Cargo={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Station;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Cargo={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::LockR]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.CargoStops==1 && !M.MeetStops && !M.StudioStops);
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
    N=CargoReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Held=0,Heard=0,Marked=0;
    for (int I=0;I<CargoReview::Length*Hz;++I)
    {
        const auto& V=N.Cargo;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(!M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.CargoStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        if (Parts[X::Trunk]->Visible)
        {
            const auto Base=Parts[X::Trunk]->Location;
            assert(Parts[X::Cover]->Visible && std::abs(Parts[X::Cover]->Location.X-Base.X-17.)<.001);
            const double Pitch=Parts[X::Cover]->Rotation.Pitch;
            assert(Pitch>=-58. && Pitch<=0.);
            for (int Side:{1,2})
            {
                auto* Clasp=Parts[Side==1 ? X::LockL:X::LockR];
                assert(Clasp->Visible && Clasp->Location.Y==(Side==1 ? -15.:15.));
                if (V.Mask&Side) assert(std::abs(Clasp->Location.Z-110.88)<.001);
            }
        }
        else assert(V.Mask==3 && !Parts[X::Cover]->Visible && !Parts[X::LockL]->Visible && !Parts[X::LockR]->Visible);
        if (V.Now==X::Phase::Latch) ++Held;
        if (V.Window()) ++Heard;
        assert(Parts[X::Alert]->Visible==V.Window());
        if (Lights[7]->Power>0.)
        {
            ++Marked;
            assert(V.Now==X::Phase::After && V.Part()==1 && V.T>2.71 && V.T<2.831);
        }
        Seen|=Verify(M);
        CargoReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Cargo.Ready() && N.Cargo.Pick==CargoReview::Pick(Plan));
    assert(N.Cargo.Mask==3 && N.Cargo.Strap==CargoReview::Strap(Plan));
    assert(Heard>=Hz/6 && Held*5==12*Hz && Marked>=Hz/12);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,CargoReview::Length*Hz,M.User.Cuts,Held,Heard,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Parts[X::Trunk]->Visible && !Parts[X::Alert]->Visible && Lights[7]->Power==0.);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.CargoStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int CargoCases()
{
    CargoWorld::Reject();
    std::puts("hz,plan,frames,cuts,latch_frames,window_frames,flash_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=CargoWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<16)-1);
    }
    return 0;
}
