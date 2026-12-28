// c++ -O3 -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic Tests/BumperLoads.cpp -o BumperLoads
// ./BumperLoads Content/PosadkaData/runtime Saved/Supports/fleet [variant] > bumper.csv
// Стена Bench[3] и зеркальные удары в угол, как в BumperClearance, с учётом
// ширины и свеса. Скорость удара в м/с. Шаги по 1/120 с. Ищем отрыв на
// первых шести шагах (0 — не было), при отрыве следим шесть шагов с него.
// near — сторона удара, для стены правый борт (+Y UE). Кромки — крайние
// шестые ширины P35M. Пары считаем с тем же составом кузова, что DebrisBody.
// Это счётчик пересечений, не глубина. out — наружу, crush — назад, down — вниз
// в локальных мм бампера без движения оторванной детали как целого.
#include "BumperTrials.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;
constexpr int Window=6;

static_assert(PosadkaLineup::Count==24);

struct Bend
{
    double Out=0.,Crush=0.,Down=0.;
};

struct Zone
{
    PanelMesh Part;
    std::vector<double> Weights;
    double Area=0.;

    // Зафиксировать принадлежность каждого треугольника до удара.
    // Усреднение по площади, чтобы сетка крепежа не перевешивала лист.
    void Prepare(const PanelMesh& Trim)
    {
        if (Part.Faces.empty()) throw std::runtime_error("empty bumper zone");
        Part.Rest=Trim.Rest;
        Part.Split(0,unsigned(Part.Faces.size()));
        Part.Bounds.resize(Part.Faces.size());
        Part.Now.resize(Part.Rest.size());
        Weights.resize(Part.Rest.size());
        for (auto T:Part.Faces)
        {
            auto [I,J,K]=T;
            const auto& P=Part.Rest;
            const double A=(P[J]-P[I]).Cross(P[K]-P[I]).Length()*.5;
            Area+=A;
            for (auto V:T) Weights[V]+=A/3.;
        }
        if (!(Area>0.)) throw std::runtime_error("zero area");
    }

    Bend Measure(const PanelMesh& Trim,const Pose& T,int Side)
    {
        // Положение вершин уже рассчитано ReleaseMesh::Advance.
        // Обновляем только дерево для подмножества треугольников.
        Part.Rest=Trim.Now;
        Part.Update(nullptr,{});
        Bend B;
        for (std::size_t I=0;I<Weights.size();++I)
        {
            if (!Weights[I]) continue;
            const auto P=Trim.Now[I];
            const auto Q=Vec{-P.Y,P.Z,P.X}-T.Origin*100.;
            B.Out+=Weights[I]*Side*(-Q.Dot(T.Right)-Trim.Rest[I].Y);
            B.Crush+=Weights[I]*(Trim.Rest[I].X-Q.Dot(T.Forward));
            B.Down+=Weights[I]*(Trim.Rest[I].Z-Q.Dot(T.Up));
        }
        if (!std::isfinite(B.Out) || !std::isfinite(B.Crush) || !std::isfinite(B.Down))
            throw std::runtime_error("invalid bend");
        return {B.Out*10./Area,B.Crush*10./Area,B.Down*10./Area};
    }
};

struct Row
{
    int Mode=0,Mask=0;
    Bend Flex[3]{};
    unsigned Hits[3]{},ByBody[std::size(Body)]{},Pairs=0;

    void Sample(std::array<Zone,3>& Zones,const Collection& Panels,const Pose& T,int Broken)
    {
        const auto& Trim=Panels[2];
        Mode=T.Mode;
        Mask=Broken;
        for (int I=0;I<3;++I) Flex[I]=Zones[I].Measure(Trim,T,I-1);
        for (unsigned J=0;J<std::size(Body);++J)
        {
            const auto& Other=Panels[Body[J]];
            const unsigned N=Trim.Count(Other);
            ByBody[J]=N;
            Pairs+=N;
            unsigned Check=0;
            for (int I=0;I<3;++I)
            {
                const unsigned M=Zones[I].Part.Count(Other);
                Check+=M;
                Hits[I]+=M;
            }
            if (Check!=N) throw std::runtime_error("triangle partition");
        }
    }

    void Print(int Side,const Row& Stock) const
    {
        const int Near=1+Side,Far=1-Side;
        std::cout<<','<<Mode<<','<<Mask<<','<<Stock.Pairs<<','<<Stock.Hits[Near]<<','<<Stock.Hits[Far]
                 <<','<<Pairs<<','<<Hits[Near]<<','<<Hits[Far]<<','<<Hits[1]
                 <<','<<Flex[Near].Out<<','<<Flex[Far].Out<<','<<Flex[Near].Crush
                 <<','<<Flex[Far].Crush<<','<<Flex[1].Crush
                 <<','<<Flex[Near].Down<<','<<Flex[Far].Down<<','<<Flex[1].Down;
        for (unsigned N:ByBody) std::cout<<','<<N;
        std::cout<<'\n';
    }
};

