// Контрольные ракурсы Харовска. Координаты в сантиметрах UE, угол по горизонтали.
// Менять при смене серии целиком. Ключи используются в Shots.ps1.
#pragma once
#include "PosadkaWeather.h"
#include <iterator>

namespace PosadkaShots
{
using PosadkaWeather::Phase;
enum class Space { Start, Crossing, City, Garage };
struct Point { double X,Y,Z; };
struct View
{
    const char* Key;
    Space Anchor;
    Point Eye, Aim;
    float Fov;
    Phase Light=Phase::Day;
    bool Rain=false;
    bool Portrait=false;
};
inline constexpr View Views[]={
    {"01_sovetskaya", Space::Start,    {-520,0,235},     {655,0,62},          73},
    {"02_yard",       Space::City,     {-3400,-87300,-105},{-5700,-84370,350},82},
    {"03_crossing",   Space::Crossing, {-520,0,235},     {655,0,62},          73,Phase::Blue},
    {"04_downpour",   Space::Crossing, {-520,0,235},     {655,0,62},          73,Phase::Night,true},
    {"05_forest",     Space::City,     {-15000,-65000,45},{-15140,-67280,215},77},
    {"06_garage",     Space::Garage,   {510,-470,178},   {-65,0,93},          70},
    {"07_threequarter",Space::Garage,  {463,-447,166},   {0,0,73},            53},
    {"08_headlamp",   Space::Garage,   {309,-91,85},     {211,-50,67.5},      36},
    {"09_interior",   Space::Garage,   {-46,0,116},      {49,-23,87},         98},
    {"10_tsarev",     Space::Garage,   {33,-14,118},     {-24,-36,116},       54,Phase::Day,false,true},
    {"11_facade",     Space::City,     {-3660,-89550,425},{-4480,-90270,467}, 59},
    {"12_overview",   Space::City,     {3400,-83600,6400},{-5330,-87550,150}, 72}
};
static_assert(std::size(Views)==12);
inline constexpr int Warmup=180, Samples=120;
inline constexpr int Width=2560, Height=1440;

// Сначала меняем ракурс и прогреваем историю TSR, потом снимаем показатели.
// Чтение пикселей и ожидание файла никогда не входят в замер.
struct Sequence
{
    enum class Step { Place, Settle, Measure, Capture, Wait, Finish };
    int Index=0, Frame=0;
    Step Next() const
    {
        if (Index>=int(std::size(Views))) return Step::Finish;
        if (!Frame) return Step::Place;
        if (Frame<=Warmup) return Step::Settle;
        if (Frame<=Warmup+Samples) return Step::Measure;
        if (Frame==Warmup+Samples+1) return Step::Capture;
        return Step::Wait;
    }
    void Advance(bool Written=false)
    {
        if (Next()==Step::Wait)
        {
            if (Written) { ++Index; Frame=0; }
        }
        else if (Next()!=Step::Finish) ++Frame;
    }
};
}
