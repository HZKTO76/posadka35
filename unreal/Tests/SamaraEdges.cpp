#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cassert>
#include <numbers>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>

using namespace PosadkaBake;
using Coachwork::V3;
using Coachwork::FrontTrim::Match;
using Vintage::Point;
namespace fs=std::filesystem;

struct Panel
{
    FRefinedSection Paint,Trim;
};

// Измеряем конечные меши после формовки, на тех же P35M, что читает Bake.
static Panel Build(const fs::path& Root,int Id,int Number)
{
    const auto Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=PosadkaFleet::Cabin(Source).Id;
    const auto Path=Root/"panels"/(Name+"_"+std::to_string(Number)+".p35");
    std::ifstream In(Path,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Number) assert(FactoryBrake::Split(Source,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,Path.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Lineup::Build(Id,Number,Parts,Storage));
    Panel Out;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& S=Parts[I];
        assert(S.Vertices==Storage[I].View(S.Material).Vertices);
        assert(S.NumVertices==Storage[I].Vertices.size() && S.NumIndices==Storage[I].Indices.size());
        if (S.Material==1) Out.Trim=std::move(Storage[I]);
        if (S.Material==(Id==13 ? 21u : 19u)) Out.Paint=std::move(Storage[I]);
    }
    assert(!Out.Trim.Indices.empty() && !Out.Paint.Indices.empty());
    return Out;
}

using Edge=std::vector<FVertex>;
static Edge Boundary(const FRefinedSection& G,int Side)
{
    // У границы одно смежное лицо. Продольный V совпадает на обоих
    // листах, несмотря на дублирование вершин на швах нормалей.
    const auto OnEdge=[Side](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        const double U=(Side>0 ? 1. : 13.)/14.;
        return X>79. && Side*Y>61. && Z>68. && V.Color[3]==255 &&
            std::abs(V.UV[0]-U)<1.e-5;
    };
    std::map<std::pair<unsigned,unsigned>,unsigned> Uses;
    for (std::size_t I=0;I<G.Indices.size();I+=3)
        for (int J=0;J<3;++J)
        {
            const auto A=G.Indices[I+J],B=G.Indices[I+(J+1)%3];
            if (OnEdge(G.Vertices.at(A)) && OnEdge(G.Vertices.at(B))) ++Uses[std::minmax(A,B)];
        }
    std::map<float,FVertex,std::greater<>> Row;
    std::set<std::pair<float,float>> Links;
    for (const auto& [Pair,Count]:Uses) if (Count==1)
    {
        for (const auto I:{Pair.first,Pair.second})
        {
            const auto& V=G.Vertices[I];
            const auto It=Row.emplace(V.UV[1],V).first;
            const auto D=Point(It->second)-Point(V);
            assert(D.Dot(D)<1.e-8);
        }
        const auto A=G.Vertices[Pair.first].UV[1],B=G.Vertices[Pair.second].UV[1];
        assert(Links.insert(std::minmax(A,B)).second);
    }
    Edge Out;
    for (const auto& [V,P]:Row)
    {
        if (!Out.empty()) assert(Links.contains({V,Out.back().UV[1]}));
        Out.push_back(P);
    }
    assert(Out.size()>=25 && Links.size()+1==Out.size());
    assert(Out.front().UV[1]>.9999 && Out.back().UV[1]<.0001);
    return Out;
}

static void Compare(const Edge& A,const Edge& B,int Side)
{
    assert(A.size()==B.size());
    for (std::size_t I=0;I<A.size();++I)
    {
        assert(std::abs(A[I].UV[1]-B[I].UV[1])<1.e-5);
        const auto P=Point(A[I]),Q=Point(B[I]);
        assert(std::hypot(P.X-Q.X,P.Z-Q.Z)<.001);
        // Нулевой Side сравнивает зеркальные кромки одной детали.
        if (Side) assert(std::abs((Q.Y-P.Y)*Side-.39)<.001);
        else assert(std::abs(Q.Y+P.Y)<.001);
    }
}

