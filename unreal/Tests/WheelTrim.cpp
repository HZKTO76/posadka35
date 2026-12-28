// c++ -std=c++20 -O2 unreal/Tests/WheelTrim.cpp -o /tmp/trim
// /tmp/trim unreal/Content/PosadkaData [папка для готовых колёс [--stock-only]]
// --stock-only выводит только раздельные штатные шины и диски для garage_review.py.
#include "../Source/PosadkaBake/Private/P35WheelTrim.h"
#include "../Source/PosadkaBake/Private/P35MatizWheel.h"
#include "../Source/PosadkaBake/Private/P35FactoryRim.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <span>
#include <string_view>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
// Заменять разрешается только пять литых ветвей, не ступицу, бочку и полки.
bool OldSpoke(const FSection& S,unsigned I)
{
    for (unsigned J=I;J<I+3;++J)
    {
        const auto V=S.Vertex(J);
        const double R=FactoryRim::Radius(V);
        if ((V.Color[0]!=96 && V.Color[0]!=128) || R<6.149 || R>19.066) return false;
    }
    return true;
}

void CheckWindows(const FSection& Face,int Side)
{
    // Нижние рёбра всех пяти окон должны образовать замкнутые контуры.
    // В частности, дугу радиусом 19 см больше не пересекает длинная хорда.
    unsigned Outer=0,Inner=0;
    using Corner=std::array<float,3>;
    std::map<Corner,unsigned> Degree;
    for (unsigned I=0;I<Face.NumIndices;I+=3)
    {
        FVertex Wall[2];
        unsigned Count=0;
        for (unsigned J=0;J<3;++J)
        {
            const auto V=Face.Vertex(Face.IndexAt(I+J));
            if ((V.Color[0]==96 || V.Color[0]==171) && std::abs(V.Normal[1])<.001)
            {
                const auto R=FactoryRim::Radius(V);
                if (R>6.1 && R<19.1 && V.Position[1]*Side<CastSpokes::Height(R,1.)-1.9)
                {
                    assert(Count<2);
                    Wall[Count++]=V;
                }
            }
        }
        if (Count<2) continue;
        const auto* A=Wall[0].Position;
        const auto* B=Wall[1].Position;
        ++Degree[{A[0],A[1],A[2]}];
        ++Degree[{B[0],B[1],B[2]}];
        const double R=std::hypot(A[0]+B[0],A[2]+B[2])*.5;
        assert(std::hypot(A[0]-B[0],A[2]-B[2])<2.25);
        const auto* U=Wall[0].Normal;
        const auto* V=Wall[1].Normal;
        assert(U[0]*V[0]+U[2]*V[2]>.86);
        if (R>18.9) ++Outer;
        if (R<6.3) ++Inner;
    }
    assert(Degree.size()==260);
    for (const auto& Item:Degree) assert(Item.second==2);
    assert(Outer>=40 && Inner>=40);
}

void Validate(const FSection& S,const FSection& Next,int Side)
{
    assert(Next.Material==S.Material && Next.NumVertices>S.NumVertices && Next.NumIndices>S.NumIndices);
    assert(Next.NumIndices-S.NumIndices<=3*6400);
    assert(!std::memcmp(Next.Indices,S.Indices,4*S.NumIndices));
    unsigned CastVertices=0;
    for (unsigned I=0; I<S.NumVertices; ++I)
    {
        if (OldSpoke(S,I-I%3)) { ++CastVertices; continue; }
        const auto A=S.Vertex(I),B=Next.Vertex(I);
        assert(!std::memcmp(A.Position,B.Position,sizeof(A.Position)));
        assert(!std::memcmp(A.Normal,B.Normal,sizeof(A.Normal)));
    }
    assert(CastVertices==(S.NumVertices==16872 ? 3600u : 0u));
    if (CastVertices) CheckWindows(Next,Side);
    bool Cap=false,Valve=false,Rubber=false,Cover=false;
    for (unsigned I=S.NumVertices; I<Next.NumVertices; ++I)
    {
        const auto P=Next.Vertex(I);
        const auto [X,Y,Z]=P.Position;
        const auto [A,B,C]=P.Normal;
        const auto R=std::hypot(X,Z);
        if (P.Color[0]==96 || P.Color[0]==128)
            assert(CastVertices && R>=6.149 && R<19.066 && Y*Side>-1.46 && Y*Side<4.8);
        else assert(R<28.49 && Y*Side>0 && Y*Side<9.3);
        assert(std::abs(A*A+B*B+C*C-1)<1e-5 && P.Color[3]==255);
        for (double UV:P.UV) assert(UV>=-13. && UV<=-12.);
        Cap|=R<3 && P.Color[0]>80;
        Cover|=R>6. && R<9. && Y*Side>6. && std::abs(P.UV[1]+12.98f)<.001;
        Valve|=R>16 && R<21.4 && Y*Side>8.35;
        Rubber|=R>22.7 && Y*Side>8.45;
    }
    assert(Cap && Valve && Rubber && Cover==!CastVertices);
    for (unsigned I=S.NumIndices; I<Next.NumIndices; I+=3)
    {
        const auto A=Next.Vertex(Next.IndexAt(I)),B=Next.Vertex(Next.IndexAt(I+1)),C=Next.Vertex(Next.IndexAt(I+2));
        double Dot=0;
        for (int K=0; K<3; ++K)
        {
            const int U=(K+1)%3,V=(K+2)%3;
            const auto Cross=(B.Position[U]-A.Position[U])*(C.Position[V]-A.Position[V])-
                             (B.Position[V]-A.Position[V])*(C.Position[U]-A.Position[U]);
            Dot+=Cross*(A.Normal[K]+B.Normal[K]+C.Normal[K]);
        }
        assert(Dot < -1.e-8);
    }
}

