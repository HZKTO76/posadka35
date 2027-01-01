#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaLotRun.h"

void APosadkaHud::LotDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaLot;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=77) return;
    const auto& V=Mode.Motel.Lot;
    const auto& O=Mode.LotOrder;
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
        Label(TEXT("77    /    ЛОТ БЕЗ ЦЕНЫ"),44,Top+22,17,Gold,454);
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
        Label(FString::Printf(TEXT("Гостиница «Север»    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться в коридор"):TEXT("E    Подняться к номеру 405"):
            G.OnRoute ? TEXT("M    Карта пути к гостинице"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bLotMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            TEXT("Вика встречается с покупателем диска"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() || V.Muted ? Mint:Gold);
    if (V.Now==P::Buzz)
    {
        const auto Active=V.Window();
        const bool Past=V.T+1.e-6>=X::Take::LastBuzz;
        Label(TEXT("ТЕЛЕФОН ЦАРЁВА"),L,Y+20,16,Dim,780);
        Label(V.Muted ? TEXT("Без звука. За дверью продолжают говорить"):
            Active ? TEXT("E    Заглушить вибрацию"):
            Past ? TEXT("Вибрацию услышали за дверью"):
            V.Early>0. ? TEXT("Рано. Нажми E ещё раз при вибрации"):
            TEXT("При вибрации нажми E"),L,Y+53,21,V.Muted || Active ? Mint:Paper,780);
        // Длина светлой полосы показывает остаток окна даже при выключенном звуке.
        const double Left=std::clamp((X::Take::LastBuzz-V.T)/(X::Take::LastBuzz-X::Take::FirstBuzz),0.,1.);
        Box(L,Y+88,770,5,Dim);
        if (Active) Box(L,Y+88,770.f*float(Left),5,Mint);
    }
    else if (V.Now==P::Choice)
    {
        Label(V.Muted ? TEXT("Утюг готов записать разговор. Антон может не успеть ответить"):
            TEXT("Покупатель уходит. У Антона мало времени"),L,Y+20,17,Ice,782);
        for (int I=1;I<=2;++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(B.OptionsNow().Label(I))),
                L,Y+21+I*34,19,Paper,782);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("Антон оставит считалку в студии"):TEXT("Антон не ответил"),L,Y+20,19,Gold,783);
        Label(V.Pick==1 ? TEXT("Утюг знает, где искать кассету"):
            V.Muted ? TEXT("Утюг сохранил голос Вики для Ромы"):TEXT("Покупатель ушёл. Записи нет"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Вернуться к выбору"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        const auto Who=Cue.Actor==X::Voice::Vika ? TEXT("ВИКА"):Cue.Actor==X::Voice::Anton ?
            TEXT("АНТОН"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ?
            TEXT("ЦАРЁВ"):TEXT("ЗВУК");
        Label(Who,L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(Cue.Actor==X::Voice::Vika ? TEXT("НОМЕР 405    /    За дверью"):
            Cue.Actor==X::Voice::Anton ? TEXT("АНТОН    /    По телефону"):
            TEXT("СЕВЕР    /    Коридор четвёртого этажа"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в коридоре       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
