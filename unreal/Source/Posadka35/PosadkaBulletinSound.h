// №25. «Нас уже показывают». Оригинальные звуки предметов, без речи и музыки.
// На сведении левый канал — репортаж, правый — запись водителя автобуса.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaBulletin::Foley
{
enum class Event { Air, Names, Replay, Align, Matched, Missed, Save, Radio, Mix };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;

inline const Impulses& Parts()
{
    static const Impulses I;
    return I;
}

inline void Button(Pcm& Out,int At,double Side,double Gain=1.)
{
    Place(Out,At,120,Side,[Gain](int N)
    {
        return Gain*(5810.*Impulses::At(Parts().Latch,N)+2770.*Impulses::At(Parts().Sheet,N-15*Ms));
    });
}

inline void Static(Pcm& Out,int At,int Span,double Side,double Gain)
{
    Place(Out,At,Span,Side,[=,Speaker=Air{}](int N) mutable
    {
        return Gain*Soft(N,5*Ms)*Soft(Span*Ms-N,16*Ms)*Speaker.Band(Noise(At*363+N),.068,.64);
    });
}

// Отдельные записи без панорамирования и утечки между ушами. Задержку
// меняем на всей ленте, включая ветер, единожды и в целых отсчётах.
template<class Source>
inline void Track(Pcm& Out,int Ch,int Start,int Span,Source Sample)
{
    for (int N=0;N<Span*Ms;++N)
    {
        auto& V=Out[2*(Start*Ms+N)+Ch];
        V=Add(V,Sample(N)*Soft(N,10)*Soft(Span*Ms-1-N,6*Ms));
    }
}

inline void Horn(Pcm& Out,int At,int Ch,bool Second)
{
    // Две мембраны. Неравный ход при включении, затем спад давления.
    // Через лобовое стекло слышно больше нижнего регистра.
    const int Span=Second ? 186:121;
    Track(Out,Ch,At,Span,[=,Phase=0.,Wind=Air{}](int N) mutable
    {
        const double Tension=1.-.058*Soft(13*Ms-N,13*Ms)-.043*Soft(N-(Span-26)*Ms,26*Ms);
        Phase+=Tau*411.6*Tension/Rate;
        const double Buzz=Wind.Band(Noise(N+2039),.16,.52);
        const double Lower=std::sin(Phase)+.31*std::sin(2.*Phase-.17);
        const double Upper=std::sin(1.228*Phase+.42)+.23*std::sin(3.684*Phase);
        return Soft(N,7*Ms)*Soft(Span*Ms-N,27*Ms)*
            ((Ch ? 4270.:3360.)*Lower+(Ch ? 2960.:4010.)*Upper+1850.*Buzz);
    });
}

inline Pcm Recordings(int Offset,bool Replay)
{
    Pcm Out(2*2400*Ms);
    const int Shift=80*Offset;
    for (int Ch:{0,1})
    {
        const int Delay=Ch ? Shift:0;
        Track(Out,Ch,0,2400,[=,Room=Air{}](int N) mutable
        {
            const int At=N-Delay*Ms;
            const double Hiss=Room.Band(Noise(At+531031*Ch),.018,Ch ? .15:.48);
            return Soft(N,18*Ms)*Soft(2400*Ms-N,21*Ms)*
                (630.*Hiss+144.*std::sin(Tau*(Ch ? 74.:101.)*At/Rate));
        });
        Horn(Out,1200+Delay,Ch,false);
        Horn(Out,1490+Delay,Ch,true);
    }
    // Одиночный выстрел на дорожке регистратора с коротким дворовым эхом.
    Track(Out,1,560+Shift,333,[Snap=Air{},Reflection=Air{}](int N) mutable
    {
        const double Front=Snap.Band(Noise(90831+N),.072,.91);
        const double Tail=Reflection.Band(Noise(91347+N),.009,.21);
        return 15100.*Front*std::exp(-N/551.)+
            (5730.*std::sin(Tau*(86.+95.*std::exp(-N/309.))*N/Rate)+3710.*Tail)*std::exp(-N/1550.)+
            5240.*Tail*Soft(N-81*Ms,5*Ms)*std::exp(-(N-81*Ms)/3930.);
    });
    // Видеокамера у турцентра. Шины на крошке и мотор Читырки в проезде.
    Track(Out,0,960,1360,[Motor=0.,Grit=Air{}](int N) mutable
    {
        const double Pass=Soft(N,42*Ms)*Soft(1360*Ms-N,1190*Ms);
        // Авторегулировка уровня камеры при гудках снижает фон мотора.
        const double Gain=1.-.34*Soft(N-222*Ms,32*Ms)*Soft(770*Ms-N,90*Ms);
        const double Away=Soft(N-130*Ms,614*Ms);
        Motor+=Tau*(118.-32.*Away)/Rate;
        return Pass*Gain*(2850.*std::sin(Motor)+1220.*std::sin(Motor*1.986+.34)+
            925.*std::sin(3.*Motor)+4930.*Grit.Band(Noise(34171+N),.032,.29));
    });
    if (Replay)
    {
        // Повтор эфира содержит только дорожку камеры. Выстрел появится при сведении.
        for (size_t I=0;I<Out.size();I+=2)
        {
            Out[I+1]=Add(0,.78*Out[I]);
        }
    }
    return Out;
}

inline Pcm News(bool Faces)
{
    const int End=Faces ? 2400:3000;
    Pcm Out(2*End*Ms);
    // Слева телевизор, справа компрессор холодильника и посуда у стойки.
    Place(Out,3,End-9,.37,[=,Room=Air{}](int N) mutable
    {
        const double Airflow=Room.Band(Noise(29387+N),.006,.15);
        const double Buzz=Tau*49.91*N/Rate;
        return Soft(N,104*Ms)*Soft(End*Ms-N,207*Ms)*
            (457.*std::sin(Buzz*2.)+234.*std::sin(Buzz*4.03)+1950.*Airflow);
    });
    if (!Faces)
    {
        Button(Out,35,.29);
        Static(Out,127,312,-.64,6070.);
        Static(Out,421,2470,-.65,1250.);
        // Включение блока питания и развёртки, помехи на монтажных склейках.
        Place(Out,83,2770,-.61,[](int N)
        {
            return Soft(N,6*Ms)*(3850.*std::sin(Tau*71.*N/Rate)*std::exp(-N/2170.)+
                750.*std::sin(Tau*15625.*N/Rate)*std::exp(-N/18320.));
        });
        for (const int At:{618,1030,1851,2532}) Static(Out,At,53,-.6,3150.);
    }
    else
    {
        Static(Out,5,139,-.53,5410.);
        Static(Out,172,2120,-.65,1030.);
        // Утюг узнаёт эти два гудка перед собственной репликой.
        Horn(Out,1200,0,false);Horn(Out,1490,0,true);
        std::array<float,211*Ms> Spoon{};
        Strike(Spoon,0,1281,.044,2580.);
        Strike(Spoon,0,3183,.052,4120.);
        Strike(Spoon,0,5257,.017,2340.);
        for (int At:{424,538,598,642,1551,1715})
            Place(Out,At,211,.6,[&](int N)
            {
                return (.81+.19*Noise(At))*Spoon[N]+1620.*Impulses::At(Parts().Steel,N);
            });
    }
    return Out;
}

inline Pcm Check(bool Match)
{
    Pcm Out=Match ? Recordings(0,false):Pcm(2*720*Ms);
    if (Match)
    {
        // Две кнопки сошлись, один сухой щелчок фиксатора в центре.
        Button(Out,29,0.);
        Place(Out,83,314,0.,[](int N)
        {
            return 3120.*Soft(N,4*Ms)*std::sin(Tau*1614.*N/Rate)*std::exp(-N/3900.);
        });
        // Оставить акустическую паузу перед выстрелом на 0,56 с.
    }
    else
    {
        Button(Out,27,-.74);Button(Out,199,.74);
        for (int At:{63,235}) Place(Out,At,158,At==63 ? -.51:.51,[](int N)
        {
            return Soft(N,9*Ms)*Soft(158*Ms-N,39*Ms)*2990.*std::tanh(2.*std::sin(Tau*127.*N/Rate));
        });
    }
    return Out;
}

inline Pcm Decision(Event Cue)
{
    Pcm Out(2*Ms*(Cue==Event::Save ? 1420:Cue==Event::Radio ? 1840:2150));
    Button(Out,21,.22);
    if (Cue==Event::Save)
    {
        // Кнопка записи, короткий разгон привода и механическая остановка.
        Place(Out,49,1154,.23,[Head=Air{},Phase=0.](int N) mutable
        {
            Phase+=Tau*(137.+312.*Soft(N,222*Ms)-310.*Soft(N-887*Ms,245*Ms))/Rate;
            return Soft(N,37*Ms)*Soft(1154*Ms-N,97*Ms)*(1220.*std::sin(Phase)+
                2610.*Head.Band(Noise(N),.09,.47));
        });
        Button(Out,1243,.39);
    }
    else if (Cue==Event::Radio)
    {
        Static(Out,77,338,-.67,6510.);
        Static(Out,405,1186,-.65,1960.);
        Static(Out,1528,166,-.64,4790.);
        Button(Out,1664,-.45,.73);
    }
    else
    {
        // Отдельные головки слева и справа, после них единый контрольный дубль.
        Button(Out,153,-.69);Button(Out,313,.69);
        Static(Out,470,478,0.,2480.);
        for (int Ch:{0,1}) {Horn(Out,1200,Ch,false);Horn(Out,1490,Ch,true);}
        Button(Out,1930,.03,.76);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,int Offset=0)
{
    switch (Cue)
    {
    case Event::Air: case Event::Names: return Detail::News(Cue==Event::Names);
    case Event::Replay: return Detail::Recordings(0,true);
    case Event::Align: return Detail::Recordings(std::clamp(Offset,-6,6),false);
    case Event::Matched: case Event::Missed: return Detail::Check(Cue==Event::Matched);
    case Event::Save: case Event::Radio: case Event::Mix: return Detail::Decision(Cue);
    default: return {};
    }
}
}
