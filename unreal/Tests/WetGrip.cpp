// Из unreal: c++ -std=c++20 -O2 Tests/WetGrip.cpp -o wet && ./wet [--wav tyres.wav]
// Сравнение с одной телеметрией. 6 с сухих шин, полсекунды паузы, 6 с шумом воды.
#include "../Source/Posadka35/PosadkaMotor.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

using namespace PosadkaDrive;
namespace
{
constexpr Contact Wheels[]={{1.275,-.699,0,true},{1.275,.699,0,true},
                            {-1.155,-.700,0,true},{-1.155,.700,0,true}};
const Road Flat(Wheels,0,0);

void Transition()
{
    State Car;
    Car.SetRoadWetness(-5,true);
    assert(Car.SurfaceGrip()==1);
    Car.SetRoadWetness(5,true);
    Car.Vx=12;
    assert(std::abs(Car.SurfaceGrip()-.84)<1e-12);
    Car.Vx=24; Car.Vy=32;
    assert(std::abs(Car.SurfaceGrip()-.70)<1e-12);
    Car.SetRoadWetness(std::numeric_limits<double>::quiet_NaN(),true);
    assert(Car.SurfaceGrip()==1);
    Car.Vy=0;
    double Z=0;
    for (double Target : {1.,0.})
    {
        Car.SetRoadWetness(Target);
        for (int I=0; I<240; ++I)
        {
            const double Prev=Car.Wetness;
            Car.Advance({},Flat,Z);
            assert(std::abs(Car.Wetness-Prev)<.042);
            assert(std::abs(Car.Wetness-Target)<=std::abs(Prev-Target));
        }
        assert(Car.Wetness==Target);
    }
}

double Stop(State Car,double Kmh)
{
    Car.Vx=Kmh/3.6;
    Car.Gear=4;
    double Z=0, Dist=0;
    for (int I=0; I<1200 && Car.Vx>0; ++I)
    {
        const double Prev=Car.Vx;
        Car.Advance({-1},Flat,Z);
        assert(Car.Braking && Car.Vx<Prev && Car.FrontSkid>=0 && Car.FrontSkid<=1);
        Dist+=.5*(Prev+Car.Vx)*StepTime;
    }
    assert(Car.Vx==0);
    return Dist;
}

void Grip(int Stage)
{
    double LastDist=0, LastSlip=0, LastSprint=0, LastYaw=1, LastSkid=0;
    double DrySlow=0, DryFast=0;
    for (double Wet : {0.,.5,1.})
    {
        State Base;
        Base.Equipment.Level.fill(Stage);
        Base.SetRoadWetness(Wet,true);
        const double Slow=Stop(Base,50), Dist=Stop(Base,100), Fast=Stop(Base,150);
        if (Wet==0) { DrySlow=Slow; DryFast=Fast; }
        else assert(Fast/DryFast>Slow/DrySlow);
        State Launch=Base, Turn=Base, Brake=Base;
        Turn.Vx=25;
        Brake.Vx=100./3.6;
        Brake.Gear=Turn.Gear=4;
        double Z=0, Slip=0, Time=0;
        Brake.Advance({-1},Flat,Z);
        for (int I=0; I<120; ++I) Turn.Advance({0,.68},Flat,Z);
        while (Launch.Vx<100./3.6 && Time<15.)
        {
            Launch.Advance({1},Flat,Z);
            Time+=StepTime;
            Slip=std::max(Slip,Launch.Slip);
        }
        assert(Time>LastSprint && Time<15 && Slip>LastSlip && Dist>LastDist);
        assert(Turn.Yaw>0 && Turn.Yaw<LastYaw && Brake.FrontSkid>LastSkid);
        LastSprint=Time; LastSlip=Slip; LastDist=Dist; LastYaw=Turn.Yaw; LastSkid=Brake.FrontSkid;
        std::printf("L%d wet %.0f%%: 0-100 %.3f s, 50/100/150-0 %.2f/%.2f/%.2f m, yaw %.4f rad, slip %.2f m/s\n",
                    Stage,100*Wet,Time,Slow,Dist,Fast,Turn.Yaw,Slip);
    }
}

using PCM=std::vector<int16_t>;
PCM Load(const std::string& Name)
{
    const auto Path="Content/PosadkaData/runtime/fx/"+Name+".pcm";
    std::ifstream File(Path,std::ios::binary|std::ios::ate);
    if (!File) File.open("unreal/"+Path,std::ios::binary|std::ios::ate);
    const auto N=static_cast<std::streamsize>(File.tellg());
    assert(File && N>=64 && N%2==0);
    PCM Clip(N/2);
    File.seekg(0);
    File.read(reinterpret_cast<char*>(Clip.data()),N);
    assert(File);
    return Clip;
}

constexpr int Length=6*Motor::Rate;
static_assert(Length%Motor::Block==0);
void Record(Motor& M,PCM& Output,bool Wet,bool Grounded=true)
{
    M.Reset();
    State Car;
    Car.Gear=3;
    Car.Vx=15;
    double Z=0;
    int Step=0;
    for (int I=0; I<Length; I+=Motor::Block)
    {
        while (Step<=I)
        {
            Car.Advance({Step<Motor::Rate*4 ? .78 : 0.},Flat,Z);
            Step+=int(StepTime*Motor::Rate);
        }
        // Задаём одинаковые обороты и скорость, чтобы сравнить только звук шин.
        State Sound=Car;
        Sound.SetRoadWetness(Wet ? 1. : 0.,true);
        M.Mix(Output.data()+I,Sound,Grounded);
    }
}

bool Save(const char* Path,const PCM& Dry,const PCM& Wet)
{
    constexpr int Gap=Motor::Rate/2, Bytes=2*(Length*2+Gap);
    std::ofstream Out(Path,std::ios::binary);
    auto Put=[&](uint32_t V,int N=4) {
        for (int I=0; I<N; ++I) { Out.put(static_cast<char>(V&255)); V>>=8; }
    };
    Out.write("RIFF",4); Put(36+Bytes); Out.write("WAVEfmt ",8);
    Put(16); Put(1,2); Put(1,2); Put(Motor::Rate); Put(Motor::Rate*2);
    Put(2,2); Put(16,2); Out.write("data",4); Put(Bytes);
    for (const auto* Audio : {&Dry,&Wet})
    {
        if (Audio==&Wet) for (int I=0; I<Gap; ++I) Put(0,2);
        for (int I=0; I<Length; ++I)
        {
            const double Fade=std::min(1.,double(Length-1-I)/(Motor::Rate/50));
            Put(uint16_t(int16_t((*Audio)[I]*Fade)),2);
        }
    }
    Out.close();
    return bool(Out);
}
}

