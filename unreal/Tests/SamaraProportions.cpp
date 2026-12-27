// Контроль кузовов по рис. 1-1, 1-2, 1-3 руководства 2108/2109/21099.
// Меряем готовые панели, включая выступающие части бамперов. Единицы — см UE.
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Coachwork::V3;
namespace fs=std::filesystem;

struct Span
{
    double Low=1000.,High=-1000.;
    void Add(double D) { Low=std::min(Low,D); High=std::max(High,D); }
};

struct Lamp
{
    double Y=0.,Z=0.,Weight=0.;
    void Add(V3 P,double W=1.) { Y+=W*std::abs(P.Y); Z+=W*P.Z; Weight+=W; }
    void Triangle(V3 A,V3 B,V3 C)
    {
        // Разная плотность сетки в секциях заднего фонаря не должна
        // смещать центр излучения. Вес центроида равен площади грани.
        const auto N=(B-A).Cross(C-A);
        Add({(A.X+B.X+C.X)/3.,(A.Y+B.Y+C.Y)/3.,(A.Z+B.Z+C.Z)/3.},.5*std::sqrt(N.Dot(N)));
    }
    bool Aligned(PosadkaFleet::Point Mount) const
    {
        return Weight>0. && std::abs(Y/Weight-Mount.Y)<=.2 && std::abs(Z/Weight-Mount.Z)<=.2;
    }
};

struct Opening
{
    // Линии от ступицы к наружной кромке через каждые 5 градусов.
    // Ноль направлен к носу, середина — к крыше, конец — к корме.
    struct Ray { double X,Z,Radius; };
    std::array<Ray,37> Rays{};
    Opening()
    {
        for (std::size_t I=0;I<Rays.size();++I)
        {
            const double A=std::numbers::pi*I/(Rays.size()-1);
            Rays[I]={std::cos(A),std::sin(A),1000.};
        }
    }
    void Edge(V3 A,V3 B)
    {
        const auto D=B-A;
        for (auto& R:Rays)
        {
            const double Div=D.Z*R.X-D.X*R.Z;
            if (std::abs(Div)<1.e-9) continue;
            const double T=(A.X*R.Z-A.Z*R.X)/Div;
            if (T<0. || T>1. || std::abs(A.Y+T*D.Y)<73.) continue;
            const double Length=(A.X+T*D.X)*R.X+(A.Z+T*D.Z)*R.Z;
            if (Length>0.) R.Radius=std::min(R.Radius,Length);
        }
    }
    void Check(bool FrontAxle) const
    {
        const double Crown=Rays[Rays.size()/2].Radius;
        assert(std::abs(Crown-(FrontAxle ? 35.9 : 33.4))<=.35);
        for (const auto& R:Rays)
        {
            assert(R.Radius>=33. && R.Radius<=38.);
            if (FrontAxle && R.Z>.85) assert(R.Radius>=34.8);
        }
    }
};

struct Crease
{
    std::vector<double> Stations;
    double MaxError=0.;
    void Add(const FVertex& V,V3 P)
    {
        const auto [X,Y,Z]=P;
        // У нижней грани фаски своя строка UV. Нормаль направлена
        // наружу и вверх, у внутренней отбортовки направление иное.
        if (std::abs(X)>145. || std::abs(Y)<68. || Z<55. || Z>90.) return;
        // В конце переднего крыла фаска плавно переходит в боковину.
        const double MinZ=X>136. ? .04 : .32;
        if (std::abs(V.UV[1]-5./14.)>1.e-5 || V.Normal[2]<=MinZ ||
            (Y<0. ? -V.Normal[1] : V.Normal[1])<=.1) return;
        for (const auto C:V.Color) if (C!=255) return;
        Stations.push_back(X);
        MaxError=std::max(MaxError,std::abs(Z-(73.74-.007*X)));
    }
    void Check()
    {
        // Шаг вершин на задней двери достигает 13.3 см. Проверяем
        // покрытие по всей длине, чтобы пропуск панели не скрыл ошибку.
        std::sort(Stations.begin(),Stations.end());
        assert(!Stations.empty() && Stations.front()<=-142. && Stations.back()>=142.);
        for (std::size_t I=1;I<Stations.size();++I) assert(Stations[I]-Stations[I-1]<=15.);
        assert(MaxError<=.2);
    }
};

