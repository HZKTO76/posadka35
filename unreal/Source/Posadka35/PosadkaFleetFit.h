// Зазоры кузовов с заводскими крыльями. Геометрия в сантиметрах UE.
// Сменные арки «Сарая» используют отдельную карту PosadkaStance::Fit.
#pragma once
#include "PosadkaFit.h"
#include "PosadkaLineup.h"
#include "PosadkaMatizParts.h"

namespace PosadkaStance
{
struct FleetFit
{
    int Variant;
    const Fit* Map;

private:
    // Радиус над ступицей, радиус у порога, поперечное положение внутренней
    // кромки. Нижние границы по сечениям панелей 0, 9, 13 после P35Lineup.
    struct Arch { double Crown,Foot,Lip; };
    static constexpr Arch Opening(int Id,bool Rear)
    {
        if (PosadkaLineup::Offroad(Id)) return {41.,41.,82.3};
        if (Id==PosadkaLineup::Matiz) return {32.,32.,73.1};
        if (Id==PosadkaLineup::Tico) return {29.8,29.8,68.};
        if (Id==PosadkaLineup::Lanos) return {33.5,33.5,81.};
        if (Id==19) return Rear ? Arch{33.5,33.5,82.1} : Arch{32.8,32.8,81.7};
        if (Id==5) return Rear ? Arch{35.3,34.7,80.9} : Arch{35.4,34.6,80.4};
        if (PosadkaLineup::TenFamily(Id)) return Rear ? Arch{35.75,34.9,78.7} : Arch{35.75,35.1,78.05};
        if (Id==PosadkaLineup::Fifteen) return Rear ? Arch{35.35,34.9,76.7} : Arch{35.75,35.1,76.2};
        if (Id==PosadkaLineup::Torp) return Rear ? Arch{35.75,33.95,75.9} : Arch{35.85,35.3,75.3};
        if (Id==13) return Rear ? Arch{35.7,35.,76.9} : Arch{34.4,34.,76.4};
        if (PosadkaLineup::Samara(Id))
            return Rear ? Arch{35.6,Id==12 ? 33.2 : 35.1,76.8} : Arch{35.5,33.5,76.2};
        if (Rear && Id==8) return {35.6,33.2,79.1};
        switch (PosadkaLineup::Cars[Id].Source)
        {
        case 1: return Rear ? Arch{35.7,35.2,78.1} : Arch{35.7,35.,77.9};
        case 2: return Rear ? Arch{35.7,35.1,79.1} : Arch{35.5,33.5,78.5};
        case 3: return Rear ? Arch{35.7,35.2,79.9} : Arch{35.7,34.6,79.4};
        case 6: return Rear ? Arch{35.7,35.,82.1} : Arch{35.7,35.2,81.7};
        default:return Rear ? Arch{35.7,35.,81.2} : Arch{35.7,35.1,80.7};
        }
    }
    struct Row { double Y,R; };
    // У штатной шины профиль уже, чем у mod_tyre_0. Эталон — сечения
    // klassik_wheel_fr и klin_wheel_fr. Только две внешние пары точек
    // зависят от посадочного диаметра под литьё или штамповку.
    static constexpr auto Stock(bool Alloy)
    {
        const double Shoulder=Alloy ? 26.868 : 26.148,Side=Alloy ? 24.76 : 23.11;
        return std::array<Row,12>{{
            {-8.925,Side},{-8.6625,Shoulder},{-8.05,27.5},{-7.35,28.2},{-6.025,28.42},{-4.925,28.48},
            {4.925,28.48},{6.025,28.42},{7.35,28.2},{8.05,27.5},{8.6625,Shoulder},{8.925,Side}
        }};
    }
    static const std::array<Row,65>& Ring()
    {
        static const auto Arc=[]{
            std::array<Row,65> Samples;
            for (int I=0;I<=64;++I)
            {
                const double A=PosadkaOrbit::Pi*I/64.;
                Samples[I]={std::cos(A),std::sin(A)};
            }
            return Samples;
        }();
        return Arc;
    }

public:
    bool FactoryTyre(const PosadkaStyle::Catalog& C,bool Rear) const
    {
        const auto& P=C.Visible();
        return C.FactoryHubs && !P.empty() && !P.at(PosadkaStyle::WheelKey("rims",Rear)) &&
            !P.at(PosadkaStyle::WheelKey("tyre",Rear)) &&
            (PosadkaLineup::Rim14(Variant) ? !P.at(PosadkaStyle::WheelKey("rimSize",Rear)) : C.Diameter(Rear)==C.FactorySize);
    }

