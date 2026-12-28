// c++ -std=c++20 -O3 -Wall -Wextra -Werror -pedantic Tests/ReleaseFleet.cpp -o ReleaseFleet
// ./ReleaseFleet Content/PosadkaData/runtime Saved/Contact/final > release.csv
// Стена, 70 км/ч. По строке на каждый шаг 120 Гц от отрыва до 30-го шага.
// panel — номер P35M: капот 1, бампер 2, фары 5 и 6, решётка 7.
// pairs — число пар треугольников с остальным кузовом, stock_pairs — до удара.
// Это не глубина проникновения. Заводские наложения не вычитаем из замеров.
#include "ReleaseMesh.h"

namespace
{
using namespace ReleaseMesh;
constexpr int End=30;
static_assert(PosadkaLineup::Count==24 && std::size(Loose)==5);
static_assert([]
{
    int Seen[15]{};
    for (int K:Loose) ++Seen[K];
    for (int K:Body) ++Seen[K];
    for (int N:Seen) if (N!=1) return false;
    return true;
}());

bool Run(int Id,const fs::path& Runtime,const fs::path& Root)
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
    for (auto& A:Panels) A.Update(nullptr,{});
    unsigned Stock[15]{};
    for (int K:Loose) for (int J:Body) Stock[K]+=Panels[K].Count(Panels[J]);

    Hit(Car,Profile(Id,Model.Base));
    Field Core,Scratch;
    bool Ok=true;
    int First[15]{},Rows[15]{};
    for (int Step=1;Step<=End;++Step)
    {
        Advance(Panels,Car,World,{},Core,Scratch);
        for (int K:Loose)
        {
            const auto& A=Panels[K];
            if (A.Mode<0 || A.Mode>3 || (First[K] && A.Mode<2))
                throw std::runtime_error("invalid panel state "+std::to_string(K));
            if (A.Mode<2) continue;
            if (!First[K]) First[K]=Step;
            std::cout<<Id<<','<<Model.Spec.Type<<','<<Step<<','<<K<<','<<A.Mode<<','<<First[K]<<','<<Stock[K];
            unsigned Pairs=0;
            for (int J:Body)
            {
                const unsigned N=A.Count(Panels[J]);
                std::cout<<','<<N;
                Pairs+=N;
            }
            std::cout<<','<<Pairs<<'\n';
            // После отрыва бампер не должен пересекать кузов ни на одной
            // машине. Отдельно проверяем 2114 и капоты с новой осью.
            const bool Hood=K==1 && (Id==9 || Id==17 || Id==18 ||
                                     Id==PosadkaLineup::Matiz || Id==PosadkaLineup::Tico);
            if (Pairs && (K==2 || Id==PosadkaLineup::Torp || Hood))
            {
                if (Ok) std::cerr<<"variant "<<Id<<" step "<<Step<<" panel "<<K
                                 <<" crosses body ("<<Pairs<<" pairs)\n";
                Ok=false;
            }
            ++Rows[K];
        }
    }
    for (int K:Loose)
        if (!First[K] || Rows[K]!=End-First[K]+1)
            throw std::runtime_error("incomplete release for panel "+std::to_string(K));
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Ok;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    std::cout<<"variant,car,step,panel,mode,release_step,stock_pairs";
    for (int J:Body) std::cout<<",panel_"<<J;
    std::cout<<",pairs\n";
    int Id=0;
    try
    {
        bool Ok=true;
        for (;Id<PosadkaLineup::Count;++Id) Ok&=Run(Id,argv[1],argv[2]);
        return Ok ? 0 : 1;
    }
    catch (const std::exception& Error)
    {
        std::cerr<<"variant "<<Id<<" "<<Error.what()<<'\n';
        return 1;
    }
}
