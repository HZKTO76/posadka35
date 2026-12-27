// Проверка сеток до создания UStaticMesh. ./Refine [папка meshes] [--dump klassik]
#include "../Source/PosadkaBake/Private/P35Refine.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

using namespace PosadkaBake;
using Bytes=std::vector<std::uint8_t>;
using Mesh=std::vector<FSection>;
using Output=std::vector<FRefinedSection>;

static Bytes Load(const std::string& Path,Mesh& Sections)
{
    std::ifstream Input(Path,std::ios::binary|std::ios::ate);
    assert(Input);
    Bytes Buffer(static_cast<std::size_t>(Input.tellg()));
    Input.seekg(0);
    assert(Input.read(reinterpret_cast<char*>(Buffer.data()),Buffer.size()));
    assert(!Parse(Buffer,Sections));
    return Buffer;
}

static double Area(const FSection& S,double& MaxEdge,bool Flat=false)
{
    double Sum=0;
    for (std::uint32_t I=0; I<S.NumIndices; I+=3)
    {
        FVertex V[3];
        for (int K=0; K<3; ++K)
        {
            const auto Id=S.IndexAt(I+K);
            assert(Id<S.NumVertices);
            V[K]=S.Vertex(Id);
        }
        double E[3][3]{};
        for (int K=0; K<3; ++K)
        {
            for (int Axis=0; Axis<3; ++Axis)
                E[K][Axis]=double(V[(K+1)%3].Position[Axis])-V[K].Position[Axis];
            MaxEdge=std::max(MaxEdge,std::hypot(E[K][0],E[K][1],E[K][2]));
        }
        const auto* A=E[0];
        const auto* B=E[1];
        const double X=A[1]*B[2]-A[2]*B[1],Y=A[2]*B[0]-A[0]*B[2],Z=A[0]*B[1]-A[1]*B[0];
        if (Flat) assert(Z>0);
        Sum+=.5*std::hypot(X,Y,Z);
    }
    return Sum;
}

static void Seams()
{
    // Общая диагональ двух секций. Обходы рёбер противоположны, UV и цвет не совпадают.
    auto Point=[](float X,float Y,bool Right=false)->FVertex
    {
        const auto Paint=std::uint8_t(Right ? 255 : 0);
        return {{X,Y,0},{0,0,1},{X/52+(Right ? 1.f : 0.f),Y/52},{7,12,Paint,Paint}};
    };
    FRefinedSection A{{Point(0,0),Point(52,0),Point(52,52)},{0,1,2}};
    FRefinedSection B{{Point(0,0,true),Point(52,52,true),Point(0,52,true)},{0,1,2}};
    Mesh M{A.View(1),B.View(3)};
    Output Storage;
    assert(RefineBody(M,Storage));
    std::map<float,int> Diagonal;
    for (int Side=0;Side<2;++Side)
    {
        const auto& S=M[Side];
        double Longest=0.;
        assert(Area(S,Longest,true)==52*26 && Longest==13.);
        assert(S.Material==std::uint32_t(Side ? 3 : 1));
        for (std::uint32_t I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            assert(V.UV[0]==V.Position[0]/52+Side && V.UV[1]==V.Position[1]/52);
            assert(V.Color[3]==(Side?255:0) && V.Normal[2]==1.f);
            if (V.Position[0]==V.Position[1]) Diagonal[V.Position[0]]|=1<<Side;
        }
    }
    assert(Diagonal.size()==9);
    for (const auto& Pair:Diagonal) assert(Pair.second==3);

    // В одной секции с общими индексами новая вершина шва единственная.
    A.Vertices.push_back(Point(0,52));
    A.Indices.insert(A.Indices.end(),{0,2,3});
    M={A.View(1)};
    assert(RefineBody(M,Storage));
    int Shared=0;
    for (const auto& V:Storage[0].Vertices) Shared+=V.Position[0]==V.Position[1];
    assert(Shared==9);
    const auto* Before=Storage[0].Vertices.data();
    // Отбрасываем пустые секции и слишком большие данные без подмены прежней сетки.
    B.Vertices[2]=Point(26,26);
    M={A.View(1),B.View(3)};
    assert(!RefineBody(M,Storage) && Storage[0].Vertices.data()==Before);
    assert(M[0].Vertices==A.View(1).Vertices);
    B.Vertices[2]=Point(1.e25f,0);
    M={B.View(3)};
    assert(!RefineBody(M,Storage) && Storage[0].Vertices.data()==Before);
    const FVertex Black{{},{1,0,0},{},{0,0,0,0}};
    const FVertex Gray{{},{-1,0,0},{},{17,17,17,255}};
    const auto Mid=Refinement::Middle(Black,Gray);
    assert(Mid.Normal[0]==1 && Mid.Color[0]==9 && Mid.Color[3]==255);
    assert(!Refinement::Middle(Black,Mid).Color[3]);
}

