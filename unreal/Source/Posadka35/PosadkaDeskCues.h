// №91. За одной стеной два допроса. Утюг слышит друга, но решает сам.
#pragma once
#include "PosadkaPardonCues.h"

namespace PosadkaDesk
{
inline constexpr double Seconds=3.;
enum class Phase {Idle,Entry,Choice,Copy,Answer,Paper,Exit,Review};
enum class Voice {None,Utug,Prosecutor,Tsarev,Ilya};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Prosecutor,"m91_place","Одно место. Твоё."},
    {Voice::Utug,"m91_name","Заниженный бит. Это вы?"},
    {Voice::Prosecutor,"m91_offer","Мне диск. Тебе защита."},
    {Voice::Utug,"m91_stolen","Диск у Гоши. А что с другом?"},
    {Voice::Tsarev,"m91_cell","Слышишь? Я за стенкой."},
    {Voice::Prosecutor,"m91_only","Царёва в сделке нет."},

    {Voice::Utug,"m91_two","Нас двое."},
    {Voice::Utug,"m91_anton","Помню, Антон. Две доли."},
    {Voice::Prosecutor,"m91_choose","С ним и сядешь. Понимаешь?"},
    {Voice::Tsarev,"m91_seat","Я тебе второе место занял."},
    {Voice::Tsarev,"m91_demo","Как в «Старлете». Твой такт."},
    {Voice::Tsarev,"m91_laugh","Слышу тебя, брат."},
    {Voice::Utug,"m91_stay","Вдвоём. Пишите."},

    {Voice::Utug,"m91_conditions","А если я вас выслушаю?"},
    {Voice::Prosecutor,"m91_pass","В конвое дадут телефон."},
    {Voice::Prosecutor,"m91_address","Назовёшь адрес. И свободен."},
    {Voice::Utug,"m91_silence","Я пока ничего не обещал."},

    {Voice::Utug,"m91_both","Вот. Черемных сказал «обе»."},
    {Voice::Prosecutor,"m91_words","Он много чего говорил."},
    {Voice::Utug,"m91_submit","Звонок в протокол. И номер."},
    {Voice::Prosecutor,"m91_stamp","Внёс. Защита всё равно тебе."},

    {Voice::Prosecutor,"m91_move","Конвой! Обоих в машину."},
    {Voice::Tsarev,"m91_line","Мой куплет у тебя остался?"},
    {Voice::Utug,"m91_roma","Рома уже передал всё Дюше."},
    {Voice::Utug,"m91_page","Да. И номер протокола."},
    {Voice::Utug,"m91_later","Давай потом, Царь."},
    {Voice::Utug,"m91_refrain","Остался. Допишем припев."},
    {Voice::Utug,"m91_unheard","Ты хоть слышал мой припев?"}
};

inline constexpr Word Cue(Phase P,int I,int Pick,bool Matched,bool Roma,bool Called,bool Starlet)
{
    if (I<0) return Quiet;
    if (P==Phase::Entry && I<6) return Sheet[I];
    if (P==Phase::Copy && I<3)
    {
        const auto W=PosadkaPardon::Cue(PosadkaPardon::Phase::Call,PosadkaPardon::OfferFirst+I,1,false,false,0);
        return {W.Actor==PosadkaPardon::Voice::Tsarev ? Voice::Tsarev:Voice::Ilya,W.Id,W.Text};
    }
    if (Pick<1 || Pick>3) return Quiet;
    if (P==Phase::Answer && I<4)
    {
        if (Pick>1) return Sheet[(Pick==2 ? 13:17)+I];
        return Sheet[I==0 ? (Matched ? 7:6):I==1 ? 8:I==2 ? (Matched ? 9:Starlet ? 10:11):12];
    }
    if (P==Phase::Exit && I<3)
        return Sheet[I==0 ? 21:I==1 ? 22:Roma ? 23:Pick==3 ? 24:Pick==2 ? 25:Called ? 26:27];
    return Quiet;
}
}
