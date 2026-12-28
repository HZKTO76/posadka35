// c++ -std=c++20 -O3 Tests/HalfshaftClearance.cpp -o Saved/HalfshaftClearance
// Saved/HalfshaftClearance "$q/near" "$q/far" > Saved/links.csv
// Сток после BrakeCasting::Machine. Развал и полный выворот с запасом на каждом борту.
#include "HalfshaftRig.h"
#include <iomanip>

namespace
{
using namespace PosadkaHalfshaft;
using namespace HalfshaftRig;
using ReleaseMesh::PanelMesh;
namespace fs=std::filesystem;

double Check(const Mesh& M,const Mesh& Ref)
{
    if (M.Vertices.size()!=Ref.Vertices.size() || M.Indices!=Ref.Indices ||
        M.PortIndices!=Ref.PortIndices || M.ShaftIndices!=Ref.ShaftIndices)
        throw std::runtime_error("dynamic topology");
    for (std::size_t K=0;K<M.Vertices.size();++K)
    {
        const auto& V=M.Vertices[K];
        const auto& Old=Ref.Vertices[K];
        if (!(std::abs(V.Normal.Length()-1.)<1.e-6 && V.U>=-13. && V.U<=-12. && V.V>=-13. && V.V<=-12.) ||
            V.RGB!=Old.RGB || V.U!=Old.U || V.V!=Old.V) throw std::runtime_error("normal or MI_1");
    }
    double Low=1.;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[K]);
        const auto& B=M.Vertices.at(M.Indices[K+1]);
        const auto& C=M.Vertices.at(M.Indices[K+2]);
        const auto N=(C.Position-A.Position).Cross(B.Position-A.Position).Unit();
        Low=std::min({Low,N.Dot(A.Normal),N.Dot(B.Normal),N.Dot(C.Normal)});
    }
    return Low;
}

// Кольца резины после пяти восьмиугольных колец скобы до входа в штуцер.
double HoseLength(const Mesh& M)
{
    Vec Prev{};
    double L=0.;
    const auto First=M.ShaftVertices+40;
    for (auto K=First;K<M.PortVertices;K+=10)
    {
        const auto Centre=(M.Vertices.at(K).Position+M.Vertices.at(K+5).Position)*.5;
        if (K>First) L+=(Centre-Prev).Length();
        Prev=Centre;
    }
    return L;
}

int Test(int Id,int I,const fs::path& Near,const fs::path& Far)
{
    const bool Front=I<2;
    auto Rest=Steer(Id,I,0.,0.,0.);
    Mesh M,Ref;
    const Vec Shift{.72,-1.61,.88};
    if (!Build(Id,I,Rest,Ref) || Ref.Vertices.empty() || (Ref.ShaftIndices!=0)!=Front)
        throw std::runtime_error("missing stock linkage");
    Rest.Origin=Rest.Origin+Shift;
    if (!Build(Id,I,Rest,M,Shift,Shift) || Check(M,Ref)<=0.) throw std::runtime_error("shifted hub");
    for (std::size_t K=0;K<M.Vertices.size();++K)
        if ((M.Vertices[K].Position-Ref.Vertices[K].Position-Shift).Length()>1.e-7)
            throw std::runtime_error("hard point drift");
    // Точки крепления развело ударом: нельзя растягивать трубку до новой
    // длины и оставлять старые треугольники на месте после отказа Build.
    const Vec Pull=(HoseBase(Id,I)-HoseEnd(Rest,I)).Unit()*32.;
    if (Build(Id,I,Rest,M,{},Pull) || !M.Vertices.empty() || !M.Indices.empty())
        throw std::runtime_error("impossible hose length");
    std::array<PanelMesh,2> Brakes;
    for (int Lod=0;Lod<2;++Lod)
    {
        Brakes[Lod].Load((Lod ? Far : Near)/("klin_brake_"+std::to_string(I)+".p35"));
        Brakes[Lod].Update(nullptr,{});
    }
    PanelMesh Shaft,Hose,Port;
    std::vector<ReleaseMesh::Point> Points;
    int Fail=0;
    std::vector<double> Angles{0.},Heights{0.};
    for (int Z=0;Z<=21;++Z) Heights.push_back(Z-12.5);
    if (Front)
    {
        PosadkaDrive::State D;
        D.Spec=PosadkaLineup::Cars[Id].Spec;
        D.Steer=.74;
        const double Lock=D.WheelAngle(std::abs(PosadkaDamage::StockHub(Id,I).Y)*.01)/Degree;
        for (int S:{-1,1})
        {
            Angles.push_back(S*Lock);
            for (int J=1;J<=51;J+=2) Angles.push_back(S*J);
        }
    }
    const double Target=Front ? (I ? 30.1 : 32.) : 21.5;
    for (const auto Angle:Angles) for (const auto Z:Heights) for (int Tilt:{-5,0,5})
    {
        const Frame F=Steer(Id,I,Angle,Z,Tilt);
        if (!Build(Id,I,F,M)) throw std::runtime_error("invalid frame");
        const double Dot=Check(M,Ref),L=HoseLength(M);
        const Vec X=F.X*(1./F.X.Dot(F.X)),Y=F.Y*(1./F.Y.Dot(F.Y)),Up=F.Z*(1./F.Z.Dot(F.Z));
        Points.clear();
        for (const auto& V:M.Vertices)
        {
            const auto P=V.Position-F.Origin;
            Points.push_back({P.Dot(X),P.Dot(Y),P.Dot(Up)});
        }
        Part(Hose,M,Points,M.ShaftIndices,M.PortIndices);
        Part(Port,M,Points,M.PortIndices,M.Indices.size());
        if (Front) Part(Shaft,M,Points,0,M.ShaftIndices);
        const unsigned Rub=Front ? Shaft.Count(Hose)+Shaft.Count(Port) : 0;
        bool Bad=Rub>0 || Dot<=0. || std::abs(L-Target)>.005;
        std::cout<<Id<<','<<I<<','<<Angle<<','<<Z<<','<<Tilt<<','<<Dot<<','<<L<<','<<Rub;
        for (const auto& Brake:Brakes)
        {
            const auto Axle=Front ? Shaft.Count(Brake) : 0,Line=Hose.Count(Brake);
            // Опрессованный конец штуцера намеренно входит в гнездо суппорта на обоих LOD.
            const auto Joint=Port.Count(Brake);
            std::cout<<','<<Axle<<','<<Line<<','<<Joint;
            Bad|=Axle+Line!=0 || Joint==0;
        }
        std::cout<<'\n';
        Fail+=int(Bad);
    }
    return Fail;
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=3) return 2;
    int Failed=0;
    std::cout<<std::setprecision(9)<<"id,corner,yaw_deg,z_cm,camber_deg,min_dot,hose_cm,shaft_hose,"
        "shaft0,hose0,joint0,shaft1,hose1,joint1\n";
    for (int Id=0;Id<24;++Id) for (int I=0;I<4;++I)
    {
        const bool Expected=Id==PosadkaLineup::Matiz || (Id==PosadkaLineup::Tico && I<2);
        if (Expected!=Enabled(Id,I)) throw std::runtime_error("wrong axle");
        if (Expected) Failed+=Test(Id,I,Argv[1],Argv[2]);
        else
        {
            Mesh Empty;
            if (Build(Id,I,Steer(Id,I,0.,0.,0.),Empty) || !Empty.Vertices.empty() || !Empty.Indices.empty())
                throw std::runtime_error("unexpected linkage");
        }
    }
    if (Failed) std::cerr<<Failed<<" invalid poses\n";
    return Failed!=0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
