#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaSidingRun.h"

void APosadkaHud::SidingDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaSiding::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=46) return;
    const auto& V=Mode.Siding;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        Box(26,Top,495,Warn ? 236.f:211.f,Ink);
        Label(TEXT("46    /    СТАРАЯ СМЕНА"),44,Top+22,17,Mint,453);
        Label(UTF8_TO_TCHAR(V.Who()),44,Top+49,16,Amber,453);
        Label(UTF8_TO_TCHAR(V.Line()),44,Top+73,17,Paper,453);
        if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Оригинал     2    Оставить в кармане"),44,Top+101,17,Mint,453);
            if (V.Edited) Label(TEXT("3    Только голос Вайпера"),44,Top+128,17,Mint,453);
            Label(V.Edited ? TEXT("E    В наушник · копия с паузой"):
                TEXT("E    В наушник · оба голоса"),44,Top+155,17,Amber,453);
        }
        else if (V.Tape())
        {
            Label(V.Now==Phase::Preview ?
                (!V.Edited ? TEXT("В наушнике Царёва"):
                 V.Compare ? TEXT("1    Отменить сравнение"):
                 V.Original ? TEXT("1    Сверить с копией"):TEXT("1    Сверить с картой")):
                V.Withhold ? TEXT("Дюша услышит только Вайпера"):
                V.CanStop() ? TEXT("2    Остановить до ответа"):TEXT("Дюша слушает"),44,Top+106,17,Amber,453);
            Box(44,Top+134,445,4,Track);
            Box(266,Top+130,2,12,Paper);
            Box(44+float(V.T)*111.f,Top+128,3,16,Mint);
            Label(V.Muted() ? TEXT("Вайпер                             Пауза"):
                TEXT("Вайпер                             Дюша"),44,Top+158,16,Dim,453);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    К Антону       1    Передумать"):
                TEXT("1    Передумать"),44,Top+120,18,Mint,453);
        else Label(V.Now==Phase::Hold ? TEXT("Последний вагон"):
            V.Now==Phase::Call ? TEXT("Окно Читырки"):TEXT("Дюша у переезда"),44,Top+119,17,Dim,453);
        Label(TEXT("R    Сначала       Backspace    Прервать"),44,Top+189,16,Dim,453);
        if (Warn) Label(Mode.ChapterWarning,44,Top+215,16,Amber,453);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("46    /    СТАРАЯ СМЕНА"),44,Top+22,17,Mint,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Amber,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+64,19,Amber,453);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=PosadkaSiding::Road::Stop;
    const double Range=PosadkaSiding::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.SidingOrder;
    const bool AtStop=Range<=PosadkaSiding::Road::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Lead=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Дюша · Пустораменская    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Lead && Stopped ? TEXT("Tab    Передай руль Царёву"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить разговор"):TEXT("E    Опустить стекло"),44,Top+81,18,Mint,453);
    Label(Resume ? TEXT("Дюша ждёт решения"):TEXT("Остановись на обочине до путей."),44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Backspace    Сбросить выбор"):
        !Lead ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Царёву.")):
        Stopped ? TEXT("I    Читка"):TEXT("Сбавь скорость."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
