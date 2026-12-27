// Погоня на полосах Харовска. Метры UE, секунды и углы в радианах.
#pragma once
#include "PosadkaTraffic.h"
#include <limits>

namespace PosadkaPursuit
{
using PosadkaTraffic::Flow;
using PosadkaTraffic::Occupant;
using PosadkaTraffic::Pose;
using PosadkaTraffic::Sq;

struct Track
{
    int Path=-1;
    double S=0,Gap=0,Alignment=0;
};

// На перекрёстке предпочитаем продольную полосу. Встречная полоса той же
// улицы остаётся доступной, чтобы различать её и правильное направление.
inline Track Locate(const Flow& Traffic,const Occupant& Player)
{
    Track Result;
    double Best=std::numeric_limits<double>::max();
    const double C=std::cos(Player.Heading),S=std::sin(Player.Heading);
    for (int I=0;I<int(Traffic.Roads.size());++I)
    {
        const auto& Points=Traffic.Roads[I].Path;
        for (std::size_t J=1;J<Points.size();++J)
        {
            const auto& A=Points[J-1];
            const auto& B=Points[J];
            const double L=B.S-A.S,X=Player.X-A.X,Y=Player.Y-A.Y;
            if (L<=0 || Sq(X,Y)>2.*(Best+L*L)) continue;
            const double U=(B.X-A.X)/L,V=(B.Y-A.Y)/L;
            const double Along=std::clamp(X*U+Y*V,0.,L);
            const double D=Sq(X-Along*U,Y-Along*V),Dot=C*U+S*V;
            const double Cost=D+3.*(1.-std::abs(Dot))+.7*(1.-Dot);
            if (Cost>=Best) continue;
            Best=Cost;
            Result={I,A.S+Along,std::sqrt(D),Dot};
        }
    }
    return Result;
}

struct World
{
    void* Context=nullptr;
    bool (*Blocked)(void*,int,const Pose&,const Pose&)=nullptr;
    bool (*Hidden)(void*,int,const Occupant&)=nullptr;
    void (*Impact)(void*,int,Pose&)=nullptr;
};

struct Patrol
{
    Pose Car;
    int Path=-1;
    double S=0,Stopped=0,SlideTime=0,Retry=0;
    bool Reported=false;
    bool Active() const { return Path>=0; }
};

struct Chase
{
    static constexpr int Capacity=5;
    static constexpr int Model(int I) { return I==2 ? 18 : I==4 ? 19 : 6; }
    std::array<Patrol,Capacity> Units{};
    Track Ahead;
    int Stars=0;
    double Lost=0,Seconds=0;
    bool InSight=false;

    int Count() const
    {
        return int(std::count_if(Units.begin(),Units.end(),[](const Patrol& A){return A.Active();}));
    }
    void Reset() { *this=Chase{}; }

    void SetStars(int Level)
    {
        Stars=std::clamp(Level,0,Capacity);
        for (int I=Stars;I<Capacity;++I) Units[I]={};
        Lost=Seen=0.;
        Escape=12.;
        InSight=false;
        CheckSight=0.;
        if (!Stars) Violation=0.;
    }

    void Retire(int I)
    {
        Units[I]={};
        Units[I].Retry=1.;
    }

