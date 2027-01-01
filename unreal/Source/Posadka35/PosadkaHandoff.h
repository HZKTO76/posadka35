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
        if (C.Mix==Job::Kept)
            return Tsarev ? Exchange{"А смех в конце оставил?", "Лучший друг впервые читает рэп!"}
                          : Exchange{"Я оставлю твой смех на треке.", "Сотри хотя бы как я икнул."};
        if (C.Mix==Job::Broken)
            return Tsarev ? Exchange{"Где вторая строчка, брат?", "В чате просили только панч."}
                          : Exchange{"Скинул в чат кусок мешапа.", "Там же я тебя будто предал!"};
        if (C.Film)
            return Tsarev ? Exchange{"Может, это второй состав?", "С той же вмятиной до заклёпки?"}
                          : Exchange{"Гудок-то на записи один.", "А во сколько он был на самом деле?"};
        return Tsarev ? Exchange{"Ты им паспорт оставлял?", "Копию. Когда бокс оформляли."}
                      : Exchange{"Зачем им два литра нашей краски?", "Чтоб хватило на обе двери."};
    case Stop::Station:
        if (C.SecondPass)
            return Tsarev ? Exchange{"Я уже навёл. Держи до моего сигнала.", "Ладно. В этот раз без рывка."}
                          : Exchange{"Знаешь, что в тот раз было резким?", "Мой затылок. Снимай вперёд."};
        if (C.Mix==Job::Missed && C.Keys!=Job::Missed && Tsarev)
            return C.Keys==Job::Kept ? Exchange{"Сменщик нашёл сторону Б.", "В боксе? Успеем до такси."}
                                     : Exchange{"Гром прислал твой панч без меня.", "Заедем за мастером. Решать мне."};
        if (C.Keys==Job::Broken)
            return Tsarev ? Exchange{"Гром взял ключи. Долг закроет.", "Там мой голос. Ты соображаешь?"}
                          : Exchange{"Ты отдал Грому весь звук?", "Он обещал отстать от нас."};
        if (C.Keys==Job::Kept)
            return Tsarev ? Exchange{"Звукач опять с бутылкой.", "Я его довезу. Ключи у сменщика?"}
                          : Exchange{"Фургон у кого?", "У сменщика. Звукача отвезём."};
        if (C.Together)
            return Tsarev ? Exchange{"Каспер просил позвонить вечером.", "Давай к нему. Возьмём шахматы."}
                          : Exchange{"У него по вечерам труднее всего.", "Заедем. Пусть сам выберет, куда."};
        return Tsarev ? Exchange{"На чеке ещё номер телефона.", "Закрой и его. Мы обещали."}
                      : Exchange{"Он не хочет, чтоб его узнали.", "Покажу только время. Держи чек."};
    case Stop::Paint:
        return C.StationDriver==C.Lead ?
            Exchange{"К маляру или ещё круг?", "Сперва к маляру. Вдвоём снимем лучше."} :
            Exchange{"Покажешь, как навести на номер?", "Встанешь у фонаря. Поймаю резкость."};
    case Stop::Square:
        if (C.Negative)
            return Tsarev ? Exchange{"Точно покажем с самого начала?", "Сначала сами досмотрим."}
                          : Exchange{"Эти восемь секунд кто-то вырезал.", "Оригинал никому не отдавай."};
        if (C.Caught)
            return C.StationDriver==C.Lead ?
                Exchange{"Посмотри. Видишь шашку над номером?", "Сохрани оригинал. Я сделаю копию."} :
                Exchange{"Как ты сквозь стекло так снял?", "Ты вовремя встал."};
        return Tsarev ? Exchange{"Маляр не хочет в это лезть.", "Хватит снимка. Не будем давить."}
                      : Exchange{"Фото одно. Если Гром заберёт?", "Копию я уже отправил тебе."};
    default: return {};
    }
}

