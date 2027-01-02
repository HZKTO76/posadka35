#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"

void APosadkaHud::BeatDirection(const APosadkaMode& Mode,float Top)
{
    const auto& V=Mode.BeatRide;
    const auto& B=Mode.Chapters.Book;
    const FLinearColor WhiteInk(.92f,.95f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 152:182,FLinearColor(.006f,.013f,.021f,.94f));
    const int M=FMath::RoundToInt32(std::max(0.,V.Taken ? V.To:V.From));
    const FString Distance=(V.Taken ? V.To:V.From)<0. ? FString(TEXT("M    Карта")):
        V.Taken ? FString::Printf(TEXT("M    ЦРБ    %d м"),M):FString::Printf(TEXT("M    Турцентр    %d м"),M);
    Label(TEXT("18    /    НЕ ВЫКЛЮЧАЙ БИТ"),44,Top+22,17,Teal,274);
    Label(Distance,319,Top+22,15,Teal,158);
    FString Voice,Reply,Tip;
    if (V.Playing())
    {
        Voice=FString(TEXT("Царёв     "))+UTF8_TO_TCHAR(V.LeadIn());
        Reply=FString(TEXT("Утюг     "))+UTF8_TO_TCHAR(V.Answer(V.Track(B)));
        if (!V.Hit) Reply=V.T<4.2-1.e-6 ? FString(TEXT(" ")):FString(TEXT("Утюг     "))+UTF8_TO_TCHAR(V.Silence());
        Tip=V.Window() ? TEXT("E    Подхватить строку"):V.Hit ? TEXT("Царёв отбивает такт"):
            V.T<2.4 ? TEXT("Слушай, где он запнётся"):TEXT("Пауза");
        Label(Voice,44,Top+54,19,WhiteInk,430);
        Label(Reply,44,Top+84,18,WhiteInk,430);
        Label(Tip,44,Top+117,17,Gold,308);
        Label(TEXT("R    Ещё раз"),360,Top+117,15,WhiteInk,112);
        Box(44,Top+136,426,4,FLinearColor(.15f,.19f,.21f));
        Box(44+426*2.4f/5.2f,Top+136,426*1.8f/5.2f,4,Teal);
        Box(44+float(V.T/5.2)*426,Top+133,3,10,Gold);
    }
    else
    {
        Voice=V.Taken ? FString::Printf(TEXT("Утюг за рулём    /    Ответил %d из %d"),V.Answers,V.Line):
            B.First(17) ? TEXT("Царёв     Забери ключи. Рука не держит."):
            TEXT("Царёв     Ты же весь мокрый. Верни куртку.");
        if (!Mode.ChapterRole())
        {
            Voice=TEXT("Царёв     Брат, веди ты.");
            Tip=Mode.CanPassKey() ? TEXT("Tab    Передай руль Утюгу"):
                Mode.Walker ? TEXT("F    Вернись в Читырку для смены"):TEXT("Остановись и передай ключи");
        }
        else if (Mode.Variant!=PosadkaLineup::Torp) Tip=TEXT("Нужна Читырка");
        else if (Mode.Walker) Tip=TEXT("F    Сядь за руль Читырки");
        else if ((V.Taken ? V.To:V.From)<0.) Tip=TEXT("Сверься с картой");
        else if (!V.Taken)
        {
            Reply=TEXT("Утюг     Смотри на меня. Давай наш припев.");
            Tip=V.From>32. ? TEXT("Вернись на стоянку у моста"):Mode.CanPassKey() ?
                TEXT("E    Включить бит и ехать в ЦРБ"):TEXT("Остановись у турцентра");
        }
        else if (V.Line==3 && V.To<25.)
        {
            Reply=V.Duet() ? TEXT("Царёв     Второй ключ… у меня. Я помню."):
                TEXT("Утюг     Слышите? Ему нужен врач!");
            Tip=V.Parked ? (Mode.CanPassKey() ? TEXT("E    Позвать дежурного"):TEXT("Остановись у приёмного покоя")):
                V.To<6. ? TEXT("Встань по ходу на восток у правой кромки"):
                V.Side>0. ? TEXT("Правее, к приёмному покою"):TEXT("Левее, к приёмному покою");
        }
        else
        {
            Reply=V.Line==0 && V.From<35. ? TEXT("Впереди место для разворота налево"):
                V.Line==3 ? TEXT("Справа у больницы ждёт дежурный"):TEXT("E    Отвечай в паузах между строк");
            Tip=Mode.CanPassKey() ? TEXT("Backspace    Сбросить поездку"):TEXT("К районной больнице");
        }
        Label(Voice,44,Top+55,18,WhiteInk,430);
        Label(Reply,44,Top+86,17,WhiteInk,430);
        Label(Tip,44,Top+120,18,Gold,430);
    }
    Label(Mode.ChapterWarning,44,Top+160,16,Gold,430);
}
