namespace GraceWorld
{
namespace X=PosadkaGrace;
using P=X::Phase;

static void Reject()
{
    for (int Fail=0;Fail<26;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Motel=GraceReview::Start(1);
        if (Fail==1) M.Motel.Grace={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Keycap;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Story.Lead=PosadkaStory::Hero::Utyug;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Grace={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Keycap]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::Takeup]->Alive=false;
            if (Fail==21) M.Story.Lead=PosadkaStory::Hero::Utyug;
            if (Fail==22) M.StarletParts[X::Supply]->Alive=false;
            if (Fail==23) M.StarletParts[X::Deck]->Alive=false;
            if (Fail==24) M.StarletParts[X::Host]->Alive=false;
            if (Fail==25) M.StarletParts[X::City]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.GraceStops==1 && !M.PriceStops && !M.WharfStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    auto& N=M.Motel;
    N=GraceReview::Start(Plan);
    const auto Start=N;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    unsigned long long Seen=0;
    const bool Got=GraceReview::Hit(Plan);
    const int Pick=GraceReview::Choice(Plan);
    const int Frames=GraceReview::Ticks/(120/Hz);
    const auto* Key=Parts[X::Keycap];
    const auto* Supply=Parts[X::Supply];
    const auto* Takeup=Parts[X::Takeup];
    const auto Initial=Key->Location;
    const auto U0=Supply->Rotation.Yaw,T0=Takeup->Rotation.Yaw;
    constexpr double Rad=3.141592653589793/180.;
    int Listen=0,Ready=0,Press=0,Held=0,Rolling=0;
    double Travel=0.,Left=0.,Right=0.,Mismatch=0.,Advance=0.;
    for (int I=0;I<Frames;++I)
    {
        const auto& V=N.Grace;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.GraceStops);
        assert(Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(Writer->Location.Y==47. && Friend->Location.Y==-47.);
        assert(V.Signal==GraceReview::Signal(Plan) && M.Story.Lead==PosadkaStory::Hero::Tsarev);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2) && Lights[J]->Power==Story::GraceBay[J].Flux);
        for (const auto* Part:Parts) assert(Part->Visible);
        Seen|=Verify(M);
        assert(Near(Supply->Location,At(X::SupplyHub)) && Near(Takeup->Location,At(X::TakeupHub)));
        // Обе катушки ведут ленту от левого ролика к правому. По наружным
        // радиусам пакетов вычисляем два независимых линейных перемещения.
        const double A=Supply->Rotation.Yaw,B=Takeup->Rotation.Yaw;
        const bool Play=V.Now==P::After && Got && !V.Part();
        if ((V.Now==P::Listen || Play) && V.T>1.e-6)
        {
            const double Feed=(Left-A)*X::SupplyRadius*Rad*Hz;
            const double Pull=(Right-B)*X::TakeupRadius*Rad*Hz;
            Mismatch=std::max(Mismatch,std::abs(Feed-Pull));
            assert(Mismatch<1.e-6);
            if (Play || V.Hit<0.)
            {
                assert(B<Right && A<Left && Right-B>Left-A);
                assert(std::abs(Feed-19.05)<1.e-6);
                ++Rolling;
                if (!Play) Advance+=Feed/Hz;
            }
            else
            {
                assert(std::abs(Feed)<1.e-6);
                ++Held;
            }
        }
        if (V.Now==P::Listen)
        {
            ++Listen;
            const double Center=Pick==1 ? 3.8:3.35;
            const double Tape=V.Hit>=0. ? V.Hit:V.T;
            assert(std::abs(Advance-19.05*Tape)<1.e-6);
            assert(std::abs(B*Rad*X::TakeupRadius-(Center-Tape)*19.05)<1.e-6);
            if (V.Window())
            {
                assert(M.StarletCut==823 && X::Grip(V)==1.f && std::abs(B)<34.);
                ++Ready;
            }
            if (V.T>=X::Take::Arm && V.T<=X::Take::Release) assert(X::Grip(V)==1.f);
            // В этом стенде проверяем цель IK. Саму поверхность пальцев
            // читает отдельная проверка рига с данными P35H.
            const double Down=Initial.Z-Key->Location.Z;
            const auto Tip=X::Touch(V);
            const double Gap=Tip.Z-X::KeyTop.Z+Down;
            assert(Down>=0. && Down<=.30001 && Gap>=-1.e-5 && Gap<=.68001);
            assert(Tip.X==X::KeyTop.X && Tip.Y==X::KeyTop.Y);
            if (V.Hit<0. || V.T>V.Hit+.63) assert(Down==0. && Gap>.67);
            if (Down>.01)
            {
                assert(Got && V.Matched && M.StarletCut==823 && X::Grip(V)==1.f);
                if (Down>.29) assert(Gap<1.e-5);
                ++Press;
            }
            Travel=std::max(Travel,Down);
        }
        else assert(Near(Key->Location,Initial));
        if (V.Now==P::After)
        {
            assert(V.Heard && V.Matched==Got && V.Pick==Pick);
            if (Play) assert(V.Say().Actor==X::Voice::Gosha);
            if (V.T>=2.) assert(X::Grip(V)==0.f);
        }
        Left=A;Right=B;
        GraceReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Grace.Ready() && N.Grace.Pick==Pick && N.Grace.Matched==Got && N.Grace.Heard);
    assert(Listen==27*Hz/5 && Ready>0 && (Press>0)==Got && (Held>0)==Got && Rolling>3*Hz);
    assert(std::abs(Travel-(Got ? .3:0.))<1.e-5);
    assert(Seen==(1ull<<20)-1 && M.User.Cuts==20);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.9f,%05llx\n",Hz,Plan,GraceReview::Signal(Plan),
        Pick,Got,Frames,M.User.Cuts,Listen,Ready,Rolling,Held,Press,Travel*10.,Advance,Mismatch,Seen);
    N.Grace.Advance(1./Hz,0,false,true);
    N.T=N.Grace.T;N.Clock=N.Grace.Clock;
    assert(M.UpdateStarlet() && N.Grace.Now==P::Choice && !N.Grace.Matched && !N.Grace.Heard && !N.Grace.Pick);
    Verify(M);
    assert(Near(Key->Location,Initial) && Supply->Rotation.Yaw==U0 && Takeup->Rotation.Yaw==T0);
    if (!Got)
    {
        // Промах останавливает реальную модель даже до начала окна.
        // Перемотка с Tab возвращает катушки в исходный угол выбранного дубля.
        N=GraceReview::At(Plan,33.);
        assert(M.UpdateStarlet());
        const auto Begin=Takeup->Rotation.Yaw;
        N=GraceReview::At(Plan,36.);
        assert(M.UpdateStarlet());
        const auto Miss=Takeup->Rotation.Yaw;
        const auto Step=[&](bool E,bool Tab)
        {
            N.Grace.Advance(1./Hz,0,E,Tab);
            N.T=N.Grace.T;N.Clock=N.Grace.Clock;
            assert(M.UpdateStarlet());
            Verify(M);
        };
        Step(true,false);
        for (int K=0;K<Hz/5;++K) Step(false,false);
        assert(N.Grace.CanRetry() && Key->Location.Z<Initial.Z-.29 && Takeup->Rotation.Yaw==Miss);
        Step(false,true);
        assert(N.Grace.Retried && N.Grace.Hit<0. && Takeup->Rotation.Yaw==Begin && Near(Key->Location,Initial));
    }
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.GraceStops==1 && !M.PriceStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    assert(M.Story.Lead==PosadkaStory::Hero::Tsarev);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}
static int GraceCases()
{
    GraceWorld::Reject();
    std::puts("hz,plan,signal,pick,matched,frames,cuts,listen_frames,window_frames,rolling_frames,held_frames,press_frames,key_mm,feed_cm,max_slip_cm_s,shots_hex");
    for (int Hz:{30,60,120})
        for (int Plan=1;Plan<=GraceReview::Plans;++Plan) GraceWorld::Run(Plan,Hz);
    return 0;
}
