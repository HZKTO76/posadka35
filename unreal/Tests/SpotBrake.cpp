// c++ -std=c++20 -O1 -Wall -Wextra -Werror -pedantic Tests/SpotBrake.cpp -o Saved/SpotBrake
// Saved/SpotBrake Content/PosadkaData > Saved/spot-brake.csv
#include "../Source/PosadkaBake/Private/P35SpotBody.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35BrakeCasting.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Point=Coachwork::V3;
namespace fs=std::filesystem;

struct Input
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;

    explicit Input(const fs::path& File)
    {
        std::ifstream In(File,std::ios::binary);
        assert(In);
        Bytes.assign(std::istreambuf_iterator<char>(In),{});
        assert(!Parse(Bytes,Parts));
    }
};

// При чистом вертикальном ходе кузова расстояние вдоль Z меняется
// линейно. Минимум на паре треугольников достигается в одном из углов
// их общего многоугольника в XY, включая пересечения проекций рёбер.
struct Triangle
{
    Point P[3];
    double U0=1.e6,U1=-1.e6,V0=1.e6,V1=-1.e6,Z0=1.e6;
    Triangle(const FSection& Part,unsigned I,Point Origin)
    {
        for (unsigned J=0;J<3;++J)
        {
            const auto V=Part.Vertex(Part.IndexAt(I+J));
            const auto [X,Y,Z]=V.Position;
            auto& Q=P[J];
            Q={X-Origin.X,Y-Origin.Y,Z-Origin.Z};
            U0=std::min(U0,Q.X);U1=std::max(U1,Q.X);
            V0=std::min(V0,Q.Y);V1=std::max(V1,Q.Y);
            Z0=std::min(Z0,Q.Z);
        }
    }
    static double Cross(Point A,Point B){return A.X*B.Y-A.Y*B.X;}
    double Above(const Triangle& Other,double Sign) const
    {
        const auto U=P[1]-P[0],V=P[2]-P[0];
        const double D=Cross(U,V);
        if (std::abs(D)<1.e-11) return 1.e6;
        double Best=1.e6;
        for (const auto Q:Other.P)
        {
            const auto W=Q-P[0];
            const double S=Cross(W,V)/D,T=Cross(U,W)/D;
            if (S>=-1.e-8 && T>=-1.e-8 && S+T<=1.00000001)
                Best=std::min(Best,Sign*(W.Z-S*U.Z-T*V.Z));
        }
        return Best;
    }
    double Gap(const Triangle& Wheel) const
    {
        if (Wheel.U0>U1 || Wheel.U1<U0 || Wheel.V0>V1 || Wheel.V1<V0) return 1.e6;
        double Best=std::min(Above(Wheel,-1.),Wheel.Above(*this,1.));
        for (int I=0;I<3;++I) for (int J=0;J<3;++J)
        {
            const auto U=P[(I+1)%3]-P[I],V=Wheel.P[(J+1)%3]-Wheel.P[J];
            const auto W=Wheel.P[J]-P[I];
            const double D=Cross(U,V);
            if (std::abs(D)<1.e-11) continue;
            const double S=Cross(W,V)/D,T=Cross(W,U)/D;
            if (S>=-1.e-8 && S<=1.00000001 && T>=-1.e-8 && T<=1.00000001)
                Best=std::min(Best,S*U.Z-T*V.Z-W.Z);
        }
        return Best;
    }
};

double Clearance(const std::vector<FSection>& Body,Point Hub,const FSection& Rubber)
{
    std::vector<Triangle> Tread;
    for (unsigned I=0;I<Rubber.NumIndices;I+=3) Tread.emplace_back(Rubber,I,Point{});
    double Best=1.e6;
    for (const auto& S:Body) for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const Triangle T(S,I,Hub);
        if (T.U0>28.49 || T.U1< -28.49 || T.V0>8.93 || T.V1< -8.93 || T.Z0>43.) continue;
        for (const auto& F:Tread) Best=std::min(Best,T.Gap(F));
    }
    return Best;
}

// Если каталог не задан, вычисляем только размер, не создавая файлов.
std::size_t Write(const fs::path& Output,const std::string& Name,const std::vector<FSection>& Parts)
{
    std::size_t Count=12;
    for (const auto& S:Parts) Count+=12+S.NumVertices*sizeof(FVertex)+4*S.NumIndices;
    if (Output.empty()) return Count;
    std::ofstream File(Output/(Name+".p35"),std::ios::binary);
    assert(File);
    const auto U32=[&](std::uint32_t X){File.write(reinterpret_cast<const char*>(&X),4);};
    File.write("P35M",4);
    U32(1);
    U32(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        U32(S.Material);U32(S.NumVertices);U32(S.NumIndices);
        File.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        File.write(reinterpret_cast<const char*>(S.Indices),4*S.NumIndices);
    }
    File.close();
    assert(File && fs::file_size(Output/(Name+".p35"))==Count);
    return Count;
}

