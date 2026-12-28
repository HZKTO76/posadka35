// Ветровое стекло и задние проёмы ВАЗ-2110 и 2112 после формовки.
#pragma once
#include "P35TenBoot.h"
#include "P35HeatedGlass.h"

namespace PosadkaBake::TenWindow
{
using Coachwork::Step;
using Coachwork::V3;
using Vintage::Grid;
using Vintage::Point;

inline bool Tube(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double U=V.UV[0],T=V.UV[1];
    const auto Exact=[](double A){return std::abs(A-std::round(A))<.0005;};
    // Последние шесть пролётов водостока. Последний из них уходит
    // в боковину и в исходной модели разбит на 16 частей.
    return X< -89.74 && X> -153. && std::abs(Y)>53.99 && std::abs(Y)<72. &&
        Z>93.45 && U>.57141 && Exact(U*224.) && Exact(T*192.) &&
        (U>.92856 || (Exact(U*14.) && Exact(T*12.)));
}

inline bool Stamp(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double U=10.*V.UV[0],T=16.*V.UV[1];
    return X< -77. && X> -144. && Z>94. && Z<134.5 && std::abs(Y)>52. && std::abs(Y)<74. &&
        std::abs(U-std::round(U))<.0001 && std::abs(T-std::round(T))<.0001;
}

inline bool Back(const FVertex& V)
{
    return V.Position[0]<-68.f && V.Normal[0]<-.3f && std::abs(V.Normal[1])<.5f;
}

inline V3 Windscreen(double U,double V)
{
    const double R=1.-2.*U,Q=R*R;
    const double C=30.70+78.49*V-5.53*V*V+1.96*V*(1.-V)*(2.*V-1.);
    const double Width=55.24+16.08*V;
    const double Bow=4.65+5.21*Step(.145,.92,V);
    return {C-Bow*Q*(.61+.39*Q),R*Width,131.75-35.64*V-.43*Q*Q+.23*V*(1.-V)};
}

inline V3 Rear(bool Hatch,double U,double V)
{
    const double R=1.-2.*U,Q=R*R;
    const double Header=(Hatch ? 123.06 : 89.06)+3.9*Q+1.1*Q*Q;
    const double Sill=Hatch ? 180.07-1.79*Q : 147.14-2.78*Q;
    const double High=(Hatch ? 137.82 : 133.08)-1.15*Q-1.2*Q*Q;
    const double Low=(Hatch ? 102.18 : 102.04)+.5*Q;
    return {-std::lerp(Header,Sill,V)-4.*V*(1.-V)*(1.19-1.19*Q),
        R*std::lerp(55.24,69.50,V),std::lerp(High,Low,V)+.56*V*(1.-V)};
}

inline FVertex Glass(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
}

inline void Screen(bool Hatch,FRefinedSection& Window,FRefinedSection& Trim)
{
    Grid(Window,80,42,[&](double U,double V){return Glass(Rear(Hatch,U,V),U,V);},true);
    // Подогрев, керамика и щётка повторяют кривизну стекла до самых краёв.
    HeatedGlass::Sheet Pane;
    if (Hatch) Pane.Surface=[](double U,double V){return Rear(true,U,V);};
    else Pane.Surface=[](double U,double V){return Rear(false,U,V);};
    Pane.Dress(Trim,Hatch,2002);

    // Сплошная завальцовка у стоек и под нижним торцом. Уплотнитель
    // остаётся на пятой двери хетчбэка вместе со стеклом.
    struct Edge {double W,H;};
    constexpr Edge Lip[]={{-.52,.125},{-.34,.195},{-.12,.245},{.21,.25},
        {.55,.19},{.78,.055},{.91,-.36},{1.31,-.75},{2.72,-1.32}};
    for (int K=0;K<4;++K)
        Grid(Trim,K%2 ? 42 : 80,int(std::size(Lip))-1,[&](double T,double V)
        {
            const auto E=Lip[std::lround(V*(std::size(Lip)-1))];
            const double A=-E.W/120.,B=-E.W/63.;
            const double U=K==0 ? std::lerp(A,1.-A,T) : K==1 ? 1.-A : K==2 ? std::lerp(1.-A,A,T) : A;
            const double J=K==0 ? B : K==1 ? std::lerp(B,1.-B,T) : K==2 ? 1.-B : std::lerp(1.-B,B,T);
            return Pane.At(U,J,E.H,E.H<.13 ? Vintage::Black : Coachwork::FrontTrim::Finish{0x0a0c0e,.46f,.04f});
        });
}

// Сечение от кромки крыши до полки крышки. Каждая дуга поперёк
// стойки плавно расширяется на стыке с задним крылом.
struct Row {double D,Y,Z,RX,RY,RZ;};
inline bool Pillars(bool Hatch,FRefinedSection& Paint,bool Priora=false)
{
    constexpr Row Sedan[]={
        {89.87,56.10,133.18,.00,1.94,2.54},{94.71,56.53,132.68,.39,2.12,2.69},
        {99.18,57.51,130.71,1.26,2.24,2.46},{104.38,59.66,126.39,2.11,2.28,2.18},
        {110.32,62.27,121.37,2.83,2.23,2.11},{116.48,64.78,116.32,3.87,2.26,2.04},
        {122.93,67.04,111.11,5.28,2.45,2.12},{129.28,69.37,106.48,6.93,2.87,2.37},
        {134.16,71.06,102.91,8.54,3.23,2.41},{138.74,71.83,99.21,9.38,3.26,2.34},
        {141.27,71.58,95.57,9.15,2.62,1.32}};
    // Единая боковина 2170. Нижний заворот стойки идёт в плечо
    // крыла и расширяется в сторону задней двери под форточкой.
    constexpr Row Early2170[]={
        {89.87,56.10,133.18,.00,1.94,2.54},{94.56,56.49,132.58,.46,2.14,2.64},
        {99.11,57.62,130.47,1.42,2.32,2.38},{104.13,59.68,126.54,2.25,2.35,2.3},
        {109.85,62.02,121.81,3.17,2.44,2.17},{115.66,64.62,116.67,4.31,2.62,2.08},
        {121.76,66.98,111.8,5.98,2.97,2.12},{127.37,69.15,107.04,8.11,3.39,2.32},
        {131.33,70.69,103.27,10.83,4.02,2.51},{134.02,71.43,99.55,13.2,4.36,2.42},
        {136.39,71.37,94.52,14.14,4.59,1.23}};
    static_assert(std::size(Early2170)==std::size(Sedan));
    constexpr Row Hatchback[]={
        {123.17,56.10,137.73,.00,1.94,2.54},{128.39,56.35,137.37,.31,2.02,2.53},
        {133.42,57.18,135.72,1.02,2.18,2.41},{139.05,58.97,131.98,1.23,2.27,2.02},
        {145.23,61.12,127.13,1.38,2.18,1.94},{151.68,63.18,122.05,1.47,2.14,1.95},
        {158.44,65.17,116.93,1.59,2.14,1.98},{164.75,67.32,111.73,1.76,2.28,2.14},
        {170.29,69.37,106.79,2.04,2.66,2.28},{174.53,70.98,102.65,2.68,3.07,2.23},
        {177.95,71.13,98.12,3.24,3.07,1.86}};
    static_assert(std::size(Sedan)==std::size(Hatchback));
    constexpr int N=int(std::size(Sedan))-1;
    const auto* Table=Hatch ? Hatchback : Priora ? Early2170 : Sedan;
    for (int S:{-1,1})
    {
        V3 Cap[12]{},Axis[12]{};
        for (const auto& V:Paint.Vertices)
        {
            const auto P=Point(V);
            if (P.X> -80. || P.Z<130. || P.Y*S<53. || std::abs(7.*V.UV[0]-4.)>.00001) continue;
            // Правый и левый водосток обходятся в противоположных направлениях.
            const int J=(12+S*int(std::lround(12.*V.UV[1])))%12;
            Cap[J]=P;
            Axis[J]={V.Normal[0],V.Normal[1],V.Normal[2]};
        }
        for (const auto& P:Cap) if (P.Z<130.) return false;
        auto Station=[&](int I,int K)
        {
            if (!I) return Cap[K];
            const auto Q=Table[I];
            const double Angle=std::numbers::pi*(2.*K/12.+.355);
            const double A=std::cos(Angle),B=std::sin(Angle);
            return V3{-Q.D-Q.RX*B,S*(Q.Y+Q.RY*A),Q.Z+Q.RZ*B};
        };
        const auto First=Paint.Vertices.size();
        Grid(Paint,60,24,[&](double U,double V)
        {
            const double T=U*N,W=24.*V;
            const int I=std::min(int(T),N-1),K=int(std::lround(W))/2%12;
            auto Section=[&](int J)
            {
                const auto At=[&](int L){return Station(std::clamp(J,0,N),L%12);};
                const auto B=At(K);
                if (!(std::lround(W)%2)) return B;
                const auto A=At(K+11),C=At(K+1),D=At(K+2);
                const double R=J>0 ? .0625 : 0.;
                return V3{.5*(B.X+C.X)+R*(B.X-A.X+C.X-D.X),
                          .5*(B.Y+C.Y)+R*(B.Y-A.Y+C.Y-D.Y),
                          .5*(B.Z+C.Z)+R*(B.Z-A.Z+C.Z-D.Z)};
            };
            const auto A=Section(I-1),B=Section(I),C=Section(I+1),D=Section(I+2);
            const double R=T-I;
            const auto Curve=[&](double L,double M,double P,double Q)
            {
                return M+.5*R*(P-L+R*(2.*L-5.*M+4.*P-Q+R*(3.*(M-P)+Q-L)));
            };
            return TenBoot::Enamel({Curve(A.X,B.X,C.X,D.X),Curve(A.Y,B.Y,C.Y,D.Y),
                Curve(A.Z,B.Z,C.Z,D.Z)},U,V);
        },S<0);
        for (int K=0;K<=24;++K)
        {
            const auto A=Axis[K/2%12],B=Axis[(K+1)/2%12];
            const double L=std::hypot(A.X+B.X,A.Y+B.Y,A.Z+B.Z);
            if (L<.01) return false;
            auto& N0=Paint.Vertices[First+61*K].Normal;
            N0[0]=float((A.X+B.X)/L);
            N0[1]=float((A.Y+B.Y)/L);
            N0[2]=float((A.Z+B.Z)/L);
        }
        for (int I=1;I<=60;++I)
        {
            auto& A=Paint.Vertices[First+I].Normal;
            auto& B=Paint.Vertices[First+24*61+I].Normal;
            const double L=std::hypot(A[0]+B[0],A[1]+B[1],A[2]+B[2]);
            if (L<.01) return false;
            for (int K=0;K<3;++K) A[K]=B[K]=float((A[K]+B[K])/L);
        }
    }
    return true;
}

inline bool Prepare(bool Hatch,bool Wagon,FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection& Window,bool Priora=false)
{
    if (!Vintage::Remove(Window,[](const FVertex& V)
    {
        return V.Position[0]>0.f && V.Normal[0]>.3f && std::abs(V.Normal[1])<.5f;
    })) return false;
    Grid(Window,80,36,[](double U,double V){return Glass(Windscreen(U,V),U,V);});
    if (Wagon) return true;
    if (!Vintage::Remove(Paint,Tube)) return false;
    if (Hatch) return true;
    if (!Vintage::Remove(Paint,Stamp) || !Vintage::Remove(Window,Back)) return false;
    Vintage::Remove(Trim,[](const FVertex& V)
    {
        if (V.Position[0]>-85.f || V.Position[2]<101.f) return false;
        const auto C=(V.Color[0]<<16)|(V.Color[1]<<8)|V.Color[2];
        return C==0x301b10 || C==0x200f09 || (C==0x020303 && Coachwork::FrontTrim::Match(V,.39,.01));
    });
    if (!Pillars(false,Paint,Priora)) return false;
    Screen(false,Window,Trim);
    return true;
}
}
