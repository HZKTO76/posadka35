// Локальный разрыв внешней боковины при повреждении корда. Единицы сетки — см.
// На входе LOD0 и угол в системе самого колеса до вращения. Физика и WPO
// не зависят от частоты пересборки. У прокола без разрыва сетка остаётся целой.
#pragma once
#include "PosadkaBodyField.h"
#include <array>
#include <bit>
#include <cstdint>
#include <vector>

namespace PosadkaTyres::Cut
{
using PosadkaDamage::Point;
struct Vertex
{
    Point P{},N{},T{};
    double U=0.,V=0.,Sign=1.;
    std::array<std::uint8_t,4> Color{};
};
// Запас для разреза штатной шины, не лимит. Используем и при чтении LOD0.
inline constexpr std::size_t ExtraNodes=13000,ExtraIndices=27000;

struct Mesh
{
    std::vector<Vertex> Nodes;
    std::vector<std::uint32_t> Indices;
};

inline Point Unit(Point P)
{
    const double M=P.Length();
    return M>1.e-10 ? P*(1./M) : Point{};
}

inline Vertex Blend(const Vertex& A,const Vertex& B,double K)
{
    Vertex V;
    V.P=A.P+(B.P-A.P)*K;
    V.N=Unit(A.N+(B.N-A.N)*K);
    V.T=Unit(A.T+(B.T-A.T)*K);
    V.U=std::lerp(A.U,B.U,K);
    V.V=std::lerp(A.V,B.V,K);
    V.Sign=K<.5 ? A.Sign : B.Sign;
    // В середине ребра сумма байтов точна. При половине lround округляет вверх.
    if (K==.5)
        for (int I=0;I<4;++I) V.Color[I]=std::uint8_t((A.Color[I]+B.Color[I]+1)/2);
    else
        for (int I=0;I<4;++I) V.Color[I]=std::uint8_t(std::lround(std::lerp(double(A.Color[I]),double(B.Color[I]),K)));
    return V;
}

// Секущая поверхность в локальной плоскости колеса. Направление щели
// связываем с косой складкой TYRE_CONTACT. Рисунок остаётся в резине,
// в том числе при повороте колеса и переходе угла через ±π.
struct Slit
{
    Point Radial,Along;
    double Centre,Half,Wide,Side;
    bool Stamped,Print,ShortWall;
    static constexpr bool Shallow(bool Stock,double F) { return Stock && F>20. && F<21.; }
    Slit(double S,double F,double A,double Damage,bool Stock,bool Ink):
        Radial{std::cos(A),0.,std::sin(A)},Along{-Radial.Z,0.,Radial.X},
        // На R14 заканчиваем до внешней хорды, где меняется способ
        // интерполяции WPO приподнятой маркировки.
        Centre(F+(Shallow(Stock,F) ? .47 : .53)*(28.48-F)),
        Half(.21*(28.48-F)*(.35+.65*Damage)),
        Wide(std::min(.66,.14*(28.48-F))*Damage),Side(S),
        Stamped(Stock),Print(Ink),ShortWall(Shallow(Stock,F)) {}

    struct Sample { std::uint32_t Id; double X,Z,Y; };
    Sample Project(Point P,std::uint32_t Id) const
    {
        const double X=Radial.Dot(P)-Centre;
        return {Id,X,Along.Dot(P)+.52*X,Side*P.Y};
    }
    // Профиль зависит от X. Используем только полные совпадения координат.
    struct RidgeSample { double X{},Shift{},Radius{}; bool Valid=false; };
    std::array<RidgeSample,128> RidgeCache{};
    double Distance(Sample P)
    {
        // Подмешиваем старшие биты мантиссы. Коллизия приводит только к пересчёту.
        const auto Key=std::bit_cast<std::uint64_t>(P.X);
        auto& R=RidgeCache[(Key^(Key>>24)^(Key>>40))%RidgeCache.size()];
        if (!R.Valid || R.X!=P.X)
        {
            const double U=P.X/Half;
            const double Wall=1.-U*U;
            const double Shift=.113*std::sin(7.*P.X)+.062*std::sin(19.*P.X+.6)+.025*std::sin(36.*P.X);
            const double Ridge=.85+.09*std::sin(13.*P.X+.9)+.057*std::sin(32.*P.X);
            R={P.X,Shift,Wide*Ridge*Wall,true};
        }
        const double D=std::abs(P.Z+R.Shift)-R.Radius;
        return std::abs(D)<.0002 ? 0. : D;
    }
    static constexpr double CurlWidth=.38,Margin=.6;
    // Короткое ребро на фаске буквы может соседствовать с длинным
    // веером. Захватываем ещё 2 мм для деления, без расширения прорези.
    static constexpr double PrintMargin=.80,TipMargin=.42,TipInset=.02;
    bool InCurl(Sample P) const
    {
        return P.Y>5. && std::abs(P.X)<Half && std::abs(P.Z)<=Wide+Margin;
    }

