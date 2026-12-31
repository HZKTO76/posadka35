// №66 «Старые счёты». По одному голосу на каждый отрезок в 2,4 секунды.
#pragma once
namespace PosadkaScore
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Utug,Anton,Tsarev};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m66_voice","У Ромы только голос Гоши."},
    {Voice::Utug,"m66_pocket","Запись у Царя. Я один."},
    {Voice::Utug,"m66_copy","У Ромы копия без лиц."},
    {Voice::Anton,"m66_door","Засов закрой. Сквозит."},
    {Voice::Utug,"m66_sheet","Опять за двоих подписать?"},
    {Voice::Utug,"m66_seal","Снова печать ставим?"},
    {Voice::Anton,"m66_table","Глянь, что на столе."},
    {Voice::Anton,"m66_tag","Семнадцатый. Мой младший."},
    {Voice::Utug,"m66_brother","Брат? Он же не гонял."},
    {Voice::Anton,"m66_show","Приехал посадку показать."},
    {Voice::Anton,"m66_light","Сбоку свети. Вон, у шва."},
    {Voice::Utug,"m66_crack","Под краской трещина."},
    {Voice::Anton,"m66_ready","Мне клялись, рычаг цел."},
    {Voice::Utug,"m66_who","Кто дал добро на заезд?"},
    {Voice::Anton,"m66_pit","Низкий таз. Им бы шоу."},
    {Voice::Utug,"m66_silence","Ты за этим меня позвал?"},
    {Voice::Anton,"m66_debt","Брата не верну. Их кину."},
    {Voice::Anton,"m66_inside","Влезь к ним. Царю молчи."},
    {Voice::Utug,"m66_call","Царь, я из бокса. Можешь?"},
    {Voice::Tsarev,"m66_listen","Секунду. Я бит вырублю."},
    {Voice::Utug,"m66_tell","Антон кинет таз. Я с ним."},
    {Voice::Tsarev,"m66_code","Два стука, если цел."},
    {Voice::Utug,"m66_down","Даю слово. Царю ни звука."},
    {Voice::Anton,"m66_trust","Он ведь поверит тебе."},
    {Voice::Utug,"m66_friend","Вот именно. Он мне верит."},
    {Voice::Anton,"m66_keys","Бери ключи. Светает."},
    {Voice::Utug,"m66_number","Пропуск семнадцать. Чей?"},
    {Voice::Anton,"m66_sent","А его пустили на заезд."},
};
}
