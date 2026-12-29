// python3 -B Tests/ImpactPose.py --floor
// Повторный удар по спущенной боковине. Плоскость известна в мире UE,
// прямоугольник задан в ступице и передан в извлечённый Crash через кузов.
#include "LocalStrikeRig.h"

namespace
{
enum class State { Ground,Free,Missing,NoOrigin,Parked,Tipped };
struct Trial
{
    const char* Name;
    State Mode;
    double X,Z,Width,Height,Slope;
    bool Hit;
    bool Upper=false;
    int Count=0,Cuts=0,Unseated=0,FalseWear=0,Other=0,WrongSite=0;
    double Lowest=1.e6,Highest=-1.e6;

    void Run(int Id,int I,int Sense)
    {
        using namespace LocalStrikeRig;
        ++Count;
        APosadkaCar Car;
        Setup(Car,Id,Sense ? 10 : 0);
        Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
        Car.bParked=Mode==State::Parked;
        const Station Bench(Id,I,.32);
        Car.Drive=Bench.R.D;
        Car.Arches=Bench.R.Arch;
        auto& D=Car.Drive;
        auto& T=D.Tyres;
        Check(T.Pierce(I),"puncture");
        for (int Step=0;Step<480;++Step) T.Leak(PosadkaDrive::StepTime,0.);
        Check(T.Air[I]==0. && T.Collapse(I)>0. && !T.Carcass[I].Tear,"deflation");
        T.Angle=Mode==State::Tipped ? .14 : 0.;
        D.Yaw=.68;
        D.Pitch=Sense*.055;
        D.Roll=Sense*.088;
        D.Steer=Sense*.31;
        D.BodyPitch=.018*Sense;
        D.BodyRoll=.022*Sense;
        Car.Ride.Left=D.WheelAngle(Car.WheelBase(0).Y*.01);
        Car.Ride.Right=D.WheelAngle(Car.WheelBase(1).Y*.01);
        Car.Travel[I]=-.8;
        Car.Shift[I]={.36,-.25,-.44};
        Car.Spin[I]=Sense*1.569;
        const FVector Origin{-105114.,-39967.,87.4};
        Car.Present(Origin);
        const auto& Body=Car.Body->pose;
        const auto& Hub=Car.Hubs[I]->pose;
        const auto Bank=Car.RoadRotation().Quaternion();
        const auto InWorld=[&](FVector V){return Origin+Bank.RotateVector(Hub.TransformPosition(V));};
        const auto InBody=[&](FVector V){return Body.InverseTransformVectorNoScale(Hub.rotation.RotateVector(V));};
        const double Side=I%2 ? 1. : -1.;
        const double Y=Side*Car.Arches.Wheel[I].Width;
        const double Scale=T.RimScale;
        // 28,08 см до дороги без падения давления. На внешней сетке
        // протектор до 28,48 см, в контролях оставляем запас более 6 мм.
        const double Floor=-28.08*Scale*(1.-T.Collapse(I));
        const FVector Normal=Bank.RotateVector(Hub.rotation.RotateVector({Slope,0.,std::sqrt(1.-Slope*Slope)}));
        const FPlane Plane(InWorld({0.,Y,Floor}),Normal);
        Car.RimFloor[I]=Mode==State::Missing ? FPlane{} : Plane;
        Car.ContactPatch[I]=Mode!=State::Free;
        const FVector Site{X*Scale,Y,(Upper ? -Floor:Floor)+Z*Scale};
        for (double A:{-Width,Width}) for (double H:{-Height,Height})
        {
            const double Gap=10.*Plane.PlaneDot(InWorld(Site+FVector{A*Scale,0.,H*Scale}));
            Lowest=std::min(Lowest,Gap);
            Highest=std::max(Highest,Gap);
        }
        const FVector P=Body.InverseTransformPosition(Hub.TransformPosition(Site))*.01;
        const FVector N=InBody({0.,-Side,0.});
        const auto A=InBody(FVector::ForwardVector),V=InBody(FVector::UpVector);
        const PosadkaDamage::StrikeAxes Axes{{A.X,A.Y,A.Z},{V.X,V.Y,V.Z}};
        Car.Crash(P,N,16.,.01*Width*Scale,0.,.01*Height*Scale,Axes,Mode==State::NoOrigin ? nullptr:&Origin);
        const auto& Cut=T.Carcass[I];
        Cuts+=Cut.Tear>0.;
        Unseated+=T.Bead[I].Shift!=0.;
        FalseWear+=!Hit && (Cut.Fatigue || T.Bead[I].FlexJ);
        Other+=T.Mask!=(1u<<I) || T.Air[I]!=0. || Cut.SecondTear!=0.;
        for (int K=0;K<4;++K)
            if (K!=I && (T.Air[K]!=1. || T.Carcass[K].Fatigue || T.Bead[K].Shift || T.Bead[K].FlexJ)) ++Other;
        if (Cut.Tear)
        {
            const double Angle=Cut.Angle-Car.Spin[I];
            WrongSite+=Cut.Cause!=PosadkaTyres::Failure::Sidewall || !std::isfinite(Angle) ||
                ((std::sin(Angle)>0.)!=Upper) || (X>0. && std::cos(Angle)<=0.);
        }
    }
};
}

int main()
{
    using S=State;
    // Сантиметры в исходном масштабе, Z от плоскости под ступицей.
    // У последних двух граней те же координаты, разный наклон дороги.
    Trial Tests[]={
        {"below",S::Ground,0.,-2.6,3.,1.,0.,false},
        {"above",S::Ground,0.,2.6,3.,1.,0.,true,true},
        {"partial",S::Ground,0.,-1.2,3.,3.6,0.,true},
        {"air",S::Free,0.,-2.6,3.,1.,0.,true},
        {"no_floor",S::Missing,0.,-2.6,3.,1.,0.,true},
        {"no_origin",S::NoOrigin,0.,-2.6,3.,1.,0.,true},
        {"parked",S::Parked,0.,-2.6,3.,1.,0.,true},
        {"tilted",S::Tipped,0.,-2.6,3.,1.,0.,true},
        {"grade_miss",S::Ground,10.,-1.,1.2,.5,-.27,false},
        {"grade_hit",S::Ground,10.,-1.,1.2,.5,.27,true}
    };
    std::cout<<"case,poses,min_gap_mm,max_gap_mm,expected_torn,torn,bead,unexpected_wear,other,wrong_site\n";
    bool Error=false;
    for (auto& T:Tests)
    {
        for (int Id=0;Id<PosadkaLineup::Count;++Id)
            for (int I=0;I<4;++I) for (int Sense:{-1,0,1}) T.Run(Id,I,Sense);
        const int Target=T.Hit ? T.Count:0;
        std::cout<<T.Name<<','<<T.Count<<','<<T.Lowest<<','<<T.Highest<<','<<Target<<','<<T.Cuts<<','
                 <<T.Unseated<<','<<T.FalseWear<<','<<T.Other<<','<<T.WrongSite<<'\n';
        Error|=T.Cuts!=Target || T.Unseated!=Target || T.FalseWear || T.Other || T.WrongSite;
    }
    return Error || !std::cout;
}