    // Срез кромки заворачивается сильнее со стороны растяжения.
    // Функция одинакова у основания надписи и у самой надписи.
    double Lift(Sample P)
    {
        if (!InCurl(P)) return 0.;
        const double Edge=std::clamp(1.-std::abs(Distance(P))/CurlWidth,0.,1.);
        if (Edge==0.) return 0.;
        const double T=Edge*Edge*(3.-2.*Edge);
        const double K=std::max(0.,1.-P.X*P.X/(Half*Half));
        return Side*Wide*T*K*(.21+.12*std::sin(8.*P.X+P.Z)+.08*std::sin(15.*P.X-2.*P.Z)+.125*P.Z);
    }
    bool RadialSpan(double Low,double High) const
    {
        return Low<Half+(ShortWall ? .23 : .125) && High>-Half-.04;
    }
    bool Near(Sample A,Sample B,bool Broad=false,bool FullWall=false) const
    {
        // Оба треугольника общего ребра обязаны выбрать одни точки
        // деления. Иначе на складке между ними откроется щель после WPO.
        // На плече у протектора делим ещё 1,25 мм за концом разрыва.
        // У R14 доходим до внешнего ряда окантовки в 2,3 мм от конца.
        // На внутренней стороне оставляем исходный переход к борту.
        // Заходим на 0,2 мм внутрь обоих концов разрыва. На этом участке
        // длинная сторона фаски иначе выворачивается при сжатии об асфальт.
        const bool Tip=std::max(std::abs(A.X),std::abs(B.X))>=Half-TipInset;
        // На полном разрыве R13 узкий веер вдоль щели может сложиться
        // под нагрузкой. Поддерживаем такие рёбра до края полосы загиба.
        const bool Parallel=FullWall && std::max(A.X,B.X)<Half+.125 &&
            std::abs(A.Z-B.Z)<.20*std::abs(A.X-B.X);
        const double Pad=Parallel ? Margin : (Stamped && Broad ? (Tip ? TipMargin : CurlWidth) : .27);
        return RadialSpan(std::min(A.X,B.X),std::max(A.X,B.X)) &&
               std::min(A.Z,B.Z)<Wide+Pad && std::max(A.Z,B.Z)>-Wide-Pad &&
               std::max(A.Y,B.Y)>6.;
    }
};

struct Builder
{
    using Index=std::uint32_t;
    using Sample=Slit::Sample;
    Mesh& Part;
    Slit Shape;
    double PrintReach;
    bool PartialPrint,SupportStroke,TrailRing;
    // В середине неполной прорези длинная фаска буквы изгибается
    // над осевшей боковиной. В пределах 5 мм от центра сохраняем
    // поперечный охват полного разрыва плюс полосу загиба. Оба
    // треугольника общей стороны тестируют только концы этого ребра.
    bool PrintBand(const Sample& A,const Sample& B) const
    {
        return std::min(A.X,B.X)<.50 && std::max(A.X,B.X)>-.50 &&
            std::min(A.Z,B.Z)<.66+Slit::CurlWidth && std::max(A.Z,B.Z)>-.66-Slit::CurlWidth;
    }

    // При полном разрыве R13 верх букв (радиус до 22,4 см) попадает
    // на внутренний конец складки. Центр щели находится на 24,0714 см.
    bool Letter(double OuterX) const { return SupportStroke && !PartialPrint && OuterX<-1.6; }
    static constexpr double CrossLimit=.27*.27;

    std::vector<Index> Next;
    // U рельефа совпадает с частью диапазона U основы. Отмечаем
    // только вершины оттиска, в том числе новые точки на срезе.
    std::vector<std::uint8_t> Stamp;
    std::size_t Budget;
    bool Changed=false,Failed=false;
    int Walls=0;
    Builder(Mesh& In,double Side,double Flange,double Angle,double Amount,bool Stamped,bool Print,
            bool Trail=false,bool Support=false):
        Part(In),Shape(Side,Flange,Angle,Amount,Stamped,Print),
        // У широкого разрыва MT длинная фаска надписи доходит на 9,2 мм
        // за кромку. К моменту входа ближнего конца в зону загиба (3,8 мм)
        // надо захватить и дальний. Отношение 15,805 / (10,309 − 3,8) ≈ 2,43.
        PrintReach(Trail && Stamped ? std::max(Slit::PrintMargin,1.43*Shape.Wide) : Slit::PrintMargin),
        PartialPrint(Support && Stamped && Amount<1. && std::abs(Flange-19.1)<1.e-6),
        SupportStroke(Support && Stamped && !Trail && !Print && std::abs(Flange-19.1)<1.e-6),
        TrailRing(Trail && Support && Stamped && !Print && Amount>=1. && std::abs(Flange-19.1)<1.e-6),
        Budget(In.Nodes.size()+50000)
    {
        Next.reserve(In.Indices.size()+ExtraIndices);
    }

    Index Add(Vertex V)
    {
        if (Part.Nodes.size()>=Budget) { Failed=true; return 0; }
        Part.Nodes.push_back(V);
        return Index(Part.Nodes.size()-1);
    }
    void Tri(Index A,Index B,Index C)
    {
        Next.push_back(A);Next.push_back(B);Next.push_back(C);
    }
    Sample Mix(Sample A,Sample B,double K)
    {
        if (K<=0.) return A;
        if (K>=1.) return B;
        const auto I=Add(Blend(Part.Nodes[A.Id],Part.Nodes[B.Id],K));
        return Shape.Project(Part.Nodes[I].P,I);
    }

