// c++ -std=c++20 -Og -pipe unreal/Tests/RimHub.cpp -o RimHub
// RimHub unreal/Content/PosadkaData [папка правых s2 и пары mod_rims_16 или один файл .p35] [номер кузова]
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

void Check(const FSection& Before,const std::vector<FSection>& Parts,int Side,int Style)
{
    const auto& After=Parts[2];
    const auto Valve=Outer(Before),Kept=Outer(After);
    assert(Valve.size()>=120 && Valve.size()==Kept.size());
    unsigned Moved=0;
    for (size_t I=0;I<Kept.size();++I)
    {
        const auto& V=Valve[I];
        const auto& W=Kept[I];
        if (Style==12 && FactoryRim::Radius(V)<9.)
        {
            // Пять креплений кожуха проходят между площадкой Tico и окнами.
            const double R=FactoryRim::Radius(W);
            assert(R>7.91 && R<9.05 && Side*(V.Position[1]-W.Position[1])>0.);
            assert(!std::memcmp(V.Normal,W.Normal,sizeof(V.Normal)));
            ++Moved;
        }
        else assert(!std::memcmp(&V,&W,sizeof(V)));
    }
    assert(Moved==(Style==12 ? 360u : 0u));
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
            // Буртик втулки диаметром 26,2 мм должен выйти над скосом луча.
            for (double Pitch:{4.9,5.})
            {
                const double Front=Height(Parts,Side,Pitch*std::cos(T)+1.31*X,Pitch*std::sin(T)+1.31*Z)-Face;
                assert(Front>-.48 && Front<.32);
            }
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
            assert(H>=-.581 && H<=1.411 && FactoryRim::Radius(V)<6.31);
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
                if (std::abs(R-.98)<.001 && std::abs(H-1.28)<.001) ++Hex[K];
            }
            assert(Found);
        }
    }
    assert(Cap>=100);
    for (int K=0;K<4;++K) assert(Hex[K]==36 && Seat[K]==48);
}
// Собираем те же секции, что и SyncWheels. P35M для просмотра в Blender
// хранит крепёж в местных координатах диска до общего масштаба автомобиля.
void Join(FRefinedSection& Metal,const FRefinedSection& Pins,int Id,int Side,double Offset)
{
    const auto S=PosadkaWheelMount::Scale(Id,Side>0 ? 1 : 0);
    assert(S.Side==Side);
    const auto Start=std::uint32_t(Metal.Vertices.size());
    for (auto V:Pins.Vertices)
    {
        const double X=V.Normal[0]*Side/S.Radial,Y=V.Normal[1]*Side/S.Axial,Z=V.Normal[2]/S.Radial;
        const double L=std::hypot(X,Y,Z);
        V.Normal[0]=float(X/L); V.Normal[1]=float(Y/L); V.Normal[2]=float(Z/L);
        V.Position[0]*=float(Side*S.Radial);
        V.Position[1]=float(V.Position[1]*Side*S.Axial+Offset);
        V.Position[2]*=float(S.Radial);
        Metal.Vertices.push_back(V);
    }
    for (auto I:Pins.Indices) Metal.Indices.push_back(Start+I);
}

