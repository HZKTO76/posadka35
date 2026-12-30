// №36. Настоящие PosadkaStarletWorld.cpp и PosadkaSpotCars.cpp.
// В стенде проверяются ключи ресурсов и компоненты, без чтения uasset.
namespace SpotWorld
{
namespace S=PosadkaSpot;
using P=S::Phase;

static S::Reading Setup(APosadkaMode& M,int Plan)
{
    Loaded.clear();Missing=-1;
    auto B=CheckoutReview::Book();
    assert(B.Record(3,true) && B.Record(1,true) && B.Record(Plan,true));
    M.Motel.Number=36;
    M.Motel.Now=Step::Bed;
    M.Motel.Spot.Begin(B,{});
    return B;
}

static void Reject()
{
    // Отсутствие любой части, камера, проп, выход из машины, потеря
    // объекта и смена ракурса другой сценой должны вернуть управление.
    for (int I=0;I<S::PartCount;++I)
    {
        APosadkaMode M(false);
        Setup(M,2);
        Missing=I;
        assert(!M.StartStarlet() && M.SpotCars.Num()==I);
        M.StopStarlet();
        assert(M.User.View==M.User.Pawn && M.SpotStops==1);
        Restored(M,true);
        for (const auto& Room:M.Stage.Rooms) for (const auto& Part:Room.Cars) assert(!Part.Alive);
    }
    for (int Fail=0;Fail<13;++Fail)
    {
        APosadkaMode M(Fail==0);
        Setup(M,2);
        if (Fail==1) M.Motel.Spot={};
        if (Fail==2) M.Stage.FailAt=2;
        if (Fail==3) M.Stage.FailEye=true;
        if (Fail==4) M.User.Refuse=true;
        if (Fail<5) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==5) M.SpotCars[3]->Alive=false;
            if (Fail==6) M.SpotCars[6]->Model=nullptr;
            if (Fail==7) M.SpotCars.pop_back();
            if (Fail==8) M.StarletLights[0]->Alive=false;
            if (Fail==9) M.User.View=&M.Other;
            if (Fail==10) M.Walker=&M.Foot;
            if (Fail==11) M.Motel.Spot={};
            if (Fail==12) M.SpotCars[9]->Registered=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.SpotStops==1 && M.User.View==(Fail==9 ? &M.Other:M.User.Pawn));
        Restored(M,true);
        for (const auto& Room:M.Stage.Rooms) for (const auto& Part:Room.Cars) assert(!Part.Alive);
    }
}

