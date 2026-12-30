#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaFirstCamera.h"

void APosadkaHud::RowDirection(const APosadkaMode& Mode,float Top)
{
    const auto& B=Mode.Chapters.Book;
    const bool Phone=B.Page==14;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f);
    const auto D=Mode.ChapterDistance();
    Box(26,Top,445,Mode.ChapterWarning.IsEmpty() ? 153:186,FLinearColor(.006f,.013f,.021f,.97f));
    Label(Phone ? TEXT("14    /    ДЕСЯТЬ ТЫСЯЧ"):TEXT("13    /    ПЕРВЫЙ РЯД"),44,Top+24,17,Cool,397);
    Label(Phone ? TEXT("Батя звонит. Останься у ДК"):TEXT("На площадке у ДК собираются свои"),44,Top+55,18,Paper,397);
    Label(Mode.RowScene.NoStage ? TEXT("Нет площадки   •   I   Читка"):
        D>=0. ? FString::Printf(TEXT("M    Дом культуры    %d м"),FMath::RoundToInt32(D)):
        TEXT("Нет отметки ДК   •   I   Читка"),44,Top+88,16,Paper,397);
    Label(!Mode.ChapterRole() ? TEXT("Tab   Передай телефон Царёву"):
        !(D>=0. && D<=45.) ? TEXT("Подъедь к ДК"):
        Mode.Walker || !Mode.CanPassKey() || Mode.Variant!=PosadkaLineup::Torp ? TEXT("Остановись в Читырке"):
        Phone ? TEXT("E    Ответить Бате"):TEXT("E    Выйти к ребятам"),44,Top+124,18,Gold,397);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+163,17,Gold,397);
}

