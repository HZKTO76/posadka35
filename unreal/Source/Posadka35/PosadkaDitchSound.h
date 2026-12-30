// №5 «Минус один». Локальный источник у машины Сани, без учёта расстояния.
// Стерео, 48 кГц, PCM16. Единственная фонограмма — мастер из проекта.
#pragma once
#include "PosadkaMaster.h"
#include "PosadkaDebtSound.h"

namespace PosadkaDitch
{
namespace RoadsideAudio
{
using PosadkaDebt::WorkshopAudio::Band;
using PosadkaFirst::FoleyDetail::Noise;
using PosadkaFirst::FoleyDetail::Soft;
using PosadkaFirst::FoleyDetail::Add;
using PosadkaFirst::FoleyDetail::Impulses;
using PosadkaFirst::FoleyDetail::Rate;
constexpr int Ms=Rate/1000,Loop=8*Rate,Overlap=120*Ms,Pull=4*Rate;

inline double Burst(int I,int At,int Rise,int Fall)
{
    const int Age=I-At*Ms;
    return Soft(Age+Rise*Ms,Rise*Ms)*Soft(Fall*Ms-Age,Fall*Ms);
}

struct Verge
{
    Band Air,Leaves[2];
    double Wind(int I)
    {
        const double Gust=.51+.44*Burst(I,1160,681,1298)+.73*Burst(I,4091,920,842)+
            .34*Burst(I,5890,512,880);
        return Gust*2650.*Air.Step(Noise(I+4250),.002,.029);
    }
    double Rustle(int I,int Channel)
    {
        const double Spray=.34+.56*Burst(I,939,550,850)+.29*Burst(I,2718,380,410)+
            .46*Burst(I,3723,477,838)+.54*Burst(I,6621,610,582);
        return Spray*615.*Leaves[Channel].Step(Noise(I+Channel*523670+24215),.073,.35);
    }
};

// Реле замыкает и отпускает с разным усилием. Вмятый лист медленно
// разгружается с коротким повторным щелчком у края багажника.
inline double Wreck(int I)
{
    static const Impulses Hit;
    const int Phase=(I+58*Ms)%(800*Ms);
    const int Off=Phase-369*Ms;
    const double Relay=2890.*Impulses::At(Hit.Latch,Phase)+914.*Impulses::At(Hit.Latch,Phase-308)+
        1760.*Impulses::At(Hit.Latch,Off)+482.*Impulses::At(Hit.Sheet,Off-57);
    const auto Fold=[&](int Age)
    {
        return Impulses::At(Hit.Sheet,Age*2/3)+.61*Impulses::At(Hit.Latch,Age-229)+
            .26*Impulses::At(Hit.Steel,Age-580)+.44*Impulses::At(Hit.Sheet,Age-1316);
    };
    return 2.35*Relay+2760.*Fold(I-508*Ms)+1430.*Fold(I-605*Ms)+3490.*Fold(I-3416*Ms)+
        1650.*Fold(I-5203*Ms)+2160.*Fold(I-7093*Ms);
}

struct Speaker
{
    Band Cone,Bass,Contact;
    double Step(int I,double Mid)
    {
        // Обрыв за 174 мс до двух сильных ударов баса исходной записи.
        // Короткий треск контакта с двух сторон паузы. Скорость не меняем.
        const int Age=I%(4*Rate)-2300*Ms;
        const double Lost=Soft(Age+180*Ms,6*Ms)*Soft(-Age,7*Ms);
        const double Crackle=Contact.Step(Noise(I+37182),.16,.68)*
            (2710.*Burst(Age,-178,3,11)+4380.*Burst(Age,-2,6,17));
        const double Panel=Bass.Step(Mid,.004,.022);
        const double Voice=.53*Cone.Step(Mid,.006,.36)+.67*Panel;
        // Повреждённый диффузор шуршит на большом ходе.
        const double Rub=Noise(I+1453)*.18*std::max(0.,std::abs(Panel)-1400.);
        return (Voice+Rub)*(1.-Lost)+Crackle;
    }
};
}

inline std::vector<int16_t> Beacon(const PosadkaSound::Master* Song)
{
    using namespace RoadsideAudio;
    std::vector<int16_t> Out(Loop*2),Source;
    if (Song && Song->Ready())
    {
        Source.resize(2*(Loop+Overlap));
        Song->OnTheBet(Source.data(),Loop+Overlap,7.66);
    }
    Verge Forest;
    Speaker Radio;
    for (int I=0;I<Loop+Overlap;++I)
    {
        double Centre=Forest.Wind(I)+Wreck(I);
        if (!Source.empty()) Centre+=Radio.Step(I,.5*(Source[2*I]+Source[2*I+1]));
        for (int C=0;C<2;++C)
        {
            const double V=Centre+Forest.Rustle(I,C);
            auto& Sample=Out[2*(I%Loop)+C];
            // Начало физически продолжает хвост петли, включая состояние фильтров.
            // За 120 мс плавно возвращаемся к началу записи.
            if (I<Loop) Sample=Add(0,V);
            else Sample=Add(Sample,(V-Sample)*Soft(Loop+Overlap-1-I,Overlap-1));
        }
    }
    return Out;
}

inline std::vector<int16_t> RescueAudio()
{
    using namespace RoadsideAudio;
    static const Impulses Hit;
    std::vector<int16_t> Out(Pull*2);
    Verge Forest;
    Band Denim,Thread,Gravel;
    for (int I=0;I<Pull;++I)
    {
        const double Air=Forest.Wind(I);
        const double Gate=Soft(I,74*Ms)*Soft(Pull-1-I,280*Ms);
        // Первый рывок и натяжение ленты. Волокна начинают рваться по краю.
        const double Tug=4660.*Impulses::At(Hit.Latch,I-334*Ms)+
            2030.*Impulses::At(Hit.Sheet,I-368*Ms);
        const double Belt=Thread.Step(Noise(I+89601),.17,.73)*
            (1440.*Burst(I,528,216,189)+2600.*Burst(I,1362,405,294)+4700.*Burst(I,1822,27,181));
        // Точный кадр подсказки — 1,800 с. Пряжка отскакивает от порога.
        const int Age=I-1800*Ms;
        const double Snap=13800.*Impulses::At(Hit.Latch,Age)+6030.*Impulses::At(Hit.Sheet,Age-121)+
            4350.*Impulses::At(Hit.Steel,Age-96*Ms)+2360.*Impulses::At(Hit.Steel,Age-173*Ms);
        // Ткань по сиденью, ботинок цепляет порог, вес переходит на щебень.
        const double Coat=Denim.Step(Noise(I+404522),.008,.112)*
            (2160.*Burst(I,734,515,326)+4860.*Burst(I,2422,435,590)+3390.*Burst(I,3273,388,428));
        const double Heel=4020.*Impulses::At(Hit.Sheet,I-2582*Ms)+3760.*Impulses::At(Hit.Latch,I-2961*Ms);
        const double Stones=Gravel.Step(Noise(I+562340),.022,.42)*
            (1920.*Burst(I,3019,66,362)+2470.*Burst(I,3488,105,345))*(.75+.62*Noise(I/81+60310));
        const double Common=Air+Tug+Belt+Snap+Coat+Heel+Stones;
        for (int C=0;C<2;++C) Out[2*I+C]=Add(0,Gate*(Common+Forest.Rustle(I,C)));
    }
    return Out;
}
}
