// №65. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace HeirWorld
{
namespace X=PosadkaHeir;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=HeirReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<20;++Fail)
    {
        APosadkaMode M(Fail!=0);
        Setup(M,2);
        if (Fail==1) M.Motel.Heir={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Thumb;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<6 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=nullptr;
            if (Fail==8) M.Motel.Heir={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Cursor]->Alive=false;
            if (Fail==14) M.StarletParts[X::Thumb]->Alive=false;
            if (Fail==15) M.StarletLights[1]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Utyug;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.HeirStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}
static unsigned long long Recover()
{
    unsigned long long Seen=0;
    // Пропустили окно, выбрали подсказку, вернулись к ручному повтору.
    APosadkaMode M;
    Setup(M,3);
    auto& N=M.Motel;
    N=HeirReview::At(3,8.);
    auto& V=N.Heir;
    assert(V.Now==X::Phase::Play && !V.Hit && M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Change=[&](int Key=0,bool E=false,bool Tab=false)
    {
        V.Advance(.05,Key,E,Tab);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && M.StarletParts==Parts);
        Seen|=Verify(M);
    };
    for (int I=0;I<144;++I) Change();
    assert(V.Now==X::Phase::Desk && V.Missed && !V.Heard);
    Change(1);
    assert(V.Assist && V.Now==X::Phase::Play);
    for (int I=0;I<288;++I) Change();
    assert(V.Now==X::Phase::Choose && V.Help && V.Heard && !V.Missed);
    Change(0,false,true);Change(0,true);
    assert(!V.Assist && V.Now==X::Phase::Play);
    for (int I=0;I<96;++I) Change();
    assert(V.Now==X::Phase::Miss && M.StarletCut==468 && !V.Missed);
    for (int I=0;I<48;++I) Change();
    Change(0,false,true);
    assert(V.Now==X::Phase::Choose && V.Help && V.Heard);
    M.StopStarlet();Restored(M,true);
    assert(M.HeirStops==1 && !M.CinemaStops);
    return Seen;
}
static void Reopen()
{
    for (int Plan:{1,2,3}) for (bool Done:{false,true})
    {
        APosadkaMode M;
        Setup(M,Plan);
        auto& V=M.Motel.Heir;
        V.Begin(HeirReview::Book(Plan),{true,false,Done ? Plan:0,false});
        assert(V.Now==(Done ? X::Phase::Copying:X::Phase::Choose));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.StarletParts[X::Phone]->Visible && !M.StarletParts[X::Incoming]->Visible);
        M.StopStarlet();Restored(M,true);
    }
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(true);
    Setup(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Heir;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    int Back=0,Press=0;
    double Previous=0.;
    for (int I=0;I<HeirReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(M.StarletPatient->Location.Y<0. && M.StarletFriend->Location.Y>0.);
        assert(!N.Lobby() && !M.HeirStops);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2 || J==4));
        assert(Parts[X::Phone]->Visible && Parts[X::Land]->Visible && Parts[X::Walkway]->Visible);
        assert(Parts[X::Incoming]->Visible==(V.Now==X::Phase::Call || V.Ready()));
        for (auto Item:{X::Recorder,X::Thumb,X::Cursor}) assert(Parts[Item]->Visible==X::Display(V));
        if (V.Now==X::Phase::Play)
        {
            assert(M.StarletCut==467 && Parts[X::Rewind]->Visible==(V.Hit && V.T<3.13));
            assert(X::Seek(V)>=0. && X::Seek(V)<=1.);
            if (X::Seek(V)<Previous)
            {
                assert(V.Hit && V.T<=3.13+1./Hz);
                ++Back;
            }
            Previous=X::Seek(V);
            if (X::Stroke(V)>.9999) ++Press;
        }
        if (V.Now==X::Phase::Copying && V.Part()==1)
            assert(Parts[X::SoundOnly+Plan-1]->Visible && M.StarletCut==475);
        Seen|=Verify(M);
        HeirReview::Next(N,Plan,I*120/Hz,Hz);
        const int LastCut=M.StarletCut,Counter=M.User.Cuts;
        assert(M.UpdateStarlet());
        assert(M.User.Cuts==Counter+int(LastCut!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Plan && V.Heard && !V.Help && Back>=Hz*.7 && Press>=Hz*.6);
    std::printf("%d,%d,%d,%d,%d,%d,%06llx\n",Hz,Plan,HeirReview::Length*Hz,M.User.Cuts,V.Pick,Back,Seen);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.HeirStops==1 && !M.SoloStops);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int HeirCases()
{
    HeirWorld::Reject();
    HeirWorld::Reopen();
    const auto Retry=HeirWorld::Recover();
    std::puts("hz,plan,frames,cuts,pick,rewind_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        auto Seen=Retry;
        for (int Plan:{1,2,3}) Seen|=HeirWorld::Run(Hz,Plan);
        assert(Seen==0x1ffff);
    }
    return 0;
}