// Вписанные сечения 165/70 R13 с запасом 3 мм у беговой дорожки и боковины.
// Обрезаем ребро по ширине шины и ищем ближайшую точку на всём отрезке,
// чтобы не пропустить пересечение между двумя вершинами обивки или пола.
bool CutsTyre(V3 A,V3 B)
{
    const auto D=B-A;
    const double L2=D.X*D.X+D.Z*D.Z;
    const double Nearest=L2>0. ? -(A.X*D.X+A.Z*D.Z)/L2 : 0.;
    const auto R2=[&](double T)
    {
        const double X=A.X+T*D.X,Z=A.Z+T*D.Z;
        return X*X+Z*Z;
    };
    constexpr double Tread=13.*2.54/2.+16.5*.70-.3;
    struct Section { double HalfWidth,Radius; };
    constexpr Section Profile[]={{6.2,Tread},{7.15,26.9},{16.5/2.-.3,25.7}};
    for (const auto& S:Profile)
    {
        double Lo=0.,Hi=1.;
        if (std::abs(D.Y)>1.e-9)
        {
            const double T=-A.Y/D.Y,H=S.HalfWidth/std::abs(D.Y);
            Lo=std::max(0.,T-H);
            Hi=std::min(1.,T+H);
            if (Lo>Hi) continue;
        }
        else if (std::abs(A.Y)>S.HalfWidth) continue;
        if (R2(std::clamp(Nearest,Lo,Hi))<S.Radius*S.Radius &&
            std::max(R2(Lo),R2(Hi))>19.2*19.2) return true;
    }
    return false;
}

// Фара имеет небольшой поперечный изгиб. В каждом вертикальном
// сечении проверяем уклон стекла отдельно от этого изгиба.
static void CheckLens(const FSection& Light)
{
    constexpr unsigned Rows=17,Columns=37;
    assert(Light.NumVertices==Rows*Columns);
    for (unsigned J=0;J<Columns;++J)
    {
        const auto Vertex=[&](unsigned I){return Vintage::Point(Light.Vertex(I*Columns+J));};
        const auto A=Vertex(0),B=Vertex(Rows-1);
        assert(B.Z-A.Z>15. && A.X-B.X>5. && A.X-B.X<6.2);
        auto Last=A;
        for (unsigned I=1;I<Rows;++I)
        {
            const auto P=Vertex(I);
            assert(P.Z>Last.Z && P.X<Last.X);
            assert(std::abs(P.X-std::lerp(A.X,B.X,(P.Z-A.Z)/(B.Z-A.Z)))<.21);
            Last=P;
        }
    }
}

struct Car
{
    int Id;
    Span Length,Width,Mirrors,Height;
    std::array<Span,4> Doors,Windows;
    std::array<Lamp,2> Front,Rear;
    std::array<Opening,4> Arches;
    std::array<Crease,2> Creases;
    explicit Car(int Model):Id(Model) {}

