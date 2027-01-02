#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::CylinderDirection(const APosadkaMode& Mode,float Top)
{
    namespace X=PosadkaCylinder;
    using C=X::Cue;
    if (Mode.Chapters.Book.Page!=61) return;
    const auto& V=Mode.CylinderRun;
    const auto& O=Mode.CylinderOrder;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    Box(26,Top,510,Warn ? 230.f:202.f,Ink);
    Label(TEXT("61    /    ВОСЕМЬ ЦИЛИНДРОВ"),44,Top+21,17,Gold,380);
    if (Warn) Label(Mode.ChapterWarning,44,Top+209,16,Gold,465);
    if (!IsValid(Mode.Car) || Mode.Walker || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole() ||
        (!Mode.CylinderOwn && Mode.Variant!=PosadkaLineup::Torp))
    {
        Label(Mode.CylinderOwn && IsValid(Mode.Car) && Mode.Car->TyreState().Overturned && Mode.Pursuit.Stars ?
            TEXT("R    Поднять Тройку здесь. Погоня продолжится."):
            Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            Mode.Walker ? TEXT("F    Вернись в машину"):
            !Mode.ChapterRole() ? TEXT("Tab    Передай руль Царёву на стоянке"):
            IsValid(Mode.Car) && Mode.Car->TyreState().Overturned ? TEXT("R    Вернись на колёса"):
            TEXT("В гараже выбери Читырку"),44,Top+62,18,Paper,469);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const X::Point At{P.X*.01,P.Y*.01};
    const bool AtHotel=X::Gap(At)<=X::Radius,Stopped=Mode.CanPassKey();
    const bool Speaking=V.Left>0. && *X::Say(V.Playing);
    if (V.Running())
    {
        const double Kmh=V.FrameKmh;
        const bool SpeedOK=V.SpeedOK();
        Label(FString::Printf(TEXT("%s    ·    %.0f м до отеля    ·    %d / 3"),
            V.Pick==1 ? TEXT("Читырка"):TEXT("Тройка"),V.ToGo(),std::popcount(unsigned(V.Good))),44,Top+51,18,Paper,469);
        const auto Action=V.Finish() && AtHotel ? (!Stopped ? TEXT("Остановись у «Севера»"):
            V.ReturnFailed ? TEXT("E    Повтори возврат. Круг на месте"):TEXT("E    Завершить дубль")):
            V.Next()==3 ? TEXT("Припаркуйся у «Севера»"):!V.Framed() ? TEXT("Держи от 14 до 42 км/ч в зоне съёмки"):
            SpeedOK ? TEXT("E    Снимай сейчас"):Kmh<X::Slow ? TEXT("Разгонись до 14 км/ч"):TEXT("Сбавь до 42 км/ч");
        Label(Action,44,Top+80,19,V.Framed() && SpeedOK ? Mint:Gold,469);
        Box(44,Top+103,463,4,Dim);
        const double Scale=463./X::Arc().back();
        for (int I=0;I<3;++I)
        {
            const auto Shade=(V.Good&(1<<I)) ? Mint:(V.Seen&(1<<I)) ? Ink:Gold;
            Box(44.f+float(463.*.25*(I+1)-X::Window*Scale),Top+99,float(2.*X::Window*Scale),12,Shade);
        }
        Box(42.f+float(Scale*V.S),Top+96,4,18,Paper);
        if (V.Flash>0. && V.LastCue!=C::Roll)
            Label(V.LastCue==C::Kept ? TEXT("Снято"):V.LastCue==C::Outside ? TEXT("Дождись метки"):
                V.LastCue==C::Missed ? TEXT("Проехали без кадра"):TEXT("Попробуй ещё раз до конца зоны"),44,Top+135,17,Ice,469);
        else if (V.Next()<3)
            Label(FString::Printf(TEXT("Кадр %d   ·   %.0f м   ·   %.0f км/ч"),V.Next()+1,
                std::max(0.,V.Until()),Kmh),44,Top+135,17,Dim,469);
    }
    else if (V.Desk)
    {
        // Утюг переименовал первый пустой дубль. Это название файла, без реплики.
        Label(V.Blooper && V.Left>0. && V.Playing==X::Event::Done ? TEXT("Утюг назвал дубль «Это фиаско, оператор»"):
            V.Shot==2 ? TEXT("Тройка   ·   из общака уйдёт 100 тыс. $"):
            V.Shot==1 ? TEXT("Читырка   ·   двор и Бпанчик в клипе"):
            V.Compare ? TEXT("Кого снимаем для клипа?"):TEXT("Два пробных круга   ·   прокат пока бесплатный"),
            44,Top+54,18,Paper,469);
        const auto Marks=[](int Take){return Take<0 ? TEXT("—"):Take==7 ? TEXT("3/3"):
            std::popcount(unsigned(Take))==2 ? TEXT("2/3"):Take ? TEXT("1/3"):TEXT("0/3");};
        Label(FString::Printf(TEXT("1   Читырка   %s        2   Тройка   %s"),Marks(O.Own),Marks(O.Rent)),
              44,Top+87,18,Ice,469);
        Label(V.Reconsider ? TEXT("К выбору после ответа"):
            V.Shot ? (O.Mask(V.Shot)==7 ? TEXT("Есть отражение афиши"):TEXT("Берём доступные кадры")):
            V.Compare ? TEXT("1 или 2    Выбрать машину"):V.Failed ? TEXT("Прокат недоступен. Повтори попытку."):
            Speaking ? TEXT("Обсуждаем съёмку с Утюгом"):
            O.Both() ? TEXT("3    К монтажу      1 или 2    Переснять"):
            TEXT("Выбери машину для заезда"),44,Top+124,17,Gold,469);
    }
    else
    {
        Label(FString::Printf(TEXT("Стоянка «Севера»    ·    %.0f м"),X::Gap(At)),44,Top+51,19,Paper,469);
        Label(Mode.CylinderOwn && V.ReturnFailed ? TEXT("R    Повтори возврат Тройки"):
            !AtHotel ? TEXT("M    Карта    ·    Вернись к старту"):!Stopped ? TEXT("Остановись у отеля"):
            Speaking ? TEXT("Дубль прерван. Ждём на стоянке"):
            Mode.CylinderOwn ? TEXT("E    Вернуть Тройку"):O.Active() ? TEXT("E    Продолжить съёмку"):
            TEXT("E    Сравнить машины на одном маршруте"),44,Top+85,18,Mint,469);
        if (O.Active()) Label(O.Both() ? TEXT("Оба дубля сохранены"):
            O.Own>=0 ? TEXT("Читырка снята. Осталась Тройка."):TEXT("Тройка снята. Осталась Читырка."),44,Top+123,17,Dim,469);
    }
    if (Speaking)
        Label(FString::Printf(TEXT("%s   /   %s"),UTF8_TO_TCHAR(X::Who(V.Playing)),UTF8_TO_TCHAR(X::Say(V.Playing))),
              44,Top+173,16,Mint,469);
    else Label(V.Running() ? TEXT("Backspace    Прервать круг"):V.Shot ? TEXT("E    Подтвердить      Backspace    Назад"):
        V.Desk ? TEXT("Backspace    Назад"):Mode.CylinderOwn ? (V.ReturnFailed ?
        TEXT("Машину пока не приняли"):TEXT("R    Отменить прокат")):
        O.Active() ? TEXT("Backspace    Сбросить съёмку"):TEXT("I    Читка"),44,Top+173,16,Dim,469);
    if (V.Desk || (AtHotel && (!V.Running() || V.Finish()))) return;
    const auto Aim=V.Aim();
    const double DX=Aim.X-At.X,DY=Aim.Y-At.Y;
    const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
    const FVector2D Origin(499,Top+22),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Gold,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Gold,2.5f);
}
