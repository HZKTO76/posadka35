// «Сюжет по главам». Утюг — лучший друг Царёва. На развязку влияют
// доверие друзей, прежняя жестокость и общак гаража в целых долларах.
#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>

namespace PosadkaChapters
{
enum class Vitya { Deal, Shoot };
enum class Trust { Partners, InSync, Split }; // Напарники, «Спелись», распад дуэта.
enum class Profile { Clean, Violent };
enum class Decision
{
    Surrender, StayDown, Defend, // башня
    Charge, Swim,               // мост
    LeaveAlone, CoverUtyug, GoSeparateWays
};
enum class Ending : std::uint8_t
{
    Bog=1, Sacrifice, Defend, NoSurrender, FailedSwim, TakeBlame, TwoYearsLater,
    LeaveAlone, CoverUtyug, GoSeparateWays
};

inline constexpr std::int64_t GarageTarget=2'000'000;
struct Facts
{
    Trust Bond=Trust::Partners;
    // Сценарий не задаёт числового порога жестокости. Берём уже
    // определённый кампанией профиль до выбора у конвоя.
    Profile Record=Profile::Clean;
    std::int64_t GarageDollars=0;
};
struct Outcome
{
    Ending Id;
    bool MoneyForCar=false; // Судьба общака в вариантах 4 и 5.
    bool Adapted=false;
};

constexpr bool Provisional(Ending Id)
{
    return Id>=Ending::LeaveAlone && Id<=Ending::GoSeparateWays;
}

namespace Options
{
inline constexpr Decision Tower[]{Decision::Surrender,Decision::StayDown,Decision::Defend};
inline constexpr Decision Bridge[]{Decision::Charge,Decision::Swim};
inline constexpr Decision Apart[]{Decision::LeaveAlone,Decision::CoverUtyug,Decision::GoSeparateWays};
}

constexpr std::span<const Decision> Choices(Vitya First,Trust Bond)
{
    if (First!=Vitya::Deal && First!=Vitya::Shoot) return {};
    // Адаптация предварительных исходов 8–10. Витя определяет место
    // развязки и после распада дуэта, а Царёв решает, прикрывать ли друга.
    if (Bond==Trust::Split) return Options::Apart;
    if (Bond!=Trust::Partners && Bond!=Trust::InSync) return {};
    if (First==Vitya::Deal) return Options::Tower;
    return Options::Bridge;
}

constexpr std::optional<Outcome> Resolve(Vitya First,Decision Last,Facts Past)
{
    const auto Allowed=Choices(First,Past.Bond);
    if (Past.GarageDollars<0 || (Past.Record!=Profile::Clean && Past.Record!=Profile::Violent) ||
        std::find(Allowed.begin(),Allowed.end(),Last)==Allowed.end()) return std::nullopt;
    const bool Funded=Past.GarageDollars>=GarageTarget;
    switch (Last)
    {
    case Decision::Surrender: return Outcome{Ending::Bog};
    case Decision::StayDown: return Outcome{Ending::Sacrifice};
    case Decision::Defend: return Outcome{Ending::Defend};
    case Decision::Charge: return Outcome{Ending::NoSurrender,Funded};
    case Decision::Swim:
        if (Past.Record==Profile::Violent) return Outcome{Ending::FailedSwim,Funded};
        if (Funded && Past.Bond==Trust::InSync) return Outcome{Ending::TwoYearsLater};
        // В тексте не разобран обеспеченный дуэт без уровня «Спелись».
        // Адаптация сохраняет исход 6 без воссоединения из исхода 7.
        return Outcome{Ending::TakeBlame,false,Funded};
    case Decision::LeaveAlone: return Outcome{Ending::LeaveAlone,false,true};
    case Decision::CoverUtyug: return Outcome{Ending::CoverUtyug,false,true};
    case Decision::GoSeparateWays: return Outcome{Ending::GoSeparateWays,false,true};
    }
    return std::nullopt;
}

constexpr const char* Prompt(Decision Last)
{
    switch (Last)
    {
    case Decision::Surrender: return "Сдаться Вите у башни";
    case Decision::StayDown: return "Царёв выйдет с оружием. Утюг останется в укрытии";
    case Decision::Defend: return "Выйти за Царёвым и прикрыть его";
    case Decision::Charge: return "Прорываться через оцепление на мосту";
    case Decision::Swim: return "Уходить с моста вплавь";
    case Decision::LeaveAlone: return "Уйти одному, пока есть шанс";
    case Decision::CoverUtyug: return "Прикрыть отход Утюга";
    case Decision::GoSeparateWays: return "Договориться о двух путях отхода";
    }
    return "";
}

constexpr const char* Title(Ending Id)
{
    switch (Id)
    {
    case Ending::Bog: return "Болото";
    case Ending::Sacrifice: return "Жертва Царёва";
    case Ending::Defend: return "Защитить Царёва";
    case Ending::NoSurrender: return "Не сдаваться";
    case Ending::FailedSwim: return "Неудачный побег вплавь";
    case Ending::TakeBlame: return "Царёв берёт вину на себя";
    case Ending::TwoYearsLater: return "Два года спустя";
    case Ending::LeaveAlone: return "Царёв уходит один";
    case Ending::CoverUtyug: return "Утюг на свободе";
    case Ending::GoSeparateWays: return "Порознь";
    }
    return "";
}

constexpr const char* Epilogue(Outcome Result)
{
    switch (Result.Id)
    {
    case Ending::Bog:
        return "Друзья сдаются у башни. Витя нарушает сделку и убивает обоих.";
    case Ending::Sacrifice:
        return "Царёв выходит с оружием и погибает. Утюг остаётся в укрытии. Позже он снова берётся за старое.";
    case Ending::Defend:
        return "Утюг бросается на помощь Царёву. Оба погибают в перестрелке у башни.";
    case Ending::NoSurrender:
        return Result.MoneyForCar
            ? "Друзья гибнут при прорыве через оцепление. Общак гаража идёт на Читырку."
            : "Друзья гибнут при прорыве через оцепление на мосту.";
    case Ending::FailedSwim:
        return Result.MoneyForCar
            ? "Оба погибают, пытаясь уйти вплавь. Общак гаража идёт на Читырку."
            : "Царёв и Утюг пытаются уйти вплавь. Оба погибают.";
    case Ending::TakeBlame:
        return "Утюг доплывает до берега. Царёв берёт всю вину на себя и попадает в тюрьму.";
    case Ending::TwoYearsLater:
        return "Утюг добивается освобождения Царёва. У ворот его ждут лучший друг и Читырка.";
    case Ending::LeaveAlone:
        return "Царёв бросает Утюга и скрывается один.";
    case Ending::CoverUtyug:
        return "Царёв погибает, прикрывая отход Утюга. Утюг остаётся на свободе.";
    case Ending::GoSeparateWays:
        return "Оба выбираются живыми. С этого дня у каждого своя дорога.";
    }
    return "";
}
}
