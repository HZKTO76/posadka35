#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaBankYard.h"

void APosadkaHud::BankYardDirection(const APosadkaMode& Mode,float Top)
{
    namespace Y=PosadkaBankYard;
    using Y::Leg;
    if (Mode.Chapters.Book.Page!=53) return;
    const auto& V=Mode.BankYard;
    const auto& O=Mode.YardOrder;
    const bool Warning=!Mode.ChapterWarning.IsEmpty();
    const auto Paper=FLinearColor::FromSRGBColor(FColor(255,250,241));
    const auto Ink=FLinearColor::FromSRGBColor(FColor(11,23,32));
    const auto Mint=FLinearColor::FromSRGBColor(FColor(128,229,197));
    const auto Amber=FLinearColor::FromSRGBColor(FColor(255,198,114));
    Box(26,Top,512,Warning ? 215:186,Ink);
    Box(26,Top,4,Warning ? 215:186,Mint);
    Label(TEXT("53    /    НИЗКО ПОШЁЛ"),44,Top+21,17,Mint,376);
    if (Warning) Label(Mode.ChapterWarning,44,Top+194,15,Amber,470);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(TEXT("Вернись к Читырке без розыска."),44,Top+55,18,Paper,461);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const Y::Point At{.01*P.X,.01*P.Y};
    const auto H=V.Guide(O,At);
    const bool Park=Mode.CanPassKey();
    const bool Junction=Y::Distance(At,Y::Road::Fork)<=Y::ForkRadius;
    const bool Choice=Junction && (O.Travelling() || O.Step==Leg::Choose);
    const bool Missed=V.Gate.Retry!=Y::Miss::None;
    const auto Place=!O.Active() ? TEXT("Гараж БПАН"):O.Result() ? TEXT("Банк"):
        !O.Travelling() ? TEXT("Развилка"):Missed ? TEXT("Вернись на въезд"):
        O.Lift() ? TEXT("Ремонт во дворе"):TEXT("Объезд");
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),Place,H.Metres),44,Top+51,20,Paper,466);
    const auto Hint=!Mode.ChapterRole() ? TEXT("Tab    Передай руль Утюгу на стоянке"):
        !O.Active() ? (H.Metres<=Y::StopRadius ? (Park ? TEXT("E    Выехать к банку"):TEXT("Остановись у боксов")):
            TEXT("Вернись за ключами в гараж.")):
        Choice && Park ? TEXT("1    Поднять кузов       2    В объезд"):
        !O.Travelling() && !O.Result() ? TEXT("Остановись у развилки и выбери путь."):
        O.Result() ? (V.Arrived && Park && !V.Speaking() ? TEXT("E    Закончить поездку"):
            TEXT("Припаркуй Читырку у банка.")):
        Missed ? TEXT("Повтори проезд с начала участка."):
        O.Lift() ? TEXT("По центру настила, до 15 км/ч."):TEXT("Мимо двора по Октябрьской.");
    Label(Hint,44,Top+81,18,Missed ? Amber:Mint,470);
    if (V.Speaking())
        Label(FString::Printf(TEXT("%s    %s"),UTF8_TO_TCHAR(Y::Who(V.Playing)),UTF8_TO_TCHAR(Y::Line(V.Playing))),
            44,Top+110,17,Paper,474);
    else if (O.Lift())
        Label(FString::Printf(TEXT("Пневма   %.0f / 155 мм    ·    %.1f / 15 км/ч"),
            Mode.Car->Ride.Clearance(),Mode.Car->GetVelocity().Size()*.036),44,Top+110,17,Paper,474);
    else Label(O.Step==Leg::Choose ? TEXT("Двор короче. В объезде есть время на звонок."):
        O.Step==Leg::Called && Mode.Chapters.Book.Extra(37) ? TEXT("Каспер предупредил про автобус."):
        TEXT("M    Карта маршрута"),44,Top+110,17,Paper,474);
    Label(!O.Active() ? TEXT("I    Читка"):Park ? TEXT("Backspace    Отменить поездку"):
        TEXT("Отменить поездку можно на стоянке."),44,Top+154,16,Paper,474);
    if (H.Metres<1.) return;
    const double Dx=H.Ahead.X-At.X,Dy=H.Ahead.Y-At.Y;
    const double Angle=std::atan2(F.X*Dy-F.Y*Dx,F.X*Dx+F.Y*Dy);
    const FVector2D Origin(490,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
