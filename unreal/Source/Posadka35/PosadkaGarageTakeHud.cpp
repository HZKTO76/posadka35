#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaFirstCamera.h"

void APosadkaHud::TakeDirection(const APosadkaMode& Mode,float Top)
{
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f);
    const auto D=Mode.ChapterDistance();
    Box(26,Top,445,Mode.ChapterWarning.IsEmpty() ? 153:186,FLinearColor(.006f,.013f,.021f,.97f));
    Label(TEXT("12    /    НА СПОР"),44,Top+24,17,Cool,397);
    Label(Mode.Chapters.Book.Extra(11) ? TEXT("Утюг принёс два микрофона"):TEXT("Утюг уже в боксе. Пора писать ответ"),44,Top+55,18,Paper,397);
    Label(Mode.GarageTake.NoStage ? (Mode.CanPassKey() ? TEXT("Сбой дубля   •   I   Читка"):
        TEXT("Вернись за руль для повтора")):
        D>=0. ? FString::Printf(TEXT("M    Гараж БПАН    %d м"),FMath::RoundToInt32(D)):
        TEXT("Гараж не отмечен   •   I   Читка"),44,Top+88,16,Paper,397);
    Label(!Mode.ChapterRole() ? TEXT("Tab   Передай ключи Царёву"):
        !(D>=0. && D<=45.) ? TEXT("Подъедь к гаражу у переезда"):
        Mode.Walker || !Mode.CanPassKey() || Mode.Variant!=PosadkaLineup::Torp ? TEXT("Остановись в Читырке"):
        TEXT("E    Свести мешап"),44,Top+124,18,Gold,397);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+163,17,Gold,397);
}

void APosadkaHud::DrawGarageTake(const APosadkaMode& Mode,float W,float H)
{
    const auto& V=Mode.GarageTake;
    const auto& B=Mode.Chapters.Book;
    const FLinearColor Paper(.94f,.96f,.96f),Cool(.19f,.87f,.83f),Gold(1.f,.62f,.21f),Dim(.68f,.75f,.82f);
    const float X=W*.5f-460,Y=H*.5f-204;
    Box(X,Y,920,408,FLinearColor(.006f,.013f,.021f,.99f));
    const auto Say=[&](const FString& Words,float Dy,float Size,FLinearColor Ink)
    {
        Label(Words,X+32,Y+Dy,Size,Ink,856);
    };
    Say(TEXT("12    /    НА СПОР     •     БОКС БПАН"),36,18,Cool);
    if (V.Now==PosadkaChapters::GarageTake::Part::Offer)
    {
        Say(UTF8_TO_TCHAR(B.Recall()),87,17,Paper);
        Say(TEXT("Утюг     Царь, мы спорили на куплет. Про чат уговора не было."),142,21,Gold);
        Say(TEXT("1     Оставить запись у себя до согласия Утюга"),202,20,Paper);
        Say(TEXT("2     Выложить в чат свою половину без спроса"),246,20,Paper);
        Say(TEXT("3     Записать для двоих. По сигналу нажми E, чтобы поймать звон"),290,20,Cool);
        Say(TEXT("Backspace    Выйти"),366,17,Dim);
        return;
    }
    const bool Missed=V.Pick==3 && !V.Marked;
    Say(V.Marked ? TEXT("Левый канал    /    Звон пойман"):
        Missed ? TEXT("Левый канал    /    Мимо такта"):
        V.Pick==2 ? TEXT("Чат БПАН    /    В черновике полстроки"):TEXT("Личная запись    /    Оба голоса"),105,24,Gold);
    Say(V.Marked ? TEXT("Утюг     Если что, подашь мне знак. Вот этим звоном."):
        V.Pick==2 ? TEXT("Без ответа Утюга за шутку про билеты это уже не сойдёт."):
        Missed ? TEXT("Оба голоса на месте. Звон в петлю не попал."):
        TEXT("Сначала дай Утюгу послушать, как вы звучите вместе."),164,21,Paper);
    Say(V.Marked ? TEXT("E    Сохранить дубль со знаком"):V.Pick==2 ? TEXT("E    Отправить в чат"):
        TEXT("E    Сохранить только для двоих"),258,22,Cool);
    Say(TEXT("R    Переснять          Backspace    Отменить без записи"),366,17,Dim);
}

// Shared by the original garage memory, chapter reader and the live take.
void APosadkaHud::DrawEncore(const APosadkaMode& Mode,float W,float H)
{
    const FLinearColor FilmWhite(.89f,.94f,1.f),FilmGrey(.51f,.62f,.72f),FilmCyan(.038f,.69f,.98f),FilmAmber(1.f,.54f,.064f);
    const auto& Take=Mode.Remix;
    const float Mid=W*.5f;
    const auto Gate=PosadkaFirst::Gate(W,H);
    Box(0,0,W,Gate.Band,FLinearColor::Black);
    Box(0,H-Gate.Band,W,Gate.Band,FLinearColor::Black);
    if (Gate.Side>0.f)
    {
        Box(0,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
        Box(W-Gate.Side,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
    }
    const auto Tone=Take.Window() || Take.Sampled ? FilmCyan:FilmWhite;
    Label(TEXT("НА СПОР"),Mid-583,39,18,FilmAmber,188);
    Label(UTF8_TO_TCHAR(Take.Prompt()),Mid,39,Take.Window() ? 23:20,Tone,558,true);
    Label(Mode.GarageTake.Active() ? TEXT("R   Заново      Backspace   Выйти"):
        TEXT("R   Заново      Backspace   Пропустить"),Mid+296,39,16,FilmGrey,293);
    if (Take.Window()) Box(Mid-256,60,512.f*float((Take.Out-Take.Time)/(Take.Out-Take.In)),3,Tone);
    Label(UTF8_TO_TCHAR(PosadkaStory::Name(Take.Speaker())),Mid,H-58,17,FilmAmber,790,true);
    Label(UTF8_TO_TCHAR(Take.Line()),Mid,H-29,24,FilmWhite,790,true);
}