    // Внутренняя поверхность проходит через четыре слоя. На верхнем
    // ребре точно повторяем координаты разрезанного треугольника.
    struct Flank
    {
        Sample Site;
        double Rise,Bend;
    };
    Flank Sidewall(Sample S)
    {
        return {S,Shape.Lift(S),.88+.28*std::sin(17.*S.X+3.*S.Z)};
    }
    Point Inset(const Flank& F,double Depth) const
    {
        const auto& S=F.Site;
        const double Curl=Depth*(.46-Depth)*F.Bend;
        return Part.Nodes[S.Id].P+Point{0.,F.Rise-Shape.Side*Depth,0.}-
               Shape.Along*(Curl*S.Z)-Shape.Radial*(.15*Curl*S.X);
    }
    void Strip(const Vertex& A,const Vertex& B,Point P,Point Q,Point R,Point S,std::uint8_t Tone)
    {
        const Point N=Unit((R-Q).Cross(P-Q)),T=Unit(Q-P);
        const auto Make=[&](Vertex V,Point Pos)
        {
            V.P=Pos;V.N=N;V.T=T;V.Sign=1.;
            V.Color={Tone,Tone,std::uint8_t(Tone+1),251};
            if (Shape.Stamped) { V.U=-12.88;V.V=-12.; }
            return Add(V);
        };
        const auto I=Make(A,P),J=Make(B,Q),K=Make(A,R),L=Make(B,S);
        Tri(J,I,K);
        Tri(J,K,L);
    }
    void Fibre(Vertex Root,double Sign,unsigned Key)
    {
        // Обрыв текстильного пучка. Небольшой разброс длины, изгиба и
        // потемнения воспроизводим при каждом открытии одного колеса.
        auto Random=[&]()
        {
            Key=Key*1664525u+1013904223u;
            return double(Key>>8)/16777216.;
        };
        const double Fray=Random();
        double Length=(.215+.65*Fray*Fray)*std::min(1.,Shape.Wide/.55);
        const double Width=.014+.019*Random();
        const auto Shade=std::uint8_t(12+41*Random());
        // Порядок вычисления двух слагаемых отличается у компиляторов.
        // Сначала берём касательную составляющую, затем радиальную.
        const double Along=.52+.50*Random();
        const double Radial=.31+.87*Random();
        const Point Axis=Unit(Shape.Radial*Radial+Shape.Along*Along)*(-Sign);
        const Point Y{0.,Shape.Side,0.};
        const Point Z=Unit(Axis.Cross(Y));
        // Не выводим оборванный конец через противоположный край.
        for (int Step=1;Step<=12;++Step)
        {
            const double L=Length*(Step/12.);
            if (L>.14 && Shape.Distance(Shape.Project(Root.P+Axis*L,0))>-.075)
            {
                Length=L-.06;
                break;
            }
        }
        if (Length<.15) return;
        const double Curve=(Random()-.5)*Length*.32;
        const double Spring=(Random()-.60)*Length*.40;
        Root.P.Y+=Shape.Lift(Shape.Project(Root.P,0));
        Root.P=Root.P+Y*(-.22-.045*Random())-Axis*.075;
        Root.Color={Shade,std::uint8_t(.81*Shade),std::uint8_t(.54*Shade),250};
        if (Shape.Stamped) { Root.U=-12.79;Root.V=-12.; }
        constexpr int Sides=7;
        const auto First=Index(Part.Nodes.size());
        for (int K=0;K<4;++K)
        {
            const double T=K/3.;
            const Point Centre=Root.P+Axis*(Length*T)+Y*(T*T*Spring)+Z*(T*T*Curve);
            for (int J=0;J<Sides;++J)
            {
                const double A=J*(6.283185307179586/Sides)+.24*T;
                Vertex V=Root;
                V.N=Y*std::cos(A)+Z*std::sin(A);
                V.P=Centre+V.N*(Width*(1.-.65*T*T*T));
                V.T=Axis;V.Sign=1.;
                Add(V);
            }
            if (Failed) return;
            if (!K) continue;
            for (int J=0;J<Sides;++J)
            {
                const Index P=First+(K-1)*Sides+J,Q=First+(K-1)*Sides+(J+1)%Sides;
                Tri(P,P+Sides,Q); Tri(Q,P+Sides,Q+Sides);
            }
        }
        const Index End=Index(Part.Nodes.size());
        for (int J=0;J<Sides;++J)
        {
            Vertex Tip=Part.Nodes[End-Sides+J];
            Tip.N=Axis;
            Tip.T=Y;
            Add(Tip);
        }
        for (int J=1;J<Sides-1;++J) Tri(End,End+J+1,End+J);
    }

