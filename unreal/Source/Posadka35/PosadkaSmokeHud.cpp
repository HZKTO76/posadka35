#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaSmoke.h"

void APosadkaHud::AshDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaSmoke::Step;
    const auto& B=Mode.Chapters.Book;
    if (!PosadkaSmoke::Page(B.Page)) return;
    const auto& V=Mode.AshYard;
    const bool Call=B.Page==19,Help=B.Choice[19]==2;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 154:183,FLinearColor(.006f,.013f,.021f,.94f));
    Label(Call ? TEXT("19   /   СВЕТ В НАШИХ ОКНАХ"):TEXT("20   /   ПЕПЕЛ НА РУКАВАХ"),44,Top+22,17,Teal,277);
    FString Cue,Primary,Hint,Action;
    if (!Mode.ChapterRole()) Action=TEXT("Tab    Передай управление Утюгу");
    else if (Mode.Variant!=PosadkaLineup::Torp) Action=TEXT("Нужна Читырка");
    else switch (V.Now)
    {
    case Step::Street:
        if (!Mode.Walker && V.Distance>=0.) Cue=FString::Printf(TEXT("M    Дом    %d м"),FMath::RoundToInt32(V.Distance));
        if (Mode.Walker && (Call || !V.Parked)) Action=TEXT("F    Вернись в Читырку");
        else if (!V.Parked && V.Distance>25.)
        {
            Primary=Call ? TEXT("Утюг    Дым за путями… Это же наш дом."):TEXT("Вернись к дому у переезда");
            Hint=TEXT("За калиткой прижмись вправо, на гравий");
            Action=TEXT("От ЦРБ через переезд к дому");
        }
        else if (!V.Parked && V.Distance>=0.)
        {
            // Смещения машины в осях стоянки, не в осях камеры.
            const int Degrees=FMath::RoundToInt32(std::abs(V.Heading)*57.2957795);
            Primary=FString::Printf(TEXT("По ходу    %s %.1f м     •     %s %.1f м"),
                V.Ahead>0. ? TEXT("назад"):TEXT("вперёд"),std::abs(V.Ahead),
                V.Right>0. ? TEXT("левее"):TEXT("правее"),std::abs(V.Right));
            Hint=TEXT("Встань за калиткой на правой обочине");
            if (Degrees>90) Action=TEXT("Развернись и заедь со стороны переезда");
            else if (std::abs(V.Heading)>.174534)
                Action=FString::Printf(TEXT("Нос машины %s на %d°"),V.Heading>0. ? TEXT("левее"):TEXT("правее"),Degrees);
            else Action=TEXT("Выровняй Читырку по ходу дороги");
        }
        else if (!V.Parked) Action=TEXT("Ищем место у дома…");
        else if (!V.Ready) Action=TEXT("Освободи проход к калитке");
        else if (Call)
        {
            Primary=TEXT("Утюг    У окна двое в масках. Ищут сумку.");
            Hint=TEXT("Хватит времени на один звонок");
            Action=Mode.CanPassKey() ? TEXT("E    Достать телефон"):TEXT("Останови машину");
        }
        else if (!Mode.Walker)
        {
            Primary=B.First(19) ? TEXT("Рома ждёт за переездом"):Help ?
                TEXT("Соседи вынесли аппаратуру"):TEXT("Миха спас карту с пульта");
            Hint=TEXT("Сумка у правой задней двери. Соседка во дворе.");
            Action=Mode.CanPassKey() ? TEXT("F    Выйди из Читырки"):TEXT("Останови машину");
        }
        else if (!V.Foot) Action=TEXT("Встань на землю");
        else if (V.Bag && V.Safe) Action=TEXT("Вернись к калитке. Звонят из больницы");
        else
        {
            Primary=V.Bag ? TEXT("Сумка у тебя"):FString::Printf(TEXT("Правая задняя дверь    %.1f м"),V.DoorM);
            Hint=V.Safe ? TEXT("Соседка в безопасности"):FString::Printf(TEXT("Калитка    %.1f м"),V.GateM);
            const bool CanBag=!V.Bag && (!V.Outcome || V.Safe);
            if (CanBag && V.AtDoor) Action=TEXT("E    Забрать сумку");
            else if (!V.Safe && V.AtGate)
                Action=V.Outcome ? TEXT("E    Провести соседку"):TEXT("E    Взяться за засов");
            else if (CanBag && (V.Safe || V.DoorM<V.GateM))
                Action=V.DoorM<1.6 ? TEXT("Остановись лицом к правой задней двери"):TEXT("Обойди багажник справа");
            else Action=V.GateM<3. ? TEXT("Встань в 1,7 м лицом к ручке"):TEXT("Подойди к калитке со стороны машины");
        }
        break;
    case Step::Call:
    {
        const auto Choices=B.OptionsNow();
        Cue=TEXT("Backspace    Отмена");
        Primary=FString(TEXT("1    "))+UTF8_TO_TCHAR(Choices.Label(1));
        Hint=FString(TEXT("2    "))+UTF8_TO_TCHAR(Choices.Label(2));
        if (Choices.Count()==3) Action=FString(TEXT("3    "))+UTF8_TO_TCHAR(Choices.Label(3));
        break;
    }
    case Step::Reply:
    case Step::Review:
        Primary=UTF8_TO_TCHAR(V.Line());
        Hint=TEXT("R    Повторить     •     Backspace    Отмена");
        Action=V.Now==Step::Review ? TEXT("E    Подтвердить звонок"):TEXT("На линии…");
        break;
    case Step::Bag:
        Primary=TEXT("Утюг    Царь, я её нашёл.");
        Action=TEXT("Забираешь сумку");
        break;
    case Step::Listen:
    case Step::Hold:
    {
        Primary=Help ? TEXT("Сосед    Я держу раму. Давай!"):TEXT("Соседка    Заело! Потяни на себя.");
        Hint=TEXT("Отпусти E в бирюзовой зоне");
        Action=V.Now==Step::Listen ? (V.T<.45-1.e-6 ? TEXT("Отпусти E и дождись щелчка"):
            TEXT("Зажми E заново и тяни засов")):
            V.Window(Help) ? TEXT("Сейчас! Отпусти E"):TEXT("Держи E");
        const float PerSecond=212.f;
        Box(44,Top+137,424,5,FLinearColor(.15f,.19f,.21f));
        Box(44+.9f*PerSecond,Top+135,float(V.Deadline(Help)-.9)*PerSecond,9,Teal);
        const double Time=V.Now==Step::Listen ? 0.:V.T;
        Box(44+float(std::clamp(Time,0.,2.))*PerSecond,Top+132,3,15,Gold);
        break;
    }
    case Step::Miss:
        Primary=TEXT("Засов снова заклинило");
        Hint=TEXT("R    Ещё раз");
        Action=TEXT("1    Позвать на помощь");
        break;
    case Step::Swing:
        Primary=TEXT("Утюг    Отойдите, я открою!");
        Action=V.Blocked ? TEXT("Отойди на шаг, освободи створку"):TEXT("Дождись открытия калитки");
        break;
    case Step::Lead:
        Primary=FString::Printf(TEXT("Выход    %.1f м     •     Соседка прошла %.1f из %.1f м"),V.ExitM,V.Along,V.Length);
        Hint=V.Walking || V.T<1.2 ? TEXT("Иди вдоль ограды на пару шагов впереди"):TEXT("E    Позвать, если отстала");
        if (!V.Foot) Action=TEXT("Встань на землю");
        else if (std::abs(V.Across)>=1.6) Action=V.Across>0. ? TEXT("Левее, вернись в проход"):TEXT("Правее, вернись в проход");
        else if (V.Gap>3.7) Action=TEXT("Вернись поближе к соседке");
        else if (V.AtExit && V.Walking) Action=TEXT("Подожди соседку у выхода");
        else Action=V.Walking ? TEXT("Иди к выходу"):TEXT("Пройди к выходу, чуть впереди соседки");
        break;
    case Step::Clear:
        Primary=V.Outcome==3 ? TEXT("Соседка    Фургон. Последние три — 035!"):
            V.Outcome==2 ? TEXT("Утюг    Руку. Я держу. Сумка не промокла."):TEXT("Сосед    Сюда! Обопрись на меня.");
        Hint=TEXT("Соседка в безопасности");
        Action=V.Bag ? TEXT("Телефон звонит"):TEXT("Вернись за сумкой к правой задней двери");
        break;
    case Step::Ward:
    case Step::Finish:
        Primary=UTF8_TO_TCHAR(V.Line());
        Hint=TEXT("Входящий    /    Телефон Царёва");
        Action=V.Now==Step::Finish ? TEXT("E    Принять и вернуться к Читырке"):TEXT("На линии…");
        break;
    }
    Label(Cue,324,Top+22,15,Teal,151);
    Label(Primary,44,Top+54,18,WhiteInk,430);
    Label(Hint,44,Top+84,17,WhiteInk,430);
    Label(Action,44,Top+115,18,Gold,430);
    Label(Mode.ChapterWarning,44,Top+164,16,Gold,430);
}