// Водитель слышит реакцию напарника сразу после попытки. Порядок
// говорящих тот же, что при передаче ключа. Управление остаётся у игрока.
inline Exchange AfterShot(const Campaign& C,bool Second,bool Braked,bool Early)
{
    const bool Tsarev=C.Lead==Hero::Tsarev;
    if (C.Caught)
    {
        if (C.Clue())
            return Tsarev ? Exchange{"Каспер пишет. «Плёнка в вашем боксе».", "Он всё-таки решился. Заедем?"}
                          : Exchange{"Каспер прислал фото бокса. Что за свёрток?", "Заедем? Я там за фарой ключ прятал."};
        if (Second)
            return Tsarev ? Exchange{"Есть. Хватило секунды, как на пробе.", "А руки-то трясутся. Сохрани снимок."}
                          : Exchange{"Снял! Наш номер под чужой шашкой.", "Теперь на площадь. Веди меня."};
        return C.Together ? Exchange{"Успел. Каспер, можно твой чек показать?", "Сперва сам снимок. Пусть он решит."}
                          : Exchange{"Номер наш. А чек прикладывать?", "Закрой имя. Мы ему обещали."};
    }
    if (C.LostSight)
        return Tsarev ? Exchange{"Номера нет. У маляра есть журнал?", "Он снимает все машины на приёмке."}
                      : Exchange{"Не видно. Кто такси перекрашивал?", "Помнишь синюю дверь? Туда."};
    if (Braked)
        return Tsarev ? Exchange{"Рамку поймал, дальше нас протащило.", "Поздно встал. На рамке адрес малярки?"}
                      : Exchange{"Мы ещё катились. Вижу только вывеску.", "Вот эту синюю? Знаю, где красят."};
    if (Early) return Tsarev ? Exchange{"Я ещё наводился, а ты уже встал.", "Прости. В малярке попробуем вместе."}
                             : Exchange{"Я крикнул «жди», ты дал по тормозам.", "Виноват. Глянь, чей штамп на рамке?"};
    if (Second) return {"Опять не вышло. За ним ещё круг?", "Заедем к маляру. Решим на месте."};
    return Tsarev ? Exchange{"Смазал. На рамке телефон малярки.", "Заедем. Попросим их снимок."}
                  : Exchange{"Не поймал. Читается только «Малярка».", "Поехали туда. Они фоткают перед работой."};
}

class HandoffTalk
{
    Exchange Lines;
    double Seconds=0.;
    Stop Place=Stop::Start;
    Hero Listener=Hero::Tsarev;
    bool Original=false;
    Job HeardMix=Job::Missed,HeardKeys=Job::Missed;
    bool Played=false,FromAttempt=false;
    bool Shooting=false,Retry=false,Braked=false,Early=false,Print=false;
public:
    void Tick(const Campaign& C,double Dt,bool Allowed,bool Passed)
    {
        const bool Reply=Allowed && Shooting && C.Mode==Phase::Travel &&
            (C.Place==Stop::Paint || (C.Place==Stop::Square && C.Caught));
        Shooting=Allowed && C.Mode==Phase::Brake;
        if (Shooting)
        {
            Retry=C.SecondPass;
            Braked=C.Brake.Progress()==1.;
            Early=C.Brake.Early();
        }
        // Поручение не меняет точку маршрута. На выходе из воспоминания
        // игрок может передать ключ сразу, без промежуточного тика пути.
        if (HeardMix!=C.Mix || HeardKeys!=C.Keys)
        {
            HeardMix=C.Mix;
            HeardKeys=C.Keys;
            Played=false;
            Lines={};
        }
        if (Reply && !Passed)
        {
            Place=C.Place;
            Listener=C.Lead;
            Original=C.Negative;
            Played=false;
            FromAttempt=true;
            Print=C.Caught;
            Lines=AfterShot(C,Retry,Braked,Early);
            Seconds=0.;
            return;
        }
        const bool Same=Place==C.Place && Original==C.Negative;
        if (!Same) Played=false;
        if (!Allowed || C.Mode!=Phase::Travel || !Same || C.Lead!=Listener) Lines={};
        if (Allowed && Passed && !Played)
        {
            Place=C.Place;
            Listener=C.Lead;
            Original=C.Negative;
            FromAttempt=false;
            Print=false;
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
    float LineTime() const { return float(Seconds<3.5-1.e-6 ? Seconds:Seconds-3.5); }
    const char* Words() const {return Seconds<3.5-1.e-6 ? Lines.First : Lines.Answer;}
    bool AfterAttempt() const {return FromAttempt && Words();}
    bool ShowPhoto() const {return Print && Words();}
    Hero Speaker() const {return Seconds<3.5-1.e-6 ? Campaign::Other(Listener) : Listener;}
    void StopTalking() { Lines={}; Shooting=false; }
};
}
