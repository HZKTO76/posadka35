// Погоня на полосах Харовска. Метры UE, секунды и углы в радианах.
#pragma once
#include "PosadkaDispatch.h"
#include "PosadkaPatrolBend.h"
#include <limits>

namespace PosadkaPursuit
{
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
    bool (*OnCamera)(void*,const Pose&)=nullptr;
    void (*Guide)(void*,const Pose&,Pose&,double&,double)=nullptr;
    void (*Impact)(void*,int,Pose&)=nullptr;
    // Ожидающий у машины напарник — препятствие на время вызова Advance.
    // Не является целью погони и не сообщает местоположение игрока.
    const Occupant* Companion=nullptr;
    // Подъездная полоса и стоянка справа от неё. Рельеф и ограды проверяет UE.
    bool (*CanPark)(void*,const Pose&,const Pose&)=nullptr;
};

struct Patrol
{
    Pose Car;
    int Path=-1;
    double S=0,Stopped=0,SlideTime=0,Retry=0;
    bool Reported=false;
    Order Task;
    Turn Next;
    double PlanTime=0.,Reverse=0.,Bypass=0.,HoldSide=0.,Side=0.,Locked=0.;
    int SteeringSide=1;
    double Room=0.,DesiredRoom=0.,RoomTime=0.;
    bool Active() const { return Path>=0; }
};

struct Chase
{
    static constexpr int Capacity=5;
    static constexpr int Model(int I) { return I==2 ? 18 : I==4 ? 19 : 6; }
    std::array<Patrol,Capacity> Units{};
    Track Ahead;
    Occupant Last{};
    bool Report=false;
    int Stars=0;
    double Lost=0,Seconds=0;
    bool InSight=false;

    // №58. Вторая 2110 занята у банка до конца именно этой погони.
    // Уровень розыска, доступность Нивы, Спорта и заграждений не меняются.
    bool AtBank(int I) const {return BankGuard && I==1;}
    bool Posted(int I) const {return AtBank(I) && BankPlaced && Units[I].Active();}
    bool StartBank(int Level,bool GuardHelp,double X,double Y)
    {
        if (Stars || Level<1 || Level>Capacity || !std::isfinite(X) || !std::isfinite(Y)) return false;
        BankRun=true;
        BankGuard=GuardHelp;
        BankX=X;BankY=Y;
        SetStars(Level);
        return true;
    }
    bool BankActive() const {return BankRun;}
    void CancelBank() {if (BankRun) SetStars(0);}
    // Ручное переключение F6 не должно снять сюжетный розыск даже на карте.
    void CycleStars(const World& Scene)
    {
        if (!BankRun) SetStars((Stars+1)%(Capacity+1),Scene);
    }
    int Count() const
    {
        int N=0;
        for (int I=0;I<Stars;++I) if (!AtBank(I) && Units[I].Active()) ++N;
        return N;
    }
    void Reset() { *this=Chase{}; }

