// Метры от центра полосы, X вдоль движения, Y вправо.
// Видимые иглы и проверка контакта получают положения из одной функции.
#pragma once
#include "PosadkaPursuit.h"

namespace PosadkaRoadblock
{
using PosadkaTraffic::Flow;
using PosadkaTraffic::Occupant;
using PosadkaTraffic::Pose;
using PosadkaTraffic::Sq;

struct Vec { double X,Y,Z; };
constexpr double StripX=-4.45,StartY=1.10,EndY=-1.67,ThrowTime=.62;
constexpr int Pins=20,Blocks=2;
constexpr Vec Half{.285,.635,.41};
constexpr Vec Centre(int I) { return {0.,.87+1.30*I,Half.Z}; }
constexpr Vec Tip(int I,double T)
{
    return {StripX,StartY-(StartY-EndY)*double(I)/(Pins-1)*(.15+.85*T),.045+.078*T};
}

struct Wheel
{
    double X=0.,Y=0.;
    bool Ground=false;
    double Clearance=-1.; // от протектора до асфальта в метрах, -1 если замера нет
};

struct Block
{
    int Path=-1;
    Pose Origin;
    double Along=0.,Age=0.,Wait=0.,Throw=0.,Reach=0.,PreviousReach=0.,Distance=-1.;
    std::array<Wheel,4> Wheels{};
    bool Active() const { return Path>=0; }
    void Reset(double Delay=0.) { *this=Block{}; Wait=Delay; }

    template<class Mount>
    void Advance(double Dt,const Flow& Roads,const PosadkaPursuit::Chase& Chase,
                 const Occupant& Player,Mount Install)
    {
        if (Chase.Stars<3 || Player.Foot) { Reset(); return; }
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        Dt=std::min(Dt,.25);
        const double Speed=std::hypot(Player.Vx,Player.Vy);
        if (!Active())
        {
            Wait=std::max(0.,Wait-Dt);
            const auto& Track=Chase.Ahead;
            if (Wait>0. || Chase.Lost>4. || Track.Path<0 || Track.Path>=int(Roads.Roads.size()) ||
                Track.Gap>4.5 || Track.Alignment<.4) return;
            const auto& R=Roads.Roads[Track.Path];
            const double Lead=std::clamp(96.+Speed*2.9,105.,177.);
            // Не ставим за крутым изгибом, на перекрёстке или рядом с транспортом.
            for (int J=0;J<12;++J)
            {
                const double D=Lead+8.*((J+1)/2)*(J%2 ? 1. : -1.);
                if (D<std::max(78.,Speed*2.5) || D>210. || D>R.Length*.6 ||
                    (!R.Loop && Track.S+D+12.>R.Length)) continue;
                const double S=R.Wrap(Track.S+D);
                const auto Here=R.Sample(S,6);
                const double DX=Here.X-Player.X,DY=Here.Y-Player.Y;
                if (DX*std::cos(Player.Heading)+DY*std::sin(Player.Heading)<.72*D ||
                    std::cos(R.Bearing(S-16.)-Here.Heading)<.966 ||
                    std::cos(R.Bearing(S+12.)-Here.Heading)<.966) continue;
                const auto Junction=R.Near(R.Wrap(S-17.));
                if (Junction.Id && Junction.Gap<41.) continue;
                const auto Clear=[&](const auto& A)
                {
                    return !A.Active() || Sq(A.Car.X-Here.X,A.Car.Y-Here.Y)>16.*16.;
                };
                if (!std::all_of(Roads.Slots.begin(),Roads.Slots.end(),Clear) ||
                    !std::all_of(Chase.Units.begin(),Chase.Units.end(),Clear) || !Install(Here)) continue;
                Origin=Here;
                Along=S;
                Path=Track.Path;
                break;
            }
            if (!Active()) { Wait=1.; return; }
        }
        const double X=Origin.X-Player.X,Y=Origin.Y-Player.Y;
        const double Left=X*std::cos(Origin.Heading)+Y*std::sin(Origin.Heading);
        const double Range=std::hypot(X,Y);
        Age+=Dt;
        if (Left< -31. || Range>255. || (Age>46. && Range>24.))
        {
            Reset(Chase.Stars==5 ? 13. : 21.);
            return;
        }
        Distance=Left<0. ? -1. : Range;
        PreviousReach=Reach;
        if (Throw>0. || (Left>0. && Range<std::max(39.,18.+Speed*2.1)))
        {
            Throw=std::min(1.,Throw+Dt/ThrowTime);
            Reach=Throw*(2.-Throw);
        }
    }

