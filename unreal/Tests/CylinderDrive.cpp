// №61. Из unreal/ c++ -std=c++20 -O1 -UNDEBUG -ISource/Posadka35 Tests/CylinderDrive.cpp -o Saved/CylinderDrive
// Saved/CylinderDrive > Saved/cylinder-drive.csv
// Продольная динамика APosadkaCar на ровной прямой. Вне UE, без трассировок,
// поворотов, трафика и столкновений. Длинный разгон — только контроль стенда.
#include "PosadkaRide.h"
#include "PosadkaStrut.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace
{
using namespace PosadkaDrive;
using PosadkaLineup::Torp,PosadkaLineup::Troyka;

struct Stock
{
    State Initial;
    Contact Wheels[4]{};

    Stock(int Id,bool Wet)
    {
        Initial.Spec=PosadkaLineup::Cars[Id].Spec;
        Initial.AllWheelDrive=PosadkaLineup::Offroad(Id);
        Initial.SetRoadWetness(Wet ? 1.:0.,true);
        const PosadkaStance::Motion Ride{};
        Ride.ConfigureFleet(Initial);
        Initial.Lowering=std::max(0.,Ride.Drop*.01);
        for (int I=0;I<4;++I)
        {
            const auto Hub=PosadkaDamage::StockHub(Id,I);
            Wheels[I]={Hub.X*.01,(Hub.Y+Ride.Side(I))*.01,0.,true};
        }
        Initial.HalfTrack=.5*(Wheels[1].Y-Wheels[0].Y);
        Initial.RearHalfTrack=.5*(Wheels[3].Y-Wheels[2].Y);
        assert(std::abs(Wheels[0].X-Wheels[2].X-Initial.Spec.Base)<1.e-8);
        assert(!Initial.AllWheelDrive && Initial.Spec.FrontDrive==(Id==Torp));
        assert(Initial.Equipment==PosadkaPerf::Build{} && Initial.Lowering==0.);
        assert(!Initial.Tyres.Mask && Initial.Tank==1. && Initial.Gear==1 && Initial.Forward()==0.);
    }
};

struct Mark
{
    double T=0.,X=0.,Kph=0.;
    bool operator==(const Mark&) const=default;
};
struct Result
{
    Mark Fifty,Brake,Falling,Film,Stop;
    std::array<Mark,3> Gates{};
    double Peak=0.;
    bool operator==(const Result&) const=default;
};
Mark Between(Mark A,Mark B,double U)
{
    assert(U>=0. && U<=1.);
    return {std::lerp(A.T,B.T,U),std::lerp(A.X,B.X,U),std::lerp(A.Kph,B.Kph,U)};
}
enum class Trial { Stop,Sprint,Cruise };

// W/S считываются на границе кадра. Тот же аккумулятор и 120 Гц шасси,
// что в APosadkaCar::Tick. Интерполяция только для измерений после шага.
Result Run(const Stock& Car,int Hz,Trial Kind)
{
    State D=Car.Initial;
    double Accumulator=0.,Z=0.;
    Mark P;
    Result R;
    Controls Input{1.};
    for (int Frame=0;Frame<Hz*120;++Frame)
    {
        if (Kind==Trial::Stop && P.Kph>=50. && !R.Brake.T)
        {
            R.Brake=P;
            Input.Throttle=-1.;
        }
        if (Kind==Trial::Cruise)
        {
            if (P.Kph>=40.) Input.Throttle=0.;
            if (P.Kph<=38.) Input.Throttle=1.;
        }
        Accumulator+=double(1.f/Hz);
        while (Accumulator>=StepTime)
        {
            Accumulator-=StepTime;
            Road Flat(Car.Wheels,D.Pitch,D.Roll);
            D.Support(Flat,Car.Wheels,1.,Z);
            assert(Flat.Front==1. && Flat.Rear==1.);
            D.Advance(Input,Flat,Z);
            const auto A=P;
            P={P.T+StepTime,P.X+D.Vx*StepTime,D.Forward()*3.6};
            assert(D.Vy==0. && D.Yaw==0. && Z==0. && P.Kph>=0. && std::isfinite(P.Kph));
            assert(D.Gear>=1 && !D.Boost && !D.Tyres.Mask && !D.Tyres.Overturned);
            R.Peak=std::max(R.Peak,P.Kph);
            if (!R.Fifty.T && A.Kph<50. && P.Kph>=50.)
                R.Fifty=Between(A,P,(50.-A.Kph)/(P.Kph-A.Kph));
            if (R.Brake.T)
            {
                assert(D.BrakingByPedal && P.Kph<A.Kph);
                if (A.Kph>=50. && P.Kph<50.)
                    R.Falling=Between(A,P,(50.-A.Kph)/(P.Kph-A.Kph));
                if (A.Kph>=42. && P.Kph<42.)
                    R.Film=Between(A,P,(42.-A.Kph)/(P.Kph-A.Kph));
                if (P.Kph==0.)
                {
                    R.Stop=P;
                    assert(R.Fifty.T>0. && R.Brake.T-R.Fifty.T<1./Hz+1.e-8);
                    assert(R.Falling.T>=R.Brake.T && R.Stop.X>R.Film.X && R.Film.X>R.Falling.X);
                    return R;
                }
            }
            for (int I=0;I<3;++I)
            {
                const double Gate=600.+300.*I;
                if (A.X<Gate && P.X>=Gate)
                    R.Gates[I]=Between(A,P,(Gate-A.X)/(P.X-A.X));
            }
            if (R.Gates.back().T)
            {
                assert(Kind!=Trial::Stop && R.Gates.front().T>0.);
                return R;
            }
        }
    }
    std::abort();
}

struct Set
{
    Result Brake,Sprint,Cruise;
    double Distance() const {return Brake.Stop.X-Brake.Falling.X;}
    bool operator==(const Set&) const=default;
};

Set Check(const Stock& Car,int Hz)
{
    static_assert(std::is_trivially_copyable_v<Stock>);
    std::array<unsigned char,sizeof(Stock)> Before{};
    std::memcpy(Before.data(),&Car,sizeof(Car));
    Set First{};
    for (int Repeat:{1,2})
    {
        const Set R{Run(Car,Hz,Trial::Stop),Run(Car,Hz,Trial::Sprint),Run(Car,Hz,Trial::Cruise)};
        assert(!std::memcmp(Before.data(),&Car,sizeof(Car)));
        if (Repeat==1) First=R;
        else assert(R==First);
        const auto& D=Car.Initial;
        const auto& B=R.Brake;
        assert(B.Fifty==R.Sprint.Fifty && B.Peak==B.Brake.Kph && R.Cruise.Peak<=42.);
        std::printf("%s,%s,%d,%d,%.0f,%.0f,%s,%.2f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f",
            D.Spec.Type,D.Wetness ? "wet":"dry",Hz,Repeat,D.Spec.Kg,D.Spec.Hp,
            D.Spec.FrontDrive ? "FWD":"RWD",D.Spec.Grip,B.Fifty.T,B.Fifty.X,B.Brake.Kph,
            B.Stop.X-B.Brake.X,B.Stop.T-B.Falling.T,R.Distance());
        for (const auto& G:R.Sprint.Gates) std::printf(",%.6f,%.6f",G.T,G.Kph);
        for (const auto& G:R.Cruise.Gates) std::printf(",%.6f",G.T);
        std::printf(",%.6f,%.6f\n",R.Cruise.Peak,B.Stop.X-B.Film.X);
    }
    return First;
}
}

