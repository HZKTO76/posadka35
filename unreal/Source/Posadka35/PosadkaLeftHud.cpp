#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaLeftRun.h"

void APosadkaHud::LeftDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaLeft;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=68) return;
    const auto& V=Mode.Motel.Left;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f),Y=Footer-119.f;
        const float X0=Left+20.f;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,V.Now==P::Beat ? Mint:Gold);
        if (V.Now==P::Desk)
        {
            Label(TEXT("ЭФИР СХОДКИ    /    Найди голос Утюга"),X0,Y+16,18,Paper,785);
            for (int I=1;I<=3;++I)
            {
                const bool Visited=(V.Heard&(1<<(I-1)))!=0;
                const auto Tag=!Visited ? TEXT("Слушать"):I==V.Match ? TEXT("Утюг"):
                    I==V.Match%3+1 ? TEXT("Судья"):TEXT("Бпанчик");
                const float A=X0+float(I-1)*264;
                Box(A,Y+62,230,3,V.Track==I ? Gold:Dim);
                Label(FString::Printf(TEXT("%d    %s"),I,Tag),A,Y+43,17,Visited ? Mint:Ice,225);
            }
            Label(V.Found() ? TEXT("E    Оставить друга в левом канале"):
                V.Rejected ? TEXT("Здесь нет Утюга. Проверь другие входы"):
                V.Heard ? TEXT("Нажми номер входа, чтобы послушать его снова"):
                TEXT("1   /   2   /   3       Включить дорожку"),X0,Y+89,18,V.Found() ? Mint:Gold,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(V.Both ? TEXT("E    Сменить и послушать сигнал для Утюга"):
                TEXT("УТЮГ НА ЛИНИИ    /    Ответ Царёва"),X0,Y+14,18,Paper,785);
            Label(TEXT("1    Прочитать куплет"),X0,Y+43,17,Gold,335);
            Label(TEXT("2    Дождаться звонка"),X0+370,Y+43,17,Gold,408);
            Label(V.Bell ? TEXT("3    Подмешать звон бубенца"):V.Gate ? TEXT("3    Два стука по воротам Мамы"):
                TEXT("Нет записи из гаража или у ворот"),X0,Y+74,16,V.Gate || V.Bell ? Gold:Dim,348);
            Label(TEXT("Tab    Вернуться к дорожкам"),X0+370,Y+74,17,Ice,410);
        }
        else if (V.Now==P::Beat)
        {
            Label(V.Auto ? TEXT("Жди метки. Сработает автоподача"):V.Window() ?
                TEXT("E    Сейчас!"):TEXT("E    Подай сигнал на зелёной метке"),X0,Y+16,19,V.Window() ? Mint:Paper,785);
            constexpr float Scale=300.f;
            const float A=X0+24;
            Box(A,Y+49,Scale*float(X::Seconds),4,Dim);
            Box(A+float(V.Punch-V.Tolerance)*Scale,Y+44,float(2.*V.Tolerance)*Scale,14,Mint);
            Box(A+float(V.T)*Scale-2,Y+38,4,26,Paper);
            Label(V.Rejected ? (V.Early ? TEXT("Рано. Дождись метки"):TEXT("Поздно. Лови следующий такт")):
                TEXT("Tab    Выбрать другой ответ"),X0,Y+88,17,Ice,377);
            if (V.Missed && !V.Auto) Label(TEXT("3    Попасть в такт автоматически"),X0+390,Y+88,16,Gold,395);
        }
        else if (V.Ready())
        {
            Label(V.Pick==2 ? TEXT("Бпанчик прикрыл Утюга. Связь есть."):
                TEXT("Два стука. Утюг цел."),X0,Y+20,18,Paper,785);
            Label(TEXT("E    Подтвердить    /    Дальше на автобазу за Утюга"),X0,Y+54,19,Mint,785);
            Label(TEXT("Tab    Изменить ответ"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Engineer ? TEXT("СУДЬЯ"):
                Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ?
                TEXT("ЦАРЁВ"):TEXT("БПАНЧИК"),X0,Y+24,16,Gold,124);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+130,Y+24,19,Paper,648);
            const bool Chat=V.Now==P::Verse && V.Pick==1 && V.Part()==1;
            Label(Chat ? TEXT("Чат    /    Ты из БПАН? Скажи что-нибудь на заниженном!"):
                V.Now==P::Listen ? TEXT("Прямой эфир    /    Левый канал"):
                V.Now==P::Reply && V.Pick==2 ? TEXT("Входящий    /    Утюг"):
                TEXT("68    /    ЛЕВЫЙ КАНАЛ"),X0,Y+69,17,Mint,785);
        }
        Label(TEXT("R    Начать сведение заново       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:167.f,Ink);
    Label(TEXT("68    /    ЛЕВЫЙ КАНАЛ"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("В студию едет Царёв. Tab на стоянке"),44,Top+61,18,Paper,453);
        return;
    }
    const auto Bearing=[&](float Y,double Angle,FLinearColor Tint)
    {
        const FVector2D Origin(480,Y+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
        const auto Head=Origin+Dir*14.;
        Line(Origin-Dir*12.,Head,Tint,2.5f);
        for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Tint,2.5f);
    };
    const auto At=Mode.Car->GetActorLocation();
    const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
    const auto& O=Mode.LeftOrder;
    if (IsValid(Mode.Walker))
    {
        Label(TEXT("Передай ключ на стоянке у ДК"),44,Top+64,18,Paper,453);
        Label(TEXT("Вернись за руль Читырки"),44,Top+114,18,Mint,453);
        return;
    }
    const auto F=Mode.Car->GetActorForwardVector();
    const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
    Label(FString::Printf(TEXT("Студия БПАН в ДК    ·    %.1f м"),G.Metres),44,Top+51,19,Paper,453);
    if (Park)
    {
        Label(!Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться к пульту"):TEXT("E    Открыть эфир"),44,Top+81,18,Mint,453);
        Label(Mode.bLeftMissing ? TEXT("Сцена недоступна. Повтори вход."):
            TEXT("Утюг в эфире. Найди его дорожку."),44,Top+109,17,Dim,453);
    }
    else
    {
        Label(G.OnRoute ? TEXT("M    Карта    ·    К Дому культуры"):TEXT("M    Карта    ·    Вернись на маршрут"),
            44,Top+81,18,Mint,453);
        Label(!G.OnRoute ? TEXT("Сверься с картой до ДК"):
            G.Metres>442. ? TEXT("Восемь метров прямо, затем направо"):
            G.Metres>364. ? TEXT("Держи 10 км/ч до съезда"):
            G.Metres>325. ? TEXT("На поворотах сбавь до 6 км/ч"):
            G.Metres<35. ? TEXT("Прижмись к обочине у ДК"):TEXT("По Энергетиков к студии"),
            44,Top+109,17,Dim,453);
        const auto Target=G.Ahead;
        const double DX=Target.X-.01*At.X,DY=Target.Y-.01*At.Y;
        if (DX*DX+DY*DY>.01) Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
    }
    Label(O.Active() ? TEXT("Backspace    На стоянке сбросить сведение"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
}
