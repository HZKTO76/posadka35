// №93. LegacyMotion > legacy-motion.csv. Стыки проверяем между кадрами,
// монтажные метки и скорость узлов — на каждом кадре 30, 60 и 120 Гц.
#include "../Source/Posadka35/PosadkaLegacyStage.h"
#include "../Source/Posadka35/PosadkaLegacySound.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace L=PosadkaLegacy;
namespace F=L::Foley;
static_assert(F::LiftMs==1640 && F::TyresMs==3780 && F::StopMs==4120 && F::SpanMs(52)==6000);
static_assert(L::Contact==3.78 && L::Stop==4.12 && L::Droop==3.);
static_assert(L::Blink==.17f);
static_assert(F::FirstMs==4720 && F::SecondMs==5040);

bool Near(double A,double B,double E=1.e-8){return std::abs(A-B)<E;}
double Body(double T){return L::Offset(T,0);}
double Wheel(double T){return L::Offset(T,1);}

// Интегрируем заданный профиль скорости независимо от формул высоты
// в сцене. Делим интервал точно в точках смены ускорения.
double Speed(double T)
{
    return -14.*std::clamp(std::min((T-1.64)/.24,(4.12-T)/.16),0.,1.);
}

double Height(double T)
{
    double From=0.,Z=28.28;
    for (double Edge:{1.64,1.88,3.96,4.12})
    {
        const double To=std::min(Edge,T);
        Z+=(To-From)*.5*(Speed(From)+Speed(To));
        if (To==T) break;
        From=To;
    }
    return Z;
}

// Односторонние скорости: не сглаживаем момент касания колёс.
double Velocity(double (*Z)(double),double T,double H)
{
    return (4.*Z(T+H)-Z(T+2.*H)-3.*Z(T))/(2.*H);
}

void Joins()
{
    constexpr double H=1.e-5;
    for (double T:{1.64,1.88,3.78,3.96,3.98,4.12,4.78,4.98})
    {
        assert(Near(L::Lift(T),Height(T)));
        for (double Step:{-H,H})
        {
            assert(Near(Velocity(L::Lift,T,Step),Speed(T),1.e-6));
            const double V=T<3.78 || (T==3.78 && Step<0.) ? Speed(T):0.;
            assert(Near(Velocity(Wheel,T,Step),V,1.e-6));
        }
        const double Before=Velocity(Body,T,-H),After=Velocity(Body,T,H);
        assert(Near(Before,After,1.e-5));
        if (T<=3.98 || T>=4.98) assert(Near(Before,Speed(T),1.e-5));
    }
    assert(Near(Wheel(0.),28.28) && Near(Body(0.),31.28));
    assert(Near(Wheel(3.78),0.) && Near(Body(3.78),3.));
    assert(Near(Body(3.98),.2175) && Near(Velocity(Body,3.98,H),-12.25,1.e-5));
    // Высота площадки лапы относительно нижней плоскости кузова в покое.
    // От отрыва до полного затухания ищем пересечение с шагом 0,1 мс.
    for (int I=39800;I<=49800;++I)
    {
        const double T=I/10000.;
        const double Gap=Body(T)-(L::Lift(T)+3.);
        assert(Gap>=-1.e-8 && (I==39800 || Gap>0.));
        assert(std::abs(Body(T))<=.70*std::exp(-8.*(T-3.98)));
    }
    // Проверяем фронт и спад обеих вспышек независимо от частоты кадров.
    for (int Ms:{F::FirstMs,F::SecondMs}) for (int I:{5,6})
    {
        const auto Lamp=[=](int Age){return L::Power((Ms+Age)/1000.,I)/L::Blink;};
        assert(Near(Lamp(0),0.) && Near(Lamp(11),.5) && Near(Lamp(22),1.));
        assert(Near(Lamp(120),1.) && Near(Lamp(160),.5) && Near(Lamp(200),0.));
    }
    // На каждом звоне подвеска ключа действительно меняет направление.
    for (bool Second:{false,true})
        for (int K=0;K<5;++K)
        {
            const double T=(Second ? F::UtugMs+256*K:F::TsarevMs+277*K)*.001;
            const auto Angle=[&](double S){return L::Keys::Angle(S,Second);};
            assert((Angle(T)-Angle(T-.004))*(Angle(T+.004)-Angle(T))<0.);
        }
}

