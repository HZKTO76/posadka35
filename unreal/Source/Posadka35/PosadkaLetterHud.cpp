#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaLetterRun.h"

void APosadkaHud::LetterDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaMothersYard::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=42) return;
    const auto& V=Mode.Motel.Visit;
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
        const float Y=Footer-(V.Now==Phase::Choose ? 140.f:V.Fixing() ? 130.f:105.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):V.Fixing() ? TEXT("КАЛИТКА"):TEXT("ДВОР"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (V.Fixing())
        {
            Label(V.Now==Phase::Lift ? TEXT("1 / 2    Приподнять калитку"):TEXT("2 / 2    Вставить палец петли"),
                X+20,Y+56,18,Mint,449);
            Label(V.Hit ? TEXT("Готово"):V.Assist ? TEXT("E    Когда готов"):
                V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В жёлтой зоне"),
                X+491,Y+56,19,V.Window() && !V.Assist ? Amber:Paper,306);
            if (V.Assist)
                Label(TEXT("Без таймера    ·    Мама держит калитку"),X+20,Y+90,17,Dim,785);
            else
            {
                // Время принятого действия фиксируем до окончания жеста.
                const double Cue=V.CueTime(),End=Cue+1.1;
                const float Length=784.f,PPS=float(Length/End);
                Box(X+20,Y+86,Length,8,Track);
                Box(X+20+PPS*float(Cue-.25),Y+86,PPS*.60f,8,V.Hit ? Mint:Amber);
                const float Time=float(std::clamp(V.Hit ? V.Pressed:V.T,0.,End));
                Box(X+18+PPS*Time,Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Queued=V.Retry.Pending;
            Label(
                Queued==Action::Repeat ? TEXT("[E    Повторить]       2    С Мамой без таймера"):
                Queued==Action::Assist ? TEXT("E    Повторить       [2    С Мамой без таймера]"):
                TEXT("E    Повторить       2    С Мамой без таймера"),X+20,Y+63,18,Queued==Action::None ? Amber:Mint,785);
        }
        else if (V.Now==Phase::Choose)
        {
            for (int I=1;I<=V.Methods;++I)
                Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(V.Method(I))),
                    X+20,Y+52+(I-1)*27.f,18,Mint,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Завершить встречу       1    Передумать"):TEXT("1    Передумать"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("42    /    МАМ, ЭТО Я    ·    Двор Мамы"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Pick) Label(V.Pick==3 ? TEXT("Письмо из колонии"):V.Pick==2 ? TEXT("Вахта"):TEXT("Правда"),
            X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("42    /    МАМ, ЭТО Я"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaMothersYard::Road::Yard;
    const double Range=PosadkaMothersYard::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.LetterOrder;
    const bool AtStop=Range<=PosadkaMothersYard::Road::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Utug=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Двор Мамы · Ворошилова    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Utug && Stopped ? TEXT("Tab    Передай руль Утюгу"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить встречу"):TEXT("E    К калитке"),44,Top+81,18,Mint,453);
    if (Mode.bLetterMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick ? TEXT("Ответ Маме выбран"):
            Saved.Done==1 ? TEXT("Осталось вставить палец петли"):TEXT("Калитка исправна")):
        B.JointCall ? TEXT("Царёв обещал привезти друга домой."):TEXT("Утюг ответил Маме сам."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Backspace    Сбросить выбор"):
        !Utug ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Утюгу.")):
        Stopped ? TEXT("I    Читка"):TEXT("Остановись у калитки."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
