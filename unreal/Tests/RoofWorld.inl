namespace RoofWorld
{
namespace X=PosadkaRoof;
using P=X::Phase;

static void Reject()
{
    using Hero=PosadkaStory::Hero;
    for (bool Friend:{false,true}) for (int Fail=0;Fail<27;++Fail)
    {
        APosadkaMode M(Fail==0);
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        const auto Wrong=Friend ? Hero::Tsarev:Hero::Utyug;
        M.Motel=RoofReview::Start(Friend ? 11:1);
        if (Fail==1) M.Motel.Roof={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Keycap;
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
            if (Fail==10) M.Motel.Roof={};
            if (Fail==11) M.StarletFriend->Utug=false;
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) M.StarletPatient->Utug=true;
            if (Fail==15) M.StarletParts[X::Keycap]->Alive=false;
            if (Fail==16) M.User.View=&M.Other;
            if (Fail==17) M.StarletLights[7]->Alive=false;
            if (Fail==18) M.StarletEye->Destroy();
            if (Fail==19) M.StarletRoom->Destroy();
            if (Fail==20) M.StarletParts[X::Lid]->Alive=false;
            if (Fail==21) M.Story.Lead=Wrong;
            if (Fail==22) M.StarletParts[X::Streamer]->Alive=false;
            if (Fail==23) M.StarletParts[X::Cabinet]->Alive=false;
            if (Fail==24) M.StarletParts[X::Host]->Alive=false;
            if (Fail==25) M.StarletParts[X::City]->Alive=false;
            if (Fail==26) M.StarletParts[X::Lug]->Alive=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.RoofStops==1 && !M.GraceStops && !M.PriceStops);
        if (Fail==16) assert(M.User.View==&M.Other);
        if (Fail==13) assert(M.User.View==M.User.Pawn);
    }
}

// Доля полукадра, занятая самой удалённой от центра вершиной стропы.
// Проекция камеры из мира после UpdateStarlet. Здесь не проверяем окклюзию.
static double RibbonExtent(const APosadkaMode& M)
{
    static const auto Mesh=X::Part(X::Streamer);
    const auto* Flag=M.StarletParts[X::Streamer];
    const auto* Eye=M.StarletEye;
    const FVector From=Eye->GetActorLocation()-M.StarletRoom->GetActorLocation();
    const auto Unit=[](FVector V)
    {
        const double D=std::sqrt(V.SizeSquared());
        return FVector{V.X/D,V.Y/D,V.Z/D};
    };
    const auto Dot=[](FVector A,FVector B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;};
    const auto F=Unit(Eye->Axis),R=Unit({-F.Y,F.X,0.});
    const FVector U{-F.Z*R.Y,F.Z*R.X,F.X*R.Y-F.Y*R.X};
    constexpr double Rad=3.141592653589793/180.;
    const auto* Lens=M.StarletEye->GetCameraComponent();
    const double Scale=std::tan(.5*Lens->Fov*Rad);
    const double Tilt=Rad*Flag->Rotation.Pitch,Turn=Rad*Flag->Rotation.Yaw;
    const double C=std::cos(Tilt),S=std::sin(Tilt),A=std::cos(Turn),B=std::sin(Turn);
    double Limit=0.;
    for (const auto& Vertex:Mesh.Vertices)
    {
        const auto& XYZ=Vertex.Position;
        const double Front=XYZ[0]*C-XYZ[2]*S;
        const FVector V=Flag->Location+FVector{Front*A-XYZ[1]*B,Front*B+XYZ[1]*A,XYZ[0]*S+XYZ[2]*C}-From;
        const double Width=Dot(V,F)*Scale;
        assert(Width>0.);
        Limit=std::max(Limit,std::max(std::abs(Dot(V,R)),std::abs(Dot(V,U))*Lens->Ratio)/Width);
    }
    return Limit;
}

