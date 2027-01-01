// №93. У ступеней башни, от выпуска диска до перехода к эпилогу.
// Три самостоятельные очереди стерео PCM16 LR 48 кГц, без речи и музыки.
#pragma once
#include "PosadkaCrossSound.h"

namespace PosadkaStairs::Foley
{
inline constexpr int DiscMs=884,FirstMs=4600,ReplyMs=5350,SecondMs=6200;
inline constexpr int SpanMs(int Id){return Id>=24 && Id<=26 ? 9000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaTerms::Foley::Detail::Cloth;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaClash::Foley::Detail::Foot;

// Фон с первого общего плана. После выстрела ухо различает только
// приглушённый низ со стороны дороги. К концу возвращается шорох шин.
inline void Street(Pcm& Out,bool Alone)
{
    const int Last=(Alone ? FirstMs:SecondMs)*Ms;
    double Low[2]{};
    for (int I=0;I<int(Out.size()/2);++I)
    {
        const double Hush=Soft(I-FirstMs*Ms,17*Ms)*(1.-.77*Soft(I-Last-1310*Ms,1850*Ms));
        for (int Ch:{0,1})
        {
            auto& V=Out[2*I+Ch];
            Low[Ch]+=.031*(V-Low[Ch]);
            V=Add(0,V*(1.-Hush)+.17*Hush*Low[Ch]);
        }
    }
}

inline void Approach(Pcm& Out,int Id)
{
    // Рука выпускает диск на 400 мс. На плите сперва отзывается
    // тонкая крышка, затем корпус переваливается на другое ребро.
    Cloth(Out,179,357,.31,.48);
    Strike(Out,DiscMs,.27,338.,.43,.036);
    Strike(Out,DiscMs+3,.27,1567.,.24,.018);
    Strike(Out,DiscMs+116,.29,513.,.27,.023);
    Strike(Out,DiscMs+132,.31,1173.,.13,.011);
    Strike(Out,DiscMs+153,.33,299.,.11,.012);

    if (Id==25)
    {
        Cloth(Out,490,977,-.65,.84);
        Foot(Out,1431,-.66,.39,true);
    }
    else
    {
        Cloth(Out,1661,473,-.37,.57);
        Foot(Out,2330,-.47,.78,true);
        Foot(Out,3000,-.36,.73,true);
        Foot(Out,3670,-.43,.62,true);
    }
    for (int K=0;K<4;++K)
        Foot(Out,1620+680*K,K%2 ? .39:.53,K==3 ? .68:.89,true);

    // Шорох двух поднятых рукавов при сдаче. В остальных дублях
    // слышен короткий металлический щелчок под полой куртки.
    Cloth(Out,3180,868,.46,Id==24 ? .94:.57);
    if (Id==24) Cloth(Out,3421,763,-.55,.86);
    else
    {
        Strike(Out,3479,.58,681.,.17,.013);
        Strike(Out,3511,.58,908.,.084,.009);
    }
}

// С одной исходной волны берём прямой звук и запаздывающие отражения.
// Близкие стёкла дают короткий яркий хлопок, у дальних стен понижаются
// и уровень, и частота среза. Ответ Утюга приходит слева и ближе.
inline void Report(Pcm& Out,int At)
{
    const bool Near=At==ReplyMs;
    constexpr int Length=420;
    Pcm Wave(Length*Ms*2);
    PosadkaTerms::Foley::Detail::Burst(Wave,0,0.,Near ? .99:.94,Near ? .89:At==FirstMs ? 1.:.978);
    const auto Path=[&](int Delay,double Side,double Volume,double Filter)
    {
        Place(Out,At+Delay,Length,Side,[&Wave,Volume,Filter,Low=0.](int I) mutable
        {
            Low+=Filter*(Wave[I*2]-Low);
            return Volume*Low;
        });
    };
    Path(0,Near ? -.59:.33,1.,1.);
    Path(Near ? 21:13,-.72,.39,.67);
    Path(Near ? 34:41,.81,.31,.46);
    Path(Near ? 77:86,-.43,.23,.29);
    Path(157,.59,.157,.16);
    Path(219,-.91,.126,.102);
    Path(304,.83,.092,.063);
    Path(441,-.52,.067,.034);
    Path(584,.71,.041,.021);
}

// Колени, плечо, скольжение ткани по камню. При падении оружия
// на плиту корпус и скоба касаются поверхности с небольшим разрывом.
inline void Fall(Pcm& Out,int At,double Pan,bool Armed)
{
    Cloth(Out,At+102,493,Pan,.75);
    if (Armed)
    {
        Strike(Out,At+690,Pan,369.,.39,.048);
        Strike(Out,At+697,Pan,1037.,.21,.027);
        Strike(Out,At+769,Pan,773.,.13,.012);
    }
    // Отметки контакта по сетке. Утюг позже касается коленом,
    // но между первым касанием и плечом у него всего 130 мс.
    const int Knee=At==FirstMs ? 5400:7070,Shoulder=At==FirstMs ? 5680:7200;
    Strike(Out,Knee,Pan,92.,.42,.053);
    Strike(Out,Knee+49,Pan,141.,.19,.036);
    Cloth(Out,Knee,534,Pan,.62);
    Strike(Out,Shoulder,Pan,61.,.49,.076);
    Strike(Out,Shoulder+47,Pan,119.,.16,.041);
    Cloth(Out,Shoulder,632,Pan,.89);
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    static_assert(PosadkaCross::Foley::SpanMs(16)==SpanMs(24));
    auto Out=PosadkaCross::Foley::Detail::Outside(16);
    Detail::Street(Out,Id==25);
    Detail::Approach(Out,Id);
    Detail::Report(Out,FirstMs);
    Detail::Fall(Out,FirstMs,.48,Id!=24);
    if (Id==26) Detail::Report(Out,ReplyMs);
    if (Id!=25)
    {
        Detail::Report(Out,SecondMs);
        Detail::Fall(Out,SecondMs,-.51,Id==26);
    }
    return Out;
}
}
