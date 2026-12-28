// Из unreal/ собрать с -std=c++20 -O3.
// ./SeamContact Content/PosadkaData/runtime Saved/Rails/fleet [variant] [--folds]
// Те же пять ударов и 15 шагов, что в HubContact. Единственная пара строк
// tick=0 снимается до первого удара. Считаем пары пересекающихся треугольников,
// не глубину контакта. Скрытые детали и крепёж не исключаем.
#include "BumperTrials.h"
#include "DamageSampling.h"
#include <charconv>

namespace
{
using namespace ReleaseMesh;
constexpr int Files[]={0,2,8,9,10,11};

// Как в HubClearance --folds, имитируем ветвь металла только на P35M 2,8,9.
void Folds(int K,PanelMesh& Panel,Bodies& Car,const Field& Base,Field& Scratch)
{
    const int N=K==2 ? 1 : K-2;
    auto& Rack=Car.Panels();
    const auto* Grid=Rack.Frozen(N);
    if (!Grid) Grid=Rack.BuildLive(N,Car.Grid,Scratch) ? &Scratch : &Base;
    Field Half=*Grid;
    DamageSampling::ToHalf(Half);
    auto Rest=Panel.Rest;
    for (auto& P:Panel.Rest) P=P+DamageSampling::Metal(Half,P);
    Panel.Update(nullptr,Rack.Get(N,{}));
    Panel.Rest.swap(Rest);
}

void Run(int Id,const fs::path& Runtime,const fs::path& Fleet,bool Fold)
{
    const auto& Entry=PosadkaLineup::Cars[Id];
    const auto Model=Profile(Id,Entry.Base);
    Bodies Car;
    if (!Car.Load(Entry.Base,Read(Runtime/(std::string(Bodies::File(Entry.Base))+".soft"))) ||
        !Car.Select(Entry.Base,Id)) throw std::runtime_error("invalid body");
    const auto Dir=Fleet/std::to_string(Id);
    const std::string Name=Bodies::File(Entry.Source);
    const auto World=FromPanels(Dir,Name);
    Collection Parts;
    for (int K:Files)
    {
        Parts[K].Load(Dir/(Name+"_"+std::to_string(K)+".p35"));
        Parts[K].Update(nullptr,{});
    }
    const auto Record=[&](const char* Test,double Speed,int Side,int Tick)
    {
        for (int I=0;I<2;++I)
        {
            const auto& Wing=Parts[8+I];
            const auto& Door=Parts[10+I];
            std::cout<<Id<<','<<Entry.Spec.Type<<','<<Test<<','<<Speed<<','<<Side<<','<<Tick<<','<<I<<','
                     <<Wing.Mode<<','<<Door.Mode<<','<<Parts[2].Mode<<','
                     <<Wing.Count(Door)<<','<<Wing.Count(Parts[0])<<','<<Parts[2].Count(Wing)<<','<<Fold<<'\n';
        }
    };
    Record("rest",0.,0,0);
    Field Core,Scratch;
    for (int Case=0;Case<5;++Case)
    {
        const int Side=!Case ? 0 : Case%2 ? 1 : -1;
        const bool Post=Case==1 || Case==2;
        const double Speed=Case>=3 ? 25. : Trial.Speed;
        BumperTrials::Hit(Car,Model,Side,Speed,Post);
        for (int Tick=1;Tick<=15;++Tick)
        {
            Advance(Parts,Car,World,{},Core,Scratch);
            if (Fold)
            {
                const Field& Base=Car.Panels().Foundation(Car.Grid,Core);
                for (int K:{2,8,9}) Folds(K,Parts[K],Car,Base,Scratch);
            }
            Record(!Case ? "wall" : Post ? "post" : "load",Speed,Side,Tick);
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
}
}

int main(int argc,char** argv)
try
{
    const bool Fold=argc>=4 && std::string(argv[argc-1])=="--folds";
    const int Args=argc-int(Fold);
    if (Args!=3 && Args!=4) return 2;
    int First=0,End=PosadkaLineup::Count;
    if (Args==4)
    {
        const std::string S=argv[3];
        const auto [P,Error]=std::from_chars(S.data(),S.data()+S.size(),First);
        if (Error!=std::errc{} || P!=S.data()+S.size() || First<0 || First>=End) return 2;
        End=First+1;
    }
    std::cout<<"variant,car,test,speed_mps,side,tick,corner,wing_mode,door_mode,bumper_mode,wing_door,wing_body,bumper_wing,folds\n";
    for (int Id=First;Id<End;++Id) Run(Id,argv[1],argv[2],Fold);
    return 0;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
