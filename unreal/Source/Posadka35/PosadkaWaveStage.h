// №93. За ограждением. Оси и масштаб в см совпадают с CrossBridge.
#pragma once
#include "PosadkaStairsStage.h"
#include "PosadkaRushPose.h"
#include "PosadkaSurfPose.h"
#include "PosadkaShorePose.h"

namespace PosadkaWave
{
using PosadkaSummit::Take;
using PosadkaSummit::Smooth;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
using PosadkaFirst::Mark;
inline Mark Where(const Take& V,bool U)
{
    return V.Pick==1 ? PosadkaRush::Where(V,U):PosadkaSurf::Where(V,U);
}
inline PosadkaFace::Cue Face(const Take& V,bool U)
{
    return V.Pick==1 ? PosadkaRush::Face(V,U):PosadkaSurf::Face(V,U);
}
inline float Pose(const Take& V,bool U,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* B)
{
    return V.Pick==1 ? PosadkaRush::Pose(V,U,Gait,Rig,B):PosadkaSurf::Pose(V,U,Gait,Rig,B);
}

inline Take Opening(Take V)
{
    // В обеих сценах друзья отпускают один и тот же диск после ответа.
    V.T=V.WaveTime();
    V.Now=PosadkaSummit::Phase::Stairs;
    return V;
}

inline Shot Camera(const Take& V)
{
    const double T=V.WaveTime()+1.e-6;
    const auto A=Where(V,false),B=Where(V,true);
    const double X=.5*(A.X+B.X),Y=.5*(A.Y+B.Y);
    if (T<1.14)
    {
        auto C=PosadkaStairs::Camera(Opening(V));
        C.Cut=1082;
        return C;
    }
    if (T<(V.Pick==1 ? 2.49:2.02))
        return {{240.,-131.+9.*T,153.},{15.,0.,144.},57.,1083};
    if (V.Pick==1)
    {
        if (T<4.12) return {{X+148.,-341.,97.},{X+21.,Y,96.},71.,1084};
        if (T<5.06) return {{995.,-188.,141.},{A.X+12.,A.Y,120.},59.,1085};
        // Склейка на открытии век. Объектив остаётся с той же стороны
        // движения, в кадре есть место для выноса правой руки Утюга.
        if (T<6.13)
        {
            const double Follow=Smooth((T-5.78)/.35);
            return {{B.X+238.+33.*Follow,B.Y-4.,141.-24.*Follow},
                {B.X+9.,B.Y+23.,130.-18.*Follow},58.,1086};
        }
        // Поднимаемся от линии разметки. На заднем плане остаются щиты.
        const double D=Smooth((T-6.13)/5.87);
        return {{388.-276.*D,-327.-180.*D,98.+375.*D},{774.,-110.,44.},69.,1087};
    }
    if (T<3.61)
    {
        // С начала разворота в кадре обе пары ног. Поворот на звук
        // первого шага читается до перехода на руки у поручня.
        const double D=Smooth((T-2.02)/1.59);
        return {{380.-92.*D,-323.+55.*D,71.+50.*D},{X,Y,89.},67.,1088};
    }
    if (T<4.56)
        return {{291.,455.,185.},{66.,186.,145.+38.*Smooth((T-3.87)/.66)},58.,1089};
    if (T<5.24)
        return {{-570.,625.,160.},{-11.,Y,131.+.5*(A.Z+B.Z)},68.,1090};
    // После первого всплеска на полсекунды падаем рядом с Утюгом.
    // До второго входим обратно в общий план с той же стороны реки.
    if (V.WaveEnding==5 && T>=5.86 && T<6.42)
    {
        const double D=Smooth((T-5.86)/.56);
        return {{B.X+96.-55.*D,B.Y+206.,B.Z+92.},
            {B.X+23.,B.Y+4.,B.Z+129.-2.*D},70.,1133};
    }
    if (T<6.92)
    {
        const double D=Smooth((T-5.74)/1.18);
        const double Height=.5*(std::max<double>(A.Z+109.,-634.)+std::max<double>(B.Z+109.,-634.));
        return {{682.-264.*D,1610.-643.*D,-132.-331.*D},{-8.,Y,Height},76.,1091};
    }
    if (V.WaveEnding==5)
    {
        if (T<9.4)
        {
            const double D=Smooth((T-6.92)/1.95);
            return {{271.-115.*D,875.-32.*D,-480.+22.*D},{0.,547.,-579.-52.*D},64.,1092};
        }
        // Наезд заканчивается на том самом диске, который выпустил
        // Царёв. До конца сцены остаётся почти полсекунды покоя.
        const auto Disk=PosadkaStairs::DiskPlace(Opening(V));
        const double D=Smooth((T-9.4)/2.15);
        return {{-46.+49.*D,31.-15.*D,13.-6.*D},{Disk.X,Disk.Y,11.-4.4*D},56.,1093};
    }
    if (T<9.42) return {{26.,924.-45.*(T-6.92),-561.},{4.,557.,-614.},61.,1094};
    if (V.WaveEnding==6)
        return {{332.,653.,-526.},{94.,560.,-620.},51.,1095};
    const double D=Smooth((T-9.42)/2.58);
    return {{272.+197.*D,941.+146.*D,-526.+271.*D},{0.,Y+21.,-619.},59.,1096};
}

inline float Flash(const Take& V)
{
    if (!V.AtWave() || V.Pick!=1 || V.T<4.6) return 0.f;
    const double T=V.WaveTime();
    const double Age=T-(T>=5.66-1.e-6 ? 5.66:4.90);
    if (Age< -1.e-6) return 0.f;
    return Age+1.e-6<V.StairsStep ? 1.f:float(1.-Smooth(Age/.064));
}
inline Point Light(const Take& V,int J,Point P)
{
    if (!V.AtWave() || V.Pick==1) return P;
    // На спуске прожектор проходит вдоль пролёта к воде.
    const double D=Smooth((V.WaveTime()-4.27)/2.);
    if (J==10) return {P.X-102.*D,P.Y+638.*D,P.Z-646.*D};
    return P;
}

enum WaterPart { Crown, Outer, Trail, Layers };
constexpr double Enter(bool U){return U ? 6.53:5.76;}
struct Spray
{
    Point At;
    double Yaw;
    Point Size;
    bool Show;
};
inline Spray Surface(const Take& V,int I)
{
    if (V.AtShore() && (I==Trail || I==Layers+Trail))
    {
        const bool Friend=I>=Layers;
        const double T=V.ShoreTime(),W=std::sin(T*6.4);
        const auto At=PosadkaShore::Where(T,Friend);
        return {{At.X,At.Y-6.,-635.+.31*W},0.,{.59+.046*W,.48-.026*W,.42+.07*W},true};
    }
    if (!V.AtWave() || V.Pick!=2 || I<0 || I>=2*Layers) return {};
    const bool U=I>=Layers;
    const double T=V.WaveTime(),S=T-Enter(U);
    const double X=U ? -88.:90.,Angle=U ? 117.:16.;
    if (S<0.) return {};
    switch (I%Layers)
    {
    case Crown:
    {
        // Центр выноса по направлению прыжка. Дальние капли падают по дуге.
        constexpr double End=.93;
        const double W=std::min(S/End,1.),Radius=.21+1.13*W;
        return {{X,509.+55.*W,-637.},Angle+7.*W,{Radius,Radius,.035+4.*W*(1.-W)},S<End};
    }
    case Outer:
    {
        const double D=std::min(1.,S/3.6),R=.16+1.85*std::sqrt(D);
        return {{X,509.+23.*D,-635.-6.8*Smooth(D)},Angle+4.*D,{R,R,1.16-.68*D},S<3.6};
    }
    default:
    {
        const auto M=Where(V,U);
        const double A=Smooth((S-1.12)/.64);
        const double W=std::sin(7.06*(T-9.54));
        const double Forward=U ? Smooth((T-8.93)/1.05):0.;
        return {{M.X,M.Y+9.*Forward,-643.+8.*A},M.Yaw-90.,
            {.63+.04*W,.52+Forward*.69,.38+.23*Forward+.08*W},S>1.12 && V.WaveEnding!=5};
    }
    }
}
}
