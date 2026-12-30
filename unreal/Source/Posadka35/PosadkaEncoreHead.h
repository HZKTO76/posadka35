// Утюг. Ободок, плюш и проводные вкладыши в сантиметрах UE, до поворота головы.
#pragma once
#include "PosadkaHandset.h"
#include <algorithm>
#include <iterator>

namespace PosadkaEncore
{
namespace Crown
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Finish;
using Id=Mesh::Index;
constexpr double Tau=2*std::numbers::pi;
constexpr Finish Cloth{0xe1dfdc,.85f,0},Thread{0xf1eee8,.79f,0},Seam{0xb6aead,.78f,0},
    Ceramic{0xf6f4ef,.17f,0},Lead{0xdadad6,.42f,0},Rubber{0xb1b4b0,.61f,0},
    MeshDark{0x201e19,.55f,.21f},Lining{0xdf7a94,.8f,0},Blush{0xf5a1ad,.84f,0};

struct V
{
    double X,Y,Z;
    V operator+(V A) const {return {X+A.X,Y+A.Y,Z+A.Z};}
    V operator-(V A) const {return {X-A.X,Y-A.Y,Z-A.Z};}
    V operator*(double W) const {return {X*W,Y*W,Z*W};}
    V Cross(V A) const {return {Y*A.Z-Z*A.Y,Z*A.X-X*A.Z,X*A.Y-Y*A.X};}
    double Dot(V A) const {return X*A.X+Y*A.Y+Z*A.Z;}
    V Unit() const {return *this*(1./std::sqrt(std::max(Dot(*this),1.e-24)));}
    PosadkaStory::Handset::Point Point() const {return {X,Y,Z};}
};
struct Sample {V P; Finish F;};
template<class Shape>
void Loft(Mesh& M,int Steps,int Rows,Shape At)
{
    const Id Base=Id(M.Vertices.size());
    V Start{},End{};
    for (int J=0;J<Rows;++J)
    {
        for (int I=0;I<Steps;++I)
        {
            const auto S=At(I,J);
            M.Add(S.P.Point(),{},S.F);
            if (J==0) Start=Start+S.P;
            if (J==Rows-1) End=End+S.P;
        }
    }
    Start=Start*(1./Steps);
    End=End*(1./Steps);
    const Id Cap=Id(M.Vertices.size());
    M.Add(Start.Point(),{},At(0,0).F);
    M.Add(End.Point(),{},At(0,Rows-1).F);
    const bool Reverse=(At(0,0).P-Start).Cross(At(1,0).P-Start).Dot(End-Start)>0;
    const auto Triangle=[&](Id A,Id B,Id C)
    {
        if (Reverse) std::swap(B,C);
        M.Indices.insert(M.Indices.end(),{A,B,C});
    };
    for (int I=0;I<Steps;++I)
    {
        Id A=Base+I,B=Base+(I+1)%Steps;
        Triangle(Cap,B,A);
        for (int J=1;J<Rows;++J)
        {
            Triangle(A,B,B+Steps);
            Triangle(A,B+Steps,A+Steps);
            A+=Steps; B+=Steps;
        }
        Triangle(Cap+1,A,B);
    }
}

inline void Normals(Mesh& M)
{
    const auto Point=[&](Id I)
    {
        const auto& P=M.Vertices[I].Position;
        return V{P[0],P[1],P[2]};
    };
    std::vector<V> N(M.Vertices.size(),V{});
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const Id A=M.Indices[I],B=M.Indices[I+1],C=M.Indices[I+2];
        const V D=(Point(C)-Point(A)).Cross(Point(B)-Point(A)).Unit();
        for (auto J:{A,B,C}) N[J]=N[J]+D;
    }
    for (std::size_t I=0;I<N.size();++I)
    {
        const V D=N[I].Unit();
        auto& Out=M.Vertices[I].Normal;
        Out[0]=float(D.X);Out[1]=float(D.Y);Out[2]=float(D.Z);
    }
}

// Сечение P35H в наклонной плоскости над висками, через каждые восемь градусов.
inline double Radius(double Angle)
{
    constexpr double R[]={7.98,7.91,7.85,7.76,7.70,7.57,7.48,7.39,7.34,7.3,7.26,7.25,7.26,7.33};
    const double K=std::min(13.,std::abs(Angle)*45/Tau);
    const int I=std::min(12,int(K));
    return R[I]+(R[I+1]-R[I])*(K-I);
}

inline V Arch(double Angle,double Forward,double Height)
{
    const double R=Radius(Angle)-.265*Forward+Height;
    const double Z=R*std::cos(Angle);
    return {8.7+.135*Z+Forward,R*std::sin(Angle),168+Z};
}

inline void Band(Mesh& M)
{
    // Двойная тканевая кромка вдоль закруглённой пружины.
    for (int Border:{0,-1,1})
    {
        const int Count=Border ? 8:24;
        Loft(M,Count,105,[&](int I,int J)
        {
            const double T=(J-52)*Tau/180,C=std::cos(Tau*I/Count),S=std::sin(Tau*I/Count);
            if (Border) return Sample{Arch(T,.58*Border+.049*C,.57+.051*S),Thread};
            auto Flat=[](double X){return std::copysign(std::sqrt(std::abs(X)),X);};
            return Sample{Arch(T,.74*Flat(C),.365+.249*Flat(S)),I>=14 && I<=21 ? Seam:Cloth};
        });
    }
}

struct Random
{
    std::uint32_t State;
    double Next()
    {
        State=1664525u*State+1013904223u;
        return (State>>8)/16777216.;
    }
};

