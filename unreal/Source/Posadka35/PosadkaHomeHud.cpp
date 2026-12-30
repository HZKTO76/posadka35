#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::HomeDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaHome::Phase;
    using PosadkaHome::Event;
    const auto& B=Mode.Chapters.Book;
    const auto& V=Mode.Motel.Home;
    const auto& Ride=Mode.ReturnRide;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    const auto Timing=[&](float X,float Y,float Length,double T,Event Cue)
    {
        const double End=.001*PosadkaHome::Foley::CueMs(Cue)+PosadkaHome::Radius;
        const float Zone=Length*float(2.*PosadkaHome::Radius/End);
        const float Tip=Length*float(std::clamp(T/End,0.,1.));
        Box(X,Y,Length,7,Track);
        Box(X+Length-Zone,Y,Zone,7,PosadkaHome::Lit(T,Cue) ? Amber:Mint);
        Box(X+Tip-2,Y-5,4,17,Paper);
    };
    if (V.Active())
    {
        const bool Plan=V.Now==Phase::Plan;
        const float X=(W-828.f)*.5f,Y=H-(Plan ? 180.f:139.f)-(Warn ? 26.f:0.f);
        Box(X,Y,828.f,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(UTF8_TO_TCHAR(V.Who()),X+20,Y+25,16,Mint,113);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,668);
        if (Plan)
        {
            Label(TEXT("1     Дать басом под окном Ромы"),X+20,Y+58,18,Mint,780);
            Label(TEXT("2     Вернуть соседке запасной ключ"),X+20,Y+85,18,Mint,780);
            if (V.Voice) Label(TEXT("3     Сверить запись с номером фургона"),X+20,Y+112,18,Amber,780);
        }
        else if (V.Now==Phase::Listen)
        {
            Label(V.Choice==1 ? TEXT("Отстучи бас"):V.Choice==2 ? TEXT("Позвони в дверь"):TEXT("Поймай паузу в записи"),
                X+20,Y+56,18,Mint,457);
            Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),X+562,Y+56,18,V.Window() ? Amber:Paper,238);
            Timing(X+20,Y+75,784,V.T,V.Cue());
        }
        else if (V.Now==Phase::Match)
            Label(TEXT("1     350                 2     035                 3     053"),X+20,Y+64,22,Amber,786);
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Повторить        1    Выбрать другой способ"),X+20,Y+64,19,Amber,786);
        else if (V.Now==Phase::Review)
            Label(TEXT("E    Договориться о работе        1    Пересмотреть решение"),X+20,Y+64,19,V.Confirm() ? Mint:Dim,786);
        else Label(TEXT("34    /    НЕ ГЛУШИ        ·        У Ромы"),X+20,Y+65,16,Dim,786);
        const float Footer=Y+(Plan ? 144.f:105.f);
        Label(TEXT("R    Сначала         Backspace    К машине"),X+20,Footer,16,Dim,786);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,786);
        return;
    }
    Box(26,Top,481,Warn ? 194.f:166.f,Ink);
    Label(TEXT("34    /    НЕ ГЛУШИ"),44,Top+22,17,Mint,368);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Amber,444);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+65,19,Amber,444);
        return;
    }
    if (Ride.Turning || Ride.Stalled)
    {
        const bool Lit=PosadkaHome::Lit(Ride.T,Event::Start);
        Label(Ride.Stalled ? TEXT("Заглохла. Утюг с Царёвым меняются?"):TEXT("Лови момент запуска"),44,Top+52,19,Paper,444);
        if (Ride.Turning)
        {
            Label(Lit ? TEXT("E    СЕЙЧАС"):TEXT("E    Завести в цветной зоне"),44,Top+81,19,Lit ? Amber:Mint,444);
            Timing(44,Top+103,441,Ride.T,Event::Start);
        }
        else Label(TEXT("E    Повторить     Tab    Отдать руль другу"),44,Top+86,18,Amber,444);
        Label(TEXT("Backspace    Отмена"),44,Top+138,16,Dim,444);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=Ride.Target(B);
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Range=Ride.Distance(B,.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaHome::Road::Radius;
    const FString Name=UTF8_TO_TCHAR(Ride.Name(B));
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),*Name,Range),44,Top+51,20,Paper,444);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
          !Mode.CanPassKey() ? TEXT("Останови Читырку"):
          Ride.Fired ? TEXT("E    Войти в подъезд"):TEXT("E    Забрать свою Читырку"),44,Top+81,18,Mint,444);
    Label(Ride.Fired ? TEXT("У окна лежат ключи. Верни синие Данку."):
        Ride.Ash(B) ? TEXT("После пожара машина осталась у калитки."):TEXT("Рома успел спасти машину из огня."),
        44,Top+109,17,Amber,444);
    Label(Ride.Fired ? TEXT("Tab    Смена на стоянке    ·    Backspace    Заново"):
        TEXT("Tab    Смена на стоянке    ·    I    Читка"),44,Top+138,16,Dim,444);
    if (AtStop) return;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Center(465,Top+23);
    const FVector2D Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Center+Dir*14.;
    Line(Center-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Center+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
