// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/BumperClearance.cpp -o BumperClearance
// ./BumperClearance unreal/Content/PosadkaData/runtime <корень экспортов Coachwork>
// ВАЗ-2114. Проверяем torp_0 и torp_2 в координатах UE (см) после WPO и поворота на креплениях.
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace
{
namespace fs=std::filesystem;
using PosadkaDamage::Point;
using PosadkaDamage::Field;
using PosadkaPanels::Pose;
constexpr double Miss=1.e9;
constexpr int Model=PosadkaLineup::Torp;

std::vector<std::uint8_t> Read(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    if (!In) throw std::runtime_error(Path.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

struct Face
{
    Point P[3];
    bool Trim;
    double Cut(Point Eye,Point Direction) const
    {
        const Point E=P[1]-P[0],F=P[2]-P[0],H=Direction.Cross(F),T=Eye-P[0];
        const double D=E.Dot(H);
        if (std::abs(D)<1.e-10) return Miss;
        const auto Q=T.Cross(E);
        const double U=T.Dot(H)/D,V=Direction.Dot(Q)/D,L=F.Dot(Q)/D;
        return U>=0. && V>=0. && U+V<=1. && L>0. ? L:Miss;
    }
    bool EdgesPierce(const Face& Other) const
    {
        for (int I=0;I<3;++I)
            if (Other.Cut(P[I],P[(I+1)%3]-P[I])<1.) return true;
        return false;
    }
};
struct Box
{
    Point Low,High;
    explicit Box(const Face& T)
    {
        const auto [A,B,C]=T.P;
        Low={std::min({A.X,B.X,C.X}),std::min({A.Y,B.Y,C.Y}),std::min({A.Z,B.Z,C.Z})};
        High={std::max({A.X,B.X,C.X}),std::max({A.Y,B.Y,C.Y}),std::max({A.Z,B.Z,C.Z})};
    }
    bool Overlaps(const Box& B) const
    {
        return Low.X<B.High.X && High.X>B.Low.X && Low.Y<B.High.Y && High.Y>B.Low.Y &&
               Low.Z<B.High.Z && High.Z>B.Low.Z;
    }
};
using Mesh=std::vector<Face>;
Mesh ReadPanel(const fs::path& Path,bool Cover,int Side)
{
    const auto Data=Read(Path);
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Why=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Why);
    Mesh Out;
    unsigned Counts[2]{};
    for (const auto& S:Sections)
    {
        if (S.Material!=20 && S.Material!=1) continue;
        for (unsigned K=0;K<S.NumIndices;K+=3)
        {
            const auto A=S.Vertex(S.IndexAt(K));
            if (!Cover && (A.Color[0]!=3 || A.Color[1]!=3 || A.Color[2]!=3)) continue;
            Face T{{},S.Material==1};
            for (int I=0;I<3;++I)
            {
                const auto V=S.Vertex(S.IndexAt(K+I));
                T.P[I]={V.Position[0],V.Position[1],V.Position[2]};
            }
            const Point C=(T.P[0]+T.P[1]+T.P[2])*(1./3.);
            // Нижняя часть передка за углом облицовки, до арки и в стороне от номера.
            // Вне 21,66…51,73 профиль P35TorpBumpers возвращается внутрь.
            // На нижней полке есть штатный контакт уже в неподвижной машине.
            if (Cover ? (Side*C.Y<28. || C.Z<21.66 || C.Z>51.73) :
                        (C.X<170. || C.Z>52.24 || C.Z<14. || Side*C.Y<32.)) continue;
            ++Counts[T.Trim];
            Out.push_back(T);
        }
    }
    if (!Counts[0] || !Counts[1]) throw std::runtime_error("missing bumper surfaces");
    return Out;
}

Mesh Deform(Mesh Faces,const Field& Grid,const Pose& Pose)
{
    for (auto& T:Faces)
        for (auto& P:T.P)
        {
            P=P+Grid.At(P);
            const auto V=Pose.Origin*100.+Pose.Apply({-P.Y,P.Z,P.X});
            if (!std::isfinite(V.Dot(V))) throw std::runtime_error("non-finite bumper");
            P={float(V.Z),float(-V.X),float(V.Y)};
        }
    return Faces;
}

// Проверка видимой стороны в исходной камере Blender 960×540, горизонтальный угол 36°.
// Лучи идут в центр пикселей, где в кадре на 200 мс были видны чёрные треугольники.
double Exposure(const Mesh& Core,const Mesh& Skin,int X,int Y)
{
    constexpr Point Eye{490,-432,219},Target{104,-18,84};
    const auto Unit=[](Point P){return P*(1./P.Length());};
    const auto Forward=Unit(Target-Eye),Right=Unit(Point{0,0,1}.Cross(Forward));
    const auto Up=Forward.Cross(Right);
    const auto Ray=Unit(Forward+(Right*(X+.5-480.)+Up*(270.-Y-.5))*
                        (std::tan(std::numbers::pi/10.)/480.));
    const auto Depth=[&](const Mesh& M)
    {
        double Best=Miss;
        for (const auto& T:M) Best=std::min(Best,T.Cut(Eye,Ray));
        return Best;
    };
    const double Front=Depth(Skin),Back=Depth(Core);
    if (Front==Miss) throw std::runtime_error("missing outer surface along camera ray");
    return std::max(0.,Front-Back);
}

unsigned Check(const Mesh& Core,const Mesh& Cover,double Speed,int Side,int Step,int Bits)
{
    std::vector<Box> Bounds;
    Bounds.reserve(Cover.size());
    for (const auto& F:Cover) Bounds.emplace_back(F);
    unsigned Pairs[2]{};
    for (const auto& Inner:Core)
    {
        const Box B(Inner);
        for (std::size_t I=0;I<Cover.size();++I)
            if (B.Overlaps(Bounds[I]) && (Inner.EdgesPierce(Cover[I]) || Cover[I].EdgesPierce(Inner)))
                ++Pairs[Inner.Trim];
    }
    double Visible=0.;
    if (Side<0 && Step==24 && Speed==13.)
        Visible=std::max({Exposure(Core,Cover,350,470),Exposure(Core,Cover,348,485),
                          Exposure(Core,Cover,410,500),Exposure(Core,Cover,406,502)});
    std::cout<<Speed<<','<<Side<<','<<Step<<','<<Bits<<','<<Pairs[0]<<','<<Pairs[1]<<','<<Visible<<'\n';
    return Pairs[0]+Pairs[1]+unsigned(Visible>0.);
}

void ToHalf(Field& Data)
{
    const auto Half=[](float V)
    {
        if (!std::isfinite(V) || std::abs(V)>65504.f) throw std::runtime_error("binary16 overflow");
        if (!V) return V;
        const int Scale=std::max(-24,std::ilogb(V)-10);
        return std::ldexp(std::nearbyint(std::ldexp(V,-Scale)),Scale);
    };
    for (int I=0;I<Field::Band;++I)
    {
        auto& P=Data.Texels[I];
        P.X=Half(P.X); P.Y=Half(P.Y); P.Z=Half(P.Z);
    }
}

unsigned Test(const fs::path& Runtime,const fs::path& Root,double Speed,int Side)
{
    const auto Core=ReadPanel(Root/"3/torp_0.p35",false,Side);
    const auto Cover=ReadPanel(Root/"3/torp_2.p35",true,Side);
    PosadkaDamage::Bodies Car;
    if (!Car.Load(Model,Read(Runtime/"torp.soft")) || !Car.Select(Model)) throw std::runtime_error("torp.soft");
    auto& Panels=Car.Panels();
    const PosadkaSoft::Vec Contact{-.59*Side,.45,2.02},In{.6*Side,0.,-.8};
    Car.Shell().Hit(Contact,In,Speed,.19);
    Panels.Hit(Model,Contact,In,Speed,.19);
    unsigned Failures=Check(Core,Cover,Speed,Side,0,32);
    Field Buffer,Skin;
    for (int I=1;I<=24;++I)
    {
        Car.Shell().Step(PosadkaDrive::StepTime);
        Panels.Step(PosadkaDrive::StepTime,Car.Shell(),{});
        if (!Car.Refresh() || !Panels.BuildLive(1,Car.Grid,Skin)) throw std::runtime_error("live bumper");
        Field Support=Panels.Foundation(Car.Grid,Buffer);
        const auto Pose=Panels.Get(1,{});
        if (Pose.Mode>=2) throw std::runtime_error("unexpected bumper release");
        for (int Bits:{32,16})
        {
            if (Bits==16) { ToHalf(Support); ToHalf(Skin); }
            Failures+=Check(Deform(Core,Support,{}),Deform(Cover,Skin,Pose),Speed,Side,I,Bits);
        }
    }
    return Failures;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    std::cout<<"speed_mps,side,step,field_bits,inner_sheet_pairs,trim_pairs,visible_cm\n";
    unsigned Failures=0;
    for (int Side:{-1,1}) for (double Speed:{9.,13.})
        Failures+=Test(argv[1],argv[2],Speed,Side);
    return Failures ? 1 : 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
