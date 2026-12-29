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
    case Stop::Shop: return C.Film ? "Узнать время съёмки у Каспера у «Кубены»" : "Показать Касперу накладную у «Кубены»";
    case Stop::Station: return "Привокзальная площадь   ·   Подъедь на 6–30 км/ч";
    case Stop::Paint: return "Кадр смазан   ·   Проверь след в малярке";
    case Stop::Square: return C.Negative ? "Площадь   ·   Оригинал у нас" :
        C.Caught ? "Кадр есть   ·   Встреть покупателя на площади" : "Площадь   ·   Привези образец покупателю";
    case Stop::Garage: return "Гараж   ·   Вторая кассета";
    case Stop::End: return "Два ключа   ·   Повторить эпилог";
    }
    return "";
}

inline const char* Option(Stop At,int Index)
{
    if (At==Stop::Start) return Index==1 ? "Царёв достанет запись ДК" : "Утюг проверит заказ на краску";
    if (At==Stop::Shop) return Index==1 ? "Остаться и выслушать Каспера" : "Забрать копию чека без имени";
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
    const char* CameraOp=Name(Campaign::Other(C.StationDriver));
    switch (C.Place)
    {
    case Stop::Start:
        return {{{Rear,Mate,"Ключ у тебя? Второй у меня. А Читырка где?"},
                 {Driver,Me,"Подо мной. Ты чего? Завтра же продаём."},
                 {Establish,Mate,"Гром прислал видео. Наша Читырка сносит киоск."}}};
    case Stop::Projector:
        return {{{Establish,"Царёв","На плёнке из ДК за киоском дважды идёт один поезд."},
                 {Wheel,"Утюг","А звук колёс один раз. Кто-то склеил два дубля."},
                 {Driver,"Царёв","Каспер там был. Узнаем, во сколько ушёл поезд."}}};
    case Stop::Parts:
        return {{{Wheel,"Утюг","Краску на нашу машину брали вчера. Два литра."},
                 {Rear,"Царёв","А я полгода не красил её. Чья подпись?"},
                 {Driver,"Утюг","Печать Грома. Доставка к киоску. Спросим Каспера."}}};
    case Stop::Shop:
        return {{{Establish,"Каспер","Снова за шаурмой. Пятый раз за ночь. Вот чеки."},
                 {Driver,Me,C.Lead==Hero::Tsarev ? "Выключил запись. Что ты видел, пока ждал?" : "Знакомо. Хочешь, побуду с тобой?"},
                 {Rear,"Каспер","Смотрите на чек. В 00:35 две Читырки ушли к вокзалу."}}};
    case Stop::Paint:
        return {{{Wheel,Name(C.StationDriver),"Не успели. На снимке одна полоса."},
                 {Rear,CameraOp,"А под синей краской в малярке — жёлтая. Такси."},
                 {Driver,"Утюг","Это списанная машина Грома. Номер на ней наш."}}};
    case Stop::Garage:
        return {{{Rear,"Каспер","На фото ваш бокс. Я сам туда плёнку с ДК отвозил."},
                 {Wheel,"Утюг","В старой фаре? Нашёл. Ты зачем её прятал?"},
                 {Driver,"Царёв","До хлопушки киоск уже разбит. Каспер спас оригинал."}}};
    case Stop::Square:
        return {{{Establish,C.Caught ? CameraOp : "Утюг",C.Caught ?
                    "В одном кадре обе машины. На второй — шашки такси." : "Вот образец с такси и наш номер. Двойник."},
                 {Rear,"Гром","Отдай мне бокс в счёт ущерба. И плёнку забудем."},
                 {Driver,Me,C.Negative ? "Теперь досмотрим то, что ты вырезал." :
                    C.Together ? "Каспер, выпьем по чаю. Чек останется между нами." : "Имени на чеке нет. И не будет."}}};
    case Stop::End:
        switch (C.Final)
        {
        case Ending::Premiere:
            return {{{Establish,"Площадь",C.Film ? "На стене ДК один поезд проходит дважды." : "Заказ с печатью Грома занял всю стену."},
                     {Rear,Mate,"Гром уехал. А народ с других гаражей всё несёт расписки."},
                     {Driver,Me,"Машину оставим. Завтра поедем по этим адресам."}}};
        case Ending::Evidence:
            return {{{Wheel,"Под опись","Оба ключа запечатали в один пакет."},
                     {Driver,Me,"Пока идёт экспертиза, до гаража пешком."},
                     {Establish,"Каспер",C.Together ? "Пойдём вместе? Сегодня мимо киоска не хочу." : "Спасибо, что убрали имя. Завтра сам дам показания."}}};
        case Ending::Sale:
            return {{{Rear,"Объявление снято","Утром покупатель забрал оба ключа."},
                     {Establish,"Каспер","Мы открылись. Держу смену. Можно просто чаю?"},
                     {Driver,Me,"Утром продали машину. К вечеру у нас снова есть где собраться."}}};
        case Ending::SecondTake:
            return {{{Rear,"За хлопушкой","На исходнике киоск сносит эвакуатор самого Грома."},
                     {Driver,"Каспер","Я думал, придётся оправдываться за каждый чек."},
                     {Establish,Mate,"Слышишь? Поезд. Два ключа на столе. В этот раз ведёшь ты."}}};
        default: break;
        }
        break;
    default: break;
    }
    return {};
}

inline int Cut(double Seconds) { return Seconds<4. ? 0 : Seconds<8. ? 1 : 2; }
}
