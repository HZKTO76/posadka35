// №88. Царёв, Утюг с Рокко и голос Ромы на реке.
#pragma once
namespace PosadkaRotor
{
inline constexpr double Seconds=3.;
enum class Voice {None,Utug,Tsarev,Roma};
enum class Phase {Idle,Entry,Board,Cruise,Hover,Call,Choice,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m88_field","Утюг, видишь борт на поле?"},
    {Voice::Utug,"m88_guard","А кто сторожа отвлёк?"},
    {Voice::Tsarev,"m88_bass","Наши. Бас у ворот слышишь?"},

    {Voice::Utug,"m88_song","Он в тебе того с демки узнал."},
    {Voice::Utug,"m88_lead","Рокко, на место. Всё, тихо."},
    {Voice::Utug,"m88_whistle","Свистнул. Он уж тут как тут."},
    {Voice::Tsarev,"m88_belt","Ремень затяни. Как на ралли."},
    {Voice::Utug,"m88_low","Я б и эту занизил."},

    {Voice::Tsarev,"m88_spin","Слышишь, как винт рубит?"},
    {Voice::Utug,"m88_mix","Не вздумай сводить на ходу."},
    {Voice::Tsarev,"m88_joke","Да я уже куплет придумал."},
    {Voice::Roma,"m88_dock","Парни, у причала прожектор."},

    {Voice::Roma,"m88_align","Вот так держи. Вижу тебя."},
    {Voice::Roma,"m88_late","Чуть в мост не унесло вас."},
    {Voice::Utug,"m88_two","Ром, а где второй катер?"},
    {Voice::Roma,"m88_stall","Заглохли. Ждать нас опасно."},

    {Voice::Tsarev,"m88_wait","У меня уже был такой приказ."},
    {Voice::Utug,"m88_which","Какой?"},
    {Voice::Tsarev,"m88_order","Бросить своих. Ром, мы ждём."},
    {Voice::Roma,"m88_start","Завелись! Идём за вами."},

    {Voice::Tsarev,"m88_now","Сейчас уйдём под берег."},
    {Voice::Utug,"m88_people","Погоди, там же наши."},
    {Voice::Tsarev,"m88_beam","Ещё круг, и нас всех заметят."},
    {Voice::Roma,"m88_solo","Тогда у воды вы одни."}
};
inline constexpr Word Cue(Phase P,int Slot,int Signal,int Pick,bool Smooth)
{
    if (Slot<0) return Quiet;
    if (P==Phase::Entry && Slot<3) return Sheet[Slot];
    if (P==Phase::Board && Slot<3 && Signal>=1 && Signal<=3)
        return Sheet[Slot ? 5+Slot:2+Signal];
    if (P==Phase::Cruise && Slot<4) return Sheet[8+Slot];
    if (P==Phase::Call && Slot<3) return Sheet[Slot ? 13+Slot:Smooth ? 12:13];
    if (P==Phase::After && Slot<4 && (Pick==1 || Pick==2)) return Sheet[16+4*(Pick-1)+Slot];
    return Quiet;
}
}
