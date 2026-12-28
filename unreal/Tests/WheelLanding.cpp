// Прокол на вывешенном колесе, опора, повторный отрыв и ремонт.
// Непрерывный расчёт шасси. Наличие грунта под колесом задаёт стенд.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace BeadTest;
struct Run
{
    double PeakAir=0.,MinContact=100.,Pressure=0.,Yaw=0.,Release=0.;
    bool operator==(const Run&) const=default;
};

Run Replay(int Id,int I,int Wet,int Hz,bool Trace)
{
    Rig R(Id,I%2 ? 1 : -1,Wet,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    Check(T.Pierce(I),"spike");
    Run Result;
    for (int Frame=0;Frame<Hz;++Frame)
        for (int Part=0;Part<120/Hz;++Part)
        {
            const int N=Frame*(120/Hz)+Part;
            const bool Hit=N>=36 && N<84;
            if (N==108) T.Restore();
            PosadkaDrive::Contact P[4]{};
            for (int K=0;K<4;++K) P[K]={R.H[K].X,R.H[K].Y,0.,K!=I || Hit};
            PosadkaDrive::Road Road(P,D.Pitch,D.Roll);
            D.Support(Road,P,1.,R.Z);
            // В том же состоянии шасси убрать только повреждение. Так
            // отделяем мгновенную силу от уже накопленной угловой скорости.
            auto Clean=D;
            Clean.Tyres.Restore();
            double Z=R.Z;
            Clean.Advance({},Road,Z);
            D.Advance({},Road,R.Z);
            const double A=std::hypot(D.Vx-Clean.Vx,D.Vy-Clean.Vy)/StepTime;
            const double Y=(D.YawRate-Clean.YawRate)/StepTime;
            Check(std::isfinite(A+Y+D.YawRate) && !T.Overturned,"invalid chassis state");
            if (Hit) Result.MinContact=std::min(Result.MinContact,A);
            else Result.PeakAir=std::max(Result.PeakAir,A);
            if (N==35) Result.Pressure=T.Air[I];
            if (N==84) Result.Release=std::abs(Y);
            if (N>=108) Check(T.Mask==0 && T.Air[I]==1. && A==0. && Y==0.,"repair");
            if (Trace)
                std::cout<<N+1<<','<<Hit<<','<<T.Air[I]<<','<<A<<','<<Y<<','<<D.YawRate<<','<<D.Forward()<<'\n';
        }
    Result.Yaw=D.Yaw;
    Check(Result.MinContact>1.e-4 && Result.Pressure>0. && Result.Pressure<1.,"leak or recontact");
    return Result;
}
}

int main(int argc,char** argv)
{
    const bool Report=argc==2 && std::string_view(argv[1])=="--report";
    const bool Trace=argc==2 && std::string_view(argv[1])=="--trace";
    if (argc!=1 && !Report && !Trace) return 2;
    std::cout<<std::setprecision(12);
    if (Trace)
    {
        std::cout<<"step,contact,pressure,damage_mps2,damage_radps2,yaw_radps,forward_mps\n";
        Replay(3,1,0,120,true);
        return !std::cout;
    }
    int Fail=0;
    std::cout<<"id,corner,wet,max_air_mps2,min_loaded_mps2,air_before_touch,yaw_rad,release_radps2\n";
    for (int Id=0;Id<24;++Id) for (int I=0;I<4;++I) for (int Wet:{0,1})
    {
        const Run R=Replay(Id,I,Wet,120,false);
        for (int Hz:{30,60}) Check(R==Replay(Id,I,Wet,Hz,false),"frame scheduling changed outcome");
        Fail+=R.PeakAir>1.e-9 || R.Release>1.e-9;
        std::cout<<Id<<','<<I<<','<<Wet<<','<<R.PeakAir<<','<<R.MinContact<<','<<R.Pressure<<','
                 <<R.Yaw<<','<<R.Release<<'\n';
    }
    std::cerr<<"unsupported response over a full second "<<Fail<<"/192\n";
    return (!Report && Fail) || !std::cout;
}
