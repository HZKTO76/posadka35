// Автономная проверка CRASH_SHIFT из Content/Python/make_materials.py.
// Активный металл в локальных сантиметрах, без ветвей стекла и двигателя.
#pragma once
#include "../Source/Posadka35/PosadkaBodyField.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace DamageSampling
{
// PF_FloatRGBA округляет все четыре канала до фильтрации. В том числе
// альфу первой полосы, которая задаёт амплитуду складки.
inline void ToHalf(PosadkaDamage::Field& Grid)
{
    const auto Round=[](float X)
    {
        if (!std::isfinite(X) || std::abs(X)>65504.f) throw std::runtime_error("binary16 overflow");
        if (X==0.f) return X;
        if (std::abs(X)<0x1p-14f) return std::nearbyint(X*0x1p24f)*0x1p-24f;
        // Для нормальных значений отбрасываем 13 младших бит мантиссы.
        // Ровно посередине выбираем ближайшее чётное.
        auto Bits=std::bit_cast<std::uint32_t>(X);
        Bits+=0xfffu+((Bits>>13)&1u);
        return std::bit_cast<float>(Bits & ~0x1fffu);
    };
    for (auto& Q:Grid.Texels) Q={Round(Q.X),Round(Q.Y),Round(Q.Z),Round(Q.A)};
}

namespace Detail
{
using PosadkaDamage::Pixel;
inline Pixel Lerp(Pixel A,Pixel B,float T)
{
    return {A.X+T*(B.X-A.X),A.Y+T*(B.Y-A.Y),A.Z+T*(B.Z-A.Z),A.A+T*(B.A-A.A)};
}

// P35_BAND(0) с линейной фильтрацией XY и смешиванием срезов по Z.
// Дробные координаты считаются в float. Точность аппаратного фильтра
// и реализация sin на конкретной видеокарте могут отличаться.
inline Pixel Sample(const PosadkaDamage::Field& Grid,float X,float Y,float Z)
{
    using F=PosadkaDamage::Field;
    static_assert(F::Width==32 && F::Depth==16 && F::Height==16);
    if (Grid.Texels.size()<F::Band || !std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z))
        throw std::runtime_error("invalid crash field or position");
    const float U=std::clamp((X+225.f)/450.f,0.f,1.f)*31.f;
    const float V=std::clamp((Y+100.f)/200.f,0.f,1.f)*15.f;
    const float W=std::clamp(Z/170.f,0.f,1.f)*15.f;
    const int I=int(U),J=int(V),K=int(W);
    const auto Slice=[&](int Layer)
    {
        const auto Row=[&](int R)
        {
            const auto* P=Grid.Texels.data()+F::Width*(R+Layer*F::Depth);
            return Lerp(P[I],P[std::min(I+1,31)],U-float(I));
        };
        return Lerp(Row(J),Row(std::min(J+1,15)),V-float(J));
    };
    return Lerp(Slice(K),Slice(std::min(K+1,15)),W-float(K));
}
}

// Возвращаем смещение, которое материал прибавляет к позиции вершины.
inline PosadkaDamage::Point Metal(const PosadkaDamage::Field& Grid,PosadkaDamage::Point LocalCM)
{
    const float X=float(LocalCM.X),Y=float(LocalCM.Y),Z=float(LocalCM.Z);
    const auto Shift=Detail::Sample(Grid,X,Y,Z);
    if (Shift.A<=.12f) return Shift.Vector();
    const auto Smooth=[](float A,float B,float Value)
    {
        const float S=std::clamp((Value-A)/(B-A),0.f,1.f);
        return S*S*(3.f-2.f*S);
    };
    const auto Lobe=[](float Phase)
    {
        const float Offset=Phase-std::floor(Phase)-.5f;
        const float L=std::clamp(1.f-4.f*std::abs(Offset),0.f,1.f);
        return L*L;
    };
    const float T=.017f*X+.003f*Y+.006f*Z+.16f*std::sin(.063f*Y+.018f*Z)+.07f*std::sin(.043f*X+.074f*Z);
    const float U=-.005f*X+.014f*Y+.009f*Z+.13f*std::sin(.055f*X-.028f*Z);
    const float A=.86f*Smooth(-.36f,.75f,std::sin(.082f*X-.037f*Y+.064f*Z));
    const float B=-.52f*Smooth(-.36f,.75f,std::sin(.043f*Z+.052f*Y-.078f*X));
    const float Fold=Smooth(.12f,.85f,Shift.A)*(A*Lobe(T)+B*Lobe(U));
    const float VX=std::copysign(.35f*Smooth(162.f,208.f,std::abs(X)),X);
    const float VY=std::copysign(Smooth(40.f,80.f,std::abs(Y)),Y);
    const float VZ=.35f+.65f*Smooth(40.f,80.f,Z);
    return {Shift.X+VX*Fold,Shift.Y+VY*Fold,Shift.Z+VZ*Fold};
}
}
