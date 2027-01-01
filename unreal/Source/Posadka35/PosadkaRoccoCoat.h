// Рокко. Замкнутые сечения с общей нормалью по обе стороны шва, подшёрсток
// и остевой волос. Детерминированная укладка при создании статических секций.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaRocco::Dog::Coat
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
using Index=Mesh::Index;
constexpr Finish Sable{0x080706,.94f,0.f},Soot{0x040405,.91f,0.f},Ochre{0x824116,.92f,0.f},
    Straw{0xb67438,.96f,0.f},Rust{0x411905,.95f,0.f},Bone{0xcba775,.4f,0.f},
    LipSkin{0x080507,.53f,0.f},Mouth{0x0c0305,.61f,0.f},Tongue{0x712427,.37f,0.f};

inline double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline Point Offset(Point A,Point B,double D){return Plus(A,Scale(B,D));}
inline double Blend(double A,double B,double T)
{
    const auto K=std::clamp((T-A)/(B-A),0.,1.);
    return K*K*(3.-2.*K);
}
inline double Sq(double T){return T*T;}
inline Finish Mix(Finish A,Finish B,double U)
{
    const auto Channel=[=](int I)
    {
        const double X=(A.RGB>>I)&255u,Y=(B.RGB>>I)&255u;
        return unsigned(std::clamp(X+(Y-X)*U+.5,0.,255.))<<I;
    };
    return {Channel(16)|Channel(8)|Channel(0),A.Rough+float(U)*(B.Rough-A.Rough),A.Metal};
}
inline Finish Tone(Finish F,double U){return Mix({0,F.Rough,F.Metal},F,U);}

struct Seed
{
    std::uint32_t State;
    double Next()
    {
        State=1664525u*State+1013904223u;
        return (State>>8)/16777216.;
    }
};
struct Groom
{
    Point Direction{};
    double Length=0.,Density=0.;
};

inline Point Position(const Mesh& M,Index I)
{
    const auto& P=M.Vertices[I].Position;
    return {P[0],P[1],P[2]};
}
inline Point Normal(const Mesh& M,Index I)
{
    const auto& P=M.Vertices[I].Normal;
    return {P[0],P[1],P[2]};
}

