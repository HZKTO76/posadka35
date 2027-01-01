// №85 и №90. Царёв слышит бой одних и тех же часов в доме Гоши и по телефону.
#pragma once
#include "PosadkaWharfSound.h"

namespace PosadkaPenthouse::Chime
{
using namespace PosadkaWharf::Foley::Detail;
inline constexpr int ScanMs=3000,Chimes[]={300,750,1650};
// Латунный колокол часов. Две близкие частоты дают медленное биение,
// высокий призвук и щелчок молотка уходят сразу после удара.
// Задержавшийся третий удар отличает эти часы от звонка на перроне.
inline Pcm ClockBell()
{
    Pcm Out(96*ScanMs);
    for (int At:Chimes)
    {
        const double Power=At==Chimes[1] ? .78:At==Chimes[2] ? 1.06:1.;
        Place(Out,At,1230,.43,[=,Line=Air{},Hammer=Air{}](int I) mutable
        {
            const double T=double(I)/Rate;
            const double Body=std::sin(Tau*842.*T)+.36*std::sin(Tau*846.*T);
            const double Edge=std::sin(Tau*1913.*T)+.35*std::sin(Tau*3331.*T);
            const double Strike=Hammer.Band(Noise(At*Ms+I),.09,.78);
            const double Metal=3850.*Body*std::exp(-3.8*T)+1850.*Edge*std::exp(-12.*T);
            return Power*Line.Band(Metal+3700.*Strike*std::exp(-126.*T),.043,.37);
        });
    }
    return Out;
}

// В звонке и в выбранном фрагменте звучит одна и та же запись часов.
// Повтор фрагмента не меняет ни ударов, ни шума линии.
inline const Pcm& Bell()
{
    static const Pcm Clock=ClockBell();
    return Clock;
}
inline void AddAt(Pcm& Out,int At,const Pcm& Layer,double Gain=1.)
{
    const auto Offset=size_t(96)*At;
    if (Offset+Layer.size()>Out.size()) return;
    for (size_t I=0;I<Layer.size();++I) Out[Offset+I]=MixPcm(Out[Offset+I],Gain*Layer[I]);
}
}
