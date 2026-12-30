// «Два ключа». Необязательный разговор на площади. Решение
// о передаче записи остаётся за героями. В сейв идут прежние восемь байт.
#pragma once
#include "PosadkaTwoKeys.h"

namespace PosadkaStory
{
struct Confrontation
{
    enum class Beat { Closed,Denial,Answer,Follow,Coda };
    Beat Now=Beat::Closed;
    int Subject=0;
    double Time=0.;
    bool Box=false;
    Stop Target(const Campaign& C) const
    {
        return Box && C.Clue() && C.Mode==Phase::Travel ? Stop::Garage:C.Place;
    }
    bool Open() const { return Now!=Beat::Closed; }
    bool Matched(const Campaign& C) const { return Subject==(C.Film ? 1:2); }
    bool ShowingReceipt(const Campaign& C) const
    {
        return C.Place==Stop::Square && C.Mode==Phase::Choice && C.Receipt && !C.Film &&
               Now==Beat::Answer && Subject==2 && Time<8.;
    }
    bool Asking() const { return Now==Beat::Denial || Now==Beat::Follow; }
    bool Answered() const { return !Asking() && Open() && Time>=8.; }
    bool Detour(const Campaign& C) const { return Answered() && (Now==Beat::Coda || Matched(C)) && C.Clue(); }

    static bool KeepPhoto(const Campaign& C)
    {
        return C.Caught && (C.Place==Stop::Square || C.Place==Stop::Garage);
    }
    // Возвращает true, если забрали ввод этого кадра, включая закрытие.
    bool Tick(Campaign& C,double Dt,bool Question,bool Back,int Pick)
    {
        if (C.Place!=Stop::Square || C.Mode!=Phase::Choice)
        {
            if (C.Place!=Stop::Square || Target(C)!=Stop::Garage || Open()) *this={};
            return false;
        }
        Box=false;
        if (Back)
        {
            *this={};
            return true;
        }
        if (!Open())
        {
            if (!Question) return false;
            Now=Beat::Denial;
            return true;
        }
        if (Asking())
        {
            if (Pick==1 || Pick==2)
            {
                Subject=Pick;
                Time=0.;
                Now=Now==Beat::Denial ? Beat::Answer:Beat::Coda;
            }
            return true;
        }
        if (!Answered())
        {
            const double End=Time<4. ? 4.:8.;
            Time=Question ? End:Time+std::clamp(Dt,0.,.1);
            if (std::abs(Time-End)<1.e-6) Time=End;
            return true;
        }
        Time=std::min(12.,Time+std::clamp(Dt,0.,.1));
        if (Question)
        {
            const bool Return=Detour(C);
            *this={};
            if (Return)
            {
                C.Interrupt(); // Только управление и метка. До бокса надо доехать.
                Box=true;
            }
        }
        else if (Now==Beat::Answer && Pick==1 && Matched(C))
        {
            Time=0.;
            Now=Beat::Follow;
        }
        else if (Now==Beat::Answer && Pick==1) *this={Beat::Denial,0,0.};
        return true;
    }

    const char* OptionText(const Campaign& C,int I) const
    {
        if (Now==Beat::Follow)
            return I==1 ? "Спросить, зачем Грому наш гараж" :
                   C.Together ? "Дать слово Касперу" : "Закрыть имя на чеке";
        if (C.Film) return I==1 ? "Прокрутить вагон с вмятиной" : "Показать время на чеке";
        return I==1 ? "Сравнить цвет обеих машин" :
               C.Receipt ? "Показать Грому оборот накладной" : "Прочитать адрес доставки";
    }

    Line Exchange(const Campaign& C) const
    {
        using enum Shot;
        const bool First=C.Lead==Hero::Tsarev;
        const auto* Me=Name(C.Lead);
        const auto* Mate=Name(C.Partner());
        if (Now==Beat::Denial)
            return {Rear,"Гром",C.Film ? "Гудок один. Плёнка целая. Смотри хоть сто раз."
                                        : "Ваши две банки до сих пор в магазине. Позвонить?"};
        if (Now==Beat::Follow)
            return {Rear,"Гром","У тебя минута. Что ещё?"};
        if (Now==Beat::Coda)
        {
            if (Subject==1)
            {
                if (Time<4.) return {Driver,Me,First ? "Слева от нас два пустых бокса. Зачем тебе наш?"
                                                    : "Гром, купи соседний. У нас даже крыша течёт."};
                if (Time<8.) return {Rear,"Гром","Мне нужен выезд на пути. А ваши ворота крайние."};
                return {Witness,Mate,"Ясно. Поэтому ты даже денег за киоск не просил."};
            }
            if (C.Together)
            {
                if (Time<4.) return {Driver,Me,First ? "Каспер, хочешь сам? Я рядом." : "Каспер, тебе трубку?"};
                if (Time<8.) return {Establish,"Каспер","Трижды ходил за шаурмой. Вот все три чека."};
                return {Rear,"Каспер","Стыдно было показать. Сейчас уже нет."};
            }
            if (Time<4.) return {Driver,Me,First ? "Я закрыл имя. Заказ номер тридцать пять." : "Вот чек. Кто купил, не скажу."};
            if (Time<8.) return {Rear,"Гром","Тогда откуда мне знать, что он настоящий?"};
            return {Witness,Mate,"Сверь со своей кассой. Дата и сумма открыты."};
        }
        if (C.Film && Matched(C))
        {
            if (Time<4.) return {Driver,Me,First ? "Как вагон прошёл дважды за один гудок?"
                                                : "Мятую дверь видишь? Стой. Вот она опять."};
            if (Time<8.) return {Rear,"Гром","Вырезал начало. Там киоска ещё не видно."};
            return {Witness,Mate,C.Negative ? "У нас есть начало. Восемь секунд до гудка."
                                   : C.Clue() ? "Каспер, ты сказал, у нас в боксе есть оригинал?"
                                              : "Значит, до гудка ты уже стоял у путей."};
        }
        if (Matched(C) && C.Receipt)
        {
            if (Time<4.) return {Driver,Me,First ? "Х 713. В 00:12 ты расписался у киоска."
                                                : "Твой росчерк, Гром. Х 713. В 00:12."};
            if (Time<8.) return {Rear,"Гром","К гудку краска на двери уже высохла."};
            return {Witness,Mate,First ? "Царёв, ты ему про дверь говорил?"
                                      : "Утюг, а ведь про дверь мы не спрашивали."};
        }
        if (Matched(C))
        {
            if (Time<4.) return {Driver,Me,First ? "Здесь адрес киоска. А внизу твоя подпись."
                                                : "Обе банки довезли до киоска. Ты сам расписался."};
            if (Time<8.) return {Rear,"Гром","Водитель просил закрасить дверь. Я и принял."};
            return {Witness,Mate,"Забавно. Про дверь мы тебя не спрашивали."};
        }
        if (Time<4.) return {Driver,Me,C.Film ? "На чеке ноль тридцать пять. Время гудка."
                                              : "Наш цвет. На обеих машинах. Случайно?"};
        if (Time<8.) return {Rear,"Гром",C.Film ? "А касса у вас теперь кино показывает?"
                                                 : "Глянь на стоянку. Ещё три таких стоят."};
        return {Witness,Mate,C.Film ? "Чек подтверждает время. Посмотри на состав."
                                      : "Нужна накладная. Кто принял банки?"};
    }
};
}
