// c++ -std=c++20 -O2 unreal/Tests/NivaRim.cpp -o /tmp/rim && /tmp/rim
// Необязательный аргумент — каталог для выгрузки восьми файлов P35M.
#include "../Source/PosadkaBake/Private/P35NivaRim.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;

struct Mesh
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;
    explicit Mesh(const fs::path& Path)
    {
        std::ifstream In(Path,std::ios::binary);
        assert(In);
        Bytes.assign(std::istreambuf_iterator<char>(In),{});
        assert(!Parse(Bytes,Parts));
    }
};

void CheckNormals(const FRefinedSection& Data)
{
    const auto Point=[](const float* V){return Coachwork::V3{V[0],V[1],V[2]};};
    for (unsigned J=0;J<Data.Indices.size();J+=3)
    {
        const auto& A=Data.Vertices.at(Data.Indices[J]);
        const auto& B=Data.Vertices.at(Data.Indices[J+1]);
        const auto& C=Data.Vertices.at(Data.Indices[J+2]);
        const auto N=(Point(B.Position)-Point(A.Position)).Cross(Point(C.Position)-Point(A.Position));
        for (const auto* V:{&A,&B,&C})
        {
            const auto D=Point(V->Normal);
            assert(std::abs(D.Dot(D)-1)<1.e-5 && D.Dot(N)<0.);
        }
    }
}

// Луч от оси +Y к тормозному диску. Сталь у перемычек и свободный
// просвет на всей глубине каждого отверстия, в том числе с обратной стороны.
bool Covered(const FRefinedSection& Data,double X,double Z)
{
    for (unsigned J=0;J<Data.Indices.size();J+=3)
    {
        const auto At=[&](unsigned K){return Data.Vertices.at(Data.Indices[J+K]).Position;};
        const auto Edge=[&](unsigned K)
        {
            const auto A=At(K),B=At((K+1)%3);
            return (B[0]-A[0])*(Z-A[2])-(B[2]-A[2])*(X-A[0]);
        };
        const auto A=Edge(0),B=Edge(1),C=Edge(2);
        if ((A>=0 && B>=0 && C>=0) || (A<=0 && B<=0 && C<=0)) return true;
    }
    return false;
}

