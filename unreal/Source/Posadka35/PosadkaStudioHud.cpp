#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaStudioRun.h"

void APosadkaHud::StudioDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaStudio::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=51) return;
    const auto& V=Mode.Motel.Studio;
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
        const bool Desk=V.Now==Phase::Desk,Choice=V.Now==Phase::Choose,Cue=V.Now==Phase::Cue;
        const float Y=Footer-(Desk || Choice || Cue ? 122.f:96.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("ПУЛЬТ"),X+20,Y+22,16,Mint,116);
        Label(UTF8_TO_TCHAR(V.Line()),X+145,Y+22,19,Paper,660);
        if (Desk)
        {
            Label(V.NextChannel==Phase::Listen ? TEXT("Tab    Передать наушники        [E    Прослушать канал]"):
                V.NextChannel==Phase::Cue ? TEXT("Tab    Передать наушники        Затем свести по сигналу"):
                V.NextChannel==Phase::Mix ? TEXT("Tab    Передать наушники        Дальше сведёт Виктория"):
                V.Passing() && V.TransferFrom==V.Friend ? TEXT("Tab    Передать наушники        Вернуть после передачи"):
                TEXT("Tab    Передать наушники        E    Прослушать канал"),X+20,Y+56,18,Mint,785);
            Label(V.Heard==3 ? TEXT("1    Свести по сигналу        2    Попросить Викторию"):
                V.Heard==0 ? TEXT("Послушай обе дорожки. Начать можно с любой."):
                (V.Heard&V.Bit()) ? TEXT("Переключись на второй канал."):TEXT("Осталась эта дорожка."),
                X+20,Y+87,17,Paper,785);
        }
        else if (V.Now==Phase::Listen)
            Label(V.PassPhones ? TEXT("Tab    Отменить передачу"):TEXT("Tab    Отдать наушники после реплики"),
                X+20,Y+59,18,Mint,785);
        else if (V.Now==Phase::Miss)
            Label(V.Again==Phase::Cue ? TEXT("[1    Повтор]       2    Виктория"):
                V.Again==Phase::Mix ? TEXT("1    Повтор       [2    Виктория]"):TEXT("1    Повтор       2    Виктория"),
                X+20,Y+59,18,Amber,785);
        else if (Cue)
        {
            const float Left=X+20,Scale=260.f;
            Box(Left,Y+55,3*Scale,6,Dim);
            Box(Left+Scale*float(2.-V.Width()),Y+52,2*Scale*float(V.Width()),12,Mint);
            Box(Left+Scale*float(V.T)-2,Y+47,4,22,Amber);
            Label(V.InRange(V.T) ? TEXT("E    Сейчас!"):TEXT("E    Когда бегунок войдёт в зелёную зону"),
                X+20,Y+87,18,Paper,785);
        }
        else if (Choice)
        {
            Label(TEXT("1    Весь БПАН    2    Только Царёв    E    Ещё раз    Tab    К пульту"),X+20,Y+56,18,Mint,785);
            Label(V.Apology() ? TEXT("3    Извиниться в эфире и назвать всю команду"):
                TEXT("Сольные титры оставят тебя без дорожки гаража."),X+20,Y+87,17,Paper,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Подтвердить       1    Передумать"):
                V.Reconsider ? TEXT("[1    Передумать]"):TEXT("1    Передумать"),X+20,Y+59,18,Mint,785);
        else Label(TEXT("51    /    ДОЛЯ ЗА РАБОТУ"),X+20,Y+59,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("51    /    ДОЛЯ ЗА РАБОТУ"),44,Top+22,17,Mint,401);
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
    const auto RouteHint=PosadkaStudio::Road::Guide(.01*P.X,.01*P.Y);
    const auto Goal=RouteHint.Ahead;
    const auto Start=PosadkaStudio::Road::Route[0];
    const bool Reverse=RouteHint.OnRoute && std::hypot(Start.X-.01*P.X,Start.Y-.01*P.Y)<6. &&
        F.X*(Goal.X-.01*P.X)+F.Y*(Goal.Y-.01*P.Y)<-6.;
    const double Range=PosadkaStudio::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.StudioOrder;
    const bool AtStop=Range<=PosadkaStudio::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Радиорубка ДК    ·    %.1f м"),RouteHint.Metres),44,Top+51,20,Paper,453);
    Label(Reverse ? TEXT("ДК позади. Развернись у кафе.    M    Карта"):
        !AtStop ? (RouteHint.OnRoute ? TEXT("M    Карта    ·    Стрелка по маршруту"):TEXT("M    Карта    ·    Стрелка на цель")):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Вернуться к пульту"):TEXT("E    В радиорубку"),44,Top+81,18,Mint,453);
    if (Mode.bStudioMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Mixed ? TEXT("Мешап готов. Проверь титры."):
            Saved.Heard==3 ? TEXT("Оба канала прослушаны."):TEXT("Одна дорожка прослушана.")):
        B.Choice[50]==2 ? TEXT("С самого кафе Утюг молчит."):
            B.Extra(50) ? TEXT("Двор ждёт обещанный эфир."):TEXT("У Виктории два джингла."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить выбор"):TEXT("Сбросить выбор можно на стоянке")):
        Stopped ? TEXT("I    Читка       Tab    Сменить водителя"):TEXT("Остановись у ДК."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
