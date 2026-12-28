// Молодёжная, продолжение пары полос traffic.bin в памяти.
// Ось 205–206 по OSM, дорога 229 (206–207) из world.json. © OpenStreetMap
// contributors, ODbL 1.0. Радиусы, ширина и скорость — параметры симуляции.
#pragma once
#include "PosadkaNorthRoad.h"
#include "PosadkaTraffic.h"

namespace PosadkaNorthLanes
{
using PosadkaNorthRoad::XY;
using PosadkaNorthRoad::Arc;
using PosadkaNorthRoad::Join;
using PosadkaNorthRoad::Sample;
using PosadkaNorthRoad::Road;
using PosadkaTraffic::Flow;
using PosadkaTraffic::Route;
using PosadkaTraffic::Point;

using PosadkaNorthRoad::Line229;
inline constexpr double HumpStation=88.497;
inline constexpr double PitSpeed=7.2;
inline XY Position(const Point& P) { return {P.X,P.Y}; }

struct Extension
{
    double Offset;
    std::vector<Point> Path;
    explicit Extension(double Right): Offset(Right) {}
    static constexpr double Cruise=30./3.6;

    XY Lane(Sample P) const { return {P.X-P.DY*Offset,P.Y+P.DX*Offset}; }
    void Add(XY P,double Limit)
    {
        double S=0.;
        if(!Path.empty()) S=Path.back().S+(P-Position(Path.back())).Size();
        Path.push_back({P.X,P.Y,Limit,S});
    }

    // Окно ограничения начинается за длину носа автомобиля до дуги.
    // С обеих сторон оставляем запас и пологий профиль скорости.
    static double Cap(double Speed,double Gap)
    {
        return std::sqrt(Speed*Speed+3.*std::max(0.,Gap-3.));
    }
    double BendLimit(const Arc& A,double S) const
    {
        return Cap(std::sqrt(2.7*std::abs(A.Radius-Offset)),std::max(A.Start-S,S-A.End));
    }

