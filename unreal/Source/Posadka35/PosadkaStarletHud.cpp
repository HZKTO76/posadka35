#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaStarlet.h"

void APosadkaHud::StarletDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaStarlet::Step;
    const auto& B=Mode.Chapters.Book;
    if (!PosadkaStarlet::Page(B.Page)) return;
    const auto& N=Mode.Motel;
    const bool Desk=B.Page==23;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    const bool Dialogue=N.Dialogue();
    const float Height=N.PanelHeight(false);
    Box(26,Top,466,N.PanelHeight(!Mode.ChapterWarning.IsEmpty()),FLinearColor(.006f,.013f,.021f,.94f));
    Label(Desk ? TEXT("23    /    СТАРЛЕТ"):TEXT("24    /    НАХОДКА"),44,Top+22,17,Teal,176);
    if (N.Active()) Label(TEXT("R    Повтор    •    Backspace    Выход"),224,Top+22,14,Teal,250);
    Label(Mode.ChapterWarning,44,Top+Height+11,16,Gold,430);
    if (Dialogue)
    {
        const FString Words=UTF8_TO_TCHAR(PosadkaStarlet::Line(N));
        if (!Words.IsEmpty())
        {
            Label(PosadkaStarlet::SpeakingUtug(N) ? TEXT("Утюг"):TEXT("Царёв"),44,Top+49,16,Gold,430);
            Label(Words,44,Top+77,Words.Len()>40 ? 16:18,WhiteInk,430);
        }
        return;
    }

    FString Status,Detail,Prompt,Note;
    if (!Mode.ChapterRole()) Prompt=Mode.Walker ? TEXT("F    Вернись к машине и передай руль Утюгу"):
        TEXT("Tab    Передай руль Утюгу");
    else if (Mode.Variant!=PosadkaLineup::Torp) Prompt=TEXT("Нужна Читырка");
    else if (!N.Active())
    {
        Status=Desk ? TEXT("Сними номер над прачечной"):TEXT("Проверь подкладку сумки");
        Detail=TEXT("Утюг    •    Мотель «Старлет»");
        Prompt=Mode.CanEnterStarlet() ? TEXT("E    В стоящей Читырке или пешком"):
            Mode.Walker ? TEXT("Остановись и встань на землю"):TEXT("Сначала останови Читырку");
        Note=TEXT("I    Читка из машины");
    }
    else if (N.Now==Step::Desk)
    {
        Status=N.Loud ? TEXT("За кухней слышали сирену"):TEXT("На стойке нет ключа");
        Detail=TEXT("В прачечной погас свет");
        Prompt=TEXT("1    Позвонить администратору");
        Note=TEXT("2    Помочь вернуть свет");
    }
    else if (N.Now==Step::Wrap)
    {
        Status=TEXT("Ноет ушибленная кисть");
        Detail=TEXT("Утюг поправляет повязку");
    }
    else if (N.Now==Step::Wire)
    {
        Status=TEXT("Подсвети щиток администратору");
        Detail=TEXT("Удерживай фонарик 0,65 с");
        const bool Late=N.T-N.Held>1.4+1.e-7;
        Prompt=!N.InWindow() ? TEXT("Жди бирюзовой полосы"):
            Late ? TEXT("Уже поздно. R    Повторить"):
            N.Held>0. ? TEXT("Не отпускай E"):TEXT("E    Нажми и держи");
        // Верхняя дорожка задаёт окно, нижняя показывает набранное время.
        constexpr float Scale=420.f/2.05f;
        Box(44,Top+134,420,5,FLinearColor(.15f,.19f,.21f));
        Box(44+.55f*Scale,Top+132,1.5f*Scale,9,Late ? Gold:Teal);
        Box(44+float(N.T)*Scale,Top+129,3,15,WhiteInk);
        Box(44,Top+154,420,5,FLinearColor(.15f,.19f,.21f));
        Box(44,Top+154,420.f*float(std::clamp(N.Held/.65,0.,1.)),5,Gold);
    }
    else if (N.Now==Step::Key)
    {
        Status=N.Helped ? TEXT("В прачечной снова горит свет"):TEXT("Администратор вышел на звонок");
        Detail=TEXT("Ключ от номера на стойке");
        Prompt=N.T>=.85-1.e-7 ? TEXT("E    Подойти к кровати"):TEXT("Администратор протягивает ключ");
    }
    else if (N.Now==Step::Bag)
    {
        Status=TEXT("В подкладке что-то тяжёлое");
        Detail=TEXT("Царёв спит. Не разбуди его.");
        Prompt=TEXT("E    Расстегнуть сумку");
    }
    else if (N.Now==Step::Unzip) Status=TEXT("Молния заела у самого шва");
    else if (N.Now==Step::Search)
    {
        Status=TEXT("Осмотри оба предмета");
        Detail=N.Seen&1 ? TEXT("1    Бронзовая птица    •    Осмотрена"):TEXT("1    Бронзовая птица");
        Prompt=N.Seen&2 ? TEXT("2    Диск    •    Осмотрен"):TEXT("2    Диск");
        Note=TEXT("Можно вернуться к любой находке");
    }
    else if (N.Now==Step::Study)
    {
        Status=N.Item==1 ? TEXT("Бронзовая птица"):TEXT("Диск из подкладки");
        Detail=N.Item==1 ? TEXT("На подставке клеймо «35»"):TEXT("Диск зашифрован");
        Prompt=N.T<1.12-1.e-7 ? TEXT("Рассмотри находку"):
            (N.Item|N.Seen)==3 ? TEXT("E    Обе находки изучены. Решить"):TEXT("E    Вернуться к сумке");
    }
    else if (N.Now==Step::Compare)
    {
        Status=N.Item==1 ? TEXT("Клеймо на подставке"):TEXT("Маркировка на диске");
        Detail=TEXT("A    Птица      •      D    Диск");
        Prompt=TEXT("E    Вернуться к решению");
        if (N.SameMark()) Note=TEXT("На обеих пятёрках один скол");
        else if (N.Compared) Note=N.Compared==1 ? TEXT("Проверь диск"):TEXT("Проверь подставку");
    }
    else if (N.Now==Step::Decide)
    {
        Status=N.SameMark() ? TEXT("На обоих «35»    •    E    Сравнить ещё"):TEXT("E    Сверить клейма на птице и диске");
        Detail=TEXT("1    Разбудить Царёва");
        Prompt=TEXT("2    Спрятать находку");
        if (N.Voice) Note=TEXT("3    Оставить голосовое и сумку у кровати");
    }
    else if (N.Ready())
    {
        if (Desk)
        {
            Status=N.Helped ? TEXT("Свет вернулся. Хозяин тебя запомнил."):TEXT("Номер получен по звонку");
            Detail=TEXT("Царёв уснул. Утюг дежурит у двери.");
        }
        else
        {
            Status=TEXT("Бронзовая птица и диск у друзей");
            Detail=N.Choice==1 ? TEXT("Царёв знает о находке"):
                N.Choice==2 ? TEXT("Только Утюг знает о находке"):TEXT("У кровати сумка и голосовое");
        }
        Prompt=TEXT("E    Принять исход");
    }
    Label(Status,44,Top+52,Status.Len()>39 ? 15:18,WhiteInk,430);
    Label(Detail,44,Top+80,Detail.Len()>39 ? 16:17,WhiteInk,430);
    Label(Prompt,44,Top+108,Prompt.Len()>39 ? 16:18,Gold,430);
    Label(Note,44,Top+136,Note.Len()>39 ? 15:17,WhiteInk,430);
}
