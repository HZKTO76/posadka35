// №78. Переходы камер и возврат к игре, с подменой объектов UE.
namespace SpoolWorld
{
namespace X=PosadkaSpool;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        M.Motel=SpoolReview::Start(1);
        if (Fail==1) M.Motel.Spool={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Desk;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Spool={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::CueKey]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.SpoolStops==1 && !M.MeetStops && !M.StudioStops);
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
    N=SpoolReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Gap=0,Marked=0,Rotating=0,Pressed=0;
    for (int I=0;I<SpoolReview::Length*Hz;++I)
    {
        const auto& V=N.Spool;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && !M.SpoolStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<X::Total;++J) assert(Parts[J]->Visible==X::Visible(V,J));
        assert(Parts[X::Deck]->Visible && Parts[X::CueKey]->Visible && Parts[X::Marker]->Visible==V.Caught);
        const bool Line=V.Now>=X::Phase::Source && V.Now<=X::Phase::After;
        assert(Parts[X::SourceCard]->Visible==(Line && Plan<=4 && (Plan!=1 || V.Now!=X::Phase::Source)));
        assert(Parts[X::VoiceLine]->Visible==(Line && Plan>=5));
        Gap+=V.Window();
        Marked+=Parts[X::Marker]->Visible;
        Rotating+=X::Turn(V,X::Supply)!=0. && V.Now==X::Phase::Listen;
        Pressed+=X::Press(V)>.5;
        Seen|=Verify(M);
        SpoolReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    const bool Hit=SpoolReview::Hit(Plan);
    assert(N.Spool.Ready() && N.Spool.Pick==SpoolReview::Choice(Plan) && N.Spool.Caught==Hit);
    assert(Gap==(Hit ? 3*Hz/10+1:7*Hz/10));
    assert((Pressed>0)==Hit && (Marked>0)==Hit && Rotating>=4*Hz-1);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,SpoolReview::Length*Hz,M.User.Cuts,
        Gap,Marked,Rotating,Pressed,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.SpoolStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int SpoolCases()
{
    SpoolWorld::Reject();
    std::puts("hz,plan,frames,cuts,gap_frames,mark_frames,reel_frames,press_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4,5,6}) Seen|=SpoolWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<15)-1);
    }
    return 0;
}
