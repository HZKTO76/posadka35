// №91. Одна машина, двое задержанных в соседних кабинетах.
// Видимость Царёва проверяется отдельно от владельца управления.
namespace DeskWorld
{
namespace X=PosadkaDesk;
using P=X::Phase;
using Hero=PosadkaStory::Hero;

static void Reject()
{
    // Независимые отказы в кабинете прокурора и в комнате Царёва.
    for (double T:{13.,26.})
    {
        const auto State=DeskReview::At(24,T);
        assert(X::CellView(State.Desk)==(T==13.));
        for (int Fail=0;Fail<28;++Fail)
        {
            APosadkaMode M(Fail==0);
            M.Motel=State;
            M.Story.Lead=Fail==10 ? Hero::Tsarev:Hero::Utyug;
            if (Fail==1) M.Motel.Desk={};
            if (Fail==2) M.Stage.FailRoom=true;
            if (Fail==3) M.Stage.FailAt=X::Office;
            if (Fail==4) M.Stage.FailAt=X::Document;
            if (Fail==5) M.Stage.FailAt=X::Total-1;
            if (Fail==6) M.Stage.FailEye=true;
            if (Fail==7) M.User.Refuse=true;
            if (Fail==8) M.Walker=&M.Foot;
            if (Fail==9) M.Parked.Overturned=true;
            if (Fail<=10) assert(!M.StartStarlet());
            else
            {
                assert(M.StartStarlet());
                Verify(M);
                if (Fail==11) M.Story.Lead=Hero::Tsarev;
                if (Fail==12) M.Motel.Desk={};
                if (Fail==13) M.Walker=&M.Foot;
                if (Fail==14) M.StarletFriend->Utug=false;
                if (Fail==15) M.StarletPatient->Utug=true;
                if (Fail==16) M.User.View=&M.Other;
                if (Fail==17) M.User.Pawn=&M.Other;
                if (Fail==18) M.StarletParts.pop_back();
                if (Fail==19) M.StarletLights.back()->Alive=false;
                if (Fail==20) M.StarletEye->Destroy();
                if (Fail==21) M.StarletRoom->Destroy();
                if (Fail==22) M.StarletParts[X::Record]->Alive=false;
                if (Fail==23) M.StarletParts[X::Document]->Alive=false;
                if (Fail==24) M.StarletParts[X::Phone]->Alive=false;
                if (Fail==25) M.StarletParts[X::Cell]->Alive=false;
                if (Fail==26) M.StarletParts[X::Stamp]->Alive=false;
                if (Fail==27) M.StarletParts[X::Meter]->Alive=false;
                assert(!M.UpdateStarlet());
            }
            M.StopStarlet();Restored(M,true);
            assert(M.DeskStops==1 && M.SpoolStops==1 && !M.PardonStops);
            assert(M.Story.Lead==(Fail==10 || Fail==11 ? Hero::Tsarev:Hero::Utyug));
            if (Fail==16) assert(M.User.View==&M.Other);
            if (Fail==17) assert(M.User.View==M.User.Pawn);
        }
    }
}

static void Resume()
{
    // Вариант 24 допускает все коды, включая прослушивание и стук.
    const auto B=DeskReview::Book(24);
    for (size_t I=0;I<X::Order::Codes.size();++I)
    {
        const auto O=X::Order::From(I);
        assert(O.Valid(B));
        APosadkaMode M(false);
        auto& N=M.Motel;
        N=DeskReview::Start(24);
        N.Desk.Begin(B,O);
        assert(N.Desk.Progress()==O);
        M.Story.Lead=Hero::Utyug;
        assert(M.StartStarlet());
        Verify(M);
        const auto* Sheet=M.StarletParts[X::Document];
        assert(Sheet->Visible && Sheet->Rotation.Yaw==(O.Now>=P::Exit ? 180.:0.));
        assert(M.StarletParts[X::Record]->Visible==(O.Pick==3 && O.Now>=P::Paper));
        assert(M.StarletParts[X::Playback]->Visible==(O.Now==P::Copy));
        assert(N.Desk.Reply.Matched()==(O.Now==P::Choice && O.Matched));
        M.StopStarlet();Restored(M,true);
    }
}

static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=DeskReview::Start(Plan);
    auto& V=N.Desk;
    const auto Start=N;
    const auto D=DeskReview::Path(Plan);
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const int Frames=DeskReview::Ticks/(120/Hz);
    unsigned long long Seen=0;
    int Room=0,Copy=0,Hand=0,Sealed=0,Knocks=0;
    double Angle=0.,Step=0.,Door=0.,LastMark=0.;
    for (int I=0;I<Frames;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.DeskStops && !M.SpoolStops);
        assert(M.Story.Lead==Hero::Utyug && !Writer->Utug && Friend->Utug);
        assert(V.Called==D.Called && V.Roma==D.Roma && V.CopyHeld==D.CopyHeld && V.Rhythm==D.Rhythm);
        assert(std::abs(V.Clock-I/double(Hz))<1.e-6);
        Seen|=Verify(M);

