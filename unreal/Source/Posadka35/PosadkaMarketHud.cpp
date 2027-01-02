#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::MarketDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaMarket::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=38) return;
    const auto& V=Mode.Motel.Market;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    const auto Topic=[](int Pick)
    {
        return Pick==1 ? TEXT("До закрытия"):Pick==2 ? TEXT("Копия оценки"):TEXT("Джингл за звонок");
    };
    const auto Count=[](int Seen)
    {
        return FString::Printf(TEXT("Осмотрено    %d / 3"),(Seen&1)+((Seen>>1)&1)+((Seen>>2)&1));
    };
    if (V.Active())
    {
        const bool Choose=V.Now==Phase::Choose,Inspect=V.Now==Phase::Inspect;
        const bool Search=V.Now==Phase::Search || Inspect,Buzzer=V.Now==Phase::Buzzer;
        const float X=(W-828.f)*.5f;
        const float Y=H-(Choose ? 201.f:Search || Buzzer ? 166.f:141.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(Buzzer ? TEXT("ДОМОФОН"):V.Now==Phase::Search ? TEXT("РЯДЫ"):
            V.Now==Phase::Knock ? TEXT("ВЫЗОВ"):UTF8_TO_TCHAR(V.Who()),X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (Search)
        {
            for (int I=1;I<=3;++I)
            {
                const float Left=X+20+(I-1)*264.f;
                const auto Side=I==1 ? TEXT("Слева"):I==2 ? TEXT("В центре"):TEXT("Справа");
                const bool Selected=Inspect && I==V.Focus;
                Box(Left,Y+46,252,32,Track);
                Label(FString::Printf(TEXT("%d    %s%s"),I,Side,V.Has(I) ? TEXT("    ·    Есть"):TEXT("")),
                    Left+12,Y+62,17,Selected ? Amber:V.Has(I) ? Mint:Paper,229);
            }
            if (Inspect) Box(X+20+(V.Focus-1)*264.f,Y+77,252,3,Amber);
            if (V.CanReplaySign())
                Label(FString::Printf(TEXT("E    Подтвердить вывеску   ·   %d    Повторить звон"),V.Focus),X+20,Y+101,18,Mint,492);
            else Label(!Inspect ? TEXT("E    Вспомнить рисунок"):V.Inspected() ?
                TEXT("E    Подтвердить вывеску"):TEXT("Осматриваем вывеску…"),X+20,Y+101,18,Mint,492);
            Label(Count(V.Seen),X+555,Y+101,17,Paper,249);
        }
        else if (Choose)
        {
            Label(TEXT("1    Успеть до закрытия"),X+20,Y+52,18,Mint,785);
            Label(TEXT("2    Попросить копию оценки"),X+20,Y+78,18,Mint,785);
            if (V.Trio()) Label(TEXT("3    Предложить джингл за запись звонка"),X+20,Y+104,18,Amber,785);
            else if (V.Clue==3) Label(TEXT("Собери звуки всех трёх вывесок для Каспера"),X+20,Y+104,17,Amber,785);
            Label(TEXT("E    Вернуться к вывескам"),X+20,Y+132,17,Paper,492);
            Label(Count(V.Seen),X+555,Y+132,17,Paper,249);
        }
        else if (Buzzer)
        {
            Label(V.Partner ? TEXT("Ответь хозяйке"):TEXT("Дай знак Утюгу"),X+20,Y+59,18,Mint,425);
            if (V.Assist)
            {
                Label(TEXT("E    Когда готов"),X+491,Y+59,19,Mint,306);
                Label(TEXT("Без таймера    ·    Друг держит кнопку"),X+20,Y+90,17,Dim,785);
            }
            else
            {
                Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),X+491,Y+59,19,V.Window() ? Amber:Paper,306);
                constexpr float Length=784.f;
                Box(X+20,Y+86,Length,8,Track);
                Box(X+20+Length*.6f,Y+86,Length*.4f,8,Amber);
                Box(X+18+Length*float(std::clamp(V.T/3.5,0.,1.)),Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Повторить       1    Другой вопрос       2    Без таймера"),X+20,Y+63,18,Amber,785);
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    За фигуркой       1    Другой вопрос"):TEXT("1    Другой вопрос"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("38    /    ПО ЧЕКУ    ·    Базарная"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Pick) Label(Topic(V.Pick),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("38    /    ПО ЧЕКУ"),44,Top+22,17,Mint,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Amber,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+64,19,Amber,453);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=PosadkaMarket::Road::Bay;
    const double Range=PosadkaMarket::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaMarket::Road::Radius,Resume=Mode.MarketOrder.Active();
    Label(FString::Printf(TEXT("Базарная · Ряды    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить у рядов"):TEXT("E    Осмотреть вывески"),44,Top+81,18,Mint,453);
    if (Mode.bMarketMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна. I    Читка"),
            44,Top+109,17,Amber,453);
    else if (Resume && !Mode.MarketOrder.Pick)
        Label(Count(Mode.MarketOrder.Seen),44,Top+109,17,Amber,453);
    else Label(Resume ? Topic(Mode.MarketOrder.Pick):B.First(37) ? TEXT("Каспер заметил термос за стеклом."):
        B.Choice[37]==2 ? TEXT("Сверь номер кассы на чеке."):TEXT("Каспер ждёт три звука для записи."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Tab    На стоянке    ·    Backspace    Сбросить выбор"):
        TEXT("Tab    Смена на стоянке    ·    I    Читка"),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
