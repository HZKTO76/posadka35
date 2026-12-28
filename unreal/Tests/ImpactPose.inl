// Задаём удар по известному месту на боковине фактически установленного
// колеса. Возвращаем эту точку в систему кузова, как при контакте в MoveSwept.
#include "LocalStrikeRig.h"

struct CaseCount
{
    int Count=0,Missed=0,Wrong=0,Repeat=0;
    double Worst=0.;
    void Trial(int Id,int I,int Camber,int Direction,double Tip,bool Park,double At,double Limit)
    {
        using namespace LocalStrikeRig;
        ++Count;
        APosadkaCar Car;
        Setup(Car,Id,Camber);
        Car.bParked=Park;
        Station B(Id,I,.32);
        Car.Drive=B.R.D;
        Car.Arches=B.R.Arch;
        Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
        Car.Shift[I]={.8,-.25,.4};
        Car.Travel[I]=1.3;
        Car.Toe[I]=Direction*.034;
        Car.Spin[I]=Pi-.002-At;
        auto& D=Car.Drive;
        D.Tyres.Angle=Tip;
        D.Steer=.32*Direction;
        Car.Ride.Applied.Value[1]=10;
        Car.Ride.Drop=1.7;
        Car.Ride.Left=D.WheelAngle(Car.WheelBase(0).Y*.01);
        Car.Ride.Right=D.WheelAngle(Car.WheelBase(1).Y*.01);
        const auto Apply=[&](double Speed,int Sense)
        {
            D.BodyPitch=.020*Sense;
            D.BodyRoll=.028*Sense;
            Car.Present({});
            const auto& Shell=Car.Body->pose;
            const auto& Hub=Car.Hubs[I]->pose;
            const double R=.86*D.Spec.WheelRadius*100.;
            const double Side=I%2 ? 1. : -1.;
            const FVector Tire{R*std::cos(At),Side*Car.Arches.Wheel[I].Width,R*std::sin(At)};
            const auto Hit=Shell.rotation.UnrotateVector(Hub.TransformPosition(Tire)-Shell.position)*.01;
            const auto Aim=Shell.rotation.UnrotateVector(Hub.rotation.RotateVector({0.,-Side,0.}));
            Car.Crash(Hit,Aim,Speed,.10,0.);
        };
        Apply(Limit*1.02,Direction);
        const auto& Cut=D.Tyres.Carcass[I];
        if (!Cut.Tear || D.Tyres.Mask!=(1u<<I)) {++Missed;return;}
        const double Error=std::abs(std::remainder(Cut.Angle-Car.Spin[I]-At,2.*Pi));
        Worst=std::max(Worst,Error);
        Wrong+=Error>1.e-8;
        const double First=Cut.Angle;
        Car.Spin[I]+=2.*Pi*Direction;
        Apply(Limit*1.75,-Direction);
        Repeat+=Cut.Angle!=First || Cut.Tear!=1.;
    }
};

int main()
{
    CaseCount T;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int I=0;I<4;++I)
    {
        const double Limit=LocalStrikeRig::Single(Id,I);
        for (int Camber:{0,10,20}) for (int Direction:{-1,1}) for (double Tip:{0.,.060})
        for (bool Park:{false,true}) for (double At:{-.7,0.,.7,2.44,3.14,3.84})
            T.Trial(Id,I,Camber,Direction,Tip,Park,At,Limit);
    }
    std::cout<<std::setprecision(12)<<"poses,missed,wrong_phase,missed_growth,worst_rad\n"
        <<T.Count<<','<<T.Missed<<','<<T.Wrong<<','<<T.Repeat<<','<<T.Worst<<'\n';
    return T.Missed || T.Wrong || T.Repeat || !std::cout;
}
