// №93. Двенадцать секунд от диска до исхода на мосту. Стерео PCM16
// LR 48 кГц. Одна очередь запускается до нажатия E, речи и музыки нет.
#pragma once
#include "PosadkaStairsSound.h"

namespace PosadkaWave::Foley
{
inline constexpr int MarkMs=1650,FirstMs=4900,SecondMs=5660,EntryMs=5760,FriendMs=6530;
inline constexpr int SpanMs(int Id){return Id>=27 && Id<=30 ? 12000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaTerms::Foley::Detail::Cloth;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaClash::Foley::Detail::Foot;

// Две петли у моста. На тротуаре слева мотор, справа под ногами вода.
// Внизу мотор заглушает пролёт. После выстрелов он возвращается к склейке.
inline Pcm Bridge(int Id)
{
    const auto Loop=PosadkaCross::Foley::Sound(19);
    Pcm Out(SpanMs(Id)*Ms*2);
    double Low[2]{};
    for (int I=0;I<int(Out.size()/2);++I)
    {
        const double Cut=Id==27 ? Soft(I-FirstMs*Ms,32*Ms)*(1.-.66*Soft(I-7710*Ms,3100*Ms)):
            Soft(I-4300*Ms,1490*Ms);
        const double Fade=Soft(I-5*Ms,61*Ms)*Soft(int(Out.size()/2)-5*Ms-I,410*Ms);
        for (int Ch:{0,1})
        {
            const double V=Loop[(2*I+Ch)%Loop.size()];
            Low[Ch]+=.043*(V-Low[Ch]);
            Out[2*I+Ch]=Add(0,Fade*((1.-Cut)*V+.23*Cut*Low[Ch]));
        }
    }
    return Out;
}

inline void Signal(Pcm& Out)
{
    // Та же высота руки, что у башни. Корпус диска переваливается
    // на ребро, за ним откликается ближайшая стойка ограждения.
    constexpr int Drop=PosadkaStairs::Foley::DiscMs;
    Cloth(Out,179,357,.31,.48);
    Strike(Out,Drop,.27,338.,.43,.036);
    Strike(Out,Drop+3,.27,1567.,.24,.018);
    Strike(Out,Drop+116,.29,513.,.27,.023);
    Strike(Out,Drop+132,.31,1173.,.13,.011);
    Strike(Out,Drop+153,.33,299.,.11,.012);
    Strike(Out,Drop+28,.78,463.,.053,.078);
    // В середине окна E срабатывает реле у левой фары. Второй
    // контакт тише первого. Рука уже пошла вверх, перенос веса позже.
    Cloth(Out,1387,688,.17,.42);
    Strike(Out,MarkMs,-.65,986.,.51,.014);
    Strike(Out,MarkMs+8,-.65,1782.,.24,.009);
    Strike(Out,MarkMs+39,-.63,406.,.13,.019);
    Foot(Out,1950,.36,.52,true);
}

// Далёкая стена на берегу отвечает позже, чем сталь перил справа.
// Между прямым звуком и его отражением остаётся слышен низ выстрела.
inline void Shot(Pcm& Out,int At,double Side,int Knee,int Shoulder)
{
    using PosadkaTerms::Foley::Detail::Burst;
    Burst(Out,At,At==FirstMs ? -.52:-.38,.94,At==FirstMs ? 1.:.962);
    Burst(Out,At+18,.78,.26,1.23);
    Strike(Out,At+24,.85,314.,.21,.107);
    Burst(Out,At+207,-.77,.14,1.86);
    Burst(Out,At+361,.48,.082,2.47);
    Cloth(Out,At+96,743,Side,.71);
    Strike(Out,Knee,Side,109.,.41,.063);
    Strike(Out,Knee+34,Side,157.,.172,.037);
    Cloth(Out,Knee,552,Side,.83);
    Strike(Out,Shoulder,Side,67.,.54,.084);
    Cloth(Out,Shoulder+28,583,Side,.69);
}

inline void Rush(Pcm& Out)
{
    Cloth(Out,2220,754,-.23,.61);
    // Общие опоры после разгона. Два первых коротких переноса веса
    // при попадании в ритм не требуют второй версии выстрелов и шагов.
    for (int K=0;K<8;++K)
    {
        Foot(Out,2560+320*K,.38+K*.034,K%2 ? .71:.89,true);
        Foot(Out,3190+330*K,-.32-K*.026,K%2 ? .66:.81,true);
    }
    Shot(Out,FirstMs,.61,5700,5920);
    Shot(Out,SecondMs,-.59,6540,6650);
}

// Утюг тянется к Царёву. За плечом слева слышен подклад, к середине
// кадра рукав натягивается. Свободный край шуршит позже самого взмаха.
inline void Jacket(Pcm& Out)
{
    Cloth(Out,5080,298,-.56,.43);
    Cloth(Out,5210,309,-.14,.51);

    // После касания плечом вес переходит на бок. Убывающая скорость
    // убирает шелест по каменной крошке раньше, чем глухое трение ткани.
    constexpr int Length=769;
    Place(Out,6730,Length,-.57,[Body=Air{},Edge=Air{},Nap=Air{}](int I) mutable
    {
        const double Speed=Soft(Length*Ms-I,584*Ms);
        const double Drag=Body.Band(Noise(132807+I),.006,.068);
        const double Grit=Edge.Band(Noise(87047-I),.07,.16+.36*Speed);
        const double Pressure=Soft(I,226*Ms)*(.68+14.*std::abs(Nap.Band(Noise(39176+I),.0003,.003)));
        return Pressure*Speed*(1670.*Drag+640.*Speed*Grit);
    });
}

inline void Rail(Pcm& Out)
{
    for (int At:{2480,3010,3540}) Foot(Out,At,.44,.77,true);
    Foot(Out,2260,-.36,.66,true);
    // Внутри сближения с поручнем шаг Утюга бывает раньше. Вместо
    // жёсткого удара на промежуточных шагах слышна протяжка подошвы.
    for (int At:{2680,3100,3520,3940})
        Place(Out,At-144,246,-.45,[At,Sole=Air{},Grit=Air{}](int I) mutable
        {
            const double V=Noise(I+At*941);
            const double W=Soft(I,82*Ms)*Soft(246*Ms-I,128*Ms);
            return W*(3680.*Sole.Band(V,.005,.073)+1240.*Grit.Band(V,.069,.51));
        });
    Foot(Out,4360,-.39,.57,true);
    for (int At:{3570,4340})
    {
        const double Pan=At==3570 ? .52:-.47;
        Strike(Out,At,Pan,151.,.29,.065);
        Strike(Out,At+9,Pan,436.,.134,.139);
        Cloth(Out,At+121,651,Pan,.99);
        Strike(Out,At+748,Pan,264.,.24,.119);
        Cloth(Out,At+777,584,Pan,.61);
    }
}

// Общий Place рассчитан на первые 10 с. Короткий звук с панорамой
// строим локально и подмешиваем со сдвигом, включая последний гребок.
template<class Source>
inline void Local(Pcm& Out,int At,int Length,double Pan,Source Sample)
{
    Pcm Layer((Length+1)*2*Ms);
    Place(Layer,0,Length,Pan,Sample);
    const auto Start=std::size_t(At)*2*Ms;
    for (std::size_t I=0;I<Layer.size() && Start+I<Out.size();++I)
        Out[Start+I]=Add(Out[Start+I],Layer[I]);
}

// Передний фронт воды, выброс пены и возвращающиеся отдельные капли.
// У гребка меньше низких частот, больше шороха кисти вдоль поверхности.
inline void Splash(Pcm& Out,int At,double Pan,double Force,bool Deep)
{
    Local(Out,At,Deep ? 920:521,Pan,[=,Body=Air{},Froth=Air{},Skin=Air{}](int I) mutable
    {
        const double T=double(I)/Rate;
        const double W=Noise(At*Ms-I);
        const double Hit=Body.Band(W,.0017,Deep ? .037:.088);
        const double Foam=Froth.Band(Noise(I+At*133),.019,.55);
        const double Wake=Skin.Band(W,.004,.095);
        const double Slap=Soft(I,(Deep ? 3:13)*Ms)*std::exp(-T*(Deep ? 11.:18.));
        const double Rise=Soft(I,41*Ms)*std::exp(-T*6.);
        return Force*((Deep ? 31000.:14500.)*Hit*Slap+(7980.*Foam+8160.*Wake)*Rise);
    });
    const int Drops=Deep ? 31:11;
    for (int K=0;K<Drops;++K)
    {
        const int Seed=At+K*713;
        const int Delay=93+int((1.+Noise(Seed))*(Deep ? 344.:167.));
        const double Hz=1084.+619.*Noise(Seed+127);
        Local(Out,At+Delay,67,.81*Pan+.29*Noise(Seed+43),[=](int I)
        {
            const double T=double(I)/Rate;
            return Force*1040.*std::exp(-114.*T)*std::sin(Tau*Hz*T*(1.+8.7*T));
        });
    }
}

// После погружения исчезает высокочастотный шум ветра. Если герои
// вынырнули, поверх глухого течения возвращаются гребни и прибой у опор.
inline void Current(Pcm& Out,bool Sink)
{
    constexpr int Start=4310*Ms;
    Air Surge[2],Foam[2],Wind[2],Under[2];
    for (int I=Start;I<int(Out.size()/2);++I)
    {
        const double Dive=Soft(I-EntryMs*Ms,318*Ms);
        const double Rise=Sink ? 0.:Soft(I-7180*Ms,763*Ms);
        const double Dry=1.-Dive+Rise;
        const double Fade=Soft(I-Start,1130*Ms)*Soft(int(Out.size()/2)-I-5*Ms,580*Ms);
        for (int Ch:{0,1})
        {
            const int N=I+45193*Ch;
            const double Swell=Surge[Ch].Band(Noise(N+180841),.00008,.0007);
            const double Low=Under[Ch].Band(Noise(71683-N),.0011,.016);
            const double Spray=Foam[Ch].Band(Noise(N+87651),.048,.464);
            const double Airflow=Wind[Ch].Band(Noise(341319-N),.002,.078);
            const double Wash=(.62+29.*std::abs(Swell))*(570.*Spray+1470.*Airflow);
            const double Dark=(1.-Dry)*(1.-.84*Soft(I-8390*Ms,2640*Ms))*4660.*Low;
            auto& V=Out[2*I+Ch];
            V=Add(V,Fade*(Dry*Wash+Dark));
        }
    }
}

inline void River(Pcm& Out,int Id)
{
    Rail(Out);
    Current(Out,Id==28);
    Splash(Out,EntryMs,.52,1.11,true);
    Splash(Out,FriendMs,-.54,1.04,true);
    if (Id==28) return;
    Splash(Out,7300,.43,.71,false);
    Splash(Out,8100,-.46,.63,false);
    // После короткого взгляда Царёв поворачивается к берегу и
    // поднимает ладони. Утюг уходит по течению, каждый гребок тише.
    Splash(Out,Id==29 ? 8740:9360,.52,.44,false);
    Splash(Out,10214,.64,.36,false);
    for (int I=0;I<3;++I) Splash(Out,9540+890*I,-.47+.091*I,.65-.086*I,false);
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    auto Out=Detail::Bridge(Id);
    Detail::Signal(Out);
    if (Id==27)
    {
        Detail::Rush(Out);
        Detail::Jacket(Out);
    }
    else Detail::River(Out,Id);
    return Out;
}
}
