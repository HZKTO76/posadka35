// №80. От куплета про два билета к чужому приказу на экране.
#pragma once
namespace PosadkaReel
{
inline constexpr double Seconds=3.,SearchSeconds=3.6,FlashSeconds=3.6;
enum class Voice {None,Utug,Tsarev};
enum class Phase {Idle,Entry,Search,Choice,Source,Flash,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m80_first","Он мне первое всегда брал."},
    {Voice::Utug,"m80_seat","А ты сядь на его. На второе."},
    {Voice::Tsarev,"m80_pass","Корешок цел. Нас пустят наверх."},
    {Voice::Tsarev,"m80_fold","Слышишь? Под сиденьем что-то."},
    {Voice::Tsarev,"m80_mark","Диск. На конверте его почерк."},
    {Voice::Tsarev,"m80_tear","Конверт порвал. Диск целый."},
    {Voice::Utug,"m80_case","Дай сюда. Спрячу к микрофону."},
    {Voice::Tsarev,"m80_mic","Его микрофон. Шнур ещё мой."},
    {Voice::Utug,"m80_own","В карман положишь? Проверят же."},
    {Voice::Tsarev,"m80_lining","Под подкладку. Сам отвечу."},
    {Voice::Utug,"m80_booth","Я с диском. Ты снимай с окна."},
    {Voice::Tsarev,"m80_reel","Стой. Чужая склейка в клипе."},
    {Voice::Utug,"m80_order","Пост три. Они перекрыли выезд."},
    {Voice::Utug,"m80_names","Наши имена. По всей области."},
    {Voice::Tsarev,"m80_time","Смотри на время. Мы ещё ехали."},
    {Voice::Tsarev,"m80_save","Снял приказ. Обойдём их пост."},
    {Voice::Tsarev,"m80_late","Только сводка. Приказ мелькнул."},
    {Voice::Utug,"m80_pen","Дай конверт. Тут два слова."},
    {Voice::Utug,"m80_piece","На обрывке одно слово. Вместе."},
    {Voice::Tsarev,"m80_together","«Уходите вместе». Пошли, брат."},
    {Voice::Tsarev,"m80_both","Вместе и уйдём. За мной, брат."}
};
inline constexpr Word Cue(Phase P,int I,bool Stub,bool Caught,int Pick,bool Shot)
{
    if (I<0) return Quiet;
    if (P==Phase::Entry && I<3) return Sheet[I==2 && !Stub ? 3:I];
    if (Pick<1 || Pick>3) return Quiet;
    if (P==Phase::Source && I<3) return Sheet[I ? 5+(Pick-1)*2+I:Caught ? 4:5];
    if (P==Phase::After && I<4)
        return Sheet[I==0 ? Shot ? 12:13:I==1 ? Pick==3 ? 14:Shot ? 15:16:
                     I==2 ? Caught ? 17:18:Caught ? 19:20];
    return Quiet;
}
}
