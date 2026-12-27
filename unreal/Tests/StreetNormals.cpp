// ./StreetNormals [unreal/Content/PosadkaData/meshes]
#include "../Source/PosadkaBake/Private/P35StreetLamps.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>

namespace
{
using namespace PosadkaBake;
using namespace PosadkaBake::StreetNormals;
namespace fs=std::filesystem;

struct Stats
{
    unsigned Files=0,Changed=0,Vertices=0,Faces=0,Edges=0,Added=0;
    double Worst=0.;
    unsigned Lamps=0,Extra=0;
};

void CheckLights(const std::string& Name,const std::vector<FSection>& Parts,Stats& Total)
{
    const StreetLamps::Layout Layout(Name,Parts);
    if (Layout.Lamps.empty()) return;
    assert(Name.starts_with("detail_"));
    Total.Lamps+=unsigned(Layout.Lamps.size());
    for (const auto& Lamp:Layout.Lamps)
    {
        assert(Lamp.Axis.Z==0. && std::abs(Lamp.Axis.Length()-1.)<1.e-7);
        std::vector<FVertex> Buffer;
        std::vector<uint32_t> Indices;
        const Vec Up{0.,0.,1.};
        const StreetLamps::Fixture Fixture{Buffer,Indices,Lamp.Center,Lamp.Axis,Up.Cross(Lamp.Axis),Up};
        Fixture.Build(true);
        constexpr unsigned Steps=StreetLamps::Fixture::RimSteps;
        const auto First=Buffer.size()-Steps-1;
        Fixture.Build(false);
        for (unsigned I=0;I<Steps;++I)
        {
            const auto A=Read(Buffer[First+I].Position),B=Read(Buffer[First+(I+1)%Steps].Position);
            const auto C=Read(Buffer[First+Steps+1+I].Position);
            assert((C-A).Length()==0. && (A-B).Length()>0.);
        }
        for (unsigned I=0;I<Indices.size();I+=3)
        {
            const auto& A=Buffer.at(Indices[I]);
            const auto& B=Buffer.at(Indices[I+1]);
            const auto& C=Buffer.at(Indices[I+2]);
            const auto O=Read(A.Position);
            const auto N=(Read(C.Position)-O).Cross(Read(B.Position)-O);
            assert(N.Length()>1.e-5);
            for (auto V:{&A,&B,&C})
            {
                const auto Unit=Read(V->Normal);
                assert(std::abs(Unit.Length()-1.)<1.e-6 && Unit.Dot(N)>0.);
            }
        }
    }
    for (const auto& S:Parts)
    {
        if (S.Material!=66 && S.Material!=72) continue;
        std::vector<FVertex> Vertices;
        std::vector<uint32_t> Indices;
        const auto Ready=Layout.Prepare(Name,S,Vertices,Indices);
        assert(Ready.Material==S.Material && Ready.NumVertices==Vertices.size());
        assert(Ready.NumIndices==Indices.size() && Ready.NumIndices%3==0);
        assert(*std::max_element(Indices.begin(),Indices.end())<Vertices.size());
        Total.Extra+=(Ready.NumIndices-S.NumIndices)/3;
    }
}

void CheckArcs(const std::string& Name,const std::vector<FSection>& Parts,Stats& Total)
{
    std::map<Edge,int> NewEdges;
    unsigned Added=0;
    for (const auto& S:Parts)
    {
        std::vector<FVertex> Buffer;
        std::vector<uint32_t> Indices;
        const auto R=Smooth(Name,S,Buffer,Indices);
        assert(R.Material==S.Material && R.NumVertices>=S.NumVertices);
        assert(R.NumIndices==S.NumIndices+3*(R.NumVertices-S.NumVertices));
        if (R.Indices==S.Indices) continue;
        assert(S.Material==66 || S.Material==72);
        Added+=R.NumVertices-S.NumVertices;
        for (uint32_t I=0;I<R.NumIndices;I+=3)
        {
            const auto A=R.IndexAt(I),B=R.IndexAt(I+1),C=R.IndexAt(I+2);
            assert(std::max({A,B,C})<R.NumVertices);
            if (std::max({A,B,C})<S.NumVertices) continue;
            const auto P=Read(R.Vertex(A).Position);
            const auto N=(Read(R.Vertex(C).Position)-P).Cross(Read(R.Vertex(B).Position)-P);
            const uint32_t Id[]={A,B,C};
            for (int J=0;J<3;++J)
            {
                const auto U=Id[J],V=Id[(J+1)%3];
                const auto Vert=R.Vertex(U);
                assert(std::isfinite(Vert.UV[0]+Vert.UV[1]));
                assert(N.Dot(Read(Vert.Normal))>1.e-6);
                if (std::max(U,V)>=S.NumVertices) ++NewEdges[Key(Vert,R.Vertex(V))];
            }
        }
    }
    // Открытый край есть только у чаши. На светильнике проверяем шов
    // рассеивателя с металлом между материалами MI72 и MI66.
    unsigned Open=0;
    for (const auto& Entry:NewEdges)
    {
        assert(Entry.second==1 || Entry.second==2);
        if (Entry.second==1) ++Open;
    }
    const bool City=Name.starts_with("city_");
    assert(Open==(City ? 2*Added : 0) && Added%(City ? 9 : 48)==0);
    Total.Added+=Added;
}

void CheckSection(const std::string& Name,const FSection& S,Stats& Total)
{
    std::vector<FVertex> Buffer;
    const auto R=Smooth(Name,S,Buffer);
    assert(R.Material==S.Material && R.NumVertices==S.NumVertices);
    assert(R.Indices==S.Indices && R.NumIndices==S.NumIndices);
    if (R.Vertices==S.Vertices) return;
    assert(Name.starts_with("city_") ? S.Material==66 :
           Name.starts_with("detail_") && (S.Material==66 || S.Material==71 || S.Material==72));
    std::vector<FVertex> Copy;
    assert(Smooth("garage",S,Copy).Vertices==S.Vertices);
    assert(Smooth(Name,R,Copy).Vertices==R.Vertices);
    std::vector<bool> Changed(S.NumVertices);
    for (uint32_t I=0;I<S.NumVertices;++I)
    {
        const auto A=S.Vertex(I);
        auto B=R.Vertex(I);
        if (std::memcmp(&A,&B,sizeof(A))==0) continue;
        Changed[I]=true;
        ++Total.Vertices;
        assert(std::abs(Read(B.Normal).Length()-1.)<1.e-6);
        assert(Read(A.Normal).Dot(Read(B.Normal))>.82);
        std::memcpy(B.Normal,A.Normal,sizeof(B.Normal));
        assert(std::memcmp(&A,&B,sizeof(A))==0);
    }
    // Пары исходных рёбер ищем в мировых координатах независимо от UV.
    // В каждом шве сглаженного участка должны совпасть обе нормали.
    std::map<std::pair<XYZ,XYZ>,std::pair<uint32_t,uint32_t>> Edges;
    for (uint32_t I=0;I<S.NumIndices;I+=3)
    {
        const uint32_t T[]={S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2)};
        if (!(Changed[T[0]] || Changed[T[1]] || Changed[T[2]])) continue;
        ++Total.Faces;
        const auto A=Read(R.Vertex(T[0]).Position),B=Read(R.Vertex(T[1]).Position),
                   C=Read(R.Vertex(T[2]).Position);
        const auto Face=(C-A).Cross(B-A).Unit();
        for (int J=0;J<3;++J)
        {
            auto U=T[J],V=T[(J+1)%3];
            assert(Face.Dot(Read(R.Vertex(U).Normal))>.5);
            const auto X=R.Vertex(U),Y=R.Vertex(V);
            XYZ P{X.Position[0],X.Position[1],X.Position[2]};
            XYZ Q{Y.Position[0],Y.Position[1],Y.Position[2]};
            if (P>Q) { std::swap(P,Q); std::swap(U,V); }
            const auto [It,Added]=Edges.emplace(std::make_pair(P,Q),std::make_pair(U,V));
            if (Added) continue;
            const auto [L,H]=It->second;
            if (L==U && H==V) continue;
            // Тёмный обод и верх корпуса разделены конструктивным швом.
            if (std::memcmp(S.Vertex(L).Color,S.Vertex(U).Color,4)) continue;
            const auto Angle=std::acos(std::clamp(Read(S.Vertex(U).Normal).Unit().Dot(
                Read(S.Vertex(L).Normal).Unit()),-1.,1.))*180./std::numbers::pi;
            Total.Worst=std::max(Angle,Total.Worst);
            if (Angle>2.) ++Total.Edges;
            assert((Read(R.Vertex(L).Normal)-Read(R.Vertex(U).Normal)).Length()<1.e-6);
            assert((Read(R.Vertex(H).Normal)-Read(R.Vertex(V).Normal)).Length()<1.e-6);
        }
    }
}