    // Минимальное расстояние между движущимися за один кадр пятном контакта
    // и кончиком иглы. При отрыве и приземлении отсекаем часть пути над иглами.
    bool Crossed(int I,Wheel Now)
    {
        if (I<0 || I>=4) return false;
        const Wheel Last=Wheels[I];
        Wheels[I]=Now;
        if (!Active() || (!Now.Ground && !Last.Ground) || Reach<.22) return false;
        double Begin=PreviousReach>=.22 ? 0. : (.22-PreviousReach)/(Reach-PreviousReach);
        double End=1.;
        if (!Last.Ground || !Now.Ground)
        {
            if (!Last.Ground && Last.Clearance<0.) Begin=1.;
            else if (!Now.Ground && Now.Clearance<0.) return false;
            else
            {
                const double StartGap=(Last.Ground ? 0. : Last.Clearance)-Tip(0,PreviousReach).Z;
                const double EndGap=(Now.Ground ? 0. : Now.Clearance)-Tip(0,Reach).Z;
                if (StartGap>0.) Begin=std::max(Begin,StartGap/(StartGap-EndGap));
                if (EndGap>0.) End=StartGap/(StartGap-EndGap);
                if (End<Begin) return false;
            }
        }
        for (int J=0;J<Pins;++J)
        {
            const auto A=Tip(J,PreviousReach),B=Tip(J,Reach);
            const double X=Last.X-A.X,Y=Last.Y-A.Y;
            const double U=Now.X-B.X-X,V=Now.Y-B.Y-Y;
            const double T=std::clamp(-(X*U+Y*V)/std::max(1.e-12,Sq(U,V)),Begin,End);
            if (Sq(X+T*U,Y+T*V)<=.094*.094) return true;
        }
        return false;
    }

    bool Barrier(const Pose& From,const Pose& To) const
    {
        if (!Active() || Sq(To.X-Origin.X,To.Y-Origin.Y)>8.*8.) return false;
        const double C=std::cos(Origin.Heading),S=std::sin(Origin.Heading);
        for (int I=0;I<Blocks;++I)
        {
            const auto P=Centre(I);
            const Occupant Wall{Origin.X-S*P.Y,Origin.Y+C*P.Y,Origin.Heading,0.,0.,false,Half.X,Half.Y};
            const double Depth=PosadkaTraffic::Overlap(To,Wall);
            if (Depth>0. && Depth>PosadkaTraffic::Overlap(From,Wall)) return true;
        }
        return false;
    }

