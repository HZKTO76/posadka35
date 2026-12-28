// Заводской тормоз 256×12 мм. Местные оси ступицы, сантиметры UE.
// На неподвижном узле ротор осесимметричен. У диска без перфорации
// нет неподвижных угловых меток, которые выдают вращение колеса.
#pragma once
#include "P35Caliper.h"

namespace PosadkaBake::BrakeCasting
{
using WheelTrim::Finish;
using Index=std::uint32_t;
constexpr Finish Metal{0x636769,.31f,.86f},Lip{0x44352b,.54f,.61f},Cast{0x242728,.51f,.71f},
    Bell{0x1b1d1e,.54f,.65f},Rubber{0x060607,.75f,.01f},Burnish{0x484744,.37f,.83f},
    Red{0x710606,.37f,.25f},Shade{0x350403,.45f,.25f},Zinc{0x7b8083,.28f,.88f};

struct Ring
{
    double Radius,Y;
    Finish Coat;
};

// Один индексированный пояс на переход профиля. Общий шаг обеих сторон
// исключает просветы между буртиком и рабочей дорожкой.
template<std::size_t N>
void Turn(FRefinedSection& Mesh,const Ring (&Profile)[N],int Count,double X=0.,double Z=0.)
{
    WheelTrim::Builder B{Mesh,1,X,Z};
    for (std::size_t I=1;I<N;++I)
    {
        const auto& A=Profile[I-1];
        const auto& C=Profile[I];
        const double L=std::hypot(A.Radius-C.Radius,C.Y-A.Y);
        const auto First=Index(Mesh.Vertices.size());
        for (int J=0;J<Count;++J)
        {
            const double T=WheelTrim::Builder::Circle*J/Count,U=std::cos(T),V=std::sin(T);
            const double R=(C.Y-A.Y)/L,H=(A.Radius-C.Radius)/L;
            for (auto P:{A,C}) B.Point(P.Radius*U,P.Y,P.Radius*V,R*U,H,R*V,C.Coat);
        }
        for (int J=0;J<Count;++J)
        {
            const auto P=First+2*J,Q=First+2*((J+1)%Count);
            if (A.Radius>0.) Mesh.Indices.insert(Mesh.Indices.end(),{P,Q,P+1});
            if (C.Radius>0.) Mesh.Indices.insert(Mesh.Indices.end(),{P+1,Q,Q+1});
        }
    }
}

inline void Rotor(FRefinedSection& M,double Front,bool Distant)
{
    const double Rear=Front-1.20;
    if (Distant)
    {
        const Ring Simple[]={
            {0.,Rear-.64,Cast},{2.6,Rear-.64,Cast},{2.9,Rear-.36,Burnish},{3.58,Rear-.11,Cast},
            {6.57,Rear,Bell},{7.47,Rear,Lip},{12.6,Rear,Metal},{12.8,Rear+.05,Lip},
            {12.8,Front-.05,Lip},{12.6,Front,Lip},{7.47,Front,Metal},{6.22,Front,Cast},
            {5.8,-1.20,Bell},{3.46,-1.20,Cast},{3.11,-1.21,Bell},
            {2.92,-1.20,Burnish},{0.,-1.20,Bell}};
        Turn(M,Simple,40);
        return;
    }
    // Профиль идёт с тыла ступицы к ободу и обратно к передней плоскости.
    // Кромка дорожки выше следа колодки на 0,35 мм. С торцов сняты фаски.
    const Ring Profile[]={
        {0.,Rear-.64,Cast},{2.58,Rear-.64,Cast},{2.68,Rear-.54,Burnish},{2.68,Rear-.36,Bell},
        {3.01,Rear-.36,Rubber},{3.08,Rear-.43,Cast},{3.40,Rear-.43,Burnish},{3.55,Rear-.29,Cast},
        {3.62,Rear-.11,Cast},{5.28,Rear-.11,Bell},{5.53,Rear,Cast},{6.44,Rear,Cast},
        {6.78,Rear+.055,Lip},{7.33,Rear+.055,Cast},{7.47,Rear,Burnish},
        {8.34,Rear,Metal},{8.39,Rear+.008,Burnish},{8.44,Rear,Metal},
        {10.53,Rear,Metal},{10.61,Rear,Burnish},{12.60,Rear,Metal},
        {12.67,Rear-.035,Burnish},{12.73,Rear-.035,Lip},{12.8,Rear+.05,Lip},
        {12.8,Front-.05,Lip},{12.73,Front+.035,Lip},{12.67,Front+.035,Lip},
        {12.60,Front,Burnish},{11.45,Front,Metal},{11.38,Front,Burnish},
        {9.84,Front,Metal},{9.79,Front-.007,Burnish},{9.73,Front,Metal},
        {7.47,Front,Metal},{7.33,Front-.055,Burnish},{6.78,Front-.055,Cast},
        {6.55,Front,Lip},{6.32,Front,Cast},{6.15,Front+.12,Bell},
        {5.89,-1.31,Bell},{5.80,-1.20,Burnish},{3.46,-1.20,Cast},
        {3.37,-1.24,Burnish},{3.11,-1.24,Bell},{2.92,-1.20,Burnish},{0.,-1.20,Bell}};
    Turn(M,Profile,80);
}

inline void Cylinder(FRefinedSection& M)
{
    // Тыльная сторона плавающей скобы. Бобышка гидроцилиндра,
    // уплотнения направляющих и две головки под шестигранник.
    const double A=.33,R=11.26;
    const Ring Piston[]={
        {0.,-6.27,Shade},{1.46,-6.27,Shade},{1.61,-6.32,Red},{1.76,-6.32,Red},
        {1.88,-6.24,Red},{1.99,-6.08,Red},{2.09,-5.71,Shade},{2.25,-5.54,Red},
        {2.25,-5.43,Shade},{0.,-5.43,Shade}};
    Turn(M,Piston,36,R*std::cos(A),R*std::sin(A));
    // Прилив с утопленной пробкой гидравлического канала.
    const double PortX=R*std::cos(A-.068),PortZ=R*std::sin(A-.068);
    const Ring Port[]={
        {0.,-6.52,Bell},{.41,-6.52,Cast},{.54,-6.52,Burnish},{.66,-6.45,Red},
        {.74,-6.23,Shade},{0.,-6.23,Shade}};
    Turn(M,Port,24,PortX,PortZ);
    WheelTrim::Builder Plug{M,1,PortX,PortZ};
    Plug.Band(.21,-6.68,.38,-6.68,6,Metal);
    Plug.Band(.38,-6.68,.43,-6.62,6,Zinc);
    Plug.Band(.43,-6.62,.43,-6.49,6,Cast);
    Plug.Band(.21,-6.55,.21,-6.68,6,Cast);
    const Ring Inner[]={{0.,-6.55,Bell},{.21,-6.55,Bell}};
    Turn(M,Inner,6,PortX,PortZ);
    for (int S:{-1,1})
    {
        const double T=A+S*.334,X=R*std::cos(T),Z=R*std::sin(T);
        const Ring Sleeve[]={
            {0.,-6.19,Bell},{.51,-6.19,Metal},{.60,-6.12,Cast},{.60,-6.03,Cast},
            {.55,-5.99,Rubber},{.66,-5.91,Rubber},{.59,-5.84,Rubber},{.67,-5.78,Rubber},
            {.65,-5.69,Rubber},{.87,-5.64,Red},{.94,-5.55,Red},{.94,-5.43,Shade},{0.,-5.43,Shade}};
        Turn(M,Sleeve,16,X,Z);
        WheelTrim::Builder B{M,1,X,Z};
        B.Band(.39,-6.52,.45,-6.46,6,Zinc);
        B.Band(.45,-6.46,.45,-6.16,6,Burnish);
        B.Band(.19,-6.52,.39,-6.52,6,Burnish);
        B.Band(.19,-6.41,.19,-6.52,6,Cast);
        const Ring Socket[]={{0.,-6.41,Bell},{.19,-6.41,Bell}};
        Turn(M,Socket,6,X,Z);
    }
}

// Вдали сохраняем окна, обе щеки, перемычки и посадку поршня.
// Шестигранники, канавки колодок и штуцер уже меньше пикселя.
inline void Compact(Caliper::Casting& K)
{
    K.Block({0.,-1.5,-5.20},{5.,1.62,.38},.15,9,Shade);
    K.Block({0.,-1.6,-3.26},{4.5,1.38,.28},.10,9,Cast);
    // Одна непрерывная гнутая пружина между обоими приливами.
    K.Cast({3.46,.16,.055},.025,16,Caliper::Nickel,[&](Caliper::V3 P)
    {
        const double T=std::clamp((std::abs(P.X)-.89)/1.22,0.,1.);
        return K.Arc(P.X,-1.86+P.Y,-2.70+1.71*T*T*(3.-2.*T)+P.Z);
    });
    K.Block({0.,-.53,-2.24},{5.,.70,.71},.38,10,Red);
    for (int Sign:{-1,1})
    {
        K.Block({Sign*3.43,-1.4,-2.08},{1.69,1.41,.90},.47,4,Red);
        K.Block({Sign*3.40,.39,-3.44},{.93,.26,2.05},.16,4,Red);
        const auto P=K.Arc(Sign*3.9,-1.54,0.);
        const Ring Guide[]={{0.,-6.52,Metal},{.44,-6.52,Cast},{.67,-6.03,Bell},
            {.92,-5.5,Red},{0.,-5.5,Shade}};
        Turn(K.M,Guide,10,P.X,P.Z);
    }
    const auto P=K.Arc(0.,-1.54,0.);
    const Ring Core[]={{0.,-6.32,Shade},{1.7,-6.32,Shade},{1.97,-6.10,Red},
        {2.20,-5.38,Red},{0.,-5.38,Shade}};
    Turn(K.M,Core,16,P.X,P.Z);
}

// Суппорт и фрикционные накладки используют уже проверенный профиль
// заводского типа. Масштаб по оси меняется с толщиной диска, нормали
// преобразуются обратной транспонированной матрицей.
inline FRefinedSection Build(int Side,double Front,bool Distant,Index* RotorFaces=nullptr)
{
    FRefinedSection M;
    M.Vertices.reserve(Distant ? 3500 : 15500);
    M.Indices.reserve(Distant ? 11000 : 48000);
    Rotor(M,Front,Distant);
    if (RotorFaces) *RotorFaces=Index(M.Indices.size()/3);
    const auto First=M.Vertices.size();
    Caliper::Casting K{M,0,1,12.8,5.15,Red,Shade};
    if (Distant) Compact(K);
    else
    {
        K.Build();
        Cylinder(M);
    }
    const double Angle=std::atan2(7.2,-8.5)-.33,C=std::cos(Angle),S=std::sin(Angle);
    constexpr double Scale=1.20/1.23;
    for (std::size_t I=0;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        if (I<First)
        {
            V.Position[0]*=Side;V.Position[1]*=Side;
            V.Normal[0]*=Side;V.Normal[1]*=Side;
            continue;
        }
        const auto Rotate=[&](float* P)
        {
            const double X=P[0],Z=P[2];
            P[0]=float(Side*(C*X-S*Z)); P[2]=float(S*X+C*Z);
        };
        Rotate(V.Position); Rotate(V.Normal);
        V.Position[1]=float(Side*(Front+(V.Position[1]+3.57)*Scale));
        V.Normal[1]=float(Side*V.Normal[1]/Scale);
        const double L=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
        for (float& F:V.Normal) F=float(F/L);
    }
    return M;
}

// Обе дистанции берут посадку из реального перенесённого тормоза.
// Опорная грань ступицы и диаметр рабочего кольца должны соответствовать
// проверенной серии, иначе не записываем частично подходящую геометрию.
inline bool Machine(const FRefinedSection& Stock,int Side,FRefinedSection& Close,FRefinedSection& Far,
                    std::size_t* NearCount=nullptr,std::size_t* FarCount=nullptr)
{
    double Front=-100.,Rear=100.;
    int Seats=0;
    for (const auto& V:Stock.Vertices)
    {
        const double R=FactoryRim::Radius(V),Y=Side*V.Position[1];
        if (std::abs(R-12.8)<.001 && V.Color[0]==V.Color[1])
        {
            Front=std::max(Front,Y);
            Rear=std::min(Rear,Y);
        }
        if (std::abs(R-5.8)<.001 && std::abs(Y+1.2)<.001) ++Seats;
    }
    if (!Seats || std::abs(Front-Rear-1.20)>.001 ||
        std::min(std::abs(Front+3.65),std::abs(Front+4.25))>.001) return false;
    // Убираем погрешность перевода из мировых координат кузова.
    Front=std::round(Front*100.)*.01;
    Index NearFaces=0,FarFaces=0;
    Close=Build(Side,Front,false,&NearFaces);
    Far=Build(Side,Front,true,&FarFaces);
    if (NearCount) *NearCount=NearFaces;
    if (FarCount) *FarCount=FarFaces;
    return true;
}
}
