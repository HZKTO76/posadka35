// Обрывки корда и протектора, вылетевшие из пятна контакта.
// Независимые куски в мировых осях UE, физика в метрах, вершины в см.
#pragma once
#include "PosadkaTyreCut.h"

namespace PosadkaTyres::Shreds
{
using PosadkaDamage::Point;
using Cut::Unit;

struct Piece
{
    Point Centre{},Speed{},Omega{};
    Point X{1.,0.,0.},Y{0.,1.,0.},Z{0.,0.,1.};
    Point Half{};
    double Age=0.,Rest=0.;
    unsigned Key=0;

    static constexpr int Segments=32,Sections=10;
    static constexpr double Width[Sections]={-1.,-.99,-.92,-.86,-.15,.15,.86,.92,.99,1.};
    double TopReach=0.,BottomReach=0.;

    double ProfileZ(int I,int J) const
    {
        constexpr double Top[Sections]={-.60,-.14,.55,.87,.95,.95,.87,.55,-.14,-.60};
        const double U=I*2./Segments-1.;
        const double Curl=.33*U*U+.09*std::sin(5.*U+Key);
        const double Notch=I%4==1 && J>=3 && J<=6 ? .41 : 0.;
        return .64*Top[J]+Curl-.23-Notch+.09*Width[J]*U;
    }
    // На последней опоре учитываем действительный изгиб обеих сторон.
    // В полёте достаточно консервативного габарита.
    void Measure()
    {
        if (TopReach>0.) return;
        for (int I=0;I<=Segments;++I) for (int J=0;J<Sections;++J)
        {
            const double H=Half.Z*ProfileZ(I,J);
            TopReach=std::max(TopReach,H);
            BottomReach=std::max(BottomReach,-H);
        }
    }

    Point Rotate(Point P) const { return X*P.X+Y*P.Y+Z*P.Z; }
    double Reach(Point N) const
    {
        const double D=N.Dot(Z);
        const double Height=Rest>0. ? std::lerp(Half.Z,D<0. ? TopReach : BottomReach,std::min(1.,Rest/.12)) : Half.Z;
        return std::abs(N.Dot(X))*Half.X+std::abs(N.Dot(Y))*Half.Y+std::abs(D)*Height;
    }
    void Turn(double Dt)
    {
        const double W=Omega.Length();
        if (W<1.e-7) return;
        const Point Axis=Omega*(1./W);
        const double C=std::cos(W*Dt),S=std::sin(W*Dt);
        const auto Spin=[&](Point P){return P*C+Axis.Cross(P)*S+Axis*(Axis.Dot(P)*(1.-C));};
        X=Unit(Spin(X));
        Z=Unit(X.Cross(Spin(Y)));
        Y=Z.Cross(X);
    }

    // Три луча в плане охватывают окружность описанного радиуса.
    // Проекция одного из них на нормаль вертикальной стены не меньше 1/2.
    // Движение к стене может закончиться до её пересечения центром куска.
    template<class Trace>
    void Walls(Trace&& Ray,Point From,Point& Next,Point Up)
    {
        const double ReachXY=2.01*Half.Length();
        for (Point V:{Point{1.,0.,0.},Point{-.5,.866025404,0.},Point{-.5,-.866025404,0.}})
        {
            Point P,N;
            // На подъёме луч должен пройти над дорогой до стены.
            if (Up.Z>.72) V.Z=std::max(0.,-V.Dot(Up)/Up.Z);
            if (!Ray(From,Next+V*ReachXY,P,N) || std::abs(N.Z)>.5) continue;
            const double Push=Reach(N)-(Next-P).Dot(N);
            if (Push<=0.) continue;
            Next=Next+N*Push;
            const double Closing=Speed.Dot(N);
            if (Closing<0.) Speed=Speed-N*(1.29*Closing);
        }
    }

