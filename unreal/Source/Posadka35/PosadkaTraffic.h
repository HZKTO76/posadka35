// Небольшой поток на полосах Харовска. Мировые метры UE, положительный поворот вправо.
#pragma once
#include "PosadkaSignal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace PosadkaTraffic
{
struct Pose
{
    double X=0,Y=0,Heading=0,Speed=0,Steer=0,Distance=0;
    int Type=0;
    bool Brake=false;
    bool Wreck=false;
    double SlideX=0,SlideY=0,Spin=0;
    // Speed остаётся модулем для расчёта разгона, торможения и радиуса поворота.
    bool ReverseMotion=false;
    double SignedSpeed() const { return ReverseMotion ? -Speed : Speed; }
};
struct Point
{
    double X,Y,Limit,S;
};
struct Junction
{
    int Id=0, Axis=0;
    double Gap=0;
};
struct Route
{
    std::vector<Point> Path;
    std::vector<Junction> Lights;
    double Length=0;
    bool Loop=false;
    // На отмеченном отрезке держим траекторию в пределах полосы.
    // Локальные препятствия имеют свой предел даже при преследовании.
    struct NarrowSection
    {
        double Begin=0.,End=0.,HazardLimit=0.;
        bool Contains(double S) const { return End>Begin && S>=Begin && S<=End; }
    } Narrow{};

    double Wrap(double S) const
    {
        if (!Loop) return std::clamp(S,0.,Length);
        return S-Length*std::floor(S/Length);
    }
    Point At(double S) const
    {
        S=Wrap(S);
        const auto It=std::upper_bound(Path.begin()+1,Path.end()-1,S,
            [](double D,const Point& P){ return D<P.S; });
        const auto& A=*(It-1);
        const auto& B=*It;
        const double T=(S-A.S)/(B.S-A.S);
        return {A.X+(B.X-A.X)*T,A.Y+(B.Y-A.Y)*T,A.Limit+(B.Limit-A.Limit)*T,S};
    }
    double Bearing(double S) const
    {
        // За краем сохраняем конечную касательную. Две одинаковые
        // точки дали бы ложный поворот к курсу 0 в прогнозе торможения.
        if (!Loop) S=Wrap(S);
        const Point A=At(S-1.32), B=At(S+1.32);
        return std::atan2(B.Y-A.Y,B.X-A.X);
    }
    Pose Sample(double S,int Type) const
    {
        const auto P=At(S);
        const double H=Bearing(S);
        const double Turn=std::remainder(Bearing(S+2.5)-H,6.283185307179586);
        return {P.X,P.Y,H,0,std::clamp(std::atan(Turn),-.6,.6),0,Type,false};
    }
    // Задняя ось должна покинуть перекрёсток до передачи приоритета.
    Junction Near(double S) const
    {
        if (Lights.empty()) return {};
        const auto It=std::lower_bound(Lights.begin(),Lights.end(),S-7.,
            [](const Junction& J,double D){return J.Gap<D;});
        if (It==Lights.end() && !Loop) return {};
        auto J=It==Lights.end() ? Lights.front() : *It;
        J.Gap+= (It==Lights.end() ? Length : 0.)-S;
        if (Loop && S<7. && Lights.back().Gap-Length-S>=-7.)
        {
            J=Lights.back();
            J.Gap-=Length+S;
        }
        return J.Gap<65. ? J : Junction{};
    }
};

// Границы в файле проверяем до выделения памяти. При сбое сохраняем старый граф.
inline bool Decode(const std::uint8_t* Data,std::size_t Size,std::vector<Route>& Dest)
{
    if (!Data || Size<12 || Size>32*1024*1024 || std::memcmp(Data,"P35T",4)) return false;
    std::size_t Offset=4;
    auto Word=[&](){
        std::uint32_t V;
        std::memcpy(&V,Data+Offset,4);
        Offset+=4;
        return V;
    };
    auto Real=[&](){
        float V;
        std::memcpy(&V,Data+Offset,4);
        Offset+=4;
        return double(V);
    };
    if (Word()!=1) return false;
    const auto Count=Word();
    if (!Count || Count>4096) return false;
    std::vector<Route> Result(Count);
    for (Route& R:Result)
    {
        if (Offset+8>Size) return false;
        const auto N=Word(), Loop=Word();
        if (N<2 || N>150000 || Loop>1 || N>(Size-Offset)/20) return false;
        R.Loop=Loop!=0;
        R.Path.reserve(N+Loop);
        for (std::uint32_t I=0;I<N+Loop;++I)
        {
            Point P=I==N ? R.Path.front() : Point{Real(),Real(),Real(),0};
            const auto Id=I==N ? 0u : Word(), Axis=I==N ? 0u : Word();
            if (!(std::abs(P.X)<10000. && std::abs(P.Y)<10000. && P.Limit>0. && P.Limit<=40.) ||
                Id>100000 || Axis>2 || (Axis && !Id)) return false;
            if (I)
            {
                auto& A=R.Path.back();
                const double D=std::hypot(P.X-A.X,P.Y-A.Y);
                if (D<.001 || D>350.) return false;
                R.Length+=D;
            }
            P.S=R.Length;
            R.Path.push_back(P);
            if (Id) R.Lights.push_back({int(Id),int(Axis),P.S});
        }
        if (R.Length<22. || R.Length>100000.) return false;
    }
    if (Offset!=Size) return false;
    Dest.swap(Result);
    return true;
}
struct Occupant
{
    double X,Y,Heading,Vx,Vy;
    bool Foot=false;
    double HalfLength=2.34,HalfWidth=.95;
};
struct Agent
{
    int Path=-1;
    double S=0,Cruise=1;
    Pose Car;
    Junction Next;
    int Committed=0;
    double Delay=0.;
    double Pickup=-1.,Dwell=0.;
    bool Active() const { return Path>=0; }
    bool Taxi() const { return Active() && Pickup>=0.; }
};
inline double Sq(double X,double Y) { return X*X+Y*Y; }
// Наименьшее перекрытие проекций. При ударе кузова уже могут находиться
// внутри защитного зазора. Их следует выпускать из контакта.
inline double Overlap(const Pose& A,const Occupant& B)
{
    const double X=B.X-A.X,Y=B.Y-A.Y;
    if (Sq(X,Y)>36.) return 0.;
    const double C=std::cos(A.Heading),S=std::sin(A.Heading);
    if (B.Foot) return std::min(2.84-std::abs(X*C+Y*S),1.47-std::abs(Y*C-X*S));
    const double U=std::cos(B.Heading),V=std::sin(B.Heading);
    const double K=std::abs(C*U+S*V),L=std::abs(C*V-S*U);
    // Для двух разных кузовов проекции на четыре оси различны.
    return std::min({2.34+B.HalfLength*K+B.HalfWidth*L-std::abs(X*C+Y*S),
                     .95+B.HalfWidth*K+B.HalfLength*L-std::abs(Y*C-X*S),
                     B.HalfLength+2.34*K+.95*L-std::abs(X*U+Y*V),
                     B.HalfWidth+.95*K+2.34*L-std::abs(Y*U-X*V)});
}
inline bool Touch(const Pose& A,const Occupant& B) { return Overlap(A,B)>0.; }
inline Occupant Body(const Pose& P)
{
    if (P.Wreck) return {P.X,P.Y,P.Heading,P.SlideX,P.SlideY};
    return {P.X,P.Y,P.Heading,P.SignedSpeed()*std::cos(P.Heading),P.SignedSpeed()*std::sin(P.Heading)};
}

// Начало поездки по ключу -Crossing. Точка на правой полосе перед переходом.
inline constexpr Occupant CrossingStart{67.46,-953.62,-1.51129,0.,0.};

struct Flow
{
    static constexpr int Capacity=9;
    static constexpr double EndMargin=6., DespawnDistance=265.;
    static constexpr double Tick=1./60.;
    std::array<Agent,Capacity> Slots{};
    std::vector<Route> Roads;
    double Seconds=0,Remaining=0;
    int Counter=0;
    std::uint32_t Seed=35;
    bool (*Obstructed)(void*,int,const Pose&,const Pose&)=nullptr;
    void* Context=nullptr;
    struct Site { int Path; double S,X,Y; };
    std::vector<Site> Sites;
    static constexpr int Model(int I) { return I%5+1; }
    int Reserved=-1;
    bool Load(const std::uint8_t* Data,std::size_t Size)
    {
        if (!Decode(Data,Size,Roads)) return false;
        Reserved=-1;
        Slots.fill({});
        Sites.clear();
        for (int I=0;I<int(Roads.size());++I)
        {
            const Route& R=Roads[I];
            for (double S=44.;S<R.Length-(R.Loop ? 0. : 48.);S+=10.)
            {
                auto J=R.Near(S);
                if (J.Id && J.Gap<(J.Axis ? 34. : 14.)) continue;
                auto P=R.At(S);
                Sites.push_back({I,S,P.X,P.Y});
            }
        }
        return !Sites.empty();
    }
    double Draw()
    {
        Seed=Seed*1664525u+1013904223u;
        return (Seed>>8)/16777216.;
    }
    void Populate(const Occupant& Player,const Occupant* Walker,bool Initial,std::span<const Occupant> Others={})
    {
        const auto& Center=Walker ? *Walker : Player;
        for (int I=0;I<Capacity;++I)
        {
            auto& A=Slots[I];
            if (A.Active() || I==Reserved) continue;
            double Best=1e8;
            const Site* Pick=nullptr;
            for (auto& P:Sites)
            {
                const double X=P.X-Center.X,Y=P.Y-Center.Y,D=Sq(X,Y);
                if (D>235.*235. || D<(Initial ? 18.*18. : 148.*148.) ||
                    (Walker && Sq(P.X-Player.X,P.Y-Player.Y)<15.*15.)) continue;
                bool Free=true;
                for (const Agent& B:Slots)
                    if (B.Active() && Sq(P.X-B.Car.X,P.Y-B.Car.Y)<24.*24.) { Free=false; break; }
                for (const auto& B:Others)
                    if (Sq(P.X-B.X,P.Y-B.Y)<24.*24.) { Free=false; break; }
                if (!Free) continue;
                const Route& R=Roads[P.Path];
                // В пределах диаметра активной области оставляем места
                // для встречного и поперечного потока у открытого конца.
                if (!R.Loop && R.Length-P.S<2.*DespawnDistance)
                {
                    int Arriving=0;
                    for (const Agent& B:Slots)
                        if (B.Path==P.Path && R.Length-B.S<2.*DespawnDistance) ++Arriving;
                    if (Arriving>=Capacity/2) continue;
                }
                const double H=R.Bearing(P.S);
                const double Aim=-(X*std::cos(H)+Y*std::sin(H))/std::sqrt(D);
                const double Forward=(X*std::cos(Center.Heading)+Y*std::sin(Center.Heading))/std::sqrt(D);
                const double Ideal=Initial ? 27.+I*19. : 180.;
                // Ближайшие полосы заполняем в обе стороны. Вдали чаще направляем
                // машины к наблюдателю, не наращивая очередь за припаркованным игроком.
                double Bias=Initial ? (I%2 ? -13. : 11.) : 59.;
                if (!Initial && Aim>.95)
                    for (const Agent& B:Slots)
                        if (B.Active() && B.Path==P.Path && B.Car.Speed<.3) Bias=-30.;
                const double Cost=std::abs(std::sqrt(D)-Ideal)+Draw()*12.-Aim*Bias-
                    (Initial && I<4 ? 21.*Forward : 0.)+(!R.Loop && R.Length-P.S<135. ? 90. : 0.);
                if (Cost<Best) { Pick=&P; Best=Cost; }
            }
            if (!Pick) break;
            A.Path=Pick->Path;
            A.S=Pick->S;
            const Route& R=Roads[A.Path];
            A.Car=R.Sample(A.S,Model(I));
            A.Cruise=.83+Draw()*.17;
            A.Car.Speed=std::min(8.,R.At(A.S).Limit*A.Cruise);
            A.Next=R.Near(A.S);
        }
    }
    void Reset(const Occupant& Player)
    {
        Slots.fill({});
        Seed=35;
        Seconds=Remaining=0.;
        Counter=0;
        Populate(Player,nullptr,true);
    }
    // В очереди за последним перекрёстком оставляем 17,85 м от узла
    // и по 6,25 м на каждый габарит с запасом до впереди стоящего.
    bool Hold(const Agent& A) const
    {
        if (A.Path<0 || A.Car.Wreck || !A.Next.Id) return false;
        const auto& R=Roads[A.Path];
        if (R.Loop || R.Lights.empty()) return false;
        const auto& J=R.Lights.back();
        if (A.Next.Id!=J.Id || A.Next.Gap<(J.Axis ? 17. : 8.)) return false;
        const double RemainingToStop=R.Length-EndMargin-J.Gap;
        if (RemainingToStop>=17.85+6.25*(Capacity-1)) return false;
        int Ahead=0;
        for (const auto& B:Slots)
            if (B.Active() && B.Path==A.Path && B.S>A.S) ++Ahead;
        return RemainingToStop<17.85+6.25*Ahead;
    }
    bool Wait(Agent& A) const
    {
        if (A.Car.Wreck) return false;
        const auto J=A.Next;
        if (J.Id!=A.Committed) A.Committed=0;
        if (!J.Axis || A.Car.Speed>.2 || J.Gap<10.) A.Delay=0.;
        if (!J.Id || J.Gap<(J.Axis ? 17. : 8.)) return false;
        if (PosadkaSignal::Stop(Seconds,J.Axis))
        {
            // js/signalstop.js. Слишком поздно тормозить на жёлтый — завершаем проезд.
            const double Clearance=J.Gap-16.85;
            const double V=A.Car.Speed;
            const bool Yellow=PosadkaSignal::At(Seconds,J.Axis)==PosadkaSignal::Color::Yellow;
            if ((Yellow || A.Committed) && V>1. && Clearance<V*.16+V*V/8.)
            {
                A.Committed=J.Id;
                return false;
            }
            if (V<.2) A.Delay=.32+std::clamp((Clearance-1.)*.08,0.,3.2);
            return true;
        }
        if (A.Delay>0.)
        {
            A.Delay=std::max(0.,A.Delay-Tick);
            return true;
        }
        for (const auto& B:Slots)
        {
            if (!B.Active() || B.Car.Wreck || &A==&B || B.Next.Id!=J.Id) continue;
            const double Gap=B.Next.Gap;
            if ((J.Axis && J.Axis==B.Next.Axis) || Hold(B)) continue;
            if (Gap<(J.Axis ? 17. : 8.)) return true;
            if (PosadkaSignal::Stop(Seconds,B.Next.Axis)) continue;
            // Основной приоритет у ближайшего. Номер места разрешает точное равенство.
            if (Gap<J.Gap || (Gap==J.Gap && &B<&A)) return true;
        }
        return false;
    }

    void Slide(Agent& A,const Occupant& Player,const Occupant* Walker,double Wet,std::span<const Occupant> Others)
    {
        Pose& P=A.Car;
        A.Next={};
        A.Delay=0.;
        A.Committed=0;
        P.Brake=true;
        P.Speed=std::hypot(P.SlideX,P.SlideY);
        if (P.Speed==0. && P.Spin==0.) return;

        auto Blocked=[&](const Pose& Q)
        {
            auto Deeper=[&](const Occupant& B)
            {
                const double Depth=Overlap(Q,B);
                return Depth>0. && Depth>Overlap(P,B);
            };
            if (Deeper(Player) || (Walker && Deeper(*Walker))) return true;
            for (const auto& B:Others) if (Deeper(B)) return true;
            for (const Agent& B:Slots)
                if (&B!=&A && B.Active() && Deeper(Body(B.Car))) return true;
            return Obstructed && Obstructed(Context,int(&A-Slots.data()),P,Q);
        };
        // Ограничиваем путь угла кузова за одну проверку. При быстром
        // вращении бампер может пересечь препятствие раньше центра.
        const int Steps=int(std::clamp(std::ceil((P.Speed+2.55*std::abs(P.Spin))*Tick/.25),1.,12.));
        const double Dt=Tick/Steps, Drag=9.81*(.73-.29*Wet);
        for (int I=0;I<Steps;++I)
        {
            Pose Q=P;
            // Трение направлено против скольжения в мировых осях. По мере
            // замедления шин всё большая доля трения гасит вращение.
            Q.Speed=std::max(0.,P.Speed-Drag*Dt);
            const double Scale=P.Speed>0. ? Q.Speed/P.Speed : 0.;
            Q.SlideX*=Scale;
            Q.SlideY*=Scale;
            const double Torque=.86*Drag/(1.+.12*P.Speed);
            Q.Spin=std::copysign(std::max(0.,std::abs(P.Spin)-Torque*Dt),P.Spin);
            Q.Heading+=.5*(P.Spin+Q.Spin)*Dt;
            const double DX=.5*(P.SlideX+Q.SlideX)*Dt, DY=.5*(P.SlideY+Q.SlideY)*Dt;
            Q.X+=DX;
            Q.Y+=DY;
            if (Blocked(Q))
            {
                // Если зацепился только поворачивающийся угол, сохраняем
                // поступательное движение от уже существующего контакта.
                Q.Spin=0.;
                Q.Heading=P.Heading;
                if (P.Spin==0. || Blocked(Q))
                {
                    P.Speed=P.SlideX=P.SlideY=P.Spin=0.;
                    return;
                }
            }
            const double Mid=.5*(P.Heading+Q.Heading);
            Q.Distance+=DX*std::cos(Mid)+DY*std::sin(Mid);
            P=Q;
        }
    }

    void Move(Agent& A,const Occupant& Player,const Occupant* Walker,double Wet,std::span<const Occupant> Others)
    {
        if (A.Car.Wreck) { Slide(A,Player,Walker,Wet,Others); return; }
        const auto& R=Roads[A.Path];
        const auto& P=A.Car;
        const double Brake=3.35-1.1*Wet;
        double Speed=R.At(A.S).Limit*A.Cruise*(1.-.16*Wet);
        double Free=100.;
        auto StopBefore=[&](double Gap,double Lead){
            Gap=std::max(0.,Gap);
            Free=std::min(Free,Gap);
            if (Lead<.25)
            {
                // За шаг проходим (V+Vnext)*Tick/2. После него должно
                // хватить места ещё на Vnext²/(2*Brake) до полной остановки.
                const double B=Brake*Tick*.5;
                Speed=std::min(Speed,std::max(0.,std::sqrt(std::max(0.,B*B+2.*Brake*Gap-2.*B*P.Speed))-B));
            }
            else Speed=std::min(Speed,std::sqrt(Lead*Lead+2.*Brake*Gap));
        };
        if (!R.Loop) StopBefore(R.Length-EndMargin-A.S,0.);
        if (A.Dwell>0.)
        {
            StopBefore(A.Pickup-A.S,0.);
            if (A.S>=A.Pickup-.05 && P.Speed<.1) A.Dwell=std::max(0.,A.Dwell-Tick);
        }
        if (Hold(A) || Wait(A))
        {
            StopBefore(A.Next.Gap-(A.Next.Axis ? 17.85 : 8.6),0.);
            if (A.Delay>0.) Speed=0.;
        }
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        auto Follow=[&](const Occupant& Other){
            const double X=Other.X-P.X,Y=Other.Y-P.Y;
            const double Ahead=X*C+Y*S;
            if (Ahead<=0. || Ahead>58. || std::abs(X*S-Y*C)>8.) return;
            // Измеряем просвет вдоль полосы, в том числе на закруглениях.
            const Point Q=R.At(A.S+Ahead);
            const double Side=std::abs((Other.X-Q.X)*S-(Other.Y-Q.Y)*C);
            const double Alignment=std::cos(Other.Heading-P.Heading);
            const double Width=Other.Foot ? 1.65 : 1.05+Other.HalfWidth+.45*(1.-std::abs(Alignment));
            if (Side>=Width) return;
            const double Lead=std::max(0.,C*Other.Vx+S*Other.Vy);
            const double Gap=Ahead-(Other.Foot ? 4.1 : 3.91+Other.HalfLength);
            StopBefore(Gap,Lead);
            if (Lead>.25) Speed=std::min(Speed,Lead+std::max(0.,Gap-Lead*(.92+.4*Wet))*.75);
        };
        Follow(Player);
        if (Walker) Follow(*Walker);
        for (const auto& B:Others) Follow(B);
        for (const auto& B:Slots) if (B.Active() && &B!=&A) Follow(Body(B.Car));
        // Ограничение поперечного ускорения и заблаговременное торможение перед поворотом.
        double Prev=P.Heading;
        for (double D=4.;D<=40.;D+=4.)
        {
            const auto H=R.Bearing(A.S+D);
            const double Curve=std::abs(std::remainder(H-Prev,6.283185307179586))/4.;
            const double Limit=std::min(R.At(A.S+D).Limit,std::sqrt((2.95-.82*Wet)/std::max(.001,Curve)));
            Speed=std::min(Speed,std::sqrt(Limit*Limit+2.*Brake*(D-4.)));
            Prev=H;
        }
        const double V=std::clamp(Speed,P.Speed-(7.4-1.4*Wet)*Tick,P.Speed+2.3*Tick);
        double Step=std::min(Free,(P.Speed+V)*.5*Tick);
        Pose Next=R.Sample(A.S+Step,P.Type);
        // Если игрок догоняет сзади, запрещаем только новое или растущее
        // перекрытие. Иначе машина резко останавливалась до касания бамперов.
        const double Depth=Overlap(Next,Player);
        bool Blocked=(Depth>0. && Depth>=Overlap(P,Player)) || (Walker && Touch(Next,*Walker));
        for (const auto& B:Others)
        {
            const double D=Overlap(Next,B);
            if (D>0. && D>=Overlap(P,B)) { Blocked=true; break; }
        }
        for (const auto& B:Slots)
            if (B.Active() && &A!=&B && Touch(Next,Body(B.Car))) { Blocked=true; break; }
        if (Blocked) { Next=P; Step=0.; }
        Next.Speed=Blocked || Step>=Free ? 0. : V;
        Next.Distance=P.Distance+Step;
        Next.Brake=Next.Speed<.15 || Next.Speed<P.Speed-.35*Tick;
        A.S=R.Wrap(A.S+Step);
        A.Car=Next;
        A.Next=R.Near(A.S);
    }
    void Advance(double Dt,const Occupant& Player,const Occupant* Walker,double Wet,std::span<const Occupant> Others={})
    {
        Remaining+=std::clamp(Dt,0.,.25);
        Wet=std::clamp(Wet,0.,1.);
        const auto& Center=Walker ? *Walker : Player;
        while (Remaining+1e-10>=Tick)
        {
            Remaining-=Tick;
            Seconds+=Tick;
            for (auto& A:Slots)
            {
                if (!A.Active()) continue;
                if (Sq(A.Car.X-Center.X,A.Car.Y-Center.Y)>DespawnDistance*DespawnDistance) { A={}; continue; }
                Move(A,Player,Walker,Wet,Others);
            }
            if (++Counter==30) { Counter=0; Populate(Player,Walker,false,Others); }
        }
    }
};
}
