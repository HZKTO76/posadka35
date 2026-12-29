// C++20. Патруль сдаёт назад на стоящую машину.
// Как в UpdatePursuit, контакт вызывает сам экипаж, без движения игрока.
#include "../Source/Posadka35/PosadkaPursuit.h"
#include "../Source/Posadka35/PosadkaPair.h"
#include <cstdio>
namespace {
using namespace PosadkaPursuit;
using PosadkaTraffic::Body;
struct Trial
{
    PosadkaDrive::State Driver;
    PosadkaPair::XY Origin;
    double Closing=0.,Distance=0.;
    bool Motion=true,Front=false;
    static void Impact(void* Data,int I,Pose& P)
    {
        auto& T=*static_cast<Trial*>(Data);
        const auto B=Body(P);
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        T.Distance-=P.Speed*Flow::Tick;
        T.Motion &= P.Speed>=0. && std::abs(P.Distance-T.Distance)<1.e-9 &&
            std::hypot(B.Vx+P.Speed*C,B.Vy+P.Speed*S)<1.e-9;
        // При отходе от переднего препятствия ложного удара быть не должно.
        auto Car=P;
        auto Still=T.Driver;
        PosadkaPair::Contact Hit;
        const double L=(PosadkaLineup::Layout(0).Extent.X+PosadkaLineup::Layout(Chase::Model(I)).Extent.X)*.01;
        Still.Yaw=P.Heading;
        T.Front|=PosadkaPair::Resolve(Still,0,{P.X+C*(L-.02),P.Y+S*(L-.02)},Car,Hit,{},0,Chase::Model(I));
        if(PosadkaPair::Resolve(T.Driver,0,T.Origin,P,Hit,{},0,Chase::Model(I)))
        {
            T.Closing=Hit.Closing;
            T.Motion &= Hit.Other.Point.Z<0. && Hit.Player.Point.Z>0. &&
                std::abs(Hit.Closing+Hit.Axis.X*B.Vx+Hit.Axis.Y*B.Vy)<1.e-9;
        }
    }
};
bool Check(int Hz,int Wet,int I,int Side)
{
    Trial T;
    if(!PosadkaDrive::ConfigureStock(T.Driver,0)) return false;
    Flow F;
    F.Roads.push_back({{{0.,0.,14.,0.},{250.,0.,14.,250.}},{},250.});
    Chase C;
    C.SetStars(I+1);
    auto& A=C.Units[I];
    A.Path=0;
    A.S=100.;
    A.Car=F.Roads[0].Sample(A.S,I==2 ? 1 : 6);
    A.SteeringSide=Side;
    A.Reverse=1.8;
    T.Origin={A.S-(PosadkaLineup::Layout(0).Extent.X+PosadkaLineup::Layout(Chase::Model(I)).Extent.X)*.01-1.2,0.};
    World W;
    W.Context=&T;
    W.Impact=Trial::Impact;
    for(int K=0;K<Hz*3/2 && !A.Car.Wreck;++K)
        C.Advance(1./Hz,F,{T.Origin.X,0.,0.,0.,0.},nullptr,false,Wet,W);
    std::printf("%d,%d,%d,%d,%.6f,%.6f,%.6f,%d,%d\n",Hz,Wet,Chase::Model(I),Side,
                T.Closing,T.Driver.Vx,T.Distance,int(T.Motion),int(T.Front));
    return T.Motion && !T.Front && A.Car.Wreck && T.Closing>=1.5 && T.Driver.Vx<0.;
}
}
int main()
{
    std::puts("hz,wet,model,side,closing_mps,player_vx_mps,expected_travel_m,motion_ok,false_front");
    int Fail=0;
    for(int Hz:{30,60,120}) for(int Wet:{0,1}) for(int I:{0,2,4}) for(int Side:{-1,1})
        Fail+=!Check(Hz,Wet,I,Side);
    return Fail;
}