    void SlowTraffic(Flow& Roads) const
    {
        if (!Active()) return;
        const auto& R=Roads.Roads[Path];
        for (auto& A:Roads.Slots)
        {
            if (A.Path!=Path || A.Car.Wreck) continue;
            const double Gap=R.Loop ? R.Wrap(Along-A.S) : Along-A.S;
            if (Gap<0. || Gap>65.) continue;
            const double Cap=std::sqrt(2.*4.5*std::max(0.,Gap-9.));
            if (Cap<A.Car.Speed)
            {
                A.Car.Speed=Cap;
                A.Car.Brake=true;
            }
        }
    }
};

// Генераторы отдают треугольники с наружной нормалью (B-A) x (C-A).
// RGB линейный, как в палитре экспортёра.
template<class Emit>
struct Surface
{
    Emit& Face;
    void Quad(Vec A,Vec B,Vec C,Vec D,unsigned RGB) const
    {
        Face(A,B,C,RGB);
        Face(A,C,D,RGB);
    }
    void Box(Vec P,Vec H,unsigned RGB) const
    {
        const double L=P.X-H.X,R=P.X+H.X,A=P.Y-H.Y,B=P.Y+H.Y,U=P.Z+H.Z,D=P.Z-H.Z;
        Quad({L,A,D},{L,A,U},{L,B,U},{L,B,D},RGB);
        Quad({R,B,D},{R,B,U},{R,A,U},{R,A,D},RGB);
        Quad({R,A,D},{R,A,U},{L,A,U},{L,A,D},RGB);
        Quad({L,B,D},{L,B,U},{R,B,U},{R,B,D},RGB);
        Quad({L,A,U},{R,A,U},{R,B,U},{L,B,U},RGB);
        Quad({L,A,D},{L,B,D},{R,B,D},{R,A,D},RGB);
    }
    void Lamp(double Y) const
    {
        // Кольцевые рёбра рассеивателя и отбортовка металлического цоколя.
        struct Ring { double R,Z; unsigned RGB; };
        constexpr Ring Profile[]={{.069,.838,0},{.069,.857,0x1e1f1e},{.057,.862,0x51504c},
            {.056,.871,0xb93800},{.059,.875,0xff8a04},{.054,.882,0xd55c00},
            {.056,.886,0xff8a04},{.052,.894,0xd55c00},{.051,.906,0xf27600},
            {.044,.913,0xf88a1b}};
        constexpr int Last=int(sizeof(Profile)/sizeof(Ring))-1;
        for (int K=0;K<16;++K)
        {
            const auto At=[&](int I,int J)
            {
                const double H=J*.392699081698724;
                const auto& P=Profile[I];
                return Vec{P.R*std::cos(H),Y+P.R*std::sin(H),P.Z};
            };
            for (int I=1;I<=Last;++I)
                Quad(At(I-1,K),At(I-1,K+1),At(I,K+1),At(I,K),Profile[I].RGB);
            Face(At(Last,K),At(Last,K+1),{0,Y,.915},0xff8a04);
        }
    }
};

template<class Emit>
void Barriers(Emit EmitFace)
{
    const Surface<Emit> G{EmitFace};
    constexpr unsigned Red=0xb80904,White=0xcac7b8,Black=0x080907;
    for (int I=0;I<Blocks;++I)
    {
        const double Y=Centre(I).Y;
        const unsigned Base=I ? White : Red;
        G.Box({0,Y,.095},{Half.X,Half.Y,.085},Base);
        G.Box({0,Y,.48},{.114,Half.Y,.10},Base);
        G.Box({0,Y,.698},{.145,Half.Y,.122},White);
        for (int Sign:{-1,1})
        {
            const double A=Y-Sign*Half.Y,B=Y+Sign*Half.Y;
            const double X=Sign*Half.X,U=Sign*.114,V=Sign*.147;
            G.Quad({X,A,.18},{X,B,.18},{U,B,.38},{U,A,.38},Base);
            G.Quad({X,B,.18},{-X,B,.18},{-U,B,.38},{U,B,.38},Base);
            const double Offset=Sign*.465;
            G.Box({0,Y+Offset,.038},{.29,.083,.038},Black);
            G.Box({0,Y+Offset,.84},{.075,.071,.02},Black);
            G.Lamp(Y+Offset);
            G.Box({0,Y+Offset,.477},{.123,.038,.108},Base);
            for (double Shift:{-.60,.60})
            {
                G.Box({V,Y+Shift,.694},{.007,.021,.021},0x4e4a43);
                G.Box({V+Sign*.007,Y+Shift,.694},{.004,.014,.014},0x8a949c);
            }
            for (int J=-2;J<=2;++J)
            {
                const double L=Y+Sign*(J*.223-.124),R=L+Sign*.104;
                G.Quad({V,L,.588},{V,R,.588},{V,R+Sign*.131,.808},{V,L+Sign*.131,.808},Red);
            }
        }
    }
}

template<class Emit>
void Strip(double T,Emit EmitFace)
{
    const Surface<Emit> G{EmitFace};
    constexpr unsigned Black=0x0a0b0d,Steel=0x8a949c,Yellow=0xe27203;
    const auto Last=Tip(Pins-1,T);
    G.Box({StripX,StartY+.083,.061},{.14,.065,.056},Yellow);
    G.Box({StripX,Last.Y-.058,.038},{.112,.041,.033},Yellow);
    for (int I=0;I<Pins;++I)
    {
        const Vec P=Tip(I,T);
        const double Width=.115-.046*T;
        if (I)
        {
            const double Y=Tip(I-1,T).Y;
            for (int Side:{-1,1})
            {
                const double Z=.02+Side*.008;
                const double X=Side*Width;
                G.Quad({P.X-X-.014,P.Y,Z},{P.X-X+.014,P.Y,Z},
                       {P.X+X+.014,Y,Z},{P.X+X-.014,Y,Z},Black);
            }
        }
        G.Box({P.X,P.Y,.02},{Width+.007,.010,.018},Black);
        G.Box({P.X,P.Y,.039},{.019,.009,.006},I%2 ? Steel : Yellow);
        for (int K=0;K<8;++K)
        {
            const auto Ring=[&](int J) {
                const double H=J*.7853981633974483;
                return Vec{P.X+.009*std::cos(H),P.Y+.009*std::sin(H),.041};
            };
            EmitFace(Ring(K),Ring(K+1),P,Steel);
        }
    }
}
}
