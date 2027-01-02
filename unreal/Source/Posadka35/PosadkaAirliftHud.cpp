#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaAirliftRun.h"

void APosadkaHud::AirliftDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaAirlift;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=69) return;
    const auto& V=Mode.Motel.Airlift;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active() && !V.Road())
    {
        const float X0=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
        Box(X0-20,Y,828,H-Y-12,Ink);
        Box(X0-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
        if (V.Now==P::Sweep)
        {
            Label(FString::Printf(TEXT("КОПИЯ    /    Гнездо %d"),V.Code),X0,Y+18,18,Paper,310);
            Label(V.Auto ? TEXT("Бпанчик держит талон"):V.Window() ? TEXT("E    Сейчас!"):
                TEXT("E    Нажми в зелёной зоне"),X0+345,Y+18,19,V.Window() ? Mint:Paper,438);
            for (int I=0;I<3;++I)
            {
                const float A=X0+I*260.f;
                Box(A,Y+50,254.f,4,V.Lit()==I+1 ? Paper:Dim);
                Label(FString::Printf(TEXT("%d"),I+1),A+114,Y+71,15,V.Code==I+1 ? Mint:Dim,30);
            }
            Box(X0+float(V.Target()-.2)*260.f,Y+44,104.f,14,Mint);
            Box(X0+float(V.T)*260.f-2.f,Y+38,4,26,Paper);
            Label(TEXT("Tab    Оставить талон у диспетчера"),X0,Y+96,16,Ice,785);
        }
        else if (V.Now==P::Miss && !V.Audible())
        {
            Label(TEXT("Оттиск не вышел. Ещё раз?"),X0,Y+20,19,Gold,785);
            Label(TEXT("E    Повторить       3    Попросить Бпанчика помочь"),X0,Y+54,18,Paper,785);
            Label(TEXT("Tab    Продолжить без копии"),X0,Y+88,17,Ice,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(V.Copy ? TEXT("Копия у тебя. Бпанчик ждёт ответа."):TEXT("Талон забрали. Бпанчик ждёт ответа."),
                X0,Y+20,19,Gold,785);
            Label(V.Copy ? TEXT("1    Показать копию и рассказать об Антоне"):
                TEXT("1    Предупредить о плане Антона на словах"),X0,Y+54,18,Paper,785);
            Label(TEXT("2    Промолчать"),X0,Y+88,18,Paper,785);
        }
        else if (V.Ready())
        {
            Label(V.Pick==1 ? TEXT("Бпанчик в курсе. Он поможет с переносом."):
                TEXT("Бпанчик не знает о затее Антона."),X0,Y+20,18,Paper,785);
            Label(TEXT("E    Подтвердить    /    Дальше решите, где будет показ"),X0,Y+54,19,Mint,785);
            Label(V.Copy ? TEXT("Tab    Изменить ответ       Номер рейса пригодится на перроне"):
                TEXT("Tab    Изменить ответ"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("БПАНЧИК"),
                X0,Y+24,16,Gold,128);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+140,Y+24,19,Paper,638);
            if (V.Now==P::Entry && V.Part()>=2)
                Label(FString::Printf(TEXT("Копирка под талоном    /    Запомни гнездо %d"),V.Code),X0,Y+69,17,Mint,785);
            else Label(TEXT("СОСНЫ    /    Проходная"),X0,Y+69,17,Ice,785);
        }
        Label(TEXT("R    С начала у проходной       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:167.f,Ink);
    Label(TEXT("69    /    БЕЗ ПОСАДОЧНОГО"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("Передай руль Утюгу. Tab на стоянке"),44,Top+61,18,Paper,453);
        return;
    }
    const auto Bearing=[&](float Y,double Angle,FLinearColor Tint)
    {
        const FVector2D Origin(480,Y+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
        const auto Head=Origin+Dir*14.;
        Line(Origin-Dir*12.,Head,Tint,2.5f);
        for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Tint,2.5f);
    };
    const auto& O=Mode.AirliftOrder;
    const auto At=Mode.Car->GetActorLocation();
    const bool Park=X::Distance(O.Aboard,.01*At.X,.01*At.Y)<=X::Radius;
    if (IsValid(Mode.Walker))
    {
        Label(TEXT("Вернись за руль Читырки"),44,Top+64,18,Paper,453);
        return;
    }
    const auto F=Mode.Car->GetActorForwardVector();
    const auto G=X::Guide(O.Aboard,.01*At.X,.01*At.Y,F.X,F.Y);
    Label(O.Aboard ? FString::Printf(TEXT("Сосны    ·    %.1f м"),G.Metres):
        FString::Printf(TEXT("Автобаза    ·    %.1f м"),G.Metres),44,Top+51,19,Paper,453);
    if (V.Road())
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("БПАНЧИК"),44,Top+81,16,Gold,405);
        Label(UTF8_TO_TCHAR(Cue.Text),44,Top+109,18,Paper,453);
        Label(V.Now==P::Board ? TEXT("Стой до щелчка ремня"):TEXT("Держи курс на Сосны"),44,Top+138,16,Ice,453);
    }
    else
    {
        if (Park)
        {
            Label(O.Aboard && !O.Heard ? TEXT("Дослушай Бпанчика"):
                !Mode.CanPassKey() ? TEXT("Останови Читырку"):
                O.Aboard ? TEXT("E    К окну диспетчера"):TEXT("E    Подобрать Бпанчика"),44,Top+81,18,Mint,453);
            Label(Mode.bAirliftMissing ? TEXT("Сцена недоступна. Повтори вход."):
                O.Aboard ? TEXT("Пропуска выдают у ангара"):TEXT("Пассажир ждёт справа"),44,Top+109,17,Dim,453);
        }
        else
        {
            Label(!G.OnRoute ? TEXT("M    Карта    ·    Вернись на маршрут"):
                O.Aboard ? TEXT("M    Карта    ·    К аэродрому"):TEXT("M    Карта    ·    На автобазу"),
                44,Top+81,18,Mint,453);
            Label(G.Metres<35. ? TEXT("Сбавь скорость и встань у обочины"):
                O.Aboard ? TEXT("Бпанчик в машине"):TEXT("Забери Бпанчика на Энергетиков"),44,Top+109,17,Dim,453);
        }
        Label(O.Aboard ? TEXT("Backspace    На стоянке сбросить поездку"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
    }
    if (!Park)
    {
        const auto Target=G.Ahead;
        const double DX=Target.X-.01*At.X,DY=Target.Y-.01*At.Y;
        if (DX*DX+DY*DY>.01) Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
    }
}
