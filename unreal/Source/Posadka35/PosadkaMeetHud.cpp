#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaMeetRun.h"

void APosadkaHud::MeetDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaMeet;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=67) return;
    const auto& V=Mode.Motel.Meet;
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
        Box(Left,Y,4,H-Y-12,V.Now==P::Dial ? Mint:Gold);
        if (V.Now==P::Dial)
        {
            const auto Tone=V.Window() ? Mint:Gold;
            const auto Depth=FString::Printf(TEXT("Ход кузова    %.1f мм"),V.DropMm());
            Label(Depth,X0,Y+17,19,Tone,295);
            Label(!V.Still() ? TEXT("Подожди, пока кузов остановится"):
                V.Window() ? TEXT("Можно фиксировать результат"):
                V.Target>50 ? TEXT("Перебор. Подними кузов"):TEXT("Цель    45–50 мм ниже старта"),
                X0+315,Y+17,17,Paper,464);
            constexpr float Scale=13.f;
            const float Start=Left+54.f;
            Box(Start,Y+48,55*Scale,4,Dim);
            Box(Start+45*Scale,Y+44,5*Scale,12,Mint);
            Box(Start+float(V.DropMm())*Scale-2,Y+40,4,20,Paper);
            Label(TEXT("1    Ниже       2    Выше       E    Замер       Tab    Снять заявку"),
                X0,Y+66,17,Gold,785);
            Label(V.Missed ? TEXT("3    Бпанчик подскажет настройку"):TEXT("Один щелчок клапана меняет ход на 5 мм"),
                X0,Y+91,16,Dim,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(TEXT("УТЮГ    /    У соперников лопнул кронштейн"),X0,Y+13,17,Paper,785);
            Label(TEXT("1    Отдать запасной"),X0,Y+39,17,Gold,342);
            Label(V.Measured ? TEXT("2    Забрать приз"):TEXT("Для приза нужен замер"),X0+366,Y+39,17,V.Measured ? Gold:Dim,409);
            Label(V.Lift ? TEXT("3    В бокс Мамы"):TEXT("Бокс недоступен"),X0,Y+66,17,V.Lift ? Gold:Dim,338);
            Label(TEXT("Tab    Вернуться на замер"),X0+366,Y+66,17,Ice,409);
            if (!V.Lift && *Mode.Chapters.Book.Recall()) Label(UTF8_TO_TCHAR(Mode.Chapters.Book.Recall()),X0,Y+93,14,Dim,785);
        }
        else if (V.Ready())
        {
            Label(V.Pick==1 ? TEXT("Соперники вернулись в строй"):V.Pick==2 ?
                TEXT("Приз у Утюга"):TEXT("Соперники успели на показ из бокса Мамы"),X0,Y+20,18,Paper,785);
            Label(TEXT("E    Подтвердить    /    К Царёву в студию"),X0,Y+54,19,Mint,785);
            Label(TEXT("Tab    Изменить решение"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Actor==X::Voice::Engineer ? TEXT("СУДЬЯ"):Cue.Actor==X::Voice::Utug ?
                TEXT("УТЮГ"):TEXT("БПАНЧИК"),X0,Y+24,16,Gold,124);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+130,Y+24,19,Paper,648);
            Label(V.Now==P::Miss ? (V.Hasty ? TEXT("Чат эфира    /    «И так сойдёт» тут не пройдёт"):
                TEXT("Повтори замер или попроси Бпанчика помочь")):
                V.Now==P::Kin ? TEXT("Эфир продолжается"):TEXT("67    /    НИЖЕ НЕКУДА"),X0,Y+69,17,Mint,785);
        }
        Label(TEXT("R    Начать встречу заново       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:167.f,Ink);
    Label(TEXT("67    /    НИЖЕ НЕКУДА"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("На показ едет Утюг. Tab на стоянке"),44,Top+61,18,Paper,453);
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
    const auto& O=Mode.MeetOrder;
    if (IsValid(Mode.Walker))
    {
        Label(TEXT("К замеру допускают только с машиной"),44,Top+64,18,Paper,453);
        Label(TEXT("Вернись за руль Читырки"),44,Top+114,18,Mint,453);
        return;
    }
    const auto F=Mode.Car->GetActorForwardVector();
    const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
    Label(FString::Printf(TEXT("Сходка на Ворошилова    ·    %.1f м"),G.Metres),44,Top+51,19,Paper,453);
    if (Park)
    {
        Label(!Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться на показ"):TEXT("E    Заявить Читырку"),44,Top+81,18,Mint,453);
        Label(Mode.bMeetMissing ? TEXT("Сцена недоступна. Повтори вход."):
            TEXT("На площадке выдадут пульт."),44,Top+109,17,Dim,453);
    }
    else
    {
        Label(G.OnRoute ? TEXT("M    Карта    ·    На Ворошилова"):TEXT("M    Карта    ·    Вернись на маршрут"),
            44,Top+81,18,Mint,453);
        const bool Start=std::hypot(.01*At.X-X::Route[0].X,.01*At.Y-X::Route[0].Y)<4.;
        Label(G.Metres<84. ? TEXT("Пониженный съезд. Сбавь скорость."):
            Start ? TEXT("На старте развернись вправо."):TEXT("Держись маршрута до сходки."),
            44,Top+109,17,Dim,453);
        const auto Target=G.Ahead;
        const double DX=Target.X-.01*At.X,DY=Target.Y-.01*At.Y;
        if (DX*DX+DY*DY>.01) Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
    }
    Label(O.Active() ? TEXT("Backspace    На стоянке сбросить встречу"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
}
