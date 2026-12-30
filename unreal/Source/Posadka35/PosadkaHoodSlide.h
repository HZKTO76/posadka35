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
    double InitialDepth=0.;
    bool Narrow=false;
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
    // Максимум производной профиля равен 1,5 / Width. Для единичных
    // нормалей оставляем наклон поля < 0,88. Центр и радиус в плоскости XZ.
    static constexpr double Core=.1,Width=.43,Radius=Core+Width,StackLimit=.25;
    double Allow(int Index,Vec Center,double Request) const
    {
        const double Old=Index<0 ? 0.:Creases[Index].Depth;
        const auto Distance2=[](Vec A,Vec B)
        {
            const Vec D=A-B;
            return D.X*D.X+D.Z*D.Z;
        };
        Vec Points[6]{};
        double Depths[6]{};
        double Sum=Old+Request;
        int Count=0;
        for (int I=0;I<Used;++I)
        {
            const auto& C=Creases[I];
            if (I==Index || Distance2(C.Center,Center)>=4.*Radius*Radius) continue;
            Points[Count]=C.Center;
            Depths[Count++]=C.Depth;
            Sum+=C.Depth;
        }
        if (Sum<=StackLimit) return Request;
        // До пяти соседей. На двух кругах с расстоянием D между центрами
        // r1+r2 >= D. Пики производных при r=Core+Width/2 не всегда
        // достижимы одновременно. Вычитаем только одну доказанную потерю.
        Points[Count]=Center;
        double Separation[6][6]{};
        for (int I=0;I<Count;++I) for (int J=I+1;J<=Count;++J)
        {
            const double D=std::sqrt(Distance2(Points[I],Points[J]));
            const double T=std::max(0.,D-(2.*Core+Width))/(.5*Width);
            Separation[I][J]=D>=2.*Radius ? -1.:T*T;
        }
        const auto Fits=[&](double Extra)
        {
            Depths[Count]=Old+Extra;
            for (int Bits=1;Bits<(1<<Count);++Bits)
            {
                double Total=Depths[Count],Drop=0.;
                bool Common=true;
                for (int I=0;I<Count && Common;++I)
                {
                    if (!(Bits&(1<<I))) continue;
                    const double A=Depths[I];
                    Total+=A;
                    for (int J=I+1;J<=Count;++J)
                    {
                        if (J!=Count && !(Bits&(1<<J))) continue;
                        const double Q=Separation[I][J];
                        if (Q<0.) {Common=false;break;}
                        const double B=Depths[J];
                        Drop=std::max(Drop,A*B*Q/(A+B));
                    }
                }
                if (Common && Total-Drop>StackLimit) return false;
            }
            return true;
        };
        if (Fits(Request)) return Request;
        double Low=0.,High=Request;
        for (int I=0;I<14;++I)
        {
            const double Mid=.5*(Low+High);
            if (Fits(Mid)) Low=Mid; else High=Mid;
        }
        return Low;
    }
    void Indent(Vec Rest,Vec Normal,double Depth,double Dt,double Offset)
    {
        // Оценка работы смятия тонкой отбортовки. При исчерпании запаса
        // энергии опора не может продолжать мять стоящую машину по времени.
        constexpr double Resistance=2100.;
        const double Advance=std::min({Depth,Offset+Dt*std::sqrt(2.*Work/7.),Work/Resistance});
        if (!(Advance>.0001)) return;
        int Index=-1;
        for (int I=0;I<Used;++I)
        {
            const auto& C=Creases[I];
            if (C.Normal.Dot(Normal)>.94 && (Rest-C.Center).Squared()<.16*.16) {Index=I;break;}
        }
        if (Index<0 && Used==int(Creases.size())) return;
        const double Remaining=.205-(Index<0 ? 0.:Creases[Index].Depth);
        if (!(Remaining>.0001)) {Work=0.;return;}
        const Vec Center=Index<0 ? Rest:Creases[Index].Center;
        const double Push=Allow(Index,Center,std::min(Advance,Remaining));
        if (!(Push>.0001)) return;
        if (Index<0)
        {
            Index=Used++;
            Creases[Index]={Rest,Normal,0.};
        }
        auto& C=Creases[Index];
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
            if (R2>=Radius*Radius) continue;
            const double T=std::clamp((std::sqrt(R2)-Core)/Width,0.,1.);
            const double W=1.-T*T*(3.-2.*T);
            Result=Result+C.Normal*(W*C.Depth);
        }
        // Поля соседних складок суммируются. Жёсткий обрез по радиусу
        // давал излом на узких треугольниках штамповки. На интервале
        // 205–235 мм наклон плавно падает с единицы до нуля.
        if (Result.Squared()>.205*.205)
        {
            const double R=std::sqrt(Result.Squared());
            const double L=R>=.235 ? .22:R-(R-.205)*(R-.205)/.06;
            Result=Result*(L/R);
        }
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
        // Выступ мог уже войти в лист к первому касанию основного бокса.
        // Этот замер действует только один шаг после повторной проверки
        // грани. Начальное перекрытие тоже расходует запас работы.
        constexpr double Rounding=.0015;
        const double Offset=Started || !(Stop.InitialDepth>0.) ? 0.:
            std::min(Stop.InitialDepth+Rounding,.09);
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
        // Если обычные лучи пропустили стойку, ближайшая проба часто
        // оказывается сбоку от неё. Проверим соседнюю ячейку, пока хотя
        // бы один отсчёт в зоне движения. Зазор сам по себе не мнёт лист.
        constexpr double Cell=.022;
        const double Search=Stop.Narrow && Pool[0].Depth>-Margin ? Margin+Cell:Margin;
        int Queries=0;
        for (const auto& S:Pool)
        {
            if (S.Depth<=-Search) break;
            ++Queries;
            const Vec Project=R.Origin+R.Apply(S.At)+N*S.Depth;
            Plane Hit;
            if (!World.TraceHood(Project+N*.025,Project-N*.025,Stop.Component,Hit) ||
                Hit.Normal.Dot(N)<.98 || std::abs((Hit.At-Project).Dot(N))>.004) continue;
            Stop.Surface.At=Hit.At;
            const double Into=S.Depth+(Hit.At-Project).Dot(N);
            // Округление P35M до мм и запас на интерполяцию поля между пробами.
            const auto Before=Revision;
            if (Into>0. || (Stop.Narrow && Into>-Cell && Queries<6))
            {
                // По обе стороны грани два отсчёта могут находиться снаружи,
                // а соединяющий их край листа проходит через стойку.
                // Учитываем разницу глубины в пределах ячейки SampleSkin
                // только после подтверждения опоры под самой точкой.
                double Edge=0.;
                bool Interpolate=false;
                const Site* Deepest=nullptr;
                for (const auto& Other:Pool)
                {
                    if (&Other==&S || Other.Depth<=-1. || (Other.Rest-S.Rest).Squared()>.07*.07 ||
                        (Other.At-S.At).Squared()>.07*.07) continue;
                    const double Span=std::abs((Other.At-S.At).Dot(Side));
                    if (Span>=(Stop.Narrow ? 2.*Cell:.04)) continue;
                    Interpolate=true;
                    if (!Deepest && Other.Depth>S.Depth) // Pool отсортирован по глубине
                    {
                        Edge=std::min(Cell,Other.Depth-S.Depth);
                        Deepest=&Other;
                    }
                }
                // Раздельный допуск на округление текущей точки и
                // интерполяцию в соседнем сечении поля.
                if (Into>0.) Indent(S.Rest,Normal,Into+Edge+(Interpolate?2.:1.)*Rounding,Dt,Offset);
                else if (Deepest && Into+.5*Edge>Rounding)
                {
                    // Одна проба перед гранью, вторая сбоку. Проверяем
                    // середину короткого отрезка в пределах тех же шести
                    // лучей. Для ступеньки, зазора или другой грани смятия нет.
                    const auto Mid=(S.At+Deepest->At)*.5;
                    const double Depth=.5*(S.Depth+Deepest->Depth);
                    const auto P=R.Origin+R.Apply(Mid)+N*Depth;
                    Plane Support;
                    if (World.TraceHood(P+N*.025,P-N*.025,Stop.Component,Support) &&
                        Support.Normal.Dot(N)>=.98 && std::abs((Support.At-P).Dot(N))<=.004 &&
                        Depth+(Support.At-P).Dot(N)>Rounding)
                        Indent(S.Rest,Normal,Into+Edge+2.*Rounding,Dt,Offset);
                }
            }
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
