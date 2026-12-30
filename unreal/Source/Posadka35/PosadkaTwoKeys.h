// «Два ключа». Три четырёхсекундных плана на эпизод.
// Слова напарника передаются по связи. Голосовые записи не используются.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
inline const char* Name(Hero H) { return H==Hero::Tsarev ? "Царёв" : "Утюг"; }
inline const char* PointId(Stop At)
{
    switch (At)
    {
    case Stop::Projector: return "дк";
    case Stop::Parts: return "запчасти";
    case Stop::Shop: return "продукты";
    case Stop::Station: return "привокзал";
    case Stop::Paint: return "малярка";
    case Stop::Square: return "площадь";
    case Stop::Garage: return "гараж";
    default: return "";
    }
}

inline const char* Task(const Campaign& C)
{
    switch (C.Place)
    {
    case Stop::Start: return "Два ключа   ·   Остановись и ответь на звонок";
    case Stop::Projector: return "Царёв   ·   Взять запись у киномеханика в ДК";
    case Stop::Parts: return "Утюг   ·   Сверить заказ в автозапчастях";
    case Stop::Shop: return C.Film ? "«Кубена»   ·   Сверь время с чеком Каспера" : "«Кубена»   ·   Покажи Касперу заказ";
    case Stop::Station:
        if (C.SecondPass) return C.Lead==Hero::Tsarev ? "Вокзал   ·   6–30 км/ч   ·   Утюг готов" :
            "Вокзал   ·   6–30 км/ч   ·   Царёв готов";
        return C.Lead==Hero::Tsarev ? "К вокзалу на 6–30 км/ч   ·   Утюг снимает" :
        "К вокзалу на 6–30 км/ч   ·   Царёв снимает";
    case Stop::Paint: return "Без снимка   ·   Спроси у маляра про такси";
    case Stop::Square: return C.Negative ? "Площадь   ·   Оригинал у нас" :
        C.Caught ? "Площадь   ·   Покажи Грому снимок" : "Площадь   ·   Привези фото из малярки";
    case Stop::Garage: return "Гараж   ·   Вторая кассета";
    case Stop::End: return "Два ключа   ·   Повторить эпилог";
    }
    return "";
}

inline const char* Option(Stop At,int Index)
{
    if (At==Stop::Start) return Index==1 ? "Царёв достанет запись ДК" : "Утюг проверит заказ на краску";
    if (At==Stop::Shop) return Index==1 ? "Остаться. Вспомнить лужу у ЗАГСа" : "Забрать копию чека без имени";
    if (Index==1) return "Показать улики на площади";
    if (Index==2) return "Отдать машину на экспертизу";
    if (Index==3) return "Продать Читырку и восстановить киоск";
    return "Прокрутить вторую кассету до конца";
}

struct Line
{
    Shot Camera;
    const char* Speaker;
    const char* Words;
};
using Scene=std::array<Line,3>;

