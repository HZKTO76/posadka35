// №74. Антон и Утюг рядом, Царёв остаётся на земле.
#pragma once
namespace PosadkaBackwater
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Utug,Anton,Tsarev};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Anton,"m74_nose","Носом на дома идём!"},
    {Voice::Utug,"m74_seat","Я рядом. Давай вместе."},
    {Voice::Utug,"m74_late","Я успел. Дай штурвал."},
    {Voice::Tsarev,"m74_buoy","Слева механик мигает!"},
    {Voice::Tsarev,"m74_reeds","Вправо, там за камышом!"},
    {Voice::Anton,"m74_roofs","Крыши! В другую сторону!"},
    {Voice::Anton,"m74_gap","Есть просвет. Держи!"},
    {Voice::Utug,"m74_lights","Фары вижу. Вниз пошли."},
    {Voice::Utug,"m74_water","За косой вода. Вижу."},
    {Voice::Anton,"m74_level","Крылья ровно. Помоги!"},
    {Voice::Anton,"m74_deck","Настил! Прижмись!"},
    {Voice::Tsarev,"m74_answer","Утюг, ответь. Я у воды."},
    {Voice::Utug,"m74_fine","Я цел. Антона вижу."},
    {Voice::Utug,"m74_hurt","Царь, рука не слушается."},
    {Voice::Tsarev,"m74_boat","Держись. Я за лодкой."},
    {Voice::Tsarev,"m74_ring","Держись за крыло. Круг!"},
    {Voice::Utug,"m74_father","Скажи его бате. Обещал."},
    {Voice::Utug,"m74_stay","Ты только не замолкай."}
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Deck{Voice::None,"","Крыло ломает настил. Удар о воду",true};
inline constexpr Word Wake{Voice::None,"","Плеск воды. В эфире треск",true};
}
