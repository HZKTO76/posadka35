// №93. Подлёт к крыше, посадка, шаги и дверь. Эффекты без речи.
// Стерео PCM16 LR 48 кГц. Время в мс от начала очереди, шаги общие с позами.
#pragma once
#include "PosadkaRotorSound.h"
#include "PosadkaClashSound.h"
#include "PosadkaBendSound.h"
#include "PosadkaSpoolSound.h"

namespace PosadkaSummit::Foley
{
inline constexpr int SkidMs=4500,FirstMs=320,SecondMs=940,LockMs=1580,SlideMs=1800,StopMs=2700;

inline constexpr int SpanMs(int Id)
{
    switch (Id)
    {
    case 1:return 9000;
    case 2:case 3:case 5:case 7:return 6000;
    case 4:case 6:case 8:return 3000;
    default:return 0;
    }
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaBend::Foley::Detail::Strike;

// Возвращаем фон из №88 со скоростью 5,2 об/с. После посадки частота
// вращения за 6 с плавно падает до 57%. Меняем время всего источника,
// чтобы гармоники привода, лопастей и хвостового винта не разъехались.
inline Pcm Airfield(int Id)
{
    const int Length=SpanMs(Id)*Ms;
    if (!Length) return {};
    const bool Loop=Id==2 || Id==7;
    constexpr int Seam=121*Ms;
    const int Count=Length+(Loop ? Seam:0);
    if (Id==8) Id=6; // У обоих вариантов двери одинаковый фон.
    const auto Craft=PosadkaRotor::Foley::Detail::Bed(Count/Ms+20,Id*2.41,true,1.12);
    Pcm Out(Count*2);
    Air Left,Right,Roll;
    double Inlet[2]{},Frame=0.;
    constexpr int Step=6;
    double Last[2]{};
    for (int I=0;I<Count;I+=Step)
    {
        const int N=I-(Loop ? Seam:0);
        const auto Ease=[N](int At,int Width){return Soft(N-At*Ms,Width*Ms);};
        const double Inside=Id==1 ? Ease(2960,80)-Ease(5960,80):0.;
        const double Load=Id==1 ? .71+.38*Ease(0,2670):Id==3 ? 1.16-.54*Ease(SkidMs,1050):
            Id==4 ? 1.+.83*Ease(91,823)-.49*Ease(1458,1391):Id==5 ? .73-.48*Ease(33,5257):
            Id>5 ? .14:1.;
        const double Gust=Id==2 ? 1.+1.18*Ease(393,2134)-1.03*Ease(3198,2014):
            Id==4 ? 1.2+1.57*Ease(82,326)-1.7*Ease(627,1748):Id>=5 ? .48:1.;
        const double Breeze=Roll.Band(Noise(I+Id*91391),.00031,.006);
        const double Wind=(Id==7 ? .61:1.)*Gust*(1.-.94*Inside)*(.73+7.*std::abs(Breeze));
        const double Fade=Soft(I-3*Ms,24*Ms)*Soft(Count-I-3*Ms,34*Ms);
        const int Index=int(Frame);
        const double W=Frame-Index;
        const double L=Left.Band(Noise(I+Id*77201),.008,.274);
        const double R=Right.Band(Noise(472183-I),.009,.247);
        for (int Ch:{0,1})
        {
            const int J=2*Index+Ch;
            const double Motor=(1.-W)*Craft[J]+W*Craft[J+2];
            Inlet[Ch]+=.22*(Motor-Inlet[Ch]);
            const double Wash=Load*((1.-Inside)*Motor+.71*Inside*Inlet[Ch]);
            const double Value=Fade*(Wash+Wind*(Ch ? 842.*R:1324.*L));
            for (int K=0;K<Step;++K)
                Out[2*(I+K)+Ch]=MixPcm(0,Last[Ch]+(Value-Last[Ch])*K/Step);
            Last[Ch]=Value;
        }
        Frame+=Step*(Id==5 ? 1.-.43*Ease(0,6000):Id>5 ? .57:1.);
    }
    if (!Loop) return Out;

    // Цикл ожидания без разрыва. Хвост постепенно переходит в разгон перед
    // первым отсчётом. Вариант с нулём на границе давал провал раз в шесть секунд.
    for (int I=0;I<Seam;++I)
    {
        const double W=Soft(I-20*Ms,Seam-60*Ms);
        for (int Ch:{0,1})
        {
            const int J=2*(I+Length)+Ch;
            Out[J]=MixPcm(0,(1.-W)*Out[J]+W*Out[2*I+Ch]);
        }
    }
    Out.erase(Out.begin(),Out.begin()+Seam*2);
    return Out;
}

// Левая лыжа касается площадки чуть раньше правой. Башмак на шероховатом
// бетоне проскальзывает, следом отзываются дуга и замок ремня.
inline void Touch(Pcm& Out)
{
    for (int Side:{-1,1})
    {
        const int At=SkidMs+(Side>0 ? 57:0);
        Strike(Out,At,Side*.59,73.,Side<0 ? .54:.46,.124);
        Strike(Out,At+9,Side*.42,207.,.21,.072);
        Place(Out,At+7,452,Side*.58,[Dust=Air{},Rail=Air{},At](int I) mutable
        {
            const double Grain=Dust.Band(Noise(I+At*43),.049,.62);
            const double Base=Rail.Band(Noise(28198-I),.004,.055);
            return Soft(I,21*Ms)*Soft(452*Ms-I,414*Ms)*(1376.*Grain+2016.*Base);
        });
    }
    Strike(Out,5221,.36,728.,.18,.023);
    Strike(Out,5268,.33,321.,.09,.031);
    PosadkaOpenAir::Foley::Detail::Rustle(Out,5322,530,.38,.85);
}

inline void Run(Pcm& Out)
{
    for (int Who:{0,1})
    {
        const int Steps=Who ? 17:16,Start=Who ? 400:250;
        for (int I=0;I<Steps;++I)
        {
            const int At=Start+(5400*I+(Steps-1)/2)/(Steps-1);
            const double Side=(Who ? .51:-.59)+(I%2 ? -.057:.057);
            const double Gain=(Who ? .74:.91)*(I+1==Steps ? .73:I%2 ? .88:1.);
            PosadkaClash::Foley::Detail::Foot(Out,At,Side,Gain,false);
        }
    }
}

// Ответ из №91 в другом помещении. За ударом слышен низкий отклик полотна.
// Электрическая защёлка справа, затем ролики трогаются и упираются в стопор.
inline void Open(Pcm& Out,bool CodeUsed)
{
    if (CodeUsed)
    {
        // Проход по коду Ромы. Зуммер в правой стойке у считывателя.
        Place(Out,SecondMs,143,.59,[](int I)
        {
            const double Phase=Tau*1891.*I/Rate;
            return Soft(I,6*Ms)*Soft(143*Ms-I,29*Ms)*(1630.*std::sin(Phase)+312.*std::sin(2.*Phase));
        });
    }
    else
    {
        const auto Knock=PosadkaSpool::Foley::Knock(2);
        for (int At:{FirstMs,SecondMs})
        {
            const double Gain=At==FirstMs ? 1.:.83;
            for (int I=0;I<int(Knock.size());++I)
            {
                const int J=At*96+I;
                Out[J]=MixPcm(Out[J],Gain*Knock[I]);
            }
            Strike(Out,At+3,-.27,125.,.27*Gain,.054);
            Strike(Out,At+31,.43,343.,.098*Gain,.062);
        }
    }
    Strike(Out,LockMs,.57,811.,.29,.017);
    Strike(Out,LockMs+57,.51,197.,.24,.033);
    Strike(Out,SlideMs,.58,338.,.092,.026);
    // Две пары роликов слышны с разных сторон проёма.
    for (int Side:{-1,1})
        Place(Out,SlideMs,StopMs-SlideMs,.57*Side,[Bearing=Air{},Rough=Air{},Spin=0.,Side](int I) mutable
        {
            const double Speed=Soft(I,190*Ms)*Soft((StopMs-SlideMs)*Ms-I,221*Ms);
            Spin+=Tau*(21.+Side*.7)*Speed/Rate;
            const double Joint=std::max(0.,std::cos(Spin));
            const double Wobble=Bearing.Band(Noise(I+Side*611),.0008,.051);
            const double Rub=Rough.Band(Noise(I+16721*Side),.047,.39);
            return Speed*((.52+Joint*Joint)*(2041.*Wobble+1373.*Rub)+184.*std::sin(Spin*9.));
        });
    Strike(Out,StopMs,.73,87.,.36,.071);
    Strike(Out,StopMs+23,.69,412.,.17,.037);
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (Id==2 || Id==7)
    {
        if (Id==2)
        {
            static const auto Hover=Detail::Airfield(2);
            return Hover;
        }
        static const auto Roof=Detail::Airfield(7);
        return Roof;
    }
    auto Out=Detail::Airfield(Id);
    if (Id==3) Detail::Touch(Out);
    if (Id==4)
    {
        // При резком наборе высоты ремень натягивается, трещит кронштейн.
        Detail::Strike(Out,253,.37,118.,.28,.068);
        PosadkaOpenAir::Foley::Detail::Rustle(Out,261,438,.35,1.17);
    }
    if (Id==5) Detail::Run(Out);
    if (Id==6 || Id==8) Detail::Open(Out,Id==8);
    return Out;
}
}