// Вся рабочая поверхность должна быть непрерывной от плеча до плеча.
// На середине правого и левого ряда считаем реальные углубления в резине.
void CheckRoad(const FSection& S)
{
    const bool Wide=S.Material==13;
    const unsigned Pitch=Wide ? 64 : 48;
    double Outer=0.,Width=0.;
    std::array<unsigned,4> Cuts{};
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto P=S.Vertex(I);
        const double R=FactoryRim::Radius(P);
        const double Y=P.Position[1]*(Wide ? 7./8. : 1.);
        Outer=std::max(Outer,R);
        Width=std::max(Width,std::abs(Y));
        if (R<26.14) continue;
        assert(std::abs(std::hypot(P.Normal[0],P.Normal[1],P.Normal[2])-1.)<1.e-5);
        if (Wide) assert(P.UV[0]>=0 && P.UV[0]<=1 && P.UV[1]>=0 && P.UV[1]<=1);
        else assert(P.UV[0]<=-12.5 && P.UV[0]>=-13. && P.UV[1]==-12.f);
    }
    assert(std::abs(Outer-28.48)<.001 && std::abs(Width-8.925)<.001);
    assert(S.NumIndices/3<24000);
    // Контур одного поперечного ряда. На один шаг ровно один уход
    // под уровень 28 см и один выход на пятно контакта.
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto At=[&](unsigned J){return S.Vertex(S.IndexAt(I+J%3));};
        const auto N=RoadTyre::Normal(At(0),At(1),At(2));
        for (unsigned J=0;J<3;++J)
        {
            const auto A=At(J),B=At(J+1);
            const auto R=FactoryRim::Radius(A);
            if (R<26.14) continue;
            assert(N.Dot({A.Normal[0],A.Normal[1],A.Normal[2]})>0.);
            if (R>=28. || FactoryRim::Radius(B)<28. || A.Position[1]!=B.Position[1]) continue;
            const double Y=A.Position[1]*(Wide ? 7./8. : 1.);
            if (std::abs(std::abs(Y)-3.82)<.001) ++Cuts[Y>0];
            if (std::abs(std::abs(Y)-7.20)<.001) ++Cuts[2+(Y>0)];
        }
    }
    for (auto N:Cuts) assert(N==Pitch*2);
}

