// Присед из стойки P35G. Ноги решаются в метрах до общей поправки высоты обуви.
#pragma once
#include "PosadkaLeg.h"

namespace PosadkaCrouch
{
inline void Lower(float* B,bool Partner,float Weight,float Down,float Back)
{
    if (!(Weight>0.f)) return;
    using namespace PosadkaReunion::Gesture;
    // Смещаем только таз и верх. Полный перенос стоп в «нулевую» стойку
    // сдвигал носки на 5,25 см в первом же кадре приседа.
    for (int K=0;K<25;++K)
    {
        if (K>=13 && K<=20) continue;
        B[12*K+7]-=Down*Weight;
        B[12*K+11]-=Back*Weight;
    }
    for (int J:{0,1})
    {
        const Vec Ankle{J ? -.095f:.095f,.08f,0};
        const auto Boot=Get(B,J ? 19:15);
        // Как в PosadkaSteps, учитываем толщину подошвы. Носок, пятка
        // и разворот стопы в плане остаются в исходной позиции.
        const Vec Target=Boot.Point(Ankle)+Vec{0,Weight*(Partner ? .000125f:.00175f),0};
        PosadkaLeg::Leg(B,J,Target,Axes::Read(Boot),Boot.Rotate({0,0,1}));
    }
}
}
