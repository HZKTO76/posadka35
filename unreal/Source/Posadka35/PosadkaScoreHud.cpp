#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaScoreRun.h"

void APosadkaHud::ScoreDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaScore;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=66) return;
    const auto& V=Mode.Motel.Score;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f),Y=Footer-119.f;
        const float X0=Left+20.f;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,V.Now==P::Sweep ? Mint:Gold);
        if (V.Now==P::Desk)
        {
            Label(TEXT("ВЕРСТАК     /     Улики"),X0,Y+20,18,Paper,740);
            Label(V.Seen&1 ? TEXT("1   Пропуск №17   (готово)"):TEXT("1   Рассмотреть пропуск"),X0,Y+54,19,V.Seen&1 ? Mint:Gold,365);
            Label(V.Seen&2 ? TEXT("2   Трещина у шва   (готово)"):TEXT("2   Подсветить рычаг"),X0+377,Y+54,19,V.Seen&2 ? Mint:Gold,390);
            Label(V.Missed ? TEXT("3    Попросить Антона придержать лампу"):
                V.Seen==3 ? TEXT("Tab    Вернуться к решению"):TEXT("На рычаге поймай блик кнопкой E"),
                X0,Y+88,17,Ice,785);
        }
        else if (V.Now==P::Sweep)
        {
            Label(TEXT("ПЕРЕНОСКА"),X0,Y+21,18,Paper,234);
            Label(V.Hit ? TEXT("У шва трещина"):V.Pressed ? TEXT("Мимо блика"):
                V.Assist ? TEXT("Антон держит лампу"):TEXT("E    Поймать блик"),
                X0+245,Y+21,18,V.Window() ? Mint:Gold,530);
            constexpr float Scale=156.f;
            const float Start=Left+37.f;
            Box(Start,Y+52,Scale*float(2*X::Seconds),4,Dim);
            Box(Start+Scale*float(V.Beat()-V.Margin),Y+47,Scale*float(2*V.Margin),14,V.Hit ? Ice:Mint);
            Box(Start-2+Scale*float(V.T),Y+42,4,24,Gold);
            Label(V.Assist || V.Pressed ? TEXT("Осмотри сварной шов"):TEXT("Нажми один раз на зелёной метке"),
                X0,Y+88,18,Paper,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(TEXT("УТЮГ     /     Что сказать другу?"),X0,Y+20,18,Paper,785);
            Label(TEXT("1   Позвонить Царёву       2   Дать Антону слово"),X0,Y+54,19,Gold,785);
            Label(TEXT("Tab    Ещё раз осмотреть улики"),X0,Y+88,17,Ice,785);
        }
        else if (V.Ready())
        {
            Label(V.Pick==1 ? TEXT("Царёв знает о плане"):TEXT("Слово Антону дано"),X0,Y+20,18,Paper,785);
            Label(TEXT("E    Подтвердить    /    К ночной сходке"),X0,Y+54,19,Mint,785);
            Label(TEXT("Tab    Изменить решение"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):Cue.Actor==X::Voice::Utug ?
                TEXT("УТЮГ"):TEXT("АНТОН"),X0,Y+24,16,Gold,100);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+107,Y+24,19,Paper,675);
            Label(V.Now==P::Miss ? (V.Seen&2 ? TEXT("Шов уже осмотрен"):
                TEXT("Повтори или попроси Антона помочь")):V.Now==P::Answer && V.Pick==1 ?
                TEXT("Звонок    /    Царёв"):TEXT("66    /    СТАРЫЕ СЧЁТЫ"),X0,Y+69,17,Mint,785);
        }
        Label(TEXT("R    Начать встречу заново       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("66    /    СТАРЫЕ СЧЁТЫ"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("Антон ждёт Утюга. Tab за рулём на стоянке"),44,Top+61,18,Paper,453);
        return;
    }
    const auto Bearing=[&](float Y,double Angle,FLinearColor Tint)
    {
        const FVector2D Origin(480,Y+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
        const auto Head=Origin+Dir*14.;
        Line(Origin-Dir*12.,Head,Tint,2.5f);
        for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Tint,2.5f);
    };
    const auto At=Mode.Car->GetActorLocation();
    const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
    const auto& O=Mode.ScoreOrder;
    if (IsValid(Mode.Walker))
    {
        const auto Where=Mode.Walker->GetActorLocation();
        if (Park && X::Distance(.01*Where.X,.01*Where.Y)<=4. && !O.Active())
        {
            Label(TEXT("Надпись на воротах"),44,Top+51,17,Dim,453);
            Label(TEXT("— Вы продоёте дисков?   — Нет, просто показываю."),44,Top+79,16,Paper,455);
        }
        else Label(TEXT("Антон ждёт в боксе на Каменной"),44,Top+64,19,Paper,453);
        Label(TEXT("Вернись за руль Читырки"),44,Top+114,18,Mint,453);
        return;
    }
    const auto F=Mode.Car->GetActorForwardVector();
    const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
    Label(FString::Printf(TEXT("Бокс Антона    ·    %.1f м"),G.Metres),44,Top+51,19,Paper,453);
    if (Park)
    {
        Label(!Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить разговор"):TEXT("E    Войти в бокс"),44,Top+81,18,Mint,453);
        Label(Mode.bScoreMissing ? TEXT("Сцена недоступна. Повтори вход."):
            TEXT("Антон просил приехать одному."),44,Top+109,17,Dim,453);
    }
    else
    {
        if (G.Reverse)
            Label(G.BackMetres<.15 ? FString(TEXT("Остановись перед поворотом")):
                FString::Printf(TEXT("Сдай назад    ·    %.1f м"),G.BackMetres),44,Top+81,18,Gold,453);
        else Label(G.OnRoute ? TEXT("M    Карта    ·    На Каменную"):TEXT("M    Карта    ·    Вернись на маршрут"),
            44,Top+81,18,Mint,453);
        Label(G.Reverse ? TEXT("Проверь, свободно ли сзади"):
            G.Metres<28. ? TEXT("Съезд на грунт. Сбавь скорость."):TEXT("Перед боксом есть карман."),
            44,Top+109,17,Dim,453);
        const auto Target=G.Ahead;
        const double DX=Target.X-.01*At.X,DY=Target.Y-.01*At.Y;
        if (DX*DX+DY*DY>.01) Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
    }
    Label(O.Active() ? TEXT("Backspace    На стоянке сбросить встречу"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
}
