// Повторное касание поднятого листа вдоль стойки. Все длины в метрах.
// Храним числа и точки штамповки. Ссылок на мир между шагами нет.
#pragma once
#include "PosadkaDebris.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaPanels
{
struct HoodStop
{
    Plane Surface{};
    unsigned Component=0;
};

class HoodSlide
{
    // На мелкой сетке WPO сгиб распределяется на соседние сечения.
    // Подвижная опора должна остаться плоской вдоль толщины металла.
    struct Set
    {
        Vec Center{},Normal{};
        double Depth=0.;
    };
    std::array<Set,6> Creases{};
    int Used=0;
    HoodStop Stop{};
    double Work=0.,Idle=0.;
    Vec LastOrigin{};
    bool Started=false;
    unsigned Revision=0;
    void Indent(Vec Rest,Vec Normal,double Depth,double Dt)
    {
        // Оценка работы смятия тонкой отбортовки. При исчерпании запаса
        // энергии опора не может продолжать мять стоящую машину по времени.
        constexpr double Resistance=2100.;
        const double Advance=std::min({Depth,Dt*std::sqrt(2.*Work/7.),Work/Resistance});
        if (!(Advance>.0001)) return;
        int Index=-1;
        for (int I=0;I<Used;++I)
        {
            const auto& C=Creases[I];
            if (C.Normal.Dot(Normal)>.94 && (Rest-C.Center).Squared()<.16*.16) {Index=I;break;}
        }
        if (Index<0)
        {
            if (Used==int(Creases.size())) return;
            Index=Used++;
            Creases[Index]={Rest,Normal,0.};
        }
        auto& C=Creases[Index];
        const double Push=std::min(Advance,.205-C.Depth);
        if (!(Push>.0001)) {Work=0.;return;}
        C.Depth+=Push;
        Work=std::max(0.,Work-Push*Resistance);
        ++Revision;
    }
public:
    bool Active() const {return Stop.Component!=0;}
    unsigned Version() const {return Revision;}
    void Leave() {Stop={};Work=Idle=0.;Started=false;}
    void Start(HoodStop Target,double Approach)
    {
        Leave();
        if (!Target.Component || !(Approach>0.) ||
            !(std::abs(Target.Surface.Normal.Squared()-1.)<.001)) return;
        Stop=Target;
        // В боковом смятии участвует часть массы листа (14 кг).
        Work=.5*7.*Approach*Approach;
    }

    Vec Shift(Vec Rest) const
    {
        Vec Result{};
        for (int I=0;I<Used;++I)
        {
            const auto& C=Creases[I];
            const Vec D=Rest-C.Center;
            // Один профиль на обе стороны листа. У задней кромки затухает
            // с расстоянием от зоны удара. Ограничиваем крутизну складки.
            const double R2=D.X*D.X+D.Z*D.Z;
            if (R2>=.53*.53) continue;
            const double T=std::clamp((std::sqrt(R2)-.1)/.43,0.,1.);
            const double W=1.-T*T*(3.-2.*T);
            Result=Result+C.Normal*(W*C.Depth);
        }
        if (Result.Squared()>.22*.22) Result=Result*(.22/std::sqrt(Result.Squared()));
        return Result;
    }

    // Вращение R задано в мире. Origin включает перенос на петлях и
    // подвеске. Sample вызывает Visit для реальных точек уже смятого листа.
    template<class Orientation,class Sample>
    void Follow(const Scene& World,double Dt,const Orientation& R,Sample Visit)
    {
        if (!Active()) return;
        if (!(Dt>0. && Dt<=1./30.) || World.Flat() || !(Work>.21) ||
            (Started && (R.Origin-LastOrigin).Squared()>100.*100.*Dt*Dt)) {Leave();return;}
        const Vec Motion=R.Origin-LastOrigin;
        // При быстром скольжении перед кромкой складки есть небольшой
        // зазор. Проверяем и вход следующего участка в стойку.
        const double Margin=Started ? std::clamp(3.*std::sqrt(Motion.Squared()),.012,.08):.012;
        LastOrigin=R.Origin;
        Started=true;
        const auto Local=[&](Vec V){return Vec{V.Dot(R.Right),V.Dot(R.Up),V.Dot(R.Forward)};};
        const Vec Normal=Local(Stop.Surface.Normal);
        const Vec Origin=Local(Stop.Surface.At-R.Origin);
        const Vec Side=Local({Stop.Surface.Normal.Z,0.,-Stop.Surface.Normal.X});
        // Четыре полосы по 2 см и две по краям. Выбираем глубокую точку
        // в каждой, чтобы край стойки не расширялся до всей плоскости.
        struct Site {Vec Rest{},At{}; double Depth=-1.;};
        Site Pool[6]{};
        if (!Visit([&](Vec Rest,Vec At)
        {
            const auto D=At-Origin;
            const double T=D.Dot(Side);
            if (!(T>=-.06 && T<.06 && D.Squared()<.36)) return;
            const double Depth=-D.Dot(Normal);
            auto& S=Pool[std::min(5,int((T+.06)*50.))];
            if (Depth>S.Depth && Depth<.26) S={Rest,At,Depth};
        })) {Leave();return;}
        std::sort(Pool,Pool+6,[](const Site& A,const Site& B){return A.Depth>B.Depth;});
        const auto N=Stop.Surface.Normal;
        for (const auto& S:Pool)
        {
            if (S.Depth<=-Margin) break;
            const Vec Project=R.Origin+R.Apply(S.At)+N*S.Depth;
            Plane Hit;
            if (!World.TraceHood(Project+N*.025,Project-N*.025,Stop.Component,Hit) ||
                Hit.Normal.Dot(N)<.98 || std::abs((Hit.At-Project).Dot(N))>.004) continue;
            Stop.Surface.At=Hit.At;
            const double Into=S.Depth+(Hit.At-Project).Dot(N);
            // Округление P35M до мм и запас на интерполяцию поля между пробами.
            const auto Before=Revision;
            if (Into>0.) Indent(S.Rest,Normal,Into+.0015,Dt);
            // Снять неподвижную опору после паузы, чтобы работа старого
            // удара не тратилась при новом движении машины.
            Idle=Before==Revision ? Idle+Dt:0.;
            if (Idle>=.15) Leave();
            return;
        }
        Leave();
    }
};
}
