// «Третий стул». Жест Царёва у сцены и ответ у пульта живут только до
// конца дубля. Решение и право Каспера вмешаться уже записаны в финале.
#pragma once
#include "PosadkaFinale.h"
#include "PosadkaRig.h"

namespace PosadkaStory::Rescue
{
inline bool Mixer(const Campaign& C)
{
    return Finale(C) && C.Final==Ending::Premiere && C.WitnessStopsLive() && C.Mix==Job::Broken;
}

struct Signal
{
    bool Called=false;
    double Last=-1.;
    static bool Window(double T) { return T>=8.5-1.e-6 && T<11.5-1.e-6; }
    void Tick(const Campaign& C,bool Pressed)
    {
        if (!Mixer(C) || C.Time<Last) *this={};
        if (!Mixer(C)) return;
        Last=C.Time;
        if (Pressed && Window(C.Time)) Called=true;
    }
    const char* Prompt(const Campaign& C) const
    {
        if (!Mixer(C) || !Window(C.Time)) return nullptr;
        return Called ? "Царёв   ·   Показал канал Касперу":"E    Царёв   ·   Показать Касперу канал";
    }
    const char* Reply(const Campaign& C,const char* Original) const
    {
        if (!Called || !Mixer(C) || C.Time<12. || C.Time>=16.) return Original;
        return C.Time<13.66 ? "Вижу, Царёв. Красный!" : "Грома снял. Допевай!";
    }
};

// По обе стороны склейки рука и реальный ползунок вычисляются от одного
// времени истории, включая повторный показ с другим героем за рулём.
using PosadkaRig::Vec;
inline constexpr Vec Fader{55.f,34.f,108.f};
inline float Ease(double T,double A,double B)
{
    const float U=float(std::clamp((T-A)/(B-A),0.,1.));
    return U*U*U*(10.f+U*(-15.f+6.f*U));
}
inline float Slide(double T) { return Ease(T,13.14,13.66); }
inline Vec Knob(double T) { return Fader+Vec{-6*Slide(T),0,0}; }
inline bool Insert(const Campaign& C) { return Mixer(C) && C.Time>=12. && C.Time<16.; }

struct Lens { Vec Eye,Aim; float Fov; int Cut; };
inline Lens Camera(double T,bool Called)
{
    // Царёв уже указал на канал — начинаем на глазах, без поиска по шкале.
    const double Detail=Called ? 12.82:12.64;
    if (T<Detail)
    {
        const float A=Ease(T,12.,Detail);
        if (Called) return {{89-6*A,49,164},{11,1,163.75f-3*A},38.5f,0};
        return {{151-8*A,95,147},{22,13,139-4*A},69,0};
    }
    if (T<14.05)
    {
        const float A=Ease(T,Detail,14.05);
        return {{77-6*A,70,138+3*A},{55-6*A,34,109.3f},33,1};
    }
    const float U=Ease(T,14.05,16.);
    return {{113-9*U,54-4*U,153+8*U},{10,3,158+4*U},44-4*U,2};
}
}