bool Run(int Id,const fs::path& Runtime,const fs::path& Root)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const int Index=Profile(Id,Model.Base);
    const auto File=Runtime/(std::string(Bodies::File(Model.Base))+".soft");
    Bodies Car;
    if (!Car.Load(Model.Base,Read(File)) || !Car.Select(Model.Base,Id)) throw std::runtime_error(File.string());
    const auto Dir=Root/std::to_string(Id);
    const auto Name=Bodies::File(Model.Source);
    const auto World=FromPanels(Dir,Name);
    Collection Panels;
    Load(Panels,Dir,Name);
    for (auto& A:Panels) A.Update(nullptr,{});
    const auto& Trim=Panels[2];
    const auto B=Trim.Tree.front().Bounds;
    const double Middle=.5*(B.Lo.Y+B.Hi.Y),Limit=(B.Hi.Y-B.Lo.Y)/3.;
    std::array<Zone,3> Zones;
    for (auto [I,J,K]:Trim.Faces)
    {
        const double Y=(Trim.Rest[I].Y+Trim.Rest[J].Y+Trim.Rest[K].Y)/3.-Middle;
        Zones[Y< -Limit ? 0 : Y>Limit ? 2 : 1].Part.Faces.push_back({I,J,K});
    }
    for (auto& Z:Zones) Z.Prepare(Trim);
    bool Good=true;
    Row Stock;
    Stock.Sample(Zones,Panels,{},0);

    for (double Speed:BumperTrials::Speeds) for (int Side:{0,-1,1})
    {
        BumperTrials::Hit(Car,Index,Side,Speed,false);
        auto& Pieces=Car.Panels();
        Field Core,Scratch;
        Row Rows[2*Window];
        int First=0,End=Window;
        for (int Step=1;Step<=End;++Step)
        {
            Advance(Panels,Car,World,{},Core,Scratch);
            if (Trim.Mode<0 || Trim.Mode>3 || (First && Trim.Mode<2))
                throw std::runtime_error("invalid bumper state");
            if (!First && Trim.Mode>=2)
            {
                First=Step;
                End=First+Window-1;
            }
            Rows[Step].Sample(Zones,Panels,Pieces.Get(1,{}),Pieces.Broken(1));
        }
        if (!Side && Speed==Trial.Speed && !First) throw std::runtime_error("missing wall70 release");
        for (int Step=1;Step<=End;++Step)
        {
            std::cout<<Id<<','<<Model.Spec.Type<<','<<(Side ? (Side<0 ? "left":"right") : "wall")
                     <<','<<Speed<<','<<Step<<','<<First;
            Rows[Step].Print(Side ? Side:1,Stock);
            // Первый шаг может включать проход через полку крепления.
            // Дальше кромка должна уйти от всех оставшихся частей кузова.
            if (First && Step>First && Rows[Step].Pairs)
            {
                std::cerr<<"variant "<<Id<<" side "<<Side<<" speed "<<Speed<<" step "
                         <<Step<<" after release: "<<Rows[Step].Pairs<<" crossing pairs\n";
                Good=false;
            }
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Good;
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && argc!=4) return 2;
    int Id=0;
    try
    {
        std::cout<<std::setprecision(9)
                 <<"variant,car,load,speed_mps,step,release_step,mode,broken_mask,stock_pairs,stock_near,stock_far"
                 <<",pairs,near_pairs,far_pairs,center_pairs,near_out_mm,far_out_mm,near_crush_mm,far_crush_mm,center_crush_mm"
                 <<",near_down_mm,far_down_mm,center_down_mm";
        for (int J:Body) std::cout<<",panel_"<<J;
        std::cout<<'\n';
        if (argc==4)
        {
            const std::string Arg=argv[3];
            std::size_t N=0;
            Id=std::stoi(Arg,&N);
            if (N!=Arg.size() || Id<0 || Id>=PosadkaLineup::Count) return 2;
        }
        const int End=argc==4 ? Id+1 : PosadkaLineup::Count;
        bool Good=true;
        for (;Id<End;++Id) Good&=Run(Id,argv[1],argv[2]);
        return Good ? 0 : 1;
    }
    catch (const std::exception& Error)
    {
        std::cerr<<"variant "<<Id<<' '<<Error.what()<<'\n';
        return 1;
    }
}
