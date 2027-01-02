#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::ProofDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaProof::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=40) return;
    const auto& V=Mode.Motel.Proof;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    const auto Progress=[](int Heard)
    {
        return FString::Printf(TEXT("Прослушано    %d / 3"),(Heard&1)+((Heard>>1)&1)+((Heard>>2)&1));
    };
    if (V.Active())
    {
        const bool Quiz=V.Now==Phase::Quiz,Choose=V.Now==Phase::Choose;
        const bool Deck=V.Now==Phase::Deck,Play=V.Now==Phase::Play,Sync=V.Now==Phase::Sync;
        const float X=(W-828.f)*.5f;
        const float Y=H-(Quiz ? 201.f:Choose || V.Now==Phase::Consent ? 177.f:
            Deck || Play || Sync || V.Now==Phase::Review ? 166.f:141.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):Sync ? TEXT("СВЕДЕНИЕ"):TEXT("ЗАПИСИ"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (Deck)
        {
            for (int I=1;I<=3;++I)
            {
                const float Left=X+20+(I-1)*264.f;
                Box(Left,Y+46,252,34,Track);
                Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(V.Item(I))),Left+12,Y+63,18,Paper,197);
                if (V.Has(I))
                {
                    const FVector2D Joint(Left+225,Y+68);
                    Line(Joint-FVector2D(6,6),Joint,Mint,2.5f);
                    Line(Joint,Joint+FVector2D(12,-13),Mint,2.5f);
                }
            }
            Label(V.HeardAll() ? TEXT("E    К вопросу       1–3    Переслушать"):
                TEXT("1–3    Слушай в любом порядке"),X+20,Y+102,17,Mint,519);
            Label(Progress(V.Heard),X+555,Y+102,17,Paper,249);
        }
        else if (Play)
        {
            // Видимый импульс совпадает с шумом на соответствующей записи.
            const double Cue=V.Clip==1 ? .8:V.Clip==2 ? 1.4:2.;
            const bool Pulse=V.T+1.e-6>=Cue && V.T+1.e-6<Cue+.20;
            Label(FString::Printf(TEXT("%d    %s"),V.Clip,UTF8_TO_TCHAR(V.Item(V.Clip))),X+20,Y+59,18,Mint,411);
            Label(Pulse ? TEXT("ЩЕЛЧОК"):TEXT("Идёт запись"),X+552,Y+59,18,Pulse ? Amber:Dim,248);
            constexpr float Length=784.f;
            Box(X+20,Y+89,Length,7,Track);
            Box(X+18+Length*float(std::clamp(V.T/3.2,0.,1.)),Y+83,4,19,Paper);
            if (V.T+1.e-6>=Cue)
            {
                const float Height=Pulse ? 32.f:13.f;
                Box(X+17+Length*float(Cue/3.2),Y+92-Height*.5f,6,Height,Amber);
            }
        }
        else if (Quiz || Choose)
        {
            for (int I=1;I<=(Quiz ? 3:V.Methods);++I)
            {
                const auto Words=Quiz ? V.Phrase(I):V.Method(I);
                Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Words)),
                    X+20,Y+52+(I-1)*27.f,18,Mint,785);
            }
            if (Quiz) Label(TEXT("E    Переслушать записи"),X+20,Y+132,17,Paper,785);
        }
        else if (Sync)
        {
            Label(TEXT("Свести записи"),X+20,Y+59,18,Mint,425);
            if (V.Assist)
            {
                Label(TEXT("E    Когда готов"),X+491,Y+59,19,Mint,306);
                Label(TEXT("Без таймера    ·    Царёв держит дорожки"),X+20,Y+90,17,Dim,785);
            }
            else
            {
                Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),X+491,Y+59,19,V.Window() ? Amber:Paper,306);
                constexpr float Length=784.f;
                Box(X+20,Y+86,Length,8,Track);
                Box(X+20+Length*(1.4f/2.2f),Y+86,Length*(.8f/2.2f),8,Amber);
                Box(X+18+Length*float(std::clamp(V.T/2.2,0.,1.)),Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Retry)
            Label(TEXT("E    Повторить       2    С Царёвым без таймера"),X+20,Y+63,18,Amber,785);
        else if (V.Now==Phase::Consent)
        {
            Label(TEXT("1    Оставить голоса клиентов"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Скрыть голоса клиентов"),X+20,Y+82,18,Mint,785);
            Label(TEXT("E    К выбору улики"),X+20,Y+111,17,Paper,785);
        }
        else if (V.Now==Phase::Review)
        {
            if (const auto* Extra=V.ExtraAtClub(B))
                Label(FString::Printf(TEXT("Ещё в ДК    ·    %s"),UTF8_TO_TCHAR(Extra)),X+20,Y+57,18,Paper,785);
            else Label(TEXT("В ДК    ·    Разговор в фойе или мешап на сцене"),X+20,Y+57,18,Paper,785);
            Label(TEXT("1    Другой метод       2    Изменить монтаж"),X+20,Y+92,18,Mint,485);
            if (V.Ready()) Label(TEXT("E    Завершить сверку"),X+520,Y+92,18,Mint,285);
        }
        else Label(TEXT("40    /    ЭКСПЕРТ НА ЧАС    ·    Зал ожидания"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Edit) Label(V.Edit==2 ? TEXT("Голоса скрыты"):TEXT("Голоса сохранены"),X+510,Footer,16,Mint,295);
        else if (V.Mark) Label(TEXT("Оттиск с весов    ·    3714"),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("40    /    ЭКСПЕРТ НА ЧАС"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaProof::Road::Bay;
    const double Range=PosadkaProof::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaProof::Road::Radius,Resume=Mode.ProofOrder.Active();
    Label(FString::Printf(TEXT("Вокзал · Зал ожидания    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):!Mode.ChapterRole() ? TEXT("Tab    Передай руль Утюгу"):
        Resume ? TEXT("E    Продолжить сверку"):TEXT("E    Войти в зал ожидания"),44,Top+81,18,Mint,453);
    const auto& Saved=Mode.ProofOrder;
    if (Mode.bProofMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна. I    Читка"),
            44,Top+109,17,Amber,453);
    else if (Resume && !Saved.Step) Label(Progress(Saved.Heard),44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Edit ? TEXT("Решение об эфире принято"):Saved.Pick ? TEXT("Улика выбрана"):
            Saved.Step==2 ? TEXT("Записи сведены"):TEXT("Фраза найдена")):
        B.Extra(39) ? TEXT("Каспер собрал троих клиентов."):
        B.First(39) ? TEXT("Хозяйка дала адрес оценщика."):TEXT("Рома достал записи за билет в ДК."),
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
