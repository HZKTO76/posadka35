// «Два ключа». Негромкий разговор после того, как напарник действительно подошёл.
// Отдельная память от реплик при передаче руля. Запись кампании не меняется.
#pragma once
#include "PosadkaHandoff.h"
namespace PosadkaStory
{
inline Exchange OnFoot(const Campaign& C)
{
    const bool T=C.Lead==Hero::Tsarev;
    switch (C.Place)
    {
    case Stop::Shop:
        if (C.Film)
            return T ? Exchange{"А если Каспер опять скажет, что дома?", "Тогда я сяду у киоска. Подожду."}
                     : Exchange{"Только про чеки с порога не начинай.", "Я хотел узнать, как он спит."};
        return T ? Exchange{"Слушай, а краску точно к киоску везли?", "На заказе адрес. Каспер там был."}
                 : Exchange{"Зачем им красить машину у киоска?", "А если красили сам киоск?"};
    case Stop::Station:
        if (C.Together)
            return T ? Exchange{"Помнишь, как ты его через лужу нёс?", "Ага. А ботинки я дома забыл сменить."}
                     : Exchange{"Он тогда на свадьбе весь вечер молчал.", "Зато сегодня сам нас позвал."};
        return T ? Exchange{"Почему он про чек шёпотом?", "Тут у каждого за спиной полгорода."}
                 : Exchange{"На обороте его имя. Я загнул уголок.", "Дай скрепку. Так и сфоткаем."};
    case Stop::Square:
        if (C.Negative)
            return T ? Exchange{"У ДК экран ещё целый?", "Дыра внизу. Поднимем картинку."}
                     : Exchange{"Если свет вырубят, чем покажем?", "У Читырки полный аккумулятор."};
        return T ? Exchange{"А если на площади никто не спросит?", "Тогда первым спрошу я."}
                 : Exchange{"Ты за меня там говорить не будешь?", "Я тебе место в первом ряду займу."};
    default: return {};
    }
}

class WalkTalk
{
    Exchange Lines;
    double Seconds=0.;
    Stop Place=Stop::Start;
    Hero First=Hero::Tsarev;
    bool Played=false;
public:
    void StopTalking() { Lines={}; }
    void Tick(const Campaign& C,double Dt,bool Together,double GapCm)
    {
        if (Place!=C.Place) { Place=C.Place; Played=false; StopTalking(); }
        if (!Together || C.Mode!=Phase::Travel || !(GapCm>=0. && GapCm<=380.))
        {
            StopTalking();
            return;
        }
        if (Lines.First)
        {
            Seconds+=Dt>0. ? Dt:0.;
            if (C.Lead!=First || Seconds>=7.-1.e-6) StopTalking();
        }
        else if (!Played && GapCm<=230.)
        {
            First=C.Lead;
            Lines=OnFoot(C);
            Played=Lines.First!=nullptr;
            Seconds=0.;
        }
    }
    Hero Speaker() const {return Seconds<3.5-1.e-6 ? First:Campaign::Other(First);}
    float LineTime() const { return float(Seconds<3.5-1.e-6 ? Seconds:Seconds-3.5); }
    const char* Words() const {return Seconds<3.5-1.e-6 ? Lines.First:Lines.Answer;}
};
}
