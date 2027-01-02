#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaAdvanceRun.h"

void APosadkaHud::AdvanceDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaAdvance::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=52) return;
    const auto& V=Mode.Motel.Fund;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const float X=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const bool Desk=V.Now==Phase::Bench,Choice=V.Now==Phase::Choose,Cue=V.Now==Phase::Tune;
        const float Y=Footer-(Desk || Choice || Cue ? 122.f:96.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("БОКС"),X+20,Y+22,16,Mint,116);
        Label(UTF8_TO_TCHAR(V.Line()),X+145,Y+22,19,Paper,660);
        if (Desk)
        {
            Label(TEXT("Tab    Сменить предмет        E    Осмотреть"),X+20,Y+56,18,Mint,785);
            Label(V.Seen==3 ? TEXT("1    Вернуться к решению"):
                V.Seen ? TEXT("Посмотри второй предмет."):TEXT("Осмотри сабвуфер и ящик перед решением."),
                X+20,Y+87,17,Paper,785);
        }
        else if (Cue)
        {
            const int Peak=V.Peak();
            Label(FString::Printf(TEXT("Вход %d    ·    %d дБ    /    цель от −9 до −3 дБ"),V.Gain,Peak),
                X+20,Y+53,17,Peak>0 ? Amber:Paper,496);
            Box(X+530,Y+50,250,6,Dim);
            Box(X+530+13*7,Y+47,42,12,Mint);
            Box(X+530+float(Peak+22)*7,Y+44,4,18,Amber);
            Label(TEXT("1 / 2 / 3    Усиление        E    Проба        Tab    Другой план"),X+20,Y+87,18,Mint,785);
        }
        else if (Choice)
        {
            Label(TEXT("1    Продать саб      2    Заложить ящик      E    К верстаку"),X+20,Y+56,18,Mint,785);
            Label(V.Source==PosadkaAdvance::Feed::None ? FString(UTF8_TO_TCHAR(V.Place())):
                FString(TEXT("3    Собрать аванс в эфире    ·    "))+UTF8_TO_TCHAR(V.Place()),X+20,Y+87,17,Paper,785);
        }
        else if (V.Now==Phase::Trial && V.T>=2.-1.e-6 && V.Gain!=V.Need())
            Label(V.NextGain ? FString::Printf(TEXT("Следующая проба    ·    вход %d       E после ответа"),V.NextGain):
                FString(TEXT("1 / 2 / 3    Выбрать вход для следующей пробы")),X+20,Y+59,18,Mint,785);
        else if (V.Now==Phase::Review)
            Label(V.Reconsider ? TEXT("1    Передумать    ·    Вернёмся к выбору после реплики"):
                V.Ready() ? TEXT("E    Подтвердить       1    Передумать"):TEXT("1    Передумать"),X+20,Y+59,18,Mint,785);
        else Label(TEXT("52    /    ШУМОВОЙ ПОРОГ"),X+20,Y+59,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("52    /    ШУМОВОЙ ПОРОГ"),44,Top+22,17,Mint,401);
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
    const auto RouteHint=PosadkaAdvance::Road::Guide(.01*P.X,.01*P.Y);
    const auto Goal=RouteHint.Ahead;
    const double Range=PosadkaAdvance::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.AdvanceOrder;
    const bool AtStop=Range<=PosadkaAdvance::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Гараж БПАН    ·    %.1f м"),RouteHint.Metres),44,Top+51,20,Paper,453);
    Label(!Mode.ChapterRole() ? TEXT("Tab    Передай руль Царёву на стоянке"):
        !AtStop ? (RouteHint.OnRoute ? TEXT("M    Карта    ·    Стрелка по маршруту"):TEXT("M    Карта    ·    Стрелка на цель")):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить в гараже"):TEXT("E    К верстаку"),44,Top+81,18,Mint,453);
    if (Mode.bAdvanceMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick==3 ? TEXT("Проверь эфир."):
            Saved.Seen==3 ? TEXT("Оба предмета осмотрены."):TEXT("Остался один предмет.")):
        B.CrewCredit() ? TEXT("Собери аванс для Виктории."):TEXT("Утюг помнит про титры."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить выбор"):TEXT("Сбросить выбор можно на стоянке")):
        Stopped ? TEXT("I    Читка       Tab    Сменить водителя"):TEXT("Остановись у гаража."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
