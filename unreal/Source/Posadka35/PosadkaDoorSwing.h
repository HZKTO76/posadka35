// Угол и охватывающие объёмы штатных створок ВАЗ-2114 в см кузова UE.
// Вращение на петлях при посадке не создаёт импульса в модели аварии.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaDoorway
{
struct Point
{
    double X,Y,Z;
};
struct Bounds
{
    Point Min,Max;
};

struct Hinge
{
    int Leaf;
    Point Pin;
    bool Wide=false;
    int Side() const {return Leaf%2 ? 1:-1;}
    bool Rear() const {return Leaf>=10;}
    // A partial swing while the character still stands next to the sill.
    double Degrees(double Fraction) const {return -Side()*(Rear() ? 21.:Wide ? 65.:15.)*Fraction;}
    static constexpr double Radians=3.14159265358979323846/180.;
    template<class Aperture> static Hinge From(int Id,const Aperture& Cut)
    {
        // Same axis as PosadkaPanels::Panel::HitClosure, in UE coordinates.
        return {Id,{100.*((Id<10 ? Cut.Front:Cut.Middle)-.023),
                    100.*(Id%2 ? 1.:-1.)*(Cut.Side-.042),100.*(Cut.Belt-.34)}};
    }
    Point Turn(Point P,double Fraction) const
    {
        const double A=Degrees(Fraction)*Radians,C=std::cos(A),S=std::sin(A);
        const double X=P.X-Pin.X,Y=P.Y-Pin.Y;
        return {Pin.X+C*X-S*Y,Pin.Y+S*X+C*Y,P.Z};
    }
    Bounds Sweep(double Fraction,bool Mirror) const
    {
        // Closed panel and mirror measured separately in torp_10..13.
        // Do not include the mirror's projection over the full door length.
        const Bounds Local=Mirror ? Bounds{{68.,81.,94.},{80.,99.,106.}} :
            Rear() ? Bounds{{-104.,53.,20.},{-12.,83.,136.}} :
                     Bounds{{-15.,53.,20.},{92.,83.,136.}};
        Bounds B=Local;
        if (Side()<0) { B.Min.Y=-Local.Max.Y; B.Max.Y=-Local.Min.Y; }
        const Bounds Start=B;
        double Radius=0.;
        for (double X:{Start.Min.X,Start.Max.X})
            for (double Y:{Start.Min.Y,Start.Max.Y})
            {
                const auto P=Turn({X,Y,0.},Fraction);
                B.Min.X=std::min(B.Min.X,P.X); B.Max.X=std::max(B.Max.X,P.X);
                B.Min.Y=std::min(B.Min.Y,P.Y); B.Max.Y=std::max(B.Max.Y,P.Y);
                Radius=std::max(Radius,std::hypot(X-Pin.X,Y-Pin.Y));
            }
        // Sagitta bounds the entire curved path between the two end poses.
        const double Pad=.5+Radius*(1.-std::cos(.5*Degrees(Fraction)*Radians));
        B.Min.X-=Pad; B.Min.Y-=Pad; B.Max.X+=Pad; B.Max.Y+=Pad;
        return B;
    }
    template<class Obstacle> double Free(double Wanted,const Obstacle& Blocked) const
    {
        const auto Clear=[&](double K)
        {
            return !Blocked(Sweep(K,false)) && (Rear() || !Blocked(Sweep(K,true)));
        };
        if (!(Wanted>0.)) return 0.;
        if (Clear(Wanted)) return Wanted;
        // Keep a fixed grid as the target moves. Bisecting [0,Wanted]
        // made a door against a static wall oscillate as the pull advanced.
        double Lo=0.,Hi=1.;
        for (int I=0;I<8;++I)
        {
            const double K=.5*(Lo+Hi);
            if (K<=Wanted && Clear(K)) Lo=K;
            else Hi=K;
        }
        return Lo;
    }
};
}
