// Из unreal/ — c++ -std=c++20 -O3 Tests/TyreHeel.cpp -o Saved/TyreHeel
// Saved/TyreHeel <папка четырёх P35M samara/niva_trail, l/r> > Saved/heel.csv
// Локальная сетка до WPO. Время только Open и первого SupportHeel на одном потоке.
#include "CutStock.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include "../Source/Posadka35/PosadkaTyreDamage.h"
#include "../Source/Posadka35/PosadkaTyreHeel.h"
#include <ctime>
#include <iomanip>
#include <iostream>

namespace
{
using namespace CutTest;
using Cut::Mesh;
using Cut::Vertex;

void Check(bool Pass,const char* Why)
{
    if (!Pass) throw std::runtime_error(Why);
}

bool Same(const Vertex& A,const Vertex& B)
{
    return (A.P-B.P).Length()==0. && (A.N-B.N).Length()==0. && (A.T-B.T).Length()==0. &&
           A.Sign==B.Sign && A.U==B.U && A.V==B.V && A.Color==B.Color;
}

void Reject(Mesh& M,double Side,double Flange)
{
    const auto Before=M;
    Check(!Cut::SupportHeel(M,Side,Flange),"unexpected heel");
    Check(M.Indices==Before.Indices && M.Nodes.size()==Before.Nodes.size() &&
          std::equal(M.Nodes.begin(),M.Nodes.end(),Before.Nodes.begin(),Same),"non-atomic fallback");
}

void Corrupt(const Mesh& M,double Side)
{
    // Находим грани между краями полосы, не опираясь на порядок индексов.
    std::vector<std::size_t> Faces;
    for (std::size_t J=0;J<M.Indices.size();J+=3)
    {
        int Inner=0,Outer=0;
        for (int K=0;K<3;++K)
        {
            const double Y=M.Nodes.at(M.Indices[J+K]).P.Y*Side;
            Inner+=std::abs(Y-7.525)<.001;
            Outer+=std::abs(Y-8.3125)<.001;
        }
        if (Inner && Outer && Inner+Outer==3) Faces.push_back(J);
    }
    Check(Faces.size()==240,"unexpected source band");
    Mesh Bad=M;
    Reject(Bad,0.,19.1);
    Reject(Bad,Side,20.1);
    Bad.Indices.back()=std::uint32_t(M.Nodes.size());
    Reject(Bad,Side,19.1);
    Bad.Indices.pop_back();
    Reject(Bad,Side,19.1);
    Bad.Indices=M.Indices;
    const auto First=M.Indices.begin()+Faces[0];
    Bad.Indices.insert(Bad.Indices.end(),First,First+3);
    Reject(Bad,Side,19.1); // 241
    Bad.Indices=M.Indices;
    std::copy_n(First,3,Bad.Indices.begin()+Faces[1]);
    Reject(Bad,Side,19.1); // 240, пропуск замещён дубликатом
    Bad.Indices.erase(Bad.Indices.begin()+Faces[1],Bad.Indices.begin()+Faces[1]+3);
    Reject(Bad,Side,19.1); // 239
}

void Validate(const Mesh& Before,const Mesh& After,double Side)
{
    const auto N=Before.Nodes.size(),I=Before.Indices.size();
    Check(After.Nodes.size()==N+480 && After.Indices.size()==I+3*480,"unexpected cost");
    Check(std::equal(Before.Nodes.begin(),Before.Nodes.end(),After.Nodes.begin(),Same),"moved source");
    for (auto K=N;K<After.Nodes.size();++K)
    {
        const auto& V=After.Nodes[K];
        Check(V.P.Y*Side>7.525 && V.P.Y*Side<8.3125 && V.Color[3]==255,"wrong side or tag");
        Check(std::isfinite(V.P.Length()+V.N.Length()+V.T.Length()+V.U+V.V+V.Sign),"invalid vertex");
    }
    const auto F32=[](Point P){return Point{float(P.X),float(P.Y),float(P.Z)};};
    int Changed=0;
    for (std::size_t J=0;J<After.Indices.size();J+=3)
    {
        if (J<I)
        {
            const auto Old=Before.Indices.begin()+J;
            if (std::equal(Old,Old+3,After.Indices.begin()+J)) continue;
            for (int K=0;K<3;++K) Check(Before.Nodes.at(Old[K]).Color[3]==255,"changed cut");
            ++Changed;
        }
        const auto& A=After.Nodes.at(After.Indices[J]);
        const auto& B=After.Nodes.at(After.Indices[J+1]);
        const auto& C=After.Nodes.at(After.Indices[J+2]);
        const auto Face=(F32(C.P)-F32(A.P)).Cross(F32(B.P)-F32(A.P));
        const auto Normal=F32(A.N)+F32(B.N)+F32(C.N);
        Check(Face.Length()>1.e-9 && Face.Dot(Normal)>.001*Face.Length()*Normal.Length(),"heel winding");
    }
    Check(Changed==240,"wrong band");
}

void Run(const fs::path& Root,const std::string& Profile,int Side)
{
    const Tyre T(Root/("stock_"+Profile+"_tyre_"+(Side<0 ? "l" : "r")+".p35"));
    const bool Trail=Profile=="niva_trail";
    PosadkaTyres::Damage Mounted;
    Mounted.SetRim(0,PosadkaFactory::Diameter(true));
    const double Flange=Mounted.Flange(Side>0 ? 1 : 0);
    Check(std::abs(Flange-T.Flange)<1.e-6,"different seat");
    std::vector<double> Angles;
    for (int K=-18;K<=18;++K) Angles.push_back(K*std::numbers::pi/18.);
    Angles.insert(Angles.end(),{-3.133,3.133,1.05,-1.57,.7});
    bool First=true;
    for (double Angle:Angles) for (double Tear:{.6,.7,.8,.9,1.})
    {
        Mesh M;
        M.Nodes.reserve(T.Data.Nodes.size()+Cut::ExtraNodes);
        M.Nodes.assign(T.Data.Nodes.begin(),T.Data.Nodes.end());
        M.Indices=T.Data.Indices;
        const auto Start=std::clock();
        const bool Open=Cut::Open(M,Side,Flange,Angle,Tear,true,false,Trail,true);
        const auto Middle=std::clock();
        const bool Heel=Open && Cut::SupportHeel(M,Side,Flange);
        const auto End=std::clock();
        Check(Heel,"missing cut or heel");
        Mesh Ref=T.Data;
        Check(Cut::Open(Ref,Side,Flange,Angle,Tear,true,false,Trail,true),"missing reference");
        if (First) { Corrupt(Ref,Side); First=false; }
        Validate(Ref,M,Side);
        Reject(M,Side,Flange); // повторный вызов вне замера
        std::cout<<Profile<<','<<Side<<','<<Angle<<','<<Tear<<','<<Ref.Nodes.size()<<','
                 <<Ref.Indices.size()/3<<','<<M.Nodes.size()<<','<<M.Indices.size()/3<<','
                 <<1.e6*(Middle-Start)/CLOCKS_PER_SEC<<','<<1.e6*(End-Middle)/CLOCKS_PER_SEC<<'\n';
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    std::cout<<std::setprecision(12)<<"profile,side,angle,tear,open_nodes,open_faces,heel_nodes,heel_faces,open_us,heel_us\n";
    for (const auto* Name:{"samara","niva_trail"}) for (int Side:{-1,1}) Run(Argv[1],Name,Side);
    return std::cout ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
