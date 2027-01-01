// №89. Проверяем реальные StartStarlet/UpdateStarlet/StopStarlet на объектах UE из StarletWorld.cpp.
namespace LandingWorld
{
namespace X=PosadkaLanding;
using P=X::Phase;
using Hero=PosadkaStory::Hero;

static void Reject()
{
    // Две соседние стороны передачи. Ведущий в машине и требуемый герой
    // при холодном старте, затем потеря того же соответствия после входа.
    for (bool Before:{true,false})
    {
        const auto State=LandingReview::At(1,Before ? 29.:31.);
        assert(State.Landing.Now==(Before ? P::Signal:P::Distress));
        const auto Lead=Before ? Hero::Utyug:Hero::Tsarev;
        const auto Wrong=Before ? Hero::Tsarev:Hero::Utyug;
        for (int Fail=0;Fail<28;++Fail)
        {
            APosadkaMode M(Fail==0);
            M.Motel=State;
            M.Story.Lead=Fail==10 ? Wrong:Lead;
            if (Fail==1) M.Motel.Landing={};
            if (Fail==2) M.Stage.FailRoom=true;
            if (Fail==3) M.Stage.FailAt=X::Deck;
            if (Fail==4) M.Stage.FailAt=X::Ring;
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
                if (Fail==11) M.Story.Lead=Wrong;
                if (Fail==12) M.Motel.Landing={};
                if (Fail==13) M.Walker=&M.Foot;
                if (Fail==14) M.StarletFriend->Utug=false;
                if (Fail==15) M.StarletPatient->Utug=true;
                if (Fail==16) M.User.View=&M.Other;
                if (Fail==17) M.User.Pawn=&M.Other;
                if (Fail==18) M.StarletParts.pop_back();
                if (Fail==19) M.StarletLights.back()->Alive=false;
                if (Fail==20) M.StarletEye->Destroy();
                if (Fail==21) M.StarletRoom->Destroy();
                if (Fail==22) M.StarletParts[X::Ring]->Alive=false;
                if (Fail==23) M.StarletParts[X::RopeEnd]->Alive=false;
                if (Fail==24) M.StarletParts[X::DogBase+int(X::Hound::Head)]->Alive=false;
                if (Fail==25) M.StarletParts[X::ReachArm]->Alive=false;
                if (Fail==26) M.StarletParts[X::Broken]->Alive=false;
                if (Fail==27) M.Motel=LandingReview::At(1,Before ? 31.:29.);
                assert(!M.UpdateStarlet());
            }
            M.StopStarlet();Restored(M,true);
            assert(M.LandingStops==1 && !M.RotorStops && !M.RoccoStops);
            assert(M.Story.Lead==(Fail==10 || Fail==11 ? Wrong:Lead));
            if (Fail==16) assert(M.User.View==&M.Other);
            if (Fail==17) assert(M.User.View==M.User.Pawn);
        }
    }
}

