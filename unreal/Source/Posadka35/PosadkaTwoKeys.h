// «Два ключа». План длится четыре секунды. Финальный монтаж в PosadkaFinale.h.
// Слова напарника передаются по связи. Дубли выбираются в PosadkaKeysLines.h.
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
    case Stop::Start: return "Царёв   ·   Первый трек для БПАН";
    case Stop::Projector: return "Царёв   ·   Взять запись у киномеханика в ДК";
    case Stop::Parts: return "Утюг   ·   Сверить заказ в автозапчастях";
    case Stop::Shop:
        if (C.Receipt && !C.Film) return "«Кубена»   ·   Спроси Каспера про х 713";
        return C.Film ? "«Кубена»   ·   Сверь время с чеком Каспера" : "«Кубена»   ·   Покажи Касперу заказ";
    case Stop::Station:
        if (C.SecondPass) return C.Lead==Hero::Tsarev ? "Повтор   ·   Утюг снимает   ·   С места или на ходу" :
            "Повтор   ·   Царёв снимает   ·   С места или на ходу";
        return C.Lead==Hero::Tsarev ? "Вокзал   ·   Утюг снимает   ·   E для засады" :
            "Вокзал   ·   Царёв снимает   ·   E для засады";
    case Stop::Paint: return "Без снимка   ·   Спроси у маляра про такси";
    case Stop::Square: return C.Negative ? "Площадь   ·   Оригинал у нас" :
        C.Caught ? "Площадь   ·   Покажи Грому снимок" : "Площадь   ·   Привези фото из малярки";
    case Stop::Garage: return "Гараж   ·   Вторая кассета";
    case Stop::End: return C.Tragedy() ? "До сходки   ·   Повторить развязку" : "Два ключа   ·   Повторить эпилог";
    }
    return "";
}

inline const char* BeforeBroadcast(const Campaign& C)
{
    // В момент выбора Live ещё не установлен. Предупреждаем о риске,
    // сохраняя решение за Царёвым и не выдавая развязку.
    auto Broadcast=C;
    Broadcast.Live=true;
    if (Broadcast.WitnessStopsLive())
        return C.Keys==Job::Broken ? "Каспер узнал х 713. У фургона нет тормозов."
                                   : "Каспер узнал х 713. Из фургона слышен обрывок.";
    if (C.Mix==Job::Broken && C.Keys==Job::Broken)
        return C.Film ? "Гром взял из чата панч Царёва. Микрофон открыт."
                      : "Гром забрал накладную. Эфир может идти.";
    if (C.Mix==Job::Broken) return "Утюг услышит в чате только обвинение.";
    if (C.Keys==Job::Broken) return "Гром завёл фургон. Тормоза ещё в ремонте.";
    if (C.Negative) return "Проверьте, что слышно до гудка.";
    if (C.Mix==Job::Kept) return "У Царёва есть обе дорожки. Голоса можно сверить.";
    if (C.Keys==Job::Kept) return "Трезвый сменщик отвечает за звук.";
    return "Звук со сходки ещё никто не проверял.";
}

inline const char* Option(Stop At,int Index)
{
    if (At==Stop::Start) return Index==1 ? "Забрать исходник моего клипа в ДК" : "Попросить Утюга проверить заказ";
    if (At==Stop::Shop) return Index==1 ? "Остаться. Вспомнить лужу у ЗАГСа" : "Забрать копию чека без имени";
    return Index==1 ? "Дать Утюгу послушать запись до эфира" : "Сразу пустить запись на сходке БПАН";
}

struct Line
{
    Shot Camera;
    const char* Speaker;
    const char* Words;
};
using Scene=std::array<Line,3>;

