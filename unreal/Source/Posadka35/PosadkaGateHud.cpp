#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaLineup.h"

void APosadkaHud::DrawGate(const APosadkaMode& Mode,float W,float H)
{
    using PosadkaGate::Desk;
    const auto& Visit=Mode.Gate;
    const auto& B=Mode.Chapters.Book;
    const auto& S=Visit.Scene;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f),
        Panel(.006f,.012f,.018f,.98f),Dim(.68f,.75f,.82f);
    const float Mid=W*.5f;
    if (S.Open)
    {
        const auto Screen=PosadkaFirst::Gate(W,H);
        Box(0,0,W,Screen.Band,FLinearColor::Black);
        Box(0,H-Screen.Band,W,Screen.Band,FLinearColor::Black);
        if (Screen.Side>0)
        {
            Box(0,Screen.Band,Screen.Side,H-2*Screen.Band,FLinearColor::Black);
            Box(W-Screen.Side,Screen.Band,Screen.Side,H-2*Screen.Band,FLinearColor::Black);
        }
        Label(TEXT("08    /    СТОЛЬКО ЗИМ"),Mid-570,36,17,Gold,242);
        Label(TEXT("R   Повтор     Backspace   Выйти"),Mid+310,36,16,Dim,271);
        if (S.Window())
        {
            Label(TEXT("E    Ответить на два коротких"),Mid,34,22,Cool,506,true);
            Box(Mid-214,56,428.f*float(std::max(0.,4.-S.T)),3,Cool);
        }
        else if (S.T>=2.10 && S.T<4.12)
            Label(S.Hit ? TEXT("В такт"):TEXT("Слушай стук"),Mid,36,18,Paper,365,true);
        const char* Line=S.T>=.30 && S.T<2.10 ? S.Opening():S.T>=4.15 && S.T<6.7 ? S.Answer():
            S.T>=6.85 && S.T<9.83 ? S.Closing():nullptr;
        if (Line)
        {
            FString Words=S.T>=4.15 && S.T<6.7 ? TEXT("Царёв     "):TEXT("Утюг     ");
            Words+=UTF8_TO_TCHAR(Line);
            Label(Words,Mid,H-36,22,Paper,986,true);
        }
        return;
    }
    const float X=Mid-397,Y=H*.5f-190;
    Box(X,Y,794,380,Panel);
    Box(X,Y,4,380,Cool);
    auto Row=[&](const FString& T,float V,float Size,FLinearColor Col){Label(T,X+36,Y+V,Size,Col,718);};
    if (Visit.Menu==Desk::Ticket)
    {
        Row(TEXT("07     /     МИНУТЫ ДО ЗВОНКА      •      АВТОСТАНЦИЯ"),38,17,Gold);
        Row(TEXT("Утюг     Брат, выпустят раньше. Ты встретишь?"),88,23,Paper);
        Row(Visit.Missed ? TEXT("Последний автобус ушёл. Ещё можно поймать попутку."):
            Visit.Boarding() ? TEXT("Водитель придержал дверь. Билет стоит мелочь."):
            TEXT("На посадку заезжай в карман у платформы."),135,19,Dim);
        Row(TEXT("1     Отдать последние деньги за попутку"),194,21,Paper);
        Row(TEXT("2     Ехать утром. Утюг будет ждать у ворот"),239,21,Paper);
        if (Visit.Boarding()) Row(TEXT("3     Сесть на последний рейс и сберечь деньги"),284,21,Cool);
    }
    else if (Visit.Menu==Desk::Check)
    {
        Row(TEXT("06     /     ЗАБРОШЕННЫЙ СКЛАД      •      СВЕРКА"),38,17,Gold);
        Row(B.First(3) ? TEXT("Пассажир     ДК. Саня заплатил в 18:12 со своей карты."):
            TEXT("Пассажир     У стадиона. С карты Сани списали в 18:27."),88,22,Paper);
        Row(TEXT("Одна строка попала в расчёт дважды. Покажи её Дюше."),135,19,Dim);
        Row(TEXT("1      18:27       Стадион        Стоянка Читырки"),207,22,Paper);
        Row(TEXT("2      18:12       ДК                  Стоянка Читырки"),253,22,Paper);
    }
    else
    {
        Row(TEXT("06     /     РЕЙС ОТМЕНЁН      •      СКЛАД ЛЕСПРОМА"),38,17,Gold);
        Row(TEXT("Дюша     Сани нет. Всё, больше не возим. Считай."),88,23,Paper);
        Row(Visit.Menu==Desk::Disputed ? TEXT("Дюша     Это другой рейс. Смотри на время."):
            B.Extra(5) ? TEXT("Пассажир из скорой прислал копию Саниного чека."):
            B.First(5) ? TEXT("Дюша спрашивает о пассажире. Царёв убирает телефон."):
            TEXT("Дюша     С парнем я уже поговорил."),135,19,Dim);
        Row(TEXT("1     Оплатить стоянку. Взять квитанцию"),194,21,Paper);
        Row(TEXT("2     Забрать наличные. За машину потом отдашь аванс"),239,21,Paper);
        if (B.Extra(5)) Row(TEXT("3     Сверить второй платёж. Деньги нужны матери Сани"),284,21,Cool);
    }
    Row(TEXT("Backspace    К дороге"),344,16,Dim);
}