    void Edge(Sample A,Sample B)
    {
        const Vertex P=Part.Nodes[A.Id],Q=Part.Nodes[B.Id];
        if ((P.P-Q.P).Length()<1.e-7) return;
        ++Walls;
        // Смещение и изгиб зависят от конца ребра, глубина меняется по слоям.
        const auto U=Sidewall(A),V=Sidewall(B);
        auto UpperA=Inset(U,0.),UpperB=Inset(V,0.);
        constexpr double Depths[]={.054,.19,.27,.46};
        constexpr std::uint8_t Tones[]={6,3,10,2};
        for (int K=0;K<4;++K)
        {
            const auto LowerA=Inset(U,Depths[K]),LowerB=Inset(V,Depths[K]);
            Strip(P,Q,UpperA,UpperB,LowerA,LowerB,Tones[K]);
            UpperA=LowerA;UpperB=LowerB;
        }
        // Задаём шаг по материалу, а не по числу треугольников на боковине.
        constexpr double Pitch=.117;
        const double L=std::min(A.X,B.X),H=std::max(A.X,B.X);
        const double Sign=A.Z+B.Z>0. ? 1. : -1.;
        const double Start=Pitch*(Sign>0. ? .27 : .71);
        for (int I=int(std::ceil((L-Start)/Pitch));I*Pitch+Start<H;++I)
        {
            const double X=I*Pitch+Start;
            if (std::abs(X)>=.91*Shape.Half) continue;
            const double K=(X-A.X)/(B.X-A.X);
            Fibre(Blend(P,Q,K),Sign,unsigned(I+100)*963421u+(Sign>0. ? 30452u : 752123u));
        }
    }
    void Clip(Sample A,Sample B,Sample C,bool Solid)
    {
        const Sample S[]={A,B,C};
        // На фаске букв высота измеряется долями миллиметра. Если
        // прорезь ближе 10 мкм к вершине рельефа, используем саму
        // вершину, иначе при записи float остаются узкие иглы.
        // Тот же допуск для основы у полной прорези R13. На MT
        // у наружного конца складки два среза могут остаться по разные
        // стороны одной вершины. Подхватываем её в пределах 20 мкм.
        const bool FullWall=Solid && (SupportStroke || TrailRing) && !PartialPrint;
        const double Snap=Solid && TrailRing ? .002 : .001;
        const auto Distance=[&](Sample P)
        {
            const double Value=Shape.Distance(P);
            return (!Solid || FullWall) && std::abs(Value)<Snap ? 0. : Value;
        };
        const double D[]={Distance(A),Distance(B),Distance(C)};
        Sample Polygon[6]{},Exit{},Enter{};
        int Count=0;
        bool Cut=false;
        for (int I=0;I<3;++I)
        {
            const int J=(I+1)%3;
            if (D[I]>=0.) Polygon[Count++]=S[I];
            else Changed=true;
            if ((D[I]<0.)==(D[J]<0.)) continue;
            const auto V=Mix(S[I],S[J],D[I]/(D[I]-D[J]));
            if (D[I]>=0.) Exit=V; else Enter=V;
            Polygon[Count++]=V;
            Cut=true;
        }
        // У конца щели даже короткая диагональ иногда оставляет иглу.
        // Из двух разбиений выбираем лучшее для худшей грани по отношению
        // площади к сумме квадратов рёбер с учётом высоты рельефа.
        if (Count==4 && (FullWall || (!Solid && Letter(std::max({A.X,B.X,C.X})))))
        {
            const auto Quality=[&](int I)
            {
                const Point P=Part.Nodes[Polygon[I].Id].P;
                const Point U=Part.Nodes[Polygon[(I+1)%4].Id].P-P;
                const Point V=Part.Nodes[Polygon[(I+2)%4].Id].P-P;
                const Point W=U-V,N=U.Cross(V);
                const double Sum=U.Dot(U)+V.Dot(V)+W.Dot(W);
                return Sum>0. ? N.Dot(N)/(Sum*Sum) : 0.;
            };
            if (std::min(Quality(1),Quality(3))>std::min(Quality(0),Quality(2)))
                std::rotate(Polygon,Polygon+1,Polygon+4);
        }
        if (!Solid && SupportStroke && !PartialPrint && Count>=3)
        {
            if (Stamp.size()<Part.Nodes.size()) Stamp.resize(Part.Nodes.size()+ExtraNodes);
            for (int I=0;I<Count;++I) Stamp[Polygon[I].Id]=1;
        }
        for (int K=2;K<Count;++K)
        {
            const auto I=Polygon[0].Id,J=Polygon[K-1].Id,L=Polygon[K].Id;
            if (I!=J && I!=L && J!=L) Tri(I,J,L);
        }
        if (Solid && Cut) Edge(Exit,Enter);
    }
    // Основание внутреннего валика MT на полном разрыве. Проекция
    // радиуса 22,96 см в пределах одной хорды с обеих сторон даёт
    // X от −1,31 до −1,11 см и Z от −3,68 до 2,32 см. Общий отбор
    // по ребру нужен и в соседней грани, иначе образуется щель.
    bool SupportBase(const Sample& A,const Sample& B) const
    {
        if (!TrailRing || std::max(A.X,B.X)<=-1.32 || std::min(A.X,B.X)>=-1. ||
            std::max(A.Z,B.Z)<=-4. || std::min(A.Z,B.Z)>=3.) return false;
        // Ограничиваем поддержку полосой до ребра на 23,11 см. За ним
        // боковина меняет уклон и тонкие треугольники загибаются при качении.
        const auto Inner=[&](Sample S)
        {
            const auto& V=Part.Nodes[S.Id].P;
            return V.X*V.X+V.Z*V.Z<23.111*23.111;
        };
        return Inner(A) && Inner(B);
    }
    static constexpr double LimitSquared=.178*.178;
    double Measure(const Sample& J,const Sample& K,bool Solid)
    {
        const double DX=J.X-K.X,DZ=J.Z-K.Z;
        double Length=DX*DX+DZ*DZ;
        if (Shape.Stamped && !Solid)
        {
            // В координатах наклонной прорези длинная фаска буквы
            // укорачивается. Для оттиска нужна длина до проекции.
            const Point D=Part.Nodes[J.Id].P-Part.Nodes[K.Id].P;
            Length=D.Dot(D);
        }
        if (Solid && SupportBase(J,K) && Length>.32*.32) return Length;
        if (Length<=LimitSquared) return 0.;
        // Торцы штриха сохраняют целое поперечное ребро соседнего скоса.
        if (!Solid && Length<CrossLimit && Letter(std::max(J.X,K.X))) return 0.;
        if (!Solid && PartialPrint && PrintBand(J,K)) return Length;
        // Длинная хорда рельефного кольца у самого загиба пересекает
        // прогнутую основу даже с обоими концами снаружи. Сохраняем
        // опоры не реже четверти сектора (7,5° на радиусе 25,6 см).
        if (!Solid && PartialPrint && Length>.84*.84 &&
            std::max(std::abs(J.X),std::abs(K.X))<1.55 &&
            std::max(J.Z,K.Z)>-1.65 && std::min(J.Z,K.Z)<1.65) return Length;
        if (!Shape.Near(J,K,false,Solid && SupportStroke && !PartialPrint))
        {
            // Переход к длинным исходным рёбрам. За кромкой делим
            // только фаску оттиска внутри полосы загиба и края
            // боковины у конца прорези, сохраняя сам контур разреза.
            if (!Shape.Stamped || !Shape.Near(J,K,true)) return 0.;
            double Fold=Slit::CurlWidth;
            if (Solid)
            {
                // На частичной прорези поддерживаем также длинную грань
                // основания на 1,5 мм внутрь конца разреза, вне загиба.
                const double Inset=PartialPrint ? .15 : Slit::TipInset;
                if (std::max(std::abs(J.X),std::abs(K.X))<Shape.Half-Inset) return 0.;
            }
            else if (Shape.ShortWall)
            {
                // На R14 фаска идёт вдоль хорды 7,5°. Делим её целиком,
                // даже если дальний конец выходит за загиб. У кромки
                // оставляем полосу исходного рельефа, у плеча она уже.
                // На длинной хорде порог принадлежит концу фаски.
                // Иначе длинное общее ребро остаётся целым, а его
                // медианы уточняются до вырождения дочерних граней.
                if (Length>.84*.84)
                {
                    const auto NearFold=[&](const Sample& S)
                    {
                        return Shape.Distance(S)<(S.X>.25*Shape.Half ? .45 : .62);
                    };
                    return NearFold(J) || NearFold(K) ? 0. : Length;
                }
                Fold=std::min(J.X,K.X)>.25*Shape.Half ? .45 : .62;
            }
            else if (std::max(std::abs(J.Z),std::abs(K.Z))>Shape.Wide+PrintReach) return 0.;
            if (std::min(Shape.Distance(J),Shape.Distance(K))<Fold) return 0.;
        }
        return Length;
    }
    void Divide(const Sample& A,const Sample& B,const Sample& C,bool Solid,
                double AB,double BC,double CA,int Level=0)
    {
        if (Failed) return;
        if (Level>26) { Failed=true;return; }
        const Sample* const P[]={&A,&B,&C};
        const double Length[]={AB,BC,CA};
        int Split=-1;
        double Best=LimitSquared;
        for (int I=0;I<3;++I)
        {
            if (Length[I]>Best) { Best=Length[I];Split=I; }
        }
        if (Split<0) { Clip(A,B,C,Solid);return; }
        const auto& U=*P[Split];
        const auto& V=*P[(Split+1)%3];
        const auto& W=*P[(Split+2)%3];
        const auto Mid=Mix(U,V,.5);
        if (Failed) return;
        // У дочерних треугольников два прежних ребра и один общий отрезок.
        const double Across=Measure(Mid,W,Solid);
        Divide(U,Mid,W,Solid,Measure(U,Mid,Solid),Across,Length[(Split+2)%3],Level+1);
        Divide(Mid,V,W,Solid,Measure(Mid,V,Solid),Length[(Split+1)%3],Across,Level+1);
    }

