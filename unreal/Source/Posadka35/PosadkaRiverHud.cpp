#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"

void APosadkaHud::RiverDirection(const APosadkaMode& Mode,float Top)
{
    const auto& V=Mode.River;
    const auto& B=Mode.Chapters.Book;
    const int N=B.Page;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.62f,.21f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 151:185,FLinearColor(.006f,.013f,.021f,.94f));
    Label(N==15 ? TEXT("15    /    ДО ОТБОЯ"):N==16 ? TEXT("16    /    ОБЫЧНАЯ СУМКА"):TEXT("17    /    СХОД С МАРШРУТА"),
        44,Top+23,17,Teal,431);
    FString Place,Tip,Action;
    if (N==15)
    {
        using PosadkaRiver::Approach;
        Place=V.BusM<0. ? FString(TEXT("M    Автобус на Ленинградской")):
            FString::Printf(TEXT("M    К месту пуска   %d м    Турцентр   %d м"),
                FMath::RoundToInt32(V.BusM),FMath::RoundToInt32(V.EndM));
        Tip=TEXT("По Ленинградской к мосту через Кубену");
        if (V.Ready)
        {
            switch (V.Guide)
            {
            case Approach::Turn: Tip=TEXT("Развернись по ходу автобуса");break;
            case Approach::Close: Tip=TEXT("Вернись к месту за автобусом");break;
            case Approach::Left: Tip=TEXT("Чуть левее, встань за автобусом");break;
            case Approach::Right: Tip=TEXT("Чуть правее, встань за автобусом");break;
            case Approach::Ahead: Tip=TEXT("Подъедь ближе к задним фонарям");break;
            default: break;
            }
        }
        Action=TEXT("Помоги водителю или езжай к мосту");
        if (Mode.Walker) Action=TEXT("F    Вернись в Читырку");
        else if (V.EndM>=0. && V.EndM<=12.)
        {
            Tip=TEXT("За пассажирами некому вернуться");
            Action=Mode.CanPassKey() ? TEXT("E    Пройти мимо автобуса"):TEXT("Остановись на обочине");
        }
        else if (V.Stopped && V.Ready)
        {
            Tip=B.Extra(11) && Mode.CanPassKey() ? TEXT("3    Вызвать ребят со сходки БПАН"):TEXT("Водитель просит помочь с пуском");
            Action=!Mode.CanPassKey() ? TEXT("Останови машину"):TEXT("E    Подать провода");
        }
        else if (V.BusM>=0. && V.BusM<36. && !V.Ready) Tip=TEXT("Отъедь и вернись к автобусу");
    }
    else
    {
        Place=N==16 ? TEXT("Турцентр    •    Красная табличка 35"):TEXT("Трап    •    Слева, если лицом к ячейкам");
        Tip=V.EndM<0. ? FString(TEXT("M    Парковка")):FString::Printf(TEXT("M    Парковка   %d м"),FMath::RoundToInt32(V.EndM));
        if (!Mode.ChapterRole()) Action=Mode.Walker && !Mode.CanPassKey() ? TEXT("F    К машине для смены водителя"):
            TEXT("Tab    Передай управление Царёву");
        else if (V.EndM>32.) Action=Mode.Walker ? TEXT("Подгони Читырку ближе"):TEXT("Доедь до турцентра");
        else if (!V.Ready) Action=TEXT("Отойди на 3 м и освободи обочину");
        else if (!Mode.Walker) Action=TEXT("F    Выйди из машины у турцентра");
        else
        {
            const bool At=N==16 ? V.NearDoor:V.AtRamp;
            Tip=FString::Printf(TEXT("До цели   %.1f м"),V.FootM);
            Action=At ? (N==16 ? TEXT("E    Открыть ячейку"):TEXT("E    Помочь у трапа")):
                V.Turn>1.15 ? TEXT("Повернись направо"):V.Turn< -1.15 ? TEXT("Повернись налево"):
                V.FootM<1.05 ? TEXT("Сделай шаг назад"):TEXT("Встань перед целью в полутора метрах");
        }
    }
    if (Mode.Variant!=PosadkaLineup::Torp) Action=TEXT("Нужна Читырка");
    Label(Place,44,Top+55,19,WhiteInk,430);
    Label(Tip,44,Top+87,17,WhiteInk,430);
    Label(Action,44,Top+122,18,Gold,430);
    Label(Mode.ChapterWarning,44,Top+158,16,Gold,430);
}

