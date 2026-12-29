// python3 -B Tests/ImpactPose.py --band
// Положение колеса взято из Tick. Удар по боковине задаём в ступице,
// передаём Crash в кузове и проверяем маску, соседей и место разрыва.
#include "LocalStrikeRig.h"

namespace
{
struct BeamCase
{
    const char* Label;
    double X,Gap,HalfWidth,HalfHeight;
    bool Expected;
    bool FromFlange=false,Outward=false;
    int Runs=0,Torn=0,WrongMask=0,Neighbour=0,WrongAngle=0,WrongCause=0;

    void Trial(int Id,int I,int Camber,int Direction,double Tip,bool Park)
    {
        using namespace LocalStrikeRig;
        ++Runs;
        APosadkaCar Car;
        Setup(Car,Id,Camber);
        Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
        Car.bParked=Park;
        const Station Fixture(Id,I,.32);
        Car.Drive=Fixture.R.D;
        Car.Arches=Fixture.R.Arch;
        Car.Shift[I]={.8,-.25,.4};
        Car.Travel[I]=1.3;
        Car.Toe[I]=Direction*.034;
        Car.Spin[I]=Direction*1.573;
        auto& D=Car.Drive;
        D.Tyres.Angle=Tip;
        D.Steer=.32*Direction;
        D.BodyPitch=.020*Direction;
        D.BodyRoll=.028*Direction;
        Car.Ride.Applied.Value[1]=10;
        Car.Ride.Drop=1.7;
        Car.Ride.Left=D.WheelAngle(Car.WheelBase(0).Y*.01);
        Car.Ride.Right=D.WheelAngle(Car.WheelBase(1).Y*.01);
        Car.Present({});

        const auto& Shell=Car.Body->pose;
        const auto& Hub=Car.Hubs[I]->pose;
        const double Side=I%2 ? 1. : -1.;
        const double Flange=.01*D.Tyres.Flange(I)*D.Tyres.RimScale;
        const double Z=(FromFlange ? Flange : D.Spec.WheelRadius)+Gap;
        const FVector Site{X*Direction*100.,Side*Car.Arches.Wheel[I].Width,100.*Z};
        const FVector Hit=Shell.InverseTransformPosition(Hub.TransformPosition(Site))*.01;
        const auto Face=Hub.rotation.RotateVector({0.,Outward ? Side:-Side,0.}).GetSafeNormal2D();
        const FVector Aim=Shell.InverseTransformVectorNoScale(Face);
        Car.Crash(Hit,Aim,16.,HalfWidth,0.,HalfHeight);

        const auto& T=D.Tyres;
        const auto& Cut=T.Carcass[I];
        WrongMask+=T.Mask!=(Expected ? 1u<<I : 0u);
        for (int K=0;K<4;++K)
        {
            const auto& Cord=T.Carcass[K];
            const auto& Bead=T.Bead[K];
            if (T.Air[K]!=1. || ((K!=I || !Expected) &&
                (Cord.Fatigue || Cord.Tear || Cord.SecondTear || Bead.Shift || Bead.FlexJ))) ++Neighbour;
        }
        if (!Cut.Tear) return;
        ++Torn;
        WrongCause+=Cut.Cause!=PosadkaTyres::Failure::Sidewall || Cut.SecondTear!=0.;
        // Прорезь поворачиваем вместе с мешем из Tick. Продолжение её радиуса
        // пересекает проекцию грани в кольце между закраиной и плечом.
        const auto& Wheel=Car.Wheels[I]->pose;
        const FVector Ray{std::cos(Cut.Angle),0.,std::sin(Cut.Angle)};
        const FVector Radial=Hub.InverseTransformVectorNoScale(Wheel.rotation.RotateVector(Ray));
        const auto Across=FVector::CrossProduct(FVector::UpVector,Aim).GetSafeNormal2D();
        FVector Corner[4];
        for (int K=0;K<4;++K)
        {
            const double A=(K==1 || K==2) ? HalfWidth : -HalfWidth;
            const double H=K<2 ? -HalfHeight : HalfHeight;
            const auto Edge=Shell.TransformPosition((Hit+Across*A+FVector::UpVector*H)*100.);
            Corner[K]=Hub.InverseTransformPosition(Edge)*.01;
        }
        const auto Cross=[&](FVector V){return V.X*Radial.Z-V.Z*Radial.X;};
        double Low=1.,High=-1.;
        const auto Add=[&](FVector V)
        {
            const double R=FVector::DotProduct(V,Radial);
            Low=std::min(Low,R);
            High=std::max(High,R);
        };
        for (int K=0;K<4;++K)
        {
            const auto A=Corner[K],B=Corner[(K+1)%4];
            const double U=Cross(A),V=Cross(B);
            if (std::abs(U)<1.e-9) Add(A);
            if (U*V<0.) Add(A+(B-A)*(U/(U-V)));
        }
        WrongAngle+=!std::isfinite(Cut.Angle) || High<Flange-1.e-9 || Low>D.Spec.WheelRadius+1.e-9;
    }
};
}

int main()
{
    BeamCase Trials[]={
        {"edge", 0.,.02,.18,.09,true},
        {"offset",.14,.02,.045,.09,true},
        {"above_rim",0.,-.05,.04,.09,true,true},
        {"direct",0.,-.027,.04,.02,true},
        {"centre_only",0.,.02,.18,0.,false},
        {"thin",0.,.02,.18,.01,false},
        {"clear",0.,.15,.18,.09,false},
        {"ahead",.62,.02,.18,.09,false},
        {"rim",0.,-.105,.04,.06,false,true},
        {"outward",0.,.02,.18,.09,false,false,true}
    };
    std::cout<<"case,poses,expected_torn,torn,wrong_mask,unwanted_effects,wrong_angle,wrong_cause\n";
    bool Error=false;
    for (auto& T:Trials)
    {
        for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int I=0;I<4;++I)
        for (int Camber:{0,10,20}) for (int Dir:{-1,1}) for (double Tip:{0.,.06})
        for (bool Park:{false,true}) T.Trial(Id,I,Camber,Dir,Tip,Park);
        const int Target=T.Expected ? T.Runs : 0;
        std::cout<<T.Label<<','<<T.Runs<<','<<Target<<','<<T.Torn<<','<<T.WrongMask<<','
                 <<T.Neighbour<<','<<T.WrongAngle<<','<<T.WrongCause<<'\n';
        Error|=T.Torn!=Target || T.WrongMask || T.Neighbour || T.WrongAngle || T.WrongCause;
    }
    return Error || !std::cout;
}
