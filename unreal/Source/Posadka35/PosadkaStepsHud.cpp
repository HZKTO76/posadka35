#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaStepsDisplay.h"

void APosadkaHud::StepsDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Gold=Color(0xffc672);
    if (Mode.Motel.Steps.Active())
    {
        PosadkaSteps::Display(Mode.Motel.Steps,W,H,[&](float X,float Y,float Width,float Height,unsigned Tint)
            {Box(X,Y,Width,Height,Color(Tint));},
            [&](const char* Words,float X,float Y,float Size,float Width,unsigned Tint)
            {Label(UTF8_TO_TCHAR(Words),X,Y,Size,Color(Tint),Width,true);});
        if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,W*.5f,24,19,Gold,W-40,true);
        return;
    }
    Box(26,Top,480,Mode.ChapterWarning.IsEmpty() ? 119.f:151.f,Color(0x0b1621));
    Label(TEXT("29   /   ОТ СТЕНЫ ДО СТЕНЫ"),44,Top+22,17,Color(0x7deadd),444);
    Label(Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
        !Mode.ChapterRole() ? TEXT("Tab    Передай управление Царёву"):
        Mode.CanEnterStarlet() ? TEXT("E    Выйти с Утюгом на балкон"):
        TEXT("Остановись у обочины"),44,Top+56,20,Color(0xfffaf1),444);
    Label(TEXT("I    Читка в припаркованной машине"),44,Top+90,17,Gold,444);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+129,16,Gold,444);
}
