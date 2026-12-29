// c++ -std=c++20 -O2 Tests/SoftTail.cpp -o tail-test
// ./tail-test Content/PosadkaData/runtime
// Дополнительный замер side_repeat из SoftTrace на ВАЗ-2114.
// Linux, один поток. std::clock в MSVC не измеряет процессорное время.
#include "../Source/Posadka35/PosadkaBodies.h"
#include <array>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>

int main(int Count,char** Args)
{
    if (Count!=2) return 2;
    auto Car=std::make_unique<PosadkaDamage::Bodies>();
    std::ifstream Input(std::string(Args[1])+"/torp.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
    if (!Car->Load(3,Data) || !Car->Select(3,3)) return 1;
    using Clock=std::chrono::steady_clock;
    struct Row { int Step,Broken; double Elapsed,Process; };
    auto& Shell=Car->Shell();
    const PosadkaSoft::Vec Side{PosadkaPanels::Cut[3].Side,.57,.12};
    std::cout<<"run,step,broken,elapsed_us,process_us\n";
    for (int Run=0;Run<=12;++Run)
    {
        std::array<Row,72> Samples;
        int N=0;
        Car->Repair();
        Shell.Hit(Side,{-1.,0.,0.},10.5,.27,7.);
        for (int I=0;I<72;++I)
        {
            if (I==56) Shell.Hit(Side,{-1.,0.,0.},18.,.27,-7.);
            if (!Shell.Active()) continue;
            const auto A=Clock::now();
            const auto Begin=std::clock();
            Shell.Step(1./120.);
            const auto End=std::clock();
            const auto B=Clock::now();
            if (Begin==std::clock_t(-1) || End==std::clock_t(-1))
                throw std::runtime_error("process clock unavailable");
            Samples[N++]={I+1,Shell.BrokenBeams(),std::chrono::duration<double,std::micro>(B-A).count(),
                          (End-Begin)*1.e6/CLOCKS_PER_SEC};
        }
        if (N!=48 || Shell.BrokenBeams()!=51) throw std::runtime_error("side_repeat changed");
        if (Run) for (int I=0;I<N;++I)
        {
            const auto& S=Samples[I];
            std::cout<<Run<<','<<S.Step<<','<<S.Broken<<','<<S.Elapsed<<','<<S.Process<<'\n';
        }
    }
    return !std::cout;
}