static void Run(int Plan,int Hz)
{
    APosadkaMode M(false);
    using Hero=PosadkaStory::Hero;
    auto& N=M.Motel;
    N=RoofReview::Start(Plan);
    auto& V=N.Roof;
    const auto Start=N;
    const auto Lead=M.Story.Lead=V.Partner ? Hero::Utyug:Hero::Tsarev;
    const bool Ticking=M.Car->Ticking=Plan%2==0;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    const auto* Writer=M.StarletPatient;
    const auto* Friend=M.StarletFriend;
    assert(Parts.Num()==X::Total && Lights.Num()==8 && M.Stage.Guests.empty() && !M.SpotCars.Num());
    const auto* Key=Parts[X::Keycap];
    const auto* Flag=Parts[X::Streamer];
    const auto* Lid=Parts[X::Lid];
    const bool Got=RoofReview::Hit(Plan);
    const int Pick=RoofReview::Choice(Plan);
    const int Frames=RoofReview::Ticks/(120/Hz);
    const auto Initial=Key->Location;
    unsigned long long Seen=0;
    int Listen=0,Ready=0,Press=0,Bounces=0;
    double Travel=0.,Lift=0.,Reach=0.,Low=1.,High=0.;
    for (int I=0;I<Frames;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(M.StarletPatient==Writer && M.StarletFriend==Friend && !M.RoofStops);
        assert(Writer->Visible && Friend->Visible && !Writer->Utug && Friend->Utug);
        assert(Writer->Location.Y==47. && Friend->Location.Y==-47.);
        assert(V.Signal==RoofReview::Signal(Plan) && M.Story.Lead==Lead && V.Partner==(Lead==Hero::Utyug));
        for (int J=0;J<Lights.Num();++J)
        {
            const auto* Lamp=Lights[J];
            assert(Lamp->Visible && Lamp->Shadows==(J<2));
            const double Level=double(Lamp->Power)/Story::RoofBay[J].Flux;
            if (J==2 || J==3)
            {
                assert(Level>.63999 && Level<1.00001);
                assert(std::abs(Level-(.82+.18*std::cos(V.Clock*3.14)))<1.e-5);
                Low=std::min(Low,Level);High=std::max(High,Level);
            }
            else assert(Level==1.);
        }
        for (const auto* Part:Parts) assert(Part->Visible);
        Seen|=Verify(M);
        assert(Near(Flag->Location,At(X::Vane)) && Near(Lid->Location,At(X::Hinge)));
        assert(std::abs(Flag->Rotation.Pitch-(-28.+33.*V.Wind()))<1.e-6);
        assert(std::abs(Flag->Rotation.Yaw-(128.+8.*std::sin(V.Clock*5.)))<1.e-6);
        if (V.Now==P::Listen)
        {
            ++Listen;
            assert(Lid->Rotation.Pitch<=0. && Lid->Rotation.Pitch>=-24.);
            Lift=std::max(Lift,-Lid->Rotation.Pitch);
            if (V.T>=2.8 && V.T<4.2) assert(X::Grip(V)==1.f && M.StarletCut==838);
            if (M.StarletCut==838) Reach=std::max(Reach,RibbonExtent(M));
            if (V.Window())
            {
                assert(V.T+1.e-6>=3.3 && V.T+1.e-6<4.1 && std::abs(Flag->Rotation.Pitch)<5.01);
                assert(Lid->Rotation.Pitch < -23.);
                ++Ready;
            }
            if (V.Matched && V.T>=V.Hit+.15) assert(Lid->Rotation.Pitch==0.);
            if (V.T>4.25 && V.T<4.43 && Lid->Rotation.Pitch<-2.) ++Bounces;
            if (V.T>=4.44) assert(Lid->Rotation.Pitch==0.);
            // Цель IK над клавишей и ход клавиши, без подмены проверкой пальцев на сетке.
            const double Down=Initial.Z-Key->Location.Z;
            const auto Tip=X::Touch(V);
            const double Gap=Tip.Z-X::KeyTop.Z+Down;
            assert(Down>=0. && Down<=.30001 && Gap>=-1.e-5 && Gap<=.68001);
            assert(Tip.X==X::KeyTop.X && Tip.Y==X::KeyTop.Y);
            if (V.Hit<0. || V.T>V.Hit+.63) assert(Down==0. && Gap>.67);
            if (Down>.01)
            {
                assert(Got && V.Matched && M.StarletCut==838 && X::Grip(V)==1.f);
                if (Down>.29) assert(Gap<1.e-5);
                ++Press;
            }
            Travel=std::max(Travel,Down);
        }
        else assert(Near(Key->Location,Initial) && Lid->Rotation.Pitch==0.);
        if (V.Now==P::After || V.Now==P::Choice || V.Now==P::Source || V.Ready())
            assert(V.Heard && V.Matched==Got && V.Pick==((V.Now==P::Source || V.Ready()) ? Pick:0));
        if (V.Now==P::After && V.T>=2.) assert(X::Grip(V)==0.f);
        if (V.Now==P::Source && V.Part()==1)
            assert(V.Say().Actor==(V.Partner ? X::Voice::Utug:X::Voice::Tsarev));
        const int Old=M.StarletCut,Cuts=M.User.Cuts;
        RoofReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet() && M.User.Cuts==Cuts+int(Old!=M.StarletCut));
    }
    assert(V.Ready() && V.Pick==Pick && V.Matched==Got && V.Heard);
    assert(Listen==27*Hz/5 && Ready==(Got ? 2*Hz/5+1:4*Hz/5) && (Press>0)==Got && (Bounces>0)!=Got);
    assert(std::abs(Travel-(Got ? .3:0.))<1.e-5 && Lift==24.);
    assert(High>.999 && Low<.641 && Reach>0. && Reach<1.);
    assert(Seen==(1ull<<19)-1 && M.User.Cuts==19);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.2f,%.6f,%.4f,%.4f,%05llx\n",
        Hz,Plan,V.Partner,V.Signal,Pick,Got,Frames,M.User.Cuts,Listen,Ready,Press,Bounces,
        Travel*10.,Lift,Reach,Low,High,Seen);
    const auto Step=[&](bool E,bool Tab)
    {
        V.Advance(1./Hz,0,E,Tab);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        Verify(M);
    };
    Step(false,true);
    assert(V.Now==P::Choice && V.Heard && V.Matched==Got && !V.Pick);
    assert(Near(Key->Location,Initial) && Lid->Rotation.Pitch==0.);
    if (!Got)
    {
        // Нажатие до порыва двигает клавишу, но не закрывает люк.
        // После Tab повторно проходим всё окно вплоть до стыка с After.
        N=RoofReview::At(Plan,21.);
        assert(M.UpdateStarlet() && Lid->Rotation.Pitch==-24.);
        Step(true,false);
        for (int J=0;J<Hz/5;++J) Step(false,false);
        assert(V.CanRetry() && Key->Location.Z<Initial.Z-.29 && Lid->Rotation.Pitch==-24.);
        Step(false,true);
        assert(V.Retried && V.Hit<0. && !V.T && Near(Key->Location,Initial) && !Lid->Rotation.Pitch);
        for (int J=0;J<27*Hz/5;++J)
        {
            Step(J==33*Hz/10,false);
            if (M.StarletCut==838) assert(RibbonExtent(M)<1.);
        }
        assert(V.Now==P::After && V.Heard && V.Matched && M.StarletCut==839 && !Lid->Rotation.Pitch);
    }
    N=Start;assert(M.UpdateStarlet());Verify(M);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.RoofStops==1 && !M.GraceStops && M.User.View==M.User.Pawn && !Writer->Alive && !Friend->Alive);
    assert(M.Story.Lead==Lead);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
}
}

static int RoofCases()
{
    RoofWorld::Reject();
    std::puts("hz,plan,partner,signal,pick,matched,frames,cuts,listen_frames,window_frames,press_frames,bounce_frames,key_mm,lid_deg,ribbon_extent,beacon_min,beacon_max,shots_hex");
    for (int Hz:{30,60,120})
        for (int Plan=1;Plan<=RoofReview::Plans;++Plan) RoofWorld::Run(Plan,Hz);
    return 0;
}
