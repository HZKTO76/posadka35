namespace RotorWorld
{
namespace X=PosadkaRotor;
using P=X::Phase;

static void Reject()
{
    using Hero=PosadkaStory::Hero;
    constexpr bool Friend=false;
    for (int Fail=0;Fail<27;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        const auto Wrong=Friend ? Hero::Tsarev:Hero::Utyug;
        M.Motel=RotorReview::Start(Friend ? 11:1);
        if (Fail==1) M.Motel.Rotor={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=int(X::DogBase)+int(X::Hound::Head);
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
            if (Fail==10) M.Motel.Rotor={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[int(X::DogBase)+int(X::Hound::Head)]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[5]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[int(X::DogBase)+int(X::Hound::ArmL)]->Alive=false;
            if (Fail==21) M.Story.Lead=Wrong;
            if (Fail==22) M.StarletParts[int(X::DogBase)+int(X::Hound::EarR)]->Alive=false;
            if (Fail==23) M.StarletParts[int(X::DogBase)+int(X::Hound::Tail)]->Alive=false;
            if (Fail==24) M.StarletParts[int(X::DogBase)+int(X::Hound::FootL)]->Alive=false;
            if (Fail==25) M.StarletParts[int(X::DogBase)+int(X::Hound::Body)]->Alive=false;
            if (Fail==26) M.StarletParts[int(X::DogBase)+int(X::Hound::Jaw)]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.RotorStops==1 && !M.RoofStops && !M.PriceStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    using Hero=PosadkaStory::Hero;
    auto& N=M.Motel;
    N=RotorReview::Start(Plan);
    auto& V=N.Rotor;
    const auto Start=N;
    const auto Lead=M.Story.Lead=Hero::Tsarev;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==6 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const int Frames=RotorReview::Ticks/(120/Hz);
    const bool Clean=RotorReview::Smooth(Plan);
    const int Pick=RotorReview::Choice(Plan);
    unsigned long long Seen=0;
    int Hover=0,Locked=0;
    double Last=-1.,Fast=0.,LastClock=0.;
    for (int I=0;I<Frames;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.RotorStops);
        assert(Writer->Visible && Friend->Visible==X::Aboard(V) && !Writer->Utug && Friend->Utug);
        assert(V.Signal==RotorReview::Signal(Plan) && M.Story.Lead==Lead);
        Seen|=Verify(M);
        for (int J=0;J<Lights.Num();++J)
            assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        const double At=X::DistanceFlown(V);
        assert(At>=Last && At<=X::FlightMetres && X::Elevation(V)>=X::FieldZ-1.e-8);
        Last=At;
        if (V.Now==P::Hover)
        {
            ++Hover;Locked+=V.Locked();Fast=std::max(Fast,std::abs(V.Speed));
            assert(Parts[X::Buoys]->Visible && !Parts[X::City]->Visible);
            assert(std::abs(Parts[X::Buoys]->Location.Y-31.+100.*V.Offset)<1.e-5);
        }
        if (V.Now>=P::Call) assert(V.Smooth==Clean);
        if (V.Now>=P::After) assert(V.Pick==Pick);
        if (I) assert(std::abs(V.Clock-LastClock-1./Hz)<1.e-7);
        LastClock=V.Clock;
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        RotorReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Pick && V.Smooth==Clean && Locked>Hz);
    assert(Hover==(Clean ? 4:10)*Hz && Fast>2.3 && Fast<=2.4);
    const auto Expected=0x11ffffull | (1ull<<17) | (1ull<<(Pick==1 ? 18:19));
    assert(Seen==Expected && M.User.Cuts==20);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.5f,%.3f,%06llx\n",
        Hz,Plan,V.Signal,Pick,Clean,Frames,M.User.Cuts,Hover,Locked,Fast,Last,Seen);
    V.Advance(1./Hz,0,false,true);
    assert(V.Now==P::Choice && V.Smooth==Clean && !V.Pick && M.UpdateStarlet());
    Verify(M);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.RotorStops==1 && !M.RoofStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    assert(M.Story.Lead==Lead);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}

static int RotorCases()
{
    RotorWorld::Reject();
    std::puts("hz,plan,signal,pick,smooth,frames,cuts,hover_frames,locked_frames,max_speed_mps,metres,shots_hex");
    for (int Hz:{30,60,120})
        for (int I=1;I<=RotorReview::Plans;++I) RotorWorld::Run(I,Hz);
    return 0;
}
