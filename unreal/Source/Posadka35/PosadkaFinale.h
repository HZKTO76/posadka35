// Эпилог. Пять планов сходки перед тремя планами последствий.
// Монтаж привязан к времени истории. Пересадка после титров не меняет того,
// кто погиб или что было записано на исходной дорожке.
#pragma once
#include "PosadkaTwoKeys.h"

namespace PosadkaStory
{
inline bool Finale(const Campaign& C)
{
    return C.Place==Stop::End && !C.Legacy && C.Mode==Phase::Scene;
}

inline constexpr double ScrapeCut=21.4;

inline Line CurrentLine(const Campaign& C,bool ProjectorSolved=false,bool Copied=false)
{
    if (!Finale(C)) return Dialogue(C,ProjectorSolved,Copied)[Cut(C.Time)];
    if (C.Time>=20.)
    {
        auto Reply=Dialogue(C)[Cut(C.Time-20.)];
        // Начало реплики на колесе. Не сбрасываем субтитр на склейке.
        if (C.WitnessStopsLive() && C.Time>=ScrapeCut && C.Time<24.)
            Reply.Camera=C.Lead==Hero::Utyug ? Shot::Driver:Shot::Witness;
        return Reply;
    }

    using enum Shot;
    const auto Voice=[&](Hero H,const char* Words)
    {
        return Line{C.Lead==H ? Driver:Witness,Name(H),Words};
    };
    if (C.Time<4.)
    {
        if (C.Live)
            return Voice(Hero::Tsarev,"Харовск, глуши моторы. Утюг, это тебе.");
        if (C.Tragedy())
            return {Rear,"Гром","Поздно шептаться. Микрофон уже в эфире."};
        return Voice(Hero::Tsarev,"Утюг, сперва тебе. Как в первом гараже.");
    }

    if (C.Final==Ending::Premiere && C.WitnessStopsLive())
    {
        // Каспер у пульта за кадром. Номер Читырки в ответ на его голос,
        // взгляд друга, затем общий план с открытым микрофоном.
        const bool Van=C.Keys==Job::Broken;
        if (C.Time<8.) return {Rear,"Каспер","За вами х 713! В 00:12 он был у киоска!"};
        if (C.Time<12.) return Voice(Hero::Utyug,Van ?
            "Царёв, не лезь в кабину! Тормозов нет!" :
            "«Брат меня продал»?! Я Грому сейчас…");
        if (C.Time<16.) return {Establish,"Каспер",Van ?
            "Стой, Царёв! Я подложил упоры. Всё." :
            "Убрал Грома из эфира. Царёв, допой!"};
        return Voice(Hero::Tsarev,Van ?
            "Чуть не сел за руль. Спасибо, Каспер." :
            "«…за два билета в первый ряд». Помнишь?");
    }
    if (C.Final==Ending::TsarevAlone)
    {
        if (C.Time<8.) return {Rear,"Из чата",C.Keys==Job::Broken ?
            "Гром свёл «брат меня продал» с видео ДК." :
            "«Брат меня продал». Дальше запись обрезана."};
        if (C.Time<12.) return Voice(Hero::Utyug,"Гром! Ты выставил меня крысой на весь город!");
        if (C.Time<16.) return {Establish,"Каспер","Утюг отнял у Грома пистолет! Сзади люди!"};
        return {Wheel,"Царёв","Брат, брось его! У меня нет другого выхода."};
    }
    if (C.Final==Ending::UtyugAlone)
    {
        if (C.Time<8.) return {Rear,"Гром",C.Mix==Job::Broken ?
            "Заказ на Царёва. А вот и его признание." :
            "Утюг отдал мне ключи. Слушайте признание."};
        if (C.Time<12.) return Voice(Hero::Tsarev,"Подделка! Я отгоню фургон от сцены.");
        if (C.Time<16.) return {Rear,"Каспер","У фургона нет тормозов! Царёв внутри!"};
        return {Wheel,"Утюг","Люди у сцены. Прости, брат. Бью в кабину."};
    }
    if (C.Final==Ending::SecondTake)
    {
        if (C.Time<8.) return Voice(Hero::Utyug,"На мастере я тебе стучу по крыше. Раз…");
        if (C.Time<12.) return {Wheel,"Царёв","Два. Вагон 5872. Отмотай до первого удара."};
        if (C.Time<16.) return {Rear,"Сменщик","Фургон у меня. Вывожу оригинал на стену."};
        return {Establish,"Каспер","Восемь секунд. Вон под бампером, в луже."};
    }
    if (C.Time<8.)
    {
        if (C.Mix==Job::Kept) return Voice(Hero::Tsarev,"«Брат меня продал…» Утюг, вторая твоя.");
        if (C.Keys==Job::Kept) return {Rear,"Сменщик","После пьянки забрал ключи. Гром не войдёт."};
        if (C.Mix==Job::Broken) return Voice(Hero::Tsarev,"В чат я кинул полстроки. Про тебя, брат.");
        if (C.Keys==Job::Broken) return Voice(Hero::Utyug,"Я сам дал Грому ключи. Он обещал всё снять.");
        return Voice(Hero::Utyug,"Я с тобой с первой сходки. Ставь как есть.");
    }
    if (C.Time<12.) return Voice(Hero::Utyug,C.Mix==Job::Kept ?
        "«…за два билета в первый ряд». Сам писал." :
        "Эту строчку мы писали вдвоём. Дай вторую.");
    if (C.Time<16.) return {Rear,C.Together ? "Каспер":"Царёв",C.Caught ?
        "Такси Грома с нашим номером. Вот снимок." :
        "А вот фото из малярки. Номер на такси."};
    return {Establish,"Ведущий","Гром порвал расписку. Гараж остаётся БПАН."};
}

// Стык по колесу. Скрежет и сам удар оставлены за кадром.
// Сначала короткий провал в темноту, затем уже неподвижная машина.
inline float Blackout(const Campaign& C)
{
    if (!Finale(C) || !C.Tragedy()) return 0.f;
    return float(std::clamp(std::min((C.Time-19.)/.22,(21.25-C.Time)/.9),0.,1.));
}

inline View FinalCamera(const Campaign& C,Shot Plan)
{
    const double T=std::clamp(C.Time/4.-std::floor(C.Time/4.),0.,1.);
    auto V=Frame(Plan,T);
    if (Finale(C) && C.Final==Ending::Premiere && C.WitnessStopsLive())
    {
        // Номер уходит из общего в деталь. После реакции Утюга
        // отъезжаем от машины, освобождая место для голоса со сцены.
        if (C.Time>=4. && C.Time<8. && Plan==Shot::Rear)
            V.Fov-=5.*T*T*(3.-2.*T);
        if (C.Time>=12. && C.Time<16. && Plan==Shot::Establish)
            V=Frame(Plan,1.-T);
        if (C.Time>=ScrapeCut && C.Time<24. && (Plan==Shot::Driver || Plan==Shot::Witness))
            V=Frame(Plan,(C.Time-ScrapeCut)/(24.-ScrapeCut));
    }
    if (C.Tragedy() && C.Time>=16.)
    {
        // Короткий наезд на колесо перед затемнением и статичная деталь после.
        if (C.Time<20.)
        {
            const double S=std::min(1.,T*1.25);
            V.Fov-=13.*S*S;
        }
        else
        {
            V=Frame(Plan,.75);
            V.Fov=Plan==Shot::Wheel ? 28.:31.;
        }
    }
    return V;
}
}