static unsigned long long Run(int Plan,int Pick,int Hz,bool Retry)
{
    APosadkaMode M(false);
    const auto B=Setup(M,Plan);
    auto& N=M.Motel;
    auto& V=N.Spot;
    const bool Ticking=M.Car->Ticking=!Retry;
    assert(M.StartStarlet() && !M.StartStarlet());
    const auto Cars=M.SpotCars;
    const auto Props=M.StarletParts;
    const auto Lights=M.StarletLights;
    const auto* Eye=M.StarletEye;
    assert(Cars.Num()==S::PartCount && Props.Num()==3 && Lights.Num()==6);
    assert(Cars[0]->Model->Path.ends_with(".SM_spot_torp"));
    assert(Cars[5]->Model->Path.ends_with(Plan==2 ? ".SM_spot_klassik":".SM_spot_klin"));
    for (int I=0;I<S::PartCount;++I)
    {
        const auto* Mesh=Cars[I];
        const auto Key=S::Asset(V,I);
        assert(IsValid(Mesh) && Mesh->Registered && Mesh->Moving && Mesh->Visible);
        assert(!Mesh->Solid && !Mesh->Overlap && !Mesh->Nav);
        assert(Mesh->Parent==&M.StarletRoom->Home && Mesh->Owner==M.StarletRoom);
        assert(Mesh->Model->Path=="/Game/Posadka/Meshes/SM_"+Key+".SM_"+Key);
    }
    unsigned long long Seen=0;
    int Frames=0,Low=0,Flashes=0;
    const int Body=Pick==1 ? 5:0;
    const double Rest=Cars[Body]->Location.Z;
    while (!V.Ready())
    {
        assert(Frames<28*Hz && Loaded.size()==S::PartCount);
        Seen|=Verify(M);
        assert(M.SpotCars==Cars && M.StarletLights==Lights && M.StarletParts==Props && M.StarletEye==Eye);
        assert(M.StarletPatient->Visible && M.StarletFriend->Visible);
        for (int I=0;I<S::PartCount;++I)
        {
            const auto Pose=S::Car(V,I);
            assert(Near(Cars[I]->Location,{Pose.X,Pose.Y,Pose.Z}) && Cars[I]->Rotation.Yaw==Pose.Yaw);
            if (I!=0 && I!=5) assert(Cars[I]->Location.Z==28.48f);
            if (I>=10)
            {
                const auto* Wheel=Cars[S::WheelForBrake(I)];
                assert(Near(Cars[I]->Location,Wheel->Location) && Cars[I]->Rotation.Yaw==Wheel->Rotation.Yaw);
            }
        }
        assert(Cars[5-Body]->Location.Z==Rest);
        if (Cars[Body]->Location.Z<Rest-5.) ++Low;
        if (S::Flash(V)>.3) ++Flashes;
        const int Cut=M.StarletCut,Count=M.User.Cuts;
        const bool Skip=Retry && !V.Assist && V.Hits==2;
        const bool Act=V.Now==P::Run && V.Hits<3 && !Skip && !(V.Assist && V.Hits==1) && V.T+1.e-6>=V.Mark();
        const int Choice=V.Now==P::Choose ? Pick:V.Now==P::Miss && V.T>.86 ? 2:0;
        V.Advance(1./Hz,Choice,Act);
        N.Clock=V.Clock;N.T=V.T;
        ++Frames;
        assert(M.UpdateStarlet() && M.User.Cuts==Count+int(M.StarletCut!=Cut));
    }
    assert(V.Pick==Pick && V.Assist==Retry && Low>Hz && Flashes>0);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%04llx\n",Hz,Plan,Pick,Retry,Frames,M.User.Cuts,Low,Flashes,Seen);
    V.Begin(B,{});N.T=N.Clock=0.;
    assert(M.UpdateStarlet() && Loaded.size()==S::PartCount && M.SpotCars==Cars && Cars[Body]->Location.Z==Rest);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn && M.SpotStops==1);
    for (const auto* Part:Cars) assert(!Part->Alive);
    Restored(M,Ticking);
    return Seen;
}
}

static int SpotCases()
{
    SpotWorld::Reject();
    // Проверить сочетания штатных и местных машин с другими ступицами.
    for (int Mask:{1,2,3}) for (int Pick:{1,2}) for (int Plan:{1,2})
    {
        APosadkaMode M(false);
        SpotWorld::Setup(M,Plan);
        M.LocalCars(Mask);
        assert(M.StartStarlet() && M.SpotCars.Num()==PosadkaSpot::PartCount);
        auto& V=M.Motel.Spot;
        V.Start(Pick);
        V.Hits=3;V.T=5.;
        assert(M.UpdateStarlet() && V.StaticCar==bool(Mask&(Pick==1 ? 2:1)));
        for (int Side:{0,1})
        {
            const auto* Body=M.SpotCars[5*Side];
            if (Mask&(1<<Side))
            {
                assert(Body->Model->Path.ends_with(Side==0 ? ".SM_drive_torp":Plan==2 ? ".SM_drive_klassik":".SM_drive_klin") && Body->Location.Z==0.);
                for (int K=0;K<4;++K)
                {
                    const auto* Imported=M.SpotCars[5*Side+1+K];
                    assert(Imported->Model->Path.ends_with(".SM_local_wheel"));
                    assert(std::abs(Imported->Location.Z-(30.+K*.2))<.00001);
                }
                assert(M.SpotCars[10+4*Side]->Model->Path.ends_with(".SM_saray_steering"));
                assert(!M.SpotCars[11+4*Side] && !M.SpotCars[12+4*Side] && !M.SpotCars[13+4*Side]);
            }
            else assert((Body->Location.Z<0.)==(Side==int(V.Guest())));
        }
        M.StopStarlet();
        Restored(M,true);
    }
    std::puts("hz,order35,show36,retry,frames,cuts,low_frames,flash_frames,shots_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Plan:{1,2,3}) for (int Pick:{1,2}) for (bool Retry:{false,true})
            Seen|=SpotWorld::Run(Plan,Pick,Hz,Retry);
        assert(Seen==0x7ffu);
    }
    return 0;
}
