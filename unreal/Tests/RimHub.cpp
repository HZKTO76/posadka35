// c++ -std=c++20 -Og -pipe unreal/Tests/RimHub.cpp -o RimHub
// RimHub unreal/Content/PosadkaData [папка правых s2 и пары mod_rims_16 или один файл .p35]
#include "../Source/PosadkaBake/Private/P35WheelTrim.h"
#include "../Source/PosadkaBake/Private/P35OrbitRim.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

Bytes Pack(const std::vector<FSection>& Parts)
{
    Bytes Data{'P','3','5','M'};
    const auto Word=[&](std::uint32_t X)
    {
        auto P=reinterpret_cast<const std::uint8_t*>(&X);
        Data.insert(Data.end(),P,P+4);
    };
    Word(1);
    Word(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        Word(S.Material);
        Word(S.NumVertices);
        Word(S.NumIndices);
        Data.insert(Data.end(),S.Vertices,S.Vertices+sizeof(FVertex)*S.NumVertices);
        Data.insert(Data.end(),S.Indices,S.Indices+sizeof(std::uint32_t)*S.NumIndices);
    }
    return Data;
}

std::vector<FVertex> Outer(const FSection& S)
{
    std::vector<FVertex> Result;
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        bool Inner=true;
        for (unsigned J=I;J<I+3;++J) Inner&=FactoryRim::Radius(S.Vertex(S.IndexAt(J)))<6.31;
        if (!Inner)
            for (unsigned J=I;J<I+3;++J) Result.push_back(S.Vertex(S.IndexAt(J)));
    }
    return Result;
}

// Проверяем посадку по фактическим треугольникам эмали, включая
// модификацию 0, у которой тарелка уходит в секцию обода.
double Height(const std::vector<FSection>& Parts,int Side,double X,double Z)
{
    double Front=-100.;
    for (int K=0;K<2;++K)
    {
        const auto& S=Parts[K];
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto At=[&](unsigned J){return S.Vertex(S.IndexAt(I+J));};
            const auto A=At(0),B=At(1),C=At(2);
            const double U=B.Position[0]-A.Position[0],V=B.Position[2]-A.Position[2];
            const double P=C.Position[0]-A.Position[0],Q=C.Position[2]-A.Position[2];
            const double D=U*Q-V*P;
            if (std::abs(D)<1.e-8) continue;
            const double DX=X*Side-A.Position[0],DZ=Z-A.Position[2];
            const double F=(DX*Q-DZ*P)/D,G=(DZ*U-DX*V)/D;
            if (F<-.00001 || G<-.00001 || F+G>1.00001) continue;
            Front=std::max(Front,Side*(A.Position[1]+F*(B.Position[1]-A.Position[1])+G*(C.Position[1]-A.Position[1])));
        }
    }
    return Front;
}

void CheckOrbit(const FSection& Before,const FSection& After,int Size,int Side)
{
    assert(After.Material==45 && Before.NumVertices==After.NumVertices && Before.NumIndices==After.NumIndices);
    assert(!std::memcmp(Before.Indices,After.Indices,Before.NumIndices*sizeof(std::uint32_t)));
    constexpr double Radius[]={20.5,22.3,17.5,19.9};
    const double Step=(.74*Radius[Size]+.1-5.6)/8.;
    int Rings[9]{};
    for (unsigned I=0;I<After.NumVertices;++I)
    {
        auto V=After.Vertex(I);
        const auto Base=Before.Vertex(I);
        const double X=V.Position[0],Z=V.Position[2],H=Side*V.Position[1],R=std::hypot(X,Z);
        const int Ring=int(std::lround((R-5.6)/Step));
        if (Ring>=0 && Ring<=8 && std::abs(R-5.6-Ring*Step)<.001 && H>7. && H<8.)
        {
            ++Rings[Ring];
            const auto& N=V.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-6 && Side*N[1]>.98);
            // Нормаль перпендикулярна окружности и касательной профиля.
            // Высоту берём с реальной сетки, независимо от радиуса обода.
            assert(std::abs(X*N[2]-Z*N[0])<1.e-5);
            assert(std::abs(X*N[0]+Z*N[2]-2.*(8.1-H)*Side*N[1])<1.e-5);
            std::memcpy(V.Normal,Base.Normal,sizeof(V.Normal));
        }
        assert(!std::memcmp(&Base,&V,sizeof(FVertex)));
    }
    for (int J=0;J<=8;++J) assert(Rings[J]==(J==0 || J==8 ? 192 : 384));
}

