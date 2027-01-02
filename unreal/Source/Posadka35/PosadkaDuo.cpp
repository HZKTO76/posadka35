// Одна передача управления для поездки по городу и эпизодов «Двух ключей».
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaWalker.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::CanPassKey() const
{
    return !Pursuit.Stars && AtRestForKey();
}

bool APosadkaMode::AtRestForKey() const
{
    if ((!bStory && !bFreeDuo) || bMap || bGarage || !IsValid(Driver) || !Driver->HasAuthority() ||
        !IsValid(Car) || !IsValid(Car->Pilot) || Car->TyreState().Overturned ||
        (Story.Mode!=PosadkaStory::Phase::Travel && Story.Mode!=PosadkaStory::Phase::Finished))
        return false;
    if (Walker)
        return IsValid(Walker) && Car->IsParked() && Walker->HoldsCar(Car) && Walker->CanHandOver(Companion,Driver);

    // На вершине прыжка мгновенная скорость может быть почти нулевой.
    // Не менять водителя до опоры, пока машина вращается или падает.
    return Driver->GetPawn()==Car && Driver->GetViewTarget()==Car && !Car->IsParked() &&
        Car->bGrounded && Car->GetActorUpVector().Z>=.85 &&
        FMath::Abs(Car->Drive.YawRate)<.15 && Car->GetVelocity().Size()*.036<1.;
}

bool APosadkaMode::PassKey()
{
    return !Pursuit.Stars && SwapStoppedDriver();
}

// №58 и №81 могут вызвать этот метод при потере контакта с патрулём.
// Проверку опоры, скорости и фактической смены модели не пропускает ни один вызов.
bool APosadkaMode::SwapStoppedDriver()
{
    if (!AtRestForKey()) return false;
    const bool bUtug=Story.Partner()==PosadkaStory::Hero::Utyug;
    const double Speed=(Walker ? Walker->GetVelocity() : Car->GetVelocity()).Size()*.036;
    return Story.Transfer(Speed,true,true,[this,bUtug]()
    {
        // На улице у каждого остаётся собственный актор, координаты и фаза шага.
        // Скрытому водителю также понадобится новая сетка при посадке.
        if (Walker)
        {
            const auto* Current=Walker->FindComponentByClass<UPosadkaHero>();
            const auto* Waiting=Companion->FindComponentByClass<UPosadkaHero>();
            if (!IsValid(Current) || !IsValid(Waiting) ||
                !Current->HasRole(!bUtug) || !Waiting->HasRole(bUtug)) return false;
        }
        if (!Car->Pilot->SetPartner(bUtug)) return false;
        if (!Walker) return true;
        if (!Walker->HandOver(Companion,Driver))
        {
            Car->Pilot->SetPartner(!bUtug);
            return false;
        }
        Swap(Walker,Companion);
        return true;
    });
}

void APosadkaMode::RestoreLead()
{
    // Режим может получить уже созданную машину до BeginPlay её компонентов.
    // Читаем слот один раз, когда можно отличить отсутствие сетки от порядка запуска.
    bLeadPending=!Car->Pilot->HasBegunPlay();
    if (bLeadPending) return;
    if (!bStoryRehearsal && !ReadStory())
    {
        bStoryRehearsal=true;
        StoryWarning=TEXT("Сохранение недоступно. Игра без записи.");
    }
    if (!Car->Pilot->SetPartner(Story.Lead==PosadkaStory::Hero::Utyug))
    {
        bStoryRehearsal=true;
        StoryWarning=TEXT("Модель недоступна. Игра без записи.");
        if (Car->Pilot->HasRole(false)) Story.Lead=PosadkaStory::Hero::Tsarev;
    }
}

void APosadkaMode::RecordLead()
{
    if (!bStoryRehearsal && !SaveStory())
    {
        bStoryRehearsal=true;
        StoryWarning=TEXT("Запись не удалась. Дальше без сохранения.");
    }
}

// Вне активной миссии, включая поездку за другой машиной между сценами.
// Здесь нет продвижения маршрута и выбора реплик.
bool APosadkaMode::TickDuo()
{
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    if (!Press(EKeys::Tab) || Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::R) || Press(EKeys::F))
        return false;
    // После ареста Утюг недоступен до встречи у ворот. При переходе
    // из читки остаётся доступным возврат от Утюга к Царёву.
    if (Chapters.Book.Page>=1 && Chapters.Book.Page<=7 &&
        Story.Lead==PosadkaStory::Hero::Tsarev) return true;
    // После засады разрешена только передача от раненого к Утюгу.
    if (bChapters && PosadkaBeat::Injury(Chapters.Book.Page) &&
        (Story.Lead==PosadkaStory::Hero::Utyug || Press(EKeys::E) || Press(EKeys::I) ||
         Press(EKeys::Enter) || Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three) ||
         Press(EKeys::BackSpace) || Press(EKeys::M) || Press(EKeys::G))) return true;
    const bool Halt=Chapters.Book.Page==79;
    const bool Roof=Chapters.Book.Page==86;
    const bool Rocco=Chapters.Book.Page==87;
    if ((Halt || Roof || Rocco || (Chapters.Book.Page>=88 && Chapters.Book.Page<=91)) && (Press(EKeys::M) || Press(EKeys::I) || Press(EKeys::G) || Press(EKeys::E) ||
                 Press(EKeys::BackSpace) || Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three)))
        return false;
    if (!PassKey()) return false;
    // Пешком и на другой машине передачу принимает этот обработчик вместо TickHalt.
    const bool Partner=Story.Lead==PosadkaStory::Hero::Utyug;
    if (Halt && HaltOrder.Active() && HaltOrder.Partner!=Partner)
    {
        HaltOrder.Partner=Partner;
        SaveChapters();
    }
    if (Roof && RoofOrder.Active() && RoofOrder.Partner!=Partner)
    {
        RoofOrder.Partner=Partner;
        SaveChapters();
    }
    RecordLead();
    return true;
}
