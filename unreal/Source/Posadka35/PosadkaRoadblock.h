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
// Центр свободного проезда слева от последней иглы. Используется также
// при проверке рельефа и при выборе траектории самих экипажей.
constexpr double Bypass=-3.26;
inline double Detour(double Distance)
{
    const double U=std::clamp((55.-Distance)/38.,0.,1.);
    return Bypass*U*U*(3.-2.*U);
}

// Сначала время распознавания маячков, затем торможение до остановки.
// Оставляем ещё длину носа машины, вылет ленты и запас на один длинный кадр.
inline double Warning(double Speed,double Wet)
{
    const double Rain=std::clamp(Wet,0.,1.);
    return (1.45+.22*Rain)*Speed+Speed*Speed/(2.*(6.5-2.25*Rain))+11.;
}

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

    // Свободный проход проверяем и при установке, и перед броском.
    // За время подхода там может оказаться встречный или аварийный автомобиль.
    static bool Passable(const Pose& Here,double Range,double Speed,const Flow& Roads,
                         const PosadkaPursuit::Chase& Chase,bool Placing)
    {
        const double C=std::cos(Here.Heading),S=std::sin(Here.Heading);
        const double Horizon=std::min(6.,Range/std::max(7.,Speed)+.8);
        const auto Clear=[&](const auto& A)
        {
            if (!A.Active()) return true;
            const auto B=PosadkaTraffic::Body(A.Car);
            const double U=(B.X-Here.X)*C+(B.Y-Here.Y)*S;
            const double V=(B.Y-Here.Y)*C-(B.X-Here.X)*S;
            if (Placing && Sq(U,V)<=16.*16.) return false;
            const double X=U+Horizon*(B.Vx*C+B.Vy*S);
            const double Y=V+Horizon*(B.Vy*C-B.Vx*S);
            return std::min(U,X)>16. || std::max(U,X)< -44. ||
                   std::min(V,Y)>-.9 || std::max(V,Y)<Bypass-2.35;
        };
        return std::all_of(Roads.Slots.begin(),Roads.Slots.end(),Clear) &&
               std::all_of(Chase.Units.begin(),Chase.Units.end(),Clear);
    }

    template<class Mount>
    void Advance(double Dt,const Flow& Roads,const PosadkaPursuit::Chase& Chase,
                 const Occupant& Player,Mount Install,double Wet=0.)
    {
        if (Chase.Stars<3 || Player.Foot) { Reset(); return; }
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        Dt=std::min(Dt,.25);
        const double Speed=std::hypot(Player.Vx,Player.Vy);
        if (!Active())
        {
            Wait=std::max(0.,Wait-Dt);
            const auto& Track=Chase.Ahead;
            if (Wait>0. || Chase.Lost>0. || Track.Path<0 || Track.Path>=int(Roads.Roads.size()) ||
                Track.Gap>2.8 || Track.Alignment<.88) return;
            const auto& R=Roads.Roads[Track.Path];
            const double Minimum=std::max(84.,Warning(Speed,Wet));
            if (Minimum>210. || (Speed>0. && Player.Vx*std::cos(Player.Heading)+Player.Vy*std::sin(Player.Heading)<.8*Speed)) return;
            const double Lead=std::clamp(96.+Speed*(2.65+.48*std::clamp(Wet,0.,1.)),std::max(105.,Minimum),210.);
            // Не ставим за крутым изгибом, на перекрёстке или рядом с транспортом.
            for (int J=0;J<12;++J)
            {
                const double D=Lead+8.*((J+1)/2)*(J%2 ? 1. : -1.);
                if (D<Minimum || D>210. || D>R.Length*.6 ||
                    (!R.Loop && Track.S+D+12.>R.Length)) continue;
                const double S=R.Wrap(Track.S+D);
                const auto Here=R.Sample(S,6);
                const double DX=Here.X-Player.X,DY=Here.Y-Player.Y;
                const double C=std::cos(Here.Heading),Sn=std::sin(Here.Heading);
                if (DX*std::cos(Player.Heading)+DY*std::sin(Player.Heading)<.90*D ||
                    DX*C+DY*Sn<Minimum-1.e-6) continue;
                // Прямая между началом и концом не должна срезать угол квартала.
                // Проверяем середину всей дуги, включая S-образные изгибы.
                bool ClearArc=true;
                for (double Ahead=0.;Ahead<=D+12.;Ahead+=5.)
                {
                    const auto P=R.At(Track.S+Ahead);
                    if (std::cos(R.Bearing(P.S)-Here.Heading)<.95 ||
                        std::abs((P.X-Player.X)*DY-(P.Y-Player.Y)*DX)>D*3.)
                    { ClearArc=false; break; }
                }
                if (!ClearArc) continue;
                const auto Junction=R.Near(R.Wrap(S-17.));
                if (Junction.Id && Junction.Gap<41.) continue;
                if (!Passable(Here,D,Speed,Roads,Chase,true) || !Install(Here)) continue;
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
        const double Side=Y*std::cos(Origin.Heading)-X*std::sin(Origin.Heading);
        const double Closing=Player.Vx*std::cos(Origin.Heading)+Player.Vy*std::sin(Origin.Heading);
        // Датчик в самом створе. Нельзя начинать бросок сбоку или под осями
        // после выезда из двора. Начатая раскладка всегда завершается.
        if (Throw>0. || (Left>9.+Speed*ThrowTime && std::abs(Side)<5. && Closing>=0. &&
                         Range<std::max(39.,18.+Speed*2.1) && Passable(Origin,Range,Speed,Roads,Chase,false)))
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
        if (!Active() || Reach<.22) return false;
        if (!Now.Ground && !Last.Ground && (Now.Clearance<0. || Last.Clearance<0.)) return false;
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
                if (StartGap>0. && EndGap>0.) return false;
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

    // Предупреждение для ДПС задаётся в координатах поста, не по ID маршрута.
    // Несколько полос могут вести к одному и тому же створу с разных сторон.
    void Guide(const Pose& Car,Pose& Aim,double& Goal,double Wet) const
    {
        if (!Active()) return;
        const double C=std::cos(Origin.Heading),S=std::sin(Origin.Heading);
        const double DX=Car.X-Origin.X,DY=Car.Y-Origin.Y;
        const double X=DX*C+DY*S,Y=DY*C-DX*S;
        const double Alignment=std::cos(Car.Heading-Origin.Heading);
        const double Sign=Alignment<0. ? -1. : 1.;
        const double D=-X*Sign;
        if (D< -11. || Y<Bypass-1.25 || Y>4.4 || std::abs(Alignment)<.65) return;
        const double Rain=std::clamp(Wet,0.,1.);
        const double Crawl=11.-2.5*Rain;
        const double Cap=std::sqrt(Sq(Crawl,0.)+2.*(5.8-1.8*Rain)*std::max(0.,D-42.));
        Goal=std::min(Goal,Cap);
        if (D>55.) return;
        const double Look=std::clamp(4.+Car.Speed*.67,8.,15.);
        const double Offset=std::clamp(Y,Bypass,Detour(D-Look));
        const double Ahead=X+Sign*Look;
        Aim.X=Origin.X+C*Ahead-S*Offset;
        Aim.Y=Origin.Y+S*Ahead+C*Offset;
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
