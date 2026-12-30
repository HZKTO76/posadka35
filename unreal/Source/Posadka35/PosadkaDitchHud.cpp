#include "PosadkaHud.h"
#include "PosadkaMode.h"

void APosadkaHud::DitchDirection(const APosadkaMode& Mode,float Top)
{
    const auto& S=Mode.Ditch;
    const auto& Ear=S.Ear;
    const auto& B=Mode.Chapters.Book;
    const FLinearColor Ground(.006f,.013f,.021f,.97f),Paper(.91f,.94f,.95f),Dim(.69f,.76f,.8f),
        CyanLine(.18f,.8f,.86f),Gold(1.f,.64f,.17f);
    Box(26,Top,386,Mode.ChapterWarning.IsEmpty() ? 145.f:173.f,Ground);
    auto Row=[&](const FString& T,float Y,FLinearColor C){Label(T,44,Top+Y,17,C,350);};
    Row(TEXT("05     /     МИНУС ОДИН"),19,CyanLine);
    if (!Mode.ChapterWarning.IsEmpty()) Row(Mode.ChapterWarning,153,Gold);
    if (!Mode.ChapterRole() || Mode.Variant!=PosadkaLineup::Torp)
    {
        Row(TEXT("Царёв должен найти Саню"),51,Paper);
        Row(TEXT("Передай руль в Читырке    Tab"),83,Dim);
    }
    else if (S.Pull)
    {
        const auto* Prompt=S.Released ? (S.Hit ? TEXT("Есть! Дверь подалась."):TEXT("Не поддалась")):
            S.Window() ? TEXT("Отпусти E  ·  Сейчас!"):S.T>=2.55 ? TEXT("Поздно…"):TEXT("Держи E до щелчка");
        Row(Prompt,50,S.Window() ? Gold:Paper);
        Box(44,Top+73,349,6,Dim);
        Box(44+349*.45f,Top+73,349*.1875f,6,Gold);
        Box(44,Top+71,349*float(S.T*.25),10,CyanLine);
        Row(S.T<2.55 ? TEXT("Царёв    Слышишь? Отодвинься."):
            S.Hit ? TEXT("Парень    Саня… Они убили Саню."):TEXT("Царёв    Давай ещё раз."),108,Paper);
    }
    else if (Ear.AtDoor() && S.Freed)
    {
        Row(TEXT("Парень    Только не говори Дюше."),48,Paper);
        Row(S.Called ? TEXT("E    Встретить врачей"):TEXT("1    Укрыть свидетеля"),80,CyanLine);
        Row(S.Called ? TEXT("Скорая уже в пути"):TEXT("2    Назвать Дюше его имя"),111,Dim);
    }
    else if (Ear.MoveCar || Ear.StepBack)
    {
        Row(TEXT("Оставь проезд к кювету"),48,Paper);
        Row(Ear.MoveCar ? TEXT("Отгони Читырку на 6 метров"):TEXT("Отойди к дороге на 6 метров"),80,CyanLine);
        Row(Ear.MoveCar && Mode.Walker ? TEXT("F    Вернуться за руль"):TEXT("Затем вернись к месту аварии"),112,Dim);
    }
    else if (Ear.Gain()<=0.)
    {
        Row(TEXT("M    К развилке за ДК"),48,Paper);
        Row(TEXT("Езжай от ДК в сторону АЗС"),80,Paper);
        Row(TEXT("Слушай бас. Ищи аварийку."),112,Dim);
    }
    else
    {
        const auto* Side=Ear.Pan<-.22 ? TEXT("Слева"):Ear.Pan>.22 ? TEXT("Справа"):TEXT("По центру");
        Row(S.Freed ? TEXT("Вернись к правой двери"):FString::Printf(TEXT("%s    ·    %d м до звука"),
            Side,FMath::RoundToInt32(Ear.M)),46,Paper);
        Row(Ear.AtDoor() ? (S.Retry ? TEXT("E    Потяни ручку ещё раз"):TEXT("Зажми E у ручки двери")):
            Mode.Walker ? TEXT("Подойди к передней правой двери"):
            Ear.M<24 ? TEXT("Встань на обочине и выйди    F"):TEXT("Ищи машину в траве"),78,CyanLine);
        Row(S.Called ? TEXT("Скорая уже едет"):S.CanCall(B) ? TEXT("3    Узнал демку! Вызвать врачей"):
            B.Extra(4) ? TEXT("Перед басом обрыв. Как у Сани."):TEXT("V    Вид от третьего лица пешком"),111,Gold);
    }
}
