#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaSuiteRun.h"

void APosadkaHud::SuiteDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaSuite;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=60) return;
    const auto& V=Mode.Motel.Suite;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const float Y=Footer-(V.Now==P::Signal ? 120.f:96.f);
        const auto Accent=V.InRoom() ? Ice:Gold;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,Accent);
        if (V.Now==P::Desk)
        {
            Label(V.Utug ? TEXT("УТЮГ    /    Как Вика записала тебя в гостевой книге?"):
                TEXT("ЦАРЁВ    /    На какую фамилию бронь?"),Left+20,Y+22,19,Paper,785);
            Label(TEXT("1    Воронов        2    Соколов"),Left+20,Y+59,18,Accent,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(TEXT("СЕВЕР    /    Обе карты готовы. Где ночуем?"),Left+20,Y+22,19,Paper,785);
            Label(TEXT("1    Один люкс на двоих        2    Разные этажи"),Left+20,Y+59,18,Accent,785);
        }
        else if (V.Now==P::Signal)
        {
            Label(V.Pick==1 ? TEXT("УТЮГ    /    Постучи дважды, чтобы Царёв узнал тебя"):
                TEXT("УТЮГ    /    Отправь два коротких сигнала другу"),Left+20,Y+22,19,Paper,785);
            Label(V.Tapping ? TEXT("E    Ещё раз в зелёной зоне"):V.Miss ?
                TEXT("E    Повторить ритм"):TEXT("E    Первый удар"),Left+20,Y+56,18,V.OnBeat() ? Mint:Accent,363);
            constexpr float Scale=325.f;
            Box(Left+413,Y+53,369,6,Dim);
            Box(Left+413+float(V.Beat-V.Window)*Scale,Y+50,float(2*V.Window)*Scale,12,Mint);
            Box(Left+411+float(V.T)*Scale,Y+47,4,18,Gold);
            Label(V.Pick==1 ? TEXT("1    Прислушаться        2    Дать поспать"):
                TEXT("1    Перечитать        2    Ответить утром"),Left+20,Y+89,17,Paper,785);
        }
        else
        {
            const auto Cue=V.Say();
            if (V.Ready())
                Label(V.Helped ? TEXT("Утром друзья запишут вступление для трека."):
                    TEXT("Утром друзья проверят дату на афише."),Left+20,Y+22,19,Paper,785);
            else if (V.Knocking())
                Label(TEXT("[Два стука по изголовью]"),Left+20,Y+22,19,Dim,785);
            else
            {
                Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Vika ?
                    TEXT("ВИКА"):TEXT("ЦАРЁВ"),Left+20,Y+22,16,Accent,116);
                Label(UTF8_TO_TCHAR(Cue.Text),Left+145,Y+22,19,Paper,660);
            }
            if (V.Now==P::Review)
                Label(V.Ready() ? TEXT("E    К машине       1    Повторить ночь       Tab    Сменить номер"):
                    V.ReturnToChoice ? TEXT("После ответа    ·    Сменить номер"):
                    V.RepeatNight ? TEXT("После ответа    ·    Повторить ночь"):
                    TEXT("1    Повторить ночь       Tab    Сменить номер"),Left+20,Y+59,17,Mint,785);
            else Label(Cue.Silent ? TEXT("СООБЩЕНИЯ    /    403   ·   704"):V.InRoom() ? TEXT("НОМЕР 403"):
                TEXT("60    /    ДВА ЛЮКСА"),Left+20,Y+59,16,Dim,785);
        }
        Label(TEXT("R    С начала заселения       Backspace    Прервать"),Left+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,Left+20,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("60    /    ДВА ЛЮКСА"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+64,19,Gold,453);
        return;
    }
    const auto& O=Mode.SuiteOrder;
    const auto CarAt=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Guide=X::Guide(.01*CarAt.X,.01*CarAt.Y);
    const bool Here=X::Distance(.01*CarAt.X,.01*CarAt.Y)<=X::Radius,Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Гостиница «Север»    ·    %.1f м"),Guide.Metres),44,Top+51,20,Paper,453);
    Label(!Here ? (Guide.OnRoute ? TEXT("M    Карта    ·    Стрелка по маршруту"):TEXT("M    Карта    ·    Стрелка на цель")):
        !Stopped ? TEXT("Останови Читырку"):O.Active() ? TEXT("E    Продолжить в отеле"):
        TEXT("E    Войти вдвоём"),44,Top+81,18,Mint,453);
    Label(Mode.bSuiteMissing ? TEXT("Сцена недоступна. Вернись к читке."):
        O.Pick ? (O.Pick==1 ? TEXT("Номер 403 на двоих"):TEXT("Номера 403 и 704")):
        O.Seen==3 ? TEXT("Обе карты у друзей."):O.Active() ? TEXT("Нужна вторая карта."):
        TEXT("За первой картой идёт водитель."),44,Top+109,17,Mode.bSuiteMissing ? Gold:Paper,453);
    Label(!Stopped ? TEXT("Вход со стоянки на Советской"):
        O.Active() ? TEXT("Tab    Сменить водителя     Backspace    Сбросить"):TEXT("I    Читка       Tab    Сменить водителя"),
        44,Top+138,16,Dim,453);
    if (Here) return;
    const double DX=Guide.Ahead.X-.01*CarAt.X,DY=Guide.Ahead.Y-.01*CarAt.Y;
    const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Gold,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Gold,2.5f);
}