// Даже в целевом материале сохраняем грани стен, незамкнутые пояса и
// кромки, использующие общие индексы с плоской крышкой.
void Controls()
{
    std::vector<FVertex> V;
    std::vector<uint32_t> Indices;
    for (uint32_t I=0;I<12;++I)
    {
        const double A=I*std::numbers::pi/6.,B=(I+1)%12*std::numbers::pi/6.;
        for (int J=0;J<4;++J)
        {
            const double T=J==0 || J==3 ? A : B;
            V.push_back({{float(28.6*std::cos(T)),float(28.6*std::sin(T)),J<2 ? 0.f : 7.1f},
                         {float(std::cos((I+.5)*std::numbers::pi/6.)),float(std::sin((I+.5)*std::numbers::pi/6.)),0.f},
                         {},{}});
        }
        for (auto K:{0,2,1,0,3,2}) Indices.push_back(4*I+K);
    }
    auto Changed=[&]()
    {
        const FSection S{71,uint32_t(V.size()),uint32_t(Indices.size()),
            reinterpret_cast<const uint8_t*>(V.data()),reinterpret_cast<const uint8_t*>(Indices.data())};
        std::vector<FVertex> Out;
        return Smooth("detail_0",S,Out).Vertices!=S.Vertices;
    };
    assert(Changed());
    Indices.insert(Indices.end(),{2,6,10});
    assert(!Changed());
    Indices.resize(66);
    assert(!Changed());
    Indices.resize(6);
    assert(!Changed());
}
}

