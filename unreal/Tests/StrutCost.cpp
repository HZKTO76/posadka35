// ./StrutCost Content/PosadkaData/runtime Saved/Rails/fleet
// Правый столб, 19,4 м/с, по одному неподвижному состоянию на тактах 9 и 11.
// Считаем время CPU для BuildLive без чтения P35M, Soft, Refresh и вывода.
#include "BumperTrials.h"
#include <chrono>
#include <ctime>
#include <iomanip>

namespace
{
using namespace ReleaseMesh;
constexpr int Repeats=32;
double ClockUs()
{
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec T{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID,&T)) throw std::runtime_error("thread CPU clock");
    return T.tv_sec*1.e6+T.tv_nsec*.001;
#else
    // На системах без часов потока используем время по монотонным часам.
    return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

void Run(int Id,const fs::path& Runtime,const fs::path& Fleet)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    Bodies Car;
    const auto File=Runtime/(std::string(Bodies::File(Model.Base))+".soft");
    if (!Car.Load(Model.Base,Read(File)) || !Car.Select(Model.Base,Id)) throw std::runtime_error(File.string());
    const auto World=FromPanels(Fleet/std::to_string(Id),Bodies::File(Model.Source));
    BumperTrials::Hit(Car,Profile(Id,Model.Base),1,Trial.Speed,true);
    auto& Parts=Car.Panels();
    Field Buffer;
    for (int Tick=1;Tick<=11;++Tick)
    {
        Car.Shell().Step(PosadkaDrive::StepTime);
        Parts.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
        if (!Car.Refresh()) throw std::runtime_error("refresh");
        if (Tick!=9 && Tick!=11) continue;
        constexpr int Slots[]={1,6,7};
        double Times[3]{},Sum=0.;
        // Прогреваем выделение памяти и страницы буфера, затем повторяем те же три вызова.
        for (int Rep=-2;Rep<Repeats;++Rep) for (int K=0;K<3;++K)
        {
            const double Start=ClockUs();
            if (!Parts.BuildLive(Slots[K],Car.Grid,Buffer)) throw std::runtime_error("panel unavailable");
            const double Elapsed=ClockUs()-Start;
            if (Rep>=0) Times[K]+=Elapsed/Repeats;
            Sum+=Buffer.At({155.,K==1 ? -68. : 68.,48.}).Length();
        }
        if (!std::isfinite(Sum)) throw std::runtime_error("non-finite result");
        std::cout<<Id<<','<<Model.Spec.Type<<','<<Tick<<','<<Repeats;
        for (int Slot:Slots) std::cout<<','<<Parts.Get(Slot,{}).Mode;
        for (double T:Times) std::cout<<','<<T;
        std::cout<<','<<Times[0]+Times[1]+Times[2]<<','<<Sum<<'\n';
    }
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    std::cout<<std::fixed<<std::setprecision(6)
             <<"id,model,tick,repeats,mode2,mode8,mode9,bumper_us,left_us,right_us,total_us,checksum\n";
    for (int Id:{3,17,19,20}) Run(Id,argv[1],argv[2]);
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
