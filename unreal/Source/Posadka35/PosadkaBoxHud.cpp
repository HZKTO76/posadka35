#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"

void APosadkaHud::BoxDirection(const APosadkaMode& Mode,float Top)
{
    using namespace PosadkaBox;
    const auto& B=Mode.Chapters.Book;
    const auto& R=Mode.BoxRun;
    const auto& P=R.Here;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f),Dim(.68f,.75f,.82f);
    Box(26,Top,435,Mode.ChapterWarning.IsEmpty() ? 156.f:184.f,FLinearColor(.006f,.013f,.021f,.97f));
    const auto Row=[&](const FString& T,float Y,FLinearColor C){ Label(T,44,Top+Y,17,C,396); };
    if (!Mode.ChapterWarning.IsEmpty()) Row(Mode.ChapterWarning,163,Gold);
    const bool Stop=!Mode.Walker && Mode.CanPassKey() && Mode.Variant==PosadkaLineup::Torp;
    if (B.Page==11)
    {
        Row(TEXT("11   /   ОДИН УДЛИНИТЕЛЬ"),22,Cool);
        Row(B.First(10) ? TEXT("Прошли сами. Осталось 6 000 ₽"):
            B.FullFare() ? TEXT("Миха взял 3 000 ₽. Осталось 3 000 ₽"):
            TEXT("Миха вспомнил про таблетки. Вызов за его счёт"),55,Paper);
        Row(TEXT("Встреться с ребятами у боксов БПАН"),88,Dim);
        const auto M=Mode.ChapterDistance();
        Row(!(M>=0 && M<=45.) ? TEXT("M   Гараж на карте"):
            Stop ? TEXT("E   Разобрать покупки"):TEXT("Остановись в Читырке"),126,Gold);
        return;
    }
    Row(TEXT("10   /   ДВА ПАЛЬЦА"),22,Cool);
    if (Mode.Walker || Mode.Variant!=PosadkaLineup::Torp)
    {
        Row(TEXT("Нужна Читырка"),55,Paper);
        Row(TEXT("Попроси друга провести тебя через двор"),88,Dim);
        Row(TEXT("M   Гараж на карте"),126,Gold);
        return;
    }
    if (!R.Running())
    {
        Row(FString::Printf(TEXT("К первой паре конусов    %d м"),FMath::RoundToInt32(P.StartDistance())),55,Paper);
        Row(TEXT("Встань носом на север вдоль боксов"),88,Dim);
        Row(P.StartDistance()>45. ? TEXT("M   Гараж на карте"):
            !R.Ready ? TEXT("Вернись ко въезду   •   I   Читка"):
            !P.Aligned() ? TEXT("Встань между конусами на въезде"):
            !Stop ? TEXT("Остановись в Читырке"):TEXT("E   Попросить напарника показать путь"),126,Gold);
        return;
    }
    if (R.Now==Phase::Scrape)
    {
        Row(TEXT("Зацепили днищем. Остановись."),55,Paper);
        Row(B.Choice[1]==2 ? TEXT("Миха   •   3 000 ₽ за выезд"):TEXT("Миха   •   За лекарства помогу бесплатно"),88,Dim);
        Row(Stop && P.S>=1. && P.S<=30. && std::abs(P.B)<=2. ?
            TEXT("E   Позвать Миху     Backspace   Отменить"):TEXT("Остановись или отмени заезд   Backspace"),126,Gold);
        return;
    }
    if (R.Now==Phase::Miss)
    {
        Row(TEXT("Вышли из коридора или превысили 12 км/ч"),55,Paper);
        Row(TEXT("Вернись к первой паре конусов"),88,Dim);
        Row(TEXT("Backspace   Отменить заезд"),126,Gold);
        return;
    }
    const auto S=R.Tell();
    Row(S==Signal::Left ? TEXT("Левее"):S==Signal::Right ? TEXT("Правее"):
        S==Signal::Brake ? TEXT("Тормози"):S==Signal::Clear ? TEXT("Прошли!"):TEXT("Тихо, держи прямо"),55,Gold);
    Row(FString::Printf(TEXT("Пройдено    %d / 2       До финиша    %d м"),R.Passed,
        FMath::RoundToInt32(std::max(0.,23.-P.S))),88,Paper);
    Row(R.ParkedAtEnd() && Stop ? TEXT("E   Припарковаться у боксов"):
        R.Passed==2 ? TEXT("Встань у дальней пары конусов"):
        TEXT("До 8 км/ч     Backspace   Отменить"),126,Dim);
}