int main(int Argc,char** Argv)
{
    Controls();
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/meshes";
    std::map<std::string,Stats> Report;
    for (const auto& File:fs::directory_iterator(Root))
    {
        const auto Name=File.path().stem().string();
        const auto Kind=Name.substr(0,Name.find('_'));
        if (File.path().extension()!=".p35" || (Kind!="city" && Kind!="nature" && Kind!="detail")) continue;
        std::ifstream In(File.path(),std::ios::binary);
        std::vector<uint8_t> Data(File.file_size());
        assert(In.read(reinterpret_cast<char*>(Data.data()),Data.size()));
        std::vector<FSection> Parts;
        assert(!Parse(Data,Parts));
        auto& Stat=Report[Kind];
        ++Stat.Files;
        const auto Before=Stat.Vertices;
        for (const auto& Part:Parts) CheckSection(Name,Part,Stat);
        CheckArcs(Name,Parts,Stat);
        CheckLights(Name,Parts,Stat);
        if (Stat.Vertices!=Before) ++Stat.Changed;
    }
    assert(Report["nature"].Files && !Report["nature"].Changed);
    assert(Report["city"].Edges>3000 && Report["detail"].Edges>45000);
    assert(Report["city"].Added==409*9 && Report["detail"].Added==883*48);
    assert(Report["detail"].Lamps==883);
    std::cout<<"Lamp replacements: "<<Report["detail"].Lamps<<", added "<<Report["detail"].Extra<<" triangles\n";
    for (const auto& [Name,S]:Report)
        std::cout<<Name<<" "<<S.Changed<<"/"<<S.Files<<" files, "<<S.Vertices<<" vertices, "
                 <<S.Faces<<" triangles, "<<S.Edges<<" sharp seams, max "<<S.Worst<<" deg -> 0, "
                 <<S.Added<<" fallback triangles\n";
}
