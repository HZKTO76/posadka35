// Из unreal/ — c++ -std=c++20 -O3 Tests/ArchMesh.cpp -o Saved/Flatten/ArchMesh
// Поток ArchSurface.py | Saved/Flatten/ArchMesh Content/PosadkaData/runtime Saved/PlateFit/lip/fleet/3
// Вход в см в осях кузова, после WPO шины и поворота колеса.
// Считаем сквозные пересечения пар треугольников, как в WheelSweep.
// Касания вершиной и наложение в одной плоскости не входят в счёт.
#include "BumperTrials.h"
#include "HubAssembly.h"
#include <bit>
#include <cstdint>
#include <limits>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
using namespace ReleaseMesh;
using XYZ=std::array<float,3>;
using Counts=std::array<std::uint64_t,15>;
static_assert(std::endian::native==std::endian::little);
static_assert(sizeof(double)==8 && sizeof(int)==4 && sizeof(XYZ)==12 && sizeof(Triangle)==12);

template<class T>
void Input(T* Data,std::size_t N)
{
    if (!std::cin.read(reinterpret_cast<char*>(Data),std::streamsize(sizeof(T)*N)))
        throw std::runtime_error("truncated tyre frame");
}

// Count возвращает unsigned. Разбиваем крупные деревья до безопасной
// верхней границы числа пар даже при полностью совпадающих коробах.
std::uint64_t Crossings(const PanelMesh& Tyre,const PanelMesh& Other,unsigned I=0)
{
    const auto& A=Tyre.Tree[I];
    if (std::uint64_t(A.End-A.Begin)*Other.Faces.size()<=std::numeric_limits<unsigned>::max())
        return Tyre.Count(Other,I,0);
    if (!A.Left) throw std::runtime_error("panel too large");
    return Crossings(Tyre,Other,A.Left)+Crossings(Tyre,Other,A.Right);
}

struct Stream
{
    PanelMesh Tyre;
    std::vector<Triangle> Previous,Faces;
    std::vector<XYZ> Vertices;

    void Header(double Speed,int Side,int Wet,int Tick)
    {
        // <diiiii без выравнивания и хвостового заполнения.
        double U;
        int V[5];
        Input(&U,1);
        Input(V,5);
        const auto [S,W,T,N,F]=V;
        if (U!=Speed || S!=Side || W!=Wet || T!=Tick)
            throw std::runtime_error("unexpected pose or order");
        if (N<3 || N>65536 || F<1 || F>131072)
            throw std::runtime_error("invalid tyre dimensions");
        Vertices.resize(N);
        Faces.resize(F);
        Input(Faces.data(),Faces.size());
        if (Previous==Faces && Tyre.Rest.size()==Vertices.size()) return;
        for (auto [A,B,C]:Faces)
            if (A>=Vertices.size() || B>=Vertices.size() || C>=Vertices.size() || A==B || B==C || A==C)
                throw std::runtime_error("invalid tyre indices");
        // Split меняет порядок Faces. Сохраняем вход отдельно и повторно
        // строим дерево только при смене топологии (например OpenCasing).
        Previous=Faces;
        Tyre.Faces=Faces;
        Tyre.Tree.clear();
        Tyre.Bounds.resize(Faces.size());
        Tyre.Rest.resize(N);
        Tyre.Now.resize(N);
    }

    Counts Measure(const Collection& Panels)
    {
        Input(Vertices.data(),Vertices.size());
        for (std::size_t J=0;J<Vertices.size();++J)
        {
            const auto [X,Y,Z]=Vertices[J];
            if (!(std::abs(X)<10000.f && std::abs(Y)<10000.f && std::abs(Z)<10000.f))
                throw std::runtime_error("invalid tyre position");
            Tyre.Rest[J]={X,Y,Z};
        }
        if (Tyre.Tree.empty()) Tyre.Split(0,unsigned(Faces.size()));
        Tyre.Update(nullptr,{});
        Counts Result{};
        for (std::size_t K=0;K<Panels.size();++K) Result[K]=Crossings(Tyre,Panels[K]);
        return Result;
    }
};

std::uint64_t Total(const Counts& Values)
{
    std::uint64_t Sum=0;
    for (auto V:Values) Sum+=V;
    return Sum;
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=3) return 2;
#ifdef _WIN32
    if (_setmode(_fileno(stdin),_O_BINARY)==-1) throw std::runtime_error("binary stdin");
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    using namespace ReleaseMesh;
    constexpr int Id=PosadkaLineup::Torp;
    Bodies Car;
    if (!Car.Load(Id,Read(fs::path(Argv[1])/"torp.soft")) || !Car.Select(Id,Id))
        throw std::runtime_error("body");
    Collection Panels;
    Load(Panels,Argv[2],"torp");
    Field Core,Scratch;
    Stream Mesh;
    std::cout<<"speed,side,wet,tick,nv,nfaces,before,after";
    for (auto Prefix:{"before_","after_"})
        for (int K=0;K<15;++K) std::cout<<','<<Prefix<<K;
    std::cout<<'\n';
    for (double Speed:{13.,19.4,25.}) for (int Side:{-1,1}) for (int Wet:{0,1})
    {
        BumperTrials::Hit(Car,Id,Side,Speed,true);
        for (int Tick=1;Tick<=120;++Tick)
        {
            Mesh.Header(Speed,Side,Wet,Tick);
            // Те же шаги без сцены обломков, что и в ArchContact.inl.
            auto& Rack=Car.Panels();
            if (Car.Shell().Active()) Car.Shell().Step(PosadkaDrive::StepTime);
            if (Rack.Active() || Rack.HasDebris()) Rack.Step(PosadkaDrive::StepTime,Car.Shell(),{});
            if (!Car.Refresh()) throw std::runtime_error("field");
            HubAssembly::Place(Car,Panels,{},Tick,false,Core,Scratch);
            const auto Before=Mesh.Measure(Panels);
            const auto After=Mesh.Measure(Panels);
            std::cout<<Speed<<','<<Side<<','<<Wet<<','<<Tick<<','<<Mesh.Vertices.size()<<','<<Mesh.Faces.size()
                     <<','<<Total(Before)<<','<<Total(After);
            for (const auto* Values:{&Before,&After}) for (auto V:*Values) std::cout<<','<<V;
            std::cout<<'\n';
        }
    }
    if (std::cin.peek()!=std::char_traits<char>::eof() || std::cin.bad())
        throw std::runtime_error("trailing data or failed input");
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