// Ряд замкнут по азимуту. Касательные вычисляются с учётом изгиба оси,
// разницы радиусов и сдвига соседних сечений. Для колец замыкаем обе оси.
template<class Shape,class Paint>
inline void Skin(Mesh& M,int Around,int Steps,Shape Profile,Paint Dye,Groom Hair={},bool Ring=false)
{
    const Index Start=Index(M.Vertices.size());
    const auto Id=[=](int I,int J)
    {
        I=Ring ? (I+Steps)%Steps:std::clamp(I,0,Steps);
        return Start+Index(Around*I+(J+Around)%Around);
    };
    const auto P=[&](int I,int J){return Position(M,Id(I,J));};
    const int Rows=Steps+!Ring;
    Seed Grain{2195411u+Start};
    for (int I=0;I<Rows;++I) for (int J=0;J<Around;++J)
    {
        const double A=2.*Pi*J/Around;
        const auto V=Profile(double(I)/Steps,std::cos(A),std::sin(A));
        const auto F=Dye(V);
        M.Add(V,{},Hair.Length>0. ? Tone(F,.88+.22*Grain.Next()):F);
    }
    for (int I=0;I<Rows;++I) for (int J=0;J<Around;++J)
    {
        const auto Across=Minus(P(I,J+1),P(I,J-1)),Along=Minus(P(I+1,J),P(I-1,J));
        const auto N=Unit(Cross(Across,Along));
        const auto A=Id(I,J),B=Id(I,J+1),C=Id(I+1,J),D=Id(I+1,J+1);
        auto& V=M.Vertices[A];
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
        if (I<Steps) M.Indices.insert(M.Indices.end(),{A,D,B,A,C,D});
    }
    if (!Ring) for (int I:{0,Steps})
    {
        Point Centre{};
        for (int J=0;J<Around;++J) Centre=Plus(Centre,P(I,J));
        Centre=Scale(Centre,1./Around);
        auto N=Unit(Cross(Minus(P(I,0),Centre),Minus(P(I,Around/4),Centre)));
        if (I==0) N=Scale(N,-1.);
        const auto Tip=Index(M.Vertices.size());
        M.Add(Centre,N,Dye(Centre));
        for (int J=0;J<Around;++J)
        {
            const auto A=Id(I,J),B=Id(I,J+1);
            M.Indices.insert(M.Indices.end(),{Tip,I ? B:A,I ? A:B});
        }
    }
    if (Hair.Length<=0.) return;
    // Раздвигаем корни в обеих координатах. Вектор роста проецируется
    // на локальную касательную, поэтому ость облегает и бока, и загривок.
    for (int I=1;I<Steps-1;++I) for (int J=0;J<Around;++J)
    {
        const double Count=Hair.Density+Grain.Next();
        for (int K=1;K<=Count;++K)
        {
            const auto A=P(I,J),N=Normal(M,Id(I,J));
            Point Root=Offset(Offset(A,Minus(P(I+1,J),A),Grain.Next()*.86),
                              Minus(P(I,J+1),A),Grain.Next()*.86);
            Point T=Offset(Hair.Direction,N,-Dot(N,Hair.Direction));
            const double D=Dot(T,T);
            if (D<.038) continue;
            T=Scale(T,1./std::sqrt(D));
            const auto Side=Cross(N,T);
            const double L=Hair.Length*(.41+.67*Grain.Next()),Width=.034+.051*L;
            Root=Offset(Root,N,-.018*L);
            const auto Tip=Offset(Offset(Offset(Root,T,L),Side,(Grain.Next()-.5)*L*.38),
                                  N,L*(.095+.132*Grain.Next()));
            const auto F=Tone(Dye(Root),.67+.68*Grain.Next());
            const auto H=Unit(Offset(N,T,-.13));
            const auto Base=Index(M.Vertices.size());
            M.Add(Offset(Root,Side,-Width),Unit(Offset(H,Side,-.21)),F);
            M.Add(Offset(Root,Side,Width),Unit(Offset(H,Side,.21)),F);
            M.Add(Tip,H,Tone(F,.79+.67*Grain.Next()));
            M.Indices.insert(M.Indices.end(),{Base,Base+1,Base+2});
        }
    }
}

struct Station
{
    double X,Z,Width,Height,Angle=0.,Drift=0.;
};
inline Station Sample(std::initializer_list<Station> Form,double T)
{
    const int Last=int(Form.size())-1;
    const int I=std::min(Last-1,int(T*Last));
    const auto* B=Form.begin()+I;
    const auto& A=B[I ? -1:0];
    const auto& D=B[I+2<=Last ? 2:1];
    const double U=T*Last-I;
    const auto Curve=[&](double Station::*Field)
    {
        const double P=A.*Field,Q=B[0].*Field,R=B[1].*Field,S=D.*Field;
        return Q+.5*U*((R-P)+U*((2.*P-5.*Q+4.*R-S)+U*(3.*Q-3.*R+S-P)));
    };
    return {Curve(&Station::X),Curve(&Station::Z),Curve(&Station::Width),
            Curve(&Station::Height),Curve(&Station::Angle),Curve(&Station::Drift)};
}
inline Point Contour(Station V,double Y,double C,double S)
{
    const double A=Pi/180.*V.Angle;
    return {V.X-std::sin(A)*V.Height*S,Y+V.Drift+V.Width*C,V.Z+std::cos(A)*V.Height*S};
}

template<class Paint>
inline void Loft(Mesh& M,double Y,int Sides,int Detail,std::initializer_list<Station> Form,
                 Paint Dye,Groom Hair={})
{
    Skin(M,Sides,(int(Form.size())-1)*Detail,[=](double T,double C,double S)
        {return Contour(Sample(Form,T),Y,C,S);},Dye,Hair);
}

inline auto Plain(Finish F){return [F](Point){return F;};}
inline void Oval(Mesh& M,Point At,Point R,Finish F,int Sides=20,int Rows=10)
{
    Skin(M,Sides,Rows,[=](double T,double C,double S){
        const double A=(T-.5)*(Pi-.072),W=std::cos(A);
        return Plus(At,{R.X*std::sin(A),R.Y*C*W,R.Z*S*W});
    },Plain(F));
}
}
