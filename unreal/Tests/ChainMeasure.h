// Диагностика ChainTraffic. Хронометраж только обновления трёх кузовов,
// без подготовки контактов, вывода кадров, чтения файлов и проверки сеток.
#pragma once
#include "DebrisFixture.h"
#include <chrono>
#include <iomanip>

namespace ChainMeasure
{
struct Cost
{
    using Clock=std::chrono::steady_clock;
    int Hz,Trial;
    double Soft=0.,Panel=0.,Field=0.;
    static double Ms(Clock::time_point A,Clock::time_point B)
    {
        return std::chrono::duration<double,std::milli>(B-A).count();
    }
    void Print(int Step,bool Baseline)
    {
        if (Trial)
            std::cout<<Baseline<<','<<Hz<<','<<Trial<<','<<Step/(120/Hz)<<','
                     <<Soft<<','<<Panel<<','<<Field<<','<<Soft+Panel+Field<<'\n';
        Soft=Panel=Field=0.;
    }
};

// Применяем ту же деформацию и позу, что ImpactMesh, на каждом шаге,
// не сохраняя весь кузов 72 раза. Плоскость опоры в этой пробе Z=0.
struct Floor
{
    DebrisFixture::Cloud Wings[2];
    explicit Floor(const char* Path)
    {
        if (Path) for (int K=0;K<2;++K)
            Wings[K]=DebrisFixture::Mesh(std::filesystem::path(Path)/("torp_"+std::to_string(K+8)+".p35"));
    }
    void Sample(int Step,PosadkaDamage::Bodies& Car,const PosadkaPanels::Frame& Frame) const
    {
        auto& Rack=Car.Panels();
        PosadkaDamage::Field Scratch,Core;
        for (int K=0;K<2;++K)
        {
            const int Id=K+6;
            const auto Pose=Rack.Get(Id,Frame);
            if (Pose.Mode>1 || (Step>=8 && (Pose.Mode!=1 || Rack.Broken(Id)!=0b1010)))
                throw std::runtime_error("unexpected wing attachment");
            const auto& Grid=Rack.BuildLive(Id,Car.Grid,Scratch) ?
                Scratch:Rack.Foundation(Car.Grid,Core);
            double Low=1.e6;
            for (const auto& V:Wings[K])
            {
                const PosadkaDamage::Point P{V.Z*100.,-V.X*100.,V.Y*100.};
                const auto D=P+Grid.At(P);
                const auto Z=Pose.Origin.Y*1000.+Pose.Apply({-D.Y,D.Z,D.X}).Y*10.;
                if (!std::isfinite(Z) || Z<0.) throw std::runtime_error("wing below floor");
                Low=std::min(Low,Z);
            }
            std::cout<<Step<<','<<K+8<<','<<Wings[K].size()<<','<<Low<<'\n';
        }
    }
};
}
