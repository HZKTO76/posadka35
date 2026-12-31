#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEscape.h"

void APosadkaHud::EscapeDirection(const APosadkaMode& Mode,float Top)
{
    namespace Y=PosadkaEscape;
    if (Mode.Chapters.Book.Page!=58) return;
    const auto& V=Mode.EscapeRun;
    const auto& O=Mode.EscapeOrder;
    const bool Warning=!Mode.ChapterWarning.IsEmpty();
    const auto Paper=FLinearColor::FromSRGBColor(FColor(255,250,241));
    const auto Ink=FLinearColor::FromSRGBColor(FColor(11,23,32));
    const auto Mint=FLinearColor::FromSRGBColor(FColor(128,229,197));
    const auto Amber=FLinearColor::FromSRGBColor(FColor(255,198,114));
    Box(26,Top,512,Warning ? 215:186,Ink);
    Box(26,Top,4,Warning ? 215:186,Mint);
    Label(TEXT("58    /    ГОРОД СЛЫШИТ"),44,Top+21,17,Mint,376);
    if (Warning) Label(Mode.ChapterWarning,44,Top+194,15,Amber,470);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker || Mode.Car->TyreState().Overturned)
    {
        Label(TEXT("Вернись за руль Читырки."),44,Top+55,18,Paper,461);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const Y::Point At{.01*P.X,.01*P.Y};
    const auto H=V.Guide(O,At);
    const auto& Patrol=Mode.Pursuit;
    const bool Ready=Mode.AtRestForKey();
    const bool Start=!O.Active() || V.Pending(O);
    const bool Free=Y::Hidden(Patrol.Stars,Patrol.InSight,Patrol.Lost);
    const int Yard=Y::AtYard(At);
    const int Route=!Start && !O.Swapped && Yard ? Yard:O.Route;
    const FString Name=Start && !O.Swapped ? TEXT("Банк «Рубеж»"):
        O.Swapped && !Start ? TEXT("Дом Ромы"):UTF8_TO_TCHAR(Y::Road::Name(Route));
    const double M=Route==O.Route ? H.Metres:Y::Road::Distance(At,Y::Road::Yard(Route));
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),*Name,M),44,Top+51,20,Paper,466);
    const auto Hint=(Mode.Story.Lead==PosadkaStory::Hero::Utyug)!=O.Swapped ?
            (O.Swapped ? TEXT("Tab    Передай руль Утюгу"):TEXT("Tab    Передай руль Царёву")):
        Start ? (Patrol.Stars ? TEXT("Сначала уйди от погони"):
            H.Metres>Y::StopRadius ? TEXT("M    Место старта на карте"):
            !Ready ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Возобновить погоню"):TEXT("E    Выехать из банка")):
        O.Swapped ? (Patrol.Stars ? TEXT("Сбрось хвост. Не веди ДПС к Роме."):
            V.Arrived && !V.Speaking() ? TEXT("E    Передать сумки Роме"):TEXT("Остановись у дома Ромы.")):
        !Yard ? TEXT("1    Ленина       2    Калинина"):
        !Free ? (Patrol.InSight ? TEXT("Тебя видят. Уйди за угол."):TEXT("Две секунды вне поля зрения.")):
        !Ready ? TEXT("Остановись для передачи руля."):TEXT("Tab    Передай руль Утюгу");
    Label(Hint,44,Top+81,18,!Free && Yard && !O.Swapped ? Amber:Mint,470);
    if (V.Speaking())
        Label(FString::Printf(TEXT("%s    %s"),UTF8_TO_TCHAR(Y::Who(V.Playing)),UTF8_TO_TCHAR(Y::Line(V.Playing))),
            44,Top+110,17,Paper,474);
    else Label(!O.Active() ? (Mode.Chapters.Book.GuardStatement() ?
            TEXT("Один экипаж опрашивает сторожа."):TEXT("Все экипажи выехали за друзьями.")):
        V.Pending(O) ? TEXT("Вернись к месту передачи или старта."):
        Patrol.InSight ? TEXT("ДПС держит контакт."):
        Patrol.Stars ? TEXT("ДПС прочёсывает квартал."):TEXT("Розыск снят."),44,Top+110,17,Paper,474);
    Label(!O.Active() ? TEXT("I    Читка"):Ready && !Patrol.Stars ? TEXT("Backspace    Отменить поездку"):
        O.Swapped ? TEXT("M    Карта маршрута"):TEXT("В любом из двух дворов смени водителя."),
        44,Top+154,16,Paper,474);
    if (M<1. || Route!=O.Route) return;
    const double Dx=H.Ahead.X-At.X,Dy=H.Ahead.Y-At.Y;
    const double Angle=std::atan2(F.X*Dy-F.Y*Dx,F.X*Dx+F.Y*Dy);
    const FVector2D Origin(490,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