void Save(const fs::path& Path,std::span<const FSection> Sections)
{
    std::ofstream File(Path,std::ios::binary);
    const std::uint32_t Info[]={1,std::uint32_t(Sections.size())};
    File.write("P35M",4);
    File.write(reinterpret_cast<const char*>(Info),sizeof(Info));
    for (const auto& S:Sections)
    {
        const std::uint32_t Header[]={S.Material,S.NumVertices,S.NumIndices};
        File.write(reinterpret_cast<const char*>(Header),sizeof(Header));
        File.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        File.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    File.close();
    assert(File);
}

void CheckTwelve(const std::vector<FSection>& Source,const FSection& Tyre,int Corner,const fs::path& Output)
{
    std::vector<FRefinedSection> Storage;
    std::vector<FSection> Rim;
    assert(MatizRim::BuildTwelve(Corner,Storage,Rim));
    assert(Rim.size()==3 && Rim[0].Material==14 && Rim[1].Material==15 && Rim[2].Material==1);
    assert(Tyre.Material==1);
    double Seat=100,Lip=0,Tread=0,Width=0;
    for (unsigned I=0; I<Tyre.NumVertices; ++I)
    {
        const auto V=Tyre.Vertex(I);
        Seat=std::min(Seat,FactoryRim::Radius(V));
        Tread=std::max(Tread,FactoryRim::Radius(V));
        Width=std::max(Width,std::abs(double(V.Position[1])));
    }
    for (unsigned I=0; I<Rim[1].NumVertices; ++I)
        Lip=std::max(Lip,FactoryRim::Radius(Rim[1].Vertex(I)));
    assert(std::abs(Seat-20.17)<.001 && std::abs(Lip-Seat-.20)<.001);
    assert(std::abs(Tread-28.48)<.001 && std::abs(Width*20.*PosadkaLineup::WheelWidthScale(PosadkaLineup::Twelve)-175.)<.002);
    // Заводское клеймо остаётся на внешней стороне выбранного борта.
    std::vector<FVertex> Detail;
    assert(Sidewall::Detail(Corner ? 1 : -1,Source,Detail,"175/65 R14") && !Detail.empty());
    assert(Detail.size()<Tyre.NumVertices);
    for (unsigned I=0;I<Detail.size();++I)
    {
        MatizRim::Bead14(Detail[I]);
        const auto V=Tyre.Vertex(Tyre.NumVertices-unsigned(Detail.size())+I);
        assert(!std::memcmp(V.Position,Detail[I].Position,sizeof(V.Position)));
    }
    for (const auto& S:{Rim[0],Rim[1],Rim[2],Tyre})
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
        for (const auto* N:{A.Normal,B.Normal,C.Normal})
        {
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-5);
            double Dot=0;
            for (int K=0;K<3;++K)
            {
                const int U=(K+1)%3,V=(K+2)%3;
                Dot+=((B.Position[U]-A.Position[U])*(C.Position[V]-A.Position[V])-
                      (B.Position[V]-A.Position[V])*(C.Position[U]-A.Position[U]))*N[K];
            }
            assert(Dot<0.);
        }
    }
    if (!Output.empty()) Save(Output/(PosadkaFactory::TwelveRim(Corner)+".p35"),Rim);
}