    // P35Sidewall::Stroke укладывает скосы колец, рисок и букв двумя треугольниками
    // PUF и PFE. При делении по длиннейшему ребру на границе загиба остаются
    // тонкие веера. Под нагрузкой их середина уходит за противоположную грань.
    // Собираем скос по общей диагонали PF и режем поперёк, от основания до
    // гребня. Порядок индексов после сборки статической сетки не фиксирован.
    struct Bevel { Sample P,F,Third; };
    std::vector<Bevel> Pending;
    bool Stroke(Sample A,Sample B,Sample C)
    {
        const auto Squared=[&](Sample J,Sample K)
        {
            const auto D=Part.Nodes[J.Id].P-Part.Nodes[K.Id].P;
            return D.Dot(D);
        };
        const bool Text=Letter(std::max({A.X,B.X,C.X}));
        const double Cross=Text ? CrossLimit : LimitSquared;
        const double Min=Text ? .54*.54 : 1.18*1.18;
        // Радиусы 22,96 / 23,916 / 25,998 см дают хорды от 2,99 см.
        // Короткое поперечное ребро меньше порога обычного деления.
        // У рисок длина от 1,27 см. Исключаем торцы и короткие скосы.
        for (int I=0;;++I)
        {
            if (Squared(A,B)<Cross && Squared(A,C)>Min && Squared(B,C)>Min) break;
            if (I==2) return false;
            const auto T=A; A=B; B=C; C=T;
        }
        const auto Low=[&](Sample V){ return Part.Nodes[V.Id].U<-12.70; };
        if (Low(A)==Low(B)) return false;
        const bool Lower=Low(C),Forward=Low(A)==Lower;
        const auto P=Lower ? C : (Low(A) ? A : B);
        const auto F=Lower ? (Low(A) ? B : A) : C;
        const auto Third=Forward ? A : B;

        const auto V=Part.Nodes[F.Id].P;
        const bool Radial=Squared(P,F)<1.9*1.9;
        if (Text)
        {
            // Обе надписи укладываются в ±26,4° от оси Z. Исключаем
            // стрелки и короткие штрихи. Отбор полосы по общему концу
            // гребня F даёт одинаковое решение для левой и правой фаски.
            const double R2=V.X*V.X+V.Z*V.Z;
            if (Squared(P,F)<.65*.65 || std::abs(F.Z)>3.7 || V.X*V.X>.46*.46*R2 ||
                R2>22.5*22.5 || R2<20.*20.) return false;
        }
        else if (Radial)
        {
            // Риска пресс-формы. Диагональ начинается на радиусе 24,096 см,
            // гребень заканчивается перед плечом. Порог по общей точке F.
            const auto Q=Part.Nodes[P.Id].P;
            const double Begin=Q.X*Q.X+Q.Z*Q.Z,End=V.X*V.X+V.Z*V.Z;
            // При полном разрыве до сгиба достают и соседние риски.
            // Захватываем хорду сектора 7,5° и скос у конца гребня.
            const double Span=SupportStroke && !PartialPrint ? 3.95 : 2.8;
            if (Begin<24.*24. || Begin>24.13*24.13 || End<25.28*25.28 ||
                End>25.84*25.84 || std::abs(F.Z)>Span) return false;
        }
        else
        {
            if (Squared(P,F)<2.90*2.90) return false;
            // Оба скоса имеют одну вершину F. На этапе отбора восстанавливаем
            // начало гребня поворотом на сектор 7,5°. Проверка по P дала бы
            // разные решения для двух скосов кольца. В сетку попадает
            // только настоящий E. Запас 1 мм покрывает полуширину скоса.
            constexpr double Sin=.1305261922200516,Cos=.9914448613738104;
            const auto Start=Shape.Project({Cos*V.X-Shape.Side*Sin*V.Z,V.Y,Cos*V.Z+Shape.Side*Sin*V.X},0);
            const double Reach=Shape.Wide+Slit::Margin+.10;
            if (SupportStroke && !PartialPrint)
            {
                // Две хорды по обе стороны складки. В координате Z
                // учтён наклон разрыва, для сектора колеса убираем его.
                const double AZ=Start.Z-.52*Start.X,BZ=F.Z-.52*F.X;
                if (std::min(AZ,BZ)>3.5 || std::max(AZ,BZ)<-3.5) return false;
            }
            else if (std::min(Start.Z,F.Z)>Reach || std::max(Start.Z,F.Z)<-Reach) return false;
        }

        for (auto& Pair:Pending)
        {
            if (Squared(Pair.P,P)>1.e-10 || Squared(Pair.F,F)>1.e-10) continue;
            const auto E=Lower ? Pair.Third : Third;
            const auto U=Lower ? Third : Pair.Third;
            if (Low(E) || !Low(U)) { Failed=true;return true; }
            // Шаг до 1,1 мм у кольца и риски, до 1,42 мм у буквы. Обе
            // стороны вычисляют точки в одном направлении и без накопления.
            // Если конец риски MT лежит вне полосы разрыва, её гребень
            // проходит через смену уклона. Там нужен половинный шаг.
            // В самой прорези сохраняем более широкие фаски у среза.
            const bool Outer=TrailRing && Radial && std::abs(F.Z)>Shape.Wide;
            // Вне загиба кольцо следует за опорными хордами. Деления
            // на восемь хватает при сжатии, шаг не более 4,3 мм.
            const bool NextRing=SupportStroke && !PartialPrint && !Text && !Radial &&
                (std::min(E.Z,F.Z)>Shape.Wide+Slit::Margin+.1 ||
                 std::max(E.Z,F.Z)<-Shape.Wide-Slit::Margin-.1);
            const int Count=NextRing ? 8 : ((Text || (Radial && !Outer)) ? 16 : 32);
            // На UV-шве нормали и касательные дублей могут различаться.
            // В обоих порядках берём общую диагональ из PFE.
            const auto StartP=Lower ? Pair.P : P, EndF=Lower ? Pair.F : F;
            auto X=StartP,Y=E;
            for (int J=1;J<=Count;++J)
            {
                const auto R=Mix(StartP,U,double(J)/Count),S=Mix(E,EndF,double(J)/Count);
                if (Failed) return true;
                if (Forward) { Clip(X,R,S,false); Clip(X,S,Y,false); }
                else { Clip(X,S,R,false); Clip(X,Y,S,false); }
                X=R; Y=S;
            }
            Pair=Pending.back();
            Pending.pop_back();
            return true;
        }
        Pending.push_back({P,F,Third});
        return true;
    }