    void Read(int Panel,const FSection& S)
    {
        if ((Panel==5 || Panel==6) && S.Material==5) CheckLens(S);
        const bool Metal=S.Material==(Id==13 ? 21u : 19u);
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            const auto P=Vintage::Point(V);
            const auto [X,Y,Z]=P;
            Length.Add(X);
            Height.Add(Z);
            if (Metal || Panel==2 || Panel==3) Width.Add(Y);
            if (Metal && (Panel==0 || (Panel>=8 && Panel<=13))) Creases[Y>0.].Add(V,P);
            if (Panel>=10 && Panel<=13)
            {
                if (Panel<=11) Mirrors.Add(Y);
                if (Metal && Z>77. && Z<84.) Doors[Panel-10].Add(X);
                if (S.Material==2 && std::abs(Z-110.)<3.) Windows[Panel-10].Add(X);
            }
            if (S.Material==3) Front[Y>0.].Add(P);
        }
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto At=[&](unsigned K){return Vintage::Point(S.Vertex(S.IndexAt(I+K)));};
            const V3 P[]={At(0),At(1),At(2)};
            if (S.Material==4) Rear[P[0].Y>0.].Triangle(P[0],P[1],P[2]);
            if (std::min({P[0].Z,P[1].Z,P[2].Z})>70.) continue;
            for (int J=0;J<3;++J)
            {
                auto A=P[J],B=P[(J+1)%3];
                if (std::max(std::abs(A.Y),std::abs(B.Y))<60.) continue;
                const int K=(A.X+B.X>0. ? 0 : 2)+(A.Y+B.Y>0.);
                const auto Hub=PosadkaLineup::Hub(K,Id);
                A.X-=Hub.X; B.X-=Hub.X;
                A.Z-=Hub.Z; B.Z-=Hub.Z;
                if (std::min(A.X,B.X)>40. || std::max(A.X,B.X)<-40.) continue;
                if (Metal) Arches[K].Edge(A,B);
                A.Y-=Hub.Y; B.Y-=Hub.Y;
                assert(!CutsTyre(A,B));
            }
        }
    }
    void Check()
    {
        const auto Layout=PosadkaLineup::Layout(Id);
        assert(PosadkaLineup::CustomHubs(Id));
        assert(std::abs(Length.High-Length.Low-(Id==13 ? 420.5 : 400.6))<=.1);
        assert(std::abs(Width.High-82.5)<=.1 && std::abs(Width.Low+82.5)<=.1);
        assert(std::abs(Height.High-140.2)<=.1);
        for (int K=0;K<4;++K)
        {
            const auto Hub=PosadkaLineup::Hub(K,Id);
            assert(std::abs(Hub.X-(K<2 ? 129. : -117.))<.01 && std::abs(Hub.Z-28.08)<.01);
            assert(std::abs(Hub.Y-(K%2 ? 1. : -1.)*(K<2 ? 70. : 68.5))<.01);
            Arches[K].Check(K<2);
        }
        for (int Side:{0,1})
        {
            Creases[Side].Check();
            assert(Front[Side].Aligned(Layout.Light));
            assert(Rear[Side].Aligned(Layout.Tail));
            // У трёхдверки панели 12 и 13 образуют неподвижные боковины.
            const double Post=Id==12 ? -44. : Id==13 ? -18. : -21.;
            assert(std::abs(Doors[Side].Low-Post)<1.);
            assert(std::abs(Doors[Side].High-80.)<1.);
            assert(std::abs(Doors[Side+2].High-Doors[Side].Low)<.5);
            assert(std::abs(Doors[Side+2].Low-(Id==12 ? -82. : -102.))<2.);
            assert(std::abs(Windows[Side].Low-Post)<2.);
            assert(std::abs(Windows[Side+2].High-Post)<2.);
        }
        std::cout<<Id<<"  "<<Length.High-Length.Low<<" x "<<Width.High-Width.Low
                 <<" x "<<Height.High<<" cm, mirrors "<<Mirrors.High-Mirrors.Low
                 <<" cm, crease error L/R "<<10.*Creases[0].MaxError<<"/"<<10.*Creases[1].MaxError
                 <<" mm"<<std::endl;
        assert(std::abs(Mirrors.High-92.5)<=.2 && std::abs(Mirrors.Low+92.5)<=.2);
    }
};

void Bake(const fs::path& Root,Car& Target,int Panel)
{
    const int Source=PosadkaLineup::Cars[Target.Id].Source;
    const std::string Name=std::string(PosadkaFleet::Cabin(Source).Id)+"_"+std::to_string(Panel);
    std::ifstream In(Root/"panels"/(Name+".p35"),std::ios::binary);
    assert(In);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    FRefinedSection Chassis,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel) assert(FactoryBrake::Split(Source,Parts,Chassis,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,Name,Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Lineup::Build(Target.Id,Panel,Parts,Storage));
    for (const auto& S:Parts) Target.Read(Panel,S);
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
    {
        Car Target(Id);
        for (int Panel=0;Panel<15;++Panel) Bake(Root,Target,Panel);
        Target.Check();
    }
}
