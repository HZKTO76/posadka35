// Связь непараллельных сечений Soft с объёмным полем для WPO и нормалей.
// Сетка решателя в метрах Three.js. Текстура и точки выборки в локальных см UE.
#pragma once
#include "PosadkaSoft.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace PosadkaDamage
{
struct Point
{
    double X=0,Y=0,Z=0;
    Point operator+(Point B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Point operator-(Point B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Point operator*(double S) const { return {X*S,Y*S,Z*S}; }
    double Dot(Point B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    Point Cross(Point B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
    double Length() const { return std::sqrt(Dot(*this)); }
};

struct Pixel
{
    float X=0, Y=0, Z=0, A=0;
    Point Vector() const { return {X,Y,Z}; }
};
static_assert(sizeof(Pixel)==16);

struct Field
{
    static constexpr int Width=32, Depth=16, Height=16, Band=Width*Depth*Height;
    static constexpr int Rows=Height*Depth*4;
    std::vector<Pixel> Texels;
    // Нижний слой узлов у порогов, самый верхний охватывает крышу и капот.
    static constexpr int NX=7, NY=5, NZ=20;
    static constexpr int Count=NX*NY*NZ;

private:
    struct Binding { int Index; float A,B,C; };
    std::vector<Binding> Grid;
    std::vector<Point> Base, Delta;
    // Отдельный след на исходном металле. Память нужна лишь после юза.
    // В альфе первых двух столбцов кофакторов храним давление и момент
    // высоты. Их отношение даёт центр узкой борозды между узлами сетки.
    struct Groove { float Pressure=0, Moment=0, DX=0, DY=0; };
    std::vector<Groove> Scars;
    // Texels соответствует в точности текущим Base, Delta и Scars,
    // без внешней поправки и без более свежей выборки для подвески.
    bool Current=false;
    template<class T> static bool Equal(const std::vector<T>& A,const std::vector<T>& B)
    {
        return A.size()==B.size() && (A.empty() || !std::memcmp(A.data(),B.data(),A.size()*sizeof(T)));
    }
    static constexpr Point Spacing{450./(Width-1),200./(Depth-1),170./(Height-1)};
    static Point Location(int X,int Y,int Z) { return {X*Spacing.X-225,Y*Spacing.Y-100,Z*Spacing.Z}; }
    static int Offset(int X,int Y,int Z) { return X+Width*(Y+Depth*Z); }
    static Pixel Pack(Point V,double A=0) { return {float(V.X),float(V.Y),float(V.Z),float(A)}; }
    static double Ramp(double A,double B,double V)
    {
        const double T=std::clamp((V-A)/(B-A),0.,1.);
        return T*T*(3-2*T);
    }
    // Сечения вдоль кузова, затем высота сечения и, наконец, сужение у крыши.
    Binding Bind(Point P) const
    {
        const auto Region=[](auto At,double Value,int N,int& I)
        {
            I=0;
            while (I<N-2 && Value>At(I+1)) ++I;
            return std::clamp((Value-At(I))/std::max(At(I+1)-At(I),.01),-.40,1.40);
        };
        int I,J,K;
        const double C=Region([&](int N){return Base[N*NX*NY].X;},P.X,NZ,K);
        auto Along=[&](int U,int V)
        {
            const int Lo=U+NX*(V+NY*K);
            return Base[Lo]*(1-C)+Base[Lo+NX*NY]*C;
        };
        const double B=Region([&](int N){return Along(0,N).Z;},P.Z,NY,J);
        const double A=Region([&](int N){return -((1-B)*Along(N,J).Y+B*Along(N,J+1).Y);},-P.Y,NX,I);
        return {I+NX*(J+NY*K),float(A),float(B),float(C)};
    }
    Point Warp(Binding Q) const
    {
        auto Across=[&](int N)
        {
            const int J=Q.Index+N;
            return Delta[J]*(1.-Q.A)+Delta[J+1]*Q.A;
        };
        auto Up=[&](int N){return Across(N)*(1.-Q.B)+Across(N+NX)*Q.B;};
        return Up(0)*(1.-Q.C)+Up(NX*NY)*Q.C;
    }
    // Две плоскости сходятся на линии пластического сгиба. Координаты
    // заломов заданы на исходном листе, поэтому не «плывут» после удара.
    static double Fold(double X,double Left,double Peak,double Right)
    {
        return std::max(0.,X<Peak ? (X-Left)/(Peak-Left) : (Right-X)/(Right-Peak));
    }

    struct HoodStrip
    {
        double Lift[Width]{};
        double Deck[Width]{};
    };

    // В soft.js восемь передних секций идут от кромки стекла до бампера.
    // У каждой модели свои вылет носа, высота замка и ширина крыльев.
    void Hood(double Y,HoodStrip& Out) const
    {
        const Point Hinge=Base[(NZ-9)*NX*NY+NX*(NY-1)], Lock=Base.back();
        const double HalfWidth=Base[0].Y-3., Back=Hinge.X, Front=Lock.X-8.;
        const double Span=Front-Back;
        if (Span<60 || HalfWidth<50 || std::abs(Y)>=HalfWidth) return;
        const double Side=Y/HalfWidth;
        const double Start=Back+4.;
        const double Peak=Back+.53*Span-.27*std::abs(Y)+.072*Y;
        const double Valley=Back+.705*Span-.117*Y;
        const double Lip=Valley+.49*(Front-Valley);
        // Отдельный короткий сгиб перед замком. На усиленных кромках
        // лонжероны забирают часть нагрузки, там лист поднимается меньше.
        const double Edge=1.-Ramp(.64,.996,std::abs(Side));
        Point Previous{},Moved{},Edges[Width];
        double Length=0.,Crushed=0.;
        int First=0,Last=0;
        for (int I=0;I<Width;++I)
        {
            const double X=Location(I,0,0).X;
            if (X<Back-Spacing.X || X>Front+Spacing.X) continue;
            const double T=std::clamp((X-Back)/Span,0.,1.);
            Out.Deck[I]=Hinge.Z+(Lock.Z-Hinge.Z)*T*T-2.*Side*Side;
            Out.Lift[I]=Fold(X,Start,Peak,Valley)+(.29-.10*Side)*Fold(X,Valley,Lip,Front);
            const Point P{X,Y,Out.Deck[I]}, Q=P+Warp(Bind(P));
            if (First==0) First=I+1;
            else
            {
                Edges[I]=Q-Moved;
                Crushed+=Edges[I].Length();
                Length+=(P-Previous).Length();
            }
            Previous=P;
            Moved=Q;
            Last=I;
        }
        // Восстанавливаем длину нейтральной линии по профилю смятого листа
        // в трёх измерениях. Если лист только повернулся, запас длины нулевой.
        const double Extra=Length-Crushed;
        double Low=0.,High=std::min(38.,Span*.36);
        if (Extra>1.5)
        {
            for (int K=0;K<9;++K)
            {
                const double HeightGuess=.5*(Low+High);
                double Arc=0.;
                for (int I=First;I<=Last;++I)
                {
                    Point D=Edges[I];
                    D.Z+=HeightGuess*(Out.Lift[I]-Out.Lift[I-1]);
                    Arc+=D.Length();
                }
                if (Arc<Length-1.5) Low=HeightGuess;
                else High=HeightGuess;
            }
        }
        const double Lift=Low*Edge*Ramp(1.5,5.,Extra);
        for (double& V:Out.Lift) V*=Lift;
    }

    // Локальное укорочение между соседними сечениями, без жёсткого
    // переноса и поворота. Залом крыла и загиб кромки у крепления бампера.
    void Crease(Point& D,Point P,int X,Point Left,Point Right) const
    {
        const int Prev=X>0, Next=X<Width-1;
        const double DX=(Prev+Next)*Spacing.X;
        const Point Edge=Point{DX,0,0}+Right-Left;
        const double Buckle=Ramp(.045,.58,1.-Edge.Length()/DX);
        if (Buckle<=0) return;
        const double Side=Ramp(47,79,std::abs(P.Y));
        const double Outward=std::copysign(1.,P.Y);
        const double End=Ramp(69,102,std::abs(P.X));
        const double Inset=(P.X>0 ? Base.back().X : -Base.front().X)-std::abs(P.X);
        const double Flange=Fold(Inset,-9.,16.+.16*(P.Z-40.),46.);
        const double Arch=Fold(Inset,28.,55.-.35*std::clamp(P.Z-70.,-55.,55.),94.);
        const double Rail=Ramp(25,54,P.Z)*(1.-Ramp(90,116,P.Z));
        D.Y+=Outward*Side*End*Buckle*(Flange*6.8-Arch*4.6)*(.33+.67*Rail);
        D.Z+=End*Buckle*(1.8*Flange+4.4*Arch)*Ramp(44,81,P.Z)*(P.X>0 ? Side : 1.);
        const double Door=Fold(P.X,-65.,.57*(P.Z-53.),68.);
        D.X+=Side*(1.-End)*Rail*Buckle*Door*3.6;
    }
    template<class Range> bool PrepareFrame(const Range& Frame)
    {
        Current=false;
        if (Base.size()!=Count || Delta.size()!=Count || Frame.size()!=Count) return false;
        for (int N=0;N<Count;++N)
        {
            const Point P{100*Frame[N].Z,-100*Frame[N].X,100*Frame[N].Y};
            Delta[N]=P-Base[N];
            if (!std::isfinite(Delta[N].X+Delta[N].Y+Delta[N].Z) || Delta[N].Dot(Delta[N])>62500) return false;
        }
        return true;
    }
    static constexpr auto Identity=[](Point,Point V){return V;};
    template<class Bend> Pixel Displace(int X,int Y,int Z,const HoodStrip& Strip,Bend& Adjust,Point Left,Point Mid,Point Right) const
    {
        const int N=Offset(X,Y,Z);
        const Point P=Location(X,Y,Z);
        Point D=Adjust(P,Mid);
        Crease(D,P,X,Left,Right);
        if (!Scars.empty())
        {
            const auto& G=Scars[N];
            // След в металле не зависит от частоты обновления поля.
            D.X+=G.DX*(.31+1.07*G.Pressure);
            D.Y+=G.DY*(.31+1.07*G.Pressure);
        }
        D.Z+=Strip.Lift[X]*Ramp(-26.,-5.,P.Z-Strip.Deck[X]);
        D.Z=std::max(D.Z,-std::max(0.,P.Z-6.));
        return Pack(D);
    }
    template<class Sample> static Point Interpolate(Point P,Sample Fetch)
    {
        const double A=std::clamp((P.X+225)/Spacing.X,0.,Width-1.);
        const double B=std::clamp((P.Y+100)/Spacing.Y,0.,Depth-1.);
        const double C=std::clamp(P.Z/Spacing.Z,0.,Height-1.);
        const int I=std::min(int(A),Width-2), J=std::min(int(B),Depth-2), K=std::min(int(C),Height-2);
        Point V;
        for (int Z=0;Z<=1;++Z)
        for (int Y=0;Y<=1;++Y)
        for (int X=0;X<=1;++X)
        {
            const double Weight=(X ? A-I : 1-(A-I))*(Y ? B-J : 1-(B-J))*(Z ? C-K : 1-(C-K));
            V=V+Fetch(I+X,J+Y,K+Z)*Weight;
        }
        return V;
    }
    // Убираем высокочастотное дрожание при смятии ячейки до плоскости.
    Point Column(int Index,int Stride,int Cell,int N,double Step,Point Basis) const
    {
        const int A=Index-(Cell>0 ? Stride : 0), B=Index+(Cell<N-1 ? Stride : 0);
        return Basis+(Texels[B].Vector()-Texels[A].Vector())*(Stride/(Step*(B-A)));
    }
    void Basis(int X,int Y,int Z,float Pressure,float Moment)
    {
        const int N=Offset(X,Y,Z);
        const Point L=Column(N,1,X,Width,Spacing.X,{1,0,0});
        const Point W=Column(N,Width,Y,Depth,Spacing.Y,{0,1,0});
        const Point H=Column(N,Width*Depth,Z,Height,Spacing.Z,{0,0,1});
        const Point A=W.Cross(H), B=H.Cross(L), C=L.Cross(W);
        // Кофакторы дают ту же нормаль, что обратная транспонированная матрица
        // после нормализации. Не делим на почти нулевой объём смятого участка.
        // При потере устойчивости ячейки перпендикуляр следует направлению
        // деформированной поверхности, а не знаку объёма замятой ячейки.
        Texels[N+Band]=Pack(A,Pressure);
        Texels[N+2*Band]=Pack(B,Moment);
        Texels[N+3*Band]=Pack(C);
        // При ходе меньше 7 мм множитель маски смятия равен нулю.
        // У кофакторов и борозд нет такого порога, они уже записаны.
        const auto Shift=Texels[N].Vector();
        if (Shift.Dot(Shift)<.49) { Texels[N].A=0.f; return; }
        const double Strain=std::max({std::abs(L.Length()-1),std::abs(W.Length()-1),
                                      std::abs(H.Length()-1),std::abs(L.Dot(H))*.4});
        Texels[N].A=float(Ramp(.055,.56,Strain)*Ramp(.7,6,Shift.Length()));
    }
    // Облицовка подламывается при сжатии, но при растяжении тянет соседние
    // участки за собой. Кроме рёбер проверяем обе диагонали в плане:
    // без них угол облицовки может сдвигаться поперёк продольного ребра.
    // Отношение предельных длин оценочное для сетки деформации.
    void LimitStrain(const Field& Shared,bool PlateSeat,bool Wheel,double Pull,int X0,int X1,int Y0,int Y1,int Z0,int Z1)
    {
        // До 9 см хода кромку поддерживает полка. Дальше учитываем
        // дополнительную податливость крыла без бокового упора бампера.
        const double Wing=1.235+.035*std::clamp((Pull-9.)/9.2,0.,1.);
        const double Limit=Wheel ? (PlateSeat ? 1.25 : Wing) : 1.31;
        constexpr Point A{Spacing.X,0.,0.},B{0.,Spacing.Y,0.},C{0.,0.,Spacing.Z};
        // Повторный проход нужен только вдоль рёбер изменённых узлов.
        // Ребро и его диагонали проверяются от нижнего угла одной
        // из восьми прилегающих ячеек. У нулевой строки есть запас.
        static_assert(Width<=32);
        std::uint32_t Dirty[(Height+1)*Depth+1];
        for (auto& Row:Dirty) Row=~std::uint32_t{};
        const auto Move=[&](int I,Point P)
        {
            const int Row=I/Width+Depth+1;
            const auto Bit=std::uint32_t{1}<<(I%Width);
            const auto Mask=Bit|(Bit>>1);
            Dirty[Row]|=Mask;
            Dirty[Row-1]|=Mask;
            Dirty[Row-Depth]|=Mask;
            Dirty[Row-Depth-1]|=Mask;
            // Свободный ход листа 15 см. При упоре в колесо торец
            // облицовки разгибается ещё на 11 см. Крыло дополнительно
            // следует за боковым смещением нагруженной стойки.
            const auto Anchor=Shared.Texels[I].Vector();
            const auto D=P-Anchor;
            const double Travel=Wheel ? (PlateSeat ? 26. : 15.8+Pull) : 15.;
            Texels[I]=Pack(D.Dot(D)>Travel*Travel ? Anchor+D*(Travel/D.Length()) : P);
        };
        // Для номера на облицовке оставляем опоры под самой площадкой
        // и ближайшим рядом ячеек под её кромками. У узкого бруса классики
        // номер закреплён на фартуке и не может удерживать сам брус.
        constexpr int SeatStart=int((100.-26.)/Spacing.Y);
        constexpr int SeatEnd=Depth-1-SeatStart;
        const auto Fixed=[PlateSeat](int N)
        {
            const int Y=N/Width%Depth;
            return PlateSeat && Y>=SeatStart && Y<=SeatEnd;
        };
        const auto Pair=[&](int I,int J,Point Edge)
        {
            const auto P=Texels[I].Vector(),Q=Texels[J].Vector();
            const auto E=Edge+(Q-P);
            const double S=E.Dot(E),M=Edge.Dot(Edge)*Limit*Limit;
            if (S<=M) return;
            const auto V=E*(1.-std::sqrt(M/S));
            if (!Fixed(I)) Move(I,P+V*(Fixed(J)?1.:.5));
            if (!Fixed(J)) Move(J,Q-V*(Fixed(I)?1.:.5));
        };
        // Меняем направление каждого прохода. Под опорой колеса
        // проверяем и вертикальные диагонали, повторяем пару проходов.
        for (int Pass=0;Pass<(Wheel ? 4:2);++Pass)
        for (int K=Z0;K<=Z1;++K)
        for (int J=Y0;J<=Y1;++J)
        for (int I=X0;I<=X1;++I)
        {
            const int X=Pass%2 ? X1+X0-I:I,Y=Pass%2 ? Y1+Y0-J:J,Z=Pass%2 ? Z1+Z0-K:K;
            if (PlateSeat && Y>=SeatStart && Y<SeatEnd) continue;
            const int N=Offset(X,Y,Z);
            auto& Row=Dirty[N/Width+Depth+1];
            const auto Bit=std::uint32_t{1}<<X;
            if (!(Row&Bit)) continue;
            Row&=~Bit;
            if (X<X1) Pair(N,N+1,A);
            if (Y<Y1) Pair(N,N+Width,B);
            if (Z<Z1) Pair(N,N+Width*Depth,C);
            if (Wheel && Z<Z1)
            {
                constexpr int L=Width*Depth;
                if (X<X1)
                {
                    Pair(N,N+L+1,A+C);
                    Pair(N+1,N+L,C-A);
                }
                if (Y<Y1)
                {
                    Pair(N,N+L+Width,B+C);
                    Pair(N+Width,N+L,C-B);
                }
            }
            if (X<X1 && Y<Y1)
            {
                Pair(N,N+Width+1,A+B);
                Pair(N+1,N+Width,B-A);
            }
        }
    }

    // Ограничение объёма у углов деформированной ячейки облицовки.
    // Три ребра от угла задают ориентированный объём. Его градиент
    // распределяет поправку между четырьмя узлами без переноса центра.
    void KeepOrientation(const Field& Shared,bool Wheel,bool PlateSeat,double Pull,int X0,int X1,int Y0,int Y1,int Z0,int Z1,Point Plate)
    {
        if (X0>=X1 || Y0>=Y1 || Z0>=Z1) return;
        constexpr double Reference=Spacing.X*Spacing.Y*Spacing.Z;
        const double Margin=(Wheel ? (PlateSeat ? .18 : .09) : PlateSeat ? .08 : .035)*Reference;
        const double Limit=(Wheel ? (PlateSeat ? .24 : .145) : PlateSeat ? .125 : .07)*Reference;
        // Каждый узел зависит лишь от себя и шести соседей. После первого
        // прохода повторно проверяем только углы с изменившимися рёбрами.
        // Одна маска на ряд X. По одному запасному слою на краях по Z.
        static_assert(Width<=32);
        std::uint32_t Dirty[(Height+2)*Depth];
        for (auto& Row:Dirty) Row=~std::uint32_t{};
        const auto Mark=[&](int Index)
        {
            const int Row=Index/Width+Depth;
            const auto Bit=std::uint32_t{1}<<(Index%Width);
            Dirty[Row]|=Bit|(Bit<<1)|(Bit>>1);
            Dirty[Row-1]|=Bit;
            Dirty[Row+1]|=Bit;
            Dirty[Row-Depth]|=Bit;
            Dirty[Row+Depth]|=Bit;
        };
        // Стандартная табличка 52 × 11,2 см. Не меняем узлы поля,
        // из которых материал интерполирует её положение. При сгибе
        // переносим поправку объёма на свободные узлы рядом с рамкой.
        const auto Pinned=[Plate](int N)
        {
            if (!Plate.X) return false;
            const auto D=Location(N%Width,N/Width%Depth,N/(Width*Depth))-Plate;
            return std::abs(D.X)<Spacing.X && std::abs(D.Y)<26.+Spacing.Y &&
                   std::abs(D.Z)<5.6+Spacing.Z;
        };
        const auto Put=[&](int N,Point P)
        {
            if (Pinned(N)) return;
            if (PlateSeat) { Texels[N]=Pack(P); return; }
            const auto Anchor=Shared.Texels[N].Vector();
            const auto Gap=P-Anchor;
            // Оставляем на исправление ориентации ещё 1,25 мм.
            const double Travel=15.925+Pull;
            Texels[N]=Pack(Gap.Dot(Gap)>Travel*Travel ? Anchor+Gap*(Travel/Gap.Length()) : P);
        };
        for (int Pass=0;Pass<28;++Pass)
        {
            int MinX=X1,MaxX=X0,MinY=Y1,MaxY=Y0,MinZ=Z1,MaxZ=Z0;
            const bool Reverse=Pass%2!=0;
            for (int K=Z0;K<=Z1;++K)
            for (int J=Y0;J<=Y1;++J)
            for (int I=X0;I<=X1;++I)
            {
                const int X=Reverse ? X1+X0-I : I;
                const int Y=Reverse ? Y1+Y0-J : J;
                const int Z=Reverse ? Z1+Z0-K : K;
                const int N=Offset(X,Y,Z);
                auto& Row=Dirty[N/Width+Depth];
                const auto Bit=std::uint32_t{1}<<X;
                if (!(Row&Bit)) continue;
                // Новая поправка может затронуть уже пройденные углы.
                // Поэтому снимаем отметку до проверки, а не после.
                Row&=~Bit;
                // Если все восемь углов устойчивы, считаем шесть рёбер
                // и четыре общие нормали ровно один раз. Иначе полная
                // проверка ниже учтёт смещение ребра после каждой поправки.
                // На границе используем единственное существующее ребро
                // для обеих проверок вдоль соответствующей оси.
                {
                    const auto O=Texels[N].Vector();
                    auto Left=X==X0 ? Point{} : Point{Spacing.X,0,0}+(O-Texels[N-1].Vector());
                    auto Right=X==X1 ? Point{} : Point{Spacing.X,0,0}+(Texels[N+1].Vector()-O);
                    auto Front=Y==Y0 ? Point{} : Point{0,Spacing.Y,0}+(O-Texels[N-Width].Vector());
                    auto Back=Y==Y1 ? Point{} : Point{0,Spacing.Y,0}+(Texels[N+Width].Vector()-O);
                    auto Top=Z==Z1 ? Point{} : Point{0,0,Spacing.Z}+(Texels[N+Width*Depth].Vector()-O);
                    auto Bottom=Z==Z0 ? Point{} : Point{0,0,Spacing.Z}+(O-Texels[N-Width*Depth].Vector());
                    if (X==X0) Left=Right;
                    if (X==X1) Right=Left;
                    if (Y==Y0) Front=Back;
                    if (Y==Y1) Back=Front;
                    if (Z==Z0) Bottom=Top;
                    if (Z==Z1) Top=Bottom;
                    const auto Check=[&](Point Normal)
                    {
                        return Left.Dot(Normal)>=Margin && Right.Dot(Normal)>=Margin;
                    };
                    if (Check(Front.Cross(Bottom)) && Check(Back.Cross(Bottom)) &&
                        Check(Front.Cross(Top)) && Check(Back.Cross(Top))) continue;
                }
                for (int A=X==X0 ? 1 : -1;A<=(X==X1 ? -1 : 1);A+=2)
                for (int B=Y==Y0 ? 1 : -1;B<=(Y==Y1 ? -1 : 1);B+=2)
                for (int C=Z==Z0 ? 1 : -1;C<=(Z==Z1 ? -1 : 1);C+=2)
                {
                    const int L=N+A,W=N+B*Width,H=N+C*Width*Depth;
                    const auto O=Texels[N].Vector();
                    const auto U=Point{Spacing.X,0,0}+(Texels[L].Vector()-O)*A;
                    const auto V=Point{0,Spacing.Y,0}+(Texels[W].Vector()-O)*B;
                    const auto T=Point{0,0,Spacing.Z}+(Texels[H].Vector()-O)*C;
                    const auto Normal=V.Cross(T);
                    const double Volume=U.Dot(Normal);
                    if (Volume>=Margin) continue;
                    const auto GL=Normal*A,GW=T.Cross(U)*B,GH=U.Cross(V)*C;
                    const auto G=GL+GW+GH;
                    const double Sum=(Pinned(N) ? 0. : G.Dot(G))+(Pinned(L) ? 0. : GL.Dot(GL))+
                                     (Pinned(W) ? 0. : GW.Dot(GW))+(Pinned(H) ? 0. : GH.Dot(GH));
                    if (Pass>=4 && Volume<0.)
                    {
                        // У полностью сложенной ячейки нормали могут
                        // выродиться. Снимаем часть сдвига рёбер относительно
                        // среднего смещения, сохраняя перенос всей детали.
                        const auto Mean=(O+Texels[L].Vector()+Texels[W].Vector()+Texels[H].Vector())*.25;
                        for (int Index:{N,L,W,H})
                        {
                            const auto D=Texels[Index].Vector();
                            Put(Index,D+(Mean-D)*std::min(.125,-Volume/Reference));
                        }
                    }
                    else
                    {
                        const double Scale=std::min((Limit-Volume)/std::max(1.e-6,Sum),
                            2./std::sqrt(std::max(1.e-6,Sum)));
                        Put(N,O-G*Scale);
                        Put(L,Texels[L].Vector()+GL*Scale);
                        Put(W,Texels[W].Vector()+GW*Scale);
                        Put(H,Texels[H].Vector()+GH*Scale);
                    }
                    Mark(N); Mark(L); Mark(W); Mark(H);
                    MinX=std::min(MinX,X); MaxX=std::max(MaxX,X);
                    MinY=std::min(MinY,Y); MaxY=std::max(MaxY,Y);
                    MinZ=std::min(MinZ,Z); MaxZ=std::max(MaxZ,Z);
                }
            }
            if (MinX>MaxX) break;
            // Повторяем только в зоне смятия и у её соседей. Поправка
            // двигает узлы на один шаг от найденного угла.
            X0=std::max(X0,MinX-2); X1=std::min(X1,MaxX+2);
            Y0=std::max(Y0,MinY-2); Y1=std::min(Y1,MaxY+2);
            Z0=std::max(Z0,MinZ-2); Z1=std::min(Z1,MaxZ+2);
        }
    }
public:
    void ClearScratches() { Current=false; Scars.clear(); }
    void CopyScratches(const Field& Other) { Current=false; Scars=Other.Scars; }

    // Метры Three.js. Slip — скорость контакта вдоль (Nz,0,-Nx).
    // Ширина и прижим задают зону смятия, скорость скольжения — длину.
    void Scratch(PosadkaSoft::Vec Contact,PosadkaSoft::Vec Normal,double Slip,double Speed,double WidthM)
    {
        const double Horizontal=std::hypot(Normal.X,Normal.Z), Slide=std::abs(Slip);
        if (!(Contact.Squared()<36. && Normal.Squared()<1.e6 && Horizontal>.001 &&
              Speed>.55 && Speed<1000. && Slide>.7 && Slide<1000. && WidthM>0 && std::isfinite(WidthM))) return;
        Current=false;
        const Point Inward{Normal.Z/Horizontal,-Normal.X/Horizontal,0.};
        const Point Along=Point{Inward.Y,-Inward.X,0.}*(Slip<0 ? -1. : 1.);
        const Point Start{100.*Contact.Z,-100.*Contact.X,100.*Contact.Y};
        const double Radius=std::clamp(WidthM*100.,5.,36.);
        const double Length=std::min(285.,Slide*(14.-6.*Ramp(2.,16.,Speed))+.46*Radius);
        const double Pressure=Ramp(.7,3.7,Slide)*Ramp(.55,1.6,Speed)*(.53+.47*Ramp(1.5,10.,Speed));
        const double Grade=.021*Along.X-.012*Along.Y;
        if (Scars.empty()) Scars.resize(Band);
        for (int Y=0;Y<Depth;++Y)
        for (int X=0;X<Width;++X)
        {
            const Point Gap=Location(X,Y,0)-Start;
            const double T=Gap.Dot(Along), Surface=std::abs(Gap.Dot(Inward));
            const double Path=Ramp(-10.-.4*Radius,0.,T)*(1.-Ramp(.72*Length,Length+11.,T));
            const double ContactMask=Path*(1.-Ramp(10.,28.+.5*Radius,Surface));
            if (ContactMask<=0.) continue;
            const double Centre=std::clamp(Start.Z+Grade*T,0.,170.);
            for (int Z=0;Z<Height;++Z)
            {
                const double H=std::abs(Z*Spacing.Z-Centre);
                const double Q=Pressure*ContactMask*(1.-Ramp(4.,13.+.39*Radius,H));
                if (Q<=0.) continue;
                auto& G=Scars[Offset(X,Y,Z)];
                const double Add=(1.-G.Pressure)*Q;
                G.Pressure+=float(Add);
                G.Moment+=float(Add*Centre/170.);
                G.DX+=float(Add*Inward.X);
                G.DY+=float(Add*Inward.Y);
            }
        }
    }

    template<class Range> bool InitSites(const Range& Rest)
    {
        if (Rest.size()!=Count) return false;
        ClearScratches();
        Base.resize(Count);
        Delta.resize(Count);
        for (int N=0;N<Count;++N) Base[N]={100*Rest[N].Z,-100*Rest[N].X,100*Rest[N].Y};
        Grid.clear();
        Texels.clear();
        return true;
    }
    template<class Range> bool Init(const Range& Rest)
    {
        if (!InitSites(Rest)) return false;
        Grid.resize(Band);
        Texels.resize(4*Band);
        for (int Z=0;Z<Height;++Z)
        for (int Y=0;Y<Depth;++Y)
        for (int X=0;X<Width;++X) Grid[Offset(X,Y,Z)]=Bind(Location(X,Y,Z));
        return true;
    }

    // При нескольких физических шагах между кадрами рендера обновляем
    // только восемь узлов поля вокруг каждой стойки. Кофакторы, отражения
    // и текстуру деформации оставляем до полной перерисовки.
    template<class Range,std::size_t N> bool SampleStruts(const Range& Frame,const Point (&Sites)[N],Point (&D)[N])
    {
        for (const auto& P:Sites)
            if (!std::isfinite(P.X) || !std::isfinite(P.Y) || !std::isfinite(P.Z)) return false;
        if (!PrepareFrame(Frame)) return false;
        HoodStrip Strips[Depth];
        bool Ready[Depth]{};
        const auto Fetch=[&](int X,int Y,int Z)
        {
            if (!Ready[Y])
            {
                Hood(Location(0,Y,0).Y,Strips[Y]);
                Ready[Y]=true;
            }
            // Округление до float происходит до интерполяции, как в Update.
            const auto AtX=[&](int I)
            {
                return Warp(Grid.empty() ? Bind(Location(I,Y,Z)):Grid[Offset(I,Y,Z)]);
            };
            return Displace(X,Y,Z,Strips[Y],Identity,AtX(std::max(X-1,0)),AtX(X),
                            AtX(std::min(X+1,Width-1))).Vector();
        };
        for (std::size_t I=0;I<N;++I) D[I]=Interpolate(Sites[I],Fetch);
        return true;
    }

    template<class Range> bool Update(const Range& Frame)
    {
        const bool Ok=Update(Frame,Identity);
        Current=Ok;
        return Ok;
    }
    template<class Range,class Bend> bool Update(const Range& Frame,Bend Adjust)
    {
        if (!PrepareFrame(Frame) || Grid.size()!=Band || Texels.size()!=4*Band) return false;
        Project(Adjust,Grid);
        return true;
    }
private:
    template<class Bend> void Project(Bend& Adjust,const std::vector<Binding>& Map)
    {
        HoodStrip Strips[Depth];
        for (int Y=0;Y<Depth;++Y) Hood(Location(0,Y,0).Y,Strips[Y]);
        for (int Z=0;Z<Height;++Z)
        for (int Y=0;Y<Depth;++Y)
        {
            // Соседние заломы используют одни и те же три смещения.
            // Сохраняем исходную точность до упаковки канала FP32.
            Point Row[Width];
            for (int X=0;X<Width;++X)
                Row[X]=Warp(Map.empty() ? Bind(Location(X,Y,Z)):Map[Offset(X,Y,Z)]);
            for (int X=0;X<Width;++X)
                Texels[Offset(X,Y,Z)]=Displace(X,Y,Z,Strips[Y],Adjust,Row[std::max(X-1,0)],
                                             Row[X],Row[std::min(X+1,Width-1)]);
        }
        for (int Z=0;Z<Height;++Z)
        for (int Y=0;Y<Depth;++Y)
        for (int X=0;X<Width;++X)
        {
            const int N=Offset(X,Y,Z);
            Basis(X,Y,Z,Scars.empty() ? 0.f : Scars[N].Pressure,Scars.empty() ? 0.f : Scars[N].Moment);
        }
    }
public:
    // Компактная копия предыдущего физического шага. Поле строится
    // при первом запросе геометрии, даже если между кадрами было
    // несколько шагов. Номер кадра не заменяет сравнение самих узлов.
    template<class Range> bool CaptureSites(const Field& Sites,const Range& Positions)
    {
        // При повторном использовании снимка привязки от прежнего
        // кузова недействительны. Сам снимок их не хранит.
        Grid.clear();
        Texels.clear();
        Base=Sites.Base;
        Delta.resize(Count);
        CopyScratches(Sites);
        if (PrepareFrame(Positions)) return true;
        Delta.clear();
        return false;
    }
    void Materialize(const Field* Rendered)
    {
        if (Base.size()!=Count || Delta.size()!=Count) return;
        const bool Same=Rendered && Equal(Base,Rendered->Base);
        if (Same && Rendered->Current && Rendered->Texels.size()==4*Band &&
            Equal(Delta,Rendered->Delta) && Equal(Scars,Rendered->Scars))
            Texels=Rendered->Texels;
        else
        {
            Texels.resize(4*Band);
            Project(Identity,Same ? Rendered->Grid:Grid);
        }
        Current=true;
    }

private:
    struct OverlayRegion
    {
        int X0,X1,Y0,Y1,Z0,Z1;
        OverlayRegion(Point Center,Point Half)
        {
            const auto Lo=[](double P,double D,int Size){return std::clamp(int(std::floor(P/D))-2,0,Size-1);};
            const auto Hi=[](double P,double D,int Size){return std::clamp(int(std::ceil(P/D))+2,0,Size-1);};
            const Point L=Center-Half-Location(0,0,0),H=Center+Half-Location(0,0,0);
            X0=Lo(L.X,Spacing.X,Width); X1=Hi(H.X,Spacing.X,Width);
            Y0=Lo(L.Y,Spacing.Y,Depth); Y1=Hi(H.Y,Spacing.Y,Depth);
            Z0=Lo(L.Z,Spacing.Z,Height); Z1=Hi(H.Z,Spacing.Z,Height);
        }
    };
public:
    // Только смещение, с теми же округлениями, краем поля и трилинейной
    // выборкой. Из восьми соседей точки считаем только ещё не посещённые.
    template<class Bend,class Test> bool Probe(Point Center,Point Half,Bend Adjust,Test Check) const
    {
        if (Texels.size()!=4*Band) return false;
        const auto [X0,X1,Y0,Y1,Z0,Z1]=OverlayRegion(Center,Half);
        std::vector<Pixel> Samples(Band);
        const auto Fetch=[&](int X,int Y,int Z)
        {
            const int N=Offset(X,Y,Z);
            auto& Sample=Samples[N];
            if (!Sample.A)
            {
                Point D=Texels[N].Vector();
                if (X>=X0 && X<=X1 && Y>=Y0 && Y<=Y1 && Z>=Z0 && Z<=Z1)
                    D=Adjust(Location(X,Y,Z),D);
                Sample=Pack(D,1.); // A отмечает готовность только в локальном буфере.
            }
            return Sample.Vector();
        };
        return Check([&](Point P){return Interpolate(P,Fetch);});
    }

    // В копии уже есть смятие силового каркаса и царапины. Пересчитываем
    // только участок листа с запасом на фильтрацию и производные на границе.
    template<class Bend> bool Overlay(const Field& Shared,Point Center,Point Half,Bend Adjust,
                                      Point Protect={},bool PlateSeat=false,bool Wheel=false,double Pull=0.,Point Plate={})
    {
        if (this==&Shared || Shared.Texels.size()!=4*Band) return false;
        Current=false;
        Texels=Shared.Texels;
        const auto [X0,X1,Y0,Y1,Z0,Z1]=OverlayRegion(Center,Half);
        for (int Z=Z0;Z<=Z1;++Z)
        for (int Y=Y0;Y<=Y1;++Y)
        for (int X=X0;X<=X1;++X)
        {
            const int N=Offset(X,Y,Z);
            const Point D=Adjust(Location(X,Y,Z),Shared.Texels[N].Vector());
            if (!std::isfinite(D.Dot(D))) return false;
            Texels[N]=Pack(D);
        }
        if (Protect.Z>0.)
        {
            // Узлы за пределами облицовки нужны только для фильтрации.
            // Не переносим смятие этих пустых ячеек на видимые кромки.
            const Point A=Center-Protect-Location(0,0,0),B=Center+Protect-Location(0,0,0);
            const int FirstX=std::max(X0,int(std::floor(A.X/Spacing.X))),LastX=std::min(X1,int(std::ceil(B.X/Spacing.X)));
            const int Front=std::max(Y0,int(std::floor(A.Y/Spacing.Y))),Back=std::min(Y1,int(std::ceil(B.Y/Spacing.Y)));
            const int Bottom=std::max(Z0,int(std::floor(A.Z/Spacing.Z))),Top=std::min(Z1,int(std::ceil(B.Z/Spacing.Z)));
            if (PlateSeat || Wheel) LimitStrain(Shared,PlateSeat,Wheel,Pull,FirstX,LastX,Front,Back,Bottom,Top);
            if (!Wheel) KeepOrientation(Shared,false,PlateSeat,Pull,FirstX,LastX,Front,Back,Bottom,Top,Plate);
            // Внешние ряды поля лежат за габаритами машины. Ограничиваем
            // удлинение вспомогательных узлов. При давлении шины объём
            // проверяем последним, чтобы сжатие края не вывернуло арку.
            if (PlateSeat) for (int Y:{0,Depth-1})
            {
                if (Y<Y0 || Y>Y1) continue;
                for (int Z=Z0;Z<=Z1;++Z)
                for (int X=X0;X<=X1;++X)
                {
                    const int N=Offset(X,Y,Z);
                    const auto Anchor=Shared.Texels[N].Vector();
                    const auto Gap=Texels[N].Vector()-Anchor;
                    const double Travel=Wheel ? 26. : 15.;
                    if (Gap.Dot(Gap)>Travel*Travel)
                        Texels[N]=Pack(Anchor+Gap*(Travel/Gap.Length()));
                }
            }
            if (Wheel) KeepOrientation(Shared,true,PlateSeat,Pull,FirstX,LastX,Front,Back,Bottom,Top,Plate);
        }
        for (int Z=std::max(0,Z0-1);Z<=std::min(Height-1,Z1+1);++Z)
        for (int Y=std::max(0,Y0-1);Y<=std::min(Depth-1,Y1+1);++Y)
        for (int X=std::max(0,X0-1);X<=std::min(Width-1,X1+1);++X)
        {
            const int N=Offset(X,Y,Z);
            Basis(X,Y,Z,Shared.Texels[N+Band].A,Shared.Texels[N+2*Band].A);
        }
        return true;
    }

    // Та же трилинейная выборка, что у материала. Нужна для ступиц и проверок без UE.
    Point At(Point P,int Channel=0) const
    {
        if (Texels.empty() || Channel<0 || Channel>3) return {};
        return Interpolate(P,[&](int X,int Y,int Z)
        {
            return Texels[Channel*Band+Offset(X,Y,Z)].Vector();
        });
    }
};
}