    bool Run()
    {
        const auto Size=Part.Nodes.size();
        Part.Nodes.reserve(Size+ExtraNodes);
        if (SupportStroke && !PartialPrint) Stamp.resize(Size+ExtraNodes);
        // Порядок и индексы вне прорези сохраняем непрерывными диапазонами.
        std::size_t Begin=0;
        const auto Flush=[&](std::size_t End)
        {
            if (End>Begin) Next.insert(Next.end(),Part.Indices.data()+Begin,Part.Indices.data()+End);
        };
        for (std::size_t K=0;K<Part.Indices.size();K+=3)
        {
            const Index I=Part.Indices[K],J=Part.Indices[K+1],L=Part.Indices[K+2];
            if (I>=Size || J>=Size || L>=Size) { Failed=true;break; }
            const auto& A=Part.Nodes[I];
            const auto& B=Part.Nodes[J];
            const auto& C=Part.Nodes[L];
            if (Shape.Side*A.P.Y<5. || Shape.Side*B.P.Y<5. || Shape.Side*C.P.Y<5.) continue;
            const auto U=Shape.Project(A.P,I),V=Shape.Project(B.P,J),W=Shape.Project(C.P,L);
            const bool FullWall=SupportStroke && !PartialPrint;
            const bool Base=SupportBase(U,V) || SupportBase(V,W) || SupportBase(W,U);
            const bool Near=Shape.RadialSpan(std::min({U.X,V.X,W.X}),std::max({U.X,V.X,W.X})) &&
                (Shape.Near(U,V,true,FullWall) || Shape.Near(V,W,true,FullWall) || Shape.Near(W,U,true,FullWall));
            const bool Band=PartialPrint && (PrintBand(U,V) || PrintBand(V,W) || PrintBand(W,U));
            // До проверки по гребню захватываем сектор целиком с обеих
            // сторон. По Z достаточны 1,36 + 3,42 * sqrt(1 + 0,52²) + 0,1 см.
            // Вдоль буквы от F до дальнего угла до 2,26 см до проекции.
            // Выбор не должен зависеть от первой вершины треугольника.
            // У R13 ещё одна хорда доходит до 3,5 + 3,42 см от оси.
            // С учётом скоса, наклона и запаса обе грани входят в 8,6 см.
            const bool Sector=(TrailRing || SupportStroke) && ((std::abs(U.Z)<(FullWall ? 8.6 : 5.4) && std::abs(U.X)<2.5) ||
                (Letter(U.X) && std::abs(U.Z)<6.4 && U.X>-5.4));
            if (!Near && !Base && !Band && !Sector && !FullWall) continue;
            // Отдельно обрезаем оттиск и выступающие грунтозацепы.
            // Для толщины берём только несущую боковину, иначе на одном
            // разрезе получилось бы несколько пересекающихся торцов.
            const double Lo=std::min({A.U,B.U,C.U}),Hi=std::max({A.U,B.U,C.U});
            const bool Relief=Shape.Stamped && std::abs(Lo+12.79)<.005 &&
                (std::abs(Hi+12.60)<.005 || std::abs(Hi+12.79)<.005);
            // Смежные грани и торцы могут не попасть в Clip. Помечаем
            // и их исходные вершины, чтобы копии на швах сместились вместе.
            if (FullWall && Relief && Hi>-12.61) Stamp[I]=Stamp[J]=Stamp[L]=1;
            const bool Paired=Sector && Relief && Hi>-12.61 && Stroke(U,V,W);
            if (Failed) break;
            if (!Near && !Paired && !(Base && !Relief) && !(Band && Relief)) continue;
            Flush(K);
            Begin=K+3;
            if (Paired) continue;
            const bool Solid=!Relief && !Shape.Print;
            Divide(U,V,W,Solid,Measure(U,V,Solid),Measure(V,W,Solid),Measure(W,U,Solid));
            if (Failed) break;
        }
        if (Failed || !Pending.empty() || !Changed || (!Shape.Print && Walls<3))
        {
            Part.Nodes.resize(Size);
            return false;
        }
        Flush(Part.Indices.size());
        // После деления и на стыках UV несколько вершин имеют одну позицию.
        // Повторно используем смещение и уклон только при точном совпадении.
        struct Curl { Point Source{},Gradient{}; double Lift=0.; };
        std::array<Curl,128> Cache{};
        for (auto& V:Part.Nodes)
        {
            // Отсчёты sin(2π) и sin(0) на стыке совпадают в резине,
            // но разный знак нуля меняет ветвь atan2 в шейдере.
            if ((TrailRing || SupportStroke) && std::abs(V.P.Z)<1.e-10) V.P.Z=0.;
            if (V.Color[3]==250 || V.Color[3]==251 || V.P.Y*Shape.Side<=5.) continue;
            const auto P=Shape.Project(V.P,0);
            // На сгибе шейдер сдвигает опору и длинные скосы по разным
            // хордам. Оставляем по 0,25 мм запаса с обеих сторон боковины.
            // За двумя секторами запас плавно исчезает. Буквы ниже.
            const auto Id=std::size_t(&V-Part.Nodes.data());
            // Последнее кольцо заканчивается на 26,063 см. Дальше
            // на плече встречается та же шероховатость, что у корня.
            const double R2=V.P.X*V.P.X+V.P.Z*V.P.Z;
            const bool Mark=Id<Stamp.size() && Stamp[Id] && P.X>-4. &&
                R2>22.5*22.5 && R2<26.18*26.18;
            const double Foot=Mark ? std::clamp((-12.60-V.U)/.19,0.,1.) : 0.;
            if (Mark)
            {
                const double Band=std::clamp(8.-std::abs(Shape.Along.Dot(V.P)),0.,1.);
                V.P.Y+=Shape.Side*Band*std::lerp(.025,-.025,Foot);
            }
            if (!Shape.InCurl(P)) continue;
            const auto Key=std::bit_cast<std::uint64_t>(V.P.X)^
                           std::rotl(std::bit_cast<std::uint64_t>(V.P.Z),16);
            Curl& C=Cache[(Key^(Key>>24)^(Key>>40))%Cache.size()];
            if (C.Lift==0. || C.Source.X!=V.P.X || C.Source.Y!=V.P.Y || C.Source.Z!=V.P.Z)
            {
                const double D=Shape.Lift(P);
                if (D==0.) continue;
                C.Source=V.P;
                C.Lift=D;
                V.P.Y+=D;
                constexpr double H=.012;
                const auto Slope=[&](Point Axis)
                {
                    const double Plus=Shape.Lift(Shape.Project(V.P+Axis*H,0));
                    const double Minus=Shape.Lift(Shape.Project(V.P-Axis*H,0));
                    return (Plus-Minus)/(.02+2.*H);
                };
                C.Gradient=Shape.Radial*Slope(Shape.Radial)+Shape.Along*Slope(Shape.Along);
            }
            else V.P.Y+=C.Lift;
            // На выпуклой кромке утапливаем основание ещё на 30 %
            // подъёма (до 0,8 мм). На гребне добавка исчезает.
            if (Mark && Shape.Side*C.Lift>0.)
                V.P.Y-=Shape.Side*Foot*std::min(.08,.30*Shape.Side*C.Lift);
            V.N=Unit(V.N-C.Gradient*V.N.Y);
            V.T=Unit(V.T-V.N*V.N.Dot(V.T));
        }
        // На тонких фасках и обрезанных буквах градиент гладкой
        // поверхности иногда смотрит за край. Разрываем сглаживание
        // только здесь. Проверяем положение после округления до float.
        const auto Quantize=[](Point P){return Point{float(P.X),float(P.Y),float(P.Z)};};
        for (std::size_t K=0;K<Next.size();K+=3)
        {
            const auto I=Next[K],J=Next[K+1],L=Next[K+2];
            const auto& A=Part.Nodes[I];
            if (A.Color[3]!=255 || (I<Size && J<Size && L<Size &&
                std::abs(A.P.Dot(Shape.Radial)-Shape.Centre)>Shape.Half+.5)) continue;
            const auto& B=Part.Nodes[J];
            const auto& C=Part.Nodes[L];
            const Point Origin=Quantize(A.P);
            const Point Face=(Quantize(C.P)-Origin).Cross(Quantize(B.P)-Origin);
            const Point Average=A.N+B.N+C.N;
            const double D=Face.Dot(Average);
            if (D>0. && D*D>.04*Face.Dot(Face)*Average.Dot(Average)) continue;
            const auto Normal=Unit(Face);
            if (Normal.Dot(Normal)<.5) continue;
            // При исчерпании лимита оставляем сглаженные нормали на
            // оставшихся гранях. Геометрия уже построена и проверена.
            if (Part.Nodes.size()+3>Budget) break;
            for (int N=0;N<3;++N)
            {
                auto V=Part.Nodes[Next[K+N]];
                V.N=Normal;
                V.T=Unit(V.T-Normal*Normal.Dot(V.T));
                Next[K+N]=Add(V);
            }
        }
        Part.Indices.swap(Next);
        return true;
    }
};

inline bool Open(Mesh& Part,double Side,double Flange,double Angle,double Amount,bool Stamped,bool Print=false,
                 bool Trail=false,bool Support=false)
{
    if (Side*Side!=1. || !(Amount>0. && Amount<=1.) || !std::isfinite(Angle) ||
        !(Flange>=19. && Flange<=24.) || Part.Indices.size()%3 || Part.Nodes.size()>200000 ||
        Part.Indices.size()>600000) return false;
    return Builder(Part,Side,Flange,Angle,Amount,Stamped,Print,Trail,Support).Run();
}
}
