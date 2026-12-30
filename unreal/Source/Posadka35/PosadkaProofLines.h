// Реплики пробного кадра. Каспер сам выбирает, помогать ли в открытую.
#pragma once
#include "PosadkaProof.h"
#include "PosadkaTwoKeys.h"

namespace PosadkaStory
{
struct Direction
{
    const char* Key="";
    const char* Goal="";
    const char* Voice=nullptr;
    const char* Words=nullptr;
};

inline Direction Direct(const Campaign& C,const Proof& P)
{
    using enum Instruction;
    const auto Driver=Name(C.StationDriver);
    const auto Shooter=Name(Campaign::Other(C.StationDriver));
    const bool Tsarev=C.StationDriver==Hero::Tsarev;
    switch (P.Next())
    {
    case FindDriver: return {Tsarev ? "Tab   Царёв" : "Tab   Утюг","Позови водителя к заднему фонарю"};
    case StandByLamp: return {"Пробный кадр   ·   1 / 2","Встань за любым задним фонарём",
        Shooter,Tsarev ? "Царёв, встань у фонаря. Мне нужен масштаб." : "Утюг, стой у фонаря. Я выставлю резкость."};
    case SetMark: return {"E   Дать знак","Замри у фонаря и позови напарника"};
    case Change: return {Tsarev ? "Tab   Утюг" : "Tab   Царёв","Передай съёмку напарнику",
        Driver,Tsarev ? "Сними меня с номером. Видишь оба края?" : "Отсюда до цифр ровно локоть. Лови."};
    case MoveBack: return {"Пробный кадр   ·   2 / 2","Отойди за машину на 2,5–6 м"};
    case MoveIn: return {"Пробный кадр   ·   2 / 2","Подойди к номеру на 2,5–6 м"};
    case MoveAcross: return {"Пробный кадр   ·   2 / 2","Встань прямо за Читыркой"};
    case Wait: return {"Пробный кадр","Остановитесь оба на земле"};
    case UseEyes: return {"V   Вид от первого лица","Смотри на задний номер"};
    case Blocked: return {"Обзор закрыт","Найди прямой ракурс на номер"};
    case Aim: return {"Мышь   Навести","Совмести метку с серединой номера"};
    case Release: return {"Отпусти E","Дождись подсказки и нажми заново"};
    case Expose: return {"Удерживай E   ·   0,7 с","Не уводи метку с номера"};
    case Print:
        if (P.SincePrint()+1.e-6<3.5) return {"Кадр в фокусе","Вернись с напарником к Читырке",
            Name(P.Author()),P.Author()==Hero::Tsarev ? "Вижу оба винта на рамке. Теперь поймаю." :
                                               "Зря я вёл за ним. Сам въедет в кадр."};
        return C.Together ?
            Direction{"Второй круг","Снова к вокзалу   ·   6–30 км/ч",
                      "Каспер","Вижу его из окна. Снова в сторону вокзала!"} :
            Direction{"Второй круг","Снова к вокзалу   ·   6–30 км/ч",
                      "Маляр","Вторую смену повёз. На вокзале успеете."};
    default: break;
    }
    return C.Together ?
        Direction{"Enter   Фото     F   Второй круг","Пробный кадр вдвоём даст ещё 0,6 с",
                  "Каспер","Я зашёл за шаурмой. Он тут. Ждёт смену."} :
        Direction{"Enter   Фото     F   Второй круг","Пробный кадр вдвоём даст ещё 0,6 с",
                  "Маляр","Фото отдам. Такси ещё за сменой поедет."};
}
}
