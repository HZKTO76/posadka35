// Из unreal/ — bash Tests/check_side_kerb.sh --baseline
// Отдельное колесо на треугольниках города. Останавливаем стенд ДО
// подъёма центра на бордюр. Входящую скорость задаёт стенд, не двигатель.
#include "BeadRig.h"
#include "StreetKerb.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <iostream>
#include <iomanip>

namespace
{
using namespace BeadTest;
using StreetKerb::Street;
struct Location
{
    int Tile;
    Point Origin,Foot,N;
    double Height;
};
// Пять участков MI_63 -> MI_82, центры плиток из runtime/world.json.
// Участок 2 — обратная грань того же тротуара, что и 1.
constexpr Location Places[]={
    {11,{130.,130.,0.},{66.738564637,62.570596335,.768358864},{-.988307783,-.152472051,0.},.109949984},
    {19,{130.,-910.,0.},{70.621570337,-959.499998782,-4.015105167},{.998237688,.059342373,0.},.181702268},
    {19,{130.,-910.,0.},{70.791273377,-959.489910418,-3.862264979},{-.998182185,-.060268783,0.},.029999867},
    {18,{130.,-650.,0.},{46.704906029,-635.958227312,.256078537},{-.999786584,-.020658788,0.},.114239917},
    {12,{-130.,130.,0.},{-50.136211428,8.896195273,.493245097},{-.062650255,.998035543,0.},.109162663}
};

struct Result
{
    double Reach=0.,Time=0.,J=0.,Work=0.,Site=0.,Lift=0.,Speed=0.;
    double Pressure=0.,Tear=0.,Bead=0.,Dent=0.,Rate=0.,Loss=0.,Gap=0.;
    int Tick=0,Rays=0;
    unsigned Mask=0;
    bool operator==(const Result&) const = default;
};

Result Run(const Street& Map,const Location& L,int Id,int I,int Wet,int State,double Speed,int Hz)
{
    const int Sign=I%2 ? 1 : -1;
    Rig R(Id,Sign,Wet,Impact::Stock);
    auto& D=R.D;
    auto& W=R.Arch.Wheel[I];
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    if (State)
    {
        T.Air[I]=0.;
        T.Mask=1u<<I;
        if (State==2) T.Carcass[I].Tear=T.Belt[I].Wear=1.;
    }
    const double Height=T.Bare(I) ? .01*PosadkaTyres::MetalHeight(T,Id,I,0.) :
                        R.H[I].Z-D.Spec.WheelRadius*T.Collapse(I);
    W.WasDown=false;
    D.Yaw=std::atan2(-Sign*L.N.X,Sign*L.N.Y);
    D.Vx=L.N.X*Speed;
    D.Vy=L.N.Y*Speed;
    PosadkaDrive::Contact Hub[4]{};
    bool Touch[4]{};
    Touch[I]=true;
    Hub[I]={R.H[I].X,R.H[I].Y,0.,true};
    Result Out;
    const auto Edge=[](double,double,double,double,double,double&,double&)->bool
    {
        throw std::runtime_error("centre crossed the kerb");
    };
    double Left=0.;
    // Одна и та же фаза для трёх состояний 2114, включая кадры осмотра.
    // Оставляем запас для более широкой резины в каталоге.
    const double Start=Id==3 ? .103 : .155;
    const auto OnApproach=[&]()
    {
        return Out.J==0. && (Speed==0. ? Out.Tick<3 : Start-Out.Tick*Speed*StepTime>=.035);
    };
    for (int Frame=0;Frame<Hz && OnApproach();++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime && OnApproach())
        {
            Left-=StepTime;
            const double Gap=Start-Out.Tick*Speed*StepTime;
            ++Out.Tick;
            const auto At=L.Foot-L.N*Gap;
            Point P,N;
            Check(Map.Trace(At+Point{0.,0.,.45},At-Point{0.,0.,.45},P,N) && N.Z>.75,"lower road");
            const double Grade=PosadkaTyres::RimDamage::SurfaceRate(N.X,N.Y,N.Z,D.Vx,D.Vy,0.,0.,0.);
            D.Vz=Grade;
            R.Arch.RoadSample(D,I,P.Z,true,0.,Grade,P.X,P.Y,{},Edge);
#ifndef SIDE_BASELINE
            const auto Ray=[&](Point A,Point B,Point& X,Point& U)
            {
                ++Out.Rays;
                return Map.Trace(A,B,X,U);
            };
            R.Arch.SideSample(D,I,{P,N,.24,Height,0.,Id,{Hub[I].X,Hub[I].Y,0.}},true,0.,false,Ray);
            const auto Hit=W.Kerb.Pending;
#else
            (void)Height;
#endif
            R.Arch.Step(D,Hub,Touch,R.Travel,R.Spin,false);
#ifndef SIDE_BASELINE
            const auto& K=W.Kerb;
            if (K.J>0.)
            {
                Out.J=K.J;
                Out.Reach=K.Span;
                Out.Time=Hit.Time;
                Out.Work=K.Work;
                Out.Site=K.Site;
                Out.Lift=K.Rise;
                Out.Gap=Gap;
                Out.Speed=Hit.Speed;
                Check(std::abs(K.Rise-L.Height)<.001 && std::abs(Hit.Speed-Speed)<.001,"edge height or normal");
                Check(Hit.Time>=0. && Hit.Time<=StepTime && K.Span>.04 && K.Span<.15,"side reach");
            }
#endif
        }
    }
    Out.Mask=T.Mask;
    Out.Tear=T.Carcass[I].Tear;
    Out.Bead=T.Bead[I].Shift;
    Out.Dent=T.Rims[I].Depth;
    Out.Rate=T.Mask ? T.Rate : D.RollRate;
    const double CG=std::max(.28,D.MassHeight-D.Lowering);
    const double Inertia=.28+CG*CG+(T.Mask ? D.RollArm()*D.RollArm() : 0.);
    Out.Loss=.5*D.Spec.Kg*(Speed*Speed*L.N.Dot(L.N)-D.Vx*D.Vx-D.Vy*D.Vy-
                          1.35*D.YawRate*D.YawRate-Inertia*Out.Rate*Out.Rate);
    Check(Out.Loss>=Out.Work-1.e-6 && !(Out.Mask&~(1u<<I)),"energy or neighbours");
    for (int K=0;K<12;++K) T.Leak(StepTime,0.);
    Out.Pressure=T.Air[I];
#ifdef SIDE_BASELINE
    Check(!Out.J && !Out.Dent && (State || !Out.Mask),"unexpected early impact in baseline");
#else
    Check((Out.J>0.)==(Speed>.18),"side impact count");
    Check(Speed>0. || !Out.Rays,"stationary probes");
    if (Speed<=.8) Check(!Out.Dent && (State || !Out.Mask),"low speed damage");
    if (!State) Check(!Out.Dent,"inflated tyre exposed rim");
    if (!State && Speed>=8. && L.Height>.10) Check(Out.Tear>0. && Out.Pressure<1.,"missed rupture");
    if (State==2 && Speed>=8. && L.Height>.10) Check(Out.Dent>0. && Out.Work>0.,"missed fold");
#endif
    return Out;
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::cout<<std::setprecision(12)<<"edge,tile,id,corner,wet,state,mps,tick,rays,gap_m,reach_m,time_s,height_m,"
        "normal_mps,impulse_ns,site_rad,work_j,mask,tear,pressure_100ms,bead,dent_m,roll_radps,loss_j\n";
    int Index=0;
    for (const auto& L:Places)
    {
        Street Map(argv[1],L.Tile,L.Origin,L.Foot);
        for (int Id=0;Id<24;++Id) for (int I=0;I<4;++I) for (int Wet:{0,1})
        for (int State:{0,1,2}) for (double Speed:{0.,.8,4.,8.,12.})
        {
            try
            {
                const auto A=Run(Map,L,Id,I,Wet,State,Speed,120);
                for (int Hz:{30,60}) Check(Run(Map,L,Id,I,Wet,State,Speed,Hz)==A,"fixed step mismatch");
                std::cout<<Index<<','<<L.Tile<<','<<Id<<','<<I<<','<<Wet<<','<<State<<','<<Speed<<','<<A.Tick
                         <<','<<A.Rays<<','<<A.Gap<<','<<A.Reach<<','<<A.Time<<','<<A.Lift<<','<<A.Speed<<','
                         <<A.J<<','<<A.Site<<','<<A.Work<<','<<A.Mask<<','<<A.Tear<<','<<A.Pressure<<','
                         <<A.Bead<<','<<A.Dent<<','<<A.Rate<<','<<A.Loss<<'\n';
            }
            catch (const std::exception& Error)
            {
                std::cerr<<Index<<' '<<Id<<' '<<I<<' '<<State<<' '<<Speed<<" m/s "<<Error.what()<<'\n';
                return 1;
            }
        }
        ++Index;
    }
}