int main(int argc,char** argv)
{
    if (argc!=1 && (argc!=3 || std::string(argv[1])!="--wav" || !std::string(argv[2]).ends_with(".wav")))
        return 2;
    Transition();
    Grip(0);
    Grip(3);
    Motor M;
    for (int I=0; I<15; ++I) M.Clips[I]=Load(Motor::Names[I]);
    PCM Dry(Length), Wet(Length), Compare(Length);
    Record(M,Compare,true);
    M.WetTyre=Load("wtyre");
    Record(M,Dry,false);
    assert(Compare==Dry); // Старый пакет без wtyre.
    Record(M,Wet,true,false);
    Record(M,Compare,false,false);
    assert(Compare==Wet); // В воздухе вода не шумит.
    Record(M,Wet,true);
    double Energy=0;
    int Peak=0;
    for (int I=0; I<Length; ++I)
    {
        const double Water=Wet[I]-Dry[I];
        Energy+=Water*Water;
        Peak=std::max(Peak,std::abs(int(Wet[I])));
    }
    const double Rms=std::sqrt(Energy/Length);
    assert(Rms>250 && Rms<2400 && Peak<32767);
    std::printf("wtyre %.1f dBFS RMS, mix peak %.1f dBFS\n",
                20*std::log10(Rms/32768),20*std::log10(Peak/32768.));
    if (argc==3 && !Save(argv[2],Dry,Wet)) return 1;
}
