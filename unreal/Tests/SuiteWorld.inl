// №60. Жизненный цикл сцены и камеры на подменных объектах движка.
namespace SuiteWorld
{
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Motel=SuiteReview::Start(Plan);
}
static void Reject()
{
    for (int Fail=0;Fail<16;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Suite={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=2;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail<6) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Suite={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[3]->Alive=false;
            if (Fail==14) M.StarletParts[1]->Alive=false;
            if (Fail==15) M.StarletLights[4]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.SuiteStops==1 && !M.FundStops && !M.SpotStops && !M.SpareStops);
        if (Fail==6) assert(M.User.View==&M.Other);
    }
}
// Сохранённый ответ сразу помещает героев в номер, без вспышки дневного света.
static void Reopen()
{
    for (int Plan:{1,2}) for (int Reply:{1,2})
    {
        APosadkaMode M(false);
        Setup(M,Plan);
        auto& N=M.Motel;
        N.Suite.Begin(SuiteReview::Book(Plan),{3,Plan,true,Reply});
        assert(N.Suite.InRoom() && N.Suite.Helped==(Reply==1));
        assert(M.StartStarlet());
        Verify(M);
        assert(M.SuiteSetReady()==(Plan==1 && Reply==1));
        assert(!M.StarletParts[PosadkaSuite::DeskShell]->Visible);
        assert(M.StarletParts[PosadkaSuite::SuiteShell]->Visible);
        for (int I=0;I<8;++I) assert(M.StarletLights[I]->Visible==(I>=4));
        M.StopStarlet();Restored(M,true);
    }
}
// Прямой вход и два нажатия из репетиции Win64. Проверяем и
// первый кадр, и все смены камеры до первого кадра следующей фазы.
static void Knock(int Hz,bool ViaSignal)
{
    namespace X=PosadkaSuite;
    APosadkaMode M(false);
    auto& N=M.Motel;
    N.Number=60;N.Now=PosadkaStarlet::Step::Bed;
    auto& V=N.Suite;
    V.Seen=3;V.Pick=1;
    if (ViaSignal)
    {
        V.Cut(X::Phase::Signal);
        V.Advance(1./Hz,0,true);
        for (int I=0;I<4*Hz/5;++I) V.Advance(1./Hz,0,false);
        assert(V.OnBeat());
        V.Advance(1./Hz,0,true);
    }
    else
    {
        V.Helped=true;V.Reply=1;
        V.Cut(X::Phase::Support);
    }
    assert(V.Now==X::Phase::Support && V.Helped && V.Reply==1);
    assert(!M.SuiteSetReady() && M.StartStarlet() && M.SuiteSetReady());
    assert(V.T==0. && V.Knocking() && M.StarletCut==392);
    Verify(M);
    const auto RejectChange=[&](auto& Value,auto Bad)
    {
        const auto Saved=Value;
        Value=Bad;
        assert(!M.SuiteSetReady());
        Value=Saved;
        assert(M.SuiteSetReady());
    };
    RejectChange(V.Helped,false);
    RejectChange(V.Reply,2);
    RejectChange(V.Pick,2);
    RejectChange(M.User.View,&M.Other);
    RejectChange(M.User.Pawn,&M.Other);
    RejectChange(M.Car->Ticking,true);
    RejectChange(M.StarletEye->MissingLens,true);
    RejectChange(M.StarletEye->Camera.Registered,false);
    RejectChange(M.StarletEye->Camera.FieldOfView,18.f);
    RejectChange(M.StarletEye->Home.Location.X,1.);
    RejectChange(M.StarletEye->Axis,FVector{1.,0.,0.});
    RejectChange(M.StarletCut,389);
    RejectChange(M.StarletFriend->Utug,false);
    RejectChange(M.StarletPatient->Visible,false);
    RejectChange(M.StarletFriend->Location.Y,-50.);
    RejectChange(M.StarletLights[1]->Visible,true);
    RejectChange(M.StarletLights[4]->Visible,false);
    RejectChange(M.StarletLights[5]->Location.Z,0.);
    RejectChange(M.StarletParts[X::SuiteShell]->Owner,&M.Other);
    RejectChange(M.StarletParts[X::SuiteShell]->Registered,false);
    RejectChange(M.StarletParts[X::Table]->Visible,false);
    RejectChange(M.StarletParts[X::Table]->Location.Z,1.);
    RejectChange(M.StarletParts[X::Table]->Triangles,size_t{0});
    RejectChange(M.StarletParts[X::Table],nullptr);
    RejectChange(M.StarletParts[X::SPhone]->Visible,true);
    RejectChange(M.StarletParts[X::VCard]->Visible,true);
    const int Slot=12*Hz/5;
    for (int I=1;I<=3*Slot;++I)
    {
        assert(V.Part()==(I-1)/Slot && V.Say().Actor==(V.Part()==1 ? X::Voice::Tsarev:X::Voice::Utug));
        V.Advance(1./Hz,0,false);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet() && M.SuiteSetReady());
        Verify(M);
        assert(V.Now==(I<3*Slot ? X::Phase::Support:X::Phase::Review));
        assert(M.StarletCut==(I<Slot ? 392:I<2*Slot ? 389:I<3*Slot ? 390:389));
        assert(V.Knocking()==(10*I<9*Hz));
    }
    assert(V.T==0. && M.User.Cuts==4);
    M.StopStarlet();Restored(M,true);
    assert(!M.SuiteSetReady() && M.User.View==M.Car);
}
static unsigned long long Run(int Hz,int Plan)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    namespace X=PosadkaSuite;
    assert(Props.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && M.SpotCars.Num()==0);
    unsigned long long Seen=0;
    double Last[]={54.,54.};
    bool Night=false;
    for (int I=0;I<SuiteReview::Length*Hz;++I)
    {
        const auto& V=N.Suite;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible && M.StarletPatient->Location.Y<0.);
        assert(N.Lobby()!=V.InRoom());
        if (V.InRoom()) Night=true;
        assert(Night==V.InRoom());
        for (int J=0;J<8;++J)
        {
            assert(Lights[J]->Visible==((J<4)!=Night));
            assert(Lights[J]->Shadows==(J%4<2));
        }
        assert(Props[X::Counter]->Visible!=Night && Props[X::Table]->Visible==Night);
        for (int J=0;J<2;++J)
        {
            assert(Props[X::VCard+J]->Visible!=Night);
            assert(Props[X::VPhone+J]->Visible==(Night && Plan==2));
            if (Night) continue;
            const auto P=Props[X::VCard+J]->Location;
            assert(P.Y==(J ? 46.:-46.) && P.Z==96.);
            assert(P.X<=Last[J]+.0001 && (Last[J]-P.X)*Hz<15.01);
            if (V.Seen&(1<<J)) assert(P.X==44.);
            Last[J]=P.X;
        }
        for (int J=0;J<3;++J)
            assert(Props[X::Offer+J]->Visible==(!Night && J==(V.Now==X::Phase::Answer ? Plan:0)));
        assert(M.SuiteSetReady()==(Plan==1 && (V.Now==X::Phase::Support || V.Now==X::Phase::Review)));
        Seen|=Verify(M);
        SuiteReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Suite.Ready() && N.Suite.Pick==Plan);
    assert(Night && N.Suite.Seen==3 && N.Suite.Helped && Last[0]==44. && Last[1]==44.);
    std::printf("%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,SuiteReview::Length*Hz,M.User.Cuts,N.Suite.Pick,N.Suite.Helped,Seen);
    // Вернуться из ночи к выбору, не пересоздавая сцену. Карты уже взяли.
    N.Suite.Advance(1./Hz,0,false,true);
    N.T=N.Suite.T;N.Clock=N.Suite.Clock;
    assert(N.Suite.Now==X::Phase::Choose && !N.Suite.Pick && !N.Suite.Reply);
    assert(M.UpdateStarlet() && N.Lobby() && Props[X::Offer]->Visible);
    assert(Props[X::VCard]->Location.X==44. && Props[X::SCard]->Location.X==44.);
    Verify(M);
    // Полный повтор возвращает карточки на исходные отметки.
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Props[X::VCard]->Location.X==54. && Props[X::SCard]->Location.X==54.);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.User.View==M.User.Pawn && M.SuiteStops==1 && !M.FundStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int SuiteCases()
{
    SuiteWorld::Reject();
    SuiteWorld::Reopen();
    std::puts("hz,plan,frames,cuts,pick,helped,shots_hex");
    for (int Hz:{30,60,120})
    {
        SuiteWorld::Knock(Hz,false);
        SuiteWorld::Knock(Hz,true);
        unsigned long long Seen=0;
        for (int Plan:{1,2}) Seen|=SuiteWorld::Run(Hz,Plan);
        assert(Seen==0x7fff);
    }
    return 0;
}
