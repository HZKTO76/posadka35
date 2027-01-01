// №89. «Собачий слух». Подсказка перед броском зависит от прежних решений.
#pragma once
namespace PosadkaLanding
{
inline constexpr double Seconds=3.;
enum class Phase {Idle,Entry,Trail,Found,Signal,Distress,Choice,Aim,Pull,Review};
enum class Voice {None,Utug,Tsarev};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m89_stop","Чего он встал? Слышит что?"},
    {Voice::Utug,"m89_ears","Уши навострил. Вон туда."},
    {Voice::Tsarev,"m89_go","Иди за ним. Я на связи."},

    {Voice::Utug,"m89_load","Царь, нашли груз Гоши!"},
    {Voice::Utug,"m89_crack","Погрузили. Что трещит?"},
    {Voice::Utug,"m89_deck","Рокко! Настил рухнул!"},
    {Voice::Utug,"m89_loss","Царь, приём! Двое погибли."},

    {Voice::Tsarev,"m89_copy","Я здесь. Кто в воде?"},
    {Voice::Utug,"m89_drift","Шкипер ранен. Рокко сносит."},
    {Voice::Utug,"m89_tape","Царь, позови, как на демке!"},
    {Voice::Utug,"m89_whistle","Я свистну. Ты кидай шкиперу!"},
    {Voice::Utug,"m89_motor","Слышишь мотор? Наши догнали!"},
    {Voice::Utug,"m89_pier","Дежурный нас помнит. Зови!"},
    {Voice::Tsarev,"m89_one","Круг один. Их разносит."},

    {Voice::Tsarev,"m89_ring","Шкипер! Лови круг!"},
    {Voice::Utug,"m89_grab","Схватился. Тяни, Царь!"},
    {Voice::Tsarev,"m89_steps","За лестницу держись!"},
    {Voice::Tsarev,"m89_pulse","Пульс есть. Скорую сюда!"},
    {Voice::Utug,"m89_collar","Царь... Один ошейник нашёл."},

    {Voice::Tsarev,"m89_catch","Рокко, хватай!"},
    {Voice::Utug,"m89_teeth","Зубами вцепился. Тяни!"},
    {Voice::Utug,"m89_ramp","Давай, ещё чуть-чуть!"},
    {Voice::Tsarev,"m89_turn","Куда он опять? Там же вода."},
    {Voice::Utug,"m89_wait","Он шкипера ждёт."},

    {Voice::Tsarev,"m89_voice","Рокко, ко мне. Рядом, родной."},
    {Voice::Utug,"m89_swim","Повернул! Плывёт ко мне!"},
    {Voice::Tsarev,"m89_light","Ром, посвети на трап!"},
    {Voice::Tsarev,"m89_help","Третий причал! Нужен свет!"},
    {Voice::Utug,"m89_here","Рокко, сюда! Я у трапа!"},
    {Voice::Tsarev,"m89_alive","Шкипер дышит. Утюг, а пёс?"},
    {Voice::Utug,"m89_home","Здесь. Носом мне в ладонь."}
};

inline constexpr Word Cue(Phase P,int I,int Signal,bool Crew,bool Radio,int Pick)
{
    if (I<0) return Quiet;
    if (P==Phase::Entry && I<3) return Sheet[I];
    if (P==Phase::Found && I<4) return Sheet[3+I];
    if (Signal<1 || Signal>3) return Quiet;
    if (P==Phase::Distress && I<3)
        return Sheet[I<2 ? 7+I:Signal==1 ? 9:Signal==3 ? 10:Crew ? 11:Radio ? 12:13];
    if (P!=Phase::Pull || I>=5) return Quiet;
    if (Pick==1 || Pick==2) return Sheet[14+5*(Pick-1)+I];
    if (Pick!=3 || (Signal==2 && !Crew && !Radio)) return Quiet;
    const int Rescue[]={14,Signal==1 ? 24:Signal==3 ? 25:Crew ? 26:27,28,29,30};
    return Sheet[Rescue[I]];
}
}
