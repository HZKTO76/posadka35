#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaSpareRun.h"

void APosadkaHud::SpareDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaSpare::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=45) return;
    const auto& V=Mode.Motel.Change;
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
        const bool Catch=V.Now==Phase::Roll && !V.Marked && !V.Assist;
        const float Y=Footer-(V.Now==Phase::Choose ? 109.f+(int(V.Share)+int(V.Recorded()))*27.f:
            V.Now==Phase::Table || Catch ? 127.f:104.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):V.Now==Phase::Roll ? TEXT("ЗАПИСЬ"):TEXT("БОКС"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,V.Wrong ? Amber:Paper,671);
        if (V.Now==Phase::Table)
        {
            // Назначение ключей раскрывают осмотр и реплики, не меню выбора.
            Label(TEXT("1    Синяя бирка       2    Красная бирка       3    Монета"),X+20,Y+57,18,Mint,785);
            if (V.Item)
                Label(FString::Printf(TEXT("Выбрано    %d       E    Передать Маме"),V.Item),X+20,Y+87,18,Paper,785);
            else Label(TEXT("Осмотри один из предметов"),X+20,Y+87,18,Dim,785);
        }
        else if (V.Now==Phase::Offer)
            Label(TEXT("1    Раскрутить пятак       2    Обойтись без записи"),X+20,Y+62,18,Mint,785);
        else if (Catch)
        {
            Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    Поставить метку в жёлтой зоне"),
                X+20,Y+56,19,V.Window() ? Amber:Paper,785);
            constexpr double Start=PosadkaSpare::Take::Hit-.2,End=PosadkaSpare::Take::Hit+.2;
            constexpr float Scale=float(780./End);
            Box(X+20,Y+85,780,8,Track);
            Box(X+20+float(Start)*Scale,Y+85,float(End-Start)*Scale,8,Amber);
            Box(X+18+Scale*float(V.T),Y+79,4,20,Paper);
        }
        else if (V.Now==Phase::Roll)
            Label(V.Marked ? TEXT("Метка поставлена"):TEXT("Записывает Царёв"),X+20,Y+62,19,Mint,785);
        else if (V.Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Queued=V.Retry.Pending;
            Label(
                Queued==Action::Repeat ? TEXT("[E    Повторить]     1    Без записи     2    Доверить Царёву без таймера"):
                Queued==Action::Change ? TEXT("E    Повторить     [1    Без записи]     2    Доверить Царёву без таймера"):
                Queued==Action::Assist ? TEXT("E    Повторить     1    Без записи     [2    Доверить Царёву без таймера]"):
                TEXT("E    Повторить     1    Без записи     2    Доверить Царёву без таймера"),
                X+20,Y+62,18,Queued==Action::None ? Amber:Mint,785);
        }
        else if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Вручить Царёву"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Убрать в бардачок Читырки"),X+20,Y+82,18,Mint,785);
            if (V.Share) Label(TEXT("3    Оставить дежурному БПАН за двумя подписями"),X+20,Y+109,18,Mint,785);
            if (V.Recorded()) Label(TEXT("E    Послушать «Сдачу»"),X+20,Y+(V.Share ? 136:109),18,Paper,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    К Дюше       1    Передумать"):TEXT("1    Передумать"),
                X+20,Y+62,19,Mint,785);
        else Label(V.Now==Phase::Listen ? TEXT("«Сдача»    /    Прослушивание"):TEXT("45    /    СДАЧА МЕЛОЧЬЮ"),
            X+20,Y+62,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("45    /    СДАЧА МЕЛОЧЬЮ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaSpare::Road::Yard;
    const double Range=PosadkaSpare::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.SpareOrder;
    const bool AtStop=Range<=PosadkaSpare::Road::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Utug=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Стол у бокса · Ворошилова    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Utug && Stopped ? TEXT("Tab    Передай руль Утюгу"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить у стола"):TEXT("E    К столу"),44,Top+81,18,Mint,453);
    if (Mode.bSpareMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick ? TEXT("Осталось подтвердить выбор"):
            Saved.Step==1 ? TEXT("Царёв приготовил диктофон"):
            Saved.Item ? TEXT("Вещи на столе"):TEXT("Запасной ключ у Утюга")):
        B.Choice[44]==2 ? TEXT("После драки замок придётся сменить."):TEXT("Маме пора открывать смену."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Backspace    Сбросить выбор"):
        !Utug ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Утюгу.")):
        Stopped ? TEXT("I    Читка"):TEXT("Остановись у бокса."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
