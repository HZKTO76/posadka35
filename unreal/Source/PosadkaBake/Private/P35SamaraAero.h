// Съёмные спойлеры для седана 21099. Все размеры даны в см UE.
// Обе детали собираются на сформованной крышке, до деформации при ударе.
#pragma once
#include "P35Samara.h"

namespace PosadkaBake::SamaraAero
{
using Coachwork::Step;
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using Vintage::Point;

inline constexpr Finish Gasket{0x030405,.68f,.01f},Basecoat{0x0c0e10,.44f,.18f},
    Washer{0x272a2d,.39f,.63f},Zinc{0x656a6c,.32f,.82f},Socket{0x050607,.71f,.09f};
inline constexpr double LowSpan=58.5,HighSpan=64.,MountX=-196.5,MountY=47.25;

inline FVertex Surface(V3 P,double U,double V,const Finish* F=nullptr)
{
    FVertex Out{{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
    if (F) Vintage::FinishVertex(Out,*F);
    return Out;
}

struct Deck
{
    const FRefinedSection& Lid;
    bool Valid=true;
    double Height(double X,double Y)
    {
        const double Z=Samara::Support(Lid,X,Y);
        if (!(Z>84. && Z<101.)) Valid=false;
        return Z;
    }
};

// Нормаль на стыке двух концов замкнутого профиля вычисляется по обеим
// образующим. Вершины разделены, чтобы не разрывать UV внутри треугольника.
inline void Join(FRefinedSection& M,std::size_t A,std::size_t B)
{
    auto& P=M.Vertices[A].Normal;
    auto& Q=M.Vertices[B].Normal;
    const double L=std::hypot(P[0]+Q[0],P[1]+Q[1],P[2]+Q[2]);
    if (L<1.e-6) return;
    for (int I=0;I<3;++I) P[I]=Q[I]=float((P[I]+Q[I])/L);
}

// На обоих торцах оставляем отдельное ребро для блика. Шаг сетки по
// ширине уменьшается к скруглённым краям, особенно у законцовок крыла.
template<class Sample>
inline void Sweep(FRefinedSection& M,double Half,int Rows,Sample At,const Finish* F=nullptr)
{
    constexpr int Span=84;
    const auto First=M.Vertices.size();
    Vintage::Grid(M,Span,Rows,[&](double U,double V)
    {
        const double Y=Half*std::sin((U-.5)*std::numbers::pi);
        return Surface(At(Y,int(std::lround(V*Rows))),U,V,F);
    });
    for (int I=0;I<=Span;++I) Join(M,First+I,First+I+Rows*(Span+1));
    for (int S:{-1,1})
    {
        const auto End=First+(S>0 ? Span : 0);
        const auto Base=std::uint32_t(M.Vertices.size());
        const auto Add=[&](V3 P)
        {
            auto V=Surface(P,(P.X+212.)/25.,(P.Z-88.)/23.,F);
            V.Normal[1]=float(S);
            M.Vertices.push_back(V);
        };
        Add(At(S*Half,-1));
        for (int K=0;K<=Rows;++K)
        {
            Add(Point(M.Vertices[End+K*(Span+1)]));
            if (K) M.Indices.insert(M.Indices.end(),{Base,Base+K+(S<0),Base+K+(S>0)});
        }
    }
}

// Нижние сечения накладки и обе кромки ленты повторяют металл. Верх
// выходит в короткую отогнутую полку, прямая часть плавно сходит на нет.
inline void Lip(Deck& D,FRefinedSection& Paint,FRefinedSection& Trim)
{
    struct Slice {double X,Z;bool Seat;};
    constexpr Slice Shape[]={
        {-3.96,.17,true},{-2.86,.17,true},{-1.2,.17,true},{.6,.17,true},
        {2.1,.17,true},{3.9,.17,true},{5.04,.17,true},{5.39,.23,true},
        {5.53,.34,true},{5.47,.43,true},{5.12,.49,true},
        {4.35,.51,false},{2.94,.66,false},{1.23,.93,false},{-.51,1.28,false},
        {-2.14,1.73,false},{-3.7,2.23,false},{-4.6,2.49,false},{-5.19,2.56,false},
        {-5.54,2.47,false},{-5.74,2.27,false},{-5.79,1.96,false},
        {-5.58,1.24,false},{-5.24,.48,false},{-4.86,-.27,false},
        {-4.39,.69,true},{-4.27,.36,true},{-4.14,.22,true},{-3.96,.17,true}};
    constexpr Slice Tape[]={{-4.08,-.085,true},{-2.2,-.085,true},{.9,-.085,true},
        {3.,-.085,true},{5.19,-.085,true},{5.26,.031,true},{5.22,.147,true},
        {5.08,.215,true},{3.,.215,true},{.9,.215,true},{-2.2,.215,true},
        {-3.99,.215,true},{-4.13,.141,true},{-4.15,.018,true},{-4.08,-.085,true}};
    const auto At=[&](double Y,int I,bool Pad)
    {
        const double Q=Y/LowSpan,Tip=Step(53.,LowSpan,std::abs(Y));
        const double W=1.-.15*Q*Q-.27*Tip-.20*Step(LowSpan-1.,LowSpan,std::abs(Y));
        const double C=-198.43+2.22*Q*Q+.53*Tip,H=1.-.22*Q*Q-.54*Tip;
        const Slice R=I<0 ? Slice{.8,Pad ? .066 : .51,true} : Pad ? Tape[I] : Shape[I];
        const double X=C+R.X*W;
        const double Z=R.Seat ? D.Height(X,Y)+R.Z :
            D.Height(C+5.12*W,Y)+R.Z*H+.49*(1.-H);
        return V3{X,Y,Z};
    };
    Sweep(Paint,LowSpan,int(std::size(Shape))-1,[&](double Y,int I){return At(Y,I,false);});
    Sweep(Trim,LowSpan-.16,int(std::size(Tape))-1,[&](double Y,int I){return At(Y,I,true);},&Gasket);
}

// Поперечный профиль крыла от скруглённой задней кромки, по нижней
// поверхности до носка и обратно. Тот же профиль задаёт высоту стоек.
struct Section { double X,Z; };
inline constexpr Section Foil[]={
    {-8.33,.74},{-8.21,.48},{-7.82,.24},{-6.84,-.04},{-5.1,-.49},
    {-3.3,-.89},{-1.4,-1.22},{.5,-1.45},{2.2,-1.52},{3.8,-1.51},
    {5.32,-1.38},{6.51,-1.19},{7.43,-.92},{8.05,-.53},{8.37,-.16},
    {8.45,.19},{8.34,.55},{8.06,.85},{7.33,1.18},{6.35,1.42},
    {4.82,1.58},{3.06,1.61},{1.22,1.57},{-.85,1.54},{-2.97,1.61},
    {-4.85,1.76},{-6.59,1.99},{-7.48,2.09},{-7.93,2.01},{-8.21,1.76},
    {-8.34,1.32},{-8.33,.74}};

inline V3 Wing(double Y,Section R)
{
    const double Q=Y/HighSpan,T=Step(HighSpan-8.6,HighSpan,std::abs(Y));
    const double Radius=Step(HighSpan-.89,HighSpan,std::abs(Y));
    const double X=-200.94+2.84*Q*Q+.65*T;
    const double H=104.53-1.36*Q*Q-.62*T;
    return {X+R.X*(1.-.123*Q*Q-.15*T-.10*Radius),Y,
            H+R.Z*(1.-.14*Q*Q-.18*T-.31*Radius)};
}
inline double Under(double X,double Y)
{
    auto A=Wing(Y,Foil[0]);
    for (std::size_t K=1;K<std::size(Foil);++K)
    {
        const auto B=Wing(Y,Foil[K]);
        if (B.X>=X) return std::lerp(A.Z,B.Z,(X-A.X)/(B.X-A.X));
        A=B;
    }
    return A.Z;
}

// Замкнутый контур поперёк ножки. Радиусы уплотнителя, пятки и
// верхней площадки независимы. Сырой зазор выбирается по треугольникам.
template<class Sample>
inline void Collar(FRefinedSection& M,int Count,int Rows,Sample At)
{
    const auto First=M.Vertices.size();
    Vintage::Grid(M,Count,Rows,[&](double U,double V)
    {
        const double A=2.*std::numbers::pi*U;
        return At(std::cos(A),std::sin(A),int(std::lround(Rows*V)),U,V);
    });
    for (int K=0;K<=Rows;++K)
    {
        const auto Start=First+K*(Count+1);
        Join(M,Start,Start+Count);
    }
}

inline void Bolt(Deck& D,FRefinedSection& Trim,double X,double Y)
{
    // Ось винта перпендикулярна металлу под шайбой. Ближняя к борту
    // гайка сидит на скате, который круче средней части крышки.
    const double DX=D.Height(X+.5,Y)-D.Height(X-.5,Y);
    const double DY=D.Height(X,Y+.5)-D.Height(X,Y-.5);
    const double L=std::hypot(1.,DX,DY),Rim=std::hypot(1.,DX);
    const V3 N{-DX/L,-DY/L,1./L},T{1./Rim,0.,DX/Rim},B=N.Cross(T);
    const double Z=D.Height(X,Y)+.72;
    struct Cut {double R,H;bool Hex;Finish F;};
    constexpr Cut Body[]={{.753,-.225,false,Washer},{.765,.081,false,Washer},
        {.71,.132,false,Washer},{.611,.132,false,Washer},{.484,.181,true,Zinc},
        {.484,.439,true,Zinc},{.449,.482,true,Zinc},{.259,.482,false,Zinc},
        {.193,.444,true,Socket},{.193,.286,true,Socket},{.006,.286,false,Socket}};
    Collar(Trim,24,int(std::size(Body))-1,[&](double C,double S,int I,double U,double V)
    {
        const auto& R=Body[I];
        const double Phi=std::remainder(2.*std::numbers::pi*U,std::numbers::pi/3.);
        const double A=R.Hex ? R.R/std::cos(Phi) : R.R;
        return Surface({X+A*(C*T.X+S*B.X)+R.H*N.X,Y+A*S*B.Y+R.H*N.Y,
                        Z+A*(C*T.Z+S*B.Z)+R.H*N.Z},U,V,&R.F);
    });
}

inline void Stand(int S,Deck& D,FRefinedSection& Paint,FRefinedSection& Trim)
{
    struct Foot {double Length,Width,Height;Finish Material;};
    constexpr Foot Shoe[]={{7.7,2.72,-.08,Gasket},{7.83,2.86,.041,Gasket},
        {7.8,2.83,.183,Gasket},{7.68,2.73,.252,Gasket},{7.52,2.58,.26,Basecoat},
        {7.49,2.57,.54,Basecoat},{7.38,2.49,.67,Basecoat},{7.17,2.32,.72,Basecoat},
        {5.33,1.99,.72,Basecoat},{3.5,1.5,.72,Basecoat}};
    Collar(Trim,36,int(std::size(Shoe))-1,[&](double A,double B,int I,double U,double V)
    {
        const auto& R=Shoe[I];
        const double X=MountX+R.Length*A,Y=S*MountY+R.Width*B;
        return Surface({X,Y,D.Height(X,Y)+R.Height},U,V,&R.Material);
    });
    for (int K:{-1,1}) Bolt(D,Trim,MountX+K*6.25,S*MountY);

    struct Rise {double Length,Width,Lean,T;};
    constexpr Rise Post[]={{5.41,2.28,0.,0.},{5.34,2.21,.04,.024},
        {5.10,2.05,.14,.062},{4.74,1.76,.35,.14},{4.2,1.52,.83,.275},
        {3.78,1.32,1.58,.49},{3.77,1.35,2.41,.725},{4.04,1.5,2.87,.86},
        {4.41,1.78,3.14,.932},{4.9,2.01,3.28,.978},{5.03,2.07,3.30,1.}};
    Collar(Paint,36,int(std::size(Post))-1,[&](double A,double B,int I,double U,double V)
    {
        const auto& R=Post[I];
        const double X=MountX-R.Lean+A*R.Length,Y=S*(MountY+1.28*R.T)+B*R.Width;
        // Отметку седла берём по соответствующей точке нижней пятки.
        const double Z0=D.Height(MountX+Post[0].Length*A,S*MountY+B*Post[0].Width)+.635;
        const double Z1=Under(MountX-3.3+5.03*A,S*(MountY+1.28)+2.07*B)-.14;
        return Surface({X,Y,std::lerp(Z0,Z1,R.T)},U,V);
    });
    constexpr Foot Cap[]={{4.91,1.98,-.22,Basecoat},{5.11,2.14,-.16,Gasket},
        {5.18,2.19,-.062,Gasket},{5.16,2.18,.084,Gasket}};
    Collar(Trim,36,int(std::size(Cap))-1,[&](double A,double B,int I,double U,double V)
    {
        const auto& R=Cap[I];
        const double X=MountX-3.30+A*R.Length,Y=S*(MountY+1.28)+R.Width*B;
        return Surface({X,Y,Under(X,Y)+R.Height},U,V,&R.Material);
    });
}

inline bool Build(int Style,FRefinedSection& Skin,FRefinedSection& Trim)
{
    if (Style<1 || Style>2 || Skin.Indices.empty() || Skin.Indices.size()%3) return false;
    for (const auto I:Skin.Indices) if (I>=Skin.Vertices.size()) return false;
    Deck D{Skin};
    FRefinedSection Cover,Fittings;
    if (Style==1) Lip(D,Cover,Fittings);
    else
    {
        Sweep(Cover,HighSpan,int(std::size(Foil))-1,[](double Y,int I)
            {return Wing(Y,I<0 ? Section{0.,.38} : Foil[I]);});
        for (int S:{-1,1}) Stand(S,D,Cover,Fittings);
    }
    if (!D.Valid) return false;
    const auto Add=[](FRefinedSection& M,const FRefinedSection& Detail)
    {
        const auto Start=std::uint32_t(M.Vertices.size());
        M.Vertices.insert(M.Vertices.end(),Detail.Vertices.begin(),Detail.Vertices.end());
        for (const auto I:Detail.Indices) M.Indices.push_back(I+Start);
    };
    Add(Skin,Cover);
    Add(Trim,Fittings);
    return true;
}
}
