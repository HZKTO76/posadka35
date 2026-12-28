// c++ -std=c++20 -O3 Tests/ShaftFloor.cpp -o Saved/ShaftFloor
// Saved/ShaftFloor > Saved/floor.csv
#include "HalfshaftRig.h"
#include "../Source/PosadkaBake/Private/P35Tico.h"
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <iomanip>

namespace
{
using namespace HalfshaftRig;
using ReleaseMesh::PanelMesh;

PanelMesh Surface(const PosadkaBake::FRefinedSection& M,bool Rails=false)
{
    PanelMesh A;
    for (const auto& V:M.Vertices) A.Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        if (Rails)
        {
            const auto& V=M.Vertices.at(M.Indices[K]);
            const auto RGB=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
            if (RGB!=PosadkaBake::Niva::Barrel.RGB || V.Position[0]<0.) continue;
        }
        A.Faces.push_back({M.Indices[K],M.Indices[K+1],M.Indices[K+2]});
    }
    if (A.Faces.empty()) throw std::runtime_error("empty stock frame");
    A.Split(0,unsigned(A.Faces.size()));
    A.Bounds.resize(A.Faces.size());
    A.Now.resize(A.Rest.size());
    A.Update(nullptr,{});
    return A;
}

// У M150 проверяем весь неподвижный каркас, включая пол и усилители.
// У SX вместо переднего настила рядом со шлангом проходит лонжерон.
PanelMesh Body(int Id)
{
    PosadkaBake::Tico::Body SX(0);
    PosadkaBake::Matiz::Shell M150(0);
    const bool Compact=Id==PosadkaLineup::Tico;
    if (Compact) SX.ChassisSkin(); else M150.Fixed();
    const auto& M=Compact ? SX.Out[1] : M150.Out[1];
    if (!SX.Valid || !M150.Valid) throw std::runtime_error("invalid stock frame");
    auto Fixed=Surface(M);
    if (Compact)
    {
        // Проверяем бачок, блок реле, аккумулятор и проводку. Подушки
        // двигателя и скобы трубок должны входить в лонжерон.
        PosadkaBake::MatizMotor::Assembly Parts;
        Parts.Ancillary();
        PosadkaBake::Tico::Body Bay(4);
        Bay.Join(Parts.G,{.935,.921,.886},{1.1,0.,1.04});
        if (!Bay.Valid || Surface(M,true).Count(Surface(Bay.Out[1])))
            throw std::runtime_error("SX ancillaries inside rails");
    }
    return Fixed;
}

int Sweep(int Id,int I,const PanelMesh& Fixed)
{
    PosadkaDrive::State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.Steer=.74;
    const double Lock=D.WheelAngle(std::abs(PosadkaDamage::StockHub(Id,I).Y)*.01)/Degree;
    std::vector<double> Angles{-Lock,Lock},Heights{0.};
    for (int A=-51;A<=51;++A) Angles.push_back(A);
    for (int Z=0;Z<=21;++Z) Heights.push_back(Z-12.5);
    PanelMesh Shaft,Hose,Port;
    PosadkaHalfshaft::Mesh M;
    std::vector<ReleaseMesh::Point> Points;
    int Fail=0;
    for (double A:Angles) for (double Z:Heights) for (int Tilt:{-5,0,5})
    {
        if (!PosadkaHalfshaft::Build(Id,I,Steer(Id,I,A,Z,Tilt),M))
            throw std::runtime_error("invalid linkage");
        Points.clear();
        for (const auto& V:M.Vertices) Points.push_back({V.Position.X,V.Position.Y,V.Position.Z});
        Part(Shaft,M,Points,0,M.ShaftIndices);
        Part(Hose,M,Points,M.ShaftIndices,M.PortIndices);
        Part(Port,M,Points,M.PortIndices,M.Indices.size());
        const auto Axle=Shaft.Count(Fixed),Line=Hose.Count(Fixed),Joint=Port.Count(Fixed);
        std::cout<<Id<<','<<I<<','<<A<<','<<Z<<','<<Tilt<<','<<Axle<<','<<Line<<','<<Joint<<'\n';
        Fail+=int(Axle+Line+Joint!=0);
    }
    return Fail;
}
}

int main()
try
{
    std::cout<<std::setprecision(9)<<"id,corner,yaw_deg,z_cm,camber_deg,shaft,hose,port\n";
    int Failed=0;
    for (int Id:{PosadkaLineup::Matiz,PosadkaLineup::Tico})
    {
        const auto Fixed=Body(Id);
        for (int I=0;I<2;++I) Failed+=Sweep(Id,I,Fixed);
    }
    if (Failed) std::cerr<<Failed<<" intersections with stock frame\n";
    return Failed!=0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
