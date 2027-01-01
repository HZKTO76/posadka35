#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaReelRoad.h"
#include "PosadkaReelRun.h"
#include "PosadkaReelProps.h"

void APosadkaHud::ReelDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaReel;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=80) return;
    const auto& V=Mode.Motel.Reel;
    const auto& O=Mode.ReelOrder;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xa7bbc8),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        Box(26,Top,495,Warn ? 195.f:169.f,Ink);
        Label(TEXT("80    /    МЕСТО НОМЕР ДВА"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+173,16,Gold,453);
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker))
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                TEXT("Вернись за руль Читырки"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        const bool Stopped=Mode.CanPassKey(),Partner=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Зал ДК    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        Label(Partner ? Stopped ? TEXT("Tab    Передать руль Царёву"):TEXT("Остановись и передай руль Царёву"):
            Park ? !Stopped ? TEXT("Останови Читырку"):
            O.Done ? TEXT("E    Продолжить в зале"):TEXT("E    Войти в зал"):
            G.OnRoute ? TEXT("M    Карта пути к ДК"):TEXT("M    Вернись на маршрут"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bReelMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Done ? TEXT("Диск уже нашли под сиденьем"):
            Park ? TEXT("В зале найди второе кресло"):
            G.OnRoute && G.Metres>978. ? TEXT("Развернись перед перекрёстком"):
            G.OnRoute && G.Metres<60. ? TEXT("Припаркуйся слева вдоль бордюра"):
            TEXT("ДК на Энергетиков"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            B.SteadyLift ? TEXT("По корешку в аппаратную пустят двоих"):
            TEXT("Царёв и Утюг    /    Первый показ"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Search || V.Now==P::Flash)
    {
        // Ползунок обоих действий движется по часам сцены. Во время
        // съёмки результат поиска диска не должен зажечь маркер успеха.
        const bool Seat=V.Now==P::Search,Taken=Seat ? V.Caught:V.Shot;
        const double Duration=Seat ? X::SearchSeconds:X::FlashSeconds;
        const double Start=Seat ? X::Take::FirstGap:X::Take::FirstFlash;
        const double End=Seat ? X::Take::LastGap:X::Take::LastFlash;
        const auto At=[&](double T){return L+766.f*float(T/Duration);};
        const auto A=At(Start),Z=At(End);
        const bool Late=V.T+1.e-6>=End;
        Label(Seat ? V.Repeated ? TEXT("ПОВТОР    /    КРЕСЛО 2"):TEXT("КРЕСЛО 2    /    ПОД СИДЕНЬЕМ"):
            V.Repeated ? TEXT("ПОВТОР    /    СНИМОК"):TEXT("ТЕЛЕФОН    /    КАДР НА ЭКРАНЕ"),L,Y+19,16,Dim,780);
        const auto Hint=Seat ?
            Taken ? TEXT("Диск и конверт целы"):
            V.Window() ? TEXT("E    Достать диск"):
            Late ? TEXT("Конверт порвался. Утюг подхватил диск"):
            V.Early>0. ? TEXT("Рано. Нажми E, когда выдвинется лоток"):
            TEXT("Когда лоток выдвинется, нажми E"):
            Taken ? TEXT("Приказ снят на телефон"):
            V.Window() ? TEXT("E    Снять приказ о выезде"):
            Late ? TEXT("На снимке только сводка"):
            V.Early>0. ? TEXT("Рано. Нажми E, когда появится приказ"):
            TEXT("При виде приказа нажми E");
        Label(Hint,L,Y+49,21,Taken || V.Window() ? Mint:Paper,780);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,V.Window() || Taken ? Mint:Gold);
        Box(Z,Y+87,At(Duration)-Z,4,Dim);
        if (Taken && V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,Mint);
        Box(At(V.T)-1,Y+74,2,29,Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("У КОГО ОСТАНЕТСЯ ДИСК"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+18+I*26,18,Paper,782);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("ДИСК В ФУТЛЯРЕ УТЮГА"):V.Pick==2 ? TEXT("ДИСК У ЦАРЁВА"):
            TEXT("АППАРАТНАЯ    /    ДИСК У УТЮГА"),L,Y+18,17,Gold,780);
        Label(V.Shot ? TEXT("Снят приказ о выезде. В №81 известен пост"):
            TEXT("На снимке только сводка"),L,Y+44,19,Paper,784);
        Label(V.Caught ? TEXT("Конверт цел. «Уходите вместе»"):
            TEXT("На обрывке одно слово. «Вместе»"),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Снова выбрать и снять"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(X::Upstairs(V) ? TEXT("ДК    /    АППАРАТНАЯ"):TEXT("ДК    /    МЕСТО 2"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
