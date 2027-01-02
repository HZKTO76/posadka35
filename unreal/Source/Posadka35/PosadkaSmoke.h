// №19–20. Улица и двор в метрах UE. Ось X калитки направлена на улицу.
#pragma once
#include "PosadkaBeatDrive.h"

namespace PosadkaSmoke
{
using PosadkaRiver::Site;
enum class Cue;
inline constexpr Site PullIn{217.677365,558.130513,1.766188};
inline constexpr Site Wicket{217.364680,548.894051,1.766188};
inline constexpr Site Outside{218.715560,537.948042,-1.375405};
inline bool Page(int N){return N==19 || N==20;}
enum class Step { Street,Call,Reply,Review,Bag,Listen,Hold,Miss,Swing,Lead,Clear,Ward,Finish };

struct Yard
{
    Step Now=Step::Street;
    int Pick=0,Outcome=0;
    bool Bag=false,Safe=false;
    double T=0.,Along=0.,GripStart=0.;
    double Distance=-1.,Ahead=0.,Right=0.,Heading=0.,Bearing=0.;
    bool Blocked=false,Parked=false,Ready=false,Foot=false,AtDoor=false,AtGate=false,AtExit=false,Walking=false;
    double DoorM=-1.,GateM=-1.,ExitM=-1.,Gap=0.,Across=0.;
    static constexpr double Length=9.9; // соседка в 1,1 м за проёмом
    void Start(Step Next)
    {
        // Сохраняем фактический угол ручки и при слишком раннем отпускании.
        GripStart=Roll();
        Now=Next;
        T=0.;
    }
    void Cancel(){Start(Step::Street);Pick=0;Along=0.;}
    void Road(double X,double Y,double Fx,double Fy,double Z)
    {
        Distance=PullIn.Range(X,Y);
        Ahead=PullIn.Ahead(X,Y); Right=PullIn.Right(X,Y);
        Heading=std::remainder(std::atan2(Fy,Fx)-PullIn.Yaw,6.283185307179586);
        Bearing=(PullIn.Y-Y)*Fx-(PullIn.X-X)*Fy;
        Parked=std::abs(Ahead)<=1.35001 && std::abs(Right)<=.65001 && std::abs(Heading)<=.174534 &&
            std::hypot(Fx,Fy)>.94 && std::abs(Z-.11)<1.35;
    }
    // Точка выдачи сумки следует за дверью даже при неточном заезде.
    void Walk(Site Car,double X,double Y,double Yaw,bool Ground,bool Still)
    {
        Foot=Ground;
        const double A=Car.Ahead(X,Y)+.65,R=Car.Right(X,Y);
        DoorM=std::hypot(A,R-.86);
        GateM=Wicket.Range(X,Y); ExitM=Outside.Range(X,Y);
        AtDoor=Ground && Still && R>=1.05 && R<=2.12 && std::abs(A)<.81 &&
            std::cos(Yaw-Car.Yaw+1.5707963268)>.50;
        const double Front=Wicket.Ahead(X,Y),Side=Wicket.Right(X,Y);
        AtGate=Ground && Still && Front>=1.50 && std::hypot(Front,Side+.56)>=1.56 && Front<=2.10 && std::abs(Side-.45)<.70 &&
            std::cos(Yaw-Wicket.Yaw)<-.50;
        Across=Outside.Right(X,Y);
        Gap=Length+Outside.Ahead(X,Y)-Along;
        AtExit=Ground && ExitM<=1.5;
        Walking=Ground && std::abs(Across)<1.6 && (Gap>=.24 || AtExit) && Gap<=3.7;
    }
    void Follow(double Dt)
    {
        if (Walking) Along=std::min(Length,Along+1.65*Dt);
        Safe=AtExit && Along>=Length-1.e-6;
    }
    Site Neighbour() const
    {
        const double D=Safe ? Length:Along;
        const double Shift=.65*std::clamp((1.9-D)/1.9,0.,1.);
        return {Outside.X-(Length-D)*std::cos(Outside.Yaw)-Shift*std::sin(Outside.Yaw),
                Outside.Y-(Length-D)*std::sin(Outside.Yaw)+Shift*std::cos(Outside.Yaw),Outside.Yaw};
    }
    bool Window(bool Help) const {return T>=.90-1.e-6 && T<Deadline(Help)-1.e-6;}
    static double Deadline(bool Help){return Help ? 1.9:1.5;}
    double Roll() const
    {
        const auto Ease=[](double A){A=std::clamp(A,0.,1.);return A*A*(3.-2.*A);};
        if (Now==Step::Hold) return -26.*Ease(T/.90);
        if (Now==Step::Miss || Now==Step::Listen) return GripStart*(1.-Ease(T/.20));
        if (Now==Step::Swing)
        {
            if (T<.12) return GripStart-(26.+GripStart)*Ease(T/.12);
            return -26.*(1.-Ease((T-.12)/.29));
        }
        return 0.;
    }
    bool Insert() const
    {
        return Now==Step::Listen || Now==Step::Hold || Now==Step::Miss || Now==Step::Swing;
    }
    PosadkaRiver::Visit::Camera Frame() const
    {
        // Резкая склейка на общий план сразу после щелчка.
        if (Now==Step::Swing)
        {
            const double D=-Angle()/98.;
            return {115.+10.*D,138.,153.+4.*D,23.+14.*D,6.,101.,73.};
        }
        const double D=-Roll()/26.;
        return {65.-6.*D,15.+3.*D,118.-2.*D,4.,40.,99.-2.*D,44.};
    }
    double Angle() const
    {
        if (Now!=Step::Swing) return Outcome ? -98.:0.;
        const double U=std::clamp(T/.8,0.,1.);
        return -98.*U*U*(3.-2.*U);
    }
    const char* Line() const
    {
        if (Now==Step::Ward || Now==Step::Finish)
            return T<1.25 && Now==Step::Ward ? "В трубке два удара. Пауза. Ещё два.":"Царёв    Они внизу. Брат, ты где?";
        const bool First=Now==Step::Reply && T<2.35;
        if (Pick==1) return First ? "Утюг    Ром, забери нашу. Оба ключа в ней.":"Рома    Оставь один. Второй ему отвези.";
        if (Pick==2) return First ? "Утюг    Коля, у окна пульт Царя. Видишь?":"Сосед    Кабель перекусил. Тяну. Зови наших!";
        return First ? "Утюг    Мих, карта в пульте. Там наш дубль.":"Миха    Успел. Он и после нас писал!";
    }
    std::string Save(const PosadkaChapters::Reading& B,const std::string& Previous) const
    {
        if (B.Page!=20 || (!Bag && !Outcome)) return Previous;
        return std::string("S1/")+char('0'+Bag)+char('0'+Outcome)+char('0'+Safe)+"/"+B.Encode();
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& B,PosadkaBeat::Drive& Beat,
              PosadkaGate::Visit& Gate,PosadkaDitch::Search& D,PosadkaFreight::Trip& F,PosadkaCafe::Trip& C)
    {
        if (!S.starts_with("S1/"))
        {
            if (!Beat.Load(S,B,Gate,D,F,C)) return false;
            *this={};
            return true;
        }
        PosadkaChapters::Reading Trial;
        if (S.size()<8 || S[6]!='/' || S[3]<'0' || S[3]>'1' || S[4]<'0' || S[4]>'3' ||
            S[5]<'0' || S[5]>'1' || !Trial.Decode(S.substr(7)) || Trial.Page!=20) return false;
        const bool Has=S[3]=='1',Done=S[5]=='1';
        const int Way=S[4]-'0';
        if ((!Way && (Done || !Has)) || (Way==2 && !Has) || (Way==3 && Has && !Done)) return false;
        *this={};Bag=Has;Outcome=Way;Safe=Done;
        B=Trial;Beat={};Gate={};D={};F={};C={};
        return true;
    }
};
}
