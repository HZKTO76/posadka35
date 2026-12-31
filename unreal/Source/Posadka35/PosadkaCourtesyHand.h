// №55. Вид от первого лица. Рабочая крага сторожа на куртке с кантом.
// Кадр обрезает рукав до локтя. Начало координат у запястья Утюга, см.
#pragma once
#include "PosadkaCourtesyRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include "PosadkaHandset.h"

namespace PosadkaCourtesy::Hand
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Finish;
using PosadkaFirst::Point;
inline bool Visible(const Take& V)
{
    return V.Now==Phase::Grip || V.Now==Phase::Slip || (V.Now==Phase::Help && V.T<3.);
}
inline float Lift(const Take& V)
{
    return V.Now==Phase::Help ? PosadkaFace::Ramp(float(V.T),.27f,2.55f):0.f;
}
inline float Reach(const Take& V)
{
    return float(V.Extension())*(V.Now==Phase::Help ? 1.f-PosadkaFace::Ramp(float(V.T),3.f,4.f):1.f);
}
inline Point Wrist(const Take& V)
{
    const double H=Lift(V);
    return {48.-15.*H,22.,92.+35.*H};
}
inline Point Place(const Take& V)
{
    const auto P=Wrist(V);
    const double K=1.-Reach(V),U=V.Now==Phase::Help ? PosadkaFace::Ramp(float(V.T),2.61f,3.f):0.;
    const double Free=V.Now==Phase::Help ? 1.-PosadkaFace::Ramp(float(V.T),0.f,.27f):1.;
    return {P.X+21.*K+12.*U,P.Y+4.*K+3.*U,P.Z+.79*Free+4.*K+7.*U};
}