void APosadkaHud::DrawRow(const APosadkaMode& Mode,float W,float H)
{
    using PosadkaRow::Part;
    const auto& V=Mode.RowScene;
    const auto& B=Mode.Chapters.Book;
    const auto& S=V.Scene;
    const bool Phone=B.Page==14;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f),Dim(.68f,.75f,.82f);
    const float Mid=W*.5f;
    if (V.Live())
    {
        const auto Crop=PosadkaFirst::Gate(W,H);
        Box(0,0,W,Crop.Band,FLinearColor::Black);
        Box(0,H-Crop.Band,W,Crop.Band,FLinearColor::Black);
        if (Crop.Side>0)
        {
            Box(0,Crop.Band,Crop.Side,H-2*Crop.Band,FLinearColor::Black);
            Box(W-Crop.Side,Crop.Band,Crop.Side,H-2*Crop.Band,FLinearColor::Black);
        }
        Label(S.Friend ? TEXT("13    /    УТЮГ"):TEXT("13    /    ЦАРЁВ"),Mid-570,36,17,Gold,238);
        Label(TEXT("R   Повтор     Backspace   Выйти"),Mid+310,36,16,Dim,271);
        if (S.Window())
        {
            Label(S.Pick==3 ? TEXT("E    Дать слово первому ряду"):
                S.Pick==2 ? TEXT("E    Читать без колонки"):
                S.Friend ? TEXT("E    Взять микрофон"):TEXT("E    Передать микрофон"),Mid,34,22,Cool,520,true);
            Box(Mid-214,56,428.f*float(std::clamp((7.1-S.T)/1.2,0.,1.)),3,Cool);
        }
        const char* Line=S.T>=.40 && S.T<3.86 ? S.Opening():
            S.T>=4.1 && S.T<5.81 ? S.Bridge():S.T>=7.4 && S.T<10.81 ? S.Reply():nullptr;
        if (Line)
        {
            FString Words=S.T<7.4 ? TEXT("Царёв     "):S.Answers() ? TEXT("Утюг     "):
                S.Pick==3 && S.Hit ? TEXT("Первый ряд     "):TEXT("Царёв     ");
            Words+=UTF8_TO_TCHAR(Line);
            Label(Words,Mid,H-36,22,Paper,1010,true);
        }
        return;
    }
    const float X=Mid-440,Y=H*.5f-202;
    Box(X,Y,880,404,FLinearColor(.006f,.013f,.021f,.99f));
    const auto Say=[&](const FString& Words,int Dy,int Size,FLinearColor Ink)
    {
        Label(Words,X+32,Y+Dy,float(Size),Ink,816);
    };
    Say(Phone ? TEXT("14    /    ДЕСЯТЬ ТЫСЯЧ     •     БАТЯ"):TEXT("13    /    ПЕРВЫЙ РЯД     •     БПАН"),36,18,Cool);
    if (V.Now==Part::Menu)
    {
        const auto O=B.OptionsNow();
        const auto* Memory=B.Recall();
        Say(*Memory ? UTF8_TO_TCHAR(Memory):TEXT("Батя просит отойти подальше от сцены."),93,19,Paper);
        Say(Phone ? TEXT("Кто услышит разговор?"):TEXT("Колонка греется. Кому отдать последнюю строку?"),148,22,Gold);
        for (int I=1;I<=O.Count();++I)
            Say(FString::Printf(TEXT("%d     %s"),I,UTF8_TO_TCHAR(O.Label(I))),156+I*48,20,I==3 ? Cool:Paper);
        Say(TEXT("Backspace    Выйти"),363,17,Dim);
    }
    else if (V.Now==Part::Phone)
    {
        Say(S.Pick==1 ? TEXT("На громкой связи"):S.Pick==2 ? TEXT("В трубке"):TEXT("Свободный канал    /    Ожидание"),97,19,Dim);
        Say(S.T<1.1 ? TEXT("Батя    Царь, ты один?"):
            S.T<3.6 ? TEXT("Батя    За одну сумку плачу десять тысяч. Долларов."):
            S.T<5.6 ? TEXT("Батя    Камера хранения в турцентре. Когда там…"):
            S.T<7.25 ? TEXT("Второй голос    Скажи, до отбоя. Только вдвоём."):
            S.T<9. ? TEXT("Батя    До отбоя. Бери своего."):
            TEXT("Царёв    Я тебя понял."),158,24,Paper);
        Box(X+32,Y+211,816,4,Dim);
        Box(X+32,Y+211,float(81.6*S.T),4,Cool);
        if (S.Pick==3)
        {
            Box(X+480.8f,Y+204,97.92f,18,Gold);
            Say(S.Hit ? TEXT("Голос сохранён"):S.T<5.5-1.e-6 ? TEXT("Подожди, пока Бате подскажут"):
                S.T<6.7-1.e-6 ? TEXT("E    Сохранить реплику"):TEXT("Остался только звонок"),273,22,Gold);
        }
        Say(TEXT("R    Сначала      Backspace    Выйти"),363,17,Dim);
    }
    else
    {
        Say(Phone ? TEXT("После звонка"):TEXT("После последней строки"),99,22,Paper);
        Say(Phone ? (V.Outcome(true)==3 ? TEXT("Утюг забрал дорожку. Сумма осталась между Царёвым и Батей."):
            S.Pick==1 ? TEXT("Утюг   «Слышал второго? Он знал, что нас двое»."):TEXT("Утюг услышал только твою сторону разговора.")):
            S.Refusal ? TEXT("Царёв удаляет ролик при друге. Утюг остаётся рядом."):
            !S.Hit ? TEXT("Передача сорвалась. Царёв закончил куплет один."):
            S.Pick==3 ? TEXT("На второй дорожке остался разговор за сценой."):
            S.Pick==1 ? TEXT("Царёв и Утюг вытянули припев без колонки."):TEXT("Царёв закончил куплет один."),172,22,Gold);
        Say(TEXT("E    Принять      R    Повторить      Backspace    Выйти без записи"),363,18,Dim);
    }
}
