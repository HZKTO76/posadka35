// Брызги из пятен контакта. Мировые координаты UE, см, секунды. Порядок FL FR RL RR.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace PosadkaSpray
{
struct Vec
{
    double X=0, Y=0, Z=0;

    Vec operator+(Vec B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Vec operator-(Vec B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Vec operator*(double K) const { return {X*K,Y*K,Z*K}; }
    double Dot2(Vec B) const { return X*B.X+Y*B.Y; }
    bool Finite() const { return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z); }
};

struct Wheel
{
    Vec Ground, Forward;
    bool Contact=false, Soil=false;
};

struct Particle
{
    Vec Center, Velocity;
    double Radius, Alpha;
    bool Mist, Soil;
    int Source;
};

struct Plume
{
    static constexpr int Limit=960;
    std::span<const Particle> Particles() const { return Visible; }

    void Reset()
    {
        Visible.clear();
        Seeds.clear();
        Nozzles={};
        Remainder=0;
        Random=35213;
        Started=false;
    }

    // Нулевой шаг замораживает и траектории, и расход. После загрузки,
    // телепорта или слишком длинного пропуска нужна новая пара положений.
    void Tick(double Dt,double Wet,const std::array<Wheel,4>& Wheels,double Budget=1.)
    {
        if (!(Dt>0)) return;
        auto Now=Wheels;
        for (Wheel& W : Now)
            if (!W.Ground.Finite() || !W.Forward.Finite()) W={};
        if (!Started || Dt>.25 || Jumped(Now,Dt))
        {
            Reset();
            Previous=Now;
            Sampled=Now;
            Started=true;
            return;
        }

        // Уже вылетевшие капли не привязаны к машине и живут даже после остановки.
        Visible.clear();
        std::size_t Active=0;
        for (Seed& Drop : Seeds)
        {
            Drop.Age+=Dt;
            if (Project(Drop)) Seeds[Active++]=Drop;
        }
        Seeds.resize(Active);

        // Контакт дискретизируем с частотой физики. Внутри каждого отрезка
        // у каждой капли свой момент выброса, положение считаем на время кадра.
        const double Water=std::isfinite(Wet) ? Smooth(.39,.94,Wet) : 0.;
        const double Density=std::isfinite(Budget) ? Unit(Budget) : 0.;
        Remainder+=Dt;
        while (Remainder+1.e-10>=Step)
        {
            Remainder=std::max(0.,Remainder-Step);
            const double T=std::clamp(1.-Remainder/Dt,0.,1.);
            auto Frame=Now;
            for (int I=0;I<4;++I)
            {
                const Wheel& A=Previous[I];
                const Wheel& B=Now[I];
                if (!A.Contact || !B.Contact) continue;
                Frame[I].Ground=A.Ground+(B.Ground-A.Ground)*T;
                Frame[I].Forward=A.Forward+(B.Forward-A.Forward)*T;
            }
            const Vec Slope=Gradient(Frame);
            for (int I=0;I<4;++I)
            {
                if (Water>.01 && Density>0. && Sampled[I].Contact && Frame[I].Contact)
                    Emit(I,Frame[I],Slope,Water,Density);
                else Nozzles[I]={};
            }
            Sampled=Frame;
        }
        // Даже короткий отрыв между двумя шагами разрывает след.
        for (int I=0;I<4;++I) if (!Now[I].Contact) Sampled[I].Contact=false;
        Previous=Now;
    }

private:
    static constexpr double Step=1./120.;
    struct Emitter
    {
        double Credit=0, Speed=0, Brake=0;
    };
    struct Seed
    {
        Vec Origin, Initial, Slope;
        double Age, Life, Drag, Size, Opacity;
        bool Mist, Soil;
        int Source;
    };
    std::array<Wheel,4> Previous{}, Sampled{};
    std::array<Emitter,4> Nozzles{};
    std::vector<Seed> Seeds;
    std::vector<Particle> Visible;
    double Remainder=0;
    std::uint32_t Random=35213;
    bool Started=false;

    static double Unit(double Value) { return std::clamp(Value,0.,1.); }
    static double Smooth(double Lo,double Hi,double Value)
    {
        const double T=Unit((Value-Lo)/(Hi-Lo));
        return T*T*(3.-2.*T);
    }
    double Range(double Lo=0,double Hi=1)
    {
        Random=Random*1664525u+1013904223u;
        return Lo+(Hi-Lo)*(double(Random>>8)/16777216.);
    }
    bool Jumped(const std::array<Wheel,4>& Now,double Dt) const
    {
        const double MaxTravel=24.+12000.*Dt;
        for (int I=0;I<4;++I)
        {
            if (!Previous[I].Contact || !Now[I].Contact) continue;
            const Vec D=Now[I].Ground-Previous[I].Ground;
            if (D.Dot2(D)>MaxTravel*MaxTravel || std::abs(D.Z)>70.+4200.*Dt) return true;
        }
        return false;
    }

    // Локальная плоскость улицы для движения и отсечения. Свободное колесо
    // в уклон не входит. На трёх пятнах всё ещё можно найти обе производные.
    static Vec Gradient(const std::array<Wheel,4>& Frame)
    {
        for (int I=0;I<4;++I)
        {
            if (!Frame[I].Contact || !Frame[I^1].Contact || !Frame[I^2].Contact) continue;
            const Vec A=Frame[I^1].Ground-Frame[I].Ground, B=Frame[I^2].Ground-Frame[I].Ground;
            const double Det=A.X*B.Y-B.X*A.Y;
            if (std::abs(Det)<100.) continue;
            const Vec G={(A.Z*B.Y-B.Z*A.Y)/Det,(B.Z*A.X-A.Z*B.X)/Det,0};
            if (G.Dot2(G)<.36) return G;
        }
        return {};
    }

    // Решение dv/dt = g - drag*v из js/tyrespray.js. Включая сопротивление
    // вертикальному движению. Радиус облака растёт, прозрачность увеличивается.
    bool Project(const Seed& D)
    {
        if (D.Age>=D.Life) return false;
        const double Decay=std::exp(-D.Drag*D.Age), Travel=(1.-Decay)/D.Drag;
        Vec Delta=D.Initial*Travel;
        Delta.Z-=981.*(D.Age-Travel)/D.Drag;
        const double Height=2.3+Delta.Z-D.Slope.Dot2(Delta);
        if (Height<=0.) return false;
        Vec Velocity=D.Initial*Decay;
        Velocity.Z-=981.*Travel;
        const double Spread=D.Mist ? 1.+std::min(1.4,7.*D.Age) : 1.;
        const double Alpha=D.Opacity*(1.-Smooth(.04,1.,D.Age/D.Life))*Unit(Height/1.8)/Spread;
        if (Alpha<.001) return false;
        Visible.push_back({D.Origin+Delta,Velocity,D.Size*Spread,Alpha,D.Mist,D.Soil,D.Source});
        return true;
    }

    void Emit(int I,const Wheel& W,Vec Slope,double Water,double Density)
    {
        Emitter& E=Nozzles[I];
        const Vec A=Sampled[I].Ground, Delta=W.Ground-A;
        const double Speed=std::sqrt(Delta.Dot2(Delta))/Step;
        if (!(Speed>230. && Speed<15000.)) { E={}; return; }
        const Vec V={Delta.X/Step,Delta.Y/Step,0.};
        const double Length=std::sqrt(W.Forward.Dot2(W.Forward));
        const Vec F=Length>1.e-5 ? Vec{W.Forward.X/Length,W.Forward.Y/Length,0} : V*(1./Speed);
        const Vec Right={-F.Y,F.X,0};
        const double Along=V.Dot2(F), Across=V.Dot2(Right);
        // При сильном заносе шлейф постепенно переходит с оси шины на
        // направление скольжения. На задней передаче срез воды перед колесом.
        const double Roll=Unit(std::abs(Along)/Speed);
        const Vec Trail=F*(Along/Speed)+V*((1.-Roll)/Speed);
        const double Slip=Unit(std::abs(Across)/1200.);
        E.Brake+=.14*(Unit((E.Speed-Speed)/(1250.*Step))-E.Brake);
        E.Speed=Speed;
        const double Fast=Unit((Speed-200.)/2300.);
        const double Ripple=std::sin(W.Ground.X*.0084-W.Ground.Y*.0069);
        const double Flow=Water*(.77+.23*Ripple*Ripple)*(1.+(I<2 ? .12 : -.12)*E.Brake);
        const double Rate=W.Soil ? 375.*(1.+.55*Slip) : 620.*(1.+.28*Slip);
        E.Credit+=Step*Density*std::min(700.,Rate*Flow*Fast);
        const int N=int(E.Credit);
        E.Credit-=N;
        if (!N || Seeds.size()>=Limit) return;
        if (Seeds.capacity()<Limit) { Seeds.reserve(Limit); Visible.reserve(Limit); }
        for (int J=0;J<N && Seeds.size()<Limit;++J)
        {
            const double Q=(J+Range())/N;
            const bool Mist=Range()<.55;
            const double Side=I%2 ? 1. : -1.;
            const double Edge=Range()<.84 ? Side : -Side;
            const Vec Offset=Right*(Edge*Range(4.5,10.6))-Trail*Range(4.,14.5);
            Vec Origin=A+Delta*Q+Offset;
            Origin.Z+=2.3+Slope.Dot2(Offset);
            const double Lateral=Edge*(42.+510.*Fast)*Range(.14,1.);
            const double Carry=Mist ? Range(.30,.74) : W.Soil ? Range(-.09,.20) : Range(.01,.37);
            Vec Initial=V*Carry+Right*Lateral;
            const double Lift=(W.Soil ? 95.+Fast*((Mist ? 560. : 400.)+160.*Slip)
                                      : 55.+Fast*((Mist ? 450. : 310.)+100.*Slip+40.*E.Brake))*Range(.18,1.);
            Initial.Z=Lift+Slope.Dot2(Initial);
            const double Drag=Mist ? Range(5.,9.) : W.Soil ? Range(.5,1.65) : Range(.78,2.6);
            const double Life=std::min(W.Soil ? (Mist ? .46 : .51) : (Mist ? .43 : .36),.064+.002*Lift);
            // У CPU меньше частиц, чем у WebGL. Взвесь покрывает больший угол веера.
            const double Size=W.Soil ? (Mist ? Range(3.,6.2) : Range(.45,1.2))
                                     : (Mist ? Range(2.8,5.8) : Range(.24,.65));
            const double Opacity=W.Soil ? (Mist ? Range(.11,.22) : Range(.58,.95))
                                        : (Mist ? Range(.068,.15) : Range(.32,.77));
            const Seed D{Origin,Initial,Slope,Remainder+(1.-Q)*Step,Life,Drag,Size,
                         Opacity*(.46+.54*Unit(Flow)),Mist,W.Soil,I};
            if (Project(D)) Seeds.push_back(D);
        }
    }
};
}