        const bool Demo=V.Now==P::Choice && V.Reply.Now==X::WallReply::State::Example;
        const bool Cell=Demo || (V.Now==P::Entry && ((V.T>=2.2 && V.T<3.) || V.Part()==4)) ||
            (V.Now==P::Answer && D.Pick==1 && V.Part()==2) || (V.Now==P::Exit && V.Part()==1);
        assert(Writer->Visible==Cell && Friend->Visible!=Cell);
        assert(Parts[X::Cell]->Visible==Cell && Parts[X::Office]->Visible!=Cell);
        for (int J=0;J<Lights.Num();++J)
        {
            const bool Across=J==5 || J==6;
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
            assert((Lights[J]->Power>0.)==(Across==Cell));
        }
        Room+=Cell;Knocks+=Demo;
        assert(Parts[X::Playback]->Visible==(V.Now==P::Copy) && Parts[X::Meter]->Visible==(V.Now==P::Copy));
        if (V.Now==P::Copy)
        {
            assert(Parts[X::Phone]->Visible && V.CopyHeld);
            const auto Offset=Parts[X::Meter]->Location-Parts[X::Phone]->Location;
            assert(std::abs(Offset.Y-10.*(V.T/9.-.5))<1.e-6);
            ++Copy;
        }
        if (V.Now>=P::Answer) assert(V.Pick==D.Pick && V.Matched==D.Matched);
        if (V.Now==P::Paper)
        {
            assert(std::abs(V.Turn-std::max(0.,I/double(Hz)-44.))<1.e-6);
            ++Hand;
        }
        const auto* Sheet=Parts[X::Document];
        assert(Sheet->Visible!=Cell);
        if (!Cell)
        {
            assert(Near(Sheet->Location,{52.5,0.,74.01}));
            const double Next=Sheet->Rotation.Yaw;
            assert(Next>=Angle-1.e-6 && std::abs(Next-180.*V.Turn*V.Turn*(3.-2.*V.Turn))<1.e-6);
            Step=std::max(Step,Next-Angle);Angle=Next;
            Door=std::min(Door,Parts[X::Door]->Rotation.Yaw);
        }
        const auto* Record=Parts[X::Record];
        const bool Mark=D.Pick==3 && !Cell && (V.Now>P::Answer || (V.Now==P::Answer && V.T>=8.6));
        assert(Record->Visible==Mark);
        if (Mark)
        {
            assert(Near(Record->Location,Sheet->Location) && Record->Rotation.Yaw==Angle);
            if (!Sealed) LastMark=V.T;
            ++Sealed;
        }
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        DeskReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==D.Pick && V.Matched==D.Matched);
    assert(Copy==(D.CopyHeld && !D.Matched ? 9*Hz:0) && Hand==3*Hz);
    assert(Knocks==(D.Matched ? 4*Hz/5:0) && Room>=6*Hz);
    assert(std::abs(Angle-180.)<1.e-6 && Step*Hz<=270.01 && std::abs(Door+84.)<1.e-6);
    if (D.Pick==3) assert(Sealed>0 && LastMark>=8.6 && LastMark<=8.6+1./Hz+1.e-6);
    else assert(!Sealed);
    const auto Bit=[](int I){return 1ull<<(I-970);};
    const auto Required=(Bit(977)-1)|Bit(979)|Bit(984)|Bit(985)|(Bit(998)-Bit(992));
    const auto Evidence=D.Matched ? Bit(977)|Bit(978):D.CopyHeld ? Bit(980)|Bit(981)|Bit(982):0ull;
    const auto Answer=D.Pick==1 ? Bit(986)|Bit(991)|(D.Matched ? 0ull:Bit(983)):
        D.Pick==2 ? Bit(988)|Bit(991):Bit(987)|Bit(989)|Bit(990);
    assert(Seen==(Required|Evidence|Answer));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%08llx\n",
        Hz,Plan,D.Called,D.CopyHeld,D.Rhythm,D.Pick,D.Matched,Frames,M.User.Cuts,Room,Copy,Knocks,Sealed,LastMark,Step,Seen);

    // Назад к решению. На том же листе не должны остаться чужие штамп и угол.
    V.Advance(1./Hz,0,false,true);N.Clock=V.Clock;N.T=V.T;
    assert(V.Now==P::Choice && !V.Pick && !V.Matched && !V.Reply.Active() && M.UpdateStarlet());
    Verify(M);
    assert(!Parts[X::Record]->Visible && !Parts[X::Document]->Rotation.Yaw && Friend->Visible);
    N=Start;
    assert(M.UpdateStarlet());Verify(M);
    assert(Friend->Visible && !Writer->Visible && !Parts[X::Playback]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.DeskStops==1 && M.SpoolStops==1 && !M.PardonStops);
    assert(M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive && M.Story.Lead==Hero::Utyug);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}

static int DeskCases()
{
    DeskWorld::Reject();
    DeskWorld::Resume();
    std::puts("hz,plan,called90,copy_held,rhythm,pick,matched,frames,cuts,cell_frames,copy_frames,example_frames,seal_frames,first_seal_s,paper_step_deg,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int I=1;I<=DeskReview::Plans;++I) Seen|=DeskWorld::Run(I,Hz);
        assert(Seen==(1ull<<28)-1);
    }
    return 0;
}