inline Scene Dialogue(const Campaign& C)
{
    using enum Shot;
    const char* Me=Name(C.Lead);
    const char* Mate=Name(C.Partner());
    // После остановки у вокзала игрок мог отдать ключ напарнику.
    // Снимок по-прежнему комментирует тот, кто держал камеру.
    const auto Photographer=Campaign::Other(C.StationDriver);
    const bool Tsarev=C.Lead==Hero::Tsarev;
    switch (C.Place)
    {
    case Stop::Start:
        return {{{Rear,Mate,Tsarev ? "Царёв, у Грома видео. Читырка снесла киоск."
                                    : "Утюг, глянь, кто снёс киоск. Номер наш."},
                 {Driver,Me,Tsarev ? "Я в ней. Ключ в замке. Второй у покупателя?"
                                    : "Мой ключ в замке. Ты свой отдал покупателю?"},
                 {Establish,Mate,Tsarev ? "У меня. Гром за киоск требует наш гараж."
                                         : "Да вот же он. Гром требует гараж за ущерб."}}};
    case Stop::Projector:
        return {{{Establish,"Царёв","На копии из ДК один вагон проходит дважды."},
                 {Wheel,"Утюг","Та же вмятина у двери. А гудок один."},
                 {Driver,"Царёв","Каспер ждал заказ у путей. Сверим время."}}};
    case Stop::Parts:
        return {{{Wheel,"Утюг","Наш цвет. Два литра. Заказ на твоё имя."},
                 {Rear,"Царёв","Я тут год не был. Кто забирал краску?"},
                 {Driver,"Утюг","Подпись Грома. Доставили к киоску."}}};
    case Stop::Shop:
        return {{{Establish,"Каспер","Опять тянет за шаурмой. Я даже чеки прятал."},
                 {Driver,Me,C.Film ?
                    (Tsarev ? "Я рядом. Во сколько поезд прошёл?" : "Посидим? Ты гудок слышал, пока ждал?") :
                    (Tsarev ? "Садись к нам. Видел, кто забрал краску?" : "Я с тобой. Помнишь машину с краской?")},
                 {Rear,"Каспер",C.Film ? "В 00:35. К вокзалу шло такси с вашим номером."
                                         : "Такси с вашим номером. В 00:35 к вокзалу."}}};
    case Stop::Paint:
        return {{{Wheel,Name(C.StationDriver),C.StationDriver==Hero::Tsarev ?
                    "Вы каждую машину снимаете до покраски?" : "А при приёмке вы машины снимаете?"},
                 {Rear,Name(Photographer),Photographer==Hero::Tsarev ?
                    "Подожди. Вон папка за четверг." : "Видишь? Он сортирует по дням. Четверг."},
                 {Driver,Me,Tsarev ? "Маляр сохранил фото. На такси наш номер."
                                    : "Гляди, маляр снял такси уже с нашим номером."}}};
    case Stop::Garage:
        return {{{Rear,"Каспер","Я спрятал плёнку из ДК у вас за фарой."},
                 {Wheel,Mate,Tsarev ? "Тут ещё конверт. Почерк киномеханика."
                                     : "Вот она. А на конверте время гудка."},
                 {Driver,Me,Tsarev ? "Тут ещё восемь секунд до гудка."
                                    : "До гудка восемь секунд. В копии их нет."}}};
    case Stop::Square:
        return {{{C.Caught && Photographer==C.Lead ? Driver:Witness,C.Caught ? Name(Photographer) : Mate,C.Caught ?
                    (Photographer==Hero::Tsarev ? "Гром, это твоё такси. Откуда наш номер?"
                                                : "Гром, увеличь. Номер наш. А шашка чья?") :
                    (Tsarev ? "Гром, твой заказ у маляра. А номер наш."
                            : "На фото из малярки такси Грома. Номер наш.")},
                 {Rear,"Гром","До утра жду подпись. Гараж в счёт киоска."},
                 {Driver,Me,C.Negative ?
                    (Tsarev ? "Каспер, решим вместе, что делать с плёнкой." : "Гром, а мы с Каспером нашли начало плёнки.") :
                    C.Together ? (Tsarev ? "Каспер, тебе решать, выходить ли к людям."
                                         : "Каспер, я рядом. Вместе пойдём, если что.")
                               : (Tsarev ? "Кто дал чек, останется между нами."
                                         : "Имя на чеке я закрыл. Тебе хватит даты.")}}};
    case Stop::End:
        switch (C.Final)
        {
        case Ending::Premiere:
            return {{{Establish,"Площадь",C.Film ? "На стене ДК снова тот же мятый вагон."
                                                  : "Подпись Грома во всю стену ДК."},
                     {Rear,"Каспер",C.Together ? "Дай микрофон. Я сам скажу, зачем там был."
                                                : "Спасибо, что без имени. Я здесь, в толпе."},
                     {Driver,Me,Tsarev ? "Соседи несут расписки. Читырку оставим."
                                        : "Уже три таких расписки. Снимай объявление."}}};
        case Ending::Evidence:
            return {{{Wheel,Mate,Tsarev ? "Читырку на экспертизу. Оба ключа под опись."
                                   : "Машина у эксперта. Забрал и второй ключ."},
                     {Driver,Me,Tsarev ? "До дома пешком. Каспер, какой дорогой?"
                                        : "Каспер, проводишь? Пешком я тут плутаю."},
                     {Establish,"Каспер",C.Together ? "Через парк. Мимо киоска мне пока трудно."
                                                     : "Спасибо за копию. Завтра сам дам показания."}}};
        case Ending::Sale:
            return {{{Rear,Mate,Tsarev ? "Без Читырки месяц. Гляди, киоск открыли!"
                                  : "Месяц как продали. Сегодня киоск открыли."},
                     {Establish,"Каспер",C.Together ? "Когда тянет за шаурмой, можно я вам позвоню?"
                                                    : "Зашёл сказать спасибо. Чай сегодня за мной."},
                     {Driver,Me,C.Together ? (Tsarev ? "Хоть ночью. Телефон теперь не выключаю."
                                                     : "Звони. Я с тобой хоть полгорода обойду.")
                                           : (Tsarev ? "Нам как обычно. Два чая, один без сахара."
                                                     : "Договорились. Ставь ещё две кружки.")}}};
        case Ending::SecondTake:
            // Этот исход достижим только после разговора с Каспером.
            return {{{Rear,"До гудка","Киоск зацепил трос эвакуатора Грома."},
                     {Driver,Me,Tsarev ? "Мы искали вторую машину. А надо было трос."
                                        : "Восемь секунд. И гараж остаётся у нас."},
                     {Establish,"Каспер","А я боялся дать чек. Спасибо, что остались."}}};
        default: break;
        }
        break;
    default: break;
    }
    return {};
}

inline int Cut(double Seconds) { return Seconds<4. ? 0 : Seconds<8. ? 1 : 2; }
}
