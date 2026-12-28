// c++ -std=c++20 -O3 Tests/RimFittings.cpp -o Saved/RimFittings
// Saved/RimFittings Saved/Folds/mesh/runtime Saved/Valve/bake/marked > Saved/Valve/bake/tags.csv
#include "../Source/PosadkaBake/Private/P35RimFittings.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

struct Totals
{
    unsigned Stock=0,Custom=0,Studs=0,Covers=0,Unchanged=0;
};

double Distance(const float* A,const float* B)
{
    return std::hypot(double(A[0])-B[0],double(A[1])-B[1],double(A[2])-B[2]);
}

// Vertex pairs give an upper bound. The distance between the two cylinders
// containing all their triangles gives a conservative lower bound in 3D.
struct Clearance
{
    double Lower=0.,Upper=0.;
};

Clearance Gap(const FRefinedSection& Mesh,double F,double Phase)
{
    const double X=(F-1.2)*std::cos(Phase),Z=(F-1.2)*std::sin(Phase);
    Clearance D{100.,100.};
    for (const auto& A:Mesh.Vertices)
        if (A.Color[3]==29)
            for (const auto& B:Mesh.Vertices)
                if (B.Color[3]>=3 && B.Color[3]<=26)
                    D.Upper=std::min(D.Upper,Distance(A.Position,B.Position));
    for (int I=0;I<24;++I)
    {
        const double T=I*WheelTrim::Builder::Circle/24.;
        const double DX=X-(F-1.65)*std::cos(T),DZ=Z-(F-1.65)*std::sin(T);
        D.Lower=std::min(D.Lower,std::hypot(DX,DZ)-.561-.361);
    }
    return D;
}

