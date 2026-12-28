// Standalone Linux, one CPU. From unreal/:
// taskset -c 2 g++ -std=c++20 -O3 Tests/ClipCost.cpp -o Saved/ClipCost
// taskset -c 2 Saved/ClipCost > Saved/ClipCost.csv
// Median and p95 of 51 timed batch means, 7 warm-ups. Each call processes one car.
// 48 successive steps at 480 Hz, pool restored between batches outside timing.
// Analytic wall at 2.50 m and flat ground from DebrisFixture::Map, no UE queries.
// ClipMesh callback writes 3 Vec and side to preallocated memory per triangle.
// Excludes normals, tangents, UE arrays, component and render thread updates.
#include "DebrisFixture.h"
#include "../Source/Posadka35/PosadkaClipMesh.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>

namespace
{
using namespace DebrisFixture;
using Clock=std::chrono::steady_clock;
constexpr int Batches=51,Warmup=7,Substeps=48;
using Times=std::array<double,Batches>;
constexpr double Dt=1./480.;
struct Tri { Vec A,B,C; int Side; };
struct Output { std::array<Tri,ClipFlight::Capacity*92> Data; };

// Keep empty-pool calls measurable and prevent hoisting/reusing the mesh.
[[gnu::noinline]] void Physics(ClipFlight& F,const Scene* S)
{
    asm volatile("" : : "r"(&F) : "memory");
    F.Step(Dt,S);
}
[[gnu::noinline]] unsigned Mesh(const ClipFlight& F,Output& Out)
{
    unsigned Index=0;
    for (const auto& P:F.Parts()) if (P.Length>0.)
        ClipMesh(P,[&](Vec A,Vec B,Vec C,int Side){ Out.Data[Index++]={A,B,C,Side}; });
    asm volatile("" : : "r"(&Out) : "memory");
    return Index;
}
double Micros()
{
    timespec T;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID,&T)) throw std::runtime_error("thread CPU time");
    return 1.e6*double(T.tv_sec)+.001*double(T.tv_nsec);
}
template<class Begin,class Work,class Check>
void Sample(const char* Label,unsigned N,unsigned Faces,int Count,Begin Setup,Work Batch,Check Verify)
{
    Times CPU{},WallTime{};
    for (int J=-Warmup;J<Batches;++J)
    {
        Setup();
        const auto Start=Clock::now();
        const auto A=Micros();
        Batch();
        const auto Elapsed=Micros()-A;
        const auto End=Clock::now();
        Verify();
        if (J>=0)
        {
            CPU[J]=Elapsed/Count;
            WallTime[J]=std::chrono::duration<double,std::micro>(End-Start).count()/Count;
        }
    }
    std::sort(CPU.begin(),CPU.end());
    std::sort(WallTime.begin(),WallTime.end());
    constexpr int Mid=Batches/2,High=(95*Batches+99)/100-1;
    std::cout<<Label<<','<<N<<','<<Faces<<','<<Count<<','<<Batches<<','
             <<CPU[Mid]<<','<<CPU[High]<<','<<WallTime[Mid]<<','<<WallTime[High]<<'\n';
}

void Bench(unsigned Count)
{
    ClipFlight Initial;
    if (Count)
        for (int Part=3;Part<=5;++Part)
            for (int Pin=0;Pin<4;++Pin)
                Initial.Break(Part,Pin,{.45*(Part-4),.65,1.95},{0,0,1},{0,1,0},{},10.,0.);
    const auto Verify=[&](const ClipFlight& Flight)
    {
        if (Flight.Parts().size()!=Count || Flight.Active()!=bool(Count)) throw std::runtime_error("pool size");
        for (const auto& P:Flight.Parts())
            if (P.Rest || !(P.Length>0.)) throw std::runtime_error("inactive");
    };
    Verify(Initial);
    const Map Fixture;
    for (bool TestWall:{false,true})
    {
        const Scene* World=TestWall ? &Fixture : nullptr;
        const int Copies=Count ? 8 : 2048;
        std::vector<ClipFlight> Cars(Copies,Initial);
        Sample(TestWall ? "step480_analytic" : "step480_flat",Count,0,Copies*Substeps,
            [&](){std::fill(Cars.begin(),Cars.end(),Initial);},
            [&](){for (auto& F:Cars) for (int K=0;K<Substeps;++K) Physics(F,World);},
            [&](){for (const auto& F:Cars) Verify(F);});
    }
    Output Buffer{};
    const auto Faces=Mesh(Initial,Buffer);
    if (Faces!=92*Count) throw std::runtime_error("unexpected topology");
    const int Draws=Count ? 64 : 65536;
    unsigned Emitted=0;
    Sample("mesh_emit",Count,Faces,Draws,
        [&](){Emitted=0;},
        [&](){for (int K=0;K<Draws;++K) Emitted+=Mesh(Initial,Buffer);},
        [&](){if (Emitted!=Faces*Draws) throw std::runtime_error("draw count");});
}
}
int main()
{
    std::cout<<std::fixed<<std::setprecision(6)
             <<"path,active_clips,triangles,calls_per_batch,batches,cpu_p50_us,cpu_p95_us,wall_p50_us,wall_p95_us\n";
    Bench(0);
    Bench(ClipFlight::Capacity);
    return std::cout.flush() ? 0 : 1;
}
