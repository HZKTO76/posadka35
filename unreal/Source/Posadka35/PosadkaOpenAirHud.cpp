#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaOpenAirRun.h"

void APosadkaHud::OpenAirDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaOpenAir::Phase;
    using Action=PosadkaOpenAir::Take::Action;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=48) return;
    const auto& V=Mode.Motel.Concert;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const float X=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const bool Beat=V.Now==Phase::Answer;
        const float Y=Footer-(Beat ? 131.f:106.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("ЭСТРАДА"),X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (V.Now==Phase::Choose)
            Label(V.Coin ? (V.Single ? TEXT("1    Хлопок зала       2    Звон пятака из бокса"):
                TEXT("1    Вступить на стук       2    Звон пятака из бокса")):
                V.Single ? TEXT("1    Хлопок зала"):TEXT("1    Вступить на стук"),X+20,Y+62,18,Mint,785);
        else if (Beat)
        {
            const auto Prompt=V.Hits==3 ? TEXT("Вступили!") : V.Assist ? TEXT("Утюг подсказывает ритм"):
                V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    Нажми на каждой жёлтой отметке");
            Label(FString::Printf(TEXT("%s       %d / 3"),Prompt,V.Hits),X+20,Y+55,19,V.Window() ? Amber:Paper,785);
            Box(X+20,Y+85,780,8,Track);
            for (int I=0;I<3;++I)
                Box(X+20+130.f*float(V.Beat(I)-.2),Y+82,65,14,I<V.Hits ? Mint:Amber);
            Box(X+18+130.f*float(V.T),Y+78,4,22,Paper);
        }
        else if (V.Now==Phase::Miss)
            Label(V.Pending==Action::Help ? TEXT("E    Ещё раз       [1    С подсказкой Утюга]       2    Сменить знак"):
                V.Pending==Action::Retry ? TEXT("[E    Ещё раз]       1    С подсказкой Утюга       2    Сменить знак"):
                V.Pending==Action::Change ? TEXT("E    Ещё раз       1    С подсказкой Утюга       [2    Сменить знак]"):
                TEXT("E    Ещё раз       1    С подсказкой Утюга       2    Сменить знак"),X+20,Y+62,18,Amber,785);
        else if (V.Decision())
            Label(TEXT("1    Назвать обоих со сцены       2    Обсудить за кулисами"),X+20,Y+62,18,Mint,785);
        else if (V.Now==Phase::Review)
        {
            Label(V.Ready() ? TEXT("E    К Антону       1    Передумать"):
                V.Pending==Action::Reconsider ? TEXT("[1    Передумать]"):TEXT("1    Передумать"),X+20,Y+62,18,Mint,350);
            if (V.Coin) Label(V.Pending==Action::Alternate ? TEXT("[2    Другой куплет]"):
                V.Pick==1 ? TEXT("2    Спеть на звон пятака"):TEXT("2    Спеть без пятака"),X+388,Y+62,18,Mint,397);
        }
        else Label(V.Now==Phase::Drop ? TEXT("Приготовься    ·    E в такт трижды"):TEXT("48    /    СОРВАННЫЙ КУПЛЕТ"),
            X+20,Y+62,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("48    /    СОРВАННЫЙ КУПЛЕТ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaOpenAir::Venue;
    const double Range=PosadkaOpenAir::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.ConcertOrder;
    const bool AtStop=Range<=PosadkaOpenAir::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Tsarev=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Летняя эстрада    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Tsarev && Stopped ? TEXT("Tab    Передай руль Царёву"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить концерт"):TEXT("E    На сцену"),44,Top+81,18,Mint,453);
    if (Mode.bConcertMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Deal ? TEXT("Подтверди договорённость"):
            Saved.Passed ? TEXT("Куплет без фонограммы"):TEXT("С проверки звука")):
        B.Choice[47]==2 ? TEXT("Один микрофон. Ставка на зал."):TEXT("Утюг ждёт у второго микрофона."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить выбор"):TEXT("Сбросить выбор можно на стоянке")):
        !Tsarev ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Царёву.")):
        Stopped ? TEXT("I    Читка"):TEXT("Остановись у эстрады."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