    // При потере давления опору ищем по тому же сечению, что и при примерке.
    template<class Measure>
    double TyreSeat(const PosadkaStyle::Catalog& C,int I,const Measure& Seat) const
    {
        if (C.Visible().empty()) return 0.;
        if (Variant && FactoryTyre(C,I>=2)) return Seat.Lower(Stock(C.FactoryAlloy));
        const auto* Tyre=C.Find("tyre");
        if (!Map || !Tyre) return 0.;
        return Seat.Lower(Map->WheelProfile(C.WheelMesh(*Tyre,I)));
    }

    ArchGuide Guide(const Setup& S,const PosadkaStyle::Catalog& C,
                    double Drop=0.,double Pitch=0.) const
    {
        if (Variant!=PosadkaLineup::Matiz || !Map || !C.CompactBody || !S.Valid()) return {};
        const auto* Tyre=C.Find("tyre");
        const auto* Rim=C.Find("rims");
        if (!Tyre || !Rim || C.Visible().empty()) return {};
        const auto& Parts=C.Visible();
        ArchGuide G;
        for (int A=0;A<2;++A)
        {
            const bool Rear=A!=0;
            const double Spacer=C.Lateral(2*A+1,false);
            const bool Wide=Rear ? Parts.at("rbumper")==PosadkaMatiz::TurboRear :
                                   Parts.at("fbumper")==PosadkaMatiz::TurboFront;
            const double Edge=Wide ? PosadkaMatiz::ArchWide : PosadkaMatiz::ArchStock;
            const double Sn=std::sin(S.Camber(Rear)), Cs=std::cos(S.Camber(Rear));
            // В сечении над осью берём обе шины. Заглубление боковины
            // из-за развала зависит от радиуса конкретного ряда профиля.
            double Outside=0.;
            const auto Measure=[&](const auto& Rows)
            {
                for (const auto& [Y,R]:Rows)
                    Outside=std::max(Outside,Y*PosadkaLineup::WheelWidthScale(Variant)*Cs-
                                             R*PosadkaLineup::WheelScale(Variant)*Sn);
            };
            if (FactoryTyre(C,Rear))
            {
                Measure(Stock(false));
                // Рельеф букв и плечо 155/65 снаружи. В пятно контакта эти
                // точки не входят, но заметны при большом развале.
                Measure(std::array<Row,4>{{{8.92306,22.96},{8.8466,22.2529},
                                            {8.5249,20.4658},{8.39005,19.82}}});
            }
            else for (int I=2*A;I<2*A+2;++I)
            {
                const auto Rows=Map->WheelProfile(C.WheelMesh(*Tyre,I));
                if (Rows.empty()) return {};
                Measure(Rows);
            }
            if (Parts.at(PosadkaStyle::WheelKey("rims",Rear))==0)
            {
                // Наружная закраина штатной штамповки, см. P35MatizRim.
                constexpr double LipRadius[]={21.47,23.27,18.47,20.87};
                Measure(std::array<Row,1>{{{8.05,LipRadius[C.Diameter(Rear)]}}});
            }
            else for (int I=2*A;I<2*A+2;++I)
            {
                const auto Rows=Map->WheelProfile(C.WheelMesh(*Rim,I));
                if (Rows.empty()) return {};
                Measure(Rows);
            }
            const double Room=Edge-C.WheelCenters[A].Y-Spacer-Outside;
            // Один щелчок — 4,25 мм. Оставляем минимум 3 мм до линии
            // крыла, если даже в самом узком положении шина не выступает.
            const int Target=std::clamp(int(std::floor((Room-.3)/Setup::TrackStep)),0,20);
            G.Axle[A]={int(std::lround(10.*(Room-S.Track(Rear)))),
                       int(std::lround(10.*(Spacer+S.Track(Rear)))),Target};
        }
        const double Low=PosadkaMatiz::Underbody(Parts.at("fbumper"),Parts.at("rbumper"),Pitch);
        G.Clearance=int(std::lround(10.*(Low-Drop)));
        G.Ready=true;
        return G;
    }

