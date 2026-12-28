// C++20 -O3. ./ReleaseRange Content/PosadkaData/runtime Saved/Guides/fleet [variant [--bumper]]
// Дополнительный режим --bumper проверяет отрыв на 13…25 м/с через 0,25 м/с
// у указанной машины. Требуется отрыв на каждой скорости в первые восемь шагов.
// Удар всей шириной о стену при пяти скоростях. Пять отделяемых деталей и корпус — P35M.
// По шаг 30 включительно считаем все сквозные пересечения с момента
// отрыва. release_travel_cm — максимальный ход вершины за шаг отрыва.
// Это измерение траектории. На первом шаге возможны контакты крепежа.
#include "ReleaseMesh.h"
#include <iomanip>
#include <span>

namespace
{
using namespace ReleaseMesh;

void Run(int Id,const fs::path& Runtime,const fs::path& Root,bool Dense)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const auto File=Runtime/(std::string(Bodies::File(Model.Base))+".soft");
    Bodies Car;
    if (!Car.Load(Model.Base,Read(File)) || !Car.Select(Model.Base,Id))
        throw std::runtime_error(File.string());
    const auto Dir=Root/std::to_string(Id);
    const auto Name=Bodies::File(Model.Source);
    const auto World=FromPanels(Dir,Name);
    Collection Panels;
    Load(Panels,Dir,Name);
    Field Core,Scratch;

    struct Stats
    {
        std::vector<Point> Prior;
        int First=0,Rows=0,Last=0;
        unsigned Pairs=0,Late=0;
        double Travel=0.;
    };
    constexpr double Speeds[]={17.4,18.4,Trial.Speed,20.4,21.4};
    constexpr int Bumper[]={2};
    const std::span<const int> Targets=Dense ? std::span<const int>(Bumper) : std::span<const int>(Loose);
    const int CountTrials=Dense ? 49 : int(std::size(Speeds));
    const int Steps=Dense ? 8 : 30;
    for (int TrialId=0;TrialId<CountTrials;++TrialId)
    {
        const double Speed=Dense ? 13.+TrialId*.25 : Speeds[TrialId];
        Car.Repair();
        constexpr Vec P{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z};
        constexpr Vec N{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
        Car.Shell().Hit(P,N,Speed,Trial.Radius,Trial.Slip);
        Car.Panels().Hit(Profile(Id,Model.Base),P,N,Speed,Trial.Radius,Trial.Slip);
        Stats Record[15];
        for (int K:Targets) Record[K].Prior=Panels[K].Rest;
        for (int Step=1;Step<=Steps;++Step)
        {
            Advance(Panels,Car,World,{},Core,Scratch);
            for (int K:Targets)
            {
                const auto& Part=Panels[K];
                auto& R=Record[K];
                if (Part.Mode<0 || Part.Mode>3 || (R.First && Part.Mode<2))
                    throw std::runtime_error("invalid panel mode");
                if (Part.Mode<2)
                {
                    R.Prior=Part.Now;
                    continue;
                }
                if (!R.First)
                {
                    R.First=Step;
                    for (std::size_t J=0;J<Part.Now.size();++J)
                        R.Travel=std::max(R.Travel,(Part.Now[J]-R.Prior[J]).Length());
                }
                unsigned Count=0;
                for (int J:Body) Count+=Part.Count(Panels[J]);
                R.Pairs+=Count;
                if (Count) { ++R.Rows; R.Last=Step; }
                if (Step>R.First) R.Late+=Count;
            }
        }
        for (int K:Targets)
        {
            const auto& R=Record[K];
            if (!R.First) throw std::runtime_error("missing panel release");
            std::cout<<Id<<','<<Model.Spec.Type<<','<<Speed<<','<<K<<','<<R.First<<','<<R.Rows<<','
                     <<R.Pairs<<','<<R.Late<<','<<R.Last<<','<<R.Travel<<'\n';
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
}
}

int main(int argc,char** argv)
try
{
    const bool Dense=argc==5 && std::string(argv[4])=="--bumper";
    if (argc!=3 && argc!=4 && !Dense) return 2;
    const int Start=argc>=4 ? std::stoi(argv[3]) : 0;
    if (Start<0 || Start>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(9)<<"variant,car,speed_mps,panel,release_step,crossing_rows,pairs,late_pairs,last_contact,release_travel_cm\n";
    for (int Id=Start;Id<(argc>=4 ? Start+1 : PosadkaLineup::Count);++Id)
        Run(Id,argv[1],argv[2],Dense);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
