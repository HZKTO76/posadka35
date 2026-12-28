// Из unreal/ — c++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror -pedantic Tests/PanelCost.cpp -o PanelCost
// ./PanelCost Content/PosadkaData/runtime <корень экспортов Coachwork> > cost.csv
// Стенд «Стена», ВАЗ-2114. Один прогрев и пять повторов. Строки rack_first120,
// rack_build и rack_other входят в rack_active. Рендер и трассировки UE не измеряются.
#include "DebrisFixture.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <numeric>

namespace
{
using namespace DebrisFixture;
constexpr int Id=PosadkaLineup::Torp;
constexpr double Dt=PosadkaDrive::StepTime;
constexpr int Batch=128;

double Microseconds()
{
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec T{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID,&T)) throw std::runtime_error("thread CPU clock");
    return double(T.tv_sec)*1.e6+double(T.tv_nsec)*.001;
#else
    return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

// В игре образцы LOD0 уже подготовлены на этапе Bake. Время загрузки
// и отбора точек исключено. Копирование при отрыве остаётся в Rack::Step.
struct Stand final : Scene
{
    Map Road;
    Cloud Samples[Rack::Count];
    mutable unsigned Rays=0,Releases=0;
    explicit Stand(const fs::path& Root):Road(FromPanels(Root/std::to_string(Id),Bodies::File(Id)))
    {
        for (int I:Parts) Samples[I]=Road.Skin(I);
    }
    Cloud Skin(int I) const override { ++Releases; return Samples[I]; }
    bool Trace(Vec A,Vec B,Plane& P) const override { ++Rays; return Road.Trace(A,B,P); }
};

struct Times
{
    std::vector<double> Values;
    double Peak=-1.;
    int PeakStep=0;
    unsigned Rays=0;
    void Add(int Tick,double Us,unsigned Calls=0)
    {
        Values.push_back(Us);
        Rays+=Calls;
        if (Us>Peak) { Peak=Us; PeakStep=Tick; }
    }
    void Report(int Run,const char* Label,int Scale=1)
    {
        if (Values.empty()) throw std::runtime_error(Label);
        std::sort(Values.begin(),Values.end());
        const auto P=[&](int Q){return Values[(Values.size()*Q-1)/100]/Scale;};
        std::cout<<Run<<','<<Label<<','<<Values.size()*Scale<<','<<Scale<<','
                 <<std::accumulate(Values.begin(),Values.end(),0.)<<','<<P(50)<<','<<P(95)<<','<<P(99)
                 <<','<<Peak/Scale<<','<<PeakStep<<','<<Rays<<'\n';
    }
};

void Run(Bodies& Car,Stand& World,int Number)
{
    Car.Repair();
    auto& Body=Car.Shell();
    auto& Panels=Car.Panels();
    const Vec P{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z},N{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    Body.Hit(P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    Panels.Hit(Profile(Id,Id),P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    Times Shell,Active,First,Build,Other,Idle;
    World.Releases=0;
    int Frozen=0;
    for (int K=1;K<=Steps && (Panels.Active() || Body.Active());++K)
    {
        if (Body.Active())
        {
            const auto Start=Microseconds();
            Body.Step(Dt);
            Shell.Add(K,Microseconds()-Start);
        }
        const bool Awake=Panels.Active();
        const auto Calls=World.Rays,Detached=World.Releases;
        const auto Start=Microseconds();
        Panels.Step(Dt,Body,{},&World);
        const double Us=Microseconds()-Start;
        if (!Awake) continue;
        const auto Rays=World.Rays-Calls;
        Active.Add(K,Us,Rays);
        if (K<=120) First.Add(K,Us,Rays);
        int Snaps=0;
        for (int I:Parts) if (Panels.Frozen(I)) ++Snaps;
        (Frozen!=Snaps || Detached!=World.Releases ? Build:Other).Add(K,Us,Rays);
        Frozen=Snaps;
    }
    if (Body.Active() || Panels.Active() || World.Releases!=std::size(Parts))
        throw std::runtime_error("unfinished wall impact");
    for (int I:Parts) if (Panels.Get(I,{}).Mode!=3) throw std::runtime_error("missing sleeping panel");

    // Усредняем короткие вызовы в покое по пакетам, чтобы сократить
    // влияние цены самих часов. В колонке peak_index указан номер пакета.
    for (int I=1;I<=100;++I)
    {
        const auto Calls=World.Rays;
        const auto Start=Microseconds();
        for (int J=0;J<Batch;++J) Panels.Step(Dt,Body,{},&World);
        Idle.Add(I,Microseconds()-Start,World.Rays-Calls);
    }
    if (Panels.Active() || Idle.Rays) throw std::runtime_error("activity after sleep");
    if (!Number) return;
    Shell.Report(Number,"shell_active");
    Active.Report(Number,"rack_active");
    First.Report(Number,"rack_first120");
    Build.Report(Number,"rack_build");
    Other.Report(Number,"rack_other");
    Idle.Report(Number,"rack_idle",Batch);
}
}

int main(int Count,char** Args)
try
{
    if (Count!=3) throw std::runtime_error("usage: PanelCost RUNTIME COACHWORK_ROOT");
    Bodies Car;
    if (!Car.Load(Id,Read(fs::path(Args[1])/"torp.soft")) || !Car.Select(Id)) throw std::runtime_error("torp.soft");
    Stand World(Args[2]);
#if defined(CLOCK_THREAD_CPUTIME_ID)
    std::cerr<<"thread CPU time\n";
#else
    std::cerr<<"steady wall time\n";
#endif
    std::cout<<std::fixed<<std::setprecision(5)
             <<"run,phase,steps,batch,total_us,p50_us,p95_us,p99_us,max_us,peak_index,rays\n";
    for (int I=0;I<=5;++I) Run(Car,World,I);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
