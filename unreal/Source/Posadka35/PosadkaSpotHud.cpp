#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::SpotDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaSpot::Phase;
    using PosadkaSpot::Take;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=36) return;
    const auto& V=Mode.Motel.Spot;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const bool Choose=V.Now==Phase::Choose,Run=V.Now==Phase::Run;
        const float X=(W-828.f)*.5f;
        const float Y=H-(Choose ? 176.f:Run ? 162.f:140.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        if (*V.Who()) Label(UTF8_TO_TCHAR(V.Who()),X+20,Y+25,16,Mint,110);
        else Label(Run ? TEXT("СВЕТ"):TEXT("ПЛОЩАДЬ"),X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (Choose)
        {
            Label(V.Loan ? TEXT("1    Бпанчик на стойках Данка"):
                V.Kit ? TEXT("1    Бпанчик на своей машине"):TEXT("1    Бпанчик на машине брата"),X+20,Y+59,19,Mint,786);
            Label(TEXT("2    Царёв на Читырке"),X+20,Y+89,19,Mint,786);
            Label(TEXT("Утюг за пультом    ·    Три хлопка, три сигнала светом"),X+20,Y+115,16,Dim,786);
        }
        else if (Run)
        {
            const bool AutoCue=V.Assist && V.Hits==1;
            const bool Lit=V.Window() && !AutoCue;
            Label(V.Guest() ? TEXT("Бпанчик"):TEXT("Царёв"),X+20,Y+59,18,Mint,235);
            Label(FString::Printf(TEXT("%d / 3"),V.Hits),X+255,Y+59,18,Paper,84);
            Label(V.Hits==3 ? TEXT("Снято") : AutoCue ? TEXT("Второй хлопок за Царёвым"):
                Lit ? TEXT("E    СЕЙЧАС"):TEXT("E    Нажми в цветной зоне"),X+354,Y+59,19,Lit ? Amber:Paper,447);
            // Шкала общая с фонограммой, середина каждой полоски совпадает с хлопком.
            constexpr float Length=784.f;
            constexpr double End=5.5;
            const float Zone=Length*float(2.*Take::Radius/End);
            Box(X+20,Y+86,Length,8,Track);
            for (int I=0;I<3;++I)
            {
                const double Cue=.001*PosadkaSpot::Foley::CueMs(I);
                const auto Tone=I<V.Hits || (V.Assist && I==1) ? Dim:I==V.Hits && Lit ? Amber:Mint;
                Box(X+20+Length*float(Cue/End)-Zone*.5f,Y+86,Zone,8,Tone);
            }
            Box(X+18+Length*float(std::clamp(V.T/End,0.,1.)),Y+80,4,20,Paper);
        }
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Повторить       1    Сменить участника       2    Принять помощь"),X+20,Y+63,18,Amber,785);
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Утвердить кадр       1    Сменить участника"):TEXT("1    Сменить участника"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("36    /    САНТИМЕТР СЛАВЫ    ·    Площадка у ДК"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Pick) Label(V.Guest() ? TEXT("В центре    ·    Бпанчик"):TEXT("В центре    ·    Царёв"),
            X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("36    /    САНТИМЕТР СЛАВЫ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaSpot::Road::DK;
    const double Range=PosadkaSpot::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaSpot::Road::Radius,Resume=Mode.SpotOrder.Active();
    Label(FString::Printf(TEXT("ДК · Показ    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):!Mode.ChapterRole() ? TEXT("Tab    Передай руль Утюгу"):
        Resume ? TEXT("E    Продолжить показ"):TEXT("E    Включить прожектор"),44,Top+81,18,Mint,453);
    Label(Mode.bSpotMissing ? TEXT("Сцена недоступна. Попробуй ещё раз."):
        Resume ? (Mode.SpotOrder.Pick==1 ? TEXT("В центре    ·    Бпанчик"):TEXT("В центре    ·    Царёв")):
        B.Extra(35) ? TEXT("Бпанчик поставил стойки Данка."):
        B.First(35) ? TEXT("Бпанчик успел собрать машину."):TEXT("Бпанчик приедет на машине брата."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Tab    На стоянке    ·    Backspace    Сбросить выбор"):
        TEXT("Tab    Смена на стоянке    ·    I    Читка"),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
