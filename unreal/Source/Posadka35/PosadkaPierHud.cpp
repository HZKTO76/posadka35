#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaPierRun.h"

void APosadkaHud::PierDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaPier;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=75) return;
    const auto& V=Mode.Motel.Pier;
    const auto& O=Mode.PierOrder;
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
        Label(TEXT("75    /    ДЫШИ, БРАТ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        const bool Tsarev=Mode.Story.Lead==PosadkaStory::Hero::Tsarev;
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || !Tsarev)
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                IsValid(Mode.Walker) ? TEXT("Вернись за руль Читырки"):
                TEXT("На стоянке передай руль Царёву   /   Tab"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        Label(FString::Printf(TEXT("Старый причал    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться на причал"):TEXT("E    Выйти на причал"):
            G.OnRoute ? TEXT("M    Карта пути к причалу"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bPierMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            B.First(74) ? TEXT("Лодка у старого причала"):TEXT("Утюг ранен. Ему нужен круг"),44,Top+124,16,Dim,451);
        return;
    }

    using Buoy=PosadkaLifebuoy::Cast;
    using Motion=PosadkaLifebuoy::Phase;
    const auto& Ring=V.Ring;
    const bool Ready=V.Now==P::Cast && Ring.InReach(V.Mechanic);
    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,Ready ? Mint:Gold);
    if (V.Now==P::Cast)
    {
        const double To=Buoy::Target(V.Mechanic);
        const bool Aim=Ring.Now==Motion::Aim;
        const bool Air=Ring.Now==Motion::Air;
        Label(Aim ? (Ready ? TEXT("E    Бросить круг сейчас!") :
            TEXT("E    Брось круг, когда метка войдёт в светлую полосу")) :
            Air ? TEXT("Круг летит. Держись!") :
            Ring.RangeM<To ? TEXT("Не добросил. Выбираю линь…"):TEXT("Перебросил. Выбираю линь…"),
            L,Y+20,19,Ready ? Mint:Paper,783);
        constexpr float Scale=780.f/float(Buoy::FarM);
        const float Left=L+Scale*float(To-Buoy::Reach),Right=L+Scale*float(To+Buoy::Reach);
        const float Mark=L+Scale*float(Ring.Distance());
        const float Centre=Ready ? std::clamp(Mark,Left,Right):Mark;
        const float Lift=Aim ? 0.f:12.f*float(Ring.Elevation());
        Box(L,Y+63,780,5,Dim);
        Box(Left,Y+59,Right-Left,13,Paper);
        Box(Centre-5,Y+52-Lift,10,27,Ready ? Mint:Gold);
        if (Aim)
            Label(FString::Printf(TEXT("До Утюга %.1f м     •     Дальность броска %.1f м"),To,Ring.Distance()),L,Y+96,17,Ice,783);
        else if (Air)
            Label(FString::Printf(TEXT("До Утюга %.1f м     •     До круга %.1f м     •     Высота %.1f м"),
                To,Ring.Travel(),Ring.Elevation()),L,Y+96,17,Ice,783);
        else
            Label(FString::Printf(TEXT("До Утюга %.1f м     •     До круга %.1f м     •     До броска %.1f с"),
                To,Ring.Travel(),.1*std::ceil(10.*(Ring.HaulTime()-Ring.Elapsed))),L,Y+96,17,Ice,783);
    }
    else if (V.Now==P::Boat)
    {
        Label(V.Hurt ? TEXT("Утюг в круге. Подтяни лодку к крылу"):TEXT("Утюг держится на воде. Подтяни лодку к крылу"),
            L,Y+20,19,Gold,783);
        Label(V.Rope ? TEXT("1    Тянуть лодку за борт"):TEXT("E    Тянуть лодку за борт"),L,Y+54,18,Paper,783);
        Label(!V.Rope ? TEXT("На причале нет троса"):V.UnderDeck ?
            TEXT("2    Достать трос из-под причала"):TEXT("2    Взять у механика трос БПАН"),L,Y+88,18,V.Rope ? Paper:Dim,783);
    }
    else if (V.Now==P::Review)
    {
        Label(TEXT("Царёв вытащил Утюга из воды"),L,Y+20,19,Gold,783);
        Label(V.Pick==1 ? TEXT("Подтянул лодку за борт"):V.UnderDeck ?
            TEXT("Пригодился трос из-под причала"):TEXT("Пригодился трос механика"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Снова к лодке"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::None ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Anton ? TEXT("АНТОН"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(V.Now==P::Entry ? TEXT("ЗАЛИВ    /    Старый причал"):
            V.Now==P::Grip ? TEXT("ЗАЛИВ    /    Спасательный круг"):
            V.Now==P::Pull ? TEXT("ЗАЛИВ    /    У крыла"):TEXT("ЗАЛИВ    /    После спасения"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала у причала       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