static void Dump(const Mesh& Sections,std::uint32_t SteeringFirst)
{
#if defined(_WIN32)
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    const auto Write=[](const void* Data,std::size_t Size)
    {
        std::cout.write(static_cast<const char*>(Data),std::streamsize(Size));
    };
    Write(&SteeringFirst,sizeof(SteeringFirst));
    for (const auto& S:Sections)
    {
        const std::uint32_t Header[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Header,sizeof(Header));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(std::uint32_t));
    }
    assert(std::cout);
}

int main(int ArgC,char** ArgV)
{
    Seams();
    const std::string Root=ArgC>1 ? ArgV[1] : "unreal/Content/PosadkaData/meshes";
    const bool Binary=ArgC==4 && std::string(ArgV[2])=="--dump";
    Mesh Reference;
    const auto Steering=Load(Root+"/saray_steering.p35",Reference);
    std::uint32_t Count=0;
    for (int Index=1;Index<=6;++Index)
    {
        const auto& Layout=PosadkaFleet::Cabin(Index);
        if (Binary && std::string(ArgV[3])!=Layout.Id) continue;
        Mesh Base;
        const auto Data=Load(Root+"/"+Layout.Id+".p35",Base);
        Bytes Trimmed;
        assert(SplitSteering(Index,Base,Reference,Trimmed));
        auto Dense=Base;
        Output Storage;
        assert(RefineBody(Dense,Storage));
        assert(Dense.size()==Base.size());
        double Longest=0,Coarse=0;
        std::uint32_t Triangles=0,Original=0;
        for (std::size_t I=0;I<Base.size();++I)
        {
            const auto& S=Dense[I];
            const auto& B=Base[I];
            assert(S.Material==B.Material && S.NumVertices>=B.NumVertices);
            assert(!std::memcmp(S.Vertices,B.Vertices,B.NumVertices*sizeof(FVertex)));
            const double A0=Area(B,Coarse), A1=Area(S,Longest);
            assert(std::abs(A1-A0)<1.e-5*A0);
            for (std::uint32_t K=B.NumVertices;K<S.NumVertices;++K)
            {
                const auto P=S.Vertex(K);
                assert(std::abs(std::hypot(P.Normal[0],P.Normal[1],P.Normal[2])-1.)<1.e-5);
                assert(std::isfinite(P.UV[0]) && std::isfinite(P.UV[1]));
                assert(!P.Color[3] || P.Color[3]==255);
            }
            Triangles+=S.NumIndices/3;
            Original+=B.NumIndices/3;
        }
        assert(Coarse>300. && Longest<=13. && Triangles>Original && Triangles<100000);
        if (Binary) Dump(Dense,Layout.SteeringFirst);
        else std::cout<<Layout.Id<<": "<<Original<<" -> "<<Triangles<<" triangles, "
                      <<Coarse<<" -> "<<Longest<<" cm\n";
        ++Count;
    }
    assert(Count==(Binary ? 1u : 6u));
}
