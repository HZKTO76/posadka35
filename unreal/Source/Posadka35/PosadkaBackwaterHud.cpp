#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaBackwaterRun.h"

void APosadkaHud::BackwaterDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaBackwater;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=74) return;
    const auto& V=Mode.Motel.Backwater;
    const auto& O=Mode.BackwaterOrder;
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
        Label(TEXT("74    /    ВМЕСТО ВЗЛЁТА"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        const bool Utyug=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || !Utyug)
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
        Label(FString::Printf(TEXT("Борт Антона    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться в кабину"):TEXT("E    Войти в кабину"):
            G.OnRoute ? TEXT("M    Карта аэродрома"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bBackwaterMissing ? TEXT("Проверь модель Утюга и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            G.Metres>570. ? TEXT("Развернись налево и выезжай по ряду"):TEXT("Антон ждёт у самолёта"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Course)
    {
        Label(V.Side ? TEXT("Там крыши. Найди другой проход"):TEXT("Уведи самолёт от домов"),L,Y+20,19,Gold,783);
        Label(TEXT("1    Влево, на фары                   2    Вправо, за камыш"),L,Y+54,18,Paper,783);
        Label(V.Mechanic ? TEXT("ЦАРЁВ    /    «Слева механик мигает!»"):
            TEXT("ЦАРЁВ    /    «Вправо, там за камышом!»"),L,Y+88,17,Ice,783);
    }
    else if (V.Now==P::Level)
    {
        Label(V.Aligned() ? TEXT("E    Зафиксируй штурвал"):
            V.Roll>0. ? TEXT("Удерживай 1, чтобы поднять правое крыло"):
            TEXT("Удерживай 2, чтобы поднять левое крыло"),L,Y+20,19,V.Aligned() ? Mint:Paper,783);
        constexpr float Scale=16.f;
        Box(L,Y+55,780,4,Dim);
        Box(L+390-Scale*float(X::Tolerance),Y+50,Scale*float(2.*X::Tolerance),14,Mint);
        Box(L+388+Scale*float(V.Roll),Y+43,4,28,Paper);
        Label(TEXT("УТЮГ    /    Выровняй крен. Отпусти клавишу в зелёной зоне"),L,Y+89,17,Ice,783);
    }
    else if (V.Now==P::Brace)
    {
        Label(V.Braced ? TEXT("Держи голову ниже!"):V.Window() ? TEXT("E    Прижмись сейчас!"):
            TEXT("Следи за меткой. Прижмись на зелёном"),L,Y+20,19,V.Window() ? Mint:Paper,783);
        constexpr float Scale=780.f/float(X::Deadline);
        Box(L,Y+55,780,4,Dim);
        Box(L+Scale*float(V.Start()),Y+50,Scale*float(X::Deadline-V.Start()),14,Mint);
        Box(L+Scale*float(V.T)-2,Y+43,4,28,Paper);
        Label(V.Convoy ? TEXT("УТЮГ    /    Колонна выиграла время на перроне"):
            TEXT("УТЮГ    /    Прижми плечо к спинке"),L,Y+89,17,Ice,783);
    }
    else if (V.Ready())
    {
        Label(V.Braced ? TEXT("Утюг сгруппировался. Плечо цело"):TEXT("Утюг повредил плечо при ударе"),L,Y+20,19,Gold,783);
        Label(V.Braced ? TEXT("Царёв сможет подтянуть лодку прямо к крылу"):
            TEXT("Царёву понадобится спасательный круг"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Повторить посадку"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Anton ? TEXT("АНТОН"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(Cue.Actor==X::Voice::Tsarev ? TEXT("РАЦИЯ    /    С берега"):
            V.Now==P::Final ? TEXT("E    По сигналу прижмись к спинке"):
            V.Now==P::After || V.Now==P::Splash ? TEXT("ЗАЛИВ    /    У крыла"):TEXT("СОСНЫ    /    Кабина"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в кабине       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
