// №42. Реальные обработчики камеры, реквизита и освещения на стенде объектов UE.
namespace LetterWorld
{
namespace X=PosadkaMothersYard;
using P=X::Phase;
static unsigned long long Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    auto& N=M.Motel;
    N=LetterReview::Start(Plan);
    auto& V=N.Visit;
    const bool Ticking=M.Car->Ticking=(Plan%2==0);
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto* Eye=M.StarletEye;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    assert(Props.Num()==X::Total && Lights.Num()==7 && M.Stage.Guests.empty());
    const auto* Gate=Props[X::Leaf];
    const auto* Pin=Props[X::Axle];
    auto Previous=X::Camera(V);
    int Lift=0,Drive=0,Swing=0,Talk=0,Spare=0,Stamp=0,Windows=0;
    double Height=-4.2,Axle=114.2,Angle=-13.;
    unsigned long long Seen=Verify(M);
    for (int Frame=0;Frame<34*Hz;++Frame)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Props);
        assert(M.StarletPatient->Visible && !M.StarletPatient->Utug && M.StarletPatient->Location.Y==-69.);
        assert(M.StarletFriend->Visible && M.StarletFriend->Utug && M.StarletFriend->Location.Y==55.);
        assert(Props[X::Yard]->Visible && Props[X::Table]->Visible && Props[X::Mail]->Visible);
        assert(Gate->Visible && Pin->Visible);
        for (int I=0;I<Lights.Num();++I)
            assert(Lights[I]->Visible && Lights[I]->Power>0.f && Lights[I]->Shadows==(I<2));
        const auto Shot=X::Camera(V);
        if (Shot.Cut==Previous.Cut)
            assert(std::hypot(Shot.Eye.X-Previous.Eye.X,Shot.Eye.Y-Previous.Eye.Y,Shot.Eye.Z-Previous.Eye.Z)<2.);
        Previous=Shot;
        const double H=Gate->Location.Z,Z=Pin->Location.Z,A=Gate->Rotation.Yaw;
        assert(H>=Height && H<=0. && Z<=Axle && Z>=108.4-1.e-6 && A>=Angle && A<=0.);
        if (H!=Height) {assert(V.Now==P::Lift && V.Hit && H-Height<28./Hz);++Lift;}
        if (Z!=Axle) {assert(V.Now==P::Pin && V.Hit && !H && Axle-Z<37./Hz);++Drive;}
        if (A!=Angle) {assert(V.Now==P::Open && V.Done==2 && A-Angle<15./Hz);++Swing;}
        Height=H;Axle=Z;Angle=A;
        if (V.Now==P::Talk)
        {
            assert(V.Pick==std::min(3,Plan) && V.Done==2 && !A && !H);
            ++Talk;
        }
        const bool Given=(V.Now==P::Key && V.T>=.76) || V.Now==P::Leave || V.Now==P::Review;
        assert(Props[X::Spare]->Visible==Given);
        assert(Props[X::Stamp]->Visible==(Plan==4 && V.Pick==3));
        if (Given)
        {
            if (!Spare) assert(V.Now==P::Key && V.T<.76+1./Hz && M.StarletCut==202);
            assert(Near(Props[X::Spare]->Location,{44.,-42.,100.06}));
            ++Spare;
        }
        if (Props[X::Stamp]->Visible)
        {
            assert(Near(Props[X::Stamp]->Location,Props[X::Mail]->Location));
            ++Stamp;
        }
        Windows+=V.Window();
        LetterReview::Next(N,Plan,Frame*(120/Hz),Hz);
        assert(M.UpdateStarlet());Seen|=Verify(M);
    }
    assert(V.Ready() && V.Done==2 && V.Pick==std::min(3,Plan));
    assert(Talk==(Plan<3 ? 6:8)*Hz && Windows==2*(Hz/4+1));
    assert(Spare>=6*Hz && (Stamp>0)==(Plan==4));
    assert(!Height && std::abs(Axle-108.4)<1.e-6 && !Angle);
    assert(Lift>Hz/5 && Drive>Hz/5 && Swing>Hz);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%03llx\n",Hz,Plan,34*Hz,M.User.Cuts,
        Lift,Drive,Swing,Windows,Talk,Spare,Stamp,Seen);
    const auto Saved=V.Progress();
    N=LetterReview::Start(Plan);
    assert(M.UpdateStarlet() && !Props[X::Spare]->Visible && !Props[X::Stamp]->Visible);
    assert(Gate->Rotation.Yaw==-13. && Gate->Location.Z==-4.2 && Pin->Location.Z==114.2);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    assert(M.LetterStops==1 && !M.DuetStops && !M.ProofStops);
    for (const auto* Part:Props) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    N=LetterReview::Start(Plan);V.Begin(LetterReview::Book(Plan),Saved);
    assert(M.StartStarlet() && V.Now==P::Talk && M.StarletEye!=Eye);
    assert(!M.StarletParts[X::Leaf]->Rotation.Yaw && !M.StarletParts[X::Spare]->Visible);
    Verify(M);M.StopStarlet();Restored(M,Ticking);
    return Seen;
}
static unsigned long long Miss(int Hz)
{
    unsigned long long Seen=0;
    for (bool Second:{false,true})
    {
        APosadkaMode M(false);
        auto& N=M.Motel;
        N=LetterReview::At(3,Second ? 6.6:4.);
        auto& V=N.Visit;
        const auto Fix=Second ? P::Pin:P::Lift;
        assert(M.StartStarlet() && V.Now==Fix);
        const auto StepOnce=[&](int Key,bool E)
        {
            V.Advance(1./Hz,Key,E);
            N.Clock=V.Clock;N.T=V.T;
            assert(M.UpdateStarlet());Seen|=Verify(M);
        };
        StepOnce(0,true);
        assert(V.Now==P::Miss && M.StarletCut==198 && V.Done==int(Second));
        StepOnce(2,false);
        for (int I=0;I<15*Hz;++I) StepOnce(0,false);
        assert(V.Assist && V.Now==Fix && V.Window() && !V.Hit);
        assert(M.StarletParts[X::Leaf]->Location.Z==(Second ? 0.:-4.2));
        assert(M.StarletParts[X::Axle]->Location.Z==114.2);
        StepOnce(0,true);
        for (int I=0;I<Hz && V.Now==Fix;++I) StepOnce(0,false);
        assert(V.Now==(Second ? P::Open:P::Pin) && V.Done==int(Second)+1);
        M.StopStarlet();Restored(M,true);
    }
    return Seen;
}
static void Reject()
{
    for (int Fail=0;Fail<14;++Fail)
    {
        APosadkaMode M(false);
        M.Motel=LetterReview::Start(4);
        if (!Fail) M.Motel.Visit={};
        if (Fail==1) M.Stage.FailRoom=true;
        if (Fail==2) M.Stage.FailAt=X::Axle;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail<4) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==4) M.StarletParts[X::Leaf]->Alive=false;
            if (Fail==5) M.StarletLights[5]->Alive=false;
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Visit={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Stamp]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.LetterStops==1 && !M.DuetStops);
    }
}
}
static int LetterCases()
{
    LetterWorld::Reject();
    std::puts("hz,plan,frames,cuts,lift_frames,pin_frames,swing_frames,hit_frames,talk_frames,spare_frames,stamp_frames,cuts_hex");
    for (int Hz:{30,60,120})
    {
        auto Seen=LetterWorld::Miss(Hz);
        for (int Plan:{1,2,3,4}) Seen|=LetterWorld::Run(Plan,Hz);
        assert(Seen==0x7ff);
    }
    return 0;
}
