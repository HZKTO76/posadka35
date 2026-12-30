// Игровой диктофон. Амплитуды из того же PCM, который получает AudioComponent.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"

void APosadkaHud::DebtDirection(const APosadkaMode& Mode,float Top)
{
    const bool Kiosk=Mode.Chapters.Book.Page==2;
    const double D=Mode.ChapterDistance();
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    Box(26,Top,386,Warn ? 126:96,FLinearColor(.006f,.012f,.018f,.97f));
    Label(Kiosk ? TEXT("02   Ларёк у вокзала"):TEXT("01   Гаражи БПАН"),46,Top+20,18,FLinearColor(.9f,.93f,.94f),264);
    if (D>=0.) Label(FString::Printf(TEXT("%d м"),FMath::RoundToInt32(D)),327,Top+20,16,FLinearColor(1.f,.56f,.16f),76);
    const auto* Prompt=D<0. ? TEXT("Место не найдено"):D>45. ? TEXT("M   Найти место на карте"):
        Mode.Walker || !Mode.CanPassKey() || Mode.Variant!=PosadkaLineup::Torp ? TEXT("Остановись в Читырке"):
        !Mode.ChapterRole() ? TEXT("Tab   Передать руль Царёву"):
        Kiosk ? TEXT("E   Поговорить с Каспером"):TEXT("E   Забрать долг у Михи");
    Label(Prompt,46,Top+49,18,FLinearColor(.1f,.77f,.89f),345);
    Label(TEXT("I   Перейти к читке"),46,Top+77,15,FLinearColor(.58f,.68f,.73f),345);
    if (Warn) Label(Mode.ChapterWarning,46,Top+106,15,FLinearColor(1.f,.56f,.16f),345);
}

