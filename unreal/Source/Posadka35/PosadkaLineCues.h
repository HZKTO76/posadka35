// №81. Знак поста, письмо и ключи меняют подсказки в Читырке.
// Только Батя говорит по телефону. В №82 Утюг проверит его оговорку.
#pragma once
#include "PosadkaChapters.h"

namespace PosadkaLine
{
enum class Beat {None,Start,Highway,Yard,Garage,Lost,Call,Detour};
enum class Voice {None,Tsarev,Utug,Batya};
struct Word {Voice Actor; const char* Id; const char* Text; bool Silent=false;};
inline constexpr double SlotSeconds=3.;
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m81_radio","Слышишь? По рации наши номера."},
    {Voice::Utug,"m81_order","Пост три. По снимку ещё успеем."},
    {Voice::Tsarev,"m81_swap","В укрытии поменяемся. Давай?"},
    {Voice::Utug,"m81_note","Антон прав. Вместе. Я подскажу."},
    {Voice::Tsarev,"m81_high","Хорошо, что подняли. Потише."},
    {Voice::Utug,"m81_low","Пешком быстрей. Береги порог."},
    {Voice::Tsarev,"m81_knock","Его отец ждёт третий стук."},
    {Voice::Utug,"m81_horn","Два коротких. Там наши дежурят."},
    {Voice::Tsarev,"m81_key","Ключ Мамы. Держи, открывай."},
    {Voice::Utug,"m81_lost","Синих не вижу. Вроде ушли."},
    {Voice::Batya,"m81_beds","Царь, у меня две койки свободны."},
    {Voice::Tsarev,"m81_road","Батя, мы с объездной. Ты где?"},
    {Voice::Batya,"m81_ring","В кафе. Перстень-то разглядел?"},
    {Voice::Utug,"m81_mirror","Ты ему про зеркало говорил?"},
    {Voice::Tsarev,"m81_short","Дворами ушли. Ты где, Батя?"},
    {Voice::Tsarev,"m81_box","Батя, мы от боксов. Ты где?"}
};
inline constexpr int Parts(Beat Part)
{
    return Part==Beat::Call ? 4:((Part>=Beat::Start && Part<=Beat::Lost) || Part==Beat::Detour) ? 1:0;
}
inline Word Cue(Beat Part,int Slot,const PosadkaChapters::Reading& B,int Pick)
{
    if (Slot<0 || Slot>=Parts(Part)) return Quiet;
    switch (Part)
    {
    case Beat::Start:return Sheet[0];
    case Beat::Highway:return Sheet[B.ExitOrder ? 1:2];
    case Beat::Detour:return Sheet[2];
    case Beat::Yard:return Sheet[B.LetterIntact ? 3:B.First(53) ? 4:5];
    case Beat::Garage:return Sheet[B.FatherRow() ? 6:B.Extra(45) ? 7:8];
    case Beat::Lost:return Sheet[9];
    case Beat::Call:
        if (Pick<1 || Pick>3) return Quiet;
        return Sheet[Slot==1 && Pick>1 ? 12+Pick:10+Slot];
    default:return Quiet;
    }
}
}
