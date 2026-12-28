// c++ -std=c++20 -O2 Tests/BrakeLines.cpp -o Saved/BrakeLines
// Saved/BrakeLines Saved/BrakeFit/factory/after Saved/BrakeFit/tuned
#include "../Source/PosadkaBake/Private/P35Tico.h"
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include "../Source/PosadkaBake/Private/P35BrakeCasting.h"
#include "../Source/Posadka35/PosadkaStrut.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numbers>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
FRefinedSection Load(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    std::vector<FSection> Parts;
    if (Parse(Bytes,Parts) || Parts.size()!=1 || Parts.front().Material!=1)
        throw std::runtime_error(File.string());
    const auto& S=Parts.front();
    FRefinedSection M;
    for (unsigned I=0;I<S.NumVertices;++I) M.Vertices.push_back(S.Vertex(I));
    for (unsigned I=0;I<S.NumIndices;++I) M.Indices.push_back(S.IndexAt(I));
    return M;
}

unsigned RGB(const FVertex& V)
{
    return (unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
}

// Внутренняя точка крепления должна лежать и в скобе, и в материале
// кузова. Пересекаем вертикальным лучом реальные грани обеих деталей.
bool Inside(const FRefinedSection& M,unsigned Colour,Niva::Vec P)
{
    int Hits=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& First=M.Vertices.at(M.Indices[I]);
        if (RGB(First)!=Colour) continue;
        const auto A=Niva::Point(First)-P;
        const auto B=Niva::Point(M.Vertices.at(M.Indices[I+1]))-P;
        const auto C=Niva::Point(M.Vertices.at(M.Indices[I+2]))-P;
        const double U=B.Cross(C).Z,V=C.Cross(A).Z,W=A.Cross(B).Z;
        if ((U>0. && V>0. && W>0.) || (U<0. && V<0. && W<0.))
            Hits+=(A.Z*U+B.Z*V+C.Z*W)/(U+V+W)>0.;
    }
    return Hits%2!=0;
}

void Attachment(const FRefinedSection& Lines,bool Compact,bool Front,int Side)
{
    Tico::Body SX(0);
    Matiz::Shell M150(0);
    if (Compact) SX.ChassisSkin(); else M150.Fixed();
    const auto& Frame=Compact ? SX.Out[1] : M150.Out[1];
    // У Tico верх скобы уходит в лонжерон, у M150 её низ заходит в пол.
    const Niva::Vec Spot=Compact ? Niva::Vec{95.79,43.19*Side,39.63} :
        Front ? Niva::Vec{101.13,46.82*Side,24.80} : Niva::Vec{-128.83,49.57*Side,24.53};
    for (double Dz:{-.10,.10})
    {
        const auto P=Spot+Niva::Up*Dz;
        if (!Inside(Lines,MatizMotor::Iron.RGB,P) || !Inside(Frame,Niva::Barrel.RGB,P))
            throw std::runtime_error("detached line bracket");
    }
    if (!Front) return;
    const auto Axis=Compact ? Niva::Vec{99.97625,0.,24.6076} : Niva::Vec{105.75,0.,26.6};
    int Ribs=0;
    for (const auto& V:Lines.Vertices)
    {
        const auto P=Niva::Point(V)-Axis;
        if (RGB(V)!=Niva::Seal.RGB || P.Y*Side<(Compact ? 38.7 : 42.) ||
            P.X*P.X+P.Z*P.Z>16.) continue;
        if (P.X*V.Normal[0]+P.Z*V.Normal[2]<=0.) throw std::runtime_error("inverted boot");
        ++Ribs;
    }
    if (Ribs!=31*21) throw std::runtime_error("incomplete boot");
}

void Test(int Id,int I,const fs::path& Stock,const fs::path& Tuning)
{
    // Включаем неподвижные узлы полуосей и магистралей, сохраняя
    // преобразование всей сборки F8CV при установке в MotorBay Tico.
    const bool Front=I<2;
    const int S=I%2 ? 1 : -1;
    MatizMotor::Assembly G;
    if (Front) { G.Block(); G.Servo(); }
    else G.Rails();
    Tico::Body TicoBody(4);
    if (Id==PosadkaLineup::Tico) TicoBody.Join(G.G,{.935,.921,.886},{1.1,0.,1.04});
    const auto& Lines=Id==PosadkaLineup::Tico ? TicoBody.Out[1] : G.G.Out[1];
    Attachment(Lines,Id==PosadkaLineup::Tico,Front,S);
    const auto Hub=PosadkaDamage::StockHub(Id,I);
    double Outside=0.;
    for (const auto& V:Lines.Vertices) Outside=std::max(Outside,S*double(V.Position[1]));
    if (Outside<40.) throw std::runtime_error("no line fixture");
    PosadkaDrive::State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.Steer=.74;
    const double Limit=Front ? D.WheelAngle(std::abs(Hub.Y)*.01) : 0.;
    // Консервативный зазор по Y при любом вертикальном ходе. Штатный
    // тормоз не вращается, ротор тюнинга проверяем за полный оборот.
    const auto Gap=[&](const FRefinedSection& Part,double Offset,bool Spin)
    {
        double Bound=0.;
        for (const auto& V:Part.Vertices)
        {
            const auto& P=V.Position;
            const double R=(Spin ? std::hypot(double(P[0]),P[2]) : std::abs(double(P[0])))*PosadkaLineup::WheelScale(Id);
            const double Y=(std::abs(double(P[1]))+Offset)*PosadkaLineup::WheelWidthScale(Id);
            const double A=std::min(Limit,std::atan2(R,Y));
            Bound=std::max(Bound,R*std::sin(A)+Y*std::cos(A));
        }
        return (std::abs(Hub.Y)-Outside-Bound)*10.;
    };
    const auto Orig=Load(Stock/("klin_brake_"+std::to_string(I)+".p35"));
    FRefinedSection Near,Far;
    if (!BrakeCasting::Machine(Orig,S,Near,Far)) throw std::runtime_error("missing brake");
    double Tuned=1.e9;
    unsigned Count=0;
    for (auto& Entry:fs::directory_iterator(Tuning))
    {
        const auto File=Entry.path();
        const auto Name=File.stem().string();
        const bool Spin=Name.starts_with("mod_disc_");
        if (File.extension()!=".p35" || (!Spin && !Name.starts_with("mod_caliper_")) ||
            !Name.ends_with(S>0 ? "_r" : "_l")) continue;
        Tuned=std::min(Tuned,Gap(Load(File),3.1,Spin));
        ++Count;
    }
    const double L0=Gap(Near,0.,false),L1=Gap(Far,0.,false);
    std::cout<<Id<<','<<I<<','<<Limit*180./std::numbers::pi<<','<<Outside<<','<<L0<<','<<L1<<','<<Tuned<<'\n';
    if (Count!=24 || std::min({L0,L1,Tuned})<=1.) throw std::runtime_error("clearance under 1 mm");
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=3) return 2;
    std::cout<<"id,corner,limit_deg,outer_cm,lod0_mm,lod1_mm,tuned_mm\n";
    for (int Id:{PosadkaLineup::Matiz,PosadkaLineup::Tico})
        for (int I=0;I<(Id==PosadkaLineup::Matiz ? 4 : 2);++I) Test(Id,I,Argv[1],Argv[2]);
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