    void SetStars(int Level,const World& Scene={})
    {
        Stars=std::clamp(Level,0,Capacity);
        // Видимый отозванный экипаж остаётся участником движения без маячков.
        for (int I=Stars;I<Capacity;++I)
            // При старте/отмене из миссии ещё нет данных камеры. С отзывом
            // ждём штатного Advance, где видимый кузов остаётся в потоке.
            if (Units[I].Active() && !(Stars && Posted(I)) && (!BankRun || Scene.OnCamera) &&
                Offscreen(Units[I].Car,Scene)) Units[I]={};
        Lost=Seen=0.;
        Escape=12.;
        InSight=false;

        if (!Stars)
        {
            Violation=0.; Report=false; Last={}; Observer=0;
            BankRun=BankGuard=BankPlaced=false;
            BankX=BankY=0.;
        }
        for(auto& A:Units) A.PlanTime=0.;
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
        Dt=std::min(Dt,.25);
        // Начало вызова по рации — единственное сообщение до первого контакта.
        // Уточняем видимость до любых решений, в том числе до начисления звёзд.
        const bool Visible=Stars && Sight(Target,Scene);
        const bool Witness=!Stars || Visible;
        const auto Prev=Previous;
        const auto Current=Witness ? Locate(Traffic,Target) : Track{};
        if(Witness) Previous=Current;
        else Previous={};
        if(Visible || (Stars && !Report))
        {
            Last=Target;
            Ahead=Visible ? Current : Locate(Traffic,Target);
            Report=true;
        }
        else if(!Stars) Ahead=Current;
        InSight=Visible;
        bool Hit=Damaged && !WasDamaged;
        WasDamaged=Damaged;
        for(int I=0;I<Flow::Capacity;++I)
        {
            const auto& A=Traffic.Slots[I];
            const bool Wreck=A.Active() && A.Car.Wreck;
            if(Wreck && !Wrecks[I] && Sq(A.Car.X-Player.X,A.Car.Y-Player.Y)<144.) Hit=true;
            Wrecks[I]=Wreck;
        }
        if(Dt>0.)
        {
            bool PatrolHit=false;
            for(int I=0;I<Stars;++I)
            {
                auto& A=Units[I];
                if(A.Active() && A.Car.Wreck && !A.Reported) { PatrolHit=true; A.Reported=true; }
            }
            Cooldown=std::max(0.,Cooldown-Dt);
            if(!Walker && ((Witness && Hit) || PatrolHit) && Cooldown<=0.) { Violate(); Cooldown=1.5; }
            if(!Walker && Witness) Watch(Traffic,Prev,Player,Dt);
            else Violation=0.;
        }
        for(int I=Stars;I<Capacity;++I)
        {
            auto& A=Units[I];
            if (A.Active() && (A.Path>=int(Traffic.Roads.size()) ||
               (!Posted(I) && Offscreen(A.Car,Scene)))) A={};
        }
        if(!Stars && !std::any_of(Units.begin(),Units.end(),[](const Patrol& A){return A.Active();})) return;
        if(Stars)
        {
            if(!Report) { Last=Target; Ahead=Current; Report=true; }
            const bool Dispatch=Visible || Lost==0. || (!Count() && Lost<4.);
            for(int I=0;I<Stars;++I)
            {
                auto& A=Units[I];
                if (AtBank(I))
                {
                    // Машину прежнего розыска не переносим на другую улицу.
                    if (A.Active() && (A.Path>=int(Traffic.Roads.size()) ||
                       (!BankPlaced && Offscreen(A.Car,Scene)))) A={};
                    A.Retry=std::max(0.,A.Retry-Dt);
                    if (!BankPlaced && !A.Active() && !A.Retry && Dispatch)
                        PostAtBank(Traffic,Player,Walker,Scene);
                    continue;
                }
                if(A.Active() && (A.Path>=int(Traffic.Roads.size()) ||
                    (Sq(A.Car.X-Last.X,A.Car.Y-Last.Y)>255.*255. && Offscreen(A.Car,Scene)))) Retire(I);
                A.Retry=std::max(0.,A.Retry-Dt);
                if(!A.Active() && A.Retry<=0. && Dispatch) Spawn(I,Traffic,Last,Scene,std::clamp(Wet,0.,1.));
            }
            // Только физические столкновения используют текущее тело игрока.
            InSight=Visible || (Lost==0. && Sight(Target,Scene));
            if(InSight)
            {
                if(!Visible) { Last=Target; Ahead=Locate(Traffic,Target); }
                if(Lost>0.) for(auto& A:Units) A.PlanTime=0.;
                Lost=0.;
                Escape=12.;
                if(Sq(Last.Vx,Last.Vy)>4.) Seen+=Dt;
                if(Seen>=30. && Stars<Capacity) Violate();
            }
            else
            {
                Seen=0.;
                if(!Lost) for(auto& A:Units) A.PlanTime=0.;
                Lost+=Dt;
                if(Lost+1.e-8>=Escape)
                {
                    const double Total=Lost;
                    SetStars(Stars-1,Scene);
                    if(Stars) { Lost=Total; Escape=Total+8.; }
                }
            }
        }
        Remaining+=Dt;
        while(Remaining+1.e-10>=Flow::Tick)
        {
            Remaining-=Flow::Tick;
            Seconds+=Flow::Tick;
            const bool Leading=Observer<Stars && !AtBank(Observer) && Units[Observer].Active() && !Units[Observer].Car.Wreck;
            int Rank=Leading ? 1 : 0;
            for(int I=0;I<Capacity;++I) if(Units[I].Active())
            {
                if (AtBank(I))
                {
                    // Обычная физика крушения и уход ранее отозванного
                    // экипажа. Ни одна из этих машин не занимает роль в группе.
                    if (!Posted(I) || Units[I].Car.Wreck)
                        Move(I,0,Traffic,Player,Walker,Last,std::clamp(Wet,0.,1.),Scene);
                    continue;
                }
                const bool Lead=Leading && Observer==I;
                Move(I,Lead ? 0 : Rank,Traffic,Player,Walker,Last,std::clamp(Wet,0.,1.),Scene);
                if(!Lead && Units[I].Active() && !Units[I].Car.Wreck) ++Rank;
            }
        }
    }

private:
    bool BankRun=false,BankGuard=false,BankPlaced=false;
    double BankX=0.,BankY=0.;
    int Observer=0;
    Track Previous;
    static bool Offscreen(const Pose& P,const World& Scene)
    {
        return !Scene.OnCamera || !Scene.OnCamera(Scene.Context,P);
    }
    bool Sight(const Occupant& Target,const World& Scene)
    {
        // Один наблюдатель сохраняет ведущую роль, пока видит игрока.
        // Смена происходит только после подтверждения от другого экипажа.
        for(int K=0;K<Stars;++K)
        {
            const int I=(Observer+K)%Stars;
            const auto& A=Units[I];
            if(!AtBank(I) && A.Active() && !A.Car.Wreck && Sq(A.Car.X-Target.X,A.Car.Y-Target.Y)<125.*125. &&
               (!Scene.Hidden || !Scene.Hidden(Scene.Context,I,Target)))
            {
                if(Observer!=I) for(auto& B:Units) B.PlanTime=0.;
                Observer=I;
                return true;
            }
        }
        return false;
    }