void APosadkaHud::GateDirection(const APosadkaMode& Mode,float Top)
{
    const auto& S=Mode.Gate;
    const auto& B=Mode.Chapters.Book;
    const auto M=Mode.ChapterDistance();
    const bool Near=M>=0. && M<=45.;
    const FLinearColor Paper(.91f,.94f,.95f),Cool(.1f,.83f,.89f),Gold(1.f,.64f,.17f),Dim(.68f,.75f,.82f);
    Box(26,Top,423,Mode.ChapterWarning.IsEmpty() ? 147.f:175.f,FLinearColor(.006f,.013f,.021f,.97f));
    auto Row=[&](const FString& T,float Y,FLinearColor C){Label(T,44,Top+Y,17,C,385);};
    if (!Mode.ChapterWarning.IsEmpty()) Row(Mode.ChapterWarning,154,Gold);
    Row(B.Page==6 ? TEXT("06   /   СКЛАД ЛЕСПРОМА"):B.Page==7 ? TEXT("07   /   АВТОСТАНЦИЯ"):TEXT("08   /   ВОРОТА У СТОЯНКИ"),21,Cool);
    if (Mode.Story.Lead!=PosadkaStory::Hero::Tsarev)
    {
        Row(TEXT("Tab   Верни руль Царёву"),59,Paper);
        Row(TEXT("Он обещал встретить друга"),94,Dim);
        return;
    }
    const bool Settled=!Mode.Walker && Mode.CanPassKey() && Mode.Variant==PosadkaLineup::Torp;
    if (S.Handoff)
    {
        Row(TEXT("Утюг    Ключ в куртке. Едем?"),53,Paper);
        Row(Settled ? TEXT("Tab    Передать руль Утюгу"):TEXT("Остановись в Читырке"),84,Gold);
        Row(TEXT("Backspace    Повторить встречу"),115,Dim);
        return;
    }
    if (B.Page==7 && S.Travel>=0.)
    {
        Row(S.Missed ? TEXT("Рейс ушёл. Ищи попутку."):
            FString::Printf(TEXT("До отправления     %d с"),int(std::ceil(S.Limit-S.Travel))),53,Gold);
        if (!S.Missed)
            Row(S.Boarding() ? TEXT("У платформы. Остановись."):
                FString::Printf(TEXT("Карман    %s    %d м"),UTF8_TO_TCHAR(S.Side()),FMath::RoundToInt32(S.Bay)),83,Paper);
    }
    else
    {
        Row(B.Page==6 ? TEXT("Закрой последний рейс у Дюши"):
            B.Page==7 ? TEXT("Утюга отпускают досрочно"):
            B.Choice[7]==2 ? TEXT("Утюг давно ждёт. Поторопись."):TEXT("Встреть друга у проходной"),53,Paper);
        Row(S.NoStage ? TEXT("Нет камеры. E    Повтор    I    Читка"):
            B.Page==7 ? TEXT("Последние 300 м    •    55 секунд"):TEXT("I    Открыть читку"),83,Dim);
    }
    Row(M<0. ? TEXT("Нет точки. I    Читка"):!Near ? TEXT("M    Показать на карте"):
        !Settled ? TEXT("Остановись в Читырке"):B.Page==6 ? TEXT("E    Взять ведомость"):
        B.Page==7 ? TEXT("E    Выбрать рейс"):TEXT("E    Встретить Утюга"),115,Cool);
}
