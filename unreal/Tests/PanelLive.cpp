// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/PanelLive.cpp -o PanelLive
// ./PanelLive unreal/Content/PosadkaData/runtime
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Point;
constexpr int Model=3; // 2114
constexpr auto S=Shapes[Model];
constexpr auto H=Cut[Model];
void Check(bool Ok,const char* Reason)
{
    if (!Ok) { std::cerr<<Reason<<'\n'; std::exit(1); }
}

struct Trial
{
    PosadkaSoft::Body Body;
    Rack Panels;
    PosadkaDamage::Field Shared;

    void Start(Vec P,Vec N,double Speed,double Radius)
    {
        Body.Hit(P,N,Speed,Radius);
        Panels.Hit(Model,P,N,Speed,Radius);
    }
    void Run(int Hz,int Steps)
    {
        for (int K=0;K<Steps;++K)
        {
            Body.Step(1./Hz);
            Panels.Step(1./Hz,Body,{});
        }
        Check(Shared.Update(Body.Positions()),"shared field");
    }
    Point Local(int I,Vec Q) const
    {
        const Point P{100.*Q.Z,-100.*Q.X,100.*Q.Y};
        const Point V=Panels.Live(I,Shared,P)-Shared.At(P);
        Check(std::isfinite(V.Length()) && V.Length()<16.,"unbounded local displacement");
        return V;
    }
    double Hood() const
    {
        double Max=0.;
        for (int I=-8;I<=8;++I)
        for (int J=0;J<=8;++J)
        {
            const double F=J/8.;
            const Vec Q{S.Width*I/8.,S.Height*(1.-F)+S.Lip*F,S.Hinge*(1.-F)+S.Nose*F};
            const auto D=Local(0,Q);
            Max=std::max(Max,D.Z);
            if (Panels.Get(0,{}).Mode==0 && (std::abs(I)==8 || J==0 || J==8))
                Check(D.Length()<1.e-9,"closed hood seam");
        }
        for (int I:{1,2}) if (!(Panels.Broken(0)&(1<<I)))
            Check(Local(0,{(I==1 ? -.77 : .77)*S.Width,S.Height,S.Hinge}).Length()<1.e-9,"hinge");
        return Max;
    }
    void Reset()
    {
        Body.Reset();
        Panels.Reset();
        for (int I=0;I<Rack::Count;++I) Check(!Panels.HasLive(I),"repair");
    }
};
}
int main(int Count,char** Arg)
{
    Check(Count==2,"runtime path");
    std::ifstream Input(std::string(Arg[1])+"/torp.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
    Trial T;
    Check(T.Body.Load(Data) && T.Shared.Init(T.Body.Rest()),"2114");
    double High=0.,Low=100.;
    for (int Hz:{30,60,120})
    {
        for (double Speed:{2.,6.,13.})
        {
            T.Reset();
            T.Start({-.59,.45,2.02},{.6,0,-.8},Speed,.19);
            Check(T.Hood()<1.e-9,"load precedes solver");
            T.Run(Hz,1);
            const auto First=T.Panels.LiveRevision(0);
            T.Run(Hz,Hz/5-1);
            Check(First>0 && T.Panels.LiveRevision(0)>=First,"revision");
            Check(!T.Panels.HasLive(3) && !T.Panels.HasLive(4) && !T.Panels.HasLive(2),"unaffected panels");
            Check(T.Panels.HasLive(0) && T.Panels.HasLive(1),"missing front field");
            const double Peak=T.Hood();
            if (Speed<10.) Check(Peak<1. && !T.Panels.Get(0,{}).Mode,"premature fold");
            else
            {
                Check(Peak>3. && T.Panels.Get(0,{}).Mode==1,"missing fold on hinged panel");
                High=std::max(High,Peak);
                Low=std::min(Low,Peak);
            }
            std::cout<<Hz<<" Hz, "<<Speed<<" m/s, hood rise cm "<<Peak<<" mode "<<T.Panels.Get(0,{}).Mode<<'\n';
        }
    }
    Check(High-Low<1.,"crease sensitivity to frame rate");
    T.Reset();
    T.Start({.81,.56,.3},{-1,0,0},8.,.18);
    T.Run(60,12);
    Check(T.Panels.HasLive(8) && !T.Panels.HasLive(9),"wrong door side");
    const double Door=T.Local(8,{H.Side,.56,.3}).Length();
    Check(Door>.1,"no own door response");
    std::cout<<"door cm "<<Door<<'\n';
    T.Reset();
    T.Start({0.,.45,2.15},{0,0,-1},33.,1.2);
    T.Run(60,6);
    Check(T.Panels.Get(0,{}).Mode==2 && T.Panels.HasLive(0),"missing release field");
    // Оставляем каркас в покое на время затухания свободного листа.
    // Берём узлы будущей текстуры, чтобы исключить разницу интерполяции.
    const auto Before=T.Panels;
    T.Panels.Step(.016,T.Body,{});
    Check(!T.Panels.HasLive(0) && T.Panels.Frozen(0),"released hood");
    double Jump=0.;
    for (int I=23;I<=30;++I)
    for (int J=3;J<=12;++J)
    {
        const Point P{450.*I/31.-225.,200.*J/15.-100.,170.*7/15.};
        const auto D=T.Panels.Frozen(0)->At(P)-Before.Live(0,T.Shared,P);
        Jump=std::max(Jump,D.Length());
    }
    std::cout<<"release drift cm "<<Jump<<'\n';
    Check(Jump<1.,"jump on snapshot");
    T.Reset();
}
