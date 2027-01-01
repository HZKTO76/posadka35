// №86. Та же стоянка у башни, два водителя. Ленту у люка видно и без звука.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaRoofRun.h"
#include <numbers>

void APosadkaHud::RoofDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaRoof;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=86) return;
    const auto& V=Mode.Motel.Roof;
    const auto& O=Mode.RoofOrder;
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
        Label(TEXT("86    /    ВЫШЕ ТОЛЬКО КРЫША"),44,Top+22,17,Gold,454);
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
        const double DX=PosadkaGrace::Venue.X-X0,DY=PosadkaGrace::Venue.Y-Y0;
        const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
        const double Metres=PosadkaGrace::Distance(X0,Y0);
        const bool Park=Metres<=PosadkaGrace::Radius;
        const bool Stopped=Mode.CanPassKey(),Partner=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Башня у «Севера»    /    %.1f м"),Metres),44,Top+51,18,Paper,403);
        Label(!Park ? TEXT("M    Крыша башни на карте"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить на крыше"):
            Partner ? TEXT("E    На крышу за Утюга"):TEXT("E    На крышу за Царёва"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bRoofMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Heard ? O.Matched ? TEXT("У люка удалось расслышать разговор"):TEXT("Порыв заглушил разговор"):
            B.GraceTape ? TEXT("Рому можно предупредить об Утюге"):
            TEXT("Наверху с Гошей кто-то спорит"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            !Park ? TEXT("Стоянка у гостиницы на Советской"):
            !Stopped ? TEXT("На стоянке можно сменить водителя"):
            Partner ? TEXT("Tab    За руль сядет Царёв"):TEXT("Tab    За руль сядет Утюг"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        const auto At=[&](double T){return L+600.f*float(T/X::ListenSeconds);};
        const auto A=At(V.First()),Z=At(V.Last());
        Label(V.Retried ? TEXT("ВТОРАЯ ПОПЫТКА    /    ФИКСАТОР ЛЮКА"):
            V.Repeated ? TEXT("ПОВТОР    /    ФИКСАТОР ЛЮКА"):
            TEXT("ЦАРЁВ    /    ФИКСАТОР ЛЮКА"),L,Y+19,16,Dim,605);
        Label(V.Matched ? TEXT("Люк держится. Слушай"):
            V.Window() ? TEXT("E    Прижми фиксатор сейчас!"):
            V.CanRetry() ? TEXT("Мимо. Tab    Поймать порыв ещё раз"):
            V.Hit>=0. || V.T+1.e-6>=V.Last() ? TEXT("За грохотом люка ничего не слышно"):
            V.Early>0. ? TEXT("Рано. Дождись порыва"):
            TEXT("Лента вытянется — нажми E и прижми фиксатор"),L,Y+49,21,V.Matched || V.Window() ? Mint:Paper,605);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,V.Window() ? Mint:Gold);
        Box(Z,Y+87,At(X::ListenSeconds)-Z,4,Dim);
        if (V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,V.Matched ? Mint:Ice);
        Box(At(V.Hit>=0. ? V.Hit:V.T)-1,Y+74,2,29,V.Matched || V.Window() ? Mint:Paper);

        // На ленте у люка и на её копии внизу кадра одинаковый угол.
        const double Angle=(V.RibbonAngle())*std::numbers::pi/180.;
        const FVector2D Post(L+652,Y+31),Step(std::cos(Angle)*20.,-std::sin(Angle)*20.);
        Box(L+650,Y+22,4,81,Dim);
        Box(L+638,Y+101,28,3,Dim);
        for (int I=0;I<6;++I)
            Line(Post+Step*I,Post+Step*(I+1),I%2 ? Paper:V.Window() ? Mint:Gold,10.f-I);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(V.Partner ? TEXT("УТЮГ    /    КЛЮЧИ ОТ ЧИТЫРКИ"):TEXT("ЦАРЁВ    /    КЛЮЧИ ОТ ЧИТЫРКИ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+18+I*26,18,Paper,780);
    }
    else if (V.Ready())
    {
        Label(V.Pick==2 ? TEXT("ЧИТЫРКА    /    ПОД БАШНЕЙ"):TEXT("ЧИТЫРКА    /    КЛЮЧИ У РОМЫ"),L,Y+18,17,Gold,780);
        Label(V.Pick==3 ? TEXT("Рома вернётся за Утюгом    ·    Доверие +1"):
            V.Pick==1 ? TEXT("Рома спрячет машину в гараже"):TEXT("Ключи остались у друзей"),L,Y+44,19,Paper,784);
        Label(V.Matched ? TEXT("Рокко знает два коротких свистка"):TEXT("Хлопок люка заглушил разговор"),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            Cue.Actor==X::Voice::Roma ? TEXT("РОМА"):Cue.Actor==X::Voice::LugMug ? TEXT("ЛУГ МУГ"):
            TEXT("ГОША"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Roma ? TEXT("ПО ТЕЛЕФОНУ"):TEXT("КРЫША БАШНИ"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
