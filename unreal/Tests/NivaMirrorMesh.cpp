// Штатная и экспедиционная 21214. Экспорт четырёх P35M в сантиметрах кузова.
// NivaMirrorMesh Content/PosadkaData [Saved/Mirrors [--trail]]
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace fs=std::filesystem;
using namespace PosadkaBake;
using Mesh=std::vector<FSection>;
using Buffer=std::vector<FRefinedSection>;
using Key=std::array<unsigned char,3*sizeof(FVertex)>;
using Faces=std::map<Key,int>;

static void Write(const fs::path& Path,const Mesh& Parts)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::badbit|std::ios::failbit);
    const auto Put=[&](const void* P,std::size_t L){Out.write(static_cast<const char*>(P),std::streamsize(L));};
    const std::uint32_t Header[]={1,std::uint32_t(Parts.size())};
    Put("P35M",4);
    Put(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const std::uint32_t Data[]={S.Material,S.NumVertices,S.NumIndices};
        Put(Data,sizeof(Data));
        Put(S.Vertices,S.NumVertices*sizeof(FVertex));
        Put(S.Indices,S.NumIndices*4);
    }
}

// Сравниваем каждую исходную грань MI_1 вместе с нормалями, цветом и UV.
static void Count(Faces& Rows,const FSection& S,int Sign)
{
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        Key K;
        for (unsigned J=0;J<3;++J)
            std::memcpy(K.data()+J*sizeof(FVertex),S.Vertices+S.IndexAt(I+J)*sizeof(FVertex),sizeof(FVertex));
        Rows[K]+=Sign;
    }
}

static void Closed(const FRefinedSection& Head,int S)
{
    using V=Niva::Vec;
    using P=std::array<int,3>;
    std::map<std::pair<P,P>,int> Edges;
    double Far=0.;
    for (std::size_t I=0;I<Head.Indices.size();I+=3)
    {
        V T[3],Normal{};
        P Node[3];
        for (int J=0;J<3;++J)
        {
            const auto& A=Head.Vertices.at(Head.Indices.at(I+J));
            T[J]=Niva::Point(A);
            const auto [X,Y,Z]=T[J];
            assert(X>39. && X<57. && S*Y>74. && Z>108. && Z<124.);
            Far=std::max(Far,S*Y);
            const V N{A.Normal[0],A.Normal[1],A.Normal[2]};
            assert(std::abs(N.Dot(N)-1.)<1.e-4 && A.UV[0]<=-12.f && A.UV[1]<=-12.f);
            Normal=Normal+N;
            Node[J]={int(std::round(X*1000)),int(std::round(Y*1000)),int(std::round(Z*1000))};
        }
        assert((T[1]-T[0]).Cross(T[2]-T[0]).Dot(Normal)<-1.e-8);
        for (int J=0;J<3;++J) ++Edges[{Node[J],Node[(J+1)%3]}];
    }
    assert(std::abs(Far-98.16)<.001);
    for (const auto& [E,N]:Edges) assert(N==1 && Edges.at({E.second,E.first})==1);
}

int main(int argc,char** argv)
{
    if (argc>4 || (argc==4 && std::string_view(argv[3])!="--trail")) return 1;
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    const fs::path Out=argc>2 ? argv[2] : "";
    if (!Out.empty())
    {
        fs::create_directories(Out);
        if (fs::equivalent(Out,Root/"panels")) return 1;
    }
    for (int I:{0,1})
    {
        const int K=10+I;
        const auto Name="klassik_"+std::to_string(K)+".p35";
        std::ifstream In(Root/"panels"/Name,std::ios::binary);
        std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
        Mesh Input;
        assert(!Parse(Bytes,Input));
        // Дверь не наследует ни одной секции донора 2106. Её строит Niva::Assemble.
        FRefinedSection Stock;
        for (int Style:{0,1})
        {
            Mesh Old=Input,Door=Input;
            Buffer A(Input.size()),B(Input.size());
            FRefinedSection Head;
            for (int Other:{9,18}) assert(!Lineup::Build(Other,K,Door,B,Style,&Head));
            assert(!Lineup::Build(17,K+2,Door,B,Style,&Head));
            assert(Lineup::Build(17,K,Old,A,Style));
            assert(Lineup::Build(17,K,Door,B,Style,&Head));
            assert(!Head.Indices.empty() && Door.size()==Old.size());
            Closed(Head,I ? 1 : -1);
            if (!Style) Stock=Head;
            else
            {
                assert(Stock.Indices==Head.Indices && Stock.Vertices.size()==Head.Vertices.size());
                assert(!std::memcmp(Stock.Vertices.data(),Head.Vertices.data(),Head.Vertices.size()*sizeof(FVertex)));
            }
            Faces Delta;
            unsigned Before=0,After=0,OldV=0,NewV=0;
            for (std::size_t J=0;J<Door.size();++J)
            {
                const auto& P=Door[J];
                const auto& Q=Old[J];
                assert(P.Material==Q.Material && P.NumIndices && P.NumVertices);
                Before+=Q.NumIndices/3;
                After+=P.NumIndices/3;
                OldV+=Q.NumVertices;
                NewV+=P.NumVertices;
                for (unsigned V=0;V<P.NumVertices;++V) assert(std::abs(P.Vertex(V).Position[1])<84.f);
                if (P.Material==1) {Count(Delta,Q,-1); Count(Delta,P,1);}
                else
                {
                    assert(P.NumIndices==Q.NumIndices && P.NumVertices==Q.NumVertices);
                    assert(!std::memcmp(P.Indices,Q.Indices,P.NumIndices*4));
                    assert(!std::memcmp(P.Vertices,Q.Vertices,P.NumVertices*sizeof(FVertex)));
                }
            }
            assert(!Delta.empty());
            Count(Delta,Head.View(1),1);
            unsigned Added=0;
            for (const auto& [KeyBytes,N]:Delta)
            {
                assert(N>=0 && N<=1);
                if (!N) continue;
                FVertex T;
                std::memcpy(&T,KeyBytes.data(),sizeof(T));
                const auto [X,Y,Z]=Niva::Point(T);
                assert(X>=42. && X<=57. && std::abs(Y)<87. && Z>=110. && Z<119.);
                ++Added;
            }
            assert(Added>0 && After+Head.Indices.size()/3==Before+Added);
            std::cout<<(Style ? "trail " : "stock ")<<K<<" vertices "<<OldV<<" -> "<<NewV<<" + "<<Head.Vertices.size()
                     <<", triangles "<<Before<<" -> "<<After<<" + "<<Head.Indices.size()/3<<", extra "<<Added<<'\n';
            if (!Out.empty() && Style==int(argc==4))
            {
                Write(Out/Name,Door);
                Write(Out/(PosadkaNiva::Mirror(I)+".p35"),{Head.View(1)});
            }
        }
    }
}
