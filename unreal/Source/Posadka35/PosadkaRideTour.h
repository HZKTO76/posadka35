// Управляет настоящими ползунками в демонстрации «Север 35». Время в долях 1/24 с.
// Камера, ограничители, поле кузова и пневма продолжают работать в игровом цикле.
#pragma once

#include "PosadkaRide.h"

namespace PosadkaStance
{
struct Tour
{
    static constexpr int Frames=419;
    double Time=0;
    bool Running=false;
    int Previous=-1;

    static void Pose(Editor& E,int Frame)
    {
        const auto Slider=[Frame](int Start,int Steps,int From,int To)
        {
            const int I=Frame<Start ? 0 : std::min(Steps,1+(Frame-Start)/2);
            return int(std::lround(From+(To-From)*double(I)/Steps));
        };
        E.Draft.Value={Slider(29,7,170,61),0,Slider(77,5,0,7),Slider(213,6,0,10),
                       Slider(110,4,0,12),Slider(248,4,0,15)};
        E.Follow=Frame>=77 && Frame<285;
        E.Focus=Frame<77 ? 0 : Frame<110 ? 2 : Frame<213 ? 4 : Frame<248 ? 3 : Frame<285 ? 5 : 0;
        E.Steer=Frame<142 ? 0 : Frame<177 ? -1 : Frame<213 ? 1 : 0;
        E.Comparing=Frame>=324 && Frame<361;
    }

    // На медленном кадре не теряем звук при пересечении границы события.
    template<class Audio>
    bool Advance(Editor& E,double Dt,Audio Play)
    {
        if (!Running) return false;
        Time+=std::clamp(Dt,0.,.1);
        const int Frame=int(Time*24+1.e-8);
        Pose(E,Frame);
        for (int I=Previous+1; I<=Frame; ++I)
        {
            switch (I)
            {
                case 29: Play(3,.77); break;
                case 77: case 110: case 142: case 177: case 213: case 248: case 285: Play(1,1.); break;
                case 324: Play(4,.68); break;
                case 361: Play(3,.74); break;
                case 394: Play(2,1.); break;
                default: break;
            }
        }
        Previous=Frame;
        Running=Frame<Frames;
        return !Running;
    }
};
}
