// «Первый ряд». Положение относительно стула с магнитофоном в см UE.
// Весь монтаж остаётся по одну сторону линии Царёв — Утюг.
#pragma once
#include "PosadkaBayLight.h"
#include <algorithm>
#include <cmath>

namespace PosadkaFirst
{
struct Point { double X,Y,Z; };
inline constexpr int Costume(bool Friend) { return Friend ? 1:2; }
inline constexpr Point Origin{616,513,0};
// Холодный край от поста и тёплый свет из проёма. Источники только в воспоминании.
inline constexpr PosadkaBay::Lamp Practical[]={
    {475,501,237, 614,505,139, 1670,115,68,383, 1.f,.73f,.52f,true},
    {729,593,258, 607,489,128, 1200,92,26,361, .41f,.72f,1.f,true}
};
// Reserve two subtitle strips even when the physical display is wider
// than the cut. The camera widens by the same factor as the side mattes.
struct Aperture
{
    float Band,Side;
    double Scale;
    double Fov(double Degrees) const
    {
        constexpr double Half=3.141592653589793/360.;
        return Scale==1. ? Degrees:std::atan(std::tan(Degrees*Half)*Scale)/Half;
    }
};

inline Aperture Gate(double Width,double Height)
{
    if (!(Width>0 && Height>0)) return {0,0,1.};
    const double Unit=std::min(Width/1280.,Height/720.);
    const double Window=std::min(Width,2.39*(Height-156.*Unit));
    return {float((Height-Window/2.39)*.5),float((Width-Window)*.5),Width/Window};
}

struct Shot
{
    Point Eye,Target;
    double Fov;
    int Cut;
};

inline Shot Camera(double Seconds,double Wait=0.)
{
    auto Track=[Seconds](int Cut,double Begin,double End,Point From,Point To,Point Aim,Point Last,double Fov)
    {
        const double U=std::clamp((Seconds-Begin)/(End-Begin),0.,1.);
        const double S=U*U*(3.-2.*U);
        auto Blend=[S](Point A,Point B)
        {
            return Point{A.X+S*(B.X-A.X),A.Y+S*(B.Y-A.Y),A.Z+S*(B.Z-A.Z)};
        };
        return Shot{Blend(From,To),Blend(Aim,Last),Fov,Cut};
    };
    // Два стула в глубине. Точка зрения медленно доходит до первого ряда.
    if (Seconds<2.) return Track(0,0,2,{-295,-67,116},{-269,-32,122},
        {9,-8,116},{8,-8,118},61.);
    // Друг отвечает, камера остаётся слева от оси.
    if (Seconds<3.92) return Track(1,2,3.92,{-37,-94,161},{-39,-86,161},
        {7,39,161},{5,36,160},38.);
    if (Seconds<4.96) return Track(2,3.92,4.96,{-41,54,154},{-37,49,154},
        {-5,-57,158},{-5,-57,154},47.);
    // Врезка на движении руки. Читаются ход клавиши и включение индикатора.
    if (Seconds<6.18) return Track(3,4.96,6.18,{-45,-5,96},{-42,1,92},
        {-2,8,74},{-3,6,71},45.);
    if (Seconds<8.96) return Track(4,6.18,8.96,{-136,25,123},{-104,47,134},
        {-6,-59,154},{-7,-57,157},42.);
    // Финальную строчку оставляем за Царёвым, на реакции возвращаем
    // слушателя в один кадр с другом, за кадром больше никого нет.
    if (Seconds<9.48) return Track(5,8.96,9.48,{-52,13,165},{-46,7,165},
        {-4,-61,164},{-5,-62,161},48.);
    if (Seconds<11.16)
    {
        // Подхватываем взгляд Царёва. При задержке ключа продолжаем
        // короткий наезд без смещения общей точки хвата.
        auto Insert=Track(6,9.48,11.16,{-61,-22,158},{-53,-6,155},
            {-18,-19,115},{-15,-9,115},42.);
        const auto Follow=std::clamp((Seconds-10.56)/.96,0.,1.);
        const auto Lift=Follow*Follow*(3.-2.*Follow);
        Insert.Target.X+=5.*Lift;
        Insert.Target.Y+=10.*Lift;
        Insert.Target.Z+=4.*Lift;
        Insert.Eye.X+=std::clamp(Wait,0.,1.2)*2.;
        return Insert;
    }
    return Track(7,11.16,12,{-191,7,161},{-199,5,160},
        {6,-12,152},{6,-12,151},54.);
}
}
