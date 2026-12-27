// Два ближайших двигателя, шины и эффект Доплера по js/trafficaudio.js.
// Координаты в метрах UE. Все изменения параметров и генерация PCM на игровом потоке.
#pragma once
#include "PosadkaTraffic.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace PosadkaPassBy
{
using Fleet=std::array<PosadkaTraffic::Agent,PosadkaTraffic::Flow::Capacity>;
struct Listener
{
    double X=0,Y=0,RightX=0,RightY=1,Vx=0,Vy=0;
};
struct Space
{
    double Gain,Pan,Pitch,Cutoff;
};
inline constexpr double Reach=45.;

inline Space Locate(const Listener& Ear,const PosadkaTraffic::Pose& Car)
{
    const auto Body=PosadkaTraffic::Body(Car);
    const double X=Body.X-Ear.X,Y=Body.Y-Ear.Y;
    const double D=std::hypot(X,Y),K=1./std::max(2.,D);
    const double Far=std::min(1.,D/Reach);
    // Скорость слушателя берём у персонажа, иначе поворот камеры менял бы тон.
    const double ListenerSpeed=std::clamp((X*Ear.Vx+Y*Ear.Vy)*K,-70.,70.);
    const double SourceSpeed=std::clamp((X*Body.Vx+Y*Body.Vy)*K,-70.,70.);
    return {(1-Far)*std::sqrt(1-Far),std::clamp((X*Ear.RightX+Y*Ear.RightY)*K,-.92,.92),
        std::clamp((343+ListenerSpeed)/(343+SourceSpeed),.78,1.28),16500-10800*Far};
}

class Mixer
{
    static constexpr double Bands[]={850,1500,2300,3300,4500};
    static constexpr int N=5;
    static constexpr double HalfPi=1.5707963267948966;
    using Clip=std::vector<std::int16_t>;
    struct Voice
    {
        double Phase[N+2]{},Weight[N]{},Rpm=0,Load=0,Roll=0,Pitch=1,Wet=0;
        double Filter=0,Low=0,Left=0,Right=0,Speed=0;
        int Gear=1;
        bool Selected=false;
    };
    std::array<Voice,PosadkaTraffic::Flow::Capacity> Voices{};
    static double Sample(const Clip& C,double Phase)
    {
        const auto I=static_cast<std::size_t>(Phase);
        const auto J=I+1==C.size()?0:I+1;
        return C[I]+(C[J]-C[I])*(Phase-double(I));
    }
    static void Advance(double& Phase,double Step,const Clip& C)
    {
        Phase+=Step;
        if (Phase>=double(C.size())) Phase-=double(C.size());
    }
public:
    static constexpr int Rate=48000,Block=240;
    static constexpr const char* Names[]={"E850C","E850L","E1500C","E1500L","E2300C","E2300L",
        "E3300C","E3300L","E4500C","E4500L","road","wtyre"};
    std::array<Clip,2*N+2> Clips;

    bool Ready() const
    {
        for (int I=0;I<=2*N;++I)
            if (Clips[I].size()<32 || (I%2 && Clips[I-1].size()!=Clips[I].size())) return false;
        return true;
    }
    void Reset() { Voices={}; }

    void Mix(std::int16_t* Out,const Fleet& Cars,const Listener& Ear,double Wetness)
    {
        std::fill_n(Out,Block*2,0);
        if (!Ready()) return;
        // При разъезде звуки не меняются местами. Устаревший голос затухает
        // отдельно, даже когда на его место уже выбран новый автомобиль.
        double Nearest=Reach*Reach,Second=Nearest;
        int A=-1,B=-1;
        for (int I=0;I<int(Cars.size());++I)
        {
            if (!Cars[I].Active()) continue;
            const auto& P=Cars[I].Car;
            double D=PosadkaTraffic::Sq(P.X-Ear.X,P.Y-Ear.Y);
            if (D>=Reach*Reach) continue;
            if (Voices[I].Selected) D*=.81;
            if (D<Nearest) { B=A; Second=Nearest; A=I; Nearest=D; }
            else if (D<Second) { B=I; Second=D; }
        }
        double Sum[Block*2]{};
        for (int I=0;I<int(Cars.size());++I)
        {
            auto& V=Voices[I];
            V.Selected=I==A || I==B;
            if (!V.Selected && V.Left+V.Right<.00003) { V={}; continue; }
            Render(Sum,V,Cars[I].Car,Ear,I,Wetness);
        }
        for (int I=0;I<2*Block;++I)
            Out[I]=static_cast<std::int16_t>(std::clamp(Sum[I],-32768.,32767.));
    }

private:
    void Render(double* Sum,Voice& V,const PosadkaTraffic::Pose& P,const Listener& Ear,
                int Slot,double Wetness) const
    {
        const Space S=V.Selected ? Locate(Ear,P) : Space{0,0,V.Pitch,9500};
        const double Speed=V.Selected ? std::clamp(std::abs(P.Speed),0.,35.) : V.Speed;
        const bool Start=V.Rpm==0;
        if (Start)
        {
            // Разные начальные фазы даже у стоящих в очереди машин одной модели.
            const double Offset=std::fmod(.23+.381966*Slot,1.);
            for (int J=0;J<N;++J) V.Phase[J]=Offset*double(Clips[J*2].size());
            V.Phase[N]=Offset*double(Clips[2*N].size());
            V.Phase[N+1]=Offset*double(Clips[2*N+1].size());
            V.Speed=Speed;
            V.Pitch=S.Pitch;
        }
        // ИИ передаёт продольную скорость и тормоз. Оценка передачи с гистерезисом
        // и плавное изменение нагрузки при разгоне, накате и остановке.
        if (Speed>11.6 || (V.Gear==3 && Speed>9.3)) V.Gear=3;
        else if (Speed>6.1 || (V.Gear>=2 && Speed>4.8)) V.Gear=2;
        else V.Gear=1;
        const double Ratio=V.Gear==1?3.63:(V.Gear==2?2.05:1.39);
        const double Rpm=std::clamp(Speed*Ratio*3.9*9.5493/.285,850.,4500.);
        if (Start) V.Rpm=Rpm;
        V.Speed+=.04*(Speed-V.Speed);
        const double Demand=P.Brake ? 0. : std::clamp(.024*Speed+1.5*(Speed-V.Speed),0.,.88);
        V.Load+=.08*(Demand-V.Load);
        V.Roll+=.09*(std::min(1.,Speed/22)-V.Roll);
        V.Wet+=.09*(std::clamp(Wetness,0.,1.)-V.Wet);
        V.Pitch+=.15*(S.Pitch-V.Pitch);
        V.Filter+=.12*((1.-std::exp(-4*HalfPi*S.Cutoff/Rate))-V.Filter);
        const double TargetRpm=V.Rpm+.07*(Rpm-V.Rpm);
        int Band=0;
        while (Band<N-2 && TargetRpm>Bands[Band+1]) ++Band;
        const double F=HalfPi*std::log(TargetRpm/Bands[Band])/std::log(Bands[Band+1]/Bands[Band]);
        double Weight[N]{};
        Weight[Band]=std::cos(F);
        Weight[Band+1]=std::sin(F);
        const double Pull=std::sin(V.Load*HalfPi), Coast=.8*std::cos(V.Load*HalfPi);
        const double EngineGain=.5*(.4+.42*V.Load+.24*TargetRpm/6500);
        const double L=V.Left+.14*(S.Gain*std::sqrt((1-S.Pan)*.5)-V.Left);
        const double R=V.Right+.14*(S.Gain*std::sqrt((1+S.Pan)*.5)-V.Right);
        const auto& Road=Clips[2*N];
        const auto& Water=Clips[2*N+1];
        for (int I=0;I<Block;++I)
        {
            const double T=(I+1.)/Block;
            const double Spin=V.Pitch*(V.Rpm+T*(TargetRpm-V.Rpm));
            double Engine=0;
            for (int J=0;J<N;++J)
            {
                const double W=V.Weight[J]+T*(Weight[J]-V.Weight[J]);
                if (W>0) Engine+=W*(Coast*Sample(Clips[2*J],V.Phase[J])+Pull*Sample(Clips[2*J+1],V.Phase[J]));
                Advance(V.Phase[J],Spin/Bands[J],Clips[2*J]);
            }
            double Value=EngineGain*Engine+.27*V.Roll*Sample(Road,V.Phase[N]);
            Advance(V.Phase[N],V.Pitch*(.55+.57*V.Roll),Road);
            if (Water.size()>=32)
            {
                Value+=.34*V.Wet*V.Roll*Sample(Water,V.Phase[N+1]);
                Advance(V.Phase[N+1],V.Pitch*(.7+.66*V.Roll),Water);
            }
            V.Low+=V.Filter*(Value-V.Low);
            Sum[2*I]+=V.Low*(V.Left+T*(L-V.Left));
            Sum[2*I+1]+=V.Low*(V.Right+T*(R-V.Right));
        }
        V.Rpm=TargetRpm;
        V.Left=L;
        V.Right=R;
        std::copy_n(Weight,N,V.Weight);
    }
};
}