int main()
{
    std::puts("model,road,hz,run,kg,hp,drive,grip,to50_s,to50_m,brake_start_kph,pedal_stop_m,50_0_s,50_0_m,"
              "w600_s,w600_kph,w900_s,w900_kph,w1200_s,w1200_kph,pace600_s,pace900_s,pace1200_s,pace_peak_kph,42_0_m");
    std::array<Set,2> Dry{};
    for (bool Wet:{false,true})
    {
        const Stock Fourteen(Torp,Wet),Three(Troyka,Wet);
        std::array<Set,2> Reference{};
        for (int Hz:{30,60,120})
        {
            const std::array Pair{Check(Fourteen,Hz),Check(Three,Hz)};
            if (Hz==30) Reference=Pair;
            for (int I:{0,1})
            {
                const auto& R=Pair[I];
                assert(R.Sprint==Reference[I].Sprint);
                for (int G:{0,1,2}) assert(std::abs(R.Cruise.Gates[G].T-Reference[I].Cruise.Gates[G].T)<.01*R.Cruise.Gates[G].T);
                assert(std::abs(R.Distance()-Reference[I].Distance())<.01);
                if (!Wet) Dry[I]=R;
                else assert(R.Distance()>Dry[I].Distance() && R.Brake.Fifty.T>Dry[I].Brake.Fifty.T);
            }
            assert(Pair[0].Distance()<Pair[1].Distance());
            assert(Pair[0].Sprint.Gates.back().T<Pair[1].Sprint.Gates.back().T);
        }
    }
}
