// Проверки физики «Сарая» без редактора UE. Сборка из unreal через c++ -std=c++20 Tests/Drive.cpp -o drive.
#include "../Source/Posadka35/PosadkaDynamics.h"
#include <cassert>
#include <cstdio>

using namespace PosadkaDrive;

static void Stance(const Road& Flat)
{
    double LastDistance=0, LastPitch=0, LastRoll=0, LastTurn=0;
    for (double Drop : {0., .06, .12})
    {
        State Brake, Left, Right;
        Brake.Lowering=Left.Lowering=Right.Lowering=Drop;
        assert(std::abs(Brake.Compression()-(.085-.42*Drop))<1e-10);
        assert(std::abs(Brake.Rebound()-(.125-.067*Drop/.12))<1e-10);
        Brake.Vx=20;
        Left.Vx=Right.Vx=16;
        double Z=0, Distance=0, Pitch=0, Roll=0;
        for (int I=0; I<480 && Brake.Vx>0; ++I)
        {
            Brake.Advance({-1,0,false},Flat,Z);
            Distance+=Brake.Vx*StepTime;
            Pitch=std::max(Pitch,-Brake.BodyPitch);
        }
        assert(Brake.Braking && Brake.Vx==0 && Distance>19 && Distance<23);
        for (int I=0; I<120; ++I)
        {
            Left.Advance({0,-.6,false},Flat,Z);
            Right.Advance({0,.6,false},Flat,Z);
            Roll=std::max(Roll,-Right.BodyRoll);
        }
        assert(std::abs(Left.Yaw+Right.Yaw)<1e-9 && std::abs(Left.BodyRoll+Right.BodyRoll)<1e-9);
        if (Drop==0)
        {
            assert(std::abs(Distance-22.07729)<.0001 && std::abs(Right.Yaw-.60828975)<1e-6);
            assert(std::abs(Pitch-.06689602)<1e-6 && std::abs(Roll-.07999605)<1e-6);
        }
        else
        {
            assert(Distance<LastDistance && Right.Yaw>LastTurn);
            assert(Pitch>0 && Pitch<LastPitch && Roll>0 && Roll<LastRoll);
        }
        LastDistance=Distance;
        LastTurn=Right.Yaw;
        LastRoll=Roll;
        LastPitch=Pitch;
        std::printf("Drop %.0f mm, 72-0 km/h %.2f m, pitch %.4f rad, roll %.4f rad\n",
                    Drop*1000,Distance,Pitch,Roll);
    }
    State Stock, Low;
    Stock.Lowering=-.1;
    Low.Lowering=.25;
    assert(Stock.Compression()==.085 && Stock.Rebound()==.125);
    assert(std::abs(Low.Compression()-.0346)<1e-10 && std::abs(Low.Rebound()-.058)<1e-10);
    // При 8 см отбоя штатная машина ещё может передавать тягу, опущенная уже нет.
    double A=.08, B=.08;
    Stock.Advance({1,0,false},Flat,A);
    Low.Advance({1,0,false},Flat,B);
    assert(Stock.Vx>0 && Low.Vx==0 && A==B);
}