// Восстанавливаем конец верёвки из положения и вращения последнего
// компонента. Он должен совпасть с узлом на самом круге после установки обеих сеток.
static double RopeError(const APosadkaMode& M)
{
    const auto* End=M.StarletParts[X::RopeEnd];
    const auto* Ring=M.StarletParts[X::Ring];
    assert(End->Visible && Ring->Visible);
    const double A=End->Rotation.Yaw*X::Rad,B=End->Rotation.Pitch*X::Rad;
    const double L=X::LineLength(X::RopeEnd),R=L*std::cos(B);
    const auto Knot=End->Location+FVector{R*std::cos(A),R*std::sin(A),L*std::sin(B)};
    const double Tilt=Ring->Rotation.Pitch*X::Rad;
    const auto Rim=Ring->Location+FVector{-20.5*std::cos(Tilt)-std::sin(Tilt),-20.5,
                                          -20.5*std::sin(Tilt)+std::cos(Tilt)};
    return std::sqrt((Knot-Rim).SizeSquared());
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=LandingReview::Start(Plan);
    auto& V=N.Landing;
    const auto Start=N;
    const auto D=LandingReview::Path(Plan);
    M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const int Frames=LandingReview::Ticks/(120/Hz);
    unsigned long long Seen=0;
    int Passes=0,Trail=0,Signal=0,Aim=0,Air=0;
    double MaxError=0.,Arc=0.,Z1=0.,Z2=0.,LastClock=0.;
    for (int I=0;I<Frames;++I)
    {
        const bool Before=I<30*Hz;
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.LandingStops);
        assert(Writer->Visible==!Before && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(V.Signal==D.Signal && V.Crew==D.Crew && V.Witness==D.Witness);
        assert(V.WantsFriend()==Before && M.Story.Lead==(Before ? Hero::Utyug:Hero::Tsarev));
        Seen|=Verify(M);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        assert(Parts[X::Launch]->Visible==D.Crew && Parts[X::Ring]->Visible==!Before);
        assert(Parts[X::Gate]->Visible!=Parts[X::Broken]->Visible);
        if (V.Now==P::Trail)
        {
            ++Trail;
            assert(Parts[X::Goods]->Visible && Parts[X::Gate]->Visible);
            assert(Parts[X::DogBase+int(X::Hound::Head)]->Visible);
        }
        if (V.Now==P::Signal)
        {
            ++Signal;
            assert(Parts[X::Broken]->Visible && Parts[X::WaveMan]->Visible && Parts[X::WaveDog]->Visible);
        }
        if (!Before) MaxError=std::max(MaxError,RopeError(M));
        if (V.Now>=P::Aim) assert(V.Pick==D.Pick);
        if (V.Now==P::Aim) ++Aim;
        if (V.Now==P::Pull && V.T>X::Release && V.T<X::Splash)
        {
            // По трём последовательным кадрам свободного полёта, см/с².
            const double Z=Parts[X::Ring]->Location.Z;
            if (Air>=2) assert(std::abs((Z-2.*Z1+Z2)*Hz*Hz+981.)<1.e-4);
            Z2=Z1;Z1=Z;
            Arc=std::max(Arc,Z);
            ++Air;
        }
        if (I) assert(std::abs(V.Clock-LastClock-1./Hz)<1.e-7);
        LastClock=V.Clock;
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        const auto Was=V.Now;
        LandingReview::Next(N,Plan,I*120/Hz,Hz);
        if (Was==P::Signal && V.Now==P::Distress)
        {
            assert(I+1==30*Hz);
            M.Story.Lead=Hero::Tsarev;
            ++Passes;
        }
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(Passes==1 && V.Ready() && V.Pick==D.Pick);
    assert(Trail==6*Hz && Signal==3*Hz && Aim*2==3*Hz);
    assert(MaxError<1.e-5 && Air>Hz*.8 && Arc>140. && Arc<160.);
    assert(Parts[X::Collar]->Visible==(D.Pick==1));
    assert(Parts[X::DogBase+int(X::Hound::Head)]->Visible==(D.Pick!=1));
    assert(Parts[X::Shoulders]->Visible==(D.Pick!=2));

    const auto Bit=[](int Cut){return 1ull<<(Cut-910);};
    const auto Shared=Bit(925)-1+Bit(936);
    const auto Expected=Shared | (D.Pick==2 ? Bit(925)|Bit(927)|Bit(929)|Bit(931)|Bit(934):
        Bit(926)|Bit(928)|Bit(930)|Bit(932)|(D.Pick==1 ? Bit(933):Bit(927)|Bit(935)));
    assert(Seen==Expected && M.User.Cuts==(D.Pick==3 ? 22:21));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.9f,%07llx\n",
        Hz,Plan,D.Witness,D.Signal,D.Crew,D.Pick,Frames,M.User.Cuts,Trail,Signal,Aim,Air,Arc,MaxError,Seen);

    // Из просмотра вернуться к выбору за Царёва, затем повторить за Утюга.
    V.Advance(1./Hz,0,false,true);
    N.Clock=V.Clock;N.T=V.T;
    assert(V.Now==P::Choice && !V.Pick && M.UpdateStarlet());
    Verify(M);
    N=Start;M.Story.Lead=Hero::Utyug;
    assert(M.UpdateStarlet());Verify(M);
    assert(!Writer->Visible && Friend->Visible && Parts[X::Goods]->Visible && Parts[X::Gate]->Visible);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.LandingStops==1 && !M.RotorStops && !M.RoccoStops);
    assert(M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive && M.Story.Lead==Hero::Utyug);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}

static int LandingCases()
{
    LandingWorld::Reject();
    std::puts("hz,plan,witness84,signal87,crew88,pick,frames,cuts,trail_frames,signal_frames,aim_frames,flight_frames,apex_cm,rope_error_cm,shots_hex");
    for (int Hz:{30,60,120})
        for (int I=1;I<=LandingReview::Plans;++I) LandingWorld::Run(I,Hz);
    return 0;
}
