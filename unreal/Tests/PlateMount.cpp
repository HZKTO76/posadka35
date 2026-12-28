// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/PlateMount.cpp -o PlateMount
// ./PlateMount unreal/Content/PosadkaData/runtime <каталог выгрузок Coachwork с подкаталогами 0…23>
// Проверяем крепления переднего номера на треугольниках штатной таблички.
// Для 2103/05/06/07 номер в основе кузова. Их результат выводим отдельно.
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;
using PosadkaDamage::Point;
using PosadkaSoft::Vec;
using PosadkaBake::FSection;

std::vector<std::uint8_t> Read(const fs::path& Name)
{
    std::ifstream In(Name,std::ios::binary);
    if (!In) throw std::runtime_error(Name.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

struct Anchor
{
    Point A,B,C;
    double U,V;
    Point Place(const Field& F) const
    {
        // Шейдер смещает вершины до растеризации, поэтому измеряем
        // положение внутри уже деформированной грани.
        return (A+F.At(A))*(1.-U-V)+(B+F.At(B))*U+(C+F.At(C))*V;
    }
};
Point Vertex(const FSection& S,unsigned J)
{
    const auto V=S.Vertex(J);
    return {V.Position[0],V.Position[1],V.Position[2]};
}
Anchor Find(const FSection& S,double Y,double Z)
{
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=Vertex(S,S.IndexAt(I)),B=Vertex(S,S.IndexAt(I+1)),C=Vertex(S,S.IndexAt(I+2));
        const Point L=B-A,R=C-A,Q={0.,Y-A.Y,Z-A.Z};
        const double Area=L.Cross(R).X;
        if (std::abs(Area)<1.e-8) continue;
        const double U=Q.Cross(R).X/Area,V=L.Cross(Q).X/Area;
        if (U>=-1.e-7 && V>=-1.e-7 && U+V<=1.+1.e-7) return {A,B,C,U,V};
    }
    throw std::runtime_error("anchor outside plate");
}

struct Sign
{
    Anchor Left,Right;
    double Error(const Field& F) const
    {
        const double Mm=10.*std::abs(42.-(Left.Place(F)-Right.Place(F)).Length());
        if (!std::isfinite(Mm)) throw std::runtime_error("invalid span");
        return Mm;
    }
};
Sign Measure(const fs::path& Folder,int Id,bool OnBody)
{
    const auto Source=PosadkaLineup::Cars[Id].Source;
    const auto Name=std::string(Bodies::File(Source))+(OnBody ? "_0.p35":"_2.p35");
    const auto Bytes=Read(Folder/std::to_string(Id)/Name);
    std::vector<FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
    for (const auto& S:Sections) if (S.Material==(Id ? 18u : 10u))
    {
        double Low=170.,High=0.;
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto P=Vertex(S,I);
            Low=std::min(Low,P.Z); High=std::max(High,P.Z);
        }
        const double Z=.5*(High+Low);
        return {Find(S,-21.,Z),Find(S,21.,Z)};
    }
    throw std::runtime_error("missing plate");
}

struct Impact {Vec At,Normal; double Speed,Radius,Slip;};
struct Result {double Shared=0.,Final=0.;};

Result Run(Bodies& Cars,const Sign& Plate,int Model,const Impact& Hit,bool OnBody)
{
    Cars.Repair();
    if (Plate.Error(Cars.Grid)>.01) throw std::runtime_error("rest span");
    auto& Body=Cars.Shell();
    auto& Rack=Cars.Panels();
    Body.Hit(Hit.At,Hit.Normal,Hit.Speed,Hit.Radius,Hit.Slip);
    Rack.Hit(Model,Hit.At,Hit.Normal,Hit.Speed,Hit.Radius,Hit.Slip);
    Result Peak;
    Field Buffer;
    for (int K=0;K<24;++K)
    {
        Body.Step(1./120.);
        Rack.Step(1./120.,Body,{});
        if (!Cars.Refresh()) throw std::runtime_error("invalid field");
        const Field* F=&Rack.Foundation(Cars.Grid,Buffer);
        if (!OnBody)
        {
            F=Rack.Frozen(1);
            if (!F)
            {
                if (!Rack.BuildLive(1,Cars.Grid,Buffer)) throw std::runtime_error("missing bumper field");
                F=&Buffer;
            }
        }
        // Расстояние между точками одной детали не зависит от её позы.
        Peak.Final=std::max(Peak.Final,Plate.Error(*F));
        Peak.Shared=std::max(Peak.Shared,Plate.Error(Cars.Grid));
    }
    return Peak;
}
}

int main(int Count,char** Args)
{
    if (Count!=3) return 2;
    Bodies Cars;
    for (int I=0;I<Bodies::Size;++I)
        if (!Cars.Load(I,Read(fs::path(Args[1])/(std::string(Bodies::File(I))+".soft")))) return 2;
    std::cout<<"model mount max_abs_span_error_mm corner wall oblique\n";
    Result Bumper[3]{},Body[3]{};
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const auto& Car=PosadkaLineup::Cars[I];
        if (!Cars.Select(Car.Base,I)) return 2;
        const int M=PosadkaPanels::Profile(I,Car.Base);
        const double X=PosadkaPanels::Shapes[M].FrontBumper;
        const bool Base=PosadkaLineup::ClassicStyle(I);
        const auto Plate=Measure(Args[2],I,Base);
        std::cout<<Car.Spec.Type<<(Base ? " body":" bumper");
        const Impact Hits[]={
            {{-.59,.45,X-.05},{.6,0,-.8},13.,.19,6.},
            {{0.,.45,X},{0,0,-1},33.,1.2,6.},
            {{.22,.58,X+.07},{0,0,-1},16.,.16,-12.}
        };
        for (int K=0;K<3;++K)
        {
            const auto R=Run(Cars,Plate,M,Hits[K],Base);
            auto& Record=Base ? Body[K] : Bumper[K];
            Record.Final=std::max(Record.Final,R.Final);
            Record.Shared=std::max(Record.Shared,R.Shared);
            std::cout<<' '<<R.Final;
        }
        std::cout<<std::endl;
    }
    for (int K=0;K<3;++K)
    {
        const auto& Peak=Bumper[K];
        std::cout<<"case "<<K<<" bumper "<<Peak.Final<<" shared "<<Peak.Shared<<" body "<<Body[K].Final<<'\n';
        if (Peak.Final>10. || Peak.Final>.5*Peak.Shared) return 1;
        if (Body[K].Final>10. || Body[K].Final>.5*Body[K].Shared) return 1;
    }
}