void CheckFit(const FSection& Assembled,bool Steel,int Corner,const fs::path& Output)
{
    constexpr double Radius[]={21.9,23.7,18.9,21.3};
    for (int Size=0;Size<4;++Size)
    {
        std::vector<FRefinedSection> Storage;
        std::vector<FSection> Rim,Tyre;
        assert(FactoryRim::Split(Assembled,Size,Steel,Storage,Rim,Tyre));
        assert(Rim.size()==3 && Rim[0].Material==14 && Rim[1].Material==15 && Rim[2].Material==1);
        assert(Tyre.size()==std::size_t(Size==PosadkaFactory::Diameter(Steel)));
        double Outer=0,Inner=100;
        for (int I=0;I<2;++I)
            for (unsigned J=0;J<Rim[I].NumVertices;++J)
                Outer=std::max(Outer,FactoryRim::Radius(Rim[I].Vertex(J)));
        assert(std::abs(Outer-Radius[Size]-.2)<.001);
        if (!Tyre.empty())
        {
            if (!Steel) CheckWindows(Rim[0],Corner ? 1 : -1);
            assert(Tyre[0].Material==1);
            for (unsigned J=0;J<Tyre[0].NumVertices;++J)
                Inner=std::min(Inner,FactoryRim::Radius(Tyre[0].Vertex(J)));
            assert(std::abs(Inner-Radius[Size])<.001);
            // Как в PosadkaBakeCommandlet, на обеих осях одни и те же меши.
            if (!Output.empty())
            {
                Save(Output/(PosadkaFactory::Part(Steel,Corner,Size)+".p35"),Rim);
                Save(Output/(PosadkaFactory::Part(Steel,Corner)+".p35"),Tyre);
            }
        }
        for (const auto& S:Storage) for (std::size_t I=0;I<S.Indices.size();I+=3)
        {
            const auto& A=S.Vertices.at(S.Indices[I]);
            const auto& B=S.Vertices.at(S.Indices[I+1]);
            const auto& C=S.Vertices.at(S.Indices[I+2]);
            for (const auto* N:{A.Normal,B.Normal,C.Normal})
            {
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-5);
                double Dot=0;
                for (int J=0;J<3;++J)
                {
                    const int U=(J+1)%3,V=(J+2)%3;
                    Dot+=((B.Position[U]-A.Position[U])*(C.Position[V]-A.Position[V])-
                          (B.Position[V]-A.Position[V])*(C.Position[U]-A.Position[U]))*N[J];
                }
                assert(Dot<0);
            }
        }
    }
}
}
int main(int argc,char** argv)
{
    const bool StockOnly=argc==4 && std::string_view(argv[3])=="--stock-only";
    if (argc!=2 && argc!=3 && !StockOnly) return 2;
    const auto Root=fs::path(argv[1])/"meshes";
    const fs::path Output=argc>=3 ? argv[2] : "";
    if (!Output.empty()) fs::create_directories(Output);
    unsigned Max=0,Count=0;
    for (const std::string Name:{"mod_tyre_0_l","mod_tyre_0_r"})
    {
        std::ifstream File(Root/(Name+".p35"),std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        std::vector<FSection> Parts;
        FRefinedSection Out;
        assert(!Parse(Bytes,Parts) && WheelTrim::Bake(Name,Parts,Out));
        CheckRoad(Parts.front());
    }
    for (std::string Car:{"klassik","klin","torp","partner","granit","dps","saray"})
    for (std::string Corner:{"fl","fr","rl","rr"})
    {
        const std::string Name=Car+"_wheel_"+Corner;
        std::ifstream File(Root/(Name+".p35"),std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        std::vector<FSection> Parts;
        assert(!Parse(Bytes,Parts));
        if (Car=="klassik" && Corner.front()=='f')
        {
            int Baked=0;
            assert(MatizRim::Bake(Name,Parts,[&](const std::string& Key,const auto& Mesh)
            {
                assert(Key==PosadkaFactory::Compact(Corner.back()=='r',Baked-1));
                assert(Mesh.size()==(Baked ? 3u : 1u));
                if (!Output.empty() && (!StockOnly || !Baked || Baked-1==PosadkaFactory::Diameter(true)))
                    Save(Output/(Key+".p35"),Mesh);
                ++Baked;
                return true;
            }));
            assert(Baked==5);
            int Stamps=0;
            assert(MatizRim::BakeTyres(Name,Parts,[&](const std::string& Key,const auto& Mesh)
            {
                const int Ids[]={PosadkaLineup::Tico,PosadkaLineup::Lanos,PosadkaLineup::SamaraBase,PosadkaLineup::Twelve};
                assert(Stamps<4 && Mesh.size()==1 && Mesh[0].NumVertices);
                if (Ids[Stamps]==PosadkaLineup::Twelve) CheckTwelve(Parts,Mesh.front(),Corner.back()=='r',Output);
                assert(Key==PosadkaFactory::PressedTyre(Ids[Stamps++],Corner.back()=='r'));
                if (!Output.empty()) Save(Output/(Key+".p35"),Mesh);
                return true;
            }));
            assert(Stamps==4);
        }
        const auto S=Parts.front();
        FRefinedSection Out;
        assert(WheelTrim::Prepare("mod_rims_0",Parts,Out) && Out.Vertices.empty());
        assert(WheelTrim::Prepare(Name,Parts,Out));
        if (Car=="saray")
        {
            assert(Out.Vertices.empty());
            assert(WheelTrim::Bake(Name,Parts,Out) && !Out.Vertices.empty());
            CheckRoad(Parts.front());
            Max=std::max(Max,(Parts.front().NumIndices-S.NumIndices)/3);
            ++Count;
            if (!StockOnly && !Output.empty()) Save(Output/(Name+".p35"),Parts);
            continue;
        }
        assert(Parts.size()==1);
        Validate(S,Parts.front(),Corner.back()=='r' ? 1 : -1);
        const bool Template=(Car=="klassik" || Car=="granit") && Corner.front()=='f';
        CheckFit(Parts.front(),Car=="klassik",Corner.back()=='r',{});
        Parts.front()=S;
        FRefinedSection Baked;
        assert(WheelTrim::Bake(Name,Parts,Baked) && !Baked.Vertices.empty());
        CheckRoad(Parts.front());
        CheckFit(Parts.front(),Car=="klassik",Corner.back()=='r',Template ? Output : fs::path{});
        FRefinedSection Repeated;
        assert(WheelTrim::Prepare(Name,Parts,Repeated) && Repeated.Vertices.empty());
        Max=std::max(Max,(Parts.front().NumIndices-S.NumIndices)/3);
        ++Count;
        if (!StockOnly && !Output.empty()) Save(Output/(Name+".p35"),Parts);
    }
    std::cout<<"WheelTrim OK: "<<Count<<" wheels, max +"<<Max<<" triangles per wheel, factory radius preserved\n";
}
