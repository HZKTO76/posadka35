#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaSpoolRun.h"
#include "PosadkaSpoolRoad.h"

void APosadkaHud::SpoolDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaSpool;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=78) return;
    const auto& V=Mode.Motel.Spool;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xa7bbc8),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        Box(26,Top,495,Warn ? 192.f:166.f,Ink);
        Label(TEXT("78    /    ПОСЛЕДНИЙ ДУБЛЬ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || Mode.Story.Lead!=PosadkaStory::Hero::Utyug)
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                IsValid(Mode.Walker) ? TEXT("Вернись за руль Читырки"):
                TEXT("На стоянке передай руль Утюгу   /   Tab"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        Label(FString::Printf(TEXT("Студия в ДК    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            Mode.SpoolOrder.Active() ? TEXT("E    Вернуться в студию"):TEXT("E    Войти в студию"):
            G.OnRoute ? TEXT("M    Карта пути к студии"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bSpoolMissing ? TEXT("Проверь модели героев и повтори вход"):
            Mode.SpoolOrder.Active() ? TEXT("Backspace    На стоянке начать заново"):
            B.First(77) ? TEXT("Антон обещал оставить считалку"):TEXT("Антон не ответил. Проверь кассету"),
            44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-131.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() || V.Caught ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        // На дорожке видны и границы паузы, и текущая головка. После
        // попадания оставляем метку на кадре нажатия до конца прослушивания.
        const auto XAt=[&](double T){return L+760.f*float(T/X::Take::ListenSeconds);};
        const auto A=XAt(X::Take::FirstGap),Z=XAt(X::Take::LastGap);
        const bool Late=V.T+1.e-6>=X::Take::LastGap;
        Label(V.Repeated ? TEXT("ПОВТОР    /    ПЕРЕЕЗД"):TEXT("ПЕРЕЕЗД    /    ПРЯМАЯ СВЯЗЬ"),
            L,Y+20,16,Dim,780);
        Label(V.Caught ? TEXT("Метка стоит. Слушай, что в паузе"):
            V.Window() ? TEXT("E    Поставить метку в паузе"):
            Late ? TEXT("Второй поезд заглушил стук"):
            V.Early>0. ? TEXT("Рано. Нажми E ещё раз в паузе"):
            TEXT("Когда колёса стихнут, нажми E"),L,Y+52,21,V.Caught || V.Window() ? Mint:Paper,780);
        Box(L,Y+94,A-L,5,Dim);
        Box(A,Y+91,Z-A,11,V.Window() || V.Caught ? Mint:Gold);
        Box(Z,Y+94,XAt(X::Take::ListenSeconds)-Z,5,Dim);
        if (V.Caught && V.Hit>=0.) Box(XAt(V.Hit)-3,Y+80,6,9,Mint);
        Box(XAt(V.T)-1,Y+82,2,29,Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ГДЕ ИСКАТЬ ГОЛОС АНТОНА"),L,Y+19,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+20+I*29,18,Paper,782);
    }
    else if (V.Ready())
    {
        Label(TEXT("СЕДЬМАЯ БУДКА    /    ЗА НАСЫПЬЮ"),L,Y+21,17,Gold,780);
        Label(V.Caught ? TEXT("Антон жив. Можно вызвать врача заранее"):
            TEXT("Стук не разобрать. Можно прослушать заново"),L,Y+56,19,Paper,784);
        Label(TEXT("E    Подтвердить       Tab    Снова выбрать источник"),L,Y+94,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        const auto Who=Cue.Actor==X::Voice::Dyusha ? TEXT("ДЮША"):Cue.Actor==X::Voice::Anton ?
            TEXT("АНТОН"):Cue.Actor==X::Voice::Engineer ? TEXT("ЗВУКАЧ"):Cue.Actor==X::Voice::Utug ?
            TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):TEXT("ЗВУК");
        Label(Who,L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Engineer || Cue.Actor==X::Voice::Dyusha ? TEXT("Громкая связь"):
            Cue.Actor==X::Voice::Anton ? V.Pick==3 ? TEXT("Переезд    /    Левый канал"):
            TEXT("Кассета Антона    /    Сторона Б"):TEXT("Заброшенная студия    /    ДК"),L,Y+78,17,Ice,780);
    }
    Label(TEXT("R    С начала в студии       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
