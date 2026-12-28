// Из unreal/ — c++ -std=c++20 -O3 Tests/DentedSupport.cpp -o Saved/DentedSupport
// Saved/DentedSupport > Saved/DentedSupport.csv
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "BeadRig.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace PosadkaTyres;
using BeadTest::Check;
constexpr double Pi=std::numbers::pi;
constexpr int Steps=192;

// Независимая выборка непрерывного профиля. Для каждого направления
// проецируем четыре кольца в общей системе координат, см.
double Sample(const Damage& T,int Id,int I,double Axis,double Down)
{
    const bool Whole=T.StockFlange[I/2]>0. && !T.RimRadius[I/2];
    const bool Wagon=!Id;
    const double Lip=Wagon ? 9.30 : PosadkaLineup::Offroad(Id) ? 7.94 :
        PosadkaLineup::SplitRims(Id) ? 7.96 : 8.05;
    const double X=std::sqrt(1.-Axis*Axis)*T.RimScale;
    const double Y=(I%2 ? -Axis : Axis)*PosadkaLineup::WheelWidthScale(Id);
    const double R=T.Flange(I);
    double Best=std::max((R-.20)*X+5.4*Y,
        (R-((Whole || Wagon) ? .20 : 0.))*X-(Wagon ? 9. : Whole ? 7.70 : 7.68)*Y);
    const auto Profile=T.RimProfile(I); // 12 чисел, переданных WPO.
    for (int K=-1024;K<=1024;++K)
    {
        const double Offset=K/2048.;
        const double C=X*std::cos(Offset);
        if (std::max(R*C+(Wagon ? 8.60 : 7.525)*Y,(R-.10)*C+Lip*Y)<=Best) continue;
        double Depth=0.;
        for (int J=0;J<12 && Profile[J]>0.;J+=3)
        {
            const double Distance=std::abs(std::remainder(Down+Offset-Profile[J+1],2.*Pi));
            const double V=std::min(1.,Distance/Profile[J+2]);
            Depth=std::max(Depth,Profile[J]*(1.-V*V*(3.-2.*V)));
        }
        Best=std::max({Best,(R-Depth)*C+(Wagon ? 8.60 : 7.525)*Y,(R-.10-Depth)*C+Lip*Y});
    }
    return Best;
}

void Run(int Id,int I,bool Time)
{
    BeadTest::Rig Car(Id,I%2 ? 1 : -1,0,BeadTest::Impact::Stock);
    auto& T=Car.D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    auto& Rim=T.Rims[I];
    const double R=T.Flange(I);
    T.Belt[I].Wear=1.;
    Check(T.Bare(I),"missing flange");
    const auto Hit=[&](double Work,double Angle)
    {
        Check(Rim.Fold(Work,Angle,R,0,T.RimScale)>0.,"no plastic work");
    };
    for (int Scene=0;Scene<4;++Scene)
    {
        if (Scene==1) Hit(35.,Pi-.12);
        if (Scene==2) Hit(900.,-Pi-.12);
        if (Scene==3)
        {
            Hit(180.,-Pi+.46);
            Hit(200.,1.44);
            Hit(95.,-.56);
        }
        Check(Rim.Count()==(Scene==3 ? 4 : Scene ? 1 : 0),"wrong number of dents");
        double Peak=0.,Below=0.,Above=0.,Correction=0.,Sum=0.;
        int Changed=0;
        const int Repeats=Time ? 24 : 1;
        const auto Start=std::chrono::steady_clock::now();
        for (int Rep=0;Rep<Repeats;++Rep)
        for (int K=0;K<Steps;++K)
        {
            const double A=2.*Pi*K/Steps;
            const double Axis=(I%2 ? 1. : -1.)*(.15*std::cos(A*5.)-.08);
            const double C=std::sqrt(1.-Axis*Axis);
            const double Twist=.12*std::sin(2.*A);
            const PosadkaDamage::Point N{-C*std::sin(Twist),Axis,C*std::cos(Twist)};
            const double Spin=A-.05*Rep;
            const double Now=RimPlane::AlongNormal(T,Id,I,N,Spin);
            Sum+=Now;
            if (Time) continue;
            const double Down=Spin-Pi*.5+Twist;
            const double Before=RimPlane::Reach(T,Id,I,Axis);
            const double Ref=Sample(T,Id,I,Axis,Down);
            Check(std::isfinite(Now) && Now<=Before+1.e-9,"invalid support");
            if (!Scene || Rim.At(Down)==0.) Check(Now==Before,"round section moved");
            const double Difference=10.*(Now-Ref);
            Peak=std::max(Peak,10.*(Before-Ref));
            Below=std::min(Below,Difference);
            Above=std::max(Above,Difference);
            Correction=std::max(Correction,10.*(Before-Now));
            if (Before-Now>1.e-6) ++Changed;
        }
        const auto End=std::chrono::steady_clock::now();
        if (Time)
        {
            std::cout<<Id<<','<<I<<','<<Scene<<','<<Sum<<','
                <<std::chrono::duration<double,std::nano>(End-Start).count()/(Repeats*Steps)<<'\n';
            continue;
        }
        std::cout<<Id<<','<<I<<','<<Scene<<','<<Rim.Count()<<','<<Steps<<','<<Changed<<','<<Peak<<','
            <<Below<<','<<Above<<','<<Correction<<'\n';
        Check(Below>-.001 && Above<.012,"outside sampled envelope");
        if (Scene) Check(Changed && Correction>1.,"dent did not lower the hub");
    }
    // Другой комплект и ремонт исключают возврат скрытого замина.
    T.RimDesign[I/2]=1;
    Check(RimPlane::Rolling(T,Id,I,I%2 ? -.2 : .2,Pi-.12)==RimPlane::Reach(T,Id,I,I%2 ? -.2 : .2),"design");
    T.Restore();
    Check(!T.Bare(I) && !T.Rims[I].Count(),"repair");
}
}

int main(int argc,char** argv)
{
    try
    {
        const bool Time=argc==2 && std::string_view(argv[1])=="--cost";
        std::cout<<std::setprecision(11)<<(Time ? "car,wheel,case,check,ns\n" :
            "car,wheel,case,dents,phases,lowered,old_gap_mm,min_gap_mm,max_gap_mm,drop_mm\n");
        for (int Id=0;Id<PosadkaLineup::Count;++Id)
            for (int I=0;I<4;++I) Run(Id,I,Time);
    }
    catch (const std::exception& E) { std::cerr<<E.what()<<'\n';return 1; }
}
