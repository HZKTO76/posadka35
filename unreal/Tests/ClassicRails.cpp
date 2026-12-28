// Из unreal: g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/ClassicRails.cpp -o ClassicRails
// ./ClassicRails Saved/Rails/fleet [Saved/Rails/kit1 Saved/Rails/kit2 ...]
// Каждый корень содержит выгрузки Coachwork для 1, 10, 11, 21.
#include "ReleaseMesh.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;
using PosadkaBake::FSection;
constexpr unsigned PlateMaterial=18;

// В P35M ось X идёт вперёд, Y направо, Z вверх. Табличку читают снаружи.
// Сзади исходная поверхность слегка выгнута по форме крышки багажника.
bool Plate(const FSection& S,bool Front)
{
    const double Side=Front ? 1. : -1.;
    const auto Vertex=[&](unsigned I)
    {
        const auto V=S.Vertex(I);
        return Point{V.Position[0],V.Position[1],V.Position[2]};
    };
    Box B{Vertex(0),Vertex(0)};
    for (unsigned I=1;I<S.NumVertices;++I) B.Add(Vertex(I));
    const double Height=B.Hi.Z-B.Lo.Z;
    if (std::abs(B.Lo.Y+26.)>.01 || std::abs(B.Hi.Y-26.)>.01) return false;
    if (Front ? std::abs(Height-11.2)>.01 || B.Hi.X-B.Lo.X>.01 : Height<11. || Height>12.1) return false;
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto P=Vertex(I);
        const auto V=S.Vertex(I);
        const Point N{V.Normal[0],V.Normal[1],V.Normal[2]};
        if (P.X*Side<=0. || std::abs(N.Dot(N)-1.)>.002 || Side*N.X<(Front ? .9999 : .99)) return false;
        const double Tol=Front ? .0001 : .003;
        if (std::abs(V.UV[0]-(.5-Side*P.Y/52.))>Tol || std::abs(V.UV[1]-(B.Hi.Z-P.Z)/Height)>Tol) return false;
    }
    // Проверяем и порядок обхода UE, и площадь. Двойная табличка может
    // попасть в одну секцию и иметь те же габариты, что один слой.
    double Area=0.;
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=Vertex(S.IndexAt(I)),C=Vertex(S.IndexAt(I+1)),D=Vertex(S.IndexAt(I+2));
        const double FaceArea=-.5*Side*(C-A).Cross(D-A).X;
        if (FaceArea<=0.) return false;
        Area+=FaceArea;
    }
    return std::abs(Area/(52.*Height)-1.)<(Front ? .0001 : .003);
}

bool Check(const fs::path& Root,int Id)
{
    const auto Prefix=std::string(Bodies::File(PosadkaLineup::Cars[Id].Source))+"_";
    const auto File=[&](unsigned K){return Root/std::to_string(Id)/(Prefix+std::to_string(K)+".p35");};
    std::array<unsigned,15> Plates{};
    bool FrontOK=false,RearOK=false;
    PanelMesh Shell,FrameMesh;
    std::array<PanelMesh,4> Zones;
    std::vector<Point> Vertices;
    for (unsigned K=0;K<Plates.size();++K)
    {
        const auto Bytes=Read(File(K));
        std::vector<FSection> Sections;
        if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(File(K).string()+": "+Error);
        for (const auto& S:Sections)
        {
            if (K==2)
            {
                const unsigned Start=unsigned(Vertices.size());
                for (unsigned J=0;J<S.NumVertices;++J)
                {
                    const auto V=S.Vertex(J);
                    Vertices.push_back({V.Position[0],V.Position[1],V.Position[2]});
                }
                // Каждую грань относим к одной зоне по ближайшей к оси части.
                // Разбивка только для диагностики. Допуск на пересечения везде нулевой.
                for (unsigned J=0;J<S.NumIndices;J+=3)
                {
                    const unsigned A=Start+S.IndexAt(J),B=Start+S.IndexAt(J+1),C=Start+S.IndexAt(J+2);
                    const auto [Lo,Hi]=std::minmax({Vertices[A].Y,Vertices[B].Y,Vertices[C].Y});
                    const unsigned Zone=S.Material==PlateMaterial ? 0 : Lo<30. && Hi>-30. ? 1 : Lo<50. && Hi>-50. ? 2 : 3;
                    Zones[Zone].Faces.push_back({A,B,C});
                }
            }
            if (S.Material!=PlateMaterial) continue;
            ++Plates[K];
            if (K==2) FrontOK=Plate(S,true);
            if (K==14) RearOK=Plate(S,false);
        }
    }
    unsigned Other=0;
    for (unsigned K=0;K<Plates.size();++K) if (K!=0 && K!=2 && K!=14) Other+=Plates[K];
    bool OK=!Zones[1].Faces.empty() && FrontOK && RearOK && Plates[2]==1 && Plates[14]==1 && !Plates[0] && !Other;
    Shell.Load(File(0));
    FrameMesh.Load(File(4));
    Shell.Update(nullptr,{});
    FrameMesh.Update(nullptr,{});
    std::cout<<std::quoted(Root.generic_string(),'"','"')<<','<<Id<<','<<Plates[0]<<','<<Plates[2]<<','<<Plates[14]
             <<','<<Other<<','<<FrontOK<<','<<RearOK;
    for (auto& Mesh:Zones)
    {
        unsigned BodyPairs=0,FramePairs=0;
        if (!Mesh.Faces.empty())
        {
            Mesh.Rest.swap(Vertices);
            Mesh.Now.resize(Mesh.Rest.size());
            Mesh.Split(0,unsigned(Mesh.Faces.size()));
            Mesh.Bounds.resize(Mesh.Faces.size());
            Mesh.Update(nullptr,{});
            BodyPairs=Mesh.Count(Shell);
            FramePairs=Mesh.Count(FrameMesh);
            Mesh.Rest.swap(Vertices);
        }
        OK=OK && !BodyPairs && !FramePairs;
        std::cout<<','<<BodyPairs<<','<<FramePairs;
    }
    std::cout<<','<<OK<<'\n';
    return OK;
}
}

int main(int argc,char** argv)
{
    if (argc<2) { std::cerr<<"ClassicRails <fleet> [other fleets...]\n"; return 2; }
    std::cout<<"fleet,id,plates0,plates2,plates14,other_plates,front_ok,rear_ok,"
               "plate0,plate4,centre0,centre4,mount0,mount4,side0,side4,pass\n";
    bool OK=true;
    for (int I=1;I<argc;++I) for (int Id:{1,10,11,21})
    {
        try { if (!Check(argv[I],Id)) OK=false; }
        catch (const std::exception& E) { std::cerr<<argv[I]<<'/'<<Id<<": "<<E.what()<<'\n'; OK=false; }
    }
    return OK ? 0 : 1;
}
