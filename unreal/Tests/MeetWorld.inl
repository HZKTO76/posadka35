// №67. Настоящий жизненный цикл StarletWorld с заменой объектов UE.
namespace MeetWorld
{
namespace X=PosadkaMeet;
static void Setup(APosadkaMode& M,int Plan)
{
    Missing=-1;Loaded.clear();
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    M.Motel=MeetReview::Start(Plan);
}
static void Reject()
{
    for (int I=0;I<PosadkaSpot::PartCount;++I)
    {
        APosadkaMode M(false);
        Setup(M,2);Missing=I;
        assert(!M.StartStarlet() && M.SpotCars.Num()==I);
        M.StopStarlet();Restored(M,true);
        for (const auto& R:M.Stage.Rooms) for (const auto& C:R.Cars) assert(!C.Alive);
    }
    for (int Fail=0;Fail<23;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Meet={};
        if (Fail==2) M.Stage.FailRoom=true;
        if (Fail==3) M.Stage.FailAt=X::Rule;
        if (Fail==4) M.Stage.FailEye=true;
        if (Fail==5) M.User.Refuse=true;
        if (Fail==18) M.Story.Lead=PosadkaStory::Hero::Tsarev;
        if (Fail<6 || Fail==18) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==6) M.User.View=&M.Other;
            if (Fail==7) M.Walker=&M.Foot;
            if (Fail==8) M.Motel.Meet={};
            if (Fail==9) M.StarletFriend->Utug=false;
            if (Fail==10) M.StarletParts.pop_back();
            if (Fail==11) M.User.Pawn=&M.Other;
            if (Fail==12) M.StarletPatient->Utug=true;
            if (Fail==13) M.StarletParts[X::Finger]->Alive=false;
            if (Fail==14) M.StarletParts[X::Rule]->Alive=false;
            if (Fail==15) M.StarletLights[6]->Alive=false;
            if (Fail==16) M.StarletEye->Destroy();
            if (Fail==17) M.StarletRoom->Destroy();
            if (Fail==19) M.Story.Lead=PosadkaStory::Hero::Tsarev;
            if (Fail==20) M.SpotCars[0]->Alive=false;
            if (Fail==21) M.SpotCars[2]->Model=nullptr;
            if (Fail==22) M.SpotCars.pop_back();
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();Restored(M,true);
        assert(M.MeetStops==1 && !M.SuiteStops && !M.FundStops && !M.WarmStops);
        if (Fail==6) assert(M.User.View==&M.Other);
        if (Fail==11) assert(M.User.View==M.User.Pawn);
    }
}

static unsigned long long Skip()
{
    APosadkaMode M(false);
    Setup(M,1);
    auto& N=M.Motel;
    N=MeetReview::At(1,10.);
    auto& V=N.Meet;
    assert(V.Now==X::Phase::Dial && M.StartStarlet());
    unsigned long long Seen=Verify(M);
    const auto Change=[&](bool E=false,bool Tab=false)
    {
        V.Advance(.05,0,E,Tab);
        N.T=V.T;N.Clock=V.Clock;
        assert(M.UpdateStarlet());
        Seen|=Verify(M);
    };
    Change(true);
    assert(V.Now==X::Phase::Miss && V.Error==3);
    for (int I=0;I<48;++I) Change();
    assert(V.Now==X::Phase::Dial && V.Missed);
    Change(false,true);
    assert(V.Now==X::Phase::Mark && !V.Measured);
    for (int I=0;I<144;++I) Change();
    assert(V.Now==X::Phase::Choose && M.SpotCars[0]->Location.Z==.4f);
    Change(false,true);
    assert(V.Now==X::Phase::Dial && !V.Marked);
    M.StopStarlet();Restored(M,true);
    return Seen;
}