static void Gasket(const FRefinedSection& G,const Edge& Hood,int Side)
{
    const auto Rubber=[Side](const FVertex& V)
    {
        return Match(V,.58,.04) && V.Color[0]==2 && V.Color[1]==3 && V.Color[2]==3 &&
            V.Position[1]*Side>60.f && V.Position[0]>79.f;
    };
    const auto N=Hood.size();
    std::vector<V3> Points;
    for (const auto& V:G.Vertices) if (Rubber(V)) Points.push_back(Point(V));
    assert(Points.size()==N*6);
    for (std::size_t I=0;I<N;++I)
    {
        const auto H=Point(Hood[I]);
        const auto T=Point(Hood[I+(I+1<N)])-Point(Hood[I-(I>0)]);
        const double L=std::hypot(T.X,T.Z);
        assert(L>.1);
        double Prev=-1.;
        for (std::size_t J=0;J<6;++J)
        {
            const auto D=Points[J*N+I]-H;
            // В сечении с поперечным уклоном листа 18% измеряем
            // высоту резины по нормали к продольному профилю.
            const double Run=D.Y*Side,Z=D.Z+.18*(Run-.39);
            const double Depth=(Z*T.X-D.X*T.Z)/L;
            assert(std::abs(D.X*T.X+Z*T.Z)<.001*L);
            assert(Run>Prev);
            Prev=Run;
            // Боковые загибы уходят под металл. На поверхности
            // уплотнитель касается обеих кромок даже у носка капота.
            if (J==0 || J==5)
            {
                assert(Depth<-.18 && (J==0 ? Run<0. : Run>.39));
                continue;
            }
            assert(std::abs(Depth)<.06);
            if (J==1) assert(std::abs(Run)<.001);
            if (J==4) assert(std::abs(Run-.39)<.001);
        }
    }
    unsigned Faces=0;
    for (std::size_t I=0;I<G.Indices.size();I+=3)
    {
        auto At=[&](int J)->const FVertex&{return G.Vertices.at(G.Indices[I+J]);};
        if (!Rubber(At(0))) continue;
        assert(Rubber(At(1)) && Rubber(At(2)));
        const auto A=Point(At(0));
        const auto Face=(Point(At(2))-A).Cross(Point(At(1))-A);
        assert(Face.Dot(Face)>1.e-10);
        for (int J=0;J<3;++J)
        {
            const auto& Normal=At(J).Normal;
            assert(std::abs(std::hypot(Normal[0],Normal[1],Normal[2])-1.)<.001);
            assert(Face.Dot({Normal[0],Normal[1],Normal[2]})>0.);
        }
        ++Faces;
    }
    assert(Faces==(N-1)*10);
}

// Контроль движения продольного ребра капота при целых петлях и
// открытом замке. Применяем преобразование панели из игровой модели,
// затем измеряем расстояния до отрезков неподвижного крыла.
static double Opening(int Id,const Edge& Cover,const Edge& Wing)
{
    const int Model=PosadkaPanels::Profile(Id,PosadkaLineup::Cars[Id].Base);
    const auto& Body=PosadkaPanels::Shapes[Model];
    PosadkaPanels::Panel Part;
    Part.Hit(Model,0,{0.,Body.Lip,Body.Nose},{0.,0.,-1.},14.,.17);
    assert(Part.Moving);
    Part.Axis.Mode=1;
    Part.Joint[0].Broken=true;
    double Smallest=100.;
    for (int I=0;I<=120;++I)
    {
        Part.Pitch=I*std::numbers::pi/360.;
        const auto Pose=Part.Local(0);
        for (const auto& V:Cover)
        {
            const auto P=Point(V);
            const auto Open=Pose.Origin+Pose.Apply({-.01*P.Y,.01*P.Z,.01*P.X});
            const V3 A{100.*Open.Z,-100.*Open.X,100.*Open.Y};
            for (std::size_t K=1;K<Wing.size();++K)
            {
                const auto B=Point(Wing[K-1]),D=Point(Wing[K])-B,Q=A-B;
                assert(D.Dot(D)>1.e-10);
                const double T=std::clamp(Q.Dot(D)/D.Dot(D),0.,1.);
                const auto Offset=Q-V3{D.X*T,D.Y*T,D.Z*T};
                Smallest=std::min(Smallest,std::sqrt(Offset.Dot(Offset)));
            }
        }
    }
    assert(Smallest>.34 && Smallest<=.391);
    return Smallest;
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
    {
        const auto Hood=Build(Root,Id,1);
        // Сопоставляем точки крепления с готовой деталью, включая изгиб
        // задней кромки. Шаг сетки по ширине у петли до 3 см.
        const int Model=PosadkaPanels::Profile(Id,PosadkaLineup::Cars[Id].Base);
        PosadkaPanels::Panel Part;
        Part.Hit(Model,0,{0.,.75,2.04},{0.,0.,-1.},14.,.17);
        for (int J:{1,2})
        {
            const auto Pin=Part.Joint[J].At;
            const V3 Bolt{100.*Pin.Z,-100.*Pin.X,100.*Pin.Y};
            assert(std::any_of(Hood.Paint.Vertices.begin(),Hood.Paint.Vertices.end(),
                [&](const FVertex& V){
                    const auto D=Point(V)-Bolt;
                    return D.Dot(D)<1.8*1.8;
                }));
        }
        const auto L=Boundary(Hood.Paint,-1),R=Boundary(Hood.Paint,1);
        const auto Left=Boundary(Build(Root,Id,8).Paint,-1),Right=Boundary(Build(Root,Id,9).Paint,1);
        Compare(L,R,0);
        Compare(Left,Right,0);
        Compare(L,Left,-1);
        Compare(R,Right,1);
        const double A=Opening(Id,L,Left),B=Opening(Id,R,Right);
        assert(std::abs(A-B)<.001);
        std::cout<<"Sweep 0..60 deg, minimum edge clearance "<<10.*std::min(A,B)<<" mm, ";
        Gasket(Hood.Trim,L,-1);
        Gasket(Hood.Trim,R,1);
        const auto Shell=Build(Root,Id,0);
        for (const auto& V:Shell.Trim.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            assert(!(X< -77. && Z>85. && std::abs(Y)>65. && Match(V,.50,0.) && V.Color[0]==4));
        }
        std::cout<<"Samara "<<Id<<" hood seam 3.9 mm, "<<L.size()<<" pairs per side\n";
    }
}