    // Редкие события (ДТП, сигнал светофора) считаются один раз за кадр.
    // Физику экипажей интегрируем с тем же шагом, что и дорожный поток.
    void Advance(double Dt,const Flow& Traffic,const Occupant& Player,const Occupant* Walker,
                 bool Damaged,double Wet,const World& Scene={})
    {
        if (!std::isfinite(Dt) || Dt<0.) return;
        const auto& Target=Walker ? *Walker : Player;
        const auto Prev=Ahead;
        Ahead=Locate(Traffic,Target);
        Dt=std::min(Dt,.25);
        bool Hit=Damaged && !WasDamaged;
        WasDamaged=Damaged;
        for (int I=0;I<Flow::Capacity;++I)
        {
            const auto& A=Traffic.Slots[I];
            const bool Wreck=A.Active() && A.Car.Wreck;
            if (Wreck && !Wrecks[I] && Sq(A.Car.X-Player.X,A.Car.Y-Player.Y)<12.*12.) Hit=true;
            Wrecks[I]=Wreck;
        }
        if (Dt>0.)
        {
            for (auto& A:Units)
                if (A.Active() && A.Car.Wreck && !A.Reported) { Hit=true; A.Reported=true; }
            Cooldown=std::max(0.,Cooldown-Dt);
            if (!Walker && Hit && Cooldown<=0.) { Violate(); Cooldown=1.5; }
            if (!Walker) Watch(Traffic,Prev,Player,Dt);
            else Violation=0.;
        }
        for (int I=0;I<Stars;++I)
        {
            auto& A=Units[I];
            if (A.Active() && (A.Path>=int(Traffic.Roads.size()) ||
                Sq(A.Car.X-Target.X,A.Car.Y-Target.Y)>255.*255.)) Retire(I);
            A.Retry=std::max(0.,A.Retry-Dt);
            if (!A.Active() && A.Retry<=0. && Lost<4.) Spawn(I,Traffic,Player,Target);
        }
        Remaining+=Dt;
        while (Remaining+1.e-10>=Flow::Tick)
        {
            Remaining-=Flow::Tick;
            Seconds+=Flow::Tick;
            for (int I=0;I<Stars;++I)
                if (Units[I].Active()) Move(I,Traffic,Player,Target,std::clamp(Wet,0.,1.),Scene);
        }
        if (!Stars || Dt<=0.) return;
        CheckSight-=Dt;
        if (CheckSight<=0.)
        {
            InSight=false;
            CheckSight=.18;
            for (int I=0;I<Stars;++I)
            {
                const auto& A=Units[I];
                if (A.Active() && !A.Car.Wreck && Sq(A.Car.X-Target.X,A.Car.Y-Target.Y)<125.*125. &&
                    (!Scene.Hidden || !Scene.Hidden(Scene.Context,I,Target)))
                { InSight=true; break; }
            }
        }
        if (InSight)
        {
            Lost=0.;
            Escape=12.;
            if (Sq(Target.Vx,Target.Vy)>4.) Seen+=Dt;
            if (Seen>=30. && Stars<Capacity) Violate();
        }
        else
        {
            Seen=0.;
            Lost+=Dt;
            if (Lost+1.e-8>=Escape)
            {
                const double Total=Lost;
                SetStars(Stars-1);
                if (Stars) { Lost=Total; Escape=Total+8.; }
            }
        }
    }

private:
    double Seen=0,CheckSight=0,Escape=12,Violation=0,Cooldown=0,Remaining=0;
    std::array<bool,Flow::Capacity> Wrecks{};
    bool WasDamaged=false;

    void Violate()
    {
        SetStars(Stars+1);
        Violation=0.;
    }

    void Watch(const Flow& Traffic,Track Prev,const Occupant& Player,double Dt)
    {
        if (Ahead.Path<0 || Ahead.Gap>4.) { Violation=0.; return; }
        const auto& R=Traffic.Roads[Ahead.Path];
        const double Speed=std::hypot(Player.Vx,Player.Vy);
        if (Prev.Path==Ahead.Path && Prev.Gap<4. && Speed>1. && Cooldown<=0.)
        {
            const auto A=R.Near(Prev.S),B=R.Near(Ahead.S);
            if (A.Id && A.Id==B.Id && A.Axis && A.Gap>17. && B.Gap<=17. && A.Gap-B.Gap<15.)
            {
                const auto Color=PosadkaSignal::At(Traffic.Seconds,A.Axis);
                if (Color==PosadkaSignal::Color::Red || Color==PosadkaSignal::Color::RedYellow)
                { Violate(); Cooldown=1.5; return; }
            }
        }
        // В файле у поворотов искусственно занижена безопасная скорость.
        // Для нарушения учитываем ограничение прямого участка этой улицы.
        const double Limit=std::max({R.At(Ahead.S).Limit,R.At(Ahead.S-20.).Limit,
                                    R.At(Ahead.S+20.).Limit,25./3.6});
        const double H=R.Bearing(Ahead.S);
        const bool WrongWay=Ahead.Gap<2.5 && Player.Vx*std::cos(H)+Player.Vy*std::sin(H)<-7.;
        if (WrongWay || Speed>Limit+20./3.6) Violation+=Dt;
        else Violation=0.;
        if (Violation>=2.5 && (!Stars || InSight))
        {
            Violate();
            Violation=-9.5;
        }
    }

