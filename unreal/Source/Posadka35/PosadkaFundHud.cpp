#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaFundGuide.h"

void APosadkaHud::FundDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaFund;
    if (Mode.Chapters.Book.Page!=59) return;
    const auto& V=Mode.Motel.Pool;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const bool Desk=V.Now==X::Phase::Bench,Choice=V.Now==X::Phase::Choose;
        const float Y=Footer-(Desk || Choice ? 122.f:96.f);
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,Mint);
        if (Desk || Choice)
        {
            Label(FString::Printf(TEXT("Расходы, тыс. $       Простой   %d       Сумка   %d       Антон   %d"),
                V.BusPaid ? -50:0,V.BagLost ? -50:0,V.LeftAnton ? -100:0),Left+20,Y+22,17,Dim,785);
            if (Desk)
            {
                Label(V.Item==1 ? TEXT("1    Касса        Tab    К ключу от клуба"):
                    TEXT("2    Ключ от клуба        Tab    К кассе"),Left+20,Y+55,19,Paper,785);
                Label(V.Seen & V.Item ? TEXT("E    Осмотреть ещё раз"):TEXT("E    Осмотреть"),
                    Left+20,Y+87,17,Mint,785);
            }
            else
            {
                Label(FString::Printf(TEXT("Остаток, тыс. $       1    На двоих   %d       2    Клуб   %d"),
                    V.Amount(1)/1000,V.Amount(2)/1000),Left+20,Y+55,18,Paper,785);
                Label(FString::Printf(TEXT("3    %s   %d тыс. $       Tab    К смете"),
                    V.Rally ? TEXT("Клуб со взносами"):TEXT("За взносами БПАН"),V.Amount(3)/1000),Left+20,Y+87,17,Mint,785);
            }
        }
        else
        {
            const auto Cue=V.Say();
            if (V.Ready())
                Label(FString::Printf(TEXT("В общаке останется %d тыс. $"),V.Amount()/1000),Left+20,Y+22,19,Paper,785);
            else
            {
                Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Roma ?
                    TEXT("РОМА"):TEXT("ЦАРЁВ"),Left+20,Y+22,16,Mint,116);
                Label(UTF8_TO_TCHAR(Cue.Text),Left+145,Y+22,19,Paper,660);
            }
            Label(V.Ready() ? TEXT("E    Подтвердить       1    Передумать"):
                V.Reconsider ? TEXT("К выбору после ответа"):
                V.Now==X::Phase::Review ? TEXT("1    Передумать"):TEXT("59    /    ОБЩАК"),
                Left+20,Y+59,17,V.Now==X::Phase::Review ? Mint:Dim,785);
        }
        Label(TEXT("R    Сначала       Backspace    К машине"),Left+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,Left+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("59    /    ОБЩАК"),44,Top+22,17,Mint,401);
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
    const auto& O=Mode.FundOrder;
    const auto& S=Mode.FundSignal;
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=O.Trip ? X::Stadium:X::Venue;
    const auto Guide=X::Road::Guide(O,.01*P.X,.01*P.Y);
    const double DX=Guide.Ahead.X-.01*P.X,DY=Guide.Ahead.Y-.01*P.Y;
    const double Range=std::hypot(Goal.X-.01*P.X,Goal.Y-.01*P.Y);
    const bool Here=Range<=(O.Trip ? X::MeetRadius:X::Radius);
    const bool Stopped=Mode.CanPassKey();
    const bool Partner=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),O.Trip ? TEXT("Стадион"):TEXT("Гараж БПАН"),Guide.Metres),
        44,Top+51,20,Paper,453);
    if (O.Trip && Here && Stopped && Partner && S.Live)
    {
        const auto Beat=S.Beat(O.Signals);
        const float Scale=420.f/float(Beat+.4);
        Label(FString::Printf(TEXT("Взнос %d / 3      Нажми %d в зелёной зоне"),O.Signals+1,S.Button(O.Signals)),
            44,Top+81,18,S.OnBeat(O.Signals) ? Mint:Paper,453);
        Box(44,Top+105,420,6,Dim);
        Box(44+float(Beat-S.Window)*Scale,Top+102,float(2*S.Window)*Scale,12,Mint);
        Box(44+float(S.Time)*Scale-2,Top+99,4,18,Amber);
    }
    else
    {
        Label(O.Trip && !Partner ? TEXT("Tab    Передай руль Утюгу на стоянке"):
            !O.Trip && !Mode.ChapterRole() ? TEXT("Tab    Передай руль Царёву на стоянке"):
            !Here ? (Guide.OnRoute ? TEXT("M    Карта    ·    Стрелка по маршруту"):TEXT("M    Карта    ·    Стрелка на цель")):!Stopped ? TEXT("Останови Читырку"):
            O.Trip ? (S.Miss ? TEXT("E    Повторить сигнал"):TEXT("E    Начать перекличку")):
            O.Active() ? TEXT("E    Продолжить в гараже"):TEXT("E    Разделить выручку"),44,Top+81,18,Mint,453);
        if (O.Trip)
            Label(FString::Printf(TEXT("Собрано    %d / 3    ·    По 150 тыс. $"),O.Signals),44,Top+109,17,Paper,453);
        else Label(Mode.bFundMissing ? TEXT("Сцена недоступна. Можно сбросить выбор."):
            O.Rally ? TEXT("БПАН собрал 450 тыс. $ на клуб."):TEXT("Сверь расходы вместе с Утюгом."),
            44,Top+109,17,Mode.bFundMissing ? Amber:Paper,453);
    }
    Label(!Stopped ? TEXT("Решения доступны на стоянке"):
        O.Trip ? TEXT("Backspace    Отказаться от сбора"):
        O.Active() ? TEXT("Backspace    Сбросить выбор"):TEXT("I    Читка       Tab    Сменить водителя"),
        44,Top+138,16,Dim,453);
    if (Here) return;
    const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
