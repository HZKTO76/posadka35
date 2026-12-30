// Привокзальная улица. Цель занимает штатное место в потоке, едет по
// встречной полосе и ненадолго останавливается забрать пассажира.
#pragma once
#include "PosadkaTraffic.h"
#include "PosadkaLineup.h"

namespace PosadkaStory
{
struct StationRun
{
    using Flow=PosadkaTraffic::Flow;
    using Occupant=PosadkaTraffic::Occupant;
    struct Lane { int Path=-1; double S=0.; };
    std::array<Lane,2> Lanes{};
    double X=0.,Y=0.;
    bool Bound=false;

    // Находим две полосы по привокзальной точке world.json после Extend.
    // Не привязываемся к порядку дорог в файле.
    void Bind(const Flow& F,double WorldX,double WorldY)
    {
        *this={};
        Bound=true;
        X=WorldX;
        Y=WorldY;
        int Count=0;
        for (int I=0;I<int(F.Roads.size()) && Count<2;++I)
        {
            const auto& R=F.Roads[I];
            double Best=4.*4.,S=-1.;
            for (std::size_t J=1;J<R.Path.size();++J)
            {
                const auto& A=R.Path[J-1];
                const auto& B=R.Path[J];
                const double DX=B.X-A.X,DY=B.Y-A.Y,D=PosadkaTraffic::Sq(DX,DY);
                if (D<1.e-8) continue;
                const double T=std::clamp(((X-A.X)*DX+(Y-A.Y)*DY)/D,0.,1.);
                const double Gap=PosadkaTraffic::Sq(X-A.X-T*DX,Y-A.Y-T*DY);
                if (Gap<Best) { Best=Gap; S=A.S+(B.S-A.S)*T; }
            }
            if (S<200. || S+60.>=R.Length) continue;
            if (Count && std::cos(R.Bearing(S)-F.Roads[Lanes[0].Path].Bearing(Lanes[0].S))>-.9) continue;
            Lanes[Count++]={I,S};
        }
    }

    void Reserve(Flow& F,const Occupant& Player,bool Enabled,bool Restart) const
    {
        if (!Enabled || Lanes[1].Path<0 || PosadkaTraffic::Sq(Player.X-X,Player.Y-Y)>440.*440.)
        {
            if (F.Reserved>=0) F.Slots[F.Reserved].Dwell=0.;
            F.Reserved=-1;
            return;
        }
        // Никогда не отнимаем живую машину, в том числе после ДТП.
        // Если обе 2114 видны, ждём обычного освобождения одного из мест.
        if (F.Reserved>=0 && F.Slots[F.Reserved].Taxi()) return;
        int Pick=-1;
        for (int I=0;I<Flow::Capacity;++I)
        {
            if (Flow::Model(I)!=PosadkaLineup::Torp) continue;
            Pick=I;
            if (Restart || !F.Slots[I].Active()) break;
        }
        F.Reserved=Pick;
    }

    void Dispatch(Flow& F,const Occupant& Player,const Occupant* Walker,
                  std::span<const Occupant> Others) const
    {
        if (F.Reserved<0 || F.Slots[F.Reserved].Active() || Lanes[1].Path<0) return;
        // На 6 км/ч путь от границы квартала дольше стоянки. Отправляем
        // такси позже, сохраняя 150 м запаса и обычную скорость движения.
        const double Approach=std::clamp(45.+30.*std::hypot(Player.Vx,Player.Vy),82.,106.);
        if (PosadkaTraffic::Sq(Player.X-X,Player.Y-Y)>Approach*Approach) return;
        const auto& First=Lanes[0];
        const double H=F.Roads[First.Path].Bearing(First.S);
        const double Along=(Player.X-X)*std::cos(H)+(Player.Y-Y)*std::sin(H);
        const auto& L=Lanes[Along>0. ? 0:1];
        const auto& R=F.Roads[L.Path];
        for (double Back=36.;Back<=188.;Back+=4.)
        {
            const double S=L.S-Back;
            const auto P=R.Sample(S,PosadkaLineup::Torp);
            auto Near=[&](const auto& B,double Range)
            {
                return PosadkaTraffic::Sq(P.X-B.X,P.Y-B.Y)<Range*Range;
            };
            if (Near(Player,150.) || !Near(Player,235.) || (Walker && Near(*Walker,150.))) continue;
            const auto J=R.Near(S);
            if (J.Id && J.Gap<(J.Axis ? 34. : 14.)) continue;
            bool Free=true;
            for (const auto& B:F.Slots) if (B.Active() && Near(B.Car,24.)) Free=false;
            for (const auto& B:Others) if (Near(B,24.)) Free=false;
            if (!Free) continue;
            auto& A=F.Slots[F.Reserved];
            A={};
            A.Path=L.Path;
            A.S=S;
            A.Next=J;
            A.Car=P;
            A.Cruise=.68;
            A.Car.Speed=std::min(6.,R.At(S).Limit*A.Cruise);
            A.Pickup=L.S+10.;
            A.Dwell=32.;
            return;
        }
    }

    int Target(const Flow& F) const
    {
        if (F.Reserved<0) return -1;
        const auto& A=F.Slots[F.Reserved];
        return A.Taxi() && !A.Car.Wreck && A.Car.Type==PosadkaLineup::Torp ? F.Reserved:-1;
    }
};
}