    void Spawn(int I,const Flow& Traffic,const Occupant& Player,const Occupant& Target)
    {
        auto& A=Units[I];
        A.Retry=.65;
        const Flow::Site* Best=nullptr;
        double Score=1.e9;
        for (const auto& P:Traffic.Sites)
        {
            const double X=Target.X-P.X,Y=Target.Y-P.Y,D=Sq(X,Y);
            if (D<48.*48. || D>185.*185. || Sq(P.X-Player.X,P.Y-Player.Y)<18.*18.) continue;
            const auto& R=Traffic.Roads[P.Path];
            if (!R.Loop && R.Length-P.S<55.) continue;
            const auto Clear=[&](const auto& B){return !B.Active() || Sq(B.Car.X-P.X,B.Car.Y-P.Y)>14.*14.;};
            if (!std::all_of(Units.begin(),Units.end(),Clear) ||
                !std::all_of(Traffic.Slots.begin(),Traffic.Slots.end(),Clear)) continue;
            const double H=R.Bearing(P.S),Gap=std::sqrt(D);
            const double Aim=(X*std::cos(H)+Y*std::sin(H))/Gap;
            const double Cost=std::abs(Gap-(68.+17.*I))+48.*(1.-Aim)+
                (P.Path==Ahead.Path ? 0. : 24.);
            if (Cost<Score) { Best=&P; Score=Cost; }
        }
        if (!Best) return;
        A.Path=Best->Path;
        A.S=Best->S;
        A.Car=Traffic.Roads[A.Path].Sample(A.S,Model(I)==18 ? 1 : 6);
        A.Car.Speed=std::clamp(std::hypot(Target.Vx,Target.Vy)+4.,10.,18.);
        A.Retry=0.;
    }