struct Pose {PosadkaFirst::Point At{};double Yaw=0.,Pitch=0.;};

void Check(int Hz)
{
    double MinGap=1.,Low=0.,Rebound=0.,BodySpeed=0.,WheelSpeed=0.;
    double Contact=-1.,FirstStop=-1.,Flash[2]{};
    int Pulses=0;
    bool Lit=false;
    for (int N=0;N<=6*Hz;++N)
    {
        const double T=double(N)/Hz,Z=Height(T),B=Body(T),W=Wheel(T);
        const auto Arm=L::Motion<Pose>(T,L::Arms);
        assert(!Arm.At.X && !Arm.At.Y && !Arm.Yaw && !Arm.Pitch && Near(Arm.At.Z,Z));
        const double Gap=B-(Arm.At.Z+3.);
        assert(Gap>=-1.e-8 && (T<=3.98 ? Near(Gap,0.):Gap>0.));
        MinGap=std::min(MinGap,Gap);
        assert(Near(W,std::max(0.,Z)) && W>=0.);
        if (T>=4.98) assert(B==0.);
        Low=std::min(Low,B);
        if (T>=4.16) Rebound=std::max(Rebound,B);
        if (!W && Contact<0.) Contact=T;
        if (Near(Arm.At.Z,-3.64) && FirstStop<0.) FirstStop=T;
        if (N)
        {
            const double Prev=double(N-1)/Hz;
            const double DV=(Wheel(Prev)-W)*Hz,DB=(Body(Prev)-B)*Hz;
            assert(DV>=-1.e-8 && DV<=14.00001 && DB>=-3.13 && DB<=14.00001);
            WheelSpeed=std::max(WheelSpeed,DV);
            BodySpeed=std::max(BodySpeed,DB);
        }
        // Штатные тормоза следуют за центрами колёс. В локальном
        // варианте шестая деталь — руль, жёстко связанный с кузовом.
        assert(Near(L::Offset(T,0,true),B) && Near(L::Offset(T,5,true),B));
        for (int J=1;J<=4;++J)
        {
            const auto Hub=PosadkaTwoYears::Car(J),Brake=PosadkaTwoYears::Car(J+4);
            assert(Hub.X==Brake.X && Hub.Y==Brake.Y && Hub.Z==Brake.Z && Hub.Yaw==Brake.Yaw);
            assert(Near(L::Offset(T,J),W) && Near(L::Offset(T,J,true),W));
            assert(Near(Brake.Z+L::Offset(T,J+4),Hub.Z+W));
        }
        assert(L::Camera(T).Cut==(T<1.8 ? 1134:T<4.16 ? 1135:1136));
        const double Power=L::Power(T,5);
        assert(Power==L::Power(T,6) && Power>=0. && Power<=L::Blink);
        const double Age=T-(T<5.04 ? 4.72:5.04);
        if (Age<=0. || Age>=.20) assert(Power<1.e-6);
        if (Age>=.022 && Age<=.12) assert(Power>.999*L::Blink);
        if (!Lit && Power>1.e-6)
        {
            assert(Pulses<2);
            Flash[Pulses++]=T;
        }
        Lit=Power>1.e-6;
    }
    assert(Pulses==2 && !Lit && Low>-.31 && Low<-.28 && Rebound>.06 && Rebound<.064);
    assert(Near(BodySpeed,14.) && Near(WheelSpeed,14.));
    assert(Contact>=3.78 && Contact-3.78<=1./Hz && FirstStop>=4.12 && FirstStop-4.12<=1./Hz);
    assert(Flash[0]>=4.72 && Flash[0]-4.72<=1./Hz && Flash[1]>=5.04 && Flash[1]-5.04<=1./Hz);
    const double EndGap=Body(6.)-(L::Lift(6.)+3.);
    assert(Near(EndGap,.64));
    std::printf("%d,%d,%.6f,%.6f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.6f,%.6f\n",
        Hz,6*Hz+1,Contact,FirstStop,BodySpeed,WheelSpeed,Low,Rebound,MinGap,EndGap,Flash[0],Flash[1]);
}
}

int main()
{
    Joins();
    std::puts("hz,samples,contact_s,stop_s,body_max_cm_s,wheel_max_cm_s,body_min_cm,rebound_cm,min_gap_cm,end_gap_cm,first_flash_s,second_flash_s");
    for (int Hz:{30,60,120}) Check(Hz);
}
