// Молодёжная, D1. Метры UE, от конца дороги 151 к началу дороги 229.
// Точки разрыва из runtime/world.json, две вершины way 696479752
// из Docs/Handoff/Kharovsk/Extent/Line.csv. © OpenStreetMap contributors,
// ODbL 1.0. Скругления — параметры модели, не результаты геодезии.
#pragma once
#include <array>
#include <cmath>

namespace PosadkaNorthRoad
{
struct XY
{
    double X,Y;
    XY operator+(XY B) const { return {X+B.X,Y+B.Y}; }
    XY operator-(XY B) const { return {X-B.X,Y-B.Y}; }
    XY operator*(double K) const { return {X*K,Y*K}; }
    XY Left() const { return {Y,-X}; }
    double Size() const { return std::hypot(X,Y); }
    XY Unit() const { return *this*(1./Size()); }
};
inline constexpr XY Previous{-1564.9,-1259.1},Next{-1569.8,-1184.6};
inline constexpr std::array<XY,4> Nodes{{
    {-1577.3,-1250.8}, {-1584.692113562,-1245.938759042},
    {-1596.2693989,-1221.935526406}, {-1577.3,-1195.1}
}};

inline constexpr std::array<XY,5> Line229{{
    Nodes[3],Next,{-1542.2,-1156.3},
    {-1486.4,-1126.4},{-1428.3,-1107.0}
}};

struct Sample
{
    double X,Y,DX,DY;
};
inline Sample Frame(XY P,XY D) { return {P.X,P.Y,D.X,D.Y}; }

struct Arc
{
    XY In,Out,Enter,Leave;
    double Radius,Span,Start,End;

    Arc(XY A,XY B,XY C,double R) : In((B-A).Unit()),Out((C-B).Unit()),Radius(R),
        Start(0.),End(0.)
    {
        const double Angle=std::atan2(In.X*Out.Y-In.Y*Out.X,In.X*Out.X+In.Y*Out.Y);
        const double Tangent=R*std::tan(.5*std::abs(Angle));
        Enter=B-In*Tangent;
        Leave=B+Out*Tangent;
        Span=R*std::abs(Angle);
        Radius=std::copysign(R,Angle);
    }
    Sample At(double S) const
    {
        const double U=(S-Start)/Radius;
        const XY D=In*std::cos(U)-In.Left()*std::sin(U);
        return Frame(Enter+(D.Left()-In.Left())*Radius,D);
    }
};

// На концах линии округлены в исходном экспорте. Короткая кубическая
// вставка сохраняет оба узла и точные касательные к старым полосам.
struct Join
{
    XY A,B,T,U;
    double Chord,Length;
    Join(XY From,XY To,XY Initial,XY Final) :
        A(From),B(To),T(Initial),U(Final),Chord((B-A).Size()),Length(Distance(1.)) {}
    XY Slope(double P) const
    {
        return (B-A)*(6.*P*(1.-P)) + T*(Chord*(1.-P)*(1.-3.*P)) + U*(Chord*P*(3.*P-2.));
    }
    double Distance(double P) const
    {
        return P/12.*(Chord+4.*Slope(.25*P).Size()+2.*Slope(.5*P).Size()+
                      4.*Slope(.75*P).Size()+Slope(P).Size());
    }
    Sample At(double S) const
    {
        if (S<=0.) return Frame(A+T*S,T);
        if (S>=Length) return Frame(B+U*(S-Length),U);
        double P=S/Length;
        P+=(S-Distance(P))/Slope(P).Size();
        const XY Position=A+(B-A)*(P*P*(3.-2.*P))+
            (T*(1.-P)-U*P)*(Chord*P*(1.-P));
        return Frame(Position,Slope(P).Unit());
    }
};

struct Alignment
{
    std::array<Arc,2> Bends{{{Nodes[0],Nodes[1],Nodes[2],8.},
                             {Nodes[1],Nodes[2],Nodes[3],10.}}};
    Join First{Nodes[0],Bends[0].Enter,(Nodes[0]-Previous).Unit(),Bends[0].In};
    Join Last{Bends[1].Leave,Nodes[3],Bends[1].Out,(Next-Nodes[3]).Unit()};
    double Length;
    Alignment()
    {
        auto& A=Bends[0];
        auto& B=Bends[1];
        A.Start=First.Length;
        A.End=A.Start+A.Span;
        B.Start=A.End+(B.Enter-A.Leave).Size();
        B.End=B.Start+B.Span;
        Length=B.End+Last.Length;
    }
    // Вне вставки продолжаем касательные соседних сегментов.
    Sample At(double S) const
    {
        const auto& A=Bends[0];
        const auto& B=Bends[1];
        if (S<=A.Start) return First.At(S);
        if (S<A.End) return A.At(S);
        if (S<=B.Start) return Frame(A.Leave+A.Out*(S-A.End),A.Out);
        if (S<B.End) return B.At(S);
        return Last.At(S-B.End);
    }
};
inline const Alignment Road{};
}