inline Scene Dialogue(const Campaign& C,bool Solved=false,bool Copied=false)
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
        // Ведущий рассказчик не зависит от того, кто взял ключи.
        return {{{Tsarev ? Driver:Rear,"Царёв","Мой первый трек. У микрофона лучший друг."},
                 {Tsarev ? Rear:Driver,"Утюг","В конце клипа твоя Читырка сносит киоск!"},
                 {Establish,"Царёв","Оба ключа у нас. А Гром уже требует бокс."}}};
    case Stop::Projector:
        if (Solved)
            return {{{Establish,"Утюг","Я совместил. Смотри, опять вагон 5872."},
                     {Wheel,"Царёв","Дважды. А гудок за всё время один."},
                     {Driver,Me,"Каспер ждал заказ у путей. Сверим время."}}};
        return {{{Establish,"Царёв","На копии из ДК один вагон проходит дважды."},
                 {Wheel,"Утюг","Та же вмятина у двери. А гудок один."},
                 {Driver,Me,"Каспер ждал заказ у путей. Сверим время."}}};
    case Stop::Parts:
        // Даже при пропуске после Tab водитель уже мог смениться.
        // До вокзала второго героя в кресле нет, он говорит по связи.
        if (Copied && !C.Film)
            return {{{Wheel,"Утюг","«Царёв». Ты со мной был. Мы припев писали."},
                     {Tsarev ? Driver:Rear,"Царёв","Узнаю росчерк Грома. Он ручкой лист продавил."},
                     {Tsarev ? Rear:Driver,"Утюг","Киоск. В 00:12 там был фургон х 713."}}};
        return {{{Wheel,"Утюг","Наш цвет. Два литра. Заказ на твоё имя."},
                 {Tsarev ? Driver:Rear,"Царёв","Я тут год не был. Кто забирал краску?"},
                 {Tsarev ? Rear:Driver,"Утюг","Подпись Грома. Доставили к киоску."}}};
    case Stop::Shop:
        if (C.Receipt && !C.Film)
            return {{{Establish,"Каспер","Опять тянет за шаурмой. Я даже чеки прятал."},
                     {Driver,Me,Tsarev ? "Я рядом. В 00:12 у киоска стоял х 713?"
                                       : "Посидим? Ты видел х 713 у киоска в 00:12?"},
                     {Rear,"Каспер","Да. В 00:35 у вокзала такси с вашим номером."}}};
        return {{{Establish,"Каспер","Опять тянет за шаурмой. Я даже чеки прятал."},
                 {Driver,Me,C.Film ?
                    (Tsarev ? "Я рядом. Во сколько поезд прошёл?" : "Посидим? Ты гудок слышал, пока ждал?") :
                    (Tsarev ? "Садись к нам. Видел, кто забрал краску?" : "Я с тобой. Помнишь машину с краской?")},
                 {Rear,"Каспер",C.Film ? "В 00:35. К вокзалу шло такси с вашим номером."
                                         : "Такси с вашим номером. В 00:35 к вокзалу."}}};
    case Stop::Paint:
        // После передачи ключа оператор сам признаёт промах. В ответ
        // Утюг показывает, где искать доказательство, без упрёка другу.
        if (C.StationDriver==Hero::Utyug && Tsarev)
            return {{{Witness,"Утюг","И что покажем на сходке?"},
                     {Driver,"Царёв","Это фиаско, братан. Слово против слова."},
                     {Establish,"Утюг","Глянь. Маляр снял такси. Номер наш."}}};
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
                 {Tsarev ? Driver:Witness,"Царёв",C.Negative ?
                    "Каспер, у нас начало. Утюг, послушаешь?" :
                    C.Together ? "Каспер сам решит. За мой трек отвечаю я."
                               : "Имя я закрыл. А Утюгу должен дать послушать."}}};
    case Stop::End:
        switch (C.Final)
        {
        case Ending::Premiere:
            if (!C.Legacy && C.WitnessStopsLive())
                return {{{Wheel,"Утюг","Слышишь? БПАН порогами в такт скребёт."},
                         {Rear,"Каспер","Гром порвал расписку. Бокс ваш, парни!"},
                         {Tsarev ? Driver:Witness,"Царёв","Каспер, в первом ряду теперь три стула."}}};
            if (!C.Legacy)
                return {{{Wheel,"Утюг","Днище скребёт. Сколько там до асфальта?"},
                         {Rear,"Каспер",C.Together ? "Дай микрофон. Я расскажу, зачем там был."
                                                    : "Я здесь, в толпе. Спасибо, что без имени."},
                         {Driver,Me,Tsarev ? "На два пальца. Подожди, я запишу скрежет."
                                            : "Ты этот звук опять на бас положишь?"}}};
            return {{{Establish,"Площадь",C.Film ? "На стене ДК снова тот же мятый вагон."
                                                  : "Подпись Грома во всю стену ДК."},
                     {Rear,"Каспер",C.Together ? "Дай микрофон. Я сам скажу, зачем там был."
                                                : "Спасибо, что без имени. Я здесь, в толпе."},
                     {Driver,Me,Tsarev ? "Соседи несут расписки. Читырку оставим."
                                        : "Уже три таких расписки. Снимай объявление."}}};
        case Ending::TsarevAlone:
            if (!C.Legacy)
                return {{{Rear,"Царёв","Я сбил его. Я убил Утюга, чтоб он не стрелял."},
                         {Wheel,"Каспер","Нашёл вторую дорожку. Слышишь его смех?"},
                         {Rear,"Царёв","Я оставил ему такт. Теперь там тишина."}}};
            return {{{Wheel,Mate,Tsarev ? "Читырку на экспертизу. Оба ключа под опись."
                                   : "Машина у эксперта. Забрал и второй ключ."},
                     {Driver,Me,Tsarev ? "До дома пешком. Каспер, какой дорогой?"
                                        : "Каспер, проводишь? Пешком я тут плутаю."},
                     {Establish,"Каспер",C.Together ? "Через парк. Мимо киоска мне пока трудно."
                                                     : "Спасибо за копию. Завтра сам дам показания."}}};
        case Ending::UtyugAlone:
            if (!C.Legacy)
                return {{{Wheel,"Утюг","Я пошёл на таран. Я убил Царёва."},
                         {Rear,"Каспер","На сцене все целы. Вот его ключ."},
                         {Wheel,"Утюг","Десять лет он был у меня. Запасной."}}};
            return {{{Rear,Mate,Tsarev ? "Без Читырки месяц. Гляди, киоск открыли!"
                                  : "Месяц как продали. Сегодня киоск открыли."},
                     {Establish,"Каспер",C.Together ? "Когда тянет за шаурмой, можно я вам позвоню?"
                                                    : "Зашёл сказать спасибо. Чай сегодня за мной."},
                     {Driver,Me,C.Together ? (Tsarev ? "Хоть ночью. Телефон теперь не выключаю."
                                                     : "Звони. Я с тобой хоть полгорода обойду.")
                                           : (Tsarev ? "Нам как обычно. Два чая, один без сахара."
                                                     : "Договорились. Ставь ещё две кружки.")}}};
        case Ending::SecondTake:
            if (!C.Legacy)
                return {{{Rear,"До гудка","Киоск зацепил трос эвакуатора Грома."},
                         {Driver,Me,Tsarev ? "Слышишь? Он нам сам дал отсчёт для трека."
                                            : "Это Гром считал нам до четырёх. Пиши."},
                         {Establish,"Каспер","Спасибо, что остались. Я сегодня со сцены."}}};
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
