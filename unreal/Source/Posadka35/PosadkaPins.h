// Узлы мастерской. Позиции и камера в локальных сантиметрах автомобиля, метки в координатах HUD.
#pragma once

#include "PosadkaOrbit.h"
#include "PosadkaLineup.h"
#include <vector>

namespace PosadkaPins
{
using PosadkaOrbit::Vec;

struct Anchor
{
    int Section, Axle; // -1 у деталей кузова, 0 и 1 у передних и задних колёс.
    Vec Point;
    bool Fixed = false; // Одиночный выпуск не перемещается при обходе на другой борт.
};

struct Mark
{
    int Section, Axle;
    double X, Y;
    double TipX=-1,TipY=-1; // конец выноски при тесном расположении деталей
};

// Проверяем луч только до детали. Объёмы внутри кузова не задевают навесные детали и стёкла.
inline bool Blocked(Vec Eye, Vec Ray, Vec Low, Vec High)
{
    double Near = 0, Far = 1;
    auto Clip = [&](double P, double D, double Min, double Max)
    {
        if (std::abs(D) < 1e-7) return P >= Min && P <= Max;
        const double A = (Min - P) / D, B = (Max - P) / D;
        Near = std::max(Near, std::min(A,B));
        Far = std::min(Far, std::max(A,B));
        return Near < Far;
    };
    return Clip(Eye.X,Ray.X,Low.X,High.X) && Clip(Eye.Y,Ray.Y,Low.Y,High.Y) &&
           Clip(Eye.Z,Ray.Z,Low.Z,High.Z);
}

inline std::vector<Mark> Project(const std::vector<Anchor>& Points, const PosadkaOrbit::Shot& Frame,
                                 double W, double H, int Section=-1, int Axle=-1, bool Flying=false, int Variant=0)
{
    std::vector<Mark> Result;
    const Vec Eye = Frame.Eye, Axis = Frame.Target - Eye;
    const double D = Axis.Length(), Flat = std::hypot(Axis.X,Axis.Y);
    if (!(W > 42 && H > 257 && Frame.Fov > 0 && Frame.Fov < 180 && D > 0 && Flat > 1e-7)) return Result;
    const Vec Forward = Axis * (1.0 / D), Right{-Axis.Y / Flat, Axis.X / Flat, 0};
    const Vec Up{-Forward.Z * Right.Y, Forward.Z * Right.X, Flat / D};
    const double Focal = W * 0.5 / std::tan(Frame.Fov * PosadkaOrbit::Pi / 360);

    // Габариты внутренних объёмов заданы для «Сарая». Для проверки видимости
    // приводим луч к его размерам. Сами метки проецируем в исходной системе.
    constexpr auto Base=PosadkaLineup::Layout(0).Parked;
    const auto Hull=PosadkaLineup::Layout(Variant>0 && Variant<PosadkaLineup::Count ? Variant : 0).Parked;
    const Vec Scale{Base.X/Hull.X,Base.Y/Hull.Y,Base.Z/Hull.Z};
    const auto Local=[&](Vec P){return Vec{P.X*Scale.X,P.Y*Scale.Y,P.Z*Scale.Z};};
    const Vec Origin=Local(Eye);

    struct Candidate { Mark Pin; double Distance; };
    std::vector<Candidate> Visible;
    Visible.reserve(Points.size());
    for (const Anchor& A : Points)
    {
        Vec P = A.Point;
        const bool Active = Section>=0 && A.Section==Section && A.Axle==Axle;
        if (!A.Fixed && Eye.Y < -1e-6) P.Y = -P.Y;
        // В showroom.js колёса привязаны к ступицам, их видимость зависит от борта.
        const bool Wheel = A.Axle >= 0;
        const auto Tip=Local(P);
        const bool Side = Wheel || (std::abs(Tip.Y) >= 70 && std::abs(Tip.X) < 180 && Tip.Z < 90);
        if (!Active && ((Side && std::abs(Origin.Y) < 140) || (!Wheel && Tip.X * Origin.X < -15000))) continue;
        const Vec Ray = P - Eye;
        const double Depth = Ray.Dot(Forward);
        if (!(Depth > 1)) continue;
        const double X = W * 0.5 + Ray.Dot(Right) * Focal / Depth;
        const double Y = H * 0.5 - Ray.Dot(Up) * Focal / Depth;
        // Выбранный узел перемещается вместе с камерой. Другие метки не могут вытеснить
        // его, даже когда две детали на мгновение совпали в проекции.
        if (Active)
        {
            if (Flying && W>=46)
                Result.push_back({A.Section,A.Axle,std::clamp(X,23.,W-23),std::clamp(Y,30.,H-96)});
            else if (X>=23 && X<=W-23 && Y>=30 && Y<=H-96)
                Result.push_back({A.Section,A.Axle,X,Y});
            continue;
        }
        if (!(X >= 21 && X <= W-21 && Y >= 123 && Y <= H-134)) continue;
        if (Blocked(Origin,Tip-Origin,{-194,-66,27},{194,66,76}) ||
            Blocked(Origin,Tip-Origin,{-173,-59,83},{36,59,132})) continue;
        Visible.push_back({{A.Section,A.Axle,X,Y},Ray.Dot(Ray)});
    }
    std::stable_sort(Visible.begin(),Visible.end(),[](const Candidate& A, const Candidate& B)
    {
        const bool WheelA = A.Pin.Axle >= 0, WheelB = B.Pin.Axle >= 0;
        return WheelA != WheelB ? WheelA : A.Distance < B.Distance;
    });
    // Оставляем центр точно на детали. При тесноте скрываем менее важную кнопку.
    for (const Candidate& C : Visible)
    {
        const auto Overlaps = [&](const Mark& Other)
        {
            const double X = C.Pin.X - Other.X, Y = C.Pin.Y - Other.Y;
            return X*X + Y*Y < 43*43;
        };
        if (std::none_of(Result.begin(),Result.end(),Overlaps)) Result.push_back(C.Pin);
    }
    return Result;
}

inline int Pick(const std::vector<Mark>& Marks, double X, double Y)
{
    for (std::size_t I = 0; I < Marks.size(); ++I)
    {
        const double DX = X - Marks[I].X, DY = Y - Marks[I].Y;
        if (DX*DX + DY*DY <= 21*21) return static_cast<int>(I);
    }
    return -1;
}
}
