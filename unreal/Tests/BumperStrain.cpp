// c++ -std=c++20 -O3 -Wall -Wextra -Werror -pedantic Tests/BumperStrain.cpp -o BumperStrain
// ./BumperStrain Content/PosadkaData/runtime Saved/Supports/fleet [variant] [--loads] [--wing] > strain.csv
// Без --loads — стена и удар в столб справа и слева на 19,4 м/с, 15 шагов.
// С --loads — все 216 заездов BumperLoads, по девять шагов независимо от отрыва.
// --wing заменяет бампер двумя передними крыльями и дописывает в CSV
// номер панели P35M, 8 слева или 9 справа. Режим удара не меняется.
// Смятие облицовки до поворота в мире. Проверяем ориентацию объёмного
// поля в вершинах P35M и удлинение рёбер. Отрицательный якобиан означает
// локальный выворот поля. Он не обязательно виден на поверхности.
#include "BumperTrials.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;

struct Edges
{
    std::vector<double> Lengths,Stretch;
    void ReadMesh(const PanelMesh& Mesh)
    {
        for (const auto& T:Mesh.Faces)
            for (int K=0;K<3;++K)
                Lengths.push_back((Mesh.Rest[T[K]]-Mesh.Rest[T[(K+1)%3]]).Length());
        Stretch.reserve(Lengths.size());
    }
    double Quantile(const PanelMesh& Mesh)
    {
        std::size_t I=0;
        Stretch.clear();
        for (const auto& T:Mesh.Faces)
            for (int K=0;K<3;++K)
            {
                const double Len=Lengths[I++];
                if (Len<.01) continue; // менее 0,1 мм
                const auto D=Mesh.Now[T[K]]-Mesh.Now[T[(K+1)%3]];
                Stretch.push_back(D.Length()/Len);
            }
        if (Stretch.empty()) throw std::runtime_error("no edges");
        auto It=Stretch.begin()+Stretch.size()*99/100;
        std::nth_element(Stretch.begin(),It,Stretch.end());
        return *It;
    }
};

double Jacobian(const Field& Grid,Point P,Point D)
{
    // Шаг 0,1 мм в локальных сантиметрах. Та же выборка, что при экспорте.
    const auto Column=[&](Point Axis)
        { return Axis+(Grid.At(P+Axis*.01)-D)*100.; };
    const auto X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
    return X.Dot(Y.Cross(Z));
}

bool Run(int Id,const fs::path& Runtime,const fs::path& Folder,bool Loads,bool Wings)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const int ProfileId=Profile(Id,Model.Base);
    Bodies Car;
    if (!Car.Load(Model.Base,Read(Runtime/(std::string(Bodies::File(Model.Base))+".soft"))) ||
        !Car.Select(Model.Base,Id)) throw std::runtime_error("car");
    const auto Dir=Folder/std::to_string(Id);
    const std::string Name=Bodies::File(Model.Source);
    const auto World=FromPanels(Dir,Name);
    const int Count=Wings ? 2 : 1;
    PanelMesh Meshes[2];
    Edges Samples[2];
    const auto Number=[&](int K){return Wings ? 8+K : 2;};
    for (int K=0;K<Count;++K)
    {
        Meshes[K].Load(Dir/(Name+"_"+std::to_string(Number(K))+".p35"));
        Samples[K].ReadMesh(Meshes[K]);
    }
    auto& Parts=Car.Panels();
    Field Scratch;
    bool Good=true;
    for (double Speed:BumperTrials::Speeds)
    {
        if (!Loads && Speed!=Trial.Speed) continue;
        for (int Side:{0,-1,1})
        {
            BumperTrials::Hit(Car,ProfileId,Side,Speed,!Loads);
            for (int Tick=1;Tick<=(Loads ? 9 : 15);++Tick)
            {
                Car.Shell().Step(PosadkaDrive::StepTime);
                Parts.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
                if (!Car.Refresh()) throw std::runtime_error("refresh");
                for (int K=0;K<Count;++K)
                {
                    const int Index=Wings ? 6+K : 1;
                    auto& Cover=Meshes[K];
                    auto& Sample=Samples[K];
                    const auto* Grid=Parts.Frozen(Index);
                    if (!Grid)
                    {
                        if (!Parts.BuildLive(Index,Car.Grid,Scratch)) throw std::runtime_error("no cover field");
                        Grid=&Scratch;
                    }
                    double Min=1.e10;
                    unsigned Inverted=0;
                    Point Worst{};
                    for (std::size_t I=0;I<Cover.Rest.size();++I)
                    {
                        const Point V=Cover.Rest[I],D=Grid->At(V);
                        Cover.Now[I]=V+D;
                        const double J=Jacobian(*Grid,V,D);
                        if (!std::isfinite(J)) throw std::runtime_error("nonfinite deformation");
                        if (J<Min) { Min=J; Worst=V; }
                        Inverted+=J<=0.;
                    }
                    std::cout<<Id<<','<<Model.Spec.Type<<','<<Side<<','<<Tick<<','<<Parts.Get(Index,{}).Mode
                             <<','<<Cover.Rest.size()<<','<<Inverted<<','<<Min<<','<<Sample.Quantile(Cover)
                             <<','<<Worst.X<<','<<Worst.Y<<','<<Worst.Z<<','<<Speed;
                    if (Wings) std::cout<<','<<Number(K);
                    std::cout<<'\n';
                    if (Inverted && Good)
                    {
                        std::cerr<<"non-positive determinant, variant "<<Id<<" side "<<Side<<" tick "<<Tick<<'\n';
                        Good=false;
                    }
                }
            }
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Good;
}
}

int main(int argc,char** argv)
try
{
    bool Loads=false,Wings=false;
    while (argc>=4)
    {
        const std::string Arg=argv[argc-1];
        if (Arg=="--loads" && !Loads) Loads=true;
        else if (Arg=="--wing" && !Wings) Wings=true;
        else break;
        --argc;
    }
    if (argc!=3 && argc!=4) return 2;
    const int Start=argc==4 ? std::stoi(argv[3]) : 0;
    if (Start<0 || Start>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(9)<<"variant,car,side,step,mode,vertices,non_positive,min_det,p99_edge_ratio,x_cm,y_cm,z_cm,speed"
             <<(Wings ? ",panel" : "")<<'\n';
    bool Good=true;
    for (int I=Start;I<(argc==4 ? Start+1 : PosadkaLineup::Count);++I) Good&=Run(I,argv[1],argv[2],Loads,Wings);
    return Good ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
