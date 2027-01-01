#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaWharfRoad.h"
#include "PosadkaWharfRun.h"

void APosadkaHud::WharfDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaWharf;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=83) return;
    const auto& V=Mode.Motel.Wharf;
    const auto& O=Mode.WharfOrder;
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
        Label(TEXT("83    /    ЧУЖАЯ БРОНЗА"),44,Top+22,17,Gold,454);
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
        const double X0=At.X*.01,Y0=At.Y*.01;
        const auto G=X::Guide(X0,Y0,F.X,F.Y);
        const bool Park=X::Distance(X0,Y0)<=X::Radius;
        const bool Stopped=Mode.CanPassKey();
        Label(FString::Printf(TEXT("Дом судоходства    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        Label(!Park ? (G.OnRoute ? TEXT("M    Дорога к Кубене"):TEXT("M    Вернись на маршрут")):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить встречу"):TEXT("E    Войти вдвоём"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bWharfMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Heard ? TEXT("Гоша вышел из кабинета"):
            Park ? TEXT("Царёв спросит Батю о перстне"):
            TEXT("Остановись у съезда перед мостом"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            B.ScaleMark ? TEXT("Сохранился оттиск из лавки"):
            TEXT("Tab    Сменить водителя на стоянке"),44,Top+143,16,Dim,454);
        return;
    }
    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        const auto At=[&](double T){return L+766.f*float(T/X::ListenSeconds);};
        const auto A=At(X::Take::First),Z=At(X::Take::Last);
        Label(V.Repeated ? TEXT("ПОВТОР    /    ДВЕРЬ"):V.Passed ? TEXT("УТЮГ ОТВЛЕКАЕТ ГОШУ"):
            TEXT("ЦАРЁВ    /    ДВЕРЬ ОТКРЫВАЕТСЯ"),L,Y+19,16,Dim,780);
        Label(V.Matched ? TEXT("Диск у Царёва"):
            V.T+1.e-6>=X::Take::Last ? TEXT("Поздно. Гоша увидел диск"):
            !V.Passed ? TEXT("Tab    Передать слово Утюгу, затем E    Забрать диск"):
            V.Window() ? TEXT("E    Подтяни диск к себе"):
            V.Early>0. ? TEXT("Рано. Подожди, пока откроется дверь"):
            TEXT("Когда Гоша выйдет, нажми E"),L,Y+49,21,V.Matched || V.Window() ? Mint:Paper,780);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,V.Window() || V.Matched ? Mint:Gold);
        Box(Z,Y+87,At(X::ListenSeconds)-Z,4,Dim);
        if (V.Matched && V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,Mint);
        Box(At(V.T)-1,Y+74,2,29,Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ЦАРЁВ    /    КАК ПРОВЕРИТЬ БАТЮ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+18+I*26,18,Paper,780);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("ПТИЦА ОТЦА ГОШИ"):V.Pick==2 ? TEXT("ГОША ВЫШЕЛ НА ОКЛИК"):
            TEXT("НОМЕРА СОВПАЛИ"),L,Y+18,17,Gold,780);
        Label(V.Matched ? TEXT("Утюг отвлёк Гошу. Диск у Царёва"):
            V.Passed ? TEXT("Утюг вступил в разговор. Диск на виду"):
            TEXT("Царёв заговорил сам. Диск на виду"),L,Y+44,19,Paper,784);
        Label(TEXT("Батя украл у Гоши и статуэтку, и диск"),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            Cue.Actor==X::Voice::Batya ? TEXT("БАТЯ"):TEXT("ГОША"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Gosha ? TEXT("В ДВЕРЯХ"):Cue.Actor==X::Voice::Batya ?
            TEXT("ЗА СТЕКЛОМ"):TEXT("ДОМ СУДОХОДСТВА"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