    void Build(const Point& Anchor,const Point& Neighbour)
    {
        // Со стороны дороги 151 первые 1,5 м продолжают старый отрезок
        // точно по касательной. Route::Bearing измеряет курс на ±1,32 м.
        const auto A=Position(Anchor);
        const auto Heading=(A-Position(Neighbour)).Unit();
        const auto P=Road.At(0.);
        const Join Approach(A+Heading*1.5,Lane(P),Heading,{P.DX,P.DY});
        Add(A,Anchor.Limit);
        for(int I=0;I<32;++I)
        {
            const double T=I/32.;
            const auto Q=Approach.At(T*Approach.Length);
            Add({Q.X,Q.Y},std::min(std::lerp(Anchor.Limit,Cruise,T),BendLimit(Road.Bends[0],(T-1.)*Approach.Length)));
        }
        const int Steps=int(std::ceil(Road.Length/.4));
        for(int I=0;I<=Steps;++I)
        {
            const double S=Road.Length*I/Steps;
            Add(Lane(Road.At(S)),std::min({Cruise,BendLimit(Road.Bends[0],S),BendLimit(Road.Bends[1],S)}));
        }

        // Неровность привязана к исходному пикетажу, до скругления.
        const auto& V=Line229;
        std::array<Arc,3> Bends{{
            {V[0],V[1],V[2],28.},{V[1],V[2],V[3],18.},{V[2],V[3],V[4],30.}
        }};
        double Length=0.;
        auto Last=V[0];
        for(auto& B:Bends)
        {
            B.Start=Length+(B.Enter-Last).Size();
            B.End=B.Start+B.Span;
            Last=B.Leave;
            Length=B.End;
        }
        Length+=(V[4]-Last).Size();
        const double Hump=Bends[1].End+HumpStation-(V[1]-V[0]).Size()-(V[2]-V[1]).Size()-
                          (Bends[1].Leave-V[2]).Size();
        const auto Center=[&](double S)
        {
            for(const auto& B:Bends)
            {
                if(S<B.Start) return PosadkaNorthRoad::Frame(B.Enter+B.In*(S-B.Start),B.In);
                if(S<=B.End) return B.At(S);
            }
            const auto U=Bends.back().Out;
            return PosadkaNorthRoad::Frame(V[4]+U*(S-Length),U);
        };
        const int Count=int(std::ceil(Length/.5));
        for(int I=1;I<=Count;++I)
        {
            const double S=Length*I/Count;
            double Speed=std::min(Cruise,Cap(4.5,std::abs(S-Hump)));
            for(const auto& B:Bends) Speed=std::min(Speed,BendLimit(B,S));
            const auto Travel=Center(S);
            auto LanePoint=Lane(Travel);
            if(Offset>0.)
            {
                // Кромка выбоины MI63 в правой колее у последнего изгиба.
                // Отклоняемся внутри полосы, сбрасываем скорость заранее.
                const double Gap=std::abs(Length-60.4-S);
                const double T=std::clamp((16.-Gap)/11.,0.,1.);
                LanePoint=LanePoint+XY{Travel.DY,-Travel.DX}*(.24*T*T*(3.-2.*T));
                Speed=std::min(Speed,Cap(PitSpeed,Gap-2.));
            }
            Add(LanePoint,Speed);
        }
    }
};

// Только после Flow::Load, до Reset и создания автомобилей либо экипажей.
// Второй вызов и расхождение с опорными точками оставляют исходный Flow целым.
inline bool Extend(Flow& F)
{
    if(F.Roads.size()!=10 || std::any_of(F.Slots.begin(),F.Slots.end(),
        [](const auto& A){return A.Active();})) return false;
    auto& Back=F.Roads[6];
    auto& Out=F.Roads[7];
    if(Back.Loop || Out.Loop || Back.Path.size()!=2430 || Out.Path.size()!=2429 ||
       (Position(Back.Path[0])-XY{-1541.261963,-1272.462769}).Size()>.001 ||
       (Position(Back.Path[1])-XY{-1538.642578,-1274.158081}).Size()>.001 ||
       (Position(Out.Path[2428])-XY{-1543.069702,-1275.164063}).Size()>.001 ||
       (Position(Out.Path[2427])-XY{-1540.450562,-1276.859253}).Size()>.001) return false;

    Extension Inbound(-1.30),Outbound(1.30);
    Inbound.Build(Back.Path[0],Back.Path[1]);
    Outbound.Build(Out.Path.back(),Out.Path[Out.Path.size()-2]);
    const double Shift=Inbound.Path.back().S;
    for(auto& P:Inbound.Path) P.S=Shift-P.S;
    std::reverse(Inbound.Path.begin(),Inbound.Path.end());
    for(auto& P:Outbound.Path) P.S+=Out.Length;

    // Старая часть 6 теперь начинается дальше от нуля. Сдвигаем
    // только расстояния, мировые XY и идентификаторы не пересчитываем.
    for(auto& P:Back.Path) P.S+=Shift;
    for(auto& J:Back.Lights) J.Gap+=Shift;
    for(auto& Site:F.Sites) if(Site.Path==6) Site.S+=Shift;
    // Не оставляем в двух длинных векторах запас до удвоенной длины.
    Inbound.Path.pop_back();
    Inbound.Path.reserve(Inbound.Path.size()+Back.Path.size());
    Inbound.Path.insert(Inbound.Path.end(),Back.Path.begin(),Back.Path.end());
    Back.Path.swap(Inbound.Path);
    Out.Path.reserve(Out.Path.size()+Outbound.Path.size()-1);
    Out.Path.insert(Out.Path.end(),Outbound.Path.begin()+1,Outbound.Path.end());
    Back.Length=Back.Path.back().S;
    Out.Length=Out.Path.back().S;
    // От 207 до начала 229 с двухметровым запасом у стыка.
    Back.Narrow={0.,179.,PitSpeed};
    Out.Narrow={Out.Length-179.,Out.Length,PitSpeed};
    // Только прямые участки 229. Две стороны улицы, вдали от узких
    // дуг, конца полосы, старых точек и искусственной неровности.
    for(const int Id:{6,7})
        for(const double D:{70.,112.,146.})
        {
            const double S=Id==6 ? D : Out.Length-D;
            const auto P=F.Roads[Id].At(S);
            F.Sites.push_back({Id,S,P.X,P.Y});
        }
    // Въезд с конца улицы. Штатные радиусы Populate сохраняются.
    const auto Entry=Back.At(17.);
    F.Sites.push_back({6,17.,Entry.X,Entry.Y});
    return true;
}
}
