// ./KalinaShell [unreal/Content/PosadkaData/runtime [каталог выгрузки Coachwork granit 5]]
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using PosadkaSoft::Vec;
using PosadkaDamage::Field;
constexpr int Kalina=PosadkaLineup::Kalina;
constexpr int Profile=PosadkaPanels::Profile(Kalina,PosadkaLineup::Cars[Kalina].Base);
constexpr auto Lid=PosadkaPanels::Cut[Profile];
constexpr auto Body=PosadkaPanels::Shapes[Profile];
static_assert(Profile==11 && PosadkaLineup::Cars[Kalina].Source==5);
static_assert(Lid.Deck==-1.5085 && Lid.Top==1.0816);

static std::vector<std::uint8_t> Read(const std::string& File)
{
    std::ifstream Stream(File,std::ios::binary);
    assert(Stream);
    return {std::istreambuf_iterator<char>(Stream),{}};
}

static void CheckPanels(const std::string& Folder,const PosadkaPanels::Pose& Open)
{
    // У седана при подъёме крышки заднее стекло остаётся на кузове,
    // а номер и штамповка перемещаются вокруг одной пары петель.
    bool RearGlass=false,Number=false;
    double Distance[2]{10.,10.};
    for (int Panel:{0,14})
    {
        const auto Data=Read(Folder+"/granit_"+std::to_string(Panel)+".p35");
        std::vector<PosadkaBake::FSection> Parts;
        assert(!PosadkaBake::Parse(Data,Parts));
        for (const auto& Part:Parts)
        {
            if (Part.Material!=2 && Part.Material!=18 && !(Panel==14 && Part.Material==22)) continue;
            for (unsigned I=0;I<Part.NumVertices;++I)
            {
                const auto V=Part.Vertex(I);
                const Vec P{-.01*V.Position[1],.01*V.Position[2],.01*V.Position[0]};
                if (Part.Material==2)
                {
                    assert(Panel==0);
                    if (P.Z< -1. && std::abs(P.X)<.3 && P.Y>1.08) RearGlass=true;
                }
                else if (Part.Material==18)
                {
                    assert(Panel==14 && P.Z< -1.80);
                    assert((Open.Origin+Open.Apply(P)).Y>P.Y+.13);
                    Number=true;
                }
                else
                {
                    for (int K:{0,1})
                    {
                        const Vec Pin{K ? Lid.DeckPin : -Lid.DeckPin,Lid.Top,Lid.Deck};
                        Distance[K]=std::min(Distance[K],(Pin-P).Squared());
                    }
                }
            }
        }
    }
    assert(RearGlass && Number && Distance[0]<.06*.06 && Distance[1]<.06*.06);
}

int main(int Argc,char** Argv)
{
    const std::string Dir=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime";
    PosadkaDamage::Bodies Garage;
    assert(Garage.Load(Kalina,Read(Dir+"/granit.soft")) && Garage.Select(Kalina));
    auto& Shell=Garage.Shell();
    auto& Parts=Garage.Panels();
    const auto& Grid=Shell.Rest();
    const auto At=[&](int I,int J,int K){return Grid[I+Field::NX*(J+Field::NY*K)];};
    const auto Close=[](double A,double B){return std::abs(A-B)<.0001;};
    const auto Front=PosadkaLineup::Hub(0,Kalina),Rear=PosadkaLineup::Hub(2,Kalina);
    assert(Close(Front.X-Rear.X,247.) && Close(Grid.back().Z-.01*Front.X,.74));
    assert(Close(.01*Rear.X-Grid.front().Z,.83) && Close(Grid.back().Z-Grid.front().Z,4.04));
    assert(Close(Grid.front().Z,-Body.RearBumper) && Close(Grid.back().Z,Body.FrontBumper));
    assert(Close(At(6,0,8).X,.838) && Close(At(3,4,8).Y,1.50));
    assert(Close(At(3,4,5).Z,Lid.Deck) && Close(At(3,4,5).Y,Lid.Top));
    assert(Close(At(3,4,11).Z,Body.Hinge) && Close(At(3,4,11).Y,Body.Height));
    for (int K=0;K<Field::NZ;++K)
    for (int J=0;J<Field::NY;++J)
    for (int I=0;I<Field::NX;++I)
    {
        const auto P=At(I,J,K);
        assert(Close(P.X,-At(Field::NX-1-I,J,K).X) && Close(P.Z,At(0,0,K).Z));
        assert(Close(P.Y,At(0,J,K).Y) && P.Y<=1.50 && std::abs(P.X)<.8381);
        if (I) assert(P.X>At(I-1,J,K).X+.10);
        if (J) assert(P.Y>At(I,J-1,K).Y+.08);
        if (K)
        {
            const auto Edge=P-At(I,J,K-1);
            // Продольные упоры не должны распирать короткий свес в покое.
            assert(Edge.Z>.08 && Edge.Z*Edge.Z>.28*.28*Edge.Squared());
        }
    }
    const auto Impact=[&](Vec P,Vec N,double Speed)
    {
        Garage.Repair();
        Shell.Hit(P,N,Speed,.34);
        Parts.Hit(Profile,P,N,Speed,.34);
        for (int I=0;I<24;++I)
        {
            Shell.Step(1./120.);
            Parts.Step(1./120.,Shell,{});
        }
        assert(Garage.Refresh());
        for (auto V:Shell.Positions()) assert(std::isfinite(V.Squared()));
        const auto D=Garage.Grid.At({100.*P.Z,-100.*P.X,100.*P.Y});
        return D.X*N.Z-D.Y*N.X;
    };
    constexpr Vec Tail{0,.58,-2.02},Inward{0,0,1};
    assert(std::abs(Impact(Tail,Inward,1.6))<1. && !Shell.BrokenBeams() && !Parts.Broken(12));
    assert(Impact(Tail,Inward,14.)>5. && Parts.Broken(12)==1);
    const auto Open=Parts.Get(12,{});
    assert(Open.Mode==1 && !Parts.Frozen(12));
    for (double Side:{-1.,1.})
    {
        const Vec Pin{Side*Lid.DeckPin,Lid.Top,Lid.Deck};
        assert((Open.Origin+Open.Apply(Pin)-Pin).Squared()<1.e-10);
    }
    if (Argc>2) CheckPanels(Argv[2],Open);
    assert(Impact(Tail,Inward,25.)>5. && Parts.Broken(12)==7 && Parts.Frozen(12));
    assert(!Parts.Broken(0) && !Parts.Broken(1));
    assert(Impact({0,.51,2.02},{0,0,-1},14.)>5. && Parts.Broken(0)==1);
    assert(!Parts.Broken(2) && !Parts.Broken(12));
    for (int Door:{10,11})
    {
        const double Side=Door==10 ? 1. : -1.;
        assert(Impact({.838*Side,.72,-.82},{-Side,0,0},14.)>5.);
        for (int I=8;I<=12;++I) assert(Parts.Broken(I)==(I==Door ? 1 : 0));
    }
    Garage.Repair();
    assert(!Garage.Damaged() && !Parts.Active() && !Shell.BrokenBeams());
    assert(Garage.Grid.At({-202,0,58}).Length()==0.);
    std::cout<<"1118: "<<Grid.size()<<" nodes, overhangs, door and boot mounts, impacts and reset OK\n";
}
