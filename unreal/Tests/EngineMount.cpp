// c++ -std=c++20 -O3 Tests/EngineMount.cpp -o Saved/EngineMount
// Saved/EngineMount "$q/wheels" "$q/near" > Saved/mount.csv
#include "HalfshaftRig.h"
#include "../Source/PosadkaBake/Private/P35MatizMotor.h"
#include <iomanip>

namespace
{
using namespace PosadkaHalfshaft;
using namespace HalfshaftRig;
using ReleaseMesh::PanelMesh;
using PosadkaBake::MatizMotor::Assembly;
namespace fs=std::filesystem;

PanelMesh Fixed(const Assembly& Engine,int Id)
{
    const auto& G=Engine.G.Out[1];
    if (!Engine.G.Valid || G.Indices.empty()) throw std::runtime_error("invalid engine");
    PanelMesh M;
    for (const auto& V:G.Vertices)
    {
        const auto P=MotorBase(Id,{V.Position[0],V.Position[1],V.Position[2]});
        M.Rest.push_back({P.X,P.Y,P.Z});
    }
    for (std::size_t K=0;K<G.Indices.size();K+=3)
        M.Faces.push_back({G.Indices[K],G.Indices[K+1],G.Indices[K+2]});
    M.Split(0,unsigned(M.Faces.size()));
    M.Bounds.resize(M.Faces.size());
    M.Now.resize(M.Rest.size());
    M.Update(nullptr,{});
    return M;
}

// Край колеса и тормоза со стороны двигателя. Его осевая координата
// не меняется при вращении колеса. Положительный зазор отделяет всю лапу.
double Inside(const fs::path& Path,int S)
{
    PanelMesh Wheel;
    Wheel.Load(Path);
    double Y=1.e6;
    for (const auto& P:Wheel.Rest) Y=std::min(Y,S*P.Y);
    return Y;
}

int Sweep(int Id,int I,const fs::path& Wheels,const fs::path& Brakes)
{
    const int S=Side(I);
    Assembly Foot,Block,Equipment;
    Foot.Mount(S);
    Block.Block();
    Equipment.Ancillary();
    Equipment.Servo();
    Equipment.Manifolds();
    const auto Support=Fixed(Foot,Id);
    const auto Seat=Support.Count(Fixed(Block,Id)),Snag=Support.Count(Fixed(Equipment,Id));
    const std::string Model=Id==PosadkaLineup::Matiz ? "stock_m150_" : "stock_tico_";
    const std::string File=S>0 ? "_r.p35" : "_l.p35";
    const double Rim=Inside(Wheels/(Model+"rim2"+File),S),Rubber=Inside(Wheels/(Model+"tyre"+File),S);
    const double Brake=Inside(Brakes/("klin_brake_"+std::to_string(I)+".p35"),S);
    PosadkaDrive::State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.Steer=.74;
    const double Lock=D.WheelAngle(std::abs(PosadkaDamage::StockHub(Id,I).Y)*.01)/Degree;
    std::vector<double> Angles{-Lock,Lock},Heights{0.};
    for (int A=-51;A<=51;++A) Angles.push_back(A);
    for (int Z=0;Z<=21;++Z) Heights.push_back(Z-12.5);
    Mesh M;
    PanelMesh Shaft,Hose;
    std::vector<ReleaseMesh::Point> Points;
    int Fail=0;
    for (double A:Angles) for (double Z:Heights) for (int Tilt:{-5,0,5})
    {
        const Frame F=Steer(Id,I,A,Z,Tilt);
        if (!Build(Id,I,F,M)) throw std::runtime_error("invalid linkage");
        Points.clear();
        for (const auto& V:M.Vertices) Points.push_back({V.Position.X,V.Position.Y,V.Position.Z});
        Part(Shaft,M,Points,0,M.ShaftIndices);
        Part(Hose,M,Points,M.ShaftIndices,M.Indices.size());
        const auto Axle=Shaft.Count(Support),Line=Hose.Count(Support);
        const auto Axis=F.Y.Unit()*S;
        double Outside=-1.e6;
        for (const auto& P:Support.Rest)
            Outside=std::max(Outside,(Vec{P.X,P.Y,P.Z}-F.Origin).Dot(Axis));
        const auto Gap=[&](double Y){return (Y*F.Y.Length()-Outside)*10.;};
        std::cout<<Id<<','<<I<<','<<A<<','<<Z<<','<<Tilt<<','<<Seat<<','<<Snag<<','<<Axle<<','<<Line
                 <<','<<Gap(Rim)<<','<<Gap(Rubber)<<','<<Gap(Brake)<<'\n';
        Fail+=int(!Seat || Snag || Axle || Line || Gap(std::min({Rim,Rubber,Brake}))<=0.);
    }
    return Fail;
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=3) return 2;
    int Failed=0;
    std::cout<<std::setprecision(9)<<"id,corner,yaw_deg,z_cm,camber_deg,seat,accessories,shaft,hose,rim_mm,tyre_mm,brake_mm\n";
    for (int Id:{PosadkaLineup::Matiz,PosadkaLineup::Tico})
        for (int I=0;I<2;++I) Failed+=Sweep(Id,I,Argv[1],Argv[2]);
    if (Failed) std::cerr<<Failed<<" invalid mount poses\n";
    return Failed!=0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
