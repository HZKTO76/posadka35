#include "../Source/PosadkaBake/Private/P35SamaraKits.h"
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>

using namespace PosadkaBake;
namespace fs=std::filesystem;
using Position=std::array<float,3>;

// Тест по умолчанию строит штатные секции сам. Дополнительный аргумент
// позволяет проверить те же точки сопряжения на запечённом комплекте.
static void Read(const fs::path& Root,int Id,FRefinedSection& Paint,FRefinedSection& Trim)
{
    const auto File=Root/("parts"+std::to_string(Id))/(Id==13 ? "partner_2.p35" : "klin_2.p35");
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    for (const auto& P:Parts)
    {
        if (P.Material==18) continue;
        auto& G=P.Material==1 ? Trim : Paint;
        for (unsigned J=0;J<P.NumVertices;++J) G.Vertices.push_back(P.Vertex(J));
        for (unsigned J=0;J<P.NumIndices;++J) G.Indices.push_back(P.IndexAt(J));
    }
}

static void Check(const fs::path& Root,int Id,int Style)
{
    using SamaraBumpers::Shell;
    FRefinedSection Paint,Trim;
    if (Root.empty()) Shell{true,Id==13}.Build(Paint,Trim);
    else Read(Root,Id,Paint,Trim);
    // Путь запекания UE выносит линзы в отдельную секцию MI_3.
    // При добавлении секции представления уже готовых буферов должны остаться валидными.
    std::vector<FRefinedSection> Storage{Paint,Trim};
    std::vector<FSection> Parts{Storage[0].View(Id==13 ? 21 : 19),Storage[1].View(1)};
    assert(SamaraKits::Apply(Id,2,Style,Parts,Storage));
    assert(Parts.size()==Storage.size() && Parts.size()==(Style==1 ? 3u : 2u));
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& View=Parts[I];
        assert(View.NumVertices==Storage[I].Vertices.size() && View.NumIndices==Storage[I].Indices.size());
        for (unsigned J=0;J<View.NumIndices;++J) assert(View.IndexAt(J)==Storage[I].Indices[J]);
        for (unsigned J=0;J<View.NumVertices;++J)
        {
            const auto Copy=View.Vertex(J);
            assert(!std::memcmp(&Copy,&Storage[I].Vertices[J],sizeof(FVertex)));
        }
    }
    if (Style==1)
    {
        assert(Parts[2].Material==3 && Parts[2].NumIndices==2*34*12*6);
        int Sides[2]={};
        constexpr auto Mount=PosadkaSamara::FogCenter;
        double Front=0.;
        for (const auto& V:Storage[2].Vertices)
        {
            ++Sides[V.Position[1]>0.f];
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(std::hypot(std::abs(Y)-Mount.Y,Z-Mount.Z)<3.8);
            Front=std::max(Front,X);
        }
        assert(Mount.X-Front>0. && Mount.X-Front<.6);
        assert(Sides[0]>0 && Sides[0]==Sides[1]);
    }
    const auto Old=Trim;
    assert(SamaraFrontKit::Apply(Id,Style,Paint,Trim));
    assert(Trim.Indices.size()>Old.Indices.size() && Trim.Vertices.size()>Old.Vertices.size());
    assert(std::equal(Old.Indices.begin(),Old.Indices.end(),Trim.Indices.begin()));
    assert(!std::memcmp(Old.Vertices.data(),Trim.Vertices.data(),Old.Vertices.size()*sizeof(FVertex)));
    double Low=100.,High=0.;
    unsigned Bad=0,Coloured=0;
    std::map<std::pair<Position,Position>,unsigned> Edges;
    for (const auto* G:{&Paint,&Trim})
    {
        const bool Body=G==&Paint;
        assert(G->Indices.size()%3==0);
        for (std::size_t I=Body ? 0 : Old.Indices.size();I<G->Indices.size();I+=3)
        {
            const auto V=[&](int J)->const FVertex&{return G->Vertices.at(G->Indices[I+J]);};
            const auto A=Vintage::Point(V(0));
            const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
            assert(Face.Dot(Face)>1.e-13);
            for (int J=0;J<3;++J)
            {
                const auto& B=V(J);
                const auto [X,Y,Z]=Vintage::Point(B);
                const auto& N=B.Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                if (Face.Dot({N[0],N[1],N[2]})<=0.) ++Bad;
                assert(std::abs(Y)<83.5 && X<210.1 && Z>=15.5 && Z<61.);
                assert(std::hypot(X-129.,Z-28.08)>35.);
                if (Body && B.Color[3])
                {
                    ++Coloured;
                    assert(B.Color[3]==255 && Z<=46.3);
                }
                if (!Body) assert(Z<43.);
                Low=std::min(Low,Z);
                High=std::max(High,X);
                const auto Pos=[&](int K)
                {
                    const auto& P=V(K).Position;
                    return Position{P[0],P[1],P[2]};
                };
                ++Edges[std::minmax(Pos(J),Pos((J+1)%3))];
            }
        }
    }
    assert(!Bad);
    assert(Coloured>9000);
    assert(Style==1 ? Low>21. && High<207. : Low<18. && High>209.);
    // Все три отверстия должны стыковаться со своими воздуховодами
    // без разрывов, наложенных лиц и расхождения на границе материалов.
    for (const auto& Entry:Edges) assert(Entry.second<=2);
    const SamaraFrontKit::Apron Kit{{true,Id==13},Style==2,Paint,Trim};
    const auto At=[&](int I,int J)
    {
        const auto A=Kit.Skin(I,J,false);
        return Position{A.Position[0],A.Position[1],A.Position[2]};
    };
    using Shape=SamaraFrontKit::Apron;
    for (int S:{-1,0,1})
    {
        const int L=S<0 ? -Shape::Outer : S>0 ? Shape::Right : -Shape::Left;
        const int R=S<0 ? -Shape::Right : S>0 ? Shape::Outer : Shape::Left;
        for (int I=L;I<R;++I)
            for (int J:{Shape::Top,Shape::Bottom})
                assert(Edges.at(std::minmax(At(I,J),At(I+1,J)))==2);
        for (int I:{L,R})
            for (int J=Shape::Top;J<Shape::Bottom;++J)
                assert(Edges.at(std::minmax(At(I,J),At(I,J+1)))==2);
    }
    for (int I=-Shell::End;I<Shell::End;++I)
        assert(Edges.at(std::minmax(At(I,Shape::Split),At(I+1,Shape::Split)))==2);
    const auto Triangles=(Paint.Indices.size()+Trim.Indices.size())/3;
    std::size_t Total=0;
    for (const auto& V:Parts) Total+=V.NumIndices;
    assert(Triangles<18000 && Triangles*3==Total);
    std::cout<<Id<<" / "<<Style<<" : "<<Triangles<<" triangles, min Z "<<Low<<'\n';
}

int main(int argc,char** argv)
{
    for (unsigned State=0;State<8;++State)
        assert(PosadkaSamara::FogEnabled(State&1,State&2,State&4)==(State==7));
    const fs::path Root=argc>1 ? argv[1] : "";
    for (int Id:{2,12,13}) for (int Style:{1,2}) Check(Root,Id,Style);
}