void APosadkaHud::DrawDebt(const APosadkaMode& Mode,float W,float H)
{
    using PosadkaDebt::Phase;
    const auto& D=Mode.Debt;
    const float X=W*.5f-429,Y=H-416;
    const FLinearColor TextInk(.91f,.94f,.95f),Teal(.10f,.80f,.82f),Amber(1.f,.55f,.16f),
                       Pale(.55f,.67f,.73f),Slate(.09f,.18f,.22f);
    Box(X,Y,858,378,FLinearColor(.005f,.012f,.021f,.97f));
    const auto LineAt=[&](const FString& LineText,float CY,float S,FLinearColor Ink)
    {
        Label(LineText,X+36,Y+CY,S,Ink,786);
    };
    const bool Shop=D.Kiosk;
    LineAt(Shop ? TEXT("02     /     ДВА БЕЗ ЛУКА            Вокзал     ·     Царёв"):
        TEXT("01     /     НА ГРАЖДАНКЕ            Бокс БПАН     ·     Царёв"),33,18,Teal);
    Box(X+36,Y+57,786,2,Slate);
    if (D.Now==Phase::Offer)
    {
        LineAt(Shop ? TEXT("Каспер    Я две взял. Без лука, как всегда."):TEXT("Миха    Я за таблетки ещё в аптеке должен."),95,24,TextInk);
        LineAt(Shop ? TEXT("Хозяин списал четыре и забрал всю смену. У тебя же диктофон работал?"):
            TEXT("Слушай, а сделаешь нам заставку к сходке? Дюше я сам занесу."),134,20,Pale);
        LineAt(Shop ? TEXT("1     Поверить Касперу и потребовать расчёт с хозяина"):
            TEXT("1     Отдать Дюше свою долю за Миху"),191,21,TextInk);
        LineAt(Shop ? TEXT("2     Взыскать недостачу с Каспера"):TEXT("2     Взять деньги у Михи"),234,21,TextInk);
        LineAt(Shop ? TEXT("3     Сверить чеки с записью у ларька"):TEXT("3     Собрать заставку из звуков бокса"),277,21,Teal);
        LineAt(TEXT("Backspace    К дороге"),339,16,Pale);
        return;
    }
    LineAt(Shop ? TEXT("Запись с перрона    /    Товарняк гудит в 22:14:30"):
        TEXT("Заставка для БПАН    /    Три щелчка гайковёрта"),91,21,TextInk);
    constexpr float Span=786.f;
    for (int I=0;I<D.Events();++I)
    {
        const float Left=X+36+Span*float(D.Start(I)/D.Length);
        Box(Left,Y+117,Span*float(D.Span()/D.Length),66,D.Has(I) ? FLinearColor(.02f,.24f,.23f):Slate);
    }
    for (int I=0;I<D.Bars;++I)
    {
        const float A=2.f+28.f*D.Peaks[I],U=(I+.5f)/D.Bars;
        Box(X+36+Span*U-1.5f,Y+150-A,3.f,A*2,U<=D.T/D.Length ? Teal:Pale);
    }
    Box(X+35+Span*float(D.T/D.Length),Y+112,2,76,Amber);
    if (D.Now==Phase::Listen)
    {
        const bool Lit=D.Window()>=0;
        if (Shop)
        {
            LineAt(D.Has(0) ? TEXT("Гудок отмечен. Слушай дальше."):
                Lit ? TEXT("E     Гудок!"):TEXT("Отметь начало гудка клавишей E"),223,23,Lit ? Amber:TextInk);
            LineAt(D.T>=4.65 ? TEXT("Касса печатает ещё один чек."):D.T>=2.7 && D.T<3.8 ?
                TEXT("За окном гудит товарняк."):TEXT("Слышны перестук колёс и шорох бумаги."),269,19,Pale);
        }
        else
        {
            LineAt(FString::Printf(TEXT("%s       %d / 3"),Lit ? TEXT("E     Щелчок!"):TEXT("Жми E после каждого щелчка"),D.Count()),223,23,Lit ? Amber:TextInk);
            LineAt(D.Knocks ? TEXT("Утюг оставил два удара. Ими можно закрыть один пропуск."):
                TEXT("Отпусти клавишу перед следующим ударом."),269,19,Pale);
        }
    }
    else if (D.Now==Phase::Check)
    {
        LineAt(D.Original ? TEXT("Миха прислал второй чек. Найди первый, за секунду до гудка."):
            TEXT("Найди в журнале Дюши повторное списание через 2 с после гудка."),215,20,TextInk);
        LineAt(D.Offset<0 ? TEXT("Касса отстаёт на 1 с."):D.Offset==1 ?
            TEXT("Касса спешит на 1 с."):TEXT("Касса спешит на 2 с."),250,18,Pale);
        for (int I=1;I<=2;++I)
            Label(FString::Printf(TEXT("[%d]    22:14:%02d    ·    Две без лука"),I,D.Receipt(I)),
                X+36+400*(I-1),Y+288,21,Amber,380);
    }
    else if (D.Now==Phase::Ready)
    {
        LineAt(Shop ? TEXT("Царёв    Один заказ, два списания. Верни ему смену."):
            D.UsedKnocks() ? TEXT("Царёв    Вот тут пусто. Утюг, выручай."):TEXT("Миха    К утру весь ряд так стучать будет."),224,23,TextInk);
        LineAt(Shop ? TEXT("E     Отдать Касперу копию записи"):
            TEXT("E     Отдать заставку и закрыть долг Михи"),269,21,Teal);
    }
    else
    {
        LineAt(Shop ? (D.Answer ? (D.Original ? TEXT("У Михи уже есть этот чек. Нужен первый."):TEXT("Этот чек пробили до гудка.")):TEXT("Гудок остался без метки.")):
            TEXT("В заставке остались пропуски."),224,23,Amber);
        LineAt(TEXT("Попробуй ещё раз или вернись к разговору."),269,19,Pale);
    }
    LineAt(TEXT("R    С начала                 Backspace    К разговору"),339,16,Pale);
}