void CheckMounts()
{
    using namespace PosadkaWheelMount;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const bool FourBy114=Id==20 || Id==22,Niva=Id==9 || Id==17 || Id==18;
        const int Lugs=Niva ? 5 : 4;
        const double PCD=Niva ? 139.7 : FourBy114 ? 114.3 : Id==23 ? 100. : 98.;
        const double DIA=Niva ? 98. : FourBy114 ? 69.1 : Id==23 ? 56.6 : 58.6;
        const auto K=Family(Id);
        assert(For(K).Bore==DIA && For(K).Pitch==PCD && For(K).Lugs==Lugs);
        for (auto C:Covers)
        {
            FRefinedSection Pins;
            WheelTrim::RimHub::Build({Pins,1},0.,K,C);
            assert(Pins.Indices.size()%3==0 && Pins.Indices.size()<6000*3);
            for (std::size_t I=0;I<Pins.Indices.size();I+=3)
            {
                const auto At=[&](int J){return Pins.Vertices.at(Pins.Indices[I+J]);};
                const auto A=At(0),B=At(1),D=At(2);
                double U[3],V[3],N[3];
                for (int J=0;J<3;++J)
                {
                    U[J]=D.Position[J]-A.Position[J];
                    V[J]=B.Position[J]-A.Position[J];
                }
                for (int J=0;J<3;++J) N[J]=U[(J+1)%3]*V[(J+2)%3]-V[(J+1)%3]*U[(J+2)%3];
                const double L=std::hypot(N[0],N[1],N[2]);
                assert(L>1.e-6);
                for (auto Vertex:{A,B,D})
                {
                    const auto& P=Vertex.Normal;
                    assert(std::abs(std::hypot(P[0],P[1],P[2])-1.)<1.e-5);
                    assert(N[0]*P[0]+N[1]*P[1]+N[2]*P[2]>.7*L);
                }
            }
            for (int Side:{-1,1})
            {
                FRefinedSection Mounted;
                Join(Mounted,Pins,Id,Side,Side*3.2);
                int Heads[5]{};
                const double ScaleXZ=PosadkaLineup::WheelScale(Id);
                const double ScaleY=PosadkaLineup::WheelWidthScale(Id);
                for (auto& V:Mounted.Vertices)
                {
                    const double X=V.Position[0]*Side*ScaleXZ,Z=V.Position[2]*ScaleXZ;
                    const double H=(V.Position[1]*Side-3.2)*ScaleY;
                    if (std::abs(H-(Niva || FourBy114 ? 1.78 : 1.28))>.0001) continue;
                    for (int J=0;J<Lugs;++J)
                    {
                        const double A=WheelTrim::Builder::Circle*J/Lugs-.4;
                        const double R=std::hypot(X-PCD/20.*std::cos(A),Z-PCD/20.*std::sin(A));
                        if (std::abs(R-(Niva || FourBy114 ? 1.097 : .98))<.0001) ++Heads[J];
                    }
                }
                for (int J=0;J<5;++J) assert(Heads[J]==(J<Lugs ? 24 : 0));
            }
        }
    }
}
}

int main(int argc,char** argv)
{
    if (argc>4) return 2;
    const int Vehicle=argc==4 ? std::stoi(argv[3]) : 0;
    if (Vehicle<0 || Vehicle>=PosadkaLineup::Count) return 2;
    CheckMounts();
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
        Check(Base[2],Test,Side,I);
        if (I==14) CheckOrbit(Base[0],Test[0],D,Side);
        FRefinedSection Again;
        assert(WheelTrim::Prepare(Name,Test,Again) && Again.Vertices.empty());
        assert(OrbitRim::Prepare(Name,Test,Again) && Again.Vertices.empty());
        // Вариант командлета. В оболочке остаются вентиль и винты
        // кожуха, а геометрия ступицы и её глубина передаются отдельно.
        FRefinedSection Shell;
        WheelTrim::RimHub::Mount Socket;
        auto Split=Base;
        assert(WheelTrim::RimHub::Prepare(Name,Split,Shell,&Socket) && Socket.Split);
        assert(Shell.Indices.size()==Outer(Test[2]).size());
        assert(Split[2].NumIndices+1280*3==Base[2].NumIndices);
        FRefinedSection Pins;
        WheelTrim::RimHub::Build({Pins,1},0.,PosadkaWheelMount::Family(Vehicle),PosadkaWheelMount::Design(I));
        Join(Shell,Pins,Vehicle,Side,Socket.Offset);
        if (Vehicle==0)
        {
            assert(Shell.Indices==Hub.Indices && Shell.Vertices.size()==Hub.Vertices.size());
            for (std::size_t J=0;J<Shell.Vertices.size();++J)
                for (int Axis=0;Axis<3;++Axis)
                    assert(std::abs(Shell.Vertices[J].Position[Axis]-Hub.Vertices[J].Position[Axis])<.00001);
        }
        ++Count;
        const bool Selected=Single ? Target.filename()==Name+".p35" : ((D==2 && Side>0) || (!D && I==16));
        if (!Output.empty() && Selected)
        {
            std::ofstream Out(Output/(Name+".p35"),std::ios::binary);
            Parts[2]=Shell.View(1);
            const auto Assembly=Pack(Parts);
            Out.write(reinterpret_cast<const char*>(Assembly.data()),std::streamsize(Assembly.size()));
            assert(Out.good());
            ++Written;
        }
    }
    if (Single && Written!=1) return 2;
    std::cout<<"RimHub OK: "<<Count<<" rims, "<<Written<<" exported\n";
}
