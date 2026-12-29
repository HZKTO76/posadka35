// c++ -std=c++20 -O2 Tests/SoftTrace.cpp -o trace
// ./trace Content/PosadkaData/runtime [--raw]
// Без UE и панелей. Время в мкс только для активных вызовов Shell.Step.
// Бинарный поток без заголовка, в порядке вариант / сценарий / шаг.
// На шаг — 700 троек XYZ в локальных метрах (double) и один int32, little endian.
#include "../Source/Posadka35/PosadkaBodies.h"
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
using PosadkaDamage::Bodies;
using PosadkaSoft::Body;
using PosadkaSoft::Vec;
using Clock=std::chrono::steady_clock;
constexpr int Nodes=PosadkaDamage::Field::Count,Steps=72;
constexpr double Dt=PosadkaDrive::StepTime;
static_assert(Nodes==700 && PosadkaLineup::Count==24 && Dt==1./120.);
static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
static_assert(std::endian::native==std::endian::little);

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

void Write(const Body& Shell)
{
    // Не пишем структуру Vec целиком, чтобы в потоке не было выравнивания.
    std::array<double,3*Nodes> XYZ;
    int I=0;
    for (const auto& P:Shell.Positions())
    {
        XYZ[I++]=P.X;
        XYZ[I++]=P.Y;
        XYZ[I++]=P.Z;
    }
    const std::int32_t Broken=Shell.BrokenBeams();
    std::cout.write(reinterpret_cast<const char*>(XYZ.data()),XYZ.size()*sizeof(double));
    std::cout.write(reinterpret_cast<const char*>(&Broken),sizeof(Broken));
    Check(bool(std::cout),"raw write");
}

double PeakSquared(const Body& Shell,const std::vector<Vec>& Rest)
{
    const auto& P=Shell.Positions();
    Check(P.size()==Nodes && Rest.size()==Nodes,"node count");
    double Peak=0.;
    for (int I=0;I<Nodes;++I)
    {
        const double D=(P[I]-Rest[I]).Squared();
        Check(std::isfinite(D),"non-finite node");
        Peak=std::max(Peak,D);
    }
    return Peak;
}

void Repair(Bodies& Car,const std::vector<Vec>& Rest)
{
    Car.Repair();
    const auto& Shell=Car.Shell();
    Check(!Car.Damaged() && !Shell.Active() && Shell.BrokenBeams()==0 &&
          PeakSquared(Shell,Rest)==0.,"repair");
}

void Run(Bodies& Car,int Id,int Trial,const std::vector<Vec>& Rest,bool Raw)
{
    const int Model=PosadkaPanels::Profile(Id,PosadkaLineup::Cars[Id].Base);
    const auto& Opening=PosadkaPanels::Cut[Model];
    const Vec Side{Opening.Side,.57,.12};
    auto& Shell=Car.Shell();
    if (Trial==0)
        Shell.Hit({.18,.48,PosadkaPanels::Shapes[Model].FrontBumper},{0.,0.,-1.},19.4,.46,6.);
    else if (Trial==1)
        Shell.Hit(Side,{-1.,0.,0.},10.5,.27,7.);
    else
        Shell.Hit({0.,Opening.Roof,.05},{0.,-1.,0.},10.,.80);
    Check(Shell.Active(),"first wake");

    std::array<double,Steps> Times{};
    int Active=0,Broken=0;
    double Peak=0.,Last=0.;
    for (int Tick=0;Tick<Steps;++Tick)
    {
        // Повтор в ту же точку после засыпания, со сменой направления скольжения.
        if (Trial==1 && Tick==56)
        {
            Check(!Shell.Active(),"side impact did not settle");
            Shell.Hit(Side,{-1.,0.,0.},18.,.27,-7.);
            Check(Shell.Active(),"repeat wake");
        }
        if (!Raw && Shell.Active())
        {
            const auto Begin=Clock::now();
            Shell.Step(Dt);
            const auto End=Clock::now();
            Times[Active++]=std::chrono::duration<double,std::micro>(End-Begin).count();
        }
        else Shell.Step(Dt);
        Last=PeakSquared(Shell,Rest);
        Peak=std::max(Peak,Last);
        Check(Shell.BrokenBeams()>=Broken,"lost fracture");
        Broken=Shell.BrokenBeams();
        if (Raw) Write(Shell);
    }
    Check(Peak>0. && Car.Refresh(),"empty impact or invalid field");
    Repair(Car,Rest);
    if (Raw) return;

    Check(Active>0,"no active steps");
    std::sort(Times.begin(),Times.begin()+Active);
    const auto P=[&](int Q){return Times[(Active*Q-1)/100];};
    constexpr const char* Names[]={"front_slide","side_repeat","roof"};
    std::cout<<Id<<','<<Model<<','<<Names[Trial]<<','<<Steps<<','<<Active<<','
             <<1000.*std::sqrt(Peak)<<','<<1000.*std::sqrt(Last)<<','<<Broken<<','
             <<P(50)<<','<<P(95)<<','<<P(99)<<'\n';
}
}

int main(int Argc,char** Argv)
try
{
    const bool Raw=Argc==3 && std::string(Argv[2])=="--raw";
    if (Argc!=2 && !Raw) return 2;
#ifdef _WIN32
    if (Raw) Check(_setmode(_fileno(stdout),_O_BINARY)!=-1,"binary stdout");
#endif
    if (!Raw)
        std::cout<<"id,profile,scenario,steps,active_steps,peak_mm,final_mm,broken,p50_us,p95_us,p99_us\n"
                 <<std::setprecision(12);
    auto Car=std::make_unique<Bodies>();
    for (int Base=0;Base<Bodies::Size;++Base)
    {
        const auto Path=std::filesystem::path(Argv[1])/(std::string(Bodies::File(Base))+".soft");
        std::ifstream In(Path,std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
        if (!Car->Load(Base,Data)) throw std::runtime_error(Path.string());
    }
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const int Base=PosadkaLineup::Cars[Id].Base;
        Check(Car->Select(Base,Id),"select");
        // Контрольные координаты снимаем после подгонки решётки к модификации.
        const auto Rest=Car->Shell().Rest();
        Repair(*Car,Rest);
        for (int Trial=0;Trial<3;++Trial) Run(*Car,Id,Trial,Rest,Raw);
    }
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
