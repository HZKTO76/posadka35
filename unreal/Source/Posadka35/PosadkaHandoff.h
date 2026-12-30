// «Два ключа». Реплики после смены героя без остановки игры и захвата камеры.
#pragma once
#include "PosadkaTwoKeys.h"

namespace PosadkaStory
{
struct Exchange
{
    const char* First=nullptr;
    const char* Answer=nullptr;
};

// Первым говорит тот, кто только что отдал управление.
inline Exchange Handoff(const Campaign& C)
{
    if (C.Mode!=Phase::Travel) return {};
    const bool Tsarev=C.Lead==Hero::Tsarev;
    switch (C.Place)
    {
    case Stop::Projector:
        return Tsarev ? Exchange{"Скажи ему, я верну катушку.", "Ты прошлую в бардачке посмотри."}
                      : Exchange{"У ДК мне напомни про катушку.", "Она так и катается в бардачке?"};
    case Stop::Parts:
        return Tsarev ? Exchange{"Штамп на заказе я узнаю.", "Тогда у магазина ты первый."}
                      : Exchange{"Если опять попросят расписаться…", "Дай сперва прочту, за что."};
    case Stop::Shop:
        if (C.Film)
            return Tsarev ? Exchange{"Может, это второй состав?", "С той же вмятиной до заклёпки?"}
                          : Exchange{"Гудок-то на записи один.", "А во сколько он был на самом деле?"};
        return Tsarev ? Exchange{"Ты им паспорт оставлял?", "Копию. Когда бокс оформляли."}
                      : Exchange{"Зачем им два литра нашей краски?", "Чтоб хватило на обе двери."};
    case Stop::Station:
        if (C.Together)
            return Tsarev ? Exchange{"Каспер просил позвонить вечером.", "Давай к нему. Возьмём шахматы."}
                          : Exchange{"У него по вечерам труднее всего.", "Заедем. Пусть сам выберет, куда."};
        return Tsarev ? Exchange{"На чеке ещё номер телефона.", "Закрой и его. Мы обещали."}
                      : Exchange{"Он не хочет, чтоб его узнали.", "Покажу только время. Держи чек."};
    case Stop::Paint:
        return C.StationDriver==C.Lead ?
            Exchange{"Я смазал номер. Извини.", "Я поздно встал. Дай гляну на рамку."} :
            Exchange{"Резко я тогда по тормозам?", "Зато вывеска в кадр попала."};
    case Stop::Square:
        if (C.Negative)
            return Tsarev ? Exchange{"Точно покажем с самого начала?", "Сначала сами досмотрим."}
                          : Exchange{"Эти восемь секунд кто-то вырезал.", "Оригинал никому не отдавай."};
        if (C.Caught)
            return C.StationDriver==C.Lead ?
                Exchange{"Я обе поймал. Посмотри на номера.", "Сними ещё. Чтоб видно было время."} :
                Exchange{"Как ты успел обе снять?", "Ты вовремя встал."};
        return Tsarev ? Exchange{"Маляр не хочет в это лезть.", "Хватит снимка. Не будем давить."}
                      : Exchange{"Фото одно. Если Гром заберёт?", "Копию я уже отправил тебе."};
    default: return {};
    }
}

class HandoffTalk
{
    Exchange Lines;
    double Seconds=0.;
    Stop Place=Stop::Start;
    Hero Listener=Hero::Tsarev;
    bool Original=false;
    bool Played=false;
public:
    void Tick(const Campaign& C,double Dt,bool Allowed,bool Passed)
    {
        const bool Same=Place==C.Place && Original==C.Negative;
        if (!Same) Played=false;
        if (!Allowed || C.Mode!=Phase::Travel || !Same || C.Lead!=Listener) Lines={};
        if (Allowed && Passed && !Played)
        {
            Place=C.Place;
            Listener=C.Lead;
            Original=C.Negative;
            Lines=Handoff(C);
            Played=Lines.First!=nullptr;
            Seconds=0.;
        }
        else if (Lines.First)
        {
            if (Dt>0.) Seconds+=Dt;
            if (Seconds>=7.-1.e-6) Lines={};
        }
    }
    const char* Words() const {return Seconds<3.5-1.e-6 ? Lines.First : Lines.Answer;}
    Hero Speaker() const {return Seconds<3.5-1.e-6 ? Campaign::Other(Listener) : Listener;}
    void StopTalking() { Lines={}; }
};
}