    template<class Trace>
    void Place(Trace&& Ray,Point Patch)
    {
        // Длинный фрагмент может оказаться по другую сторону забора или
        // под дорогой на спуске ещё до первого такта.
        Point P,N;
        const bool Floor=Ray(Centre+Point{0.,0.,.35},Centre-Point{0.,0.,.35},P,N) && N.Z>.72;
        if (Floor)
            Centre.Z+=std::max(0.,Reach(N)-(Centre-P).Dot(N))/N.Z;
        Walls(Ray,Patch+Point{0.,0.,.08},Centre,Floor ? N : Point{});
        if (Floor) Centre.Z+=std::max(0.,Reach(N)-(Centre-P).Dot(N))/N.Z;
    }

    template<class Trace>
    void Step(double Dt,Trace&& Ray)
    {
        if (Rest>.23) return;
        Age+=Dt;
        Turn(Dt);
        Speed.Z-=9.81*Dt;
        Speed=Speed*(1./(1.+.039*Speed.Length()*Dt));
        Omega=Omega*std::exp(-1.8*Dt);
        Point Next=Centre+Speed*Dt;
        Point P,N;
        // Начинаем выше шага падения и заканчиваем ниже возможной
        // нижней точки, в том числе на наклонной опоре.
        const Point From{Next.X,Next.Y,std::max(Centre.Z,Next.Z)+.05};
        const bool Floor=Ray(From,Next-Point{0.,0.,Half.Length()/.72+.005},P,N) && N.Z>.72;
        if (Floor && (Next-P).Dot(N)<=Reach(N)+.00001)
        {
            const double Closing=Speed.Dot(N);
            const Point Tangent=Speed-N*Closing;
            const double Bounce=Closing<-.55 ? -.29*Closing : std::max(0.,Closing);
            const double Loss=.68*std::max(0.,Bounce-Closing);
            Speed=Tangent*std::max(0.,1.-Loss/std::max(1.e-6,Tangent.Length()))+N*Bounce;
            Omega=Omega*std::exp(-12.*Dt);
            if (Bounce<.12)
            {
                // После последнего отскока тяжёлая лента ложится плашмя.
                const Point Flat=N*std::copysign(1.,N.Dot(Z));
                Z=Unit(Z+(Flat-Z)*std::min(1.,Dt*30.));
                Y=Unit(Z.Cross(X));
                X=Y.Cross(Z);
                Omega=Omega*std::exp(-16.*Dt);
                if (Speed.Length()<.08) { Measure(); Rest+=Dt; } else Rest=0.;
                if (Rest>.23) { Speed=Omega={};Z=Flat;Y=Unit(Z.Cross(X));X=Y.Cross(Z); }
            }
            else Rest=0.;
            Next=Next+N*(Reach(N)-(Next-P).Dot(N));
        }
        else Rest=0.;
        Walls(Ray,Centre,Next,Floor ? N : Point{});
        // При боковом сдвиге вдоль уклона не вдавливаем ленту в землю.
        if (Floor) Next.Z+=std::max(0.,Reach(N)-(Next-P).Dot(N))/N.Z;
        Centre=Next;
    }
};

struct Cloud
{
    std::vector<Piece> Parts;
    static constexpr unsigned Batch=10;
    bool Moving() const
    {
        for (const auto& S:Parts) if (S.Rest<=.23) return true;
        return false;
    }
    void Release(Point Ground,Point Velocity,double Heading,double Side,double Width,unsigned Corner)
    {
        if (Parts.size()+Batch>4*Batch) return;
        const Point F{std::cos(Heading),std::sin(Heading),0.},Out{-F.Y*Side,F.X*Side,0.};
        const double Sign=std::copysign(1.,Velocity.Dot(F));
        const double U=std::min(44.,Velocity.Length());
        for (unsigned I=0;I<Batch;++I)
        {
            auto& S=Parts.emplace_back();
            S.Key=I+1+Corner*Batch;
            unsigned Seed=S.Key*3721u;
            auto Next=[&](){Seed=Seed*1664525u+1013904223u;return (Seed>>8)/16777216.;};
            const double Size=I<3 ? 1. : .4+.31*Next();
            S.Half={Size*(.086+.045*Next()),Width*Size*(.16+.11*Next()),Size*(.008+.006*Next())};
            S.X=F;
            S.Y={-F.Y,F.X,0.};
            S.Centre=Ground-F*(Sign*(.11+S.Half.X+.08*Next()))+
                Out*(Width*(Next()-.35))+Point{0.,0.,S.Half.Z+.05*Next()};
            // Разорванный пояс уже вытянут за колесом. Раскладка его сегментов
            // в см от пятна контакта, зеркально для левого борта и заднего хода.
            constexpr double Spread[Batch][2]={
                {2.4,23.3},{-37.8,18.6},{-11.7,29.9},{-14.2,-.6},{-29.8,14.1},
                {-4.4,10.2},{-6.4,14.4},{-16.4,16.6},{-22.5,21.2},{-2.6,17.4}};
            S.Centre=S.Centre+F*(Sign*Spread[I][0]*.01)+Out*(Spread[I][1]*.01);
            // Из точки схода позади оси кусок уходит по касательной.
            // Доля скорости ступицы зависит от места отрыва и массы куска.
            S.Speed=Velocity*(.08+.35*Next())+Out*(U*(.035+.16*Next()))+
                Point{0.,0.,U*(.045+.18*Next())};
            S.Omega=(Out*(.42+Next())+F*(Next()-.5)+Point{0.,0.,Next()-.5})*(U*Sign/(.46*Size));
        }
    }

