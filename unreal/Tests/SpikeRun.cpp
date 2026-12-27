// Траектория для покадровой проверки. Полигон без продольного уклона.
// Запускается из корня, вывод CSV, 120 Гц. Два проезда мимо одного поста.
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string_view>

static void Pass(bool Turn)
{
    using namespace PosadkaDrive;
    using namespace PosadkaRoadblock;
    State D;
    constexpr int Id=PosadkaLineup::Torp;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.HalfTrack=.01*PosadkaLineup::Hub(1,Id).Y;
    D.RearHalfTrack=.01*PosadkaLineup::Hub(3,Id).Y;
    D.Gear=5;
    D.Vx=138./3.6;
    double X=-98,Y=-1.73,Z=0,Spin[4]{},Hit=-1;
    Contact Corners[4];
    for (int K=0;K<4;++K)
    {
        const auto H=PosadkaLineup::Hub(K,Id);
        Corners[K]={.01*H.X,.01*H.Y,0,true};
    }
    PosadkaPursuit::Chase Police;
    Police.SetStars(3);
    Block Gate;
    Gate.Path=0;
    Flow Traffic;
    int Impacts=0;
    for (int J=0;J<1140;++J)
    {
        const double T=J*StepTime;
        PosadkaTraffic::Occupant Player{X,Y,D.Yaw,D.Vx,D.Vy,false};
        Gate.Advance(StepTime,Traffic,Police,Player,[](const auto&){ return true; });
        const double C=std::cos(D.Yaw),S=std::sin(D.Yaw);
        const auto Mask=D.Tyres.Mask;
        for (int I=0;I<4;++I)
        {
            auto& P=Corners[I];
            if (Gate.Crossed(I,{X+P.X*C-P.Y*S,Y+P.X*S+P.Y*C,!D.Tyres.Overturned}))
                D.Tyres.Pierce(I);
            P.Height=-D.Tyres.Collapse(I)*D.Spec.WheelRadius;
        }
        if (!Mask && D.Tyres.Mask) Hit=T;
        Road R(Corners,D.Pitch,D.Roll);
        const double Command=Turn && Hit>=0 && T-Hit>.75 ? -1. : 0.;
        D.Advance({0.,Command},R,Z);
        X+=D.Vx*StepTime;
        Y+=D.Vy*StepTime;
        if (D.Tyres.Impact>0.) ++Impacts;
        std::printf("%d,%.6f,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.5f,%u,%.6f,%.5f,%.5f,%.6f,%.6f,%.6f",
            int(Turn),T,X,Y,Z,D.Yaw,D.Pitch,D.Roll,D.Steer,3.6*std::hypot(D.Vx,D.Vy),D.Tyres.Mask,
            D.Tyres.Angle,D.Tyres.Impact,D.Rpm,Gate.Active()?Gate.Reach:1.,D.BodyRoll,D.BodyPitch);
        for (int I=0;I<4;++I)
        {
            const auto& P=Corners[I];
            if (!D.Tyres.Overturned) Spin[I]+=D.HubSpeed(P,P.Y,0.)*StepTime/(1.-D.Tyres.Collapse(I));
            std::printf(",%.5f,%.6f",D.Tyres.Air[I],Spin[I]);
        }
        std::puts("");
    }
    assert(D.Tyres.Mask==10 && Hit>0.);
    assert(Turn==D.Tyres.Overturned && Impacts==(Turn ? 2 : 0));
}
int main(int argc,char** argv)
{
    using namespace PosadkaRoadblock;
    if (argc==2)
    {
        auto Print=[](Vec A,Vec B,Vec C,unsigned RGB)
        {
            std::printf("%u",RGB);
            for (auto V:{A,B,C}) std::printf(" %.6f %.6f %.6f",V.X,V.Y,V.Z);
            std::puts("");
        };
        if (std::string_view(argv[1])=="barrier") Barriers(Print);
        else Strip(std::atof(argv[1]),Print);
        return 0;
    }
    Pass(false);
    Pass(true);
}
