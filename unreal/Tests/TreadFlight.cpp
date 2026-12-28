// Tests/TreadFlight.cpp — C++20. Вход — BareDrive --trace, выход — P35M
// в системе кузова на стенде, сводка движения обрывков в CSV.
#include "../Source/Posadka35/PosadkaTyreShreds.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
using namespace PosadkaTyres::Shreds;
using PosadkaBake::FVertex;
namespace fs=std::filesystem;

struct Pose
{
    double X=0.,Y=0.,Heading=0.;
    Point Forward() const { return {std::cos(Heading),std::sin(Heading),0.}; }
    Point Right() const { return {-std::sin(Heading),std::cos(Heading),0.}; }
    Point Basis(Point V) const { return {V.Dot(Forward()),V.Dot(Right()),V.Z}; }
    Point Centre() const { return {X,Y,0.}; }
};

void Save(const Cloud& Debris,const Pose& Car,const fs::path& Name,bool Rest=false)
{
    std::vector<FVertex> Vertices;
    for (const auto& S:Debris.Parts)
    {
        const auto M=Strip(S);
        for (auto I:M.Indices)
        {
            const auto& V=M.Nodes[I];
            assert(std::abs(V.N.Length()-1.)<1.e-8);
            assert(std::abs(V.P.X)<=S.Half.X*100. && std::abs(V.P.Y)<=S.Half.Y*100. && std::abs(V.P.Z)<=S.Half.Z*100.);
            const Point Q=Rest ? V.P : Car.Basis((S.Centre-Car.Centre())*100.+S.Rotate(V.P));
            const Point N=Rest ? V.N : Car.Basis(S.Rotate(V.N));
            if (!Rest) assert(Q.Z>=-.40001);
            Vertices.push_back({{float(Q.X),float(Q.Y),float(Q.Z)},{float(N.X),float(N.Y),float(N.Z)},
                {float(V.U),float(V.V)},{V.Color[0],V.Color[1],V.Color[2],V.Color[3]}});
        }
    }
    std::ofstream Out(Name,std::ios::binary);
    const auto Count=std::uint32_t(Vertices.size());
    const std::uint32_t Head[]={1,1,1,Count,Count};
    Out.write("P35M",4);
    Out.write(reinterpret_cast<const char*>(Head),sizeof(Head));
    Out.write(reinterpret_cast<const char*>(Vertices.data()),Count*sizeof(FVertex));
    for (std::uint32_t I=0;I<Count;++I) Out.write(reinterpret_cast<const char*>(&I),4);
    assert(Out.good());
}

bool Floor(Point A,Point B,Point& P,Point& N)
{
    if (A.Z<-.004 || B.Z>-.004 || A.Z==B.Z) return false;
    P=A+(B-A)*((A.Z+.004)/(A.Z-B.Z));
    N={0.,0.,1.};
    return true;
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    std::ifstream Input(Argv[1]);
    fs::path Folder(Argv[2]);
    fs::create_directories(Folder);
    std::string Line;
    std::getline(Input,Line);
    Cloud Flight;
    Pose Prev;
    int Tick=0;
    std::cout<<"step,id,x_cm,y_cm,z_cm,clearance_mm,speed_mps,rate_rps,rest_s\n";
    while (std::getline(Input,Line))
    {
        std::istringstream Row(Line);
        std::string Item[30];
        for (auto& S:Item) if (!std::getline(Row,S,',')) return 2;
        Pose Car{std::stod(Item[23]),std::stod(Item[24]),std::stod(Item[25])};
        if (Item[0]=="release")
        {
            const auto V=(Car.Centre()-Prev.Centre())*120.;
            assert(std::abs(V.Length()*3.6-std::stod(Item[14]))<.01);
            const Point Ground=Car.Centre()+Car.Forward()*1.29+Car.Right()*.70+Point{0.,0.,-.004};
            Flight.Release(Ground,V,Car.Heading,1.,.165,1);
            for (auto& S:Flight.Parts) S.Place(Floor,Ground);
            Save(Flight,Car,Folder/"rest.p35",true);
        }
        else Flight.Step(1./120.,Floor);
        if (!Flight.Parts.empty())
        {
            if (Tick<=24 || Tick%12==0) Save(Flight,Car,Folder/(std::to_string(Tick)+".p35"));
            for (const auto& P:Flight.Parts)
            {
                const auto Q=Car.Basis(P.Centre-Car.Centre())*100.;
                const double Gap=P.Centre.Z+.004-P.Reach({0.,0.,1.});
                assert(Gap>=-1.e-8 && std::abs(P.X.Cross(P.Y).Dot(P.Z)-1.)<1.e-7);
                std::cout<<Tick<<','<<P.Key<<','<<Q.X<<','<<Q.Y<<','<<Q.Z<<','<<Gap*1000.<<','
                         <<P.Speed.Length()<<','<<P.Omega.Length()<<','<<P.Rest<<'\n';
            }
            ++Tick;
        }
        Prev=Car;
    }
    assert(Flight.Parts.size()==Cloud::Batch && Tick>=120);
    for (int J=0;J<600 && Flight.Moving();++J) Flight.Step(1./120.,Floor);
    assert(!Flight.Moving());
    for (const auto& P:Flight.Parts) assert(P.Rest>.23);
}
