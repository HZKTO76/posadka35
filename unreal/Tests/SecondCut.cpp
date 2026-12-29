// Из unreal — c++ -std=c++20 -O3 Tests/SecondCut.cpp -o Saved/SecondCut
// Saved/SecondCut Saved/StampCheck.XXXXXX/after/flex > Saved/SecondCut.csv
#include "CutStock.h"
#include "../Source/Posadka35/PosadkaCasingMesh.h"
#include "../Source/Posadka35/PosadkaTyreHeel.h"
#include <ctime>
#include <iostream>

namespace
{
using namespace CutTest;
using PosadkaTyres::Casing;

void Require(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

struct Count
{
    unsigned Lip=0,Cord=0;
    bool operator==(const Count&) const=default;
};

std::array<Count,2> Inspect(const Cut::Mesh& M,const Casing& Tear)
{
    std::array<Count,2> Tags{};
    const auto F32=[](Point X){ return Point{float(X.X),float(X.Y),float(X.Z)}; };
    const Point Direction={std::cos(Tear.Angle),0.,std::sin(Tear.Angle)};
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Nodes.at(M.Indices[I]);
        const auto& B=M.Nodes.at(M.Indices[I+1]);
        const auto& C=M.Nodes.at(M.Indices[I+2]);
        const auto Face=(F32(C.P)-F32(A.P)).Cross(F32(B.P)-F32(A.P));
        Require(Face.Length()>1.e-9 && Face.Dot(F32(A.N)+F32(B.N)+F32(C.N))>0.,"winding");
        const auto Tag=A.Color[3];
        Require(Tag==B.Color[3] && Tag==C.Color[3],"mixed face");
        if (Tag==255) continue;
        auto& Local=Tags[A.P.Dot(Direction)>.82*std::hypot(A.P.X,A.P.Z) ? 0 : 1];
        Local.Lip+=Tag==251;
        Local.Cord+=Tag==250;
    }
    return Tags;
}

void Measure(const fs::path& Path)
{
    const Tyre Input(Path);
    const auto Key=Path.stem().string();
    const bool Trail=Key.starts_with("stock_niva_trail_");
    const bool Heel=Trail || Key.starts_with("stock_samara_");
    const int Side=Key.ends_with("_r") ? 1 : -1;
    constexpr double Pi=std::numbers::pi;
    for (double Gap:{-Pi,-Casing::Separation,Casing::Separation,Pi})
    for (double Amount:{.61212,1.})
    {
        Casing C;
        C.Angle=Side*(Pi-.003);
        C.Tear=Amount;
        C.SecondAngle=std::remainder(C.Angle+Gap,2.*Pi);
        C.SecondTear=Amount==1. ? .61212 : 1.;
        const auto Build=[&](const Casing& State)
        {
            auto Shape=Input.Data;
            Shape.Nodes.reserve(Shape.Nodes.size()+Cut::CasingReserve(State));
            const auto Start=std::clock();
            Require(Cut::OpenCasing(Shape,Side,Input.Flange,State,true,false,Trail,Heel),"missing aperture");
            if (Heel) Require(Cut::SupportHeel(Shape,Side,Input.Flange),"missing support");
            const double Elapsed=(std::clock()-Start)*1.e6/CLOCKS_PER_SEC;
            if (Heel) Require(!Cut::SupportHeel(Shape,Side,Input.Flange),"twice supported");
            return std::pair{std::move(Shape),Elapsed};
        };
        auto Single=C;
        Single.SecondTear=0.;
        auto [First,Us]=Build(Single);
        auto [Both,PairUs]=Build(C);
        const auto Before=Inspect(First,C),After=Inspect(Both,C);
        Require(Before[0].Lip && Before[0].Cord && Before[1]==Count{} &&
                After[0]==Before[0] && After[1].Lip && After[1].Cord,"incorrect sector counts");
        std::cout<<Key<<','<<Gap<<','<<C.Tear<<','<<C.SecondTear<<','<<First.Indices.size()/3<<','
            <<Both.Indices.size()/3<<','<<After[0].Cord<<','<<After[1].Cord<<','<<Us<<','<<PairUs<<'\n';
    }
    if (Key=="stock_vaz2112_tyre_r")
    {
        // Длинная фаска R14. В исходной версии обе позы исчерпывают глубину деления.
        for (auto [Angle,Amount]:{std::pair{-1.9426207389576646,1.},
                                  std::pair{.9878836273983529,.6130677536117058}})
        {
            Casing C;
            C.Tear=.62;
            C.Angle=Angle-Pi;
            C.SecondAngle=Angle;
            C.SecondTear=Amount;
            auto Shape=Input.Data;
            Require(Cut::OpenCasing(Shape,Side,Input.Flange,C,true,false,false,false),"R14 bevel");
            const auto Pair=Inspect(Shape,C);
            Require(Pair[0].Cord && Pair[1].Cord,"R14 threads");
        }
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    std::vector<fs::path> Paths;
    for (const auto& P:fs::directory_iterator(Argv[1]))
        if (P.path().extension()==".p35") Paths.push_back(P.path());
    std::sort(Paths.begin(),Paths.end());
    Require(Paths.size()==16,"expected 16 refined P35M files");
    std::cout<<"profile,gap_rad,first,second,single_tris,both_tris,first_cord,second_cord,single_us,both_us\n";
    for (const auto& P:Paths) Measure(P);
    return std::cout ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
