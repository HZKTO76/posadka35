#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::DeliveryDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaDelivery::Phase;
    using PosadkaDelivery::Trip;
    const auto& V=Mode.Delivery;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Ink=Color(0x0b1720),Paper=Color(0xfffaf1),Mint=Color(0x80e5c5);
    const auto Dim=Color(0xafc1ce),Amber=Color(0xffc672),Track=Color(0x314350);
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    Box(26,Top,495,Warn ? 218:188,Ink);
    Box(26,Top,4,Warn ? 218:188,V.Loose ? Amber:Mint);
    Label(TEXT("35    /    ДО ПЕРВОЙ ПОЛУЧКИ"),44,Top+22,17,Mint,392);
    if (Warn) Label(Mode.ChapterWarning,44,Top+200,16,Amber,452);
    if (Mode.Pursuit.Stars || Mode.Walker || !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ||
        Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+63,18,Amber,452);
        return;
    }
    if (V.Now==Phase::Offer)
    {
        Label(TEXT("ШАЛАВА    Осталась пара стоек. Кому везёте?"),44,Top+52,18,Paper,456);
        Label(TEXT("1    В гараж. Бпанчик успеет на показ"),44,Top+83,18,Mint,455);
        Label(TEXT("2    В магазин. Деньги получим сразу"),44,Top+110,18,Mint,455);
        if (Mode.Chapters.Book.OptionsNow().Count()==3)
            Label(TEXT("3    В магазин и за стойками Данка для Бпанчика"),44,Top+137,17,Amber,461);
        Label(TEXT("Backspace    Отложить"),44,Top+166,16,Dim,455);
        return;
    }
    if (V.Now==Phase::Miss || V.Timing())
    {
        Label(V.Loose ? TEXT("Перевяжи груз на стоянке"):TEXT("Затяни два ремня в багажнике"),44,Top+53,20,Paper,452);
        if (V.Timing())
        {
            const double Span=V.Loose ? 1.35:1.95;
            constexpr float Length=451.f;
            const float Width=float(2.*Trip::Radius/Span)*Length;
            Box(44,Top+114,Length,8,Track);
            for (int I=0;I<(V.Loose ? 1:2);++I)
            {
                const double Sec=.001*PosadkaDelivery::Foley::CueMs(V.Sound(),I);
                Box(44+float(Sec/Span)*Length-.5f*Width,Top+114,Width,8,I<V.Clicks ? Dim:V.Lit() && I==V.Clicks ? Amber:Mint);
            }
            Box(42+float(V.T/Span)*Length,Top+108,4,20,Paper);
            Label(V.Lit() ? TEXT("E    СЕЙЧАС"):V.Clicks ? TEXT("E    Ещё один щелчок"):TEXT("E    Нажми в цветной зоне"),
                44,Top+84,18,V.Lit() ? Amber:Mint,448);
        }
        else Label(TEXT("Ремень не затянут    ·    E    Повторить"),44,Top+88,18,Amber,452);
        Label(TEXT("Backspace    Назад"),44,Top+162,16,Dim,452);
        return;
    }
    if (V.Now==Phase::Receipt)
    {
        Label(V.Garage() ? TEXT("БПАНЧИК    /    У БОКСА"):TEXT("ЗАПЧАСТИ    /    У КАССЫ"),44,Top+51,17,Dim,453);
        Label(UTF8_TO_TCHAR(V.ReceiptLine()),44,Top+83,18,Paper,460);
        if (V.Ready())
            Label(V.Plan==3 && !V.Second ? TEXT("E    Взять чек и подменный комплект"):TEXT("E    Передать стойки"),
                44,Top+121,19,Mint,454);
        Label(TEXT("Backspace    К машине"),44,Top+163,16,Dim,452);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=V.Target();
    const double Range=V.Distance(.01*P.X,.01*P.Y);
    const bool Parked=Mode.CanPassKey(),Near=Range<=PosadkaDelivery::Road::Radius;
    const FString Name=UTF8_TO_TCHAR(V.Name());
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),*Name,Range),44,Top+51,19,Paper,448);
    const bool Driving=V.Now==Phase::Drive;
    if (V.Loose)
    {
        Label(TEXT("Стойки стучат. Ослаб ремень."),44,Top+83,18,Amber,452);
        Label(Parked ? TEXT("E    Подтянуть ремень"):TEXT("Найди место и остановись"),44,Top+117,18,Mint,451);
    }
    else
    {
        Label(!Near ? TEXT("M    Карта    ·    Стрелка на цель"):
            !Parked ? TEXT("Останови Читырку"):!Mode.ChapterRole() ? TEXT("Tab    За руль нужен Царёв"):
            Driving ? TEXT("E    Сверить заказ"):TEXT("E    Забрать последний комплект"),44,Top+81,18,Mint,454);
        if (Driving)
        {
            const auto* LineText=V.Talk();
            Label(LineText ? UTF8_TO_TCHAR(LineText):V.Second ? TEXT("Рейс 2 из 2    ·    Вернуть комплект к ночи"):
                TEXT("Следи за нагрузкой. В поворотах сбавь ход."),44,Top+110,17,Paper,458);
            const float Part=float(std::min(1.,V.StrapLoad.Accel()/PosadkaDelivery::Cargo::Limit));
            Box(44,Top+132,451,5,Track);
            if (Part>0.f) Box(44,Top+132,451*Part,5,Part>.75f ? Amber:Mint);
        }
        else Label(TEXT("У Ромы ждёт заказ на стойки для посадки."),44,Top+115,17,Paper,455);
    }
    Label(Driving ? TEXT("Tab    Смена на стоянке    ·    Backspace    Отмена"):
        TEXT("Tab    Смена на стоянке    ·    I    Читка"),44,Top+164,16,Dim,453);
    if (Near) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23);
    const FVector2D Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
