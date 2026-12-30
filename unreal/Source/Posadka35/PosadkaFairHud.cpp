#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaFair.h"

void APosadkaHud::FairDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaFair::Phase;
    const auto& V=Mode.Fair;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Teal=Color(0x7deadd),Paper=Color(0xfffaf1),Gold=Color(0xffc672),Dim=Color(0xb2c2cf);
    const auto Dark=Color(0x0b1621),Track=Color(0x304553);
    Box(26,Top,472,Mode.ChapterWarning.IsEmpty() ? 177.f:205.f,Dark);
    Label(TEXT("31   /   КАССА НА КОЛЁСАХ"),44,Top+22,17,Teal,380);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+184,16,Gold,436);
    const auto Prompt=[&](const FString& First,const FString& Second,const FString& Third,const FString& Help)
    {
        Label(First,44,Top+54,19,Paper,436);
        Label(Second,44,Top+86,18,Teal,436);
        Label(Third,44,Top+118,17,Gold,436);
        Label(Help,44,Top+151,16,Dim,436);
    };
    const auto Abort=TEXT("Backspace    Отменить рейс");
    const auto Road=TEXT("Backspace    Вернуться к машине");
    const auto Book=TEXT("I    Читка на стоянке");
    const bool Safe=IsValid(Mode.Car) && !Mode.Pursuit.Stars && Mode.Variant==PosadkaLineup::Torp &&
        !Mode.Car->TyreState().Overturned;
    if (!Safe || Mode.Walker)
    {
        Prompt(V.Away() ? (V.Patient() ? TEXT("С кассиром в ЦРБ"):TEXT("С выручкой в «Старлет»")):
            TEXT("Царёв и Утюг    /    Ярмарка у трассы"),
            Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            TEXT("Остановись, чтобы передать руль"),V.Active() ? Abort:Book);
        return;
    }
    const bool Stopped=Mode.CanPassKey();
    const auto DriverName=V.Pilot==1 ? TEXT("Царёв"):TEXT("Утюг");
    const auto ToWheel=V.Pilot==1 ? TEXT("Царёву"):TEXT("Утюгу");
    const int Lead=Mode.Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2;
    if (!V.Active())
        Prompt(TEXT("Царёв и Утюг    /    Ярмарка у трассы"),
            Stopped ? TEXT("E    Выбрать водителя"):TEXT("Останови Читырку у обочины"),
            TEXT("Едем за выручкой. У прилавка стреляют."),Book);
    else if (V.Now==Phase::Driver)
        Prompt(TEXT("Кто поведёт Читырку?"),TEXT("1    Царёв                 2    Утюг"),
            TEXT("В пути можно поменяться на остановке"),Abort);
    else if (V.Now==Phase::Arrival)
        Prompt(TEXT("У прилавка ранен кассир"),TEXT("Рядом сумка с выручкой"),
            Mode.Chapters.Book.OptionsNow().Count()==3 ? TEXT("Вики рядом, она может помочь"):
            TEXT("Времени на два рейса нет"),Road);
    else if (V.Now==Phase::Decide)
        Prompt(TEXT("1    Везти кассира в ЦРБ. Деньги останутся."),
            TEXT("2    Взять деньги. Кассир останется."),
            Mode.Chapters.Book.OptionsNow().Count()==3 ? TEXT("3    Позвать Вики и разделиться"):
                TEXT("Вики не на связи. Придётся выбирать."),Road);
    else if (V.Now==Phase::Split)
        Prompt(TEXT("Вики приехала. Кто за что отвечает?"),TEXT("1    Мы везём кассира, Вики берёт деньги"),
            TEXT("2    Мы берём деньги, Вики везёт кассира"),Road);
    else if (V.Now==Phase::Call)
    {
        const bool Lit=V.Lit();
        Label(V.Pilot==1 ? TEXT("Утюг подаёт длинный сигнал"):TEXT("Царёв подаёт два коротких сигнала"),
            44,Top+54,19,Paper,436);
        Label(Lit ? TEXT("E    СЕЙЧАС"):TEXT("Нажми E, когда бегунок войдёт в зону"),
            44,Top+86,Lit ? 22:18,Lit ? Gold:Teal,436);
        // Положение и ширина зоны вычисляются из той же точки, что и Trip::Lit().
        const float Span=float(V.Cue()+.25);
        const float Gate=480.f-436.f*.5f/Span;
        const float Tick=44.f+436.f*float(std::clamp(V.T/double(Span),0.,1.));
        Box(44,Top+113,436,10,Track);
        Box(Gate,Top+113,480.f-Gate,10,Lit ? Gold:Teal);
        Box(Tick-2,Top+108,4,20,Paper);
        Label(Road,44,Top+151,16,Dim,436);
    }
    else if (V.Now==Phase::Miss)
        Prompt(TEXT("Передача сорвалась"),TEXT("E    Ещё попытка"),TEXT("1    Сменить план"),Road);
    else if (V.Now==Phase::Loaded)
        Prompt(V.Patient() ? TEXT("Кассира пристегнули"):TEXT("Сумка в салоне"),
            V.Route==3 ? TEXT("Вики забрала выручку"):V.Route==4 ? TEXT("Вики везёт кассира в ЦРБ"):
            V.Patient() ? TEXT("Деньги остались у прилавка"):TEXT("Кассир остался у прилавка"),
            V.Patient() ? TEXT("Дальше в ЦРБ. Без резких манёвров."):TEXT("Дальше в мотель «Старлет»"),Road);
    else if (V.Now==Phase::Review)
        Prompt(V.Route==3 ? TEXT("Кассир в ЦРБ. Выручка у Вики."):
            V.Patient() ? TEXT("Кассир в ЦРБ. Выручка на ярмарке."):TEXT("Выручка в «Старлете»"),
            V.Key() ? TEXT("Ключ от аппаратной  ·  Куплет под стук колёс"):
            V.Patient() ? TEXT("Кассира растрясло. Ключ остался у него."):
            V.Route==4 ? TEXT("Вики отвезла кассира в больницу"):TEXT("Кассир остался на ярмарке"),
            TEXT("E    Записать итог рейса"),Road);
    else if (Lead!=V.Pilot)
        Prompt(FString::Printf(TEXT("В журнале за рулём %s"),DriverName),
            Stopped ? FString::Printf(TEXT("E    Передать руль %s"),ToWheel):FString(TEXT("Остановись для передачи ключей")),
            TEXT("Маршрут сохранён"),Abort);
    else
    {
        const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
        const auto Goal=V.Target();
        const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
        const double Range=V.Range(.01*P.X,.01*P.Y);
        const bool Here=Range<=PosadkaFair::Road::Radius;
        const FString Name=UTF8_TO_TCHAR(V.Name());
        Prompt(FString::Printf(TEXT("%s    ·    %.1f м    /    %s"),*Name,Range,DriverName),
            !Here ? (Range<5. ? TEXT("Подъедь ближе к метке"):TEXT("M    Карта    ·    Стрелка на цель")):
            !Stopped ? TEXT("Остановись и выровняй Читырку"):!V.Away() ? TEXT("E    Подойти к прилавку"):
            V.Patient() ? TEXT("E    Передать кассира врачу"):TEXT("E    Занести сумку в мотель"),
            V.Key() ? (V.Shock>0. ? TEXT("Плавнее! Кассира трясёт."):TEXT("Без рывков и ударов  ·  Ключ от аппаратной")):
            V.Patient() ? TEXT("Шанс на ключ потерян. Довези кассира."):
            V.Route==4 ? TEXT("Кассир у Вики. Вези выручку в «Старлет»."):
            V.Away() ? TEXT("Доставь выручку в «Старлет»"):TEXT("На ярмарке остановись у прилавка"),
            TEXT("Tab    Смена на стоянке    ·    Backspace    Отмена"));
        if (!Here)
        {
            const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
            const FVector2D Center(459,Top+23);
            const FVector2D Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
            const auto Head=Center+Dir*14.;
            Line(Center-Dir*12.,Head,Teal,2.5f);
            for (double Side:{-1.,1.}) Line(Head,Center+Dir*3.+Wing*(Side*7.),Teal,2.5f);
        }
    }
}