void Inspect(const fs::path& Root,int Id,const std::vector<FSection>& Reference,const fs::path& Output)
{
    const std::string Name=PosadkaFleet::Cabin(Id).Id;
    Input Raw(Root/"meshes"/(Name+".p35")),Panel(Root/"panels"/(Name+"_0.p35"));
    const auto OriginalMetal=Raw.Parts.at(1);
    std::vector<std::uint8_t> Steering;
    assert(SplitSteering(Id,Raw.Parts,Reference,Steering));
    const auto Original=Raw.Parts;
    std::vector<FSection> Body;
    std::vector<FRefinedSection> Storage;
    assert(!SpotBody::Build(0,Raw.Parts,OriginalMetal,Body,Storage) && !SpotBody::Build(4,Raw.Parts,OriginalMetal,Body,Storage));
    assert(SpotBody::Build(Id,Raw.Parts,OriginalMetal,Body,Storage));
    assert(Body.size()==Storage.size() && Body.size()>=2 && Body[1].Material==1);
    const auto Start=PosadkaFleet::Cabin(Id).SteeringFirst;
    const auto& Metal=Storage[1];
    const auto Base=Metal.Vertices.size()-PosadkaFleet::SteeringVertices;
    for (int J=0;J<PosadkaFleet::SteeringVertices;++J)
    {
        const auto Source=OriginalMetal.Vertex(Start+J);
        assert(!std::memcmp(&Source,&Metal.Vertices.at(Base+J),sizeof(Source)));
        assert(Metal.Indices.at(Metal.Indices.size()-PosadkaFleet::SteeringVertices+J)==Base+J);
    }
    assert(Raw.Parts.size()==Original.size());
    for (unsigned J=0;J<Raw.Parts.size();++J)
    {
        const auto& A=Original[J];const auto& B=Raw.Parts[J];
        assert(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
               A.Vertices==B.Vertices && A.Indices==B.Indices);
    }
    unsigned Triangles=0;
    double Ground=1.e6;
    for (unsigned J=0;J<Body.size();++J)
    {
        const auto& P=Body[J];const auto S=Storage[J].View(P.Material);
        assert(S.Vertices==P.Vertices && S.Indices==P.Indices && S.NumVertices==P.NumVertices &&
               S.NumIndices==P.NumIndices && P.NumIndices>0 && P.NumIndices%3==0);
        Triangles+=P.NumIndices/3;
        for (auto I:Storage[J].Indices) assert(I<P.NumVertices);
        for (const auto& V:Storage[J].Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            assert(std::isfinite(X+Y+Z));
            Ground=std::min(Ground,double(Z));
        }
    }
    assert(Ground>6.);
    FRefinedSection Rest,First;
    std::array<FRefinedSection,4> Whole,Split;
    assert(FactoryBrake::Split(Id,Raw.Parts,Rest,Whole));
    assert(FactoryBrake::Split(Id,Panel.Parts,First,Split));
    assert(Rest.Vertices.size()+4*1944==Original[1].NumVertices);
    const auto BodyBytes=Write(Output,"spot_"+Name,Body);
    constexpr const char* Corner[]={"fl","fr","rl","rr"};
    for (int K=0;K<4;++K)
    {
        // Проверяем идентичность обоих доноров до создания двух LOD.
        assert(Whole[K].Indices==Split[K].Indices && Whole[K].Vertices.size()==Split[K].Vertices.size());
        assert(!std::memcmp(Whole[K].Vertices.data(),Split[K].Vertices.data(),Split[K].Vertices.size()*sizeof(FVertex)));
        FRefinedSection Close,Far;
        assert(BrakeCasting::Machine(Split[K],K%2 ? 1:-1,Close,Far));
        const auto Brake=PosadkaFactory::Brake(Name,K);
        const auto BrakeBytes=Write(Output,Brake,{Close.View(1)});
        const auto Key=Name+"_wheel_"+Corner[K];
        Input Wheel(Root/"meshes"/(Key+".p35"));
        FRefinedSection Trim,Parts[2];
        assert(WheelTrim::Bake(Key,Wheel.Parts,Trim));
        assert(TyreFlex::StockWheelSections(Wheel.Parts.at(0),Id==1,Parts));
        double Low=1.e6;
        for (const auto& V:Parts[1].Vertices) Low=std::min(Low,double(V.Position[2]));
        assert(std::abs(Low+28.48)<.01);
        const auto H=PosadkaDamage::StockHub(Id,K);
        const double Gap=Clearance(Body,{H.X,H.Y,H.Z},Parts[1].View(1));
        std::printf("spot_%s,%u,%s,%s,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%zu,%zu,%zu,%zu\n",Name.c_str(),Triangles,
            Key.c_str(),Brake.c_str(),H.X,H.Y,H.Z,Low,Ground,Gap,Close.Indices.size()/3,Far.Indices.size()/3,BodyBytes,BrakeBytes);
        std::fflush(stdout);
        assert(Gap>5.5 && Gap<14.);
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==2 || argc==3 || (argc==4 && std::string(argv[3])=="--torp"));
    const fs::path Root=argv[1],Output=argc>=3 ? argv[2]:"";
    if (!Output.empty()) fs::create_directories(Output);
    const Input Reference(Root/"meshes"/"saray_steering.p35");
    std::puts("body,triangles,wheel,brake,hub_x,hub_y,hub_z,rubber_z,body_z,first_contact_cm,lod0,lod1,body_bytes,brake_bytes");
    for (int Id=argc==4 ? 3:1;Id<=3;++Id) Inspect(Root,Id,Reference.Parts,Output);
}