static unsigned long long Run(int Hz,int Plan,int Mask)
{
    APosadkaMode M(false);
    Setup(M,Plan);
    auto& N=M.Motel;
    // После показа клина в №36 соперником должна остаться классика.
    N.Spot.Kit=true;M.LocalCars(Mask);
    const auto Start=N;
    const bool Ticking=M.Car->Ticking=Plan!=2;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Parts=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto Cars=M.SpotCars;
    const auto* Eye=M.StarletEye;
    assert(Parts.Num()==X::Total && Lights.Num()==9 && M.Stage.Guests.empty());
    assert(Cars.Num()==PosadkaSpot::PartCount);
    FVector Origin[PosadkaSpot::PartCount]{};
    double Angle[PosadkaSpot::PartCount]{};
    const int Expected=PosadkaSpot::PartCount-3*((Mask&1)+((Mask&2)>>1));
    for (int I=0;I<Cars.Num();++I)
    {
        const auto* Mesh=Cars[I];
        const int Side=PosadkaSpot::SideIndex(I);
        if (Mask&(1<<Side))
        {
            if (I>=10 && (I-10)%4) {assert(!Mesh);continue;}
            assert(Mesh && Mesh->Registered);
            const auto& Name=Mesh->Model->Path;
            if (I>=10) assert(Name.ends_with(".SM_saray_steering"));
            else if (I%5)
            {
                assert(Name.ends_with(".SM_local_wheel"));
                assert(std::abs(Mesh->Location.Z-30.-(I%5-1)*.2)<.00001);
            }
            else assert(Name.ends_with(I==0 ? ".SM_drive_torp":".SM_drive_klassik") && Mesh->Location.Z==0.);
        }
        else
        {
            const auto Key=PosadkaSpot::Asset({},I);
            assert(Mesh && Mesh->Model->Path=="/Game/Posadka/Meshes/SM_"+Key+".SM_"+Key);
        }
        Origin[I]=Mesh->Location;Angle[I]=Mesh->Rotation.Yaw;
    }
    double Body=0.,Wheel=0.;
    unsigned long long Seen=0;
    int Moving=0;
    for (int I=0;I<MeetReview::Length*Hz;++I)
    {
        assert(M.StarletEye==Eye && M.StarletLights==Lights && M.StarletParts==Parts);
        assert(!M.StarletPatient->Visible && M.StarletFriend->Visible);
        assert(!N.Lobby() && !M.MeetStops && M.SpotCars==Cars && int(Loaded.size())==Expected);
        for (int J=0;J<Lights.Num();++J) assert(Lights[J]->Visible && Lights[J]->Shadows==(J<2));
        for (int J=0;J<Cars.Num();++J)
        {
            const bool Local=(Mask&(1<<PosadkaSpot::SideIndex(J)))!=0;
            if (Local && J>=10 && (J-10)%4) {assert(!Cars[J]);continue;}
            const auto P=Cars[J]->Location;
            const bool Lower=J==0 || (Local && J==10);
            assert(Cars[J]->Rotation.Yaw==Angle[J] && P.X==Origin[J].X && P.Y==Origin[J].Y);
            const double Mm=10.*(Origin[J].Z-P.Z);
            assert(std::abs(Mm-(Lower ? N.Meet.DropMm():0.))<1.e-4);
            if (J==0) Body=std::max(Body,Mm);
            if (J==10) Wheel=std::max(Wheel,Mm);
            if (!Local && J!=0 && J!=5) assert(P.Z==28.48f);
            if (!Local && J>=10) assert(Near(P,Cars[PosadkaSpot::WheelForBrake(J)]->Location));
        }
        assert(std::abs(Parts[X::Finger]->Location.Z+.1*N.Meet.DropMm()-17.9)<1.e-5);
        if (Parts[X::Valve]->Location.Z<107.65) ++Moving;
        Seen|=Verify(M);
        MeetReview::Next(N,Plan,I*120/Hz,Hz);
        assert(M.UpdateStarlet());
    }
    assert(N.Meet.Ready() && N.Meet.Pick==Plan && Moving>2*Hz && Moving<6*Hz);
    assert(std::abs(Body-45.)<.001 && std::abs(Wheel-(Mask&1 ? 45.:0.))<.001);
    std::printf("%d,%d,%d,%d,%d,%06llx,%d,%.3f,%.3f\n",Hz,Plan,MeetReview::Length*Hz,M.User.Cuts,Moving,Seen,Mask,Body,Wheel);
    N=Start;assert(M.UpdateStarlet());Verify(M);
    assert(Near(Cars[0]->Location,Origin[0]) && Near(Cars[10]->Location,Origin[10]) && int(Loaded.size())==Expected);
    M.StopStarlet();Restored(M,Ticking);
    assert(M.MeetStops==1 && !M.ScoreStops && !M.SpotStops && M.User.View==M.User.Pawn);
    for (const auto* Car:Cars) assert(!Car || !Car->Alive);
    for (const auto* Part:Parts) assert(!Part->Alive);
    for (const auto* Light:Lights) assert(!Light->Alive);
    return Seen;
}
}
static int MeetCases()
{
    MeetWorld::Reject();
    const auto Other=MeetWorld::Skip();
    std::puts("hz,plan,frames,cuts,pressed_frames,shots_hex,local_mask,body_drop_mm,steering_drop_mm");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=Other;
        for (int Mask:{0,1,2,3}) for (int Plan:{1,2,3}) Seen|=MeetWorld::Run(Hz,Plan,Mask);
        assert(Seen==(1ull<<22)-1);
    }
    return 0;
}
