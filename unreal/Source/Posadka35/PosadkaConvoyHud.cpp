#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaConvoy.h"
#include "PosadkaConvoyLines.h"

void APosadkaHud::ConvoyDirection(const APosadkaMode& Mode,float Top)
{
    namespace C=PosadkaConvoy;
    using C::Leg,C::Cue;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=47) return;
    const auto& V=Mode.Convoy;
    const auto& O=Mode.ConvoyOrder;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Ink=Color(0x0b1720),Mint=Color(0x80e5c5),Paper=Color(0xfffaf1);
    const auto Dim=Color(0xbacada),Amber=Color(0xffc672),Track=Color(0x314350);
    Box(26,Top,504,Warn ? 221.f:192.f,Ink);
    Label(TEXT("47    /    ПРОВЕРКА ЗВУКА"),44,Top+22,17,Mint,394);
    if (Warn) Label(Mode.ChapterWarning,44,Top+201,16,Amber,466);
    const auto Say=[&](const char* Title,const char* Line1,const char* Line2)
    {
        Label(UTF8_TO_TCHAR(Title),44,Top+54,19,Paper,463);
        if (*Line1) Label(UTF8_TO_TCHAR(Line1),44,Top+83,17,Mint,463);
        if (*Line2) Label(UTF8_TO_TCHAR(Line2),44,Top+110,16,Amber,463);
    };
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Say("Нужна Читырка",Mode.Pursuit.Stars ? "Уйди от погони":Mode.Walker ? "F    Садись в машину":
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? "Выбери ВАЗ-2114":"Поставь на колёса",
            O.Active() ? "Фургон подождёт":"М    Леспром");
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=V.Target();
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y,D=std::hypot(X,Y);
    const bool Parked=Mode.CanPassKey();
    const int Lead=Mode.Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2;
    if (D>.5)
    {
        const double A=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
        const FVector2D Origin(496,Top+23),Dir(std::sin(A),-std::cos(A)),Wing(-Dir.Y,Dir.X);
        const auto Head=Origin+Dir*14.;
        Line(Origin-Dir*12.,Head,Mint,2.5f);
        for (double Side:{-1.,1.}) Line(Head,Head-Dir*11.+Wing*(Side*7.),Mint,2.5f);
    }
    const bool Choice=V.Phase==Leg::Decide && D<=7. && Parked;
    if (O.Active() && Lead!=O.Driver())
        Say("Смена прервана",O.Driver()==1 ? "Ждём Царёва":"Ждём Утюга",Parked ? "Tab    Передать руль":"Сначала остановись");
    else if (V.Playing!=Cue::None && V.Playing!=Cue::Signal)
    {
        const auto Event=C::Event(int(V.Playing)-1);
        const auto* Speech=C::Dialogue::Caption(Event,O.Driver(),B.Extra(46),V.Recorded,V.T);
        const bool Reply=Speech!=C::Dialogue::Intro(Event);
        if (!Speech)
        {
            if (V.Playing==Cue::Swap) Say("Смена водителя","Дождись закрытия двери","");
            else if (V.Playing==Cue::Rescue) Say("У фургона","Забираем звукача и второй микрофон","");
            else Say("Фургон БПАН","","");
        }
        else switch (V.Playing)
        {
        case Cue::Start:
            Say(B.Extra(46) ? "Дюша  /  Звукач вас помнит":"Дюша  /  По рации",
                "Он как раз выезжает. Держись сзади,","не свети фарами в спину.");
            break;
        case Cue::Swap:
            Say(Lead==1 ? "Царёв  /  За рулём":"Царёв  /  Утюг за рулём",Speech->Text,
                "Дождись закрытия двери");
            break;
        case Cue::Breakdown:
            if (Reply) Say("Царёв  /  В Читырке",Speech->Text,"Обойди слева и встань у следующей метки");
            else Say("Звукач  /  Рация",Speech->Text,"Дождись остановки");
            break;
        case Cue::Rescue:
            Say("Утюг  /  У фургона",Speech->Text,"Забираем звукача и второй микрофон");
            break;
        case Cue::Solo:
            Say(Reply ? "Царёв  /  Один микрофон":"Утюг  /  Один микрофон",Speech->Text,
                "Приезжайте к эстраде");
            break;
        case Cue::Crew:
            if (Reply) Say("Царёв  /  В Читырке",Speech->Text,"Не быстрее 18 км/ч");
            else Say("Бпанчик  /  Рация",Speech->Text,"Не быстрее 18 км/ч");
            break;
        case Cue::Finish:
            Say(Reply ? "Царёв  /  Лесосклад":"Антон  /  Лесосклад",
                Speech->Text,"Дождись проверки");
            break;
        default:break;
        }
    }
    else if (D<195. && !Mode.ConvoyPresent())
        Say("Место фургона занято","Освободи проезд у метки","Отъедь на несколько метров");
    else switch (V.Phase)
    {
    case Leg::Idle:
        Say("Каменная  /  К леспрому",D>3.5 ? "Припаркуйся позади фургона":Parked ? "E    Выйти на связь":"Остановись",
            Lead==1 ? "Начинает Царёв. Вторым поведёт Утюг.":"Начинает Утюг. Вторым поведёт Царёв.");
        break;
    case Leg::First:case Leg::Second:
        Say(V.Called && V.Phase==Leg::First ? "Два коротких! Прижмись вправо":"Держись за фургоном БПАН",
            D>32. ? "Догони фургон. Он подождёт.":D<8. ? "Слишком близко. Отпусти газ.":"Держи 12–22 м до фургона",
            V.Blocked ? "Машина впереди. Ждём проезда.":V.Phase==Leg::Second ? "Второй участок. Идём парой.":"Два коротких — остановись за ним");
        break;
    case Leg::Change:
        Say("Смена водителя",D>4. ? "Остановись у метки позади фургона":!Parked ? "Жми тормоз":
            Lead==1 ? "Tab    Передать руль Утюгу":"Tab    Передать руль Царёву","Машина должна стоять на колёсах");
        break;
    case Leg::Pass:case Leg::Decide:
        if (Choice)
            Say("Царёв  /  Вернёмся?","1    За звукачом и вторым микрофоном","2    Финишировать с одним");
        else Say("Антон ждёт у лесосклада","Встань на 32 м впереди фургона","Обойди слева. Проверь полосу.");
        break;
    case Leg::Return:
        Say("Назад за микрофоном","Встань у задних дверей фургона",D<=2. && Parked ? "E    Забрать звукача":"Оставь место створкам");
        break;
    case Leg::Hook:
        Say(V.Slack ? "Стропа ослабла":"Бпанчик заберёт звукача","Встань перед фургоном по ходу движения",
            D<=1.4 && Parked ? "E    Зацепить. Выровняй Читырку.":"Сдай назад к метке зацепа");
        break;
    case Leg::Haul:
        Say("Вместе до лесосклада","Не быстрее 18 км/ч. Стропа натянута.",
            V.Blocked ? "Уступи машине впереди":"У финиша дождись фургона");
        break;
    case Leg::Finish:case Leg::Review:
        Say("Антон  /  Старый лесосклад",D>3.5 || !Parked ? "Припаркуйся у метки":"E    К выступлению",
            O.Pick==3 ? "Звукач и фургон на месте":O.Pick==1 ? "Два микрофона на сцене":"Утюг поднимет зал");
        break;
    }
    if (Choice)
        Label(B.OptionsNow().Count()==3 ? TEXT("3    Бпанчик за звукачом, мы тянем фургон"):
             !B.First(36) ? TEXT("Бпанчика не позвали на показ"):TEXT("Бпанчику не достались стойки"),44,Top+137,16,Paper,463);
    else
    {
        Box(44,Top+134,460,4,Track);
        Box(44,Top+134,1+459*float(V.At/C::End()),4,Mint);
        for (double D0:{C::Road::Swap,C::Road::Failure}) Box(44+459*float(D0/C::End()),Top+129,2,14,Paper);
    }
    Label(O.Active() ? TEXT("М    Карта      Backspace    Сброс на стоянке"):
        TEXT("М    Карта      Tab    Смена      I    Читка"),44,Top+166,16,Dim,463);
}
