#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCinemaRun.h"

void APosadkaHud::CinemaDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaCinema;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=64) return;
    const auto& V=Mode.Motel.Cinema;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f),Y=Footer-119.f;
        const float X0=Left+20.f;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,V.Friend ? Gold:Ice);
        const auto OperatorLabel=V.Friend ? TEXT("УТЮГ    /    Зеркало"):TEXT("ЦАРЁВ    /    Звук");
        if (V.Now==P::Desk)
        {
            Label(OperatorLabel,X0,Y+20,18,Paper,232);
            Label(V.Seen&1 ? (V.Clean&1 ? TEXT("Звук сведён"):TEXT("Звук с подсказкой")):
                TEXT("Нет голоса"),X0+245,Y+20,17,V.Seen&1 ? Mint:Dim,242);
            Label(V.Seen&2 ? (V.Clean&2 ? TEXT("Клеймо поймано"):TEXT("Кадр с подсказкой")):
                TEXT("Нет клейма"),X0+500,Y+20,17,V.Seen&2 ? Mint:Dim,270);
            if (V.Seen==3)
            {
                Label(TEXT("1   Только смех       2   Весь диск"),X0,Y+53,18,Gold,378);
                Label(V.Clean==3 ? TEXT("3   Свести метки и скрыть лица"):
                    TEXT("Для сверки повтори без помощи"),X0+394,Y+53,17,V.Clean==3 ? Mint:Dim,385);
                Label(TEXT("E   Переснять дорожку       Tab   Сменить оператора"),X0,Y+88,17,Ice,785);
            }
            else
            {
                Label(V.Friend ? TEXT("E   Поймать перстень       Tab   К Царёву"):
                    TEXT("E   Убрать мешап       Tab   К Утюгу"),X0,Y+53,19,Gold,785);
                Label(V.Missed&V.Bit() ? TEXT("1   Подхватить момент с помощью напарника"):
                    V.Seen&V.Bit() ? TEXT("Передай пульт другу, чтобы проверить вторую дорожку"):
                    TEXT("Запусти запись. Нажми E ещё раз в зелёной зоне"),X0,Y+88,17,Ice,785);
            }
        }
        else if (V.Now==P::Play)
        {
            Label(OperatorLabel,X0,Y+21,18,Paper,234);
            Label(V.Hit ? (V.Friend ? TEXT("Стоп-кадр"):TEXT("Мешап снят")):V.Pressed ?
                TEXT("Мимо метки"):V.Assist ? TEXT("Напарник подскажет"):
                V.Friend ? TEXT("E    Зафиксировать блик"):TEXT("E    Снять музыку"),X0+245,Y+21,18,V.Window() ? Mint:Gold,530);
            constexpr float Scale=156.f;
            const float Start=Left+37.f;
            Box(Start,Y+52,Scale*float(2*X::Seconds),4,Dim);
            Box(Start+Scale*float(V.Beat()-V.Margin),Y+47,Scale*float(2*V.Margin),14,V.Hit ? Ice:Mint);
            Box(Start-2+Scale*float(V.T),Y+42,4,24,Gold);
            if (V.Audible())
            {
                Label(TEXT("МЭР"),X0,Y+88,16,Gold,100);
                Label(UTF8_TO_TCHAR(V.Say().Text),X0+105,Y+88,19,Paper,676);
            }
            else Label(V.T>=4. && (V.Friend ? bool(V.Seen&1):V.Hit) ? TEXT("[За камерой два коротких смешка]"):
                V.Friend ? TEXT("Отражение на стекле    /    Ищи клюв над волной"):
                TEXT("Запись из отеля    /    Слушай, кто стоит за камерой"),X0,Y+88,17,Ice,785);
        }
        else if (V.Ready())
        {
            Label(V.Pick==3 ? TEXT("Два таймкода совпали. Лиц на копии нет."):
                V.Pick==2 ? TEXT("На диске осталась Виктория в отражении."):
                TEXT("Слышен только смех. Сверить время по этой копии не получится."),X0,Y+25,19,Paper,785);
            Label(TEXT("E   Принять копию       Tab   Изменить копию"),X0,Y+55,18,Mint,785);
            Label(Mode.Story.Lead==PosadkaStory::Hero::Utyug ?
                TEXT("После выхода передай руль Царёву и нажми I для встречи с Ромой"):
                TEXT("После выхода нажми I для встречи с Ромой"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Actor==X::Voice::Victoria ? TEXT("ВИКТОРИЯ"):Cue.Actor==X::Voice::Utug ?
                TEXT("УТЮГ"):TEXT("ЦАРЁВ"),X0,Y+24,16,Gold,116);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+125,Y+24,19,Paper,656);
            Label(V.Now==P::Miss && (V.Seen&V.Bit()) ? TEXT("Прежний дубль сохранён. Можно повторить."):
                V.Now==P::Miss && V.ReceiptNote ? TEXT("Чек Каспера    /    «Мне нужны пруфы». Ниже птица над волной."):
                V.Now==P::Miss ? TEXT("Ещё раз у пульта. Можно попросить друга помочь."):
                V.Now==P::Found ? (V.Friend ? TEXT("Клеймо с бронзовой птицы"):TEXT("За камерой слышен смех")):
                V.Now==P::Export ? TEXT("Копия для Ромы"):TEXT("64    /    ЧЕЛОВЕК ЗА КАДРОМ"),X0,Y+69,17,Mint,785);
        }
        Label(TEXT("R    С начала просмотра       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("64    /    ЧЕЛОВЕК ЗА КАДРОМ"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("F    Садись в Читырку"),44,Top+64,19,Gold,453);
        return;
    }
    const auto& O=Mode.CinemaOrder;
    const auto At=Mode.Car->GetActorLocation();
    const double Range=X::Distance(.01*At.X,.01*At.Y);
    Label(FString::Printf(TEXT("Кинозал ДК    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(Range>X::Radius ? TEXT("M    Карта    ·    К ДК на Энергетиков"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):O.Active() ? TEXT("E    Продолжить просмотр"):
        TEXT("E    Пройти в кинозал"),44,Top+81,18,Mint,453);
    Label(Mode.bCinemaMissing ? TEXT("Сцена недоступна. Повтори вход."):
        O.Pick ? TEXT("Проверить копию"):O.Active() ? TEXT("Вернуться к пульту"):
        TEXT("Виктория ждёт с диском из отеля."),44,Top+109,17,Mode.bCinemaMissing ? Gold:Paper,453);
    Label(O.Active() ? TEXT("Backspace    Сбросить просмотр"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
}