namespace Detail
{
// Сечения вдоль X. Эллиптические обводы на сгибах рукава и костяшках.
// Нормали из производных поверхности с учётом наклона и складок.
struct Ring {double X,Y,Z,Width,Height;};
inline void Loft(Mesh& M,Finish F,std::initializer_list<Ring> Path,double Crease=0.,int Segments=24)
{
    const auto Start=Mesh::Index(M.Vertices.size());
    const auto At=[&](unsigned I,int J)
    {
        const auto R=Path.begin()[I];
        const double A=2.*std::numbers::pi*J/Segments;
        const double Wave=1.+Crease*(std::sin(A*5.+.62*R.X)+.57*std::cos(A*9.-R.X*.39));
        return Point{R.X,R.Y+R.Width*Wave*std::cos(A),R.Z+R.Height*Wave*std::sin(A)};
    };
    const auto Id=[&](unsigned I,int J){return Start+I*Segments+J%Segments;};
    const auto Last=unsigned(Path.size()-1);
    for (unsigned I=0;I<=Last;++I)
    {
        for (int J=0;J<Segments;++J)
        {
            const auto P=At(I,J),A=At(I,J-1),B=At(I,J+1);
            const auto L=At(I ? I-1:I,J),R=At(I<Last ? I+1:I,J);
            const double X=(B.Y-A.Y)*(R.Z-L.Z)-(B.Z-A.Z)*(R.Y-L.Y);
            const double Y=(B.Z-A.Z)*(R.X-L.X),Z=(A.Y-B.Y)*(R.X-L.X);
            const double Scale=1./std::hypot(X,Y,Z);
            M.Add({P.X,P.Y,P.Z},{X*Scale,Y*Scale,Z*Scale},F);
            if (I)
            {
                const auto U=Id(I-1,J),V=Id(I-1,J+1),W=Id(I,J),Q=Id(I,J+1);
                M.Indices.insert(M.Indices.end(),{U,W,V,V,W,Q});
            }
        }
    }
    for (unsigned I:{0u,Last})
    {
        const auto R=Path.begin()[I];
        const auto Centre=Mesh::Index(M.Vertices.size());
        M.Add({R.X,R.Y,R.Z},{I ? 1.:-1.,0.,0.},F);
        for (int J=0;J<Segments;++J)
        {
            const auto P=At(I,J);
            M.Add({P.X,P.Y,P.Z},{I ? 1.:-1.,0.,0.},F);
            const auto A=Centre+1+J,B=Centre+1+(J+1)%Segments;
            M.Indices.insert(M.Indices.end(),{Centre,I ? B:A,I ? A:B});
        }
    }
}
}
inline Mesh Piece()
{
    Mesh M;
    using Detail::Loft;
    constexpr Finish Hide{0x804824,.68f,.01f},Knuckle{0x956039,.77f,.01f},Welt{0x482612,.81f,.008f},
        Jacket{0x101c2c,.76f,.02f},Band{0x919991,.44f,.16f},Orange{0x9f3315,.72f,.01f};
    // Ладонь, четыре согнутых пальца разной длины и отведённый большой.
    Loft(M,Hide,{{8.,1.45,5.17,3.5,1.03},{9.,1.52,5.18,4.11,1.65},{11.,1.52,5.26,4.47,2.04},
                 {14.,1.45,5.69,4.17,2.24},{17.,1.3,6.1,3.67,2.22},{20.,1.1,6.75,3.48,2.45},
                 {23.,1.,7.,3.66,2.45}},.011,36);
    for (int I=0;I<4;++I)
    {
        const double Y=-1.56+2.045*I;
        const double X=I==0 ? 3.67:I==1 ? 3.36:I==2 ? 3.09:2.08;
        const double D=I==0 ? .89:1.;
        const double Z=4.23+.16*std::abs(Y-1.);
        Loft(M,Knuckle,{{X,Y,Z,.35,.29},{X+.18,Y,Z,.74*D,.61},{X+.59,Y,Z+.12,.94*D,.94},
              {X+1.5,Y,Z+.25,D,1.06},{X+2.46,Y,Z+.31,D*.93,1.03},{X+2.7,Y,Z+.31,D,1.14},
              {X+3.2,Y,Z+.43,D,1.21},{7.25,Y,5.37,D*.97,1.17},{7.65,Y,5.42,D,1.33},
              {8.32,Y,5.51,D*1.12,1.43},{10.66,Y,5.46,D*1.15,1.39}},.009);
        Loft(M,Welt,{{X+2.48,Y,Z+.33,D*.98,1.08},{X+2.59,Y,Z+.34,D*1.01,1.13}});
        Loft(M,Welt,{{7.92,Y,6.81,.11,.089},{10.,Y,7.08,.13,.12},{13.7,Y*.79+.3,7.87,.1,.095},
              {16.,Y*.73+.35,8.22,.085,.07}},0.,10);
    }
    Loft(M,Hide,{{5.6,6.47,3.83,.47,.52},{6.,6.57,3.97,1.,1.12},{7.3,6.58,4.04,1.23,1.27},
         {9.9,6.12,4.17,1.39,1.43},{11.,5.97,4.31,1.47,1.6},{14.6,4.03,5.33,2.,1.73},
         {17.4,2.47,5.88,1.61,1.67}},.013);
    // Кожаная манжета с двойной строчкой, сборки на резинке, отражатель.
    Loft(M,Welt,{{18.,1.18,6.92,3.82,2.59},{18.5,1.18,7.,4.12,2.72},{24.,1.,7.3,4.27,3.25}});
    // Вторая строчка ложится на подушечку среднего пальца Утюга
    // (+19,525; −0,5375; +4,2175 относительно запястья в P35H).
    for (double X:{18.68,19.525})
        Loft(M,Knuckle,{{X,1.06212,6.87836,4.18,2.88},{X+.13,1.06212,6.87836,4.18,2.88}},0.,32);
    Loft(M,Jacket,{{22.,1.,7.,4.42,3.62},{23.,1.,7.,5.1,4.25},{24.,1.,6.7,5.8,4.65},
         {25.,1.,6.4,5.45,4.38},{26.5,1.1,5.9,6.3,5.42},{28.5,1.25,5.,6.56,5.77},
         {30.,1.55,4.3,5.93,5.43},{33.,2.,3.,6.29,5.81},{38.,2.75,.92,6.66,6.11},
         {41.,3.14,-.2,7.01,6.86},{43.,3.5,-1.1,6.8,6.6},{46.,4.,-2.46,7.5,7.43},
         {53.,5.6,-7.,8.42,8.3},{65.,9.,-19.,9.,9.},{82.,12.,-38.,10.,10.}},.048,48);
    Loft(M,Orange,{{32.,1.85,3.42,6.73,6.22},{38.,2.75,.92,7.29,6.71}},.021,48);
    Loft(M,Band,{{33.,2.,3.,6.98,6.48},{37.,2.6,1.33,7.37,6.75}},.021,48);
    return M;
}
}