void APosadkaHud::DrawRiver(const APosadkaMode& Mode,float W,float H)
{
    using PosadkaRiver::Beat;
    const auto& V=Mode.River;
    const auto& B=Mode.Chapters.Book;
    const bool Friend=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.62f,.21f),Dim(.56f,.66f,.72f);
    const float X=W*.5f-444,Y=H-183;
    Box(X,Y,888,158,FLinearColor(.006f,.013f,.021f,.94f));
    FString Voice,Tip;
    double Duration=0.,A=0.,Z=0.;
    switch (V.Now)
    {
    case Beat::Review:
        if (B.Page==15)
            Voice=V.Pick==1 ? TEXT("Водитель     Завелись! У причала люди с оружием. Я заберу детей."):
                V.Pick==3 ? TEXT("Миха     Провода взял. Попрошу водителя сохранить запись."):
                TEXT("Царёв     Если мы тут задержимся, Батя отдаст заказ другим.");
        else if (B.Page==16)
            Voice=V.Pick==2 ? TEXT("Утюг     Два коротких. Понял, брат. Встречаемся у трапа."):
                TEXT("Царёв     Утюг! К трапу! Я за тобой!");
        else
            Voice=V.Pick==1 ? TEXT("Трап держится. Утюг     Царь, у тебя кровь. Ключи мне!"):
                TEXT("Утюг     Я за ними на лодке! Держи куртку. Зажми рану, слышишь?");
        Tip=B.Page==15 ? TEXT("E    Принять и продолжить путь"):B.Page==16 ?
            TEXT("E    Забрать сумку и идти к трапу"):TEXT("E    Сохранить исход. Веди Читырку за Утюга");
        break;
    case Beat::Battery:
        Voice=Friend ? TEXT("Царёв     Я подержу клемму. По моей команде отпускай."):
            TEXT("Утюг     Как на записи. Я держу, ты ловишь момент.");
        if (V.Moving) Tip=TEXT("Мотор схватил. Подожди, пока обороты выровняются.");
        else if (V.Retry) Tip=V.T<1.1 ? TEXT("Рано отпустил. R    Попробовать снова"):TEXT("Передержал. R    Попробовать снова");
        else if (V.WasDown)
        {
            Duration=2.; A=1.1; Z=1.85;
            Tip=V.T<A-1.e-6 ? TEXT("Держи E до светлой полосы"):TEXT("Сейчас! Отпусти E");
        }
        else Tip=V.T<1.72-1.e-6 ? TEXT("Стартер щёлкает. Напарник подключает провода…"):
            TEXT("Зажми E и отпусти в светлой зоне");
        break;
    case Beat::Call:
        Voice=Friend ? TEXT("Утюг     Ребята, помните сет у боксов? Помогите с автобусом."):
            TEXT("Царёв     Миха, одолжи провода. На Ленинградской автобус встал.");
        Tip=TEXT("Парни едут. Водитель успеет за первой группой.");
        break;
    case Beat::Bypass:
        Voice=TEXT("Утюг     Мы же целый автобус там оставили.");
        Tip=TEXT("Ещё можно развернуться. Backspace    Вернуться к машине");
        break;
    case Beat::Locker:
        A=V.Notice(B); Z=3.65; Duration=4.85;
        Voice=V.T<1. ? TEXT("Царёв     Тридцать пятая. Ключ подошёл."):
            V.T<A ? TEXT("Мужчина за колонной     Скажи, до отбоя. Только вдвоём."):
            B.Extra(14) ? TEXT("Утюг     Царь, за колонной! Витя! Голос с дорожки!"):
            B.First(14) ? TEXT("Утюг     Это Витя. Он подсказывал Бате по телефону!"):
            TEXT("Царёв     Где ты, брат? Я отсюда своих не вижу.");
        Tip=V.Count==2 ? TEXT("Утюг узнал ваш стук"):V.T<A-1.e-6 ? TEXT("Приготовься дважды постучать по дверце"):
            V.T>=Z-1.e-6 ? TEXT("В шуме придётся крикнуть"):V.Count==1 && V.T-V.FirstTap<.53 ?
            TEXT("E    Ещё раз!"):TEXT("E    Два коротких стука или подожди, чтобы окликнуть друга");
        break;
    case Beat::Ramp:
        Duration=3.8; A=1.; Z=A+V.Span(B);
        Voice=V.T>=2.25 ? TEXT("Царёв     Брат, в глазах поплыло. Забери ключи."):UTF8_TO_TCHAR(B.Recall());
        Tip=V.Moving ? TEXT("Держим вдвоём. Люди уходят на берег."):V.T<A-1.e-6 ?
            TEXT("Сорвалось крепление. Жди сигнала."):V.T<Z-1.e-6 ?
            (Friend ? TEXT("E    Удержать дальний край"):TEXT("E    Подхватить трап")):TEXT("Трап упал. К лодке!");
        break;
    default: return;
    }
    Label(Voice,X+25,Y+28,20,WhiteInk,838);
    Label(Tip,X+25,Y+65,20,Gold,838);
    if (Duration>0.)
    {
        Box(X+25,Y+93,838,5,FLinearColor(.18f,.25f,.30f));
        Box(X+25+float(A/Duration)*838,Y+91,float((Z-A)/Duration)*838,9,Teal);
        Box(X+25+float(std::clamp(V.T/Duration,0.,1.))*835,Y+86,3,19,WhiteInk);
    }
    Label(TEXT("R    Повторить     •     Backspace    Выйти без записи"),X+25,Y+130,16,Dim,838);
}
