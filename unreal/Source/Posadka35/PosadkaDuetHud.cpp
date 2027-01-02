#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaDuetTiming.h"

void APosadkaHud::DuetDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaDuet::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=41) return;
    const auto& V=Mode.Motel.Showcase;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const bool Utug=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const bool Choose=V.Now==Phase::Choose,Start=V.Now==Phase::Start;
        const float X=(W-828.f)*.5f;
        const float Y=H-(Choose ? 176.f:Start || V.Now==Phase::Call ? 166.f:141.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):V.Now==Phase::Call ? TEXT("ЗВОНОК"):TEXT("ДК"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (Choose)
        {
            for (int I=1;I<=V.Methods;++I)
                Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(V.Method(I))),
                    X+20,Y+52+(I-1)*27.f,18,Mint,785);
        }
        else if (Start)
        {
            Label(FString::Printf(TEXT("Сигнал    %d / 3"),std::min(3,V.Hits+1)),X+20,Y+56,18,Mint,252);
            if (V.Assist)
            {
                Label(V.Hits==3 ? TEXT("Сигналы приняты"):TEXT("E    Когда готов"),X+491,Y+56,19,Mint,306);
                Label(Utug ? TEXT("Без таймера    ·    Царёв помогает"):TEXT("Без таймера    ·    Утюг помогает"),
                    X+20,Y+90,17,Dim,785);
            }
            else
            {
                Label(V.Hits==3 ? TEXT("Сигналы приняты"):V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),
                    X+491,Y+56,19,V.Window() ? Amber:Paper,306);
                constexpr float Duration=(PosadkaDuet::Foley::CueMs(2)+300)*.001f;
                constexpr float Length=784.f,PPS=Length/Duration;
                Box(X+20,Y+86,Length,8,Track);
                for (int I=0;I<3;++I)
                {
                    const float Left=X+20+PPS*((PosadkaDuet::Foley::CueMs(I)-200)*.001f);
                    const bool Sent=I<V.Hits;
                    Box(Left,Y+(Sent ? 88:86),PPS*.5f,Sent ? 4:8,Sent ? Mint:I==V.Hits ? Amber:Dim);
                }
                Box(X+18+PPS*float(std::clamp(V.T,0.,double(Duration))),Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Queued=V.Retry.Pending;
            Label(
                Queued==Action::Repeat ? TEXT("[E    Повторить]       2    Вдвоём без таймера       1    Другой способ"):
                Queued==Action::Assist ? TEXT("E    Повторить       [2    Вдвоём без таймера]       1    Другой способ"):
                Queued==Action::Change ? TEXT("E    Повторить       2    Вдвоём без таймера       [1    Другой способ]"):
                TEXT("E    Повторить       2    Вдвоём без таймера       1    Другой способ"),X+20,Y+63,18,Queued==Action::None ? Amber:Mint,785);
        }
        else if (V.Now==Phase::Call && V.T+1.e-6>=3.2)
        {
            Label(TEXT("1    Ответить Маме вдвоём"),X+20,Y+56,18,Mint,785);
            Label(TEXT("2    Дать Утюгу ответить самому"),X+20,Y+86,18,Mint,785);
        }
        else if (V.Now==Phase::Call)
            Label(TEXT("Входящий звонок    ·    Мама"),X+20,Y+68,18,Mint,785);
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Завершить встречу       1    Другой способ"):TEXT("1    Другой способ"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("41    /    БЕЗ АВТОРСКИХ    ·    ДК"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        Label(V.Edit ? (V.Edit==2 ? TEXT("Ответит Утюг"):TEXT("Ответят вдвоём")):
            B.MaskedVoices ? TEXT("Голоса клиентов скрыты"):
            Utug ? TEXT("Ведёт Утюг"):TEXT("Ведёт Царёв"),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("41    /    БЕЗ АВТОРСКИХ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaDuet::Road::DK;
    const double Range=PosadkaDuet::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaDuet::Road::Radius,Resume=Mode.DuetOrder.Active();
    Label(FString::Printf(TEXT("ДК · Без авторских    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить встречу"):TEXT("E    Войти в ДК"),44,Top+81,18,Mint,453);
    const auto& Saved=Mode.DuetOrder;
    if (Mode.bDuetMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна. I    Читка"),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Edit ? TEXT("Ответ Маме выбран"):Saved.Passed ?
            (Saved.Pick==1 ? TEXT("Встреча в фойе"):TEXT("Сигналы приняты")):
            TEXT("План встречи сохранён")):
        B.MaskedVoices ? TEXT("Голоса клиентов скрыты"):
        B.Choice[37]==2 ? TEXT("Оба чека у Утюга"):
        B.Extra(40) || (B.First(38) && B.Choice[40]==2) ? TEXT("Оттиск с весов у Царёва"):
        TEXT("Три записи Халифакса у друзей"),44,Top+109,17,Amber,453);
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