void Check(const fs::path& Path,const fs::path& Dest,Totals& Sum)
{
    const auto Name=Path.stem().string();
    const auto Require=[&](bool Ok,const char* Error)
    {
        if (!Ok) throw std::runtime_error(Name+" / "+Error);
    };
    std::ifstream Input(Path,std::ios::binary);
    const Bytes Data(std::istreambuf_iterator<char>(Input),{});
    std::vector<FSection> Parts;
    Require(!Parse(Data,Parts),"source mesh");
    FRefinedSection Out;
    const bool Tagged=RimFittings::Mark(Name,Parts,Out);
    const bool Stock=Name.starts_with("stock_") && Name.find("_rim")!=Name.npos;
    const bool Custom=Name.starts_with("mod_rims_") && !Name.starts_with("mod_rims_0_");
    const bool Studs=Name.starts_with("mod_rims_5_");
    Require(Tagged==(Stock || Custom),"unexpected selection");
    Bytes Final=Data;
    unsigned Fixed=0,Valve=0,Vents=0,StudVertices=0,CheckedCover=0;
    Clearance Fit;
    if (Tagged)
    {
        Sum.Stock+=Stock;
        Sum.Custom+=Custom;
        Sum.Studs+=Studs;
        const auto& S=Parts.at(2);
        const int Side=Name.ends_with('r') ? 1 : -1;
        const unsigned Code=Studs ? 29 : Custom ? 2 : Name.starts_with("stock_niva_") ? 28 :
            (Name.starts_with("stock_steel_") || Name.starts_with("stock_alloy_")) ? 27 : 1;
        const bool Cover=Name.starts_with("stock_tico_rim2_") || Name.starts_with("stock_lanos_rim2_") ||
                         Name.starts_with("stock_m150_rim2_");
        Sum.Covers+=Cover;
        Require(Out.Vertices.size()==S.NumVertices && Out.Indices.size()==S.NumIndices &&
                !std::memcmp(Out.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t)),"indices");
        double F=0.;
        for (unsigned K=0;K<Parts[1].NumVertices;++K) F=std::max(F,FactoryRim::Radius(Parts[1].Vertex(K)));
        std::array<unsigned,24> Counts{};
        const double Pi=WheelTrim::Builder::Circle/2.;
        const double Phase=Studs ? (Side>0 ? -7. : -1.)*Pi/8. :
            Custom ? (Side>0 ? .52-Pi : -.52) : Side>0 ? 2. : Pi-2.;
        unsigned First=S.NumVertices;
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            auto Before=S.Vertex(K);
            const auto& V=Out.Vertices[K];
            const unsigned A=V.Color[3];
            Require(Before.Color[3]==255,"initial alpha");
            Before.Color[3]=std::uint8_t(A);
            if (A==29)
            {
                const float Origin[3]{};
                const double Turn=Phase-(Side>0 ? .52-Pi : -.52);
                const auto Rigid=[&](const float* P,const float* Q)
                {
                    return P[1]==Q[1] && std::abs(Distance(P,Origin)-Distance(Q,Origin))<2.e-6 &&
                        std::abs(Q[0]-P[0]*std::cos(Turn)+P[2]*std::sin(Turn))<2.e-6 &&
                        std::abs(Q[2]-P[2]*std::cos(Turn)-P[0]*std::sin(Turn))<2.e-6;
                };
                Require(Rigid(Before.Position,V.Position) && Rigid(Before.Normal,V.Normal),"non-rigid rotation");
                Require(std::abs(Distance(V.Normal,Origin)-1.)<1.e-6,"normal length");
                std::memcpy(Before.Position,V.Position,sizeof(V.Position));
                std::memcpy(Before.Normal,V.Normal,sizeof(V.Normal));
            }
            Require(!std::memcmp(&Before,&V,sizeof(V)),"position, normal, UV or RGB changed");
            const double X=V.Position[0],Y=Side*V.Position[1],Z=V.Position[2];
            const double R=F-(Custom ? 1.2 : 1.42);
            const double D=std::hypot(X-R*std::cos(Phase),Z-R*std::sin(Phase));
            if (A==Code)
            {
                Require(D<.561 && Y>(Custom ? 7.79 : 5.37) && Y<(Custom ? 10.51 : 8.51),"valve anchor");
                First=std::min(First,K);
                Valve=A;
                ++Vents;
            }
            else if (A==30)
            {
                Require(Cover && Y>5.3,"unrelated trim marked for bending");
                ++CheckedCover;
            }
            else if (A)
            {
                Require(Studs && A>=3 && A<=26,"unknown marker");
                const auto Angle=(A-3)*WheelTrim::Builder::Circle/24.;
                const double Offset=std::hypot(X-(F-1.65)*std::cos(Angle),Z-(F-1.65)*std::sin(Angle));
                Require(Offset<.361 && std::min(std::abs(Y-8.3),std::abs(Y-9.))<.001,"stud anchor");
                ++Counts[A-3];
                ++StudVertices;
            }
            else
            {
                ++Fixed;
                Require(!Cover || Y<5.5 || FactoryRim::Radius(V)<=10.,"missing cover vertex");
            }
        }
        Require(!Cover || CheckedCover>1000,"cover not protected");
        Require(Vents==(Custom ? 120u : Code==27 ? 564u : 388u),"incomplete valve");
        for (auto N:Counts) Require(N==(Studs ? 72u : 0u),"incomplete stud");
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto Tag=[&](unsigned J){return Out.Vertices.at(Out.Indices.at(I+J)).Color[3];};
            Require(Tag(0)==Tag(1) && Tag(1)==Tag(2),"mixed triangle");
            if (Tag(0)==29)
                for (unsigned J=0;J<3;++J)
                {
                    const auto A=S.IndexAt(I+J),B=S.IndexAt(I+(J+1)%3);
                    const double L=Distance(S.Vertex(A).Position,S.Vertex(B).Position);
                    const double M=Distance(Out.Vertices[A].Position,Out.Vertices[B].Position);
                    Require(std::abs(L-M)<3.e-6,"edge length");
                }
        }
        if (Studs)
        {
            Fit=Gap(Out,F,Phase);
            Require(Fit.Lower>1.4 && Fit.Upper>=Fit.Lower && Fit.Upper<4.,"valve/stud gap");
        }
        // Reject incomplete, foreign and already marked data without publishing a partial result.
        const auto Reject=[&](const std::string& Id,const std::vector<FSection>& Candidate)
        {
            FRefinedSection Scratch;
            Require(!RimFittings::Mark(Id,Candidate,Scratch) && Scratch.Vertices.empty() && Scratch.Indices.empty(),
                    "unsafe fallback");
        };
        Reject("other_"+Name,Parts);
        Reject(Name.substr(0,Name.size()-1)+(Side>0 ? "l" : "r"),Parts);
        auto Bad=Parts;
        Bad[2].NumIndices-=3;
        Reject(Name,Bad);
        Bad[2]=Out.View(1);
        Reject(Name,Bad);
        Bad[2]=S;
        Bad[2].Material=15;
        Reject(Name,Bad);
        FRefinedSection Missing=Out;
        for (auto& V:Missing.Vertices) V.Color[3]=255;
        Missing.Vertices.at(First).Position[1]+=3.f;
        Bad[2]=Missing.View(1);
        Reject(Name,Bad);
        std::memcpy(Final.data()+(S.Vertices-Data.data()),Out.Vertices.data(),S.NumVertices*sizeof(FVertex));
    }
    else
    {
        ++Sum.Unchanged;
        Require(Out.Vertices.empty() && Out.Indices.empty(),"fallback wrote output");
    }
    std::vector<FSection> Parsed;
    Require(!Parse(Final,Parsed),"invalid marked mesh");
    std::ofstream Output(Dest/Path.filename(),std::ios::binary);
    Output.exceptions(std::ios::failbit|std::ios::badbit);
    Output.write(reinterpret_cast<const char*>(Final.data()),std::streamsize(Final.size()));
    std::cout<<Name<<','<<Tagged<<','<<Valve<<','<<Vents<<','<<StudVertices<<','<<Fixed<<','<<CheckedCover
             <<','<<Fit.Lower<<','<<Fit.Upper<<'\n';
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    fs::create_directories(Argv[2]);
    if (fs::equivalent(Argv[1],Argv[2])) return 2;
    std::vector<fs::path> Paths;
    for (const auto& F:fs::directory_iterator(Argv[1]))
        if (F.path().extension()==".p35") Paths.push_back(F.path());
    std::sort(Paths.begin(),Paths.end());
    std::cout<<"name,marked,valve_code,valve_vertices,stud_vertices,fixed_vertices,cover_vertices,gap_lower_cm,vertex_min_cm\n";
    Totals Sum;
    for (const auto& P:Paths) Check(P,Argv[2],Sum);
    std::cerr<<"stock="<<Sum.Stock<<" custom="<<Sum.Custom<<" studded="<<Sum.Studs
             <<" covers="<<Sum.Covers<<" unchanged="<<Sum.Unchanged<<'\n';
    return Sum.Stock==58 && Sum.Custom==176 && Sum.Studs==8 && Sum.Covers==6 && Sum.Unchanged==140 ? 0 : 1;
}