    double Seen=0,Escape=12,Violation=0,Cooldown=0,Remaining=0;
    std::array<bool,Flow::Capacity> Wrecks{};
    bool WasDamaged=false;

    void Violate()
    {
        if(Stars<Capacity)
        {
            ++Stars;
            Lost=Seen=0.;
            Escape=12.;
            for(auto& A:Units) A.PlanTime=0.;
        }
        Violation=0.;
    }

    void Watch(const Flow& Traffic,Track Prev,const Occupant& Player,double Dt)
    {
        if (Ahead.Path<0 || Ahead.Gap>4.) { Violation=0.; return; }
        const auto& R=Traffic.Roads[Ahead.Path];
        const double Speed=std::hypot(Player.Vx,Player.Vy);
        if (Prev.Path==Ahead.Path && Prev.Gap<4. && Speed>1. && Cooldown<=0.)
        {
            const double Travel=Forward(R,Prev.S,Ahead.S);
            if(Travel>0. && Travel<15.) for(const auto& J:R.Lights)
            {
                const double Gap=Forward(R,Prev.S,J.Gap);
                if(!J.Axis || Gap<=17. || Gap>17.+Travel) continue;
                const auto Color=PosadkaSignal::At(Traffic.Seconds,J.Axis);
                if(Color==PosadkaSignal::Color::Red || Color==PosadkaSignal::Color::RedYellow)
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
        if (Violation+1.e-9>=2.5 && (!Stars || InSight))
        {
            Violate();
            Violation=-9.5;
        }
    }

    // Стоянка у банка, а не у текущей позиции цели. Без свободной обочины
    // экипаж остаётся назначен на вызов за кадром и не участвует в поиске.
    void PostAtBank(const Flow& F,const Occupant& Player,const Occupant* Walker,const World& Scene)
    {
        auto& A=Units[1];
        A.Retry=.65;
        double Best=65.*65.;
        const Flow::Site* Found=nullptr;
        Pose Spot;
        for (const auto& P:F.Sites)
        {
            if (Sq(P.X-BankX,P.Y-BankY)>68.*68.) continue;
            const auto& Lane=F.Roads[P.Path];
            if (Lane.Narrow.Contains(P.S) || std::cos(Lane.Bearing(P.S+6.)-Lane.Bearing(P.S-6.))<.995) continue;
            const auto Base=Lane.Sample(P.S,6);
            auto Q=Base;
            Q.X-=2.8*std::sin(Q.Heading);
            Q.Y+=2.8*std::cos(Q.Heading);
            const double D=Sq(Q.X-BankX,Q.Y-BankY);
            const auto Far=[&](const Occupant& B){return Sq(Q.X-B.X,Q.Y-B.Y)>=48.*48.;};
            if (D>=Best || !Far(Player) || (Walker && !Far(*Walker)) ||
                (Scene.Companion && !Far(*Scene.Companion)) || !Offscreen(Q,Scene)) continue;
            const auto Clear=[&](const auto& B){return !B.Active() || Sq(B.Car.X-Q.X,B.Car.Y-Q.Y)>14.*14.;};
            if (!std::all_of(Units.begin(),Units.end(),Clear) ||
                !std::all_of(F.Slots.begin(),F.Slots.end(),Clear)) continue;
            if (Locate(F,PosadkaTraffic::Body(Q)).Gap<2.55 || (Scene.CanPark && !Scene.CanPark(Scene.Context,Base,Q)))
                continue;
            Found=&P;Best=D;Spot=Q;
        }
        if (!Found) return;
        A={};
        A.Path=Found->Path;
        A.S=Found->S;
        A.Car=Spot;
        A.Task.Role=Duty::Cover;
        BankPlaced=true;
    }

    void Spawn(int I,const Flow& Traffic,const Occupant& Target,const World& Scene,double Wet)
    {
        auto& A=Units[I];
        A.Retry=.65;
        const Flow::Site* Best=nullptr;
        const int Rank=I-int(BankGuard && I>1);
        const auto Orderly=Assign(Traffic,Ahead,Target,Lost,Rank);
        if(Orderly.Goal.Path<0) return;
        const auto Destination=Traffic.Roads[Orderly.Goal.Path].At(Orderly.Goal.S);
        double Score=1.e9;
        for (const auto& P:Traffic.Sites)
        {
            const double X=Target.X-P.X,Y=Target.Y-P.Y,D=Sq(X,Y);
            if (D<48.*48. || D>185.*185.) continue;
            if (Scene.Companion && Sq(P.X-Scene.Companion->X,P.Y-Scene.Companion->Y)<48.*48.) continue;
            const auto& R=Traffic.Roads[P.Path];
            if (!R.Loop && R.Length-P.S<55.) continue;
            const auto Clear=[&](const auto& B){return !B.Active() || Sq(B.Car.X-P.X,B.Car.Y-P.Y)>14.*14.;};
            if (!std::all_of(Units.begin(),Units.end(),Clear) ||
                !std::all_of(Traffic.Slots.begin(),Traffic.Slots.end(),Clear)) continue;
            const double H=R.Bearing(P.S),Gap=std::sqrt(D);
            const double Dx=Destination.X-P.X,Dy=Destination.Y-P.Y;
            const double Aim=(Dx*std::cos(H)+Dy*std::sin(H))/std::max(1.,std::hypot(Dx,Dy));
            const double Preferred=Rank==0 ? 68. : 78.+15.*Rank;
            const double Cost=std::abs(Gap-Preferred)+42.*(1.-Aim)+
                (Rank==1 && Orderly.Junction ? (P.Path==Ahead.Path ? 32. : 0.) :
                 P.Path==Orderly.Goal.Path ? 0. : 24.)+
                (Rank ? .48*std::hypot(Dx,Dy) : 0.);
            if(Cost<Score && Offscreen(R.Sample(P.S,6),Scene)) { Best=&P; Score=Cost; }
        }
        if (!Best) return;
        A.Path=Best->Path;
        A.S=Best->S;
        A.Car=Traffic.Roads[A.Path].Sample(A.S,Model(I)==18 ? 1 : 6);
        // Вновь назначенный экипаж мог уже тормозить до выхода в зону погони.
        const auto Spec=Limits(Model(I));
        const double Cruise=std::clamp(std::hypot(Target.Vx,Target.Vy)+4.,10.,18.);
        const auto Plan=PatrolBend::Approach(Traffic.Roads[A.Path],A.S,Cruise,
            Spec.Brake*(1.-.32*Wet),Spec.Grip*(1.-.34*Wet),true,1.e6);
        A.Car.Speed=std::min(Cruise,Plan.Limit);
        A.Retry=0.;
    }

    double PassingLane(const Flow& F,int I,const World& Scene) const
    {
        const auto& A=Units[I];
        const auto& R=F.Roads[A.Path];
        const auto P=R.Sample(A.S,6);
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        for(double Side:{-3.6,3.6})
        {
            Pose Outer=P;
            Outer.X-=Side*S;
            Outer.Y+=Side*C;
            const auto Lane=Locate(F,PosadkaTraffic::Body(Outer));
            if(Lane.Path==A.Path || Lane.Gap>.85 || std::abs(Lane.Alignment)<.97) continue;
            const auto Free=[&](const auto& B)
            {
                if(!B.Active() || &B.Car==&A.Car) return true;
                const double X=B.Car.X-Outer.X,Y=B.Car.Y-Outer.Y;
                return X*C+Y*S< -12. || X*C+Y*S>49.+B.Car.Speed*4. || std::abs(Y*C-X*S)>2.35;
            };
            if(!std::all_of(F.Slots.begin(),F.Slots.end(),Free) ||
               !std::all_of(Units.begin(),Units.end(),Free)) continue;
            Outer.X+=12.*C;
            Outer.Y+=12.*S;
            if(Scene.Blocked && Scene.Blocked(Scene.Context,I,A.Car,Outer)) continue;
            return Side;
        }
        return 0.;
    }

    void Move(int I,int Rank,const Flow& Traffic,const Occupant& Player,const Occupant* Walker,const Occupant& Target,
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
            if (A.SlideTime>4. && Gap>38. && Offscreen(P,Scene)) { Retire(I); return; }
        }
        else
        {
            const auto& Lane=Traffic.Roads[A.Path];
            const auto At=Lane.At(A.S);
            const double H=Lane.Bearing(A.S);
            A.S=Lane.Wrap(A.S+(P.X-At.X)*std::cos(H)+(P.Y-At.Y)*std::sin(H));
            const Handling Spec=Limits(Model(I));
            const double Decel=Spec.Brake*(1.-.32*Wet),Grip=Spec.Grip*(1.-.34*Wet);
            const double C=std::cos(P.Heading),S=std::sin(P.Heading);
            const double Lead=(Target.X-P.X)*C+(Target.Y-P.Y)*S;
            const double Parallel=Target.Vx*C+Target.Vy*S;
            A.PlanTime-=Dt;
            A.Locked=std::max(0.,A.Locked-Dt);
            const bool Released=I>=Stars || AtBank(I);
            if(Released)
            {
                A.Task={};
                A.Next={};
            }
            else if(A.PlanTime<=0.)
            {
                A.Task=Assign(Traffic,Ahead,Target,Lost,Rank,A.Path);
                A.Next=RouteTo(Traffic,A.Path,A.S,A.Task.Goal);
                A.PlanTime=.25;
            }
            // Смена полосы меняет только точку наведения. На развороте
            // сначала вписываемся в дугу, затем разрешаем следующий манёвр.
            double Crossing=A.Next.Path<0 ? 1.e6 : Forward(Lane,A.S,A.Next.Entry);
            if(A.Next.Path>=0 && Crossing<5. && Crossing>=-3. && !A.Locked)
            {
                const auto& Exit=Traffic.Roads[A.Next.Path];
                const auto Join=Exit.At(A.Next.Exit+4.);
                const double Lateral=(Join.Y-P.Y)*C-(Join.X-P.X)*S;
                A.SteeringSide=Lateral<0. ? -1 : 1;
                A.Path=A.Next.Path;
                A.S=A.Next.Exit;
                A.Next={};
                A.Locked=1.4;
                A.PlanTime=0.;
                Crossing=0.;
            }
            const auto& R=Traffic.Roads[A.Path];
            double Goal=Released ? 12. : Spec.Maximum;
            const auto Follow=[&](double Free,double OtherSpeed)
            {
                const double Speed=std::max(0.,OtherSpeed);
                const double Stop=std::sqrt(Speed*Speed+1.75*Decel*std::max(0.,Free));
                Goal=std::min({Goal,Stop,std::max(0.,Speed+.9*Free)});
            };
            const bool InLane=!A.Locked && !A.Reverse && !A.Bypass && !A.Side && Crossing>12.;
            const auto Plan=PatrolBend::Approach(R,A.S,P.Speed,Decel,Grip,InLane,Crossing);
            const bool Bend=Plan.Near;
            Goal=std::min(Goal,Plan.Limit);
            if(!R.Loop && A.Next.Path<0) Follow(R.Length-A.S-2.,0.);
            const double Look=Bend ? std::clamp(2.+P.Speed*.2,3.,5.) : std::clamp(4.+P.Speed*.52,5.,19.);
            Pose Aim=R.Sample(A.S+Look,6);
            // Только ведущий смещается к видимой цели на обочине.
            // Срезать квартал напрямую к точке за домом запрещено.
            if(!Bend && !Released && InSight && Lead>=0. && Gap<27. && !Rank && A.Path==Ahead.Path &&
               Ahead.Gap<7. && Crossing>Look && !A.Locked)
            {
                Aim.X=Target.X+.25*Target.Vx;
                Aim.Y=Target.Y+.25*Target.Vy;
            }
            if(!Released && InSight && Lead>=0. && std::abs((Target.Y-P.Y)*C-(Target.X-P.X)*S)<2.5)
                Follow(Gap-5.3,Parallel);
            if((Rank || !InSight) && A.Task.Goal.Path==A.Path)
            {
                const double Left=Forward(R,A.S,A.Task.Goal.S);
                if(Left>=-3.) Follow(Left,0.);
            }

            // Обходим затор только по параллельной полосе этой же улицы.
            // Проверяем просвет спереди и сзади, включая встречный поток.
            A.HoldSide=std::max(0.,A.HoldSide-Dt);
            if(!A.HoldSide) A.Bypass=0.;
            auto WatchCar=[&](const auto& B)
            {
                if(!B.Active() || &P==&B.Car) return;
                const double X=B.Car.X-P.X,Y=B.Car.Y-P.Y;
                const double AheadBy=X*C+Y*S;
                if(AheadBy<=0 || AheadBy>145. || std::abs(Y*C-X*S)>2.2) return;
                if(!A.Bypass && AheadBy<35. && AheadBy>7. && Crossing>45. &&
                   (B.Car.Wreck || B.Car.Speed<1.) && !A.Locked)
                    A.Bypass=PassingLane(Traffic,I,Scene);
                if(A.Bypass && (B.Car.Wreck || B.Car.Speed<1.) && AheadBy<40.)
                {
                    A.HoldSide=std::max(A.HoldSide,2.2);
                    Goal=std::min(Goal,10.-2.*Wet);
                    return;
                }
                const auto Velocity=PosadkaTraffic::Body(B.Car);
                Follow(AheadBy-(B.Car.Wreck || B.Car.Speed<1. ? 13. : 6.),Velocity.Vx*C+Velocity.Vy*S);
            };
            for(const auto& B:Traffic.Slots) WatchCar(B);
            for(const auto& B:Units) WatchCar(B);
            A.Side+=std::clamp(A.Bypass-A.Side,-2.8*Dt,2.8*Dt);
            Aim.X-=A.Side*std::sin(Aim.Heading);
            Aim.Y+=A.Side*std::cos(Aim.Heading);
            // Уточняем ширину раз в 0,1 с только на дуге. Поправка
            // действует на точку наведения, перемещение остаётся физическим.
            A.RoomTime-=Dt;
            if(!Bend || A.Bypass || A.Side || R.Narrow.Contains(A.S))
                A.DesiredRoom=A.RoomTime=0.;
            else if(A.RoomTime<=1.e-9)
            {
                A.DesiredRoom=std::max(PatrolBend::SideRoom(Traffic,A.Path,Aim),
                    PatrolBend::SideRoom(Traffic,A.Path,R.Sample(A.S,6)));
                A.RoomTime=.1;
            }
            A.Room=InLane ? A.Room+std::clamp(A.DesiredRoom-A.Room,-.6*Dt,.6*Dt) : 0.;
            Aim.X-=A.Room*std::sin(Aim.Heading);
            Aim.Y+=A.Room*std::cos(Aim.Heading);
            if(Scene.Guide) Scene.Guide(Scene.Context,P,Aim,Goal,Wet);

            const double Error=std::remainder(std::atan2(Aim.Y-P.Y,Aim.X-P.X)-P.Heading,6.283185307179586);
            const double Range=std::max(3.,std::hypot(Aim.X-P.X,Aim.Y-P.Y));
            double Steering=std::clamp(std::atan2(2.*Spec.Wheelbase*std::sin(Error),Range),-.58,.58);
            if(std::abs(Error)>1.25)
            {
                Steering=.58*(std::abs(Error)>2.8 ? A.SteeringSide : (Error<0. ? -1 : 1));
                Goal=std::min(Goal,4.5);
            }
            // Короткая сдача назад при упоре в стену или кузов. Применяем
            // те же проверки контакта и пределы ускорения, что и вперёд.
            if(A.Reverse>0.)
            {
                Goal=std::min(2.6,Decel*A.Reverse);
                Steering=-.52*A.SteeringSide;
                A.Reverse=std::max(0.,A.Reverse-Dt);
            }
            Q.Steer+=std::clamp(Steering-P.Steer,-2.5*Dt,2.5*Dt);
            const double Accel=Spec.Launch*(1.-.27*Wet)*std::max(.18,1.-.86*P.Speed/Spec.Maximum);
            Q.Speed+=std::clamp(Goal-P.Speed,-Decel*Dt,Accel*Dt);
            Q.Brake=Q.Speed<P.Speed-.01;
            Q.ReverseMotion=A.Reverse>0.;
            const double Signed=Q.SignedSpeed();
            const double MaxYaw=std::min(1.25,Grip/std::max(Q.Speed,1.));
            Q.Heading+=std::clamp(Signed*std::tan(Q.Steer)/Spec.Wheelbase,-MaxYaw,MaxYaw)*Dt;
            Q.X+=Signed*std::cos(Q.Heading)*Dt;
            Q.Y+=Signed*std::sin(Q.Heading)*Dt;
        }

        auto Deeper=[&](const Occupant& B)
        {
            const double D=PosadkaTraffic::Overlap(Q,B);
            return D>0. && D>PosadkaTraffic::Overlap(P,B);
        };
        bool Blocked=Walker && (Deeper(*Walker) || Deeper(Player));
        if (Scene.Companion && Deeper(*Scene.Companion)) Blocked=true;
        for (const auto& B:Traffic.Slots) if (B.Active() && Deeper(PosadkaTraffic::Body(B.Car))) Blocked=true;
        for (const auto& B:Units) if (B.Active() && &B!=&A && Deeper(PosadkaTraffic::Body(B.Car))) Blocked=true;
        if (P.Wreck && Deeper(Player)) Blocked=true;
        if (!Blocked && Scene.Blocked) Blocked=Scene.Blocked(Scene.Context,I,P,Q);
        if (Blocked)
        {
            P.Brake=true;
            P.Speed=P.Spin=P.SlideX=P.SlideY=0.;
            P.ReverseMotion=false;
        }
        else
        {
            if (P.Wreck)
            {
                const double Mid=.5*(P.Heading+Q.Heading);
                Q.Distance+=(Q.X-P.X)*std::cos(Mid)+(Q.Y-P.Y)*std::sin(Mid);
            }
            else Q.Distance+=Q.SignedSpeed()*Dt;
            P=Q;
            if (!P.Wreck && !Walker && Sq(P.X-Player.X,P.Y-Player.Y)<49. && Scene.Impact) Scene.Impact(Scene.Context,I,P);
        }
        A.Stopped=P.Speed<.3 ? A.Stopped+Dt : 0.;
        if(Blocked && !P.Wreck && !A.Reverse && A.Stopped>2.5)
        {
            A.Reverse=1.8;
            A.SteeringSide=-A.SteeringSide;
            A.Stopped=0.;
            A.PlanTime=0.;
        }
    }
};
}
