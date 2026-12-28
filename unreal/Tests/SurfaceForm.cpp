// c++ -std=c++20 -O1 unreal/Tests/SurfaceForm.cpp -o /tmp/surface && /tmp/surface
#include "../Source/PosadkaBake/Private/P35SurfaceForm.h"
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35RoofRack.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <unordered_set>

namespace
{
using namespace PosadkaBake;
using SurfaceForm::Point;
using Coachwork::V3;
namespace fs=std::filesystem;

struct Report
{
    std::size_t Moved=0,New=0,Before=0,Folds=0;
    double Cap=0.,Side=0.;
};

V3 Area(const FRefinedSection& M,std::size_t I)
{
    const auto At=[&](unsigned K){return Point(M.Vertices.at(M.Indices.at(I+K)));};
    return (At(1)-At(0)).Cross(At(2)-At(0));
}

// Сравниваем все края с нечётным числом соседей. Односторонняя вставка
// треугольника оставила бы открытые отрезки даже при совпадении координат.
std::unordered_set<std::uint64_t> Boundary(const FRefinedSection& M)
{
    std::unordered_set<std::uint64_t> Edges;
    for (std::size_t I=0;I<M.Indices.size();I+=3) for (unsigned K=0;K<3;++K)
    {
        const auto Key=SurfaceForm::Key(M.Indices[I+K],M.Indices[I+(K+1)%3]);
        if (!Edges.erase(Key)) Edges.insert(Key);
    }
    return Edges;
}

void Check(const FRefinedSection& A,const FRefinedSection& B,int Panel,Report& R)
{
    const auto Extra=B.Vertices.size()-A.Vertices.size();
    if (Panel>=5 && Panel<=7)
    {
        assert(!Extra && A.Indices==B.Indices);
        assert(!std::memcmp(A.Vertices.data(),B.Vertices.data(),A.Vertices.size()*sizeof(FVertex)));
    }
    R.New+=Extra;
    R.Before+=A.Indices.size()/3;
    assert(B.Indices.size()==A.Indices.size()+Extra*6);
    if (Extra) assert(Boundary(A)==Boundary(B));
    else assert(A.Indices==B.Indices);
    for (std::size_t I=0;I<B.Vertices.size();++I)
    {
        const auto& V=B.Vertices[I];
        const auto N=SurfaceForm::Axis(V);
        assert(std::abs(N.Dot(N)-1.)<.002);
        if (I>=A.Vertices.size()) continue;
        const auto& U=A.Vertices[I];
        assert(!std::memcmp(U.UV,V.UV,sizeof(U.UV)) && !std::memcmp(U.Color,V.Color,sizeof(U.Color)));
        const auto Delta=Point(V)-Point(U);
        assert(Delta.Dot(Delta)<1.3 && Delta.X==0.);
        if (Delta.Dot(Delta)>.01) ++R.Moved;
        if (Panel==1) R.Cap=std::max(R.Cap,Delta.Z);
        if (Panel==10) R.Side=std::max(R.Side,std::abs(Delta.Y));
    }
    // Сколько исходных углов использовано в первых двух новых гранях.
    // Для 0,1,2,3 разделённых рёбер это соответственно 3, 2+2, 2+1, 1.
    auto Old=[&](std::size_t K)
    {
        int Count=0;
        for (unsigned J=0;J<3;++J) Count+=B.Indices.at(K+J)<A.Vertices.size();
        return Count;
    };
    std::size_t K=0;
    for (std::size_t I=0;I<A.Indices.size();I+=3)
    {
        const auto Original=Area(A,I);
        const int N=Old(K)==3 ? 1 : Old(K)==1 ? 4 : Old(K+3)==2 ? 2 : 3;
        for (int J=0;J<N;++J,K+=3)
        {
            const auto Current=Area(B,K);
            if (Original.Dot(Original)>1.e-9 && Original.Dot(Current)<=0.)
            {
                const auto P=Point(A.Vertices[A.Indices[I]]);
                if (R.Folds<5) std::cerr<<"fold "<<Panel<<' '<<P.X<<" "<<P.Y<<" "<<P.Z<<" area "<<Original.Dot(Original)<<" N "<<N<<'\n';
                ++R.Folds;
            }
        }
    }
    assert(K==B.Indices.size());
}

// Две грани цилиндра R=200 мм с поперечной хордой 40 мм. В середине
// диагонали стрела должна приблизиться к радиусу с точностью 0,01 мм.
void Cylinder()
{
    FRefinedSection Sheet;
    for (float X:{-2.f,2.f}) for (float Y:{-1.f,1.f})
    {
        FVertex V{{X,Y,std::sqrt(396.f)},{0,0,1},{0,0},{255,255,255,255}};
        Sheet.Vertices.push_back(V);
    }
    Sheet.Indices={0,1,2,2,1,3};
    SurfaceForm::Curve(Sheet);
    assert(Sheet.Vertices.size()==4);
    for (auto& V:Sheet.Vertices)
    {
        V.Normal[0]=V.Position[0]/20.f;
        V.Normal[2]=V.Position[2]/20.f;
    }
    SurfaceForm::Curve(Sheet);
    assert(Sheet.Vertices.size()==5 && Sheet.Indices.size()==12);
    const auto Center=Point(Sheet.Vertices.back());
    assert(Center.X==0. && Center.Y==0. && std::abs(Center.Z-20.)<.001);
}

void Bake(const fs::path& Root,int Id,int Panel,Report& R)
{
    const int Source=PosadkaLineup::Cars[Id].Source;
    const auto Name=std::string(Source ? PosadkaFleet::Cabin(Source).Id : "saray")+"_"+std::to_string(Panel);
    std::ifstream In(Root/"panels"/(Name+".p35"),std::ios::binary);
    assert(In);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    FRefinedSection Chassis,Arches,Rack;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel && Source) assert(FactoryBrake::Split(Source,Parts,Chassis,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    if (!Panel && !Source) assert(RoofRack::Fit(Parts,Rack));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,Name,Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Lineup::Assemble(Id,Panel,Parts,Storage));
    const auto Old=Storage;
    assert(SurfaceForm::Apply(Id,Panel,Parts,Storage));
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto S=Storage[I].View(Parts[I].Material);
        assert(S.Vertices==Parts[I].Vertices && S.Indices==Parts[I].Indices);
        assert(S.NumVertices==Parts[I].NumVertices && S.NumIndices==Parts[I].NumIndices);
        Check(Old[I],Storage[I],Panel,R);
    }
}
}

int main(int Argc,char** Argv)
{
    Cylinder();
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    std::size_t Folds=0;
    std::cout<<"model triangles added moved_gt_1mm hood_mm door_mm folds\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        Report R;
        for (int Panel=0;Panel<15;++Panel) Bake(Root,Id,Panel,R);
        std::cout<<Id<<" "<<R.Before<<" "<<R.New*2<<" "<<R.Moved<<" "<<10.*R.Cap<<" "<<10.*R.Side<<" "<<R.Folds<<std::endl;
        assert(R.New>50 && R.Moved>500 && R.Side>.20 && R.Cap>.32);
        assert(R.New*2<R.Before/4);
        Folds+=R.Folds;
    }
    assert(!Folds);
}