void Check(const FSection& Before,const std::vector<FSection>& Parts,int Side)
{
    const auto& After=Parts[2];
    const auto Valve=Outer(Before),Kept=Outer(After);
    assert(Valve.size()>=120 && Valve.size()==Kept.size());
    assert(!std::memcmp(Valve.data(),Kept.data(),Valve.size()*sizeof(FVertex)));
    assert(Before.NumIndices-Valve.size()==1280*3 && After.NumIndices-Valve.size()<2600*3);
    double Face=-100.;
    for (unsigned I=0;I<Before.NumVertices;++I)
    {
        const auto V=Before.Vertex(I);
        if (FactoryRim::Radius(V)<.001) Face=std::max(Face,Side*double(V.Position[1])-1.23);
    }
    assert(Face>-1. && Face<9.);
    for (int I=0;I<12;++I)
    {
        const double A=I*WheelTrim::Builder::Circle/12.,X=std::cos(A),Z=std::sin(A);
        const double Centre=Height(Parts,Side,3.24*X,3.24*Z)-Face;
        assert(Centre>-.58 && Centre<.06);
        for (int J=0;J<4;++J)
        {
            const double T=J*WheelTrim::Builder::Circle/4.-.4;
            const double Bolt=Height(Parts,Side,4.9*std::cos(T)+1.24*X,4.9*std::sin(T)+1.24*Z)-Face;
            assert(Bolt>-.48 && Bolt<.28);
        }
    }
    int Hex[4]{},Seat[4]{},Cap=0;
    for (unsigned I=unsigned(Kept.size());I<After.NumIndices;I+=3)
    {
        const auto At=[&](unsigned J){return After.Vertex(After.IndexAt(I+J));};
        const auto A=At(0),B=At(1),C=At(2);
        double E[3],F[3],N[3];
        for (int J=0;J<3;++J)
        {
            E[J]=C.Position[J]-A.Position[J];
            F[J]=B.Position[J]-A.Position[J];
        }
        for (int J=0;J<3;++J) N[J]=E[(J+1)%3]*F[(J+2)%3]-E[(J+2)%3]*F[(J+1)%3];
        const double L=std::hypot(N[0],N[1],N[2]);
        assert(L>1.e-6);
        for (auto V:{A,B,C})
        {
            const auto& U=V.Normal;
            assert(std::abs(std::hypot(U[0],U[1],U[2])-1.)<1.e-5);
            assert((N[0]*U[0]+N[1]*U[1]+N[2]*U[2])>.7*L);
            const double X=Side*V.Position[0],Z=V.Position[2],H=Side*V.Position[1]-Face;
            assert(H>=-.581 && H<=1.352 && FactoryRim::Radius(V)<6.31);
            if (FactoryRim::Radius(V)<3.25)
            {
                if (H>1.2) ++Cap;
                continue;
            }
            bool Found=false;
            for (int K=0;K<4;++K)
            {
                const double Angle=K*WheelTrim::Builder::Circle/4.-.4;
                const double R=std::hypot(X-4.9*std::cos(Angle),Z-4.9*std::sin(Angle));
                if (R>1.311) continue;
                Found=true;
                if (H<-.45) ++Seat[K];
                if (std::abs(R-.98)<.001 && std::abs(H-1.15)<.001) ++Hex[K];
            }
            assert(Found);
        }
    }
    assert(Cap>=100);
    for (int K=0;K<4;++K) assert(Hex[K]==36 && Seat[K]==48);
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    const fs::path Root=(argc>1 ? fs::path(argv[1]) : "unreal/Content/PosadkaData")/"meshes";
    const fs::path Target=argc>2 ? argv[2] : "";
    const bool Single=Target.extension()==".p35";
    const fs::path Output=Single ? fs::absolute(Target).parent_path() : Target;
    if (!Output.empty())
    {
        fs::create_directories(Output);
        if (fs::equivalent(Output,Root)) return 2;
    }
    int Count=0,Written=0;
    for (int I=0;I<23;++I) for (int D=0;D<4;++D) for (int Side:{-1,1})
    {
        const std::string Name="mod_rims_"+std::to_string(I)+(D ? "_s"+std::to_string(D) : "")+(Side<0 ? "_l" : "_r");
        std::ifstream In(Root/(Name+".p35"),std::ios::binary);
        assert(In);
        const Bytes Source(std::istreambuf_iterator<char>(In),{});
        std::vector<FSection> Parts;
        assert(!Parse(Source,Parts) && Parts.size()==3);
        const auto Base=Parts;
        FRefinedSection Hub,Dome;
        assert(WheelTrim::Prepare(Name,Parts,Hub) && !Hub.Vertices.empty());
        for (int K=0;K<2;++K)
            assert(Base[K].Vertices==Parts[K].Vertices && Base[K].Indices==Parts[K].Indices &&
                   Base[K].Material==Parts[K].Material && Base[K].NumVertices==Parts[K].NumVertices &&
                   Base[K].NumIndices==Parts[K].NumIndices);
        assert(OrbitRim::Prepare(Name,Parts,Dome) && Dome.Vertices.empty()==(I!=14));
        assert(Parts[1].Vertices==Base[1].Vertices && Parts[2].Vertices==Hub.View(1).Vertices);
        if (I!=14) assert(Parts[0].Vertices==Base[0].Vertices);
        const auto Data=Pack(Parts);
        std::vector<FSection> Test;
        assert(!Parse(Data,Test) && Test.size()==3 && Test[2].Material==1);
        Check(Base[2],Test,Side);
        if (I==14) CheckOrbit(Base[0],Test[0],D,Side);
        FRefinedSection Again;
        assert(WheelTrim::Prepare(Name,Test,Again) && Again.Vertices.empty());
        assert(OrbitRim::Prepare(Name,Test,Again) && Again.Vertices.empty());
        ++Count;
        const bool Selected=Single ? Target.filename()==Name+".p35" : ((D==2 && Side>0) || (!D && I==16));
        if (!Output.empty() && Selected)
        {
            std::ofstream Out(Output/(Name+".p35"),std::ios::binary);
            Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
            assert(Out.good());
            ++Written;
        }
    }
    if (Single && Written!=1) return 2;
    std::cout<<"RimHub OK: "<<Count<<" rims, "<<Written<<" exported\n";
}
