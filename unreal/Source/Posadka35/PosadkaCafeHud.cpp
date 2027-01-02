// Субтитры и подсказки поездки у «Кубены». Карта использует те же POI.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaLineup.h"

void APosadkaHud::DrawCafe(const APosadkaMode& Mode,float W,float H)
{
    const auto& Take=Mode.Cafe;
    const FLinearColor Paper(.91f,.94f,.95f),Cool(.1f,.77f,.89f),Gold(1.f,.56f,.16f),
                       Panel(.006f,.012f,.018f,.97f),Dim(.58f,.68f,.73f);
    const auto Mid=W*.5f;
    if (Take.Open)
    {
        const auto Gate=PosadkaFirst::Gate(W,H);
        Box(0,0,W,Gate.Band,FLinearColor::Black);
        Box(0,H-Gate.Band,W,Gate.Band,FLinearColor::Black);
        if (Gate.Side>0)
        {
            Box(0,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
            Box(W-Gate.Side,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
        }
        Label(Take.Return ? TEXT("09  /  У КОФЕЙНИ ПУСТО"):TEXT("ПРОЛОГ  /  ДВА КОРОТКИХ"),Mid-580,36,17,Gold,252);
        Label(TEXT("R   Повтор     Backspace   Выйти"),Mid+324,36,16,Dim,266);
        if (Take.Window())
        {
            Label(UTF8_TO_TCHAR(Take.Action()),Mid,34,23,Cool,510,true);
            Box(Mid-236,56,472.f*float((Take.End-Take.T)/(Take.End-Take.Signal)),3,Cool);
        }
        else if (Take.T<4.85)
        {
            const auto* Prompt=Take.Hit ? TEXT("Успел"):!Take.Missed() ? TEXT("Жди сигнала"):
                Take.Return ? TEXT("Номер не сверили"):TEXT("Осталось голосовое");
            Label(Prompt,Mid,36,18,Take.Hit ? Cool:Dim,510,true);
        }
        Label(UTF8_TO_TCHAR(Take.Subtitle()),Mid,H-36,23,Paper,960,true);
        return;
    }
    if (Mode.bCafeMenu)
    {
        const auto X=Mid-344,Y=H*.5f-135;
        Box(X,Y,688,270,Panel);
        Box(X,Y,4,270,Gold);
        Label(TEXT("У «Кубены»   /   Утюг"),X+33,Y+37,19,Gold,620);
        Label(TEXT("Денег нет. Читырка у кофейни. Что оставить Царёву?"),X+33,Y+80,23,Paper,620);
        const auto Options=Mode.Chapters.Book.OptionsNow();
        for (int N=1;N<=3;++N)
            Label(FString::Printf(TEXT("%d     %s"),N,UTF8_TO_TCHAR(Options.Label(N))),X+33,Y+91+36*N,20,Cool,620);
        Label(TEXT("Backspace   К дороге"),X+33,Y+237,17,Dim,620);
    }
}

void APosadkaHud::CafeDirection(const APosadkaMode& Mode,float Top)
{
    const FLinearColor Paper(.91f,.94f,.95f),Cool(.1f,.77f,.89f),Gold(1.f,.56f,.16f),
                       Panel(.006f,.012f,.018f,.94f),Dim(.58f,.68f,.73f);
    const auto& Trip=Mode.CafeRoad;
    const double D=Mode.ChapterDistance();
    const bool bUtug=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
    const bool bNeedFriend=!Trip.Active() || Trip.WantsFriend();
    const bool bNear=D>=0 && D<=(Trip.Active() ? 35.:45.);
    const FString Goal=Trip.Active() ? FString(UTF8_TO_TCHAR(Trip.Aim())):FString(TEXT("Кофейня у «Кубены»"));
    const auto& Key=Mode.Starter;
    const auto* Prompt=D<0 ? TEXT("Точка недоступна"):
        !bNear ? TEXT("M   Найти отметку на карте"):
        !Mode.CanPassKey() || Mode.Walker || Mode.Variant!=PosadkaLineup::Torp ? TEXT("Остановись в Читырке"):
        Mode.CafeHandoff ? TEXT("Tab   Повторить передачу Царёву"):
        bUtug!=bNeedFriend ? (bNeedFriend ? TEXT("Tab   Передать руль Утюгу"):TEXT("Tab   Передать руль Царёву")):
        Key.Active() ? (Key.Window() ? TEXT("Схватило! Отпусти E"):TEXT("Держи E до вспышки")):
        Key.Missed ? TEXT("Заглохла. Снова удерживай E"):
        !Trip.Active() ? TEXT("E   Начать сцену у окна"):Trip.Next==PosadkaCafe::Stop::Advance ? TEXT("E   Получить аванс"):
        Trip.Next==PosadkaCafe::Stop::Lot ? TEXT("Удерживай E   Завести Читырку"):TEXT("E   Завершить поездку");
    const bool bWarn=!Mode.ChapterWarning.IsEmpty();
    const FString Distance=D<0 ? FString{}:FString::Printf(TEXT("%d м"),FMath::RoundToInt32(D));
    Box(26,Top,386,bWarn ? 126:96,Panel);
    Label(Goal,46,Top+20,17,Paper,267);
    Label(Distance,333,Top+20,16,Gold,70);
    Label(Prompt,46,Top+49,18,Cool,345);
    if (Key.Active())
    {
        Box(46,Top+71,340,6,Dim);
        Box(46,Top+71,340.f*float(Key.T/Key.Limit()),6,Key.Window() ? Cool:Gold);
    }
    else Label((Trip.Active() || Mode.CafeHandoff) ? TEXT("Backspace   Вернуться к выбору"):TEXT("I   Перейти к читке"),46,Top+77,15,Dim,345);
    if (bWarn) Label(Mode.ChapterWarning,46,Top+106,15,Gold,345);
}
