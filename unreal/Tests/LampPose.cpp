// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/LampPose.cpp -o LampPose
// ./LampPose unreal/Content/PosadkaData/runtime
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/Posadka35/PosadkaLampPose.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
void Require(bool Pass,const char* Message)
{
    if (!Pass) { std::cerr<<"LampPose: "<<Message<<'\n'; std::exit(1); }
}
void Rigid(const Pose& R)
{
    Require(std::abs(R.Right.Squared()-1.)<1e-10 && std::abs(R.Up.Squared()-1.)<1e-10 &&
            std::abs(R.Right.Dot(R.Up))<1e-10 && Norm(Cross(R.Right,R.Up)-R.Forward)<1e-10,
            "scaled or mirrored frame");
}
struct Grid
{
    const std::vector<Vec>& Base;
    std::vector<Vec> Current;
    const auto& Rest() const { return Base; }
    const auto& Positions() const { return Current; }
};
void CheckFit(const PosadkaSoft::Body& Shell,Vec Center,Vec Half)
{
    Grid G{Shell.Rest(),Shell.Rest()};
    Pose R,Target;
    Target.Spin({0,1,0},.21);
    Target.Spin({1,0,0},-.08);
    Target.Origin={.028,.035,-.11};
    for (Vec& P:G.Current) P=Target.Origin+Target.Apply(P);
    PosadkaLampPose::Fit(R,Center,Half,G);
    Rigid(R);
    Require(Norm(Target.Origin-R.Origin)+Norm(Target.Up-R.Up)+Norm(Target.Forward-R.Forward)<1e-8,
            "rigid shell motion lost");
    for (Vec& P:G.Current) P=Center;
    PosadkaLampPose::Fit(R,Center,Half,G);
    Rigid(R);
    Require(R.Forward.Z>.99,"inverted on collapsed supports");
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    Bodies Garage;
    for (int I=0;I<Bodies::Size;++I)
    {
        std::ifstream Input(std::string(Argv[1])+"/"+Bodies::File(I)+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
        Require(Garage.Load(I,Data),"invalid shell");
    }
    double Low=1.,High=0.,MaxAngle=0.,MinBeam=1.,MaxBeam=0.,MaxTurn=0.;
    int Cases=0;
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const int Base=PosadkaLineup::Cars[I].Base;
        Require(Garage.Select(Base,I),"model selection");
        const int Model=Profile(I,Base);
        const auto& S=Shapes[Model];
        auto& Shell=Garage.Shell();
        for(int Side:{1,-1})
        {
            Garage.Repair();
            const int K=Side==1?3:4;
            const Vec C{Side*S.LensX,S.LensY,S.LensAlong},N{0,0,-1};
            const Frame F{12.,-25.,1.7,-.61,2.,0.};
            Panel Lamp;
            Lamp.Hit(Model,K,C,N,5.,.11);
            CheckFit(Shell,C,Lamp.Half);
            Shell.Hit(C,N,5.,.11);
            for (int T=0;T<4;++T)
            {
                Shell.Step(1./120.);
                for (int J=0;J<4;++J) Lamp.Step(K,1./480.,Shell,F);
            }
            const Pose R=Lamp.Local(K);
            Rigid(R);
            const double Shift=Norm(R.Origin+R.Apply(C)-C);
            Low=std::min(Low,Shift);
            High=std::max(High,Shift);
            MaxAngle=std::max(MaxAngle,std::acos(std::clamp(R.Forward.Z,-1.,1.)));
            Require(!R.Mode && Shift>.0001 && Shift<.25,"unresponsive or detached on mild hit");
            // Точка источника из Layout.Light не совпадает с центром блока.
            // Проверяем переход в базис MakeFromXZ и однократный учёт Origin
            // у дочернего прожектора. Движок проверяет сам USpotLightComponent.
            const auto Light=PosadkaLineup::Layout(I).Light;
            const Vec Source{Light.X,-Side*Light.Y,Light.Z};
            const double Pitch=-3.1/57.29577951308232,Yaw=-Side*4./57.29577951308232;
            const Vec Aim{std::cos(Pitch)*std::cos(Yaw),std::cos(Pitch)*std::sin(Yaw),std::sin(Pitch)};
            const auto Axis=[](Vec P){return Vec{P.Z,-P.X,P.Y};};
            const auto Local=[](Vec P){return Vec{-P.Y,P.Z,P.X};};
            const Vec X=Axis(R.Forward),Y=Cross(Axis(R.Up),X),Z=Cross(X,Y);
            const auto Orient=[&](Vec P){return X*P.X+Y*P.Y+Z*P.Z;};
            const Vec Start=Axis(R.Origin)*100.+Orient(Source),Ray=Orient(Aim);
            Require(Norm(Start-Axis(R.Origin+R.Apply(Local(Source)*.01))*100.)<1.e-8 &&
                    Norm(Ray-Axis(R.Apply(Local(Aim))))<1.e-10,"beam origin or direction");
            MinBeam=std::min(MinBeam,Norm(Start-Source)*.01);
            MaxBeam=std::max(MaxBeam,Norm(Start-Source)*.01);
            MaxTurn=std::max(MaxTurn,std::acos(std::clamp(Ray.Dot(Aim),-1.,1.)));
            Lamp.Axis.Mode=1;
            Lamp.Pitch=.18;
            for (int J=0;J<3;++J) Lamp.Joint[J].Broken=true;
            Lamp.Joint[3].Travel=2.*Lamp.Joint[3].Limit;
            const Pose Hanging=Lamp.Local(K);
            Rigid(Hanging);
            // За пренебрежимо малый шаг ломается последнее ухо.
            Lamp.Step(K,1.e-8,Shell,F);
            const Vec World=F.Place()+Turn(Hanging.Origin+Hanging.Apply(C),-F.Yaw);
            Require(Lamp.Axis.Mode==2 && Lamp.Mask()==15 && Norm(World-Lamp.Position)<1e-10 &&
                    Norm(Turn(Hanging.Forward,-F.Yaw)-Lamp.Axis.Forward)<1e-10,"jump on release");
            ++Cases;
        }
    }
    Require(MaxAngle>.001 && MaxTurn>.001 && MinBeam>.0001,"no beam response");
    std::cout<<Cases<<" rigid headlamps, displacement "<<Low*1000.<<".."<<High*1000.
             <<" mm, peak angle "<<MaxAngle*57.29578<<" deg\n";
    std::cout<<Cases<<" beam origins, displacement "<<MinBeam*1000.<<".."<<MaxBeam*1000.
             <<" mm, peak angle "<<MaxTurn*57.29578<<" deg\n";
}
