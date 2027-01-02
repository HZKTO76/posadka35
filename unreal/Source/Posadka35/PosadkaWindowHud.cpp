#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWindowRun.h"

void APosadkaHud::WindowDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaWindow::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=50) return;
    const auto& V=Mode.Motel.Window;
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
        const bool Scan=V.Now==Phase::Scan,Choice=V.Now==Phase::Choose;
        const float Y=Footer-(Scan || Choice ? 122.f:96.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("КАФЕ"),X+20,Y+22,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+22,19,Paper,671);
        if (Scan)
        {
            Label(!V.Moving() ? TEXT("1    Выше       2    Ниже       3    Корешок"):
                V.VerifyRow ? TEXT("1 / 2 / 3    Отменить сверку"):TEXT("Рамка движется"),X+20,Y+56,18,Mint,461);
            if (!V.Moving())
            {
                Label(FString::Printf(TEXT("ДК %02d    ·    %s"),V.Number(V.Row),
                    V.Row==2 ? TEXT("35 000"):TEXT("3 500 000")),X+501,Y+56,18,Amber,290);
                Label(TEXT("E    Сверить"),X+20,Y+87,18,Paper,256);
            }
            else Label(V.VerifyRow ? TEXT("Сверю после сдвига"):TEXT("E    После сдвига"),X+501,Y+56,18,Amber,290);
            if (V.Assisted)
                Label(FString::Printf(TEXT("На корешке    ·    ДК %02d"),V.TicketNo()),X+385,Y+87,17,Mint,410);
        }
        else if (V.Now==Phase::Wrong)
            Label(V.ShowTicket ? TEXT("3    Отменить повтор"):TEXT("3    Повторить номер"),X+20,Y+59,18,Mint,785);
        else if (Choice)
        {
            Label(TEXT("1    Спросить о ведомости       2    Обвинить Утюга"),X+20,Y+56,18,Mint,785);
            Label(TEXT("3    Предложить эфир       E    Снова выслушать Вику"),X+20,Y+87,18,Paper,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    В ДК       1    Передумать"):
                V.Reconsider ? TEXT("[1    Передумать]"):TEXT("1    Передумать"),X+20,Y+59,18,Mint,785);
        else if (V.Now==Phase::Ticket)
            Label(FString::Printf(TEXT("Корешок БПАН    ·    ДК %02d    ·    35 000"),V.TicketNo()),X+20,Y+59,18,Amber,785);
        else Label(TEXT("50    /    РУБЕЖ"),X+20,Y+59,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("50    /    РУБЕЖ"),44,Top+22,17,Mint,401);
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
    const auto RouteHint=PosadkaWindow::Road::Guide(.01*P.X,.01*P.Y);
    const auto Goal=RouteHint.Ahead;
    const double Range=PosadkaWindow::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.WindowOrder;
    const bool AtStop=Range<=PosadkaWindow::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Tsarev=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Кафе у банка    ·    %.1f м"),RouteHint.Metres),44,Top+51,20,Paper,453);
    Label(!Tsarev && Stopped ? TEXT("Tab    Передай руль Царёву"):
        !AtStop ? (RouteHint.OnRoute ? TEXT("M    Карта    ·    Стрелка по маршруту"):TEXT("M    Карта    ·    Стрелка на цель")):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить разговор"):TEXT("E    К столику"),44,Top+81,18,Mint,453);
    if (Mode.bWindowMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick ? TEXT("Проверь решение перед выездом"):
            TEXT("Суммы сверены. Вика ждёт ответа.")):
        B.Choice[49]==2 ? TEXT("Подпись Утюга. Ты впервые видишь лист."):
            B.Extra(49) ? TEXT("В эфире назвали обоих."):TEXT("У вас второй экземпляр договора."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить выбор"):TEXT("Сбросить выбор можно на стоянке")):
        !Tsarev ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Царёву.")):
        Stopped ? TEXT("I    Читка"):TEXT("Остановись у кафе."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