inline V Border(double T)
{
    // Округлая выкройка без острого излома на конце уха.
    constexpr V Points[]={{-4.0,.63,0},{-3.55,2.21,0},{-2.35,4.59,0},{-.83,6.86,0},
         {.49,8.03,0},{1.22,8.06,0},{1.89,7.39,0},{3.07,4.94,0},{3.89,1.81,0},
         {3.79,.49,0},{2.2,.29,0},{-.11,.26,0},{-2.72,.29,0}};
    constexpr int N=13;
    const int I=int(T*N);
    const double A=T*N-I;
    const V B=Points[I%N],C=Points[(I+1)%N],D=Points[(I+2)%N],E=Points[(I+N-1)%N];
    return B+(C-E)*(.5*A)+(E*2-B*5+C*4-D)*(.5*A*A)+(B*3-C*3+D-E)*(.5*A*A*A);
}

inline void Plush(Mesh& M,int Side)
{
    const auto Map=[=](V P,double Depth)
    {
        const double Theta=Side*(.676+P.X/8.55);
        return Arch(Theta,Depth-.135*P.Y,P.Y);
    };
    struct Layer {double R,D; Finish Surface;};
    constexpr Layer Levels[]={{.09,-.968,Cloth},{.47,-.91,Cloth},{.8,-.77,Cloth},{.94,-.57,Cloth},
         {1,-.22,Thread},{1,.33,Cloth},{.966,.73,Thread},{.888,.91,Thread},
         {.769,.82,Cloth},{.69,.58,Blush},{.621,.42,Lining},{.39,.275,Lining},{.09,.22,Blush}};
    const V Centre{.3,3.43,0};
    constexpr int Steps=91;
    Loft(M,Steps,int(std::size(Levels)),[&](int I,int J)
    {
        const auto L=Levels[J];
        return Sample{Map(Centre+(Border(double(I)/Steps)-Centre)*L.R,L.D),L.Surface};
    });
    // Пучки вшиты в подкладку и внешний валик. Внутри ворс короче.
    Random R{Side>0 ? 316u:710u};
    for (int K=0;K<1150;++K)
    {
        const double T=R.Next();
        const auto Edge=Border(T);
        const bool Pink=K<139;
        const int J=Pink ? 9+int(3*R.Next()):K<380 ? 2+int(3*R.Next()):4+int(5*R.Next());
        const double Alpha=R.Next();
        const auto A=Levels[J],B=Levels[J+1];
        const double Scale=A.R+(B.R-A.R)*Alpha,Depth=A.D+(B.D-A.D)*Alpha;
        const V P=Centre+(Edge-Centre)*Scale;
        if (P.Y<.78) continue;
        const V Root=Map(P,Depth);
        const V Tangent=(Map(Border(T+.001),Depth)-Map(Border(T+.999),Depth)).Unit();
        const V Face=((Map(Edge,Depth)-Map(Centre,Depth)).Unit()*(B.D-A.D)+V{A.R-B.R,0,0}*4).Unit();
        const double Drift=R.Next()-.52;
        const double Comb=R.Next()-.5;
        const V D=(Face*.72+Tangent*Comb+V{.05,Side*Drift,.6}).Unit();
        const V U=D.Cross(std::abs(D.X)<.8 ? V{1,0,0}:V{0,0,1}).Unit(),W=D.Cross(U);
        const double Length=(Pink ? .30:.79)*(.45+.65*R.Next()),Width=(Pink ? .045:.073)*(.6+.72*R.Next());
        const Finish F=Pink ? (R.Next()<.48 ? Lining:Blush):(R.Next()<.4 ? Cloth:Thread);
        Loft(M,4,2,[&](int I,int Row)
        {
            const V Rake=U*std::cos(I*Tau/4)+W*(.6*std::sin(I*Tau/4));
            return Sample{Root+D*(Row ? Length:-.12)+Rake*(Row ? .012:Width),F};
        });
    }
}

inline void Bud(Mesh& M,int S)
{
    auto Bulb=[&](V Centre,V Size,Finish F)
    {
        Loft(M,24,14,[&](int I,int J)
        {
            const double A=I*Tau/24,B=(J-6.5)*Tau/28;
            return Sample{Centre+V{Size.X*std::cos(A)*std::cos(B),Size.Y*std::sin(A)*std::cos(B),Size.Z*std::sin(B)},F};
        });
    };
    Bulb({6.67,S*7.24,163.13},{.81,.69,.85},Ceramic);
    Bulb({6.97,S*7.826,163.15},{.217,.052,.078},MeshDark);
    Bulb({7.23,S*7.47,163.35},{.08,.21,.086},Rubber);
    Loft(M,24,8,[&](int I,int J)
    {
        constexpr double Z[]={160.07,160.09,160.26,160.27,160.44,162.59,162.76,162.86};
        constexpr double RadiusStem[]={.135,.161,.171,.185,.20,.237,.242,.16};
        const double A=I*Tau/24;
        return Sample{{6.99+RadiusStem[J]*std::cos(A),S*7.64+RadiusStem[J]*std::sin(A),Z[J]},J<=2 ? Rubber:Ceramic};
    });
}

inline void Cable(Mesh& M,int S)
{
    Loft(M,10,32,[&](int I,int J)
    {
        const double A=Tau*I/10,T=J/31.;
        const V P{6.99+T*T*(4.8-1.79*T),S*(7.64+.44*std::sin(T*3.63)+.0665*T*T),160.16-8.16*T};
        return Sample{P+V{.072*std::cos(A),.072*std::sin(A),0},Lead};
    });
}
}

inline PosadkaStory::Handset::Mesh Headwear()
{
    PosadkaStory::Handset::Mesh M;
    Crown::Band(M);
    for (int S:{-1,1})
    {
        Crown::Plush(M,S);
        Crown::Bud(M,S);
    }
    Crown::Normals(M);
    return M;
}
}