    template<class Trace>
    void Step(double Dt,Trace&& Ray)
    {
        for (auto& P:Parts) P.Step(Dt,Ray);
    }
};

// Сломанные ленты разной длины. Десять граней поперечного сечения,
// косые ламели, загнутый край, светлая прослойка корда и неровные торцы.
inline Cut::Mesh Strip(const Piece& S)
{
    Cut::Mesh M;
    constexpr unsigned Count=6*Piece::Sections*(Piece::Segments+1);
    M.Indices.reserve(Count);
    M.Nodes.reserve(Count);
    using Id=std::uint32_t;
    using Colour=std::array<std::uint8_t,4>;
    const Point Size=S.Half*100.;
    const auto Tri=[&](Point A,Point B,Point C,Colour RGB)
    {
        const Point N=Unit((C-A).Cross(B-A));
        const Point T=Unit(B-A);
        for (Point P:{A,B,C})
        {
            M.Indices.push_back(Id(M.Nodes.size()));
            M.Nodes.push_back({P,N,T,-12.84,-12.,1.,RGB});
        }
    };
    const auto Quad=[&](Point A,Point B,Point C,Point D,Colour RGB)
    {
        Tri(A,B,C,RGB);Tri(A,C,D,RGB);
    };
    constexpr int N=Piece::Segments,R=Piece::Sections;
    using Row=std::array<Point,R>;
    const Colour Edge{4,4,5,255},Cord{15,12,9,255},Sole{3,3,4,255},Rubber{6,6,7,255};
    Row Prev{};
    for (int I=0;I<=N;++I)
    {
        const double U=I*2./N-1.;
        Row Here{};
        for (int J=0;J<R;++J)
        {
            const double V=Piece::Width[J];
            const double X=.81*U+.085*V+.010*std::sin(24.*V+S.Key+5.*U)*U*U*U*U;
            const double W=.86+.09*std::sin(23.*U+S.Key+V)+.035*std::sin(41.*U+V);
            const double Z=S.ProfileZ(I,J);
            Here[J]={Size.X*X,Size.Y*W*V,Size.Z*Z};
        }
        if (I)
        {
            for (int J=0;J<R;++J)
            {
                const int K=(J+1)%R;
                const auto Tone=J==0 || J==8 ? Cord : J==9 ? Sole : J==1 || J==7 ? Edge : Rubber;
                Quad(Prev[J],Prev[K],Here[K],Here[J],Tone);
            }
        }
        if (I==0 || I==N)
        {
            // Соединяем с нижней кромкой, сохраняя разный вылет нитей.
            Point Core{};
            for (Point V:Here) Core=Core+V*(1./R);
            for (int J=0;J<R;++J)
            {
                const int K=(J+1)%R;
                if (I) Tri(Core,Here[J],Here[K],J%3 ? Edge : Cord);
                else Tri(Core,Here[K],Here[J],J%3 ? Edge : Cord);
            }
        }
        Prev=Here;
    }
    return M;
}
}
