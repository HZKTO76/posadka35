// №74. Переходы камер и возврат к игре, с подменой объектов UE.
namespace BackwaterWorld
{
namespace X=PosadkaBackwater;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=BackwaterReview::Start(1);
        if (Fail==1) M.Motel.Backwater={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::PanelBox;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Backwater={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Clasp]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.BackwaterStops==1 && !M.MeetStops && !M.StudioStops);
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
    N=BackwaterReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const auto SkyPower=Lights[7]->Power;
    assert(SkyPower>0.f && Lights[4]->Power==0.f);
    unsigned long long Seen=0;
    int Held=0,Heard=0,Marked=0,Flashes=0;
    double Water=0.;
    for (int I=0;I<BackwaterReview::Length*Hz;++I)
    {
        const auto& V=N.Backwater;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(!M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.BackwaterStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Warning]->Visible==(V.Window() && !V.Braced));
        assert((Lights[4]->Power>0.)==Parts[X::Warning]->Visible);
        const auto A=Parts[X::Attitude]->Rotation;
        assert(A.Yaw==90. && A.Pitch==Parts[X::River]->Rotation.Pitch);
        assert(A.Pitch==Parts[X::Banks]->Rotation.Pitch);
        const double Wave=X::Place(V,X::River).X;
        if (I) assert(std::abs(std::remainder(Wave-Water,1800.))<1771./Hz);
        Water=Wave;
        assert(X::Place(V,X::Sky).X==X::Place(V,X::Banks).X);
        if (Parts[X::Headlights]->Visible)
        {
            assert(V.Mechanic && X::Place(V,X::Headlights).X==X::Place(V,X::Banks).X);
            ++Flashes;
        }
        if (V.Now==X::Phase::Level)
        {
            assert(std::abs(A.Pitch-V.Roll)<1.e-4);
            ++Held;
        }
        if (Parts[X::Warning]->Visible) ++Heard;
        if (Lights[7]->Power<SkyPower)
        {
            ++Marked;
            assert(V.Now==X::Phase::Splash && Parts[X::Plume]->Visible);
        }
        if (V.Ready()) assert(Parts[X::Streaks]->Visible && !Parts[X::Plume]->Visible && X::Press(V)==(Plan%2));
        Seen|=Verify(M);
        BackwaterReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Backwater.Ready() && N.Backwater.Pick==(Plan%2 ? 1:2));
    assert(N.Backwater.Right() && N.Backwater.Levelled && N.Backwater.Aligned());
    assert(Heard>0 && Held>2*Hz && Marked>Hz);
    assert(Plan%2 ? Flashes>0 && Flashes<BackwaterReview::Length*Hz:Flashes==0);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,BackwaterReview::Length*Hz,M.User.Cuts,Held,Heard,Marked,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Parts[X::Streaks]->Visible && !Parts[X::Warning]->Visible && Lights[7]->Power==SkyPower && Lights[4]->Power==0.f);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.BackwaterStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int BackwaterCases()
{
    BackwaterWorld::Reject();
    std::puts("hz,plan,frames,cuts,level_frames,lamp_frames,spray_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=BackwaterWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<16)-1);
    }
    return 0;
}
