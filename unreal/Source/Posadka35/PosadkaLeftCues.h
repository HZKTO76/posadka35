// №68. Паузы описывают действие для титров. У них нет голосовых файлов.
#pragma once
#include "PosadkaMeetCues.h"
#include <string_view>
namespace PosadkaLeft
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Bpanchik,Engineer};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m68_cover","Лишь бы Антон не подвёл."},
    {Voice::Tsarev,"m68_lost","В сети. А мне ни слова."},
    {Voice::Tsarev,"m68_live","БПАН в эфире. Три входа."},
    {Voice::Tsarev,"m68_booth","Где ты там, Утюг?"},
    {Voice::Tsarev,"m68_judge","Судья. Мимо."},
    {Voice::Tsarev,"m68_kin","Бпанчик, какой ещё брат?"},
    {Voice::Tsarev,"m68_give","Своё отдал. Узнаю."},
    {Voice::Tsarev,"m68_cup","Ага. Меня приплёл."},
    {Voice::Tsarev,"m68_box","Ты у Мамы. Слышу."},
    {Voice::Tsarev,"m68_sill","Весь Харовск ещё не спит,"},
    {Voice::Tsarev,"m68_friends","таз на брюхе, двор гудит."},
    {Voice::Tsarev,"m68_roof","Цел? По крыше дай ответ."},
    {Voice::Tsarev,"m68_ears","Там у каждого свой эфир."},
    {Voice::Tsarev,"m68_mute","Палить тебя не буду."},
    {Voice::Tsarev,"m68_wait","Сам набери, брат."},
    {Voice::Tsarev,"m68_secret","Ни имён, ни номеров."},
    {Voice::Tsarev,"m68_bell","Помнишь звон? Лови."},
    {Voice::Tsarev,"m68_gate","Хлопнут створки у Мамы."},
    {Voice::Tsarev,"m68_kids","Мне семь. Ты под окном."},
    {Voice::Tsarev,"m68_pipe","Два раза по трубе."},
    {Voice::Tsarev,"m68_safe","Живой. Ну слава богу."},
    {Voice::Utug,"m68_phone","Царь, я на минуту."},
    {Voice::Tsarev,"m68_who","Как ты к ним попал?"},
    {Voice::Utug,"m68_lie","Бпанчик сказал, я родня."},
    {Voice::Utug,"m68_inside","Антон пока ждёт. Я цел."},
    {Voice::Utug,"m68_afraid","Не спрашивай пока. Я цел."}
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Roof{Voice::None,"","Два стука по крыше",true};
inline constexpr Word Chime{Voice::None,"","В левом канале бубенец",true};
inline constexpr Word Doors{Voice::None,"","Два удара по воротам",true};

constexpr Word Stream(std::string_view Key)
{
    for (const auto& W:PosadkaMeet::Sheet) if (Key==W.Id)
    {
        using Other=PosadkaMeet::Voice;
        return {W.Actor==Other::Utug ? Voice::Utug:W.Actor==Other::Bpanchik ?
            Voice::Bpanchik:Voice::Engineer,W.Id,W.Text};
    }
    return Quiet;
}
}