void APosadkaHud::DrawBoxMenu(const APosadkaMode& Mode,float W,float H)
{
    const float X=W*.5f-405,Y=H*.5f-210;
    const auto& B=Mode.Chapters.Book;
    const auto& Set=Mode.CheckSet;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f),Dim(.68f,.75f,.82f);
    Box(X,Y,810,420,FLinearColor(.006f,.012f,.018f,.99f));
    Box(X,Y,4,420,Cool);
    const auto Row=[&](const FString& T,float V,float Size,FLinearColor C){Label(T,X+36,Y+V,Size,C,738);};
    if (!Set.Active && Set.T<=0.)
    {
        Row(TEXT("11   /   ОДИН УДЛИНИТЕЛЬ      •      БПАН ХАРОВСК"),39,18,Cool);
        Row(B.FullFare() ? TEXT("После проводки и эвакуатора осталось 3 000 ₽"):
            TEXT("После ремонта проводки осталось 6 000 ₽"),98,22,Paper);
        Row(B.Extra(6) ? TEXT("Утюг    Ты слышал, как у Сани кассета щёлкает?"):
            B.Extra(7) ? TEXT("Утюг    А давай с того, что ты на билете записал?"):
            TEXT("Утюг    Запишемся в куртках. Я здесь зимовать собирался."),143,18,Dim);
        const auto O=B.OptionsNow();
        for (int I=1;I<=O.Count();++I)
            Row(FString::Printf(TEXT("%d     %s"),I,UTF8_TO_TCHAR(O.Label(I))),161+I*46,20,I==3 ? Cool:Paper);
        if (O.Count()==3) Row(TEXT("За три чистых входа ребята дадут два микрофона на вечер"),336,17,Gold);
        Row(TEXT("Backspace   Выйти"),385,16,Dim);
        return;
    }
    Row(Set.Tape ? TEXT("БПАН   /   ПРОБА ЗВУКА     •     КАССЕТА САНИ"):
        TEXT("БПАН   /   ПРОБА ЗВУКА     •     ЧЕТЫРЕ ТАКТА НА БИЛЕТЕ"),39,18,Cool);
    Row(Set.Active ? (Set.Window() ? TEXT("E    Дай вход"):TEXT("Слушай сигнал. Нажми E на подсветке")):
        Set.Success() ? TEXT("Две дорожки чистые. Забирайте микрофоны."):
        TEXT("Канал пропал. Можно повторить или вернуться к покупкам."),97,23,Paper);
    const int Current=Set.Resolved();
    for (int I=0;I<3;++I)
    {
        const float Left=X+36+I*250;
        const bool Hit=(Set.Hits&(1<<I))!=0;
        const auto Colour=Hit ? Cool:I<Current ? Gold:Dim;
        Label(I==0 ? TEXT("Царёв    L"):I==1 ? TEXT("Утюг    R"):TEXT("Вместе    L + R"),
            Left,Y+165,20,Colour,221);
        Label(Hit ? TEXT("Есть"):I<Current ? TEXT("Пропуск"):Set.Window()==(1<<I) ? TEXT("E   Сейчас"):TEXT("Ожидание"),
            Left,Y+204,18,Colour,221);
        Box(Left,Y+229,218,4,Colour);
    }
    Box(X+36,Y+277,718,6,Dim);
    for (int I=0;I<3;++I)
        Box(X+36+float(Set.At(I)*71.8),Y+269,float(Set.Width*71.8),22,(Set.Hits&(1<<I)) ? Cool:Gold);
    Box(X+35+float(Set.T*71.8),Y+262,3,37,Paper);
    Row(Set.Active ? TEXT("R   Сначала      Backspace   Выйти"):
        Set.Success() ? TEXT("E   Забрать микрофоны      R   Повторить"):
        TEXT("R   Повторить      E   К покупкам      Backspace   Выйти"),369,18,Dim);
}
