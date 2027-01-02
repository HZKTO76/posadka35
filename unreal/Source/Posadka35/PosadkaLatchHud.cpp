#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaLatchRun.h"

void APosadkaHud::LatchDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaLatch::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=44) return;
    const auto& V=Mode.Motel.Knock;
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
        const float Y=Footer-(V.Now==Phase::Choose ? 165.f:V.Now==Phase::First ? 125.f:104.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):V.Signal() ? TEXT("СИГНАЛ"):TEXT("ВОРОТА"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Позвать соседей двумя стуками"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Выйти к Вайперу одному    ·    Риск драки"),X+20,Y+81,18,Amber,785);
            if (V.Evidence())
                Label(V.Fire ? TEXT("3    Включить запись пожара    ·    035"):
                    TEXT("3    Подвести соседку к окну выдачи"),X+20,Y+107,18,Mint,785);
            Label(V.Edited ? TEXT("E    Послушать копию без Дюши"):TEXT("E    Послушать весь дубль"),
                X+20,Y+(V.Evidence() ? 133:107),18,Paper,785);
        }
        else if (V.Now==Phase::Wait)
            Label(V.Assist ? TEXT("E    Стукнуть с Царёвым       1    Вернуться"):
                TEXT("E    Стукнуть       1    Вернуться"),X+20,Y+62,19,Mint,785);
        else if (V.Now==Phase::First)
        {
            Label(V.Assist ? TEXT("Царёв держит темп"):V.Early ? TEXT("Рано"):
                V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    Ещё раз в жёлтой зоне"),
                X+20,Y+56,19,V.Window() ? Amber:Paper,785);
            constexpr float Scale=780.f/.7f;
            Box(X+20,Y+85,780,8,Track);
            Box(X+20+.3f*Scale,Y+85,.4f*Scale,8,V.Assist ? Mint:Amber);
            Box(X+18+Scale*float(V.T),Y+79,4,20,Paper);
        }
        else if (V.Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Queued=V.Retry.Pending;
            Label(
                Queued==Action::Repeat ? TEXT("[E    Повторить]     1    Вернуться     2    Помощь без таймера"):
                Queued==Action::Change ? TEXT("E    Повторить     [1    Вернуться]     2    Помощь без таймера"):
                Queued==Action::Assist ? TEXT("E    Повторить     1    Вернуться     [2    Помощь без таймера]"):
                TEXT("E    Повторить     1    Вернуться     2    Помощь без таймера"),
                X+20,Y+62,18,Queued==Action::None ? Amber:Mint,785);
        }
        else if (V.Now==Phase::Warn)
            Label(V.T+1.e-6>=.8 ? TEXT("1    Отойти       E    Ввязаться в драку"):
                TEXT("1    Отойти"),X+20,Y+62,19,Amber,785);
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Забрать связку       1    Передумать"):TEXT("1    Передумать"),
                X+20,Y+62,19,Mint,785);
        else Label(V.Now==Phase::Replay ? TEXT("Запись у стены"):TEXT("44    /    ЧУЖИЕ КЛЮЧИ"),
            X+20,Y+62,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("44    /    ЧУЖИЕ КЛЮЧИ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaLatch::Road::Yard;
    const double Range=PosadkaLatch::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.LatchOrder;
    const bool AtStop=Range<=PosadkaLatch::Road::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Utug=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Ворота Мамы · Ворошилова    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Utug && Stopped ? TEXT("Tab    Передай руль Утюгу"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить разговор"):TEXT("E    К воротам"),44,Top+81,18,Mint,453);
    if (Mode.bLatchMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Called ? TEXT("Царёв услышал сигнал"):
            Saved.Pick==1 ? TEXT("Подай сигнал Царёву"):TEXT("Вайпер ждёт ответа")):
        B.ShortCut ? TEXT("В копии только Вайпер."):TEXT("В записи слышен и Дюша."),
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