    void Move(int I,const Flow& Traffic,const Occupant& Player,const Occupant& Target,
              double Wet,const World& Scene)
    {
        constexpr double Dt=Flow::Tick;
        auto& A=Units[I];
        auto& P=A.Car;
        const double Gap=std::hypot(Target.X-P.X,Target.Y-P.Y);
        Pose Q=P;
        if (P.Wreck)
        {
            // PosadkaPair передаёт импульс в мировых осях, включая вращение.
            A.SlideTime+=Dt;
            Q.X+=P.SlideX*Dt;
            Q.Y+=P.SlideY*Dt;
            Q.Heading+=P.Spin*Dt;
            const double Speed=std::hypot(P.SlideX,P.SlideY);
            Q.Speed=std::max(0.,Speed-(6.8-2.6*Wet)*Dt);
            const double Scale=Speed>0. ? Q.Speed/Speed : 0.;
            Q.SlideX*=Scale; Q.SlideY*=Scale;
            Q.Spin*=std::exp(-2.1*Dt);
            if (std::abs(Q.Spin)<.01) Q.Spin=0.;
            if (A.SlideTime>4. && Gap>38.) { Retire(I); return; }
        }
        else
        {
            const auto& Lane=Traffic.Roads[A.Path];
            const auto At=Lane.At(A.S);
            const double H=Lane.Bearing(A.S);
            A.S=Lane.Wrap(A.S+(P.X-At.X)*std::cos(H)+(P.Y-At.Y)*std::sin(H));
            // При смене улицы ведём машину через общий перекрёсток, без
            // скачков позиции на соседнюю полосу или сквозь квартал.
            if (Ahead.Path>=0 && A.Path!=Ahead.Path)
            {
                const auto Join=Lane.Near(A.S);
                if (Join.Id && Join.Gap<9.)
                    for (const auto& Exit:Traffic.Roads[Ahead.Path].Lights)
                        if (Exit.Id==Join.Id && Exit.Gap<Ahead.S+3.)
                        { A.Path=Ahead.Path; A.S=Exit.Gap; break; }
            }
            const auto& R=Traffic.Roads[A.Path];
            const double Look=std::clamp(5.+P.Speed*.62,6.,22.);
            auto Aim=R.At(A.S+Look);
            if (Gap<26. && Ahead.Gap<11.)
            {
                const double Delay=std::clamp(Gap/32.,0.,.55);
                Aim.X=Target.X+Target.Vx*Delay;
                Aim.Y=Target.Y+Target.Vy*Delay;
            }
            const double Turn=std::remainder(std::atan2(Aim.Y-P.Y,Aim.X-P.X)-P.Heading,6.283185307179586);
            const double Bend=std::abs(std::remainder(R.Bearing(A.S+Look)-P.Heading,6.283185307179586));
            const double C=std::cos(P.Heading),S=std::sin(P.Heading);
            const double Lead=(Target.X-P.X)*C+(Target.Y-P.Y)*S;
            const double Forward=Target.Vx*C+Target.Vy*S;
            const double Max=Model(I)==19 ? 44. : Model(I)==18 ? 28. : 33.;
            double Goal=std::min(Max+Stars*.9,std::sqrt((7.3-2.6*Wet)*Look/std::max(.04,Bend)));
            // На мокрой дороге сбрасываем скорость на длине тормозного пути.
            // Короткий интервал следования нужен только вблизи цели.
            const auto Follow=[&](double Free,double OtherSpeed)
            {
                const double Speed=std::max(0.,OtherSpeed);
                const double Stop=std::sqrt(Speed*Speed+2.*(7.3-2.3*Wet)*std::max(0.,Free));
                Goal=std::min({Goal,Stop,std::max(0.,Speed+.9*Free)});
            };
            if (Lead>=0.) Follow(Gap-5.3,Forward);
            if (Lead<0. && Gap<16.) Goal=std::min(Goal,5.);
            auto WatchCar=[&](const auto& B)
            {
                if (!B.Active() || &P==&B.Car) return;
                const double X=B.Car.X-P.X,Y=B.Car.Y-P.Y;
                const double AheadBy=X*C+Y*S;
                if (AheadBy<=0 || AheadBy>100. || std::abs(Y*C-X*S)>2.15) return;
                Follow(AheadBy-6.,B.Car.Speed*std::cos(P.Heading-B.Car.Heading));
            };
            for (const auto& B:Traffic.Slots) WatchCar(B);
            for (const auto& B:Units) WatchCar(B);
            const double Base=Model(I)==18 ? 2.20 : 2.49;
            const double Steering=std::clamp(std::atan2(2.*Base*std::sin(Turn),std::max(3.,std::hypot(Aim.X-P.X,Aim.Y-P.Y))),-.58,.58);
            Q.Steer+=std::clamp(Steering-P.Steer,-2.5*Dt,2.5*Dt);
            const double Accel=(Model(I)==19 ? 9.4 : Model(I)==18 ? 4.8 : 6.7)*(1.-.27*Wet);
            Q.Speed+=std::clamp(Goal-P.Speed,-(10.-2.8*Wet)*Dt,Accel*Dt);
            Q.Brake=Q.Speed<P.Speed-.01;
            const double Yaw=std::clamp(Q.Speed*std::tan(Q.Steer)/Base,-1.25,1.25);
            Q.Heading+=Yaw*Dt;
            Q.X+=Q.Speed*std::cos(Q.Heading)*Dt;
            Q.Y+=Q.Speed*std::sin(Q.Heading)*Dt;
        }

        auto Deeper=[&](const Occupant& B)
        {
            const double D=PosadkaTraffic::Overlap(Q,B);
            return D>0. && D>PosadkaTraffic::Overlap(P,B);
        };
        bool Blocked=Target.Foot && (Deeper(Target) || Deeper(Player));
        for (const auto& B:Traffic.Slots) if (B.Active() && Deeper(PosadkaTraffic::Body(B.Car))) Blocked=true;
        for (const auto& B:Units) if (B.Active() && &B!=&A && Deeper(PosadkaTraffic::Body(B.Car))) Blocked=true;
        if (P.Wreck && Deeper(Player)) Blocked=true;
        if (!Blocked && Scene.Blocked) Blocked=Scene.Blocked(Scene.Context,I,P,Q);
        if (Blocked)
        {
            P.Brake=true;
            P.Speed=P.Spin=P.SlideX=P.SlideY=0.;
        }
        else
        {
            Q.Distance+=Q.Speed*Dt;
            P=Q;
            if (!P.Wreck && !Target.Foot && Gap<7. && Scene.Impact) Scene.Impact(Scene.Context,I,P);
        }
        A.Stopped=P.Speed<.3 ? A.Stopped+Dt : 0.;
        if (A.Stopped>6. && Gap>32.) Retire(I);
    }
};
}
