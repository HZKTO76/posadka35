// Проверка меняющейся по ширине грани в системе координат кузова, метры.
#pragma once
#include "PosadkaHoodSlide.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace PosadkaPanels
{
// Действует только на время одного Crash. Проекция идёт на исходную
// плоскость удара, до ограничения центра площадки габаритами кузова.
struct HoodFace
{
    using Vec=PosadkaSoft::Vec;
    Vec At,Normal;
    std::function<bool(Vec,double)> Covered;
    HoodStop Confirmed{};
    std::function<bool(Vec,Vec,Vec&)> Locate{};
};

class HoodFootprint
{
    using Vec=PosadkaSoft::Vec;
    struct Site { Vec At; double Depth,T; };
    // Основная выборка — самые глубокие точки с шагом 25 мм.
    // Для узкой стойки сохраняем также края по касательной T в плоскости XZ.
    static constexpr int Limit=24;
    std::array<Site,Limit> Sites;
    int Count=0;
    std::array<Site,48> Back;
    int BackCount=0;
    struct Sections
    {
        std::array<Site,Limit+1> Points{};
        int Used=0;
        void Add(Site P,bool Protect)
        {
            int K=Used;
            while (K>0 && Points[K-1].T>P.T){ Points[K]=Points[K-1]; --K; }
            Points[K]=P;
            if (++Used<int(Points.size())) return;
            // При слиянии удаляем внутреннюю точку, только если две соседние
            // разделяет не более 4 см. На вертикальной грани такой ширины
            // и той же высоты хотя бы один сосед останется внутри стойки.
            // Если подходящей пары нет, отклоняем новую пробу.
            int Drop=K;
            double Cost=Protect ? .04 : 1.e9;
            for (int I=1;I<Used-1;++I)
            {
                const double Span=Points[I+1].T-Points[I-1].T;
                if (Span<Cost || (Span==Cost && Points[I].Depth<Points[Drop].Depth))
                {
                    Cost=Span;
                    Drop=I;
                }
            }
            --Used;
            for (int I=Drop;I<Used;++I) Points[I]=Points[I+1];
        }
    } Extra;
    // Буфер исходных проб ограничен независимо от числа вершин капота.
    // За пределами буфера остаётся прежняя основная и краевая выборка.
    static constexpr int Capacity=Limit*8;
    static_assert(Capacity<=256);
    std::array<Site,Capacity-Limit> Spare;
    int Stored=0;

    // При скольжении край листа почти параллелен балке. В 24 пробах могут
    // остаться зазоры шире стойки. Перераспределяем только между крайними
    // пробами, не расширяя контакт за их пределы и не дорисовывая вершины.
    void FillGaps(Sections& Keep,const Vec& Normal) const
    {
        if (Keep.Used<Limit || Stored<=Limit) return;
        const double Width=.04*std::hypot(Normal.X,Normal.Z);
        // На самой границе стойки даже замена проекции на почти равную
        // может изменить результат теста включения. Оставляем исходный луч.
        constexpr double Same=1.e-9;
        if (!(Width>Same)) return;
        bool Gap=false;
        for (int I=1;I<Limit;++I)
        {
            const double Span=Keep.Points[I].T-Keep.Points[I-1].T;
            if (Span<Same) return;
            if (Span>Width) Gap=true;
        }
        if (!Gap) return;

        std::array<const Site*,Capacity> Pool;
        int N=0;
        for (int I=0;I<Limit;++I) Pool[N++]=&Keep.Points[I];
        for (int I=0;I<Stored;++I)
        {
            const double T=Spare[I].T;
            if (T<=Keep.Points[0].T || T>=Keep.Points[Limit-1].T) continue;
            const auto At=std::lower_bound(Keep.Points.begin(),Keep.Points.begin()+Limit,T-Same,
                [](const Site& P,double L){return P.T<L;});
            if (At!=Keep.Points.begin()+Limit && At->T>T+Same) Pool[N++]=&Spare[I];
        }
        if (N==Limit) return;
        std::sort(Pool.begin(),Pool.begin()+N,[](const Site* L,const Site* R){return L->T<R->T;});

        // Можно пропустить старую пробу только внутри непрерывно покрытого
        // отрезка. Иначе в зазор может попасть ранее обнаруженная стойка.
        // Для каждой правой границы запоминаем первую допустимую левую.
        std::array<int,Capacity> First,Prefix,Suffix;
        int Left=0,Required=1,Previous=0;
        bool HasCandidate=false;
        Prefix[0]=1;
        for (int J=1;J<N;++J)
        {
            if (J>1 && Pool[J-1]->T==Keep.Points[Required].T) { Previous=J-1; ++Required; }
            if (Pool[J]->T>Keep.Points[Required-1].T && Pool[J]->T<Keep.Points[Required].T &&
                Keep.Points[Required].T-Keep.Points[Required-1].T>Width) HasCandidate=true;
            while (Pool[J]->T-Pool[Left]->T>Width) ++Left;
            First[J]=std::min(Left,Previous);
            Prefix[J]=1+Prefix[First[J]];
        }
        if (!HasCandidate) return;
        Suffix[N-1]=1;
        int Right=N-1;
        for (int I=N-2;I>=0;--I)
        {
            while (First[Right]>I) --Right;
            Suffix[I]=1+Suffix[Right];
        }
        // Минимизируем ширину пропусков. Дороже всего широкие зазоры рядом
        // с местом удара. При близкой цене предпочитаем более глубокую и
        // низкую точку. Для каждого числа проб рассматриваем только варианты,
        // которым хватит лучей на покрытие участков до и после точки J.
        // Идём справа налево, чтобы читать предыдущий ряд из того же буфера.
        std::array<std::array<unsigned char,Capacity>,Limit> Parent;
        std::array<double,Capacity> Cost;
        constexpr double Unreachable=1.e9;
        Cost.fill(Unreachable);
        Cost[0]=0.;
        for (int K=1;K<Limit;++K)
        {
            for (int J=N-Limit+K;J>=K;--J)
            {
                double Min=Unreachable;
                if (Prefix[J]<=K+1 && Suffix[J]<=Limit-K)
                {
                    for (int I=std::max(K-1,First[J]);I<J;++I)
                    {
                        const double D=Pool[J]->T-Pool[I]->T;
                        const double Miss=std::max(0.,D-Width)+.5*std::max(0.,D-1.5*Width);
                        const double Value=Cost[I]+Miss*Width/(Width+std::abs(Pool[I]->T));
                        if (Value<Min)
                        {
                            Min=Value;
                            Parent[K][J]=static_cast<unsigned char>(I);
                        }
                    }
                }
                Cost[J]=Min==Unreachable ? Min:Min+.0001*(Pool[J]->At.Y-Pool[J]->Depth);
            }
        }
        if (Cost[N-1]>=Unreachable) return;
        Sections Selected;
        Selected.Used=Limit;
        int J=N-1;
        for (int K=Limit-1;K>=0;--K)
        {
            Selected.Points[K]=*Pool[J];
            if (K) J=Parent[K][J];
        }
        Keep=Selected;
    }
    void Insert(const HoodFace& Face,Vec V,double Depth)
    {
        const Vec P=V+Face.Normal*Depth;
        Site Probe{P,Depth,(P.X-Face.At.X)*Face.Normal.Z-(P.Z-Face.At.Z)*Face.Normal.X};
        if (Depth>=0. && Stored<int(Spare.size())) Spare[Stored++]=Probe;
        int Shallow=0;
        for (int I=0;I<Count;++I)
        {
            if ((Sites[I].At-P).Squared()<.025*.025)
            {
                if (Depth>Sites[I].Depth) std::swap(Sites[I],Probe);
                if (Probe.Depth>=0.) Extra.Add(Probe,false);
                return;
            }
            if (Sites[I].Depth<Sites[Shallow].Depth) Shallow=I;
        }
        if (Count<int(Sites.size())) Sites[Count++]=Probe;
        else
        {
            if (Depth>Sites[Shallow].Depth) std::swap(Sites[Shallow],Probe);
            if (Probe.Depth>=0.) Extra.Add(Probe,false);
        }
    }
    // После промаха у почти продольной грани ищем пробелы, куда целиком
    // поместится стойка. Старые попадания и их плечо остаются без изменений.
    bool Retry(const HoodFace& Face,const Sections& Keep,Vec& Point) const
    {
        if (Keep.Used<Limit || std::abs(Face.Normal.Z)>.25) return false;
        const double Width=.04*std::hypot(Face.Normal.X,Face.Normal.Z);
        if (!(Width>.001)) return false;
        const auto Samples=[&](const auto& Visit)
        {
            for (int I=0;I<Stored;++I) Visit(Spare[I]);
            for (int I=0;I<BackCount;++I) Visit(Back[I]);
        };
        struct Hole {double A,B,Score;const Site* Pick;};
        std::array<Hole,Limit-1> Gaps;
        int Holes=0;
        for (int I=1;I<Limit;++I)
        {
            const double A=Keep.Points[I-1].T,B=Keep.Points[I].T;
            if (B-A>Width) Gaps[Holes++]={A,B,0.,nullptr};
        }

        const auto Offer=[&](const Site& P)
        {
            for (int I=0;I<Holes;++I)
            {
                auto& H=Gaps[I];
                if (P.T<=H.A) break;
                if (P.T>=H.B) continue;
                // За один луч прикрываем наибольшую часть пробела. При равной
                // площади предпочитаем точку ближе к середине и ниже на листе.
                const double L=P.T-H.A,R=H.B-P.T;
                const double Gain=std::min({L,R,Width,H.B-H.A-Width});
                const double Score=Gain/(1.+std::abs(L-R)+.01*P.At.Y);
                if (Score>H.Score) {H.Score=Score;H.Pick=&P;}
                break;
            }
        };
        if (Holes) Samples(Offer);
        int Used=0;
        for (int K=0;K<4 && K<Holes;++K)
        {
            int Best=K;
            for (int I=K+1;I<Holes;++I) if (Gaps[I].Score>Gaps[Best].Score) Best=I;
            if (!Gaps[Best].Pick) break;
            std::swap(Gaps[K],Gaps[Best]);
            const auto& S=*Gaps[K].Pick;
            ++Used;
            if (Face.Covered(S.At,S.Depth)) {Point=S.At;return true;}
        }
        // При косом ударе край основной выборки может закончиться
        // раньше листа. Только после промаха проверяем до двух опорных
        // точек вне диапазона. Тратим остаток тех же четырёх лучей.
        double Edge[2]={-Keep.Points[0].T,Keep.Points[Limit-1].T};
        Hole Bridge{};
        for (int Probe=0;Probe<2 && Used<4;++Probe)
        {
            const Site* Pick=nullptr;
            double Best=0.;
            int Side=0;
            const auto Try=[&](const Site& P)
            {
                const int J=P.T>Edge[1] ? 1:0;
                const double Span=(J ? P.T:-P.T)-Edge[J];
                if (Span<=.001) return;
                const double Score=std::min(Span,Width)/(1.+std::abs(Span-Width));
                if (Score>Best) {Best=Score;Pick=&P;Side=J;}
            };
            Samples(Try);
            if (!Pick) break;
            const double Prev=Side ? Edge[Side]:-Edge[Side];
            if (std::abs(Pick->T-Prev)>Bridge.B-Bridge.A)
                Bridge={std::min(Pick->T,Prev),std::max(Pick->T,Prev),0.,nullptr};
            Edge[Side]=Side ? Pick->T:-Pick->T;
            ++Used;
            if (Face.Covered(Pick->At,Pick->Depth)) {Point=Pick->At;return true;}
        }
        if (Used==4) return false;
        // На утопленной стойке допуск трассы в 1 мм может скрыть зазор.
        // Для новых проб требуем касания именно найденной поверхности.
        const auto Confirm=[&](const Site& S)
        {
            if (!Face.Covered(S.At,S.Depth) || !(Face.Confirmed.InitialDepth>=0.)) return false;
            Point=S.At;
            return true;
        };
        // Оставшиеся лучи проверяют кромку за двумя первыми пробами.
        // Сначала край. При наличии ещё одного луча закрываем разрыв
        // со стороны уже проверенной полосы, не сдвигая точку удара.
        double Far[2]={Edge[0],Edge[1]};
        for (int Probe=0;Probe<2 && Used<4;++Probe)
        {
            const Site* Pick=nullptr;
            double Best=0.;
            int Side=0;
            const auto Try=[&](const Site& P)
            {
                const int J=P.T>Edge[1] ? 1:0;
                const double Out=J ? P.T:-P.T;
                const double Span=Out-Edge[J];
                if (Span<.5*Width || P.Depth<.001) return;
                const double Range=Far[J]-Edge[J];
                double Score=std::min(Span,Width)*(1.+Span);
                if (Range>0.)
                {
                    if (Range-Span<.5*Width) return;
                    Score=std::min({Span,Range-Span,.75*Width,Range-Width})/(1.+Span);
                }
                if (Score>Best) {Best=Score;Pick=&P;Side=J;}
            };
            Samples(Try);
            if (!Pick) break;
            Far[Side]=Side ? Pick->T:-Pick->T;
            ++Used;
            if (Confirm(*Pick)) return true;
        }
        if (Used<4 && Bridge.B-Bridge.A>Width)
        {
            const auto ConsiderGap=[&](const Site& P)
            {
                const double L=P.T-Bridge.A,R=Bridge.B-P.T;
                if (std::min(L,R)<Width*.5 || P.Depth<.001) return;
                const double Score=std::min(L,R);
                if (Score>Bridge.Score) {Bridge.Pick=&P; Bridge.Score=Score;}
            };
            Samples(ConsiderGap);
            return Bridge.Pick && Confirm(*Bridge.Pick);
        }
        return false;
    }
    // Лучи могут пройти с обеих сторон узкой стойки. Один проход
    // тонкой полосы на высоте нижнего края даёт лишь ориентир по T.
    // Удар разрешают только точные лучи через реальные точки металла.
    bool CheckSpan(const HoodFace& Face,Vec& Point) const
    {
        const auto N=Face.Normal;
        if (!Face.Locate || std::abs(N.Z)>.25 || std::abs(N.Y)>.4 ||
            std::abs(N.Squared()-1.)>.001 || Stored+BackCount<=Limit) return false;
        const auto Samples=[&](const auto& Visit)
        {
            for (int I=0;I<Stored;++I) Visit(Spare[I]);
            for (int I=0;I<BackCount;++I) Visit(Back[I]);
        };
        double Low=1.e9,Left=1.e9,Right=-1.e9;
        Samples([&](const Site& P)
        {
            if (P.Depth<.001) return;
            Low=std::min(Low,P.At.Y);
            Left=std::min(Left,P.T);
            Right=std::max(Right,P.T);
        });
        if (!(Right-Left>.04)) return false;
        const Vec Axis{N.Z,0.,-N.X};
        const double D=Axis.Squared();
        const Vec Origin=Face.At+Vec{-N.X*N.Y,D,-N.Z*N.Y}*((Low-Face.At.Y)/D);
        Vec Hint{};
        if (!Face.Locate(Origin+Axis*(Left/D),Origin+Axis*(Right/D),Hint)) return false;
        const double Target=(Hint-Face.At).Dot(Axis);
        const double Recess=(Face.At-Hint).Dot(N);
        if (!(Target>=Left-.01 && Target<=Right+.01 && std::abs(Recess)<.05)) return false;

        // На плоской грани контакт коробки может лежать на любом краю.
        // Сохранить по одной точке с каждой стороны, не сдвигая плечо.
        const Site* Best[2]={};
        double Cost[2]={1.e9,1.e9};
        Samples([&](const Site& P)
        {
            const double Gap=P.T-Target;
            if (P.Depth<.001 || P.Depth-Recess<.001 || std::abs(Gap)>.04) return;
            const int J=Gap>0.;
            const double Score=std::abs(Gap)+.06*(P.At.Y-Low)-.08*P.Depth;
            if (Score<Cost[J]) {Best[J]=&P;Cost[J]=Score;}
        });
        if (Cost[0]>Cost[1]) std::swap(Best[0],Best[1]);
        // SampleSkin округляет каждую координату до миллиметра. На самом
        // краю округление может перенести точку внутрь стойки. Проверяем
        // запас с обеих сторон и сверху. Последний луч идёт строго через
        // металл и даёт исходную точку и глубину для следующего шага.
        const Vec Lift=Vec{-N.X*N.Y,D,-N.Z*N.Y}*(.001/D);
        for (const Site* P:Best)
        {
            if (!P) break;
            const Vec Side=Axis*((P->T>Target ? .001:-.001)/std::sqrt(D));
            if (!Face.Covered(P->At+Lift+Side,P->Depth)) continue;
            if (!Face.Covered(P->At+Lift-Side,P->Depth) ||
                !Face.Covered(P->At,P->Depth) || !(Face.Confirmed.InitialDepth>=.001)) return false;
            Point=P->At;
            return true;
        }
        return false;
    }
public:
    void Consider(const HoodFace& Face,Vec V)
    {
        const double Depth=(Face.At-V).Dot(Face.Normal);
        if (!(Depth>=-.001 && Depth<=.09)) return;
        if (Depth<=.07) Insert(Face,V,Depth);
        // Реальные вершины внутри имеющейся трассы ±10 см. Только для Retry.
        else if (BackCount<int(Back.size()) && std::abs(Face.Normal.Z)<=.25)
        {
            const Vec P=V+Face.Normal*Depth;
            Back[BackCount++]={P,Depth,(P.X-Face.At.X)*Face.Normal.Z-(P.Z-Face.At.Z)*Face.Normal.X};
        }
    }
    bool Find(const HoodFace& Face,Vec& Point) const
    {
        Sections Keep;
        for (int I=0;I<Count;++I) if (Sites[I].Depth>=0.) Keep.Add(Sites[I],true);
        // Ближние к месту удара первыми заполняют свободные места.
        // Основной поиск ограничен 24 трассами.
        // Extra отсортирован по T. Идём от нуля к краям без копии массива.
        int Right=0;
        while (Right<Extra.Used && Extra.Points[Right].T<0.) ++Right;
        int Left=Right-1;
        while (Left>=0 || Right<Extra.Used)
        {
            const bool TakeLeft=Right>=Extra.Used ||
                (Left>=0 && -Extra.Points[Left].T<=Extra.Points[Right].T);
            Keep.Add(Extra.Points[TakeLeft ? Left-- : Right++],true);
        }
        FillGaps(Keep,Face.Normal);
        double Best=-1.;
        for (int I=0;I<Keep.Used;++I)
        {
            const auto& S=Keep.Points[I];
            if (S.Depth>Best && Face.Covered(S.At,S.Depth))
            {
                Best=S.Depth;
                Point=S.At;
            }
        }
        return Best>=0. || Retry(Face,Keep,Point) || CheckSpan(Face,Point);
    }
};
}
