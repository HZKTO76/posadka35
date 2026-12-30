#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaWard.h"

void APosadkaHud::WardDirection(const APosadkaMode& Mode,float Top)
{
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=21) return;
    const auto& V=Mode.WardRun;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 154:183,FLinearColor(.006f,.013f,.021f,.94f));
    Label(TEXT("21    /    ПАЛАТА С ВИДОМ"),44,Top+22,17,Teal,238);
    FString Cue,Voice,Hint,Action;
    if (!Mode.ChapterRole()) Action=TEXT("Tab    Передай управление Утюгу");
    else if (Mode.Variant!=PosadkaLineup::Torp) Action=TEXT("Нужна Читырка");
    else if (V.Open())
    {
        Cue=TEXT("R    Повтор    •    Backspace    Отмена");
        if (V.Review())
        {
            Voice=V.Caught ? TEXT("Утюг удержал раму. Царёв в безопасности."):TEXT("Медбрат успел. Утюг повредил кисть.");
            Hint=V.Knock ? TEXT("Царёв узнал твой ответ на стук"):TEXT("Царёв так и не услышал ответа");
            Action=TEXT("E    Сохранить исход");
        }
        else
        {
            if (V.Between(V.T,1.9,3.2)) Voice=TEXT("Царёв     Ты вторую строчку забыл.");
            else if (V.Between(V.T,5.8,6.96)) Voice=V.Caught ?
                TEXT("Утюг     Ты сам её допоёшь."):TEXT("Утюг     Нормально. Вези его!");
            else if (V.T<1.9) Voice=TEXT("Два стука по борту каталки");
            else if (V.T>=3.45-1.e-6 && V.T<4.8-1.e-6) Voice=TEXT("Выстрел. Колёса ударились о край.");
            if (V.T<3.45-1.e-6)
            {
                Hint=V.Knock ? TEXT("Он услышал. Будет ещё 0,30 с на захват."):
                    V.T<2.4-1.e-6 ? TEXT("Можешь ответить, чтобы выиграть время"):TEXT("Следи за краем ступени");
                Action=V.Knock || V.T>=2.4-1.e-6 ? TEXT("Отпусти E. После удара схвати раму"):
                    V.CanKnock() ? TEXT("E    Ответить на двойной стук"):TEXT("Слушай Царёва");
            }
            else if (V.T<4.8-1.e-6)
            {
                Hint=V.Braced ? TEXT("Удерживай до конца полосы"):TEXT("Каталка покатилась!");
                Action=V.Braced ? TEXT("Держи E"):V.CanGrab() ? TEXT("Зажми E заново! Лови раму"):TEXT("Медбрат тянется к раме");
            }
            else Action=V.Caught ? TEXT("Отпусти E. Каталка под контролем"):TEXT("Медбрат подхватил. Болит кисть.");
            if (V.T<4.8-1.e-6)
            {
                // Короткая зона ответа, захват и участок удержания до отметки 4,8 с.
                constexpr float Scale=88.f;
                Box(44,Top+137,4.8f*Scale,5,FLinearColor(.15f,.19f,.21f));
                Box(44+1.43f*Scale,Top+135,.97f*Scale,9,V.Knock ? Gold:Teal);
                Box(44+3.45f*Scale,Top+135,float(V.LastGrip()-3.45)*Scale,9,Teal);
                Box(44+float(V.LastGrip())*Scale,Top+135,float(4.8-V.LastGrip())*Scale,9,Gold);
                Box(44+float(V.T)*Scale,Top+132,3,15,WhiteInk);
            }
        }
    }
    else if (Mode.Walker && !V.Parked) Action=TEXT("F    Вернись в Читырку");
    else if (Mode.Walker)
    {
        if (V.HandleM>=0.) Cue=FString::Printf(TEXT("До ручек    %.1f м"),V.HandleM);
        Voice=TEXT("Обойди капот и подойди к изголовью");
        if (!V.Ready) Action=TEXT("Освободи место для каталки");
        else if (!V.Ground) Action=TEXT("Встань на землю");
        else if (V.AtGrip) Action=TEXT("E    Помочь Царёву");
        else
        {
            Hint=TEXT("За изголовьем повернись к Царёву");
            if (V.HandleM>2.5) Action=TEXT("К каталке у приёмного покоя");
            else if (std::abs(V.Side)>.30) Action=V.Side>0. ? TEXT("Правее, к середине рамы"):TEXT("Левее, к середине рамы");
            else if (V.Back>1.9) Action=TEXT("Подойди ближе к ручкам");
            else if (V.Back<1.52) Action=TEXT("Полшага назад");
            else Action=TEXT("Остановись и посмотри на каталку");
        }
    }
    else
    {
        if (V.Distance>=0.) Cue=FString::Printf(TEXT("M    ЦРБ    %d м"),FMath::RoundToInt32(V.Distance));
        if (V.Parked)
        {
            Hint=TEXT("Каталка впереди, справа от дороги");
            Action=Mode.CanPassKey() ? TEXT("F    Выйди из Читырки"):TEXT("Останови машину");
        }
        else if (V.Distance>=0. && V.Distance<25.)
        {
            Voice=FString::Printf(TEXT("%s %.1f м    •    %s %.1f м"),V.Ahead>0. ? TEXT("Назад"):TEXT("Вперёд"),
                std::abs(V.Ahead),V.Right>0. ? TEXT("левее"):TEXT("правее"),std::abs(V.Right));
            Hint=TEXT("Оставь проезд перед каталкой");
            if (std::abs(V.Heading)>1.57) Action=TEXT("Развернись. Стоянка справа по ходу");
            else if (std::abs(V.Heading)>.139627)
                Action=FString::Printf(TEXT("Нос машины %s на %d°"),V.Heading>0. ? TEXT("левее"):TEXT("правее"),
                    FMath::RoundToInt32(std::abs(V.Heading)*57.29578));
            else Action=TEXT("Выровняй машину по ходу дороги");
        }
        else
        {
            Voice=UTF8_TO_TCHAR(B.Recall());
            Hint=TEXT("Сумка у тебя. В ЦРБ ждёт Царёв.");
            Action=TEXT("К приёмному покою через переезд");
        }
    }
    Label(Cue,284,Top+22,14,Teal,190);
    Label(Voice,44,Top+54,18,WhiteInk,430);
    Label(Hint,44,Top+84,17,WhiteInk,430);
    Label(Action,44,Top+115,18,Gold,430);
    Label(Mode.ChapterWarning,44,Top+164,16,Gold,430);
}