int main()
{
    Contact Wheels[] = {
        {1.275, -0.699, 0, true}, {1.275, 0.699, 0, true},
        {-1.155, -0.700, 0, true}, {-1.155, 0.700, 0, true}
    };
    const Road Flat(Wheels, 0, 0);
    Stance(Flat);
    for (double Lowering : {0.,.06,.12})
    {
        State Check;
        Check.Lowering=Lowering;
        double Travel[4]{};
        const double Mount[]={3.,-1.,.5,-.24};
        for (int I=0; I<4; ++I) Travel[I]=Check.RestStroke(0,Mount[I],true);
        assert(Check.ResolveStrokes(Travel)==0.);
        for (int I=0; I<4; ++I) assert(std::abs(Travel[I]+Mount[I])<1.e-8);
        Travel[1]+=100.*Check.Compression();
        Travel[3]=Check.RestStroke(0,Mount[3],false);
        const double Rise=Check.ResolveStrokes(Travel);
        assert(std::abs(Rise-1)<1.e-8 && std::abs(Travel[3]+100.*Check.Rebound())<1.e-8);
        for (int I=0; I<3; ++I)
            assert(std::abs(Travel[I]+Mount[I]+Rise-(I==1 ? 100.*Check.Compression() : 0.))<1.e-8);
    }
    for (double Side : {-1.,1.})
    {
        State Low;
        Low.Lowering=.12;
        double Origin=0.;
        Contact Step[4];
        std::copy_n(Wheels,4,Step);
        Step[Side<0 ? 0 : 1].Height=.16;
        for (int N=0; N<240; ++N)
        {
            const double Vertical=std::cos(Low.Pitch)*std::cos(Low.Roll);
            for (auto& P:Step)
                P.MountHeight=P.X*std::sin(Low.Pitch)-P.Y*std::sin(Low.Roll)*std::cos(Low.Pitch);
            Road Ground(Step,Low.Pitch,Low.Roll);
            Low.Support(Ground,Step,Vertical,Origin);
            assert(Ground.Front>=.5 && Origin<=Ground.Height+Low.Rebound());
            Low.Advance({},Ground,Origin);
            if (!N) assert(std::abs(Origin-.1254)<1e-7);
        }
        assert(Low.Pitch>.03 && Low.Roll*Side<-.05 && Origin<.055);
    }
    State Car;
    double Z = 0, Distance = 0;
    const Controls Gas{1, 0, false}, Reverse{-1, 0, false};
    for (int I = 0; I < 120 * 10; ++I)
    {
        Car.Advance(Gas, Flat, Z);
        Distance += Car.Vx * StepTime;
    }
    assert(Car.Vx > 24 && Car.Vx < 40 && Car.Vy == 0 && Z == 0 && Car.Gear >= 3);
    std::printf("10 s: %.1f km/h, gear %d, %.2f m\n", Car.Vx * 3.6, Car.Gear, Distance);
    State Fast = Car;
    for (int I = 0; I < 120 * 60; ++I) Fast.Advance(Gas, Flat, Z);
    assert(Fast.Vx <= TopSpeed && Fast.Vx > TopSpeed * 0.90 && Fast.Gear == 5);

    int Frames = 0;
    while (Car.Vx > 0.01 && Frames++ < 120 * 8)
    {
        Car.Advance(Reverse, Flat, Z);
        assert(Car.Braking && Car.Gear > 0);
    }
    assert(Car.Vx >= 0 && Car.Vx <= 0.01);
    std::printf("Service brake: %.2f s\n", Frames * StepTime);
    for (int I = 0; I < 12; ++I) Car.Advance(Reverse, Flat, Z);
    assert(Car.Gear > 0 && Car.Braking);
    for (int I = 0; I < 480; ++I) Car.Advance(Reverse, Flat, Z);
    assert(Car.Gear == -1 && Car.Vx < -7 && Car.Vx >= -9);
    for (int I = 0; I < 600; ++I) Car.Advance({0, 0, true}, Flat, Z);
    assert(std::abs(Car.Vx) < 0.01);

    State Holding;
    for (int I = 0; I < 120; ++I) Holding.Advance({1, 0, true}, Flat, Z);
    assert(Holding.Forward() == 0 && Holding.Braking);

    State Left, Right, Locked;
    Left.Vx = Right.Vx = Locked.Vx = 16;
    for (int I = 0; I < 120; ++I)
    {
        Left.Advance({0, -0.6, false}, Flat, Z);
        Right.Advance({0, 0.6, false}, Flat, Z);
        Locked.Advance({0, 0.6, true}, Flat, Z);
    }
    assert(Left.Yaw < 0 && Right.Yaw > 0 && std::abs(Left.Yaw + Right.Yaw) < 1e-9);
    assert(std::abs(Locked.Right()) > std::abs(Right.Right()));
    assert(Locked.Forward() < Right.Forward());
    State BentFront, BentRear;
    BentFront.Vx = BentRear.Vx = 16;
    BentFront.FrontToe = BentRear.RearToe = .06;
    for (int I = 0; I < 60; ++I)
    {
        BentFront.Advance({}, Flat, Z);
        BentRear.Advance({}, Flat, Z);
    }
    assert(BentFront.Yaw > .01 && BentRear.Yaw < -.01);
    State Parking;
    Parking.Steer = 0.50;
    assert(Parking.WheelAngle(0.699) > Parking.WheelAngle(-0.699));
    Parking.Vx = 2;
    assert(std::abs(Parking.WheelSpeed(0, 0, 0) * Radius - 2) < 1e-9);

    // Колесо после удара катится по направлению смещённой ступицы, в том числе в заносе.
    for (double Side : {-.699,.699})
    {
        State Bent=Parking;
        Bent.YawRate=.6;
        Bent.Vy=3.8;
        for (double X : {1.275,-1.155})
        {
            const Contact Stock{X,Side,0,true};
            const Contact Moved{X-.15,Side+.08,0,true};
            const double Steering=X>0 ? Bent.WheelAngle(Side) : 0.;
            assert(std::abs(Bent.HubSpeed(Stock,Side,0)-Bent.WheelSpeed(X,Side,Steering))<1e-10);
            for (double Toe : {-.18,.18})
            {
                const double A=Steering+Toe;
                const double Tangent=(2.-.6*Moved.Y)*std::cos(A)+(3.8+.6*Moved.X)*std::sin(A);
                assert(std::abs(Bent.HubSpeed(Moved,Side,Toe)*Radius-Tangent)<1e-10);
                assert(std::abs(Bent.HubSpeed(Moved,Side,Toe)-Bent.HubSpeed(Stock,Side,0))>.1);
            }
        }
    }
    for (auto& W : Wheels) W.Height = 2.5 + W.X * 0.14 - W.Y * 0.08;
    const Road Slope(Wheels, 0, 0);
    assert(std::abs(Slope.Height - 2.5) < 1e-9);
    assert(std::abs(std::tan(Slope.Pitch) - 0.14) < 1e-9 && std::abs(std::tan(Slope.Roll) - 0.08) < 1e-9);
    Wheels[0].Hit = Wheels[1].Hit = false;
    const Road Edge(Wheels, Slope.Pitch, Slope.Roll);
    assert(Edge.Front == 0 && Edge.Rear == 1 && std::abs(Edge.Height - 2.5) < 1e-9);
    for (auto& W : Wheels) W.Hit = false;
    const Road Air(Wheels, 0, 0);
    State Falling;
    Z = 5;
    for (int I = 0; I < 60; ++I) Falling.Advance(Gas, Air, Z);
    assert(Z > 3.7 && Z < 3.8 && Falling.Vx == 0 && Falling.Vz < -4.8);
    for (int I = 0; I < 120; ++I) Falling.Advance({}, Flat, Z);
    assert(Z == 0 && Falling.Vz == 0);

    State Centre, Corner;
    Centre.Vx = Corner.Vx = 20;
    Centre.Impact(-1, 0, 2.05, 0);
    Corner.Impact(-1, 0, 2.05, 0.8);
    assert(Centre.Vx < 0 && Centre.YawRate == 0 && Corner.YawRate > 0);
    const double Rebound = Centre.Vx;
    Centre.Impact(-1, 0, 2.05, 0);
    assert(Centre.Vx == Rebound);
    std::printf("Top speed: %.1f km/h. Drive OK\n", Fast.Vx * 3.6);
}