// Проверяем обе стороны листа, 12 пробивок и отверстие под ступицу.
void CheckPlate(const FRefinedSection& Plate,const FRefinedSection& Hub)
{
    double Bore=100.;
    for (const auto& V:Plate.Vertices) Bore=std::min(Bore,FactoryRim::Radius(V));
    assert(std::abs(Bore*PosadkaLineup::WheelScale(PosadkaNiva::Model)-4.9)<.001);
    // Втулка не должна пересекать даже хорду отверстия между вершинами.
    // Верхняя отбортовка выходит наружу только над фаской, до шайб остаётся зазор.
    double Sleeve=0.,Lip=0.,Seat=100.;
    for (const auto& V:Hub.Vertices)
    {
        const double R=FactoryRim::Radius(V),Y=std::abs(V.Position[1]);
        if (R>Bore+.12) Seat=std::min(Seat,R);
        else if (Y<=3.72) Sleeve=std::max(Sleeve,R);
        else
        {
            if (Y<3.89) assert(R<(Bore+.23*(Y-3.72)/.17)*std::cos(WheelTrim::Builder::Circle/(2*NivaRim::Segments)));
            Lip=std::max(Lip,R);
        }
    }
    const double Clearance=Bore*std::cos(WheelTrim::Builder::Circle/(2*NivaRim::Segments))-Sleeve;
    assert(Clearance>.005 && Clearance<.03 && Lip>Bore+.04 && Seat-Lip>.1 && Seat<Bore+.25);
    using Key=std::array<int,3>;
    std::set<Key> Points;
    std::map<std::pair<Key,Key>,unsigned> Edges;
    const auto Point=[&](unsigned I)
    {
        const auto* V=Plate.Vertices.at(Plate.Indices[I]).Position;
        return Key{int(std::lround(V[0]*10000)),int(std::lround(V[1]*10000)),int(std::lround(V[2]*10000))};
    };
    for (unsigned J=0;J<Plate.Indices.size();J+=3)
    for (unsigned K=0;K<3;++K)
    {
        const auto A=Point(J+K),D=Point(J+(K+1)%3);
        assert(A!=D);
        Points.insert(A);
        ++Edges[std::minmax(A,D)];
    }
    for (const auto& Edge:Edges) assert(Edge.second==2);
    assert(int(Points.size()+Plate.Indices.size()/3)-int(Edges.size())==2-2*13);
}

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    fs::create_directories(File.parent_path());
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](std::uint32_t V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    assert(Out);
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root="unreal/Content/PosadkaData";
    Mesh Body(Root/"panels/klassik_0.p35");
    FRefinedSection Rest;
    std::array<FRefinedSection,4> Brakes;
    assert(FactoryBrake::Split(1,Body.Parts,Rest,Brakes));
    std::vector<FSection> Rim;
    std::vector<FRefinedSection> Data;
    assert(!NivaRim::Build(-1,2,Data,Rim) && !NivaRim::Build(4,2,Data,Rim));
    assert(!NivaRim::Build(0,-1,Data,Rim) && !NivaRim::Build(0,4,Data,Rim));
    for (int Corner=0;Corner<4;++Corner)
    {
        const int Side=Corner%2 ? 1 : -1;
        double BrakeR=0.,BrakeY=-100.;
        for (const auto& V:Brakes[Corner].Vertices)
        {
            BrakeR=std::max(BrakeR,FactoryRim::Radius(V));
            BrakeY=std::max(BrakeY,double(Side*V.Position[1]));
        }
        constexpr const char* Ends[]={"fl","fr","rl","rr"};
        const auto Name="klassik_wheel_"+std::string(Ends[Corner]);
        Mesh Wheel(Root/"meshes"/(Name+".p35"));
        FRefinedSection Prepared;
        assert(WheelTrim::Prepare(Name,Wheel.Parts,Prepared));
        for (int Size=0;Size<4;++Size)
        {
            assert(NivaRim::Build(Corner,Size,Data,Rim));
            assert(Data.size()==3 && Rim.size()==3);
            // После изгиба наружной закраины поверхность под бортом
            // должна остаться на исходном радиусе вплоть до Y=5,4 см.
            for (std::size_t J=0;J<Data[1].Indices.size();J+=3)
            {
                double Far=-10.,Near=10.;
                for (int K=0;K<3;++K)
                {
                    const double Y=Side*Data[1].Vertices.at(Data[1].Indices.at(J+K)).Position[1];
                    Far=std::max(Far,Y);
                    Near=std::min(Near,Y);
                }
                assert(Far<5.401 || Near>4.);
            }
            assert(Rim[0].Material==14 && Rim[1].Material==15 && Rim[2].Material==1);
            for (unsigned K=0;K<3;++K)
            {
                CheckNormals(Data[K]);
                assert(Rim[K].Vertices==Data[K].View(Rim[K].Material).Vertices);
                for (const auto& V:Data[K].Vertices)
                {
                    // Внутренняя бочка полностью за радиусом суппорта.
                    // Остальные части лежат снаружи его передней плоскости.
                    if (K==1)
                        assert(FactoryRim::Radius(V)*std::cos(WheelTrim::Builder::Circle/(2.*NivaRim::Segments))>BrakeR+.2);
                    else assert(V.Position[1]*Side>BrakeY+.1);
                }
            }
            CheckPlate(Data[0],Data[2]);
            assert(!Covered(Data[2],Side*9.,0.));
            std::vector<FRefinedSection> Reference;
            std::vector<FSection> Steel,Tyre;
            assert(FactoryRim::Split(Wheel.Parts.front(),Size,true,Reference,Steel,Tyre));
            for (double Y:{7.525,-7.68})
            {
                const auto RadiusAt=[&](const FRefinedSection& Mesh)
                {
                    double R=0;
                    for (const auto& V:Mesh.Vertices)
                        if (std::abs(Side*V.Position[1]-Y)<.001) R=std::max(R,FactoryRim::Radius(V));
                    assert(R>19.);
                    return R;
                };
                // Геометрия борта стыкуется с шиной на том же радиусе,
                // что и штатный обод, с меньшим отклонением между хордами.
                assert(std::abs(RadiusAt(Data[1])-RadiusAt(Reference[1]))<.001);
            }
            for (int I=0;I<12;++I)
            {
                const auto Hit=[&](double Offset)
                {
                    const double Angle=(I+Offset)*WheelTrim::Builder::Circle/12;
                    // Маркер середины отверстия изменяется с диаметром обода.
                    FVertex P{{13.85f,0,0},{0,1,0},{0,0},{0,0,0,0}};
                    constexpr double D[]={3.,4.8,0.,2.4};
                    FactoryRim::Resize(P,18.9,D[Size]);
                    const double X=Side*P.Position[0]*std::cos(Angle),Z=P.Position[0]*std::sin(Angle);
                    assert(!Covered(Data[1],X,Z) && !Covered(Data[2],X,Z));
                    return Covered(Data[0],X,Z);
                };
                assert(!Hit(.5) && !Hit(.36) && !Hit(.64) && Hit(.04));
            }
            for (int I=0;I<5;++I)
            {
                const double Angle=WheelTrim::Builder::Circle*(I+.25)/5;
                constexpr double Scale=PosadkaLineup::WheelScale(PosadkaNiva::Model);
                const double X=Side*std::cos(Angle),Z=std::sin(Angle);
                assert(Covered(Data[2],X*6.985/Scale,Z*6.985/Scale));
                bool Center=false;
                for (const auto& V:Data[2].Vertices)
                    if (std::abs(V.Position[1]*Side-5.25)<.001 &&
                        std::abs(V.Position[0]*Scale-X*6.985)<.001 &&
                        std::abs(V.Position[2]*Scale-Z*6.985)<.001) Center=true;
                assert(Center);
            }
            if (Argc>1 && Corner<2)
            {
                const auto Path=fs::path(Argv[1])/("stock_niva_rim"+std::to_string(Size)+(Side<0 ? "_l.p35" : "_r.p35"));
                Write(Path,Rim);
                Mesh Export(Path);
                assert(Export.Parts.size()==3);
            }
        }
    }
    std::cout<<"Niva steel: 16 wheels, 12 through vents, 5 lugs, 139.7 PCD, 98 DIA, hub and brake clearance OK\n";
}
