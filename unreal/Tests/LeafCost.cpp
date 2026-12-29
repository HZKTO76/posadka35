// Из unreal/. Тот же исходник на обеих ревизиях. --raw для cmp в Linux.
// c++ -std=c++20 -O2 Tests/LeafCost.cpp -o cost
// ./cost Content/PosadkaData/runtime [--raw]
#include "DoorTrial.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace DoorTrial;
using PosadkaDamage::Field;
using Clock=std::chrono::steady_clock;
using Time=Clock::time_point;

double Us(Time A,Time B)
{
    return std::chrono::duration<double,std::micro>(B-A).count();
}

void Dump(const Field& F)
{
    if (F.Texels.size()!=4*Field::Band) throw std::runtime_error("missing volume");
    std::cout.write(reinterpret_cast<const char*>(F.Texels.data()),F.Texels.size()*sizeof(F.Texels[0]));
}

struct Row
{
    int Step;
    double Physics,Grid,Sheet,Total;
};

void Run(Bodies& Car,Trial Kind,int Hz,int Repeat,bool Raw)
{
    Car.Repair();
    Stand Case;
    Case.Test=Kind;
    auto& Shell=Car.Shell();
    auto& Panels=Car.Panels();
    Field Buffer;
    std::vector<Row> Frames;
    Frames.reserve(72);
    // Только стоимость кода до передачи текстуры в RHI. Не исключаем из
    // интервала первый показ створки после контакта, даже на 30 кадрах/с.
    const int Stride=120/Hz;
    for (int Start=0;Start<72;Start+=Stride)
    {
        bool Refresh=false;
        const Time A=Clock::now();
        for (int I=Start;I<Start+Stride;++I)
        {
            Refresh|=Shell.Active() || !I || (I==Second && (Kind==Trial::Aperture || Kind==Trial::Hinge));
            Case.Advance(Car,I);
        }
        const Time B=Clock::now();
        if (Refresh && !Car.Refresh()) throw std::runtime_error("refresh");
        const Time C=Clock::now();
        const Field* F=Panels.Frozen(8);
        if (!F)
        {
            if (!Panels.BuildLive(8,Car.Grid,Buffer)) throw std::runtime_error("door");
            F=&Buffer;
        }
        const Time D=Clock::now();
        if (Raw)
        {
            Dump(Car.Grid);
            Dump(*F);
        }
        else Frames.push_back({Start+Stride,Us(A,B),Us(B,C),Us(C,D),Us(A,D)});
    }
    if (Repeat>0)
    {
        constexpr const char* Names[]={"control","aperture","post","hinge"};
        for (auto R:Frames)
            std::cout<<Names[int(Kind)]<<','<<Hz<<','<<Repeat<<','<<R.Step<<','<<R.Physics<<','
                     <<R.Grid<<','<<R.Sheet<<','<<R.Total<<'\n';
    }
}
}

int main(int Count,char** Args)
{
    const bool Raw=Count==3 && std::string(Args[2])=="--raw";
    if (!Raw && Count!=2) return 2;
    Bodies Car;
    std::ifstream Input(std::string(Args[1])+"/torp.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
    if (!Car.Load(3,Data) || !Car.Select(3,3)) return 1;
    if (!Raw) std::cout<<"trial,hz,repeat,step,physics_us,refresh_us,door_us,total_us\n";
    for (auto Kind:{Trial::Control,Trial::Aperture,Trial::Post,Trial::Hinge})
        for (int Hz:{30,60,120})
            for (int I=0;I<=(Raw ? 0:4);++I)
                Run(Car,Kind,Hz,I,Raw);
    return !std::cout;
}
