// Кадры TrafficGround.cpp -> те же брызги, что у машин трафика в UE.
// Запуск через tools/test/unreal-spray-trace.mjs. Все длины внутри в см.
#include "../Source/Posadka35/PosadkaSpray.h"
#include <fstream>
#include <iostream>

using namespace PosadkaSpray;

namespace
{
constexpr Vec Reference{6690.,-97560.,-400.};
using Axles=std::array<Wheel,4>;
using Model=std::array<Vec,4>;

// В ground.json есть плоскость подвески, но нет отдельных ходов колёс.
// Для основания шины берём точку на локальной плоскости в центре ступицы.
Axles Mount(const Model& Hubs,Vec Center,double Yaw,double Pitch,double Roll,double Steer,double Speed)
{
    const double CY=std::cos(Yaw), SY=std::sin(Yaw), CP=std::cos(Pitch), SP=std::sin(Pitch);
    const double CR=std::cos(Roll), SR=std::sin(Roll);
    const Vec Forward{CY*CP,SY*CP,SP}, Right{CY*SP*SR-SY*CR,SY*SP*SR+CY*CR,-SR*CP};
    const double Axle=Hubs[0].X-Hubs[2].X;
    const double T=std::clamp((Speed-3.)/12.,0.,1.), Fast=T*T*(3.-2.*T);
    Axles Result{};
    for (int I=0; I<4; ++I)
    {
        const auto& P=Hubs[I];
        double Angle=0.;
        if (I<2)
        {
            const double Inner=std::atan2(Axle*std::sin(Steer),Axle*std::cos(Steer)-P.Y*std::sin(Steer));
            Angle=std::clamp(Inner+(Steer-Inner)*Fast,-.62,.62);
        }
        const Vec Axis=Right*std::cos(Angle)-Forward*std::sin(Angle);
        const Vec Up=Vec{CY*SP,SY*SP,-CP}*(-CR)+Vec{-SY,CY,0}*SR;
        Vec Ground=Center+Forward*P.X+Right*P.Y;
        Ground.X+=P.Z*Up.X;
        Ground.Y+=P.Z*Up.Y;
        Result[I]={Ground,{Axis.Y,-Axis.X,0.},true};
    }
    return Result;
}

void Word(std::ostream& Out,int N)
{
    const auto U=static_cast<std::uint16_t>(N);
    Out.put(static_cast<char>(U&255));
    Out.put(static_cast<char>(U>>8));
}
void Write(std::ostream& Out,const Particle& P)
{
    const Vec D=P.Center-Reference;
    for (double V : {D.X,D.Y,D.Z}) Word(Out,int(std::lround(V)));
    for (double V : {P.Velocity.X,P.Velocity.Y,P.Velocity.Z})
        Out.put(static_cast<char>(std::clamp(std::lround(V/20.),-127L,127L)));
    Out.put(static_cast<char>(std::lround(P.Radius*10.)));
    Out.put(static_cast<char>(std::lround(P.Alpha*255.)));
    Out.put(static_cast<char>(P.Mist ? 1 : 2));
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 1;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::array<Model,5> Hubs{};
    for (auto& Set:Hubs)
        for (auto& P:Set)
            if (!(std::cin>>P.X>>P.Y>>P.Z)) return 2;
    std::ofstream Out(Argv[1],std::ios::binary);
    std::array<Plume,9> Trails;
    std::array<int,9> Models{};
    std::vector<Particle> Frame;
    double Dt=0.;
    while (std::cin>>Dt)
    {
        Frame.clear();
        for (int I=0;I<9;++I)
        {
            int Id=0;
            if (!(std::cin>>Id) || Id<0 || Id>5) return 3;
            auto& P=Trails[I];
            if (Models[I]!=Id) P.Reset();
            Models[I]=Id;
            if (!Id) continue;
            Vec Center;
            double Yaw=0.,Pitch=0.,Roll=0.,Steer=0.,Speed=0.;
            if (!(std::cin>>Center.X>>Center.Y>>Center.Z>>Yaw>>Pitch>>Roll>>Steer>>Speed)) return 4;
            P.Tick(Dt,1.,Mount(Hubs[Id-1],Center,Yaw,Pitch,Roll,Steer,Speed),.3);
            for (const Particle& D:P.Particles())
            {
                const Vec Offset=D.Center-Reference;
                if (Offset.Dot2(Offset)+Offset.Z*Offset.Z<=4200.*4200.) Frame.push_back(D);
            }
        }
        Word(Out,int(Frame.size()));
        for (const auto& D:Frame) Write(Out,D);
    }
    Out.close();
    return Out ? 0 : 5;
}
