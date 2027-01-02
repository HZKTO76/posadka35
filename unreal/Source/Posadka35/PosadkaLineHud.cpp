#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaLineRun.h"

void APosadkaHud::LineDirection(const APosadkaMode& Mode,float Top)
{
    namespace X=PosadkaLine;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=81) return;
    const auto& V=Mode.LineRun;
    const auto& O=Mode.LineOrder;
    const auto& C=Mode.Pursuit;
    const auto Ink=FLinearColor::FromSRGBColor(FColor(11,23,32));
    const auto Paper=FLinearColor::FromSRGBColor(FColor(255,250,241));
    const auto Mint=FLinearColor::FromSRGBColor(FColor(128,229,197));
    const auto Gold=FLinearColor::FromSRGBColor(FColor(255,198,114));
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    Box(26,Top,512,Warn ? 216:188,Ink);
    Box(26,Top,4,Warn ? 216:188,C.Stars ? Gold:Mint);
    Label(TEXT("81    /    ДО ГРАНИЦЫ РАЙОНА"),44,Top+20,17,Mint,393);
    if (Warn) Label(Mode.ChapterWarning,44,Top+196,15,Gold,470);
    if (!IsValid(Mode.Car) || Mode.Walker || Mode.Variant!=PosadkaLineup::Torp || Mode.Car->TyreState().Overturned)
    {
        Label(!Mode.Walker && Mode.Variant!=PosadkaLineup::Torp ? TEXT("G    В гараже выбери Читырку"):TEXT("Вернись за руль Читырки"),44,Top+56,18,Paper,461);return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const X::Node At{.01*P.X,.01*P.Y};
    const auto H=X::Directions(V,O,At);
    const bool Park=Mode.AtRestForKey(),Free=X::Clear(C.Stars,C.InSight,C.Lost);
    const bool Near=X::Gap(At,V.Target(O))<=X::Radius;
    const bool Pending=V.Pending(O);
    const auto Place=!O.Active() || Pending ? (O.Past() ? TEXT("Точка возврата"):TEXT("ДК на Энергетиков")):
        O.Past() ? TEXT("Окраина"):!V.Turned ? TEXT("Поворот"):
        O.Pick==1 ? TEXT("Пост №3"):O.Pick==2 ? TEXT("Двор"):TEXT("Гаражи");
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),Place,H.Metres),44,Top+49,19,Paper,466);
    const auto Options=B.OptionsNow().Count()==3 ?
        TEXT("1  Объездная     2  Дворы     3  Боксы"):TEXT("1  Объездная     2  Дворы");
    FString Hint;
    const auto Hide=C.InSight ? TEXT("Тебя видят. Уйди за угол"):TEXT("Нужно две секунды вне поля зрения");
    if (O.Active() && (Mode.Story.Lead==PosadkaStory::Hero::Utyug)!=O.Partner)
        Hint=O.Partner ? TEXT("Остановись и передай руль Утюгу    Tab"):TEXT("Остановись и передай руль Царёву    Tab");
    else if (!O.Active() || Pending)
        Hint=C.Stars ? TEXT("Сначала уйди от погони"):!Near ? TEXT("M    Найди точку на карте"):
             !Park ? TEXT("Остановись у метки"):Pending ? TEXT("E    Возобновить поездку"):Options;
    else if (O.Result==X::Pass::Layby)
        Hint=!Free ? Hide:!Park ? TEXT("Найди укрытие и остановись"):TEXT("Tab    Сменить водителя");
    else if (O.Through())
        Hint=C.Stars ? TEXT("Оторвись. Не веди патруль к Бате"):
             !Near || !Park ? TEXT("Остановись у метки на окраине"):
             V.Answered ? TEXT("E    К кафе. Дальше за Утюга"):
             V.Speaking() ? TEXT("Оставайся на месте"):TEXT("E    Ответить Бате");
    else if (!V.Turned && O.Closed) Hint=TEXT("Пост закрыт. Вернись на объездную");
    else if (!V.Turned) Hint=O.Started ? TEXT("Вернись на выбранный путь"):Options;
    else if (O.Pick==1)
        Hint=V.Shortcut(B) ? FString::Printf(TEXT("До перекрытия поста    %.1f с"),X::Deadline-V.Elapsed):
            FString(TEXT("До 30 км/ч. Смена руля в укрытии"));
    else if (O.Pick==2)
        Hint=FString::Printf(TEXT("Бугор до %d км/ч. Тише ехать безопаснее"),X::Pace(B,Mode.Car->Ride.Clearance()));
    else if (!Near) Hint=TEXT("Остановись у бокса вне видимости");
    else if (!Free) Hint=Hide;
    else if (!Park) Hint=TEXT("Останови Читырку");
    else if (V.Window(B)) Hint=B.FatherRow() ? TEXT("E    Третий стук. Сейчас!"):TEXT("E    Дай второй короткий!");
    else if (V.Tap>=0.) Hint=TEXT("Дождись паузы…");
    else Hint=B.FatherRow() ? TEXT("E    Слушать стук за воротами"):
        B.Extra(45) ? TEXT("E    Два коротких. Дай первый"):TEXT("E    Открыть ключом Мамы");
    Label(Hint,44,Top+79,18,V.Window(B) || !C.Stars ? Mint:Gold,472);
    if (V.Speaking())
    {
        const auto W=X::Cue(V.Playing,V.Slot(),B,O.Pick);
        const auto Who=W.Actor==X::Voice::Batya ? TEXT("БАТЯ"):W.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("ЦАРЁВ");
        Label(FString::Printf(TEXT("%s    %s"),Who,UTF8_TO_TCHAR(W.Text)),44,Top+109,17,Paper,478);
    }
    else Label(!O.Active() ? TEXT("На стоянке нажми номер пути"):
        Pending ? TEXT("Продолжение с контрольной точки"):
        V.Retry>0. ? TEXT("Мимо ритма. Повтори сигнал"):
        C.InSight ? TEXT("Экипаж держит контакт"):C.Stars ? TEXT("Патруль ищет машину"):
        O.Result==X::Pass::Scrape ? TEXT("Задели порог во дворе"):
        O.Result==X::Pass::Clean ? TEXT("Прошли без царапин"):
        O.Started ? TEXT("Розыск снят"):
        O.Pick==1 && !B.ExitOrder ? TEXT("Перед поворотом сбавь до 30 км/ч"):
        O.Pick==2 && X::Pace(B,Mode.Car->Ride.Clearance())>=10 ? TEXT("Попробуй пройти двор на 10 км/ч"):
        TEXT("До поворота путь можно сменить"),44,Top+109,17,Paper,475);
    if (V.Tap>=0.)
    {
        const double T=std::min(V.Tap,V.Last(B))/V.Last(B);
        const double A=V.First(B)/V.Last(B);
        Box(44,Top+133,452,3,Paper);Box(44+452*A,Top+131,452*(1.-A),7,Mint);
        Box(43+452*T,Top+128,3,13,Gold);
    }
    Label(!O.Active() ? TEXT("Tab    Смена водителя     I    Читка"):!C.Stars && Park ?
        TEXT("Backspace    Прервать поездку"):TEXT("M    Показать путь на карте"),44,Top+159,16,Gold,468);
    if (H.Metres<.3) return;
    const double X0=H.Ahead.X-At.X,Y0=H.Ahead.Y-At.Y;
    const double Angle=std::atan2(F.X*Y0-F.Y*X0,F.X*X0+F.Y*Y0);
    const FVector2D Origin(492,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Tip=Origin+Dir*14.;
    Line(Origin-Dir*12.,Tip,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
