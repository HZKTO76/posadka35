namespace RoccoWorld
{
namespace X=PosadkaRocco;
using P=X::Phase;

static void Reject()
{
    using Hero=PosadkaStory::Hero;
    constexpr bool Friend=true;
    for (int Fail=0;Fail<27;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        const auto Wrong=Friend ? Hero::Tsarev:Hero::Utyug;
        M.Motel=RoccoReview::Start(Friend ? 11:1);
        if (Fail==1) M.Motel.Rocco={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::DogBase+X::Dog::Head;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==6) M.Walker=&M.Foot;
        if (Fail==7) M.Parked.Overturned=true;
        if (Fail==8) M.Story.Lead=Wrong;
        if (Fail<=8) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==9) M.Walker=&M.Foot;
            if (Fail==10) M.Motel.Rocco={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::DogBase+X::Dog::Head]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[5]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::DogBase+X::Dog::ArmL]->Alive=false;
            if (Fail==21) M.Story.Lead=Wrong;
            if (Fail==22) M.StarletParts[X::DogBase+X::Dog::EarR]->Alive=false;
            if (Fail==23) M.StarletParts[X::DogBase+X::Dog::Tail]->Alive=false;
            if (Fail==24) M.StarletParts[X::DogBase+X::Dog::FootL]->Alive=false;
            if (Fail==25) M.StarletParts[X::DogBase+X::Dog::Body]->Alive=false;
            if (Fail==26) M.StarletParts[X::DogBase+X::Dog::Jaw]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.RoccoStops==1 && !M.RoofStops && !M.PriceStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    using Hero=PosadkaStory::Hero;
    auto& N=M.Motel;
    N=RoccoReview::Start(Plan);
    auto& V=N.Rocco;
    const auto Start=N;
    const auto Lead=M.Story.Lead=Hero::Utyug;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==6 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const int Frames=RoccoReview::Ticks/(120/Hz);
    const bool Hit=RoccoReview::Hit(Plan);
    const int Pick=RoccoReview::Choice(Plan);
    unsigned long long Seen=0;
    double Scared=0.,Dist=0.,Fast=0.,Focus=0.;
    int Listen=0,Peaks=0;
    bool Lit=false;
    for (int I=0;I<Frames;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.RoccoStops);
        assert(!Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(V.Signal==RoccoReview::Signal(Plan) && M.Story.Lead==Lead);
        Seen|=Verify(M);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const auto Path=X::Path(V);
        Scared=std::max(Scared,double(X::Fear(V)));
        Focus=std::max(Focus,Path.Focus);
        const auto Head=Parts[X::DogBase+X::Dog::Head]->Location;
        assert(Head.Z>40. && Head.Z<80.);
        if (V.Now==P::Listen)
        {
            ++Listen;
            const bool Flash=Lights[4]->Power>1.f;
            Peaks+=Flash && !Lit;
            Lit=Flash;
        }
        else assert(Lights[4]->Power==0.f);
        if (V.Now==P::After || V.Ready())
        {
            assert(V.Matched==Hit && V.Pick==Pick);
            assert(Path.Distance>=Dist);
            Fast=std::max(Fast,(Path.Distance-Dist)*Hz);
            Dist=Path.Distance;
            if (Path.X<80. && Path.X>-80.) assert(Path.Y>74.);
        }
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        RoccoReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Pick && V.Matched==Hit);
    assert(Listen==6*Hz && Peaks==3 && Scared>.95 && (Focus>.60)==Hit);
    assert(Seen==0xffff && M.User.Cuts==16 && Fast<=232.);
    assert(Dist>100. && (Dist>500.)==(!Hit || Pick==3));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.3f,%.4f,%04llx\n",
        Hz,Plan,V.Signal,Pick,Hit,Frames,M.User.Cuts,Listen,Peaks,Scared,Focus,Dist,Fast,Seen);
    V.Advance(1./Hz,0,false,true);
    assert(V.Now==P::Choice && !V.Matched && !V.Pick && M.UpdateStarlet());
    Verify(M);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.RoccoStops==1 && !M.RoofStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    assert(M.Story.Lead==Lead);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}

static int RoccoCases()
{
    RoccoWorld::Reject();
    std::puts("hz,plan,signal,pick,matched,frames,cuts,listen_frames,flares,fear,focus,stride_cm,peak_cm_s,shots_hex");
    for (int Hz:{30,60,120})
        for (int I=1;I<=RoccoReview::Plans;++I) RoccoWorld::Run(I,Hz);
    return 0;
}
