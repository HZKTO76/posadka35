#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::CheckoutDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaCheckout::Phase;
    const auto& V=Mode.Motel.Escape;
    const auto& Road=Mode.Evac;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Mint=Color(0x76e5ca),Ink=Color(0x081621),Paper=Color(0xfffaf1);
    const auto Dim=Color(0xb2c2cf),Gold=Color(0xffc672),Track=Color(0x334550);
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    if (V.Local())
    {
        // Решение о сумке не ограничено по времени. Обе роли и звуковой
        // сигнал видны даже при отключённом звуке.
        const float X=(W-790.f)*.5f;
        const float Y=H-(V.Now==Phase::Decide ? 193.f:150.f)-(Warn ? 28.f:0.f);
        Box(X,Y,790,H-Y-16,Ink);
        Box(X,Y,4,H-Y-16,Mint);
        Label(V.FriendSpeaks() ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),X+24,Y+25,16,Mint,99);
        Label(UTF8_TO_TCHAR(V.Line()),X+137,Y+25,21,Paper,627);
        if (V.Now==Phase::Decide)
        {
            const auto Options=Mode.Chapters.Book.OptionsNow();
            for (int I=1;I<=Options.Count();++I)
            {
                auto Plan=V;Plan.Choice=I;
                const FString Words=FString::Printf(TEXT("%d     %s"),I,UTF8_TO_TCHAR(Plan.Sign()));
                Label(Words,X+24,Y+60+30.f*(I-1),19,V.CanChoose() ? (I==3 ? Gold:Mint):Dim,732);
            }
        }
        else if (V.Timed())
        {
            const bool Lit=V.Lit();
            Label(V.Now==Phase::Shutter ? TEXT("Запри роллету") : UTF8_TO_TCHAR(V.Sign()),X+24,Y+59,18,Mint,491);
            Label(Lit ? TEXT("E    СЕЙЧАС"):TEXT("E    в цветной зоне"),X+554,Y+59,18,Lit ? Gold:Paper,211);
            const float Gate=742.f*float((V.Cue()-V.Radius)/(V.Cue()+V.Radius));
            const float Tick=742.f*float(std::clamp(V.T/(V.Cue()+V.Radius),0.,1.));
            Box(X+24,Y+82,742,8,Track);
            Box(X+24+Gate,Y+82,742-Gate,8,Lit ? Gold:Mint);
            Box(X+22+Tick,Y+77,4,18,Paper);
        }
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Ещё попытка         1    Изменить план"),X+24,Y+68,20,Gold,742);
        else if (V.Now==Phase::Impact)
            Label(V.T+1.e-7<1.35 ? TEXT("Дождись, пока стихнут удары"):TEXT("E    Освободить роллету и повторить"),
                X+24,Y+68,20,Gold,742);
        else Label(V.Now==Phase::Clear ? TEXT("К Читырке через двор"):TEXT("«Старлет»    /    У стойки"),
            X+24,Y+68,18,Dim,742);
        const float Footer=Y+(V.Now==Phase::Decide ? 152.f:112.f);
        Label(TEXT("R    Сначала         Backspace    К машине"),X+24,Footer,16,Dim,742);
        if (Warn) Label(Mode.ChapterWarning,X+24,Footer+26,16,Gold,742);
        return;
    }
    Box(26,Top,472,Warn ? 193.f:165.f,Ink);
    Label(TEXT("33    /    ВЫЕЗД ДО ПОЛУДНЯ"),44,Top+22,17,Mint,370);
    if (Warn) Label(Mode.ChapterWarning,44,Top+167,16,Gold,436);
    Label(Road.Active() ? TEXT("Tab    Смена на стоянке    ·    Backspace    Заново"):
        TEXT("M    Карта    ·    I    Читка на стоянке"),44,Top+139,16,Dim,436);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+61,19,Gold,436);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=Road.Target();
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Range=Road.Range(.01*P.X,.01*P.Y);
    const bool Here=Range<=PosadkaDawn::Road::Radius;
    const FString Name=UTF8_TO_TCHAR(Road.Name());
    Label(FString::Printf(TEXT("%s    ·    %.1f м"),*Name,Range),44,Top+52,20,Paper,436);
    Label(!Here ? TEXT("M    Карта    ·    Стрелка на цель"):
          !Mode.CanPassKey() ? TEXT("Останови Читырку"):
          !Road.Active() ? TEXT("E    Войти в «Старлет»"):
          Road.Meeting() ? (Road.Choice==2 ? TEXT("E    Встретить Рому с сумкой"):TEXT("E    Проверить колонну")):
          TEXT("E    Позвонить Роме из Харовска"),44,Top+82,18,Mint,436);
    Label(!Road.Active() ? TEXT("Люди в масках у мотеля. Успей к Данку."):
          Road.Meeting() ? TEXT("Пустораменская    /    Место встречи"):
          Road.Choice==1 ? TEXT("Сумка у нас. Данк догонит к утру."):
          Road.Choice==2 ? TEXT("Рома с сумкой. Данк едет с нами."):
          TEXT("Данк и гости выбрались. Возвращайся."),44,Top+110,17,Gold,436);
    if (Road.Turn()>=0)
    {
        const float TalkY=Top+(Warn ? 198.f:170.f);
        Box(26,TalkY,472,66,Ink);
        Label(Road.Turn()%2 ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),44,TalkY+17,16,Mint,436);
        Label(UTF8_TO_TCHAR(Road.Words(Mode.Chapters.Book)),44,TalkY+43,17,Paper,436);
    }
    if (Here) return;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Center(459,Top+23);
    const FVector2D Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Center+Dir*14.;
    Line(Center-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Center+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
