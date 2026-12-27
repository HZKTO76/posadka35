// Демонстрация -MotorTour. Движутся та же камера и ползунки, что доступны игроку.
#pragma once
#include "PosadkaPerformance.h"

namespace PosadkaPerf
{
struct MotorTour
{
    static constexpr int Extra=112, Frames=422+Extra;
    bool Running=false;
    double Time=0;

    static void Pose(Editor& E,int Frame)
    {
        E.Draft={};
        E.Tab=0;
        E.Comparing=false;
        if (Frame<152+Extra)
        {
            E.Focus=Frame<122 ? 0 : 4;
            E.Draft.Level[0]=Frame<43 ? 0 : Frame<68 ? 1 : Frame<94 ? 2 : 3;
            E.Draft.Level[4]=Frame<156 ? 0 : Frame<182 ? 1 : Frame<207 ? 2 : 3;
            // Сравниваем без ухода камеры с установленного ракурса.
            E.Comparing=Frame>=229 && Frame<246;
            return;
        }
        Frame-=Extra;
        E.Tab=Frame>=270;
        E.Focus=Frame<208 ? 15 : Frame<270 ? 16 : Frame<321 ? 0 : 3;
        if (Frame>=230) E.Draft.Level.fill(3);
        else
        {
            E.Draft.Level[0]=E.Draft.Level[4]=3;
            E.Draft.Level[15]=Frame>=183 ? 3 : 0;
            E.Draft.Level[16]=Frame>=211 ? 3 : 0;
        }
        if (Frame>=298) E.Draft.Adjust(0,std::min(6,1+(Frame-298)/3));
        if (Frame>=330) E.Draft.Adjust(3,std::min(4,-3+(Frame-330)/2));
        E.Comparing=Frame>=357 && Frame<388;
    }
    bool Advance(Editor& E,double Dt)
    {
        Time+=std::clamp(Dt,0.,.1);
        const int Frame=int(Time*24+1.e-8);
        Pose(E,Frame);
        Running=Frame<Frames;
        return !Running;
    }
};
}
