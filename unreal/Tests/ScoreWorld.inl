// №66. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace ScoreWorld
{
namespace X=PosadkaScore;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    M.Motel=ScoreReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Score={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Cage;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<6 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Score={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Fracture]->Alive=false;
            if (Fail==14) M.StarletParts[X::Cage]->Alive=false;
            if (Fail==15) M.StarletLights[X::MovingLight]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.ScoreStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}
static unsigned long long Recover()
{
    // Обратный порядок, включение подсказки после промаха. Повторный
    // промах не может стереть ранее обнаруженную трещину.
    APosadkaMode M(false);
    Setup(M,1);
    auto& N=M.Motel;
    N=ScoreReview::At(1,10.);
    auto& V=N.Score;
    assert(V.Now==X::Phase::Desk && M.StartStarlet());
    const auto Parts=M.StarletParts;
    unsigned long long Seen=Verify(M);
    const auto Change=[&](int Key=0,bool E=false,bool Tab=false)
    {
        V.Advance(.05,Key,E,Tab);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && M.StarletParts==Parts);
        Seen|=Verify(M);
    };
    Change(2);Change(0,true);
    for (int I=0;I<143;++I) Change();
    assert(V.Now==X::Phase::Desk && V.Missed && !Parts[X::Fracture]->Visible && !V.Seen);
    Change(3);
    for (int I=0;I<240;++I) Change();
    assert(V.Now==X::Phase::Desk && !V.Missed && V.Help && V.Seen==2);
    Change(2);
    for (int I=0;I<144;++I) {Change();assert(Parts[X::Fracture]->Visible);}
    assert(V.Now==X::Phase::Desk && !V.Missed && V.Help && V.Seen==2);
    Change(1);
    for (int I=0;I<336;++I) Change();
    assert(V.Now==X::Phase::Choose && V.Seen==3);
    Change(1);
    for (int I=0;I<192;++I) Change();
    assert(V.Ready() && Parts[X::Line]->Visible);
    Change(0,false,true);Change(2);
    assert(V.Now==X::Phase::Answer && !Parts[X::Line]->Visible);
    M.StopStarlet();Restored(M,true);
    assert(M.ScoreStops==1 && !M.HeirStops);
    return Seen;
}
static void Reopen()
{
    for (int Pick:{0,1,2}) for (int Seen:{1,2,3})
    {
        if (Pick && Seen<3) continue;
        APosadkaMode M(false);
        Setup(M,1);
        auto& V=M.Motel.Score;
        V.Begin(ScoreReview::Book(1),{Seen,Pick,false,false});
        assert(V.Now==(Pick ? X::Phase::Answer:Seen==3 ? X::Phase::Plan:X::Phase::Desk));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.StarletParts[X::Line]->Visible==(Pick==1));
        assert(M.StarletParts[X::Fracture]->Visible==bool(Seen&2));
        M.StopStarlet();Restored(M,true);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==7 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    int Lit=0;
    for (int I=0;I<ScoreReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(!M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.ScoreStops);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2 || J==X::MovingLight));
        assert(Parts[X::Mobile]->Visible && Parts[X::Pass]->Visible && Parts[X::Arm]->Visible);
        assert(Parts[X::Fracture]->Visible==(I>=21*Hz));
        assert(Parts[X::Line]->Visible==(Plan==1 && I*10>=413*Hz));
        if (Lights[X::MovingLight]->Power>0.f)
        {
            const auto P=Parts[X::Cage]->Location;
            assert(Near(Lights[X::MovingLight]->Location,{P.X+13.435,P.Y-13.435,P.Z-4.65}));
            ++Lit;
        }
        Seen|=Verify(M);
        ScoreReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Score.Ready() && N.Score.Pick==Plan && Lit>4*Hz && Lit<6*Hz);
    std::printf("%d,%d,%d,%d,%d,%07llx\n",Hz,Plan,ScoreReview::Length*Hz,M.User.Cuts,Lit,Seen);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(!Parts[X::Fracture]->Visible && !Parts[X::Line]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.ScoreStops==1 && !M.ContractStops && M.User.View==M.User.Pawn);
    for (auto* Part:Parts) assert(!Part->Alive);
    for (auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int ScoreCases()
{
    ScoreWorld::Reject();
    ScoreWorld::Reopen();
    const auto Other=ScoreWorld::Recover();
    std::puts("hz,plan,frames,cuts,lit,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=Other;
        for (int Plan:{1,2}) Seen|=ScoreWorld::Run(Hz,Plan);
        assert(Seen==(1ull<<26)-1);
    }
    return 0;
}
