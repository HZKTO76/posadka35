// Магнитный фонарь такси. Сантиметры, локальная система кузова ВАЗ-2114.
// Геометрия и отделка общие для игры и автономного экспорта P35M.
#pragma once
#include <array>
#include <cmath>
#include <iterator>
#include <numbers>

class UProceduralMeshComponent;
class UStaticMeshComponent;

namespace PosadkaStory
{
UProceduralMeshComponent* MakeTaxiSign(UStaticMeshComponent* Body);

namespace TaxiSign
{
struct Vertex
{
    double X,Y,Z,NX,NY,NZ;
};
struct Finish
{
    unsigned RGB;
    float Rough,Metal;
};
inline constexpr Finish Amber{0xf96a03,.29f,0.f}, Ink{0x020202,.45f,0.f},
    Rim{0xa72b01,.38f,0.f}, Seal{0x040405,.71f,0.f}, Base{0x090a0b,.43f,.04f},
    Cup{0x303335,.32f,.67f};
inline constexpr double Centre=-40.;
inline constexpr double FootX=4.25,FootY=15.5;

// Вершины идут по часовой стрелке, как в P35M и CreateMeshSection.
template<class Triangle>
void Build(Triangle Emit)
{
    constexpr double Tau=2.*std::numbers::pi;
    const auto Quad=[&](Vertex A,Vertex B,Vertex C,Vertex D,Finish F)
    {
        Emit(A,C,B,F);
        Emit(A,D,C,F);
    };
    // Сечение плафона. Одинаковый уклон по X и Y даёт общую нормаль
    // на стыке плоскости с каждой четвертью скругления.
    struct Level { double Z,X; Finish Surface; };
    constexpr Level Profile[]={
        {141.10,7.30,Base},{141.17,7.55,Base},{141.34,7.72,Base},{141.57,7.78,Base},
        {141.78,7.78,Base},{142.02,7.67,Base},{142.13,7.42,Seal},{142.33,7.42,Rim},
        {142.44,7.53,Rim},{142.64,7.60,Rim},{142.90,7.55,Amber},{143.90,7.30,Amber},
        {147.90,6.30,Amber},{151.90,5.30,Amber},{153.30,4.95,Amber},{153.96,4.69,Amber},
        {154.51,4.24,Amber},{154.90,3.60,Amber},{155.05,2.90,Amber}};
    constexpr int Last=int(std::size(Profile))-1, Arc=6;
    constexpr double Radius=2.4;
    for (int I=0;I<=Last;++I)
    {
        const auto Ring=[&](int K,int Corner,int Step)
        {
            const auto& P=Profile[K];
            const double A=Tau*(Corner+double(Step)/Arc)*.25;
            const double C=std::cos(A),S=std::sin(A);
            const double DZ=K==0 || K==Last ? 0. : Profile[K+1].Z-Profile[K-1].Z;
            const double DR=K==0 ? 1. : K==Last ? -1. : Profile[K+1].X-Profile[K-1].X;
            const double L=std::hypot(DZ,DR);
            return Vertex{Centre+(Corner==0 || Corner==3 ? 1.:-1.)*(P.X-Radius)+Radius*C,
                (Corner<2 ? 1.:-1.)*(P.X+14.8-Radius)+Radius*S,P.Z,DZ*C/L,DZ*S/L,-DR/L};
        };
        // Делим саму поверхность на клетки. Нет отдельной плёнки, которая
        // на расстоянии могла бы мерцать или закрывать соседнюю клетку.
        const auto Span=[&](Vertex A,Vertex B,Vertex C,Vertex D,int Column=-1)
        {
            if (I==0) Emit({Centre,0.,A.Z,0.,0.,-1.},A,B,Base);
            if (I==Last) Emit({Centre,0.,A.Z,0.,0.,1.},B,A,Amber);
            else
            {
                const bool Black=Column>=0 && (I==11 || I==12) && (Column+I)%2==0;
                Quad(A,B,C,D,Black ? Ink : Profile[I].Surface);
            }
        };
        const int J=I==Last ? I : I+1;
        for (int K=0;K<4;++K)
        {
            for (int T=0;T<Arc;++T)
                Span(Ring(I,K,T),Ring(I,K,T+1),Ring(J,K,T+1),Ring(J,K,T));
            auto A=Ring(I,K,Arc),D=Ring(J,K,Arc);
            if (K%2==1)
                for (int C=0;C<=8;++C)
                {
                    auto B=A,E=D;
                    const double Y=(K==1 ? -1. : 1.)*(4.*C-16.);
                    B.Y=Y*(I>=16 ? .9 : 1.);
                    E.Y=Y*(J>=16 ? .9 : 1.);
                    Span(A,B,E,D,C-1);
                    A=B;
                    D=E;
                }
            Span(A,Ring(I,(K+1)%4,0),Ring(J,(K+1)%4,0),D);
        }
    }

    // Четыре магнитные чашки. Наклон нижней кромки резины повторяет
    // местный уклон крыши torp_0. Номинальное обжатие около 0,5 мм.
    constexpr int Steps=16;
    for (int SX:{-1,1}) for (int SY:{-1,1})
    {
        const auto Point=[&](int T,double R,double Z,double Angle)
        {
            const double A=Tau*T/Steps,C=std::cos(A),S=std::sin(A);
            if (Z<140.) Z-=.011*SX*R*C+.066*SY*R*S;
            return Vertex{Centre+FootX*SX+R*C,FootY*SY+R*S,Z,
                C*std::cos(Angle),S*std::cos(Angle),std::sin(Angle)};
        };
        for (int T=0;T<Steps;++T)
        {
            const auto Edge=[&](int U)
            {
                return std::array{Point(U,2.25,139.45,-.78),Point(U,2.35,139.60,0.),
                    Point(U,2.35,140.28,0.),Point(U,2.25,140.38,1.),
                    Point(U,2.08,140.38,1.),Point(U,2.08,140.38,0.),Point(U,2.08,141.11,0.)};
            };
            const auto A=Edge(T),B=Edge(T+1);
            for (int I:{0,1,2,3,5}) Quad(A[I],B[I],B[I+1],A[I+1],I==5 ? Cup : Seal);
        }
    }
}
}
}