    Result Solve(const Setup& S,const PosadkaStyle::Catalog& C,double Left,double Right) const
    {
        if (Variant<=0 || Variant>=PosadkaLineup::Count || !Map || !S.Valid() ||
            !(std::abs(Left)<1.6 && std::abs(Right)<1.6)) return {};
        const auto* Tyre=C.Find("tyre");
        const auto* Rim=C.Find("rims");
        if (!Tyre || !Rim || C.Visible().empty()) return {};
        const auto& Parts=C.Visible();
        const double Scale=PosadkaLineup::WheelScale(Variant),Width=PosadkaLineup::WheelWidthScale(Variant);
        const double Sn=std::sin(S.Pitch()),Cs=std::cos(S.Pitch());
        const double Pivot=C.WheelCenters[0].Z;
        const double Floor=PosadkaLineup::Offroad(Variant) ? 22. : Variant==19 ? 12. : 17.;
        Result R;
        R.MaxDrop=Variant==PosadkaLineup::Matiz ?
            PosadkaMatiz::Underbody(Parts.at("fbumper"),Parts.at("rbumper"),S.Pitch())-.3 :
            Pivot+(Floor-Pivot)*Cs-std::abs(Sn)*PosadkaLineup::Layout(Variant).Parked.X-.3;
        for (int I=0;I<4;++I)
        {
            const bool Rear=I>=2;
            const double Sign=I%2 ? 1. : -1.;
            const auto Hub=C.WheelCenters[Rear];
            if (!(Hub.Y>0 && Hub.Z>0 && std::abs(Hub.X)>50)) return {};
            const auto Lip=Opening(Variant,Rear);
            const double Tilt=S.Camber(Rear),Ct=std::cos(Tilt),St=std::sin(Tilt);
            const double Turn=Sign*(I==0 ? Left : I==1 ? Right : 0.);
            const double Track=Hub.Y+Sign*C.Lateral(I,false)+S.Track(Rear);
            const bool Factory=C.FactoryHubs && !Parts.at(PosadkaStyle::WheelKey("rims",Rear));
            const bool Standard=FactoryTyre(C,Rear);
            const auto Rubber=Map->WheelProfile(C.WheelMesh(*Tyre,I));
            const auto Disc=Map->WheelProfile(C.WheelMesh(*Rim,I));
            if ((!Standard && Rubber.empty()) || (!Factory && Disc.empty())) return {};
            const auto StockRows=Stock(C.FactoryAlloy);
            const auto Support=[&](const auto& Rows)
            {
                double Z=0;
                for (const auto& [Y,Radius]:Rows) Z=std::max(Z,Radius*Scale*Ct-Y*Width*St);
                // Вместе с колесом масштабируется его штатное обжатие на 4 мм.
                return Z-.4*Scale-Hub.Z;
            };
            R.Lift[I]=Standard ? Support(StockRows) : Support(Rubber);
            if (std::abs(R.Lift[I])<.0001) R.Lift[I]=0.;
            const auto Limit=[&](const Fit::Offset& D)
            {
                const double Angle=Turn+Sign*D.Toe,Cy=std::cos(Angle),Sy=std::sin(Angle);
                const double DX=Hub.X*(1.-Cs)+(Hub.Z-Pivot)*Sn+D.X;
                const double DZ=Hub.X*Sn+(Hub.Z-Pivot)*(Cs-1.)-R.Lift[I]-D.Z;
                double Cap=100.;
                const auto Check=[&](const auto& Rows)
                {
                    for (const auto& [Y,Radius]:Rows)
                    for (const auto& [Cos,Sin]:Ring())
                    {
                        // Сначала развал, затем поворот ступицы как в HubAngle.
                        const double X=Cos*Radius*Scale,Z=Sin*Radius*Scale;
                        const double Out=Y*Width*Ct-Z*St;
                        const double U=DX+X*Cy-Out*Sy;
                        const double V=Track+Sign*D.Y+Out*Cy+X*Sy;
                        const double Edge=std::clamp((std::abs(U)/Lip.Crown-.63)/.35,0.,1.);
                        const double A=std::lerp(Lip.Crown,Lip.Foot,Edge);
                        // Запас 3 мм на хорду сетки и до 6 мм на крен у внешнего плеча.
                        const double Gap=.30+.05*std::clamp(V-Lip.Lip,0.,12.);
                        double Height=std::sqrt(std::max(0.,A*A-U*U));
                        if (PosadkaLineup::TenFamily(Variant) && Rear && V>77.)
                        {
                            // Верх шины прячется за кромкой. При выносе
                            // колеса наружу ограничивает уже низкий фальц.
                            const double T=std::clamp((V-77.)/1.28,0.,1.);
                            const double Flange=Variant==PosadkaLineup::Priora ? 33.1-.0144*U*U : 24.1-.0042*U*U;
                            Height=std::lerp(Height,std::min(Height,Flange),T);
                        }
                        Cap=std::min(Cap,Height-Z*Ct-Y*Width*St-Gap);
                    }
                };
                if (Standard) Check(StockRows);
                else Check(Rubber);
                if (!Factory) Check(Disc);
                return Cap+DZ;
            };
            double Cap=Limit({});
            if (Map->Bent[I]!=Fit::Offset{})
                Cap=std::min(Cap,std::max(Cap-3.,Limit(Map->Bent[I])));
            R.MaxDrop=std::min(R.MaxDrop,Cap);
        }
        R.Drop=std::min(S.Drop(),R.MaxDrop);
        return R;
    }
};
}
