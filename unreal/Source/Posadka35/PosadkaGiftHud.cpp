#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaLineRoad.h"
#include "PosadkaGiftRun.h"

void APosadkaHud::GiftDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaGift;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=82) return;
    const auto& V=Mode.Motel.Gift;
    const auto& O=Mode.GiftOrder;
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
        Label(TEXT("82    /    ГОСТИНЕЦ ОТ БАТИ"),44,Top+22,17,Gold,454);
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
        const double DX=PosadkaLine::Venue.X-X0,DY=PosadkaLine::Venue.Y-Y0;
        const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
        const double Metres=PosadkaLine::Distance(X0,Y0);
        const bool Park=Metres<=PosadkaLine::Radius;
        const bool Stopped=Mode.CanPassKey(),Partner=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Кафе «Привал»    /    %.1f м"),Metres),44,Top+51,18,Paper,403);
        Label(!Partner ? Stopped ? TEXT("Tab    Передать руль Утюгу"):TEXT("Остановись и передай руль Утюгу"):
            !Park ? TEXT("M    Кафе на карте"):!Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить у окна"):TEXT("E    Подойти к окну"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bGiftMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Heard ? TEXT("Вы уже слышали звук за дверью"):
            Park ? TEXT("Утюг    /    Сверь рассказ Бати"):
            TEXT("Окраина за гаражами"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            B.LotTape ? TEXT("У тебя есть запись из «Севера»"):
            TEXT("Царёв    /    Про перстень я ему не говорил"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        const auto At=[&](double T){return L+766.f*float(T/X::ListenSeconds);};
        const auto A=At(X::Take::First),Z=At(X::Take::Last);
        Label(V.Repeated ? TEXT("ПОВТОР    /    ЗА ДВЕРЬЮ"):TEXT("УТЮГ    /    ЗА ДВЕРЬЮ"),L,Y+19,16,Dim,780);
        Label(V.Matched ? TEXT("Тот же ключ. Царь, погоди!"):
            V.Window() ? TEXT("E    Отметить повтор"):
            V.T+1.e-6>=X::Take::Last ? TEXT("Не разобрать. Царь, стой рядом"):
            V.Early>0. ? TEXT("Рано. Жди второго звона"):
            TEXT("Второй раз звякнет ключ — нажми E"),L,Y+49,21,V.Matched || V.Window() ? Mint:Paper,780);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,V.Window() || V.Matched ? Mint:Gold);
        Box(Z,Y+87,At(X::ListenSeconds)-Z,4,Dim);
        Box(At(1.4)-1,Y+80,2,18,Ice);
        if (V.Matched && V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,Mint);
        Box(At(V.T)-1,Y+74,2,29,Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("УТЮГ    /    КОМУ ДАТЬ ПОСЛУШАТЬ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+18+I*26,18,Paper,780);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("РОМА НА СВЯЗИ"):V.Pick==2 ? TEXT("ТЕЛЕФОН ВЫКЛЮЧЕН"):
            TEXT("СВЕРИЛИ С ЗАПИСЬЮ ИЗ «СЕВЕРА»"),L,Y+18,17,Gold,780);
        Label(V.Matched ? TEXT("Утюг узнал склейку. Доверие +1"):
            TEXT("Царёв услышал звон ключа"),L,Y+44,19,Paper,784);
        Label(TEXT("К Гоше идём вдвоём"),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            Cue.Actor==X::Voice::Batya ? TEXT("БАТЯ"):TEXT("РОМА"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Roma ? TEXT("ПО ТЕЛЕФОНУ"):Cue.Actor==X::Voice::Batya ?
            TEXT("ЗА ОКНОМ ВЫДАЧИ"):TEXT("КАФЕ «ПРИВАЛ»"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
