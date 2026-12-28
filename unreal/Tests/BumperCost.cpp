// Из unreal, C++20 -O3 -DNDEBUG. Измеряет только построение поля бампера.
// ./BumperCost Content/PosadkaData/runtime Saved/Supports/fleet > build.csv
#include "BumperTrials.h"
#include <chrono>
#include <ctime>
#include <iomanip>

namespace
{
using namespace ReleaseMesh;

double ClockUs()
{
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec T{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID,&T)) throw std::runtime_error("CPU clock");
    return T.tv_sec*1.e6+T.tv_nsec*.001;
#else
    return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

void Run(int Id,const fs::path& Runtime,const fs::path& Folder)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const int Index=Profile(Id,Model.Base);
    Bodies Car;
    if (!Car.Load(Model.Base,Read(Runtime/(std::string(Bodies::File(Model.Base))+".soft"))) ||
        !Car.Select(Model.Base,Id)) throw std::runtime_error("car");
    const auto World=FromPanels(Folder/std::to_string(Id),Bodies::File(Model.Source));
    Field Buffer;
    auto& Panels=Car.Panels();
    for (double Speed:BumperTrials::Speeds) for (int Side:{0,-1,1})
    {
        BumperTrials::Hit(Car,Index,Side,Speed,false);
        for (int Tick=1;Tick<=9;++Tick)
        {
            Car.Shell().Step(PosadkaDrive::StepTime);
            Panels.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
            if (!Car.Refresh()) throw std::runtime_error("refresh");
            if (!Panels.HasLive(1)) continue;
            double Times[5]{};
            for (int J=-1;J<5;++J)
            {
                const auto Begin=ClockUs();
                if (!Panels.BuildLive(1,Car.Grid,Buffer)) throw std::runtime_error("field");
                if (J>=0) Times[J]=ClockUs()-Begin;
            }
            std::sort(std::begin(Times),std::end(Times));
            std::cout<<Id<<','<<Model.Spec.Type<<','<<Side<<','<<Speed<<','<<Tick<<','<<Times[2]<<'\n';
        }
    }
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    std::cout<<std::fixed<<std::setprecision(4)<<"variant,car,side,speed,step,median_us\n";
    for (int I=0;I<PosadkaLineup::Count;++I) Run(I,argv[1],argv[2]);
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
