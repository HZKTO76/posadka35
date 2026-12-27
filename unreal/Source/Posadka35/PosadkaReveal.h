// Время входа панели общее для холста и мыши. Смена самой детали не
// перезапускает анимацию, за прокрутку эмблем отвечает Catalog::Strip.
#pragma once

#include "PosadkaStyle.h"
#include <algorithm>
#include <cmath>

namespace PosadkaStyle
{
struct Rise
{
    float Alpha=1.f;
    float Offset=0.f; // единицы HUD при базовой высоте 720
};

class Reveal
{
public:
    Rise Part{}, Paint{};

    void Tick(double Seconds,const Catalog& Menu,bool Enamel)
    {
        const bool Card=Menu.Editing && !Menu.Magnified && (Menu.Listing || !Menu.Gallery());
        const Page Next=Enamel ? Page::Enamel : Card ? Page::Catalog : Page::None;
        if (Next!=Active)
        {
            Active=Next;
            Age=0;
            Part=Paint={};
        }
        if (Active==Page::None) return;
        if (std::isfinite(Seconds) && Seconds>0) Age+=Seconds;
        const bool Color=Active==Page::Enamel;
        const double Duration=Color ? .46 : .42;
        Rise& Frame=Color ? Paint : Part;
        if (Age>=Duration-1.e-8)
        {
            Age=Duration;
            Frame={};
            return;
        }

        // css/showroom.css, paintIn и catalogIn. На 42% пути эмаль уже
        // в 16 пикселях от цели. Движение заканчивается до полного проявления.
        const float T=float(Age/Duration);
        const float Falloff=std::max(0.f,1.f-T/(Color ? .76f : 1.f));
        Frame.Offset=(Color ? 108.f : 86.4f)*std::pow(Falloff,2.4f);
        if (!Color) Frame.Alpha=T*(2.f-T);
        else if (T<.42f) Frame.Alpha=.35f*T/.42f;
        else if (T<.76f) Frame.Alpha=.35f+.51f*(T-.42f)/.34f;
        else Frame.Alpha=.86f+.14f*(T-.76f)/.24f;
    }

private:
    enum class Page { None, Catalog, Enamel };
    Page Active=Page::None;
    double Age=0;
};
}
