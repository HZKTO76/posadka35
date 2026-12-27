// Мировые сантиметры. Оба объёма движутся с ветром, камера только выбирает
// ближайшую копию каждой капли. При развороте дождь не вращается с экраном.
#pragma once

#include "PosadkaWeather.h"
#include <cstdint>
#include <vector>

namespace PosadkaRain
{
struct Point
{
    double X=0.,Y=0.,Z=0.;
    Point operator+(Point B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    Point operator-(Point B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    Point operator*(double S) const {return {X*S,Y*S,Z*S};}
    double Dot(Point B) const {return X*B.X+Y*B.Y+Z*B.Z;}
    double Squared() const {return Dot(*this);}
    Point Cross(Point B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    Point Unit() const {return *this*(1./std::sqrt(std::max(Squared(),1e-12)));}
};

struct Drop
{
    Point Origin,Velocity;
    double Span,Tone,Threshold;
};

struct Beam
{
    Point Position,Direction;
    double Strength;
};

struct View
{
    Point Eye,Front,Motion;
    double Amount=1.,SunLux=0.,Sky=1.;
    std::array<Beam,8> Beams{};
    int Lights=0;
    // Фары дают тёплый конус, уличные фонари — мягкое пятно под плафоном.
    double Warm(Point P) const
    {
        double Power=0.;
        for(int I=0;I<Lights;++I)
        {
            const auto& L=Beams[I];
            const Point D=P-L.Position;
            const double Axis=D.Dot(L.Direction);
            if (Axis<0.) continue;
            const bool Lamp=L.Direction.Z<-.95;
            const double Cone=Lamp?Axis*.87+64.:Axis*.43+24.;
            const double Radial=std::max(0.,D.Squared()-Axis*Axis);
            if (Radial>Cone*Cone) continue;
            const double Fade=1.-Radial/(Cone*Cone);
            Power+=Fade*Fade*L.Strength/(1.+D.Squared()*(Lamp?3e-6:7e-6));
        }
        return Power;
    }
    // Сначала учитываем положение и направление каждого источника,
    // только потом вычисляем цвет всех частиц, включая след игрока.
    void Nearest(Beam Source)
    {
        auto Distance=[this](const Beam& B){
            const Point Delta=B.Position-Eye;
            const double Depth=Delta.Dot(Front);
            const double Behind=Depth < -300. ? 1.7 : 1.;
            return Delta.Squared()*Behind;
        };
        const double Range=Distance(Source);
        if (Range>3600.*3600. || Source.Strength<=0.) return;
        int I=Lights;
        if (I==int(Beams.size()) && Range>=Distance(Beams.back())) return;
        if (I==int(Beams.size())) --I;
        else ++Lights;
        while (I>0 && Range<Distance(Beams[I-1]))
        {
            Beams[I]=Beams[I-1];
            --I;
        }
        Beams[I]=Source;
    }
    Point Light(Point P) const
    {
        const double Blue=.085+.72*Sky+SunLux*.095,Amber=Warm(P);
        return {.66*Blue+Amber,.83*Blue+.76*Amber,Blue+.44*Amber};
    }
};

// UV0 от 0 до 1, UV1.x задаёт выбор маски в M_Rain.
enum class Kind { Line, Haze, Splash };
struct Quad { Point Center,Across,Along,Energy; double Alpha; Kind Mask; };
inline Quad Sprite(const View& Camera,Point P,Point Velocity,double Radius,double Opacity,Kind Mask)
{
    const Point Ray=P-Camera.Eye;
    const double Distance=std::sqrt(Ray.Squared());
    const Point Relative=Velocity-Camera.Motion;
    Point Across=Relative.Cross(Ray);
    if (Mask==Kind::Haze || Across.Squared()<1e-7) Across=Point{0,0,1}.Cross(Ray);
    if (Across.Squared()<1e-7) Across=Point{0,1,0};
    Across=Across.Unit();
    const Point Tangent=Ray.Cross(Across).Unit();
    // Примерно 1/110 с. При движении навстречу не рисуем длинные
    // полосы в центре кадра, где относительная скорость направлена в объектив.
    const double Travel=Mask==Kind::Haze ? .55*Radius :
        Mask==Kind::Splash ? std::min(1.9,.00075*std::abs(Relative.Dot(Tangent))) :
        std::min(21.,.0045*std::abs(Relative.Dot(Tangent)));
    const double Width=std::max(Radius,Distance*.00068);
    const double Energy=Mask==Kind::Haze?1.:std::min(1.,Radius/Width)*std::sqrt((Radius+3.5)/(Radius+std::max(3.5,Travel)));
    return {P,Across*Width,Tangent*(Width+Travel),Camera.Light(P),
            std::clamp(Opacity*Energy,0.,1.),Mask};
}

struct Field
{
    std::vector<Drop> Seeds;
    static constexpr int Count=11264;
    double Seconds=0.;
    Point Last,Motion;
    bool HasEye=false;
    void Init()
    {
        if (!Seeds.empty()) return;
        Seeds.reserve(Count);
        uint32_t State=35072023;
        auto Rand=[&State](){State=State*1664525u+1013904223u;return double(State>>8)/16777216.;};
        for(int I=0;I<Count;++I)
        {
            const double Span=I<5504?1200.:3520.;
            const Point P{Rand()*Span,Rand()*Span,Rand()*Span};
            const double Size=Rand();
            const Point V{88.+Rand()*40.,-166.+Rand()*42.,-532.-302.*Size};
            Seeds.push_back({P,V,Span,.55+.45*Size,Rand()});
        }
    }
    void Advance(double Dt,Point Eye)
    {
        const Point Change=Eye-Last;
        if (Dt>0. && HasEye && Dt<=.20 && Change.Squared()<Dt*Dt*81000000.)
            Motion=Motion+(Change*(1./Dt)-Motion)*(1.-std::exp(-24.*Dt));
        else if (Dt!=0. || Change.Squared()>0.) Motion={};
        Last=Eye;
        HasEye=true;
        if (Dt>0. && std::isfinite(Dt)) Seconds+=Dt;
    }
    static double Wrap(double P,double Size) {return P-Size*std::floor(P/Size+.5);}
    Point Drift() const {return {64.*std::sin(Seconds*.87),37.*std::sin(Seconds*1.17),0.};}
    Point Offset(const Drop& D,Point Anchor) const
    {
        const Point P=D.Origin+D.Velocity*Seconds-Anchor;
        return {Wrap(P.X,D.Span),Wrap(P.Y,D.Span),Wrap(P.Z,D.Span)};
    }
    template<class Surface,class Emit>
    void Draw(const View& Camera,Surface Roof,Emit Output) const
    {
        using PosadkaWeather::Smooth;
        if (!(Camera.Amount>0.)) return;
        const Point Gust{55.68*std::cos(Seconds*.87),43.29*std::cos(Seconds*1.17),0};
        const Point Anchor=Camera.Eye-Drift();
        for (const Drop& D:Seeds)
        {
            if (D.Threshold>=Camera.Amount) continue;
            const Point Delta=Offset(D,Anchor);
            const double Front=Delta.Dot(Camera.Front),R2=Delta.Squared();
            if (Front<19. || Front*Front<.060*R2 || R2>=.25*D.Span*D.Span) continue;
            const Point P=Camera.Eye+Delta;
            const double Distance=std::sqrt(R2);
            const double Fade=Smooth(19.,98.,Front)*(1.-Smooth(.34,.5,Distance/D.Span))
                *Smooth(0.,.115,Camera.Amount-D.Threshold);
            if (Fade<.01) continue;
            const double Clearance=P.Z-Roof(P);
            if (Clearance<=0.) continue;
            const double Width=(D.Span>2000?.85:.50)*D.Tone;
            const double A=Fade*Smooth(0.,13.,Clearance)*(.29+.36*D.Tone);
            Output(Sprite(Camera,P,D.Velocity+Gust,Width,A,Kind::Line));
        }
    }
};
}
