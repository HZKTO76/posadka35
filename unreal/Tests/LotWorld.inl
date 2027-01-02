// №77. Переходы камер и возврат к игре, с подменой объектов UE.
namespace LotWorld
{
namespace X=PosadkaLot;
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=LotReview::Start(1);
        if (Fail==1) M.Motel.Lot={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Rooms;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<7 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Lot={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Phone]->Alive=false;
            if (Fail==14) M.User.View=&M.Other;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Utyug;
            if (Fail==8 || Fail==9 || Fail==10 || Fail==12 || Fail==13 || Fail==14 || Fail==16 || Fail==17)
                assert(!M.LotSetReady());
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.LotStops==1 && !M.MeetStops && !M.StudioStops);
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
    N=LotReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Buzz=0,Off=0,Calls=0,Record=0;
    for (int I=0;I<LotReview::Length*Hz;++I)
    {
        const auto& V=N.Lot;
        assert(M.LotSetReady());
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && !M.LotStops);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Phone]->Visible && Parts[X::Buzzing]->Visible==V.Window());
        assert(Parts[X::QuietScreen]->Visible==(V.Muted && V.Now==X::Phase::Buzz));
        assert(Parts[X::Ended]->Visible==(V.Now==X::Phase::After && V.Part()==3));
        Buzz+=Parts[X::Buzzing]->Visible;
        Off+=Parts[X::QuietScreen]->Visible;
        Calls+=Parts[X::Dial]->Visible;
        Record+=Parts[X::Recorder]->Visible;
        Seen|=Verify(M);
        LotReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    const bool Hit=LotReview::Mute(Plan);
    assert(N.Lot.Ready() && N.Lot.Pick==LotReview::Choice(Plan) && N.Lot.Muted==Hit);
    assert(Buzz==(Hit ? Hz/5+1:7*Hz/10));
    assert(Off==(Hit ? 8*Hz/5-1:0));
    assert(Calls>0 && (Record>0)==(Plan==3));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,LotReview::Length*Hz,M.User.Cuts,
        Buzz,Off,Calls,Record,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.LotStops==1 && !M.MeetStops && !M.StudioStops && M.User.View==M.User.Pawn);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int LotCases()
{
    LotWorld::Reject();
    std::puts("hz,plan,frames,cuts,buzz_frames,quiet_frames,call_frames,record_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3,4}) Seen|=LotWorld::Run(Plan,Hz);
        assert(Seen==(1ull<<20)-1);
    }
    return 0;
}
