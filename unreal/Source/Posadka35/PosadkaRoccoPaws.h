// №87. Каждый след задан в координатах площадки. Восстановление сцены
// в произвольном такте не требует истории контактов или частоты обновлений.
#pragma once
#include "PosadkaRoccoDogPose.h"

namespace PosadkaRocco::Dog
{
struct GroundFrame {double X,Y,Turn,Distance;};
inline GroundFrame Ground(double D,bool Out)
{
    const double U=Out ? std::clamp(D/145.,0.,1.):0.;
    const double A=U*U*(3.-2.*U);
    const double Slope=57.*6.*U*(1.-U)/145.;
    return {234.-D,21.+57.*A,180.-std::atan(Slope)/Motion::Degree,D+16.*A};
}

namespace Motion
{
inline Transform Print(int Pad,double D,bool Out,double Length)
{
    const auto G=Ground(D,Out);
    const bool Rear=Pad>=ThighL;
    const double Side=Joint[Pad].Y>0. ? 1.:-1.;
    Point P=Joint[Pad];
    if (D<=0. || D>=Length) P.X+=Side*(Rear ? 2.4:-1.1);
    return {Attach({{G.X,G.Y,0.},G.Turn,0.},{},P),G.Turn+Side*(Rear ? 4.:2.),0.};
}

inline Transform Landing(int Pad,double D,bool Out,double& Swing)
{
    // У передних лап в начале и в конце по полушагу. Задние меняют
    // опору четвертью цикла позже. В каждом ряду одна лапа на земле.
    const double Length=Out ? 512.:121.5;
    const int N=Out ? 24:6;
    const double H=Length/N;
    const bool Rear=Pad>=ThighL;
    const int Phase=int(std::floor(D/H+(Rear ? 0.:.5)));
    const double Mid=(Phase+(Rear ? .5:0.))*H;
    const double A=std::max(0.,Mid-.5*H),B=std::min(Length,Mid+.5*H);
    const auto Anchor=[&](int K)
    {
        const double At=K<=0 ? 0.:K>=N-int(Rear) ? Length:(K+(Rear ? .5:0.))*H;
        return Print(Pad,At,Out,Length);
    };
    if (D<=0. || D>=Length || (Phase%2==0)!=((Joint[Pad].Y>0.)!=Rear))
        return Anchor(Phase);
    const auto From=Anchor(Phase-1),To=Anchor(Phase+1);
    const double U=std::clamp((D-A)/(B-A),0.,1.),W=U*U*(3.-2.*U);
    Swing=16.*U*U*(1.-U)*(1.-U);
    return {{std::lerp(From.At.X,To.At.X,W),std::lerp(From.At.Y,To.At.Y,W),
             5.+(Rear ? 6.3:5.5)*Swing},
             std::lerp(From.Yaw,To.Yaw,W),-9.*Swing*(1.-U)};
}

// Поворот сгибаемой кости относительно исходной вертикальной плоскости.
inline Transform Link(Point P,Point Q,Point A,Point B)
{
    const double X=Q.X-P.X,Y=Q.Y-P.Y,Z=Q.Z-P.Z;
    const double R=std::copysign(std::hypot(X,Y),X);
    const double Yaw=R==0. ? 0.:std::atan2(Y/R,X/R);
    return {P,Yaw/Degree,(std::atan2(Z,R)-std::atan2(B.Z-A.Z,B.X-A.X))/Degree};
}

inline Transform Bend(bool Upper,bool Rear,Point Base,Point End,int Root)
{
    const Point A=Joint[Root],B=Joint[Root+1],C=Joint[Root+2];
    const double X=End.X-Base.X,Y=End.Y-Base.Y,Z=End.Z-Base.Z;
    const double R=std::hypot(X,Z),D=std::hypot(R,Y);
    const double L=std::hypot(B.X-A.X,B.Z-A.Z),M=std::hypot(C.X-B.X,C.Z-B.Z);
    const double Along=(L*L+D*D-M*M)/(2.*D*D);
    const double H=(Rear ? 1.:-1.)*std::sqrt(std::max(0.,L*L-D*D*Along*Along));
    // На повороте колено лежит на окружности пересечения двух сфер.
    // Почти вертикальная кость берёт меньшую часть бокового смещения.
    double S=0.,K=1.;
    for (int J=0;J<3;++J)
    {
        const double U=X*Along-H*(K*Z+S*X*Y/D)/R,V=X-U;
        const double Share=U*U/(U*U+V*V+1.e-10);
        S=std::abs(H)<1.e-6 ? 0.:std::clamp((Share-Along)*Y*D/(R*H),-.9,.9);
        K=std::sqrt(1.-S*S);
    }
    const Point Knee{Base.X+X*Along-H*(K*Z+S*X*Y/D)/R,
                     Base.Y+Y*Along+H*S*R/D,Base.Z+Z*Along+H*(K*X-S*Z*Y/D)/R};
    return Upper ? Link(Base,Knee,A,B):Link(Knee,End,B,C);
}
}

inline Transform Planted(int I,double Clock,double Time,bool Out,double Fear,
                          double X,double Y,double Turn,double Distance,double Walk)
{
    using namespace Motion;
    const bool Rear=I>=ThighL;
    const int Root=Rear ? (I>=ThighR ? ThighR:ThighL):(I>=ArmR ? ArmR:ArmL);
    const int Pad=Root+(Rear ? 3:2);
    const Transform Frame{{X,Y,0.},Turn,0.};
    const auto World=[&](Transform T)->Transform
    {
        return {Attach(Frame,{},T.At),Turn+T.Yaw,T.Pitch};
    };
    if (Time<=0. || Walk==0.) return World(Pose(I,Clock,Distance,Walk,Fear,0.));
    double Swing=0.;
    const auto Paw=Landing(Pad,234.-X,Out,Swing);
    if (I==Pad) return Paw;
    const Point LegEnd=Attach({{},-Turn,0.},Frame.At,Paw.At);
    const double Step=LegEnd.X-Joint[Pad].X-(1.-Walk)*((Joint[Pad].Y>0.) ? 1.:-1.)*(Rear ? 2.4:-1.1);
    Point End=LegEnd;
    if (Rear)
    {
        const double Angle=1.54*Step-17.*Swing+12.*Fear;
        End=Attach({LegEnd,0.,Angle},Joint[Pad],Joint[Pad-1]);
        if (I==Pad-1) return World({End,0.,Angle});
    }
    const auto Shift=Pose(Body,Clock,Distance,Walk,Fear,0.).At;
    const Point A=Joint[Root];
    const Point Base{A.X+Shift.X+(Rear ? 0.:.295*Step),A.Y,A.Z+Shift.Z};
    return World(Bend(I==Root,Rear,Base,End,Root));
}
}
