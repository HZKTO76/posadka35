// №15–16. Отдельные сигналы LR PCM16 48 кГц, без речи и музыкальных дорожек.
// Каждый пуск отсчитывается от события. Во время паузы и повторов фаза не копится.
#pragma once
#include "PosadkaCafeStart.h"
#include "PosadkaRowSound.h"

namespace PosadkaRiver
{
enum class Cue { Weak, Cable, Start, Locker, Keys, Warning, Ambush, Tap };

namespace RiverFoley
{
using namespace PosadkaCafe::WindowSound;
using PosadkaCafe::IgnitionNoise::Resonance;
using PosadkaRow::Venue::Metal;

inline void Contact(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,85,Side,[=](int N)
    {
        return Level*(Metal().Latch[N]+.36*Impulses::At(Metal().Sheet,N-538));
    });
}

// Стартер замедляется на каждом сжатии. У разряженной батареи соленоид
// отпускает и снова втягивается. После подключения слышен переход к холостым.
inline Pcm BusMotor(bool Ready)
{
    const int End=(Ready ? 2400:1200)*Ms;
    Pcm Out(2*End);
    Contact(Out,8,-.57,9400.);
    Contact(Out,61,-.54,6700.);
    if (!Ready)
        for (int T:{502,590,676,773,887,1040}) Contact(Out,T,-.46,7760.-T*3.);
    else Contact(Out,717,-.57,3600.);

    Resonance Case(95,.022),Floor(51,.047),Pipe(72,.043),Chatter(419,.008);
    Air Brushes,Wind;
    double Phase=0.,Teeth=0.,Gas=0.;
    int Stroke=0;
    for (int I=0;I<End;++I)
    {
        const int Age=I-650*Ms;
        const double Load=std::sin(Tau*Phase);
        const double Crank=Soft(I-61*Ms,110*Ms)*(1.-.21*Load);
        const double Run=Ready ? Soft(Age,264*Ms):0.;
        const double Rpm=Ready ? (1.-Run)*211.*Crank+
            Run*(979.-251.*Soft(Age-362*Ms,640*Ms)+11.*Load) :
            139.*Crank*Soft(492*Ms-I,347*Ms);
        Phase+=2.*Rpm/(60.*Rate);
        Teeth+=Tau*132.*Rpm/(60.*Rate);
        if (Teeth>=Tau) Teeth-=Tau;
        double Spark=0.,Compression=0.;
        if (Phase>=1. || (Ready && !Age))
        {
            Phase=Age==0 ? 0.:Phase-1.;
            const double Force=1.+.12*Noise(33210+Stroke++);
            Compression=Force*1240.;
            if (Ready && Age>=0)
            {
                Spark=Force*(5650.-1560.*Soft(Age,1056*Ms));
                Gas=Spark;
            }
        }
        const double White=Noise(I+31836);
        const double Ring=Brushes.Band(White,.12,.46);
        const double Starter=Soft(I-61*Ms,32*Ms)*Soft((Ready ? 733:481)*Ms-I,53*Ms)*
            (1.-.39*Load)*(1520.*std::sin(Teeth)+680.*std::sin(2.*Teeth)+2710.*Ring);
        const double Front=Starter+Case.Step(Compression+.61*Spark)+
            Chatter.Step(.35*Compression+.315*Spark);
        Gas*=.9964;
        const double Back=Pipe.Step(.79*Spark)+Floor.Step(.33*Spark)+
            Gas*Wind.Band(White,.004,.165)*1.52;
        const double Fade=Soft(End-1-I,(Ready ? 427:69)*Ms);
        Out[2*I]=Add(Out[2*I],Fade*(Front+.50*Back));
        Out[2*I+1]=Add(Out[2*I+1],Fade*(.67*Front+Back));
    }
    return Out;
}

// Гильза и пружина зажима, кабель скользит по кромке капота.
inline Pcm Lead()
{
    Pcm Out(2*480*Ms);
    Place(Out,3,320,-.41,[Wire=Air{}](int N) mutable
    {
        const double Tension=Soft(N,37*Ms)*Soft(320*Ms-N,141*Ms);
        return Wire.Band(Noise(N),.072,.33)*Tension*(3880.+1250.*std::sin(.0021*N));
    });
    Contact(Out,72,-.67,5720.);
    Contact(Out,302,.35,11800.);
    Place(Out,310,119,.38,[](int N)
    {
        return 7430.*Impulses::At(Metal().Steel,N)+4240.*Impulses::At(Metal().Sheet,N-1328);
    });
    return Out;
}

inline Pcm Compartment()
{
    Pcm Out(2*950*Ms);
    Contact(Out,14,-.33,6900.);
    Contact(Out,138,-.27,11500.);
    Place(Out,186,453,-.11,[Dust=Air{},Phase=0.](int N) mutable
    {
        const double Speed=Soft(N,155*Ms)*Soft(453*Ms-N,210*Ms);
        Phase+=Tau*(480.+1190.*Speed)/Rate;
        return Speed*(3370.*Dust.Band(Noise(N+3018),.035,.47)+1060.*std::sin(Phase));
    });
    Place(Out,604,304,.52,[](int N)
    {
        return 8890.*Impulses::At(Metal().Sheet,N)+3480.*Impulses::At(Metal().Sheet,N-1545)+
            2900.*std::sin(Tau*162.*N/Rate)*std::exp(-N/2360.);
    });
    return Out;
}

// Два коротких хлопка с разной стороны. Первое отражение от витрины,
// более глухой возврат от стены зала. За ними сыплются осколки.
inline Pcm Hall()
{
    Pcm Out(2*2100*Ms);
    for (int T:{14,487})
    {
        const double Side=T==14 ? -.82:.53;
        for (int Delay:{0,29,76,139})
        {
            const double Gain=Delay==0 ? 1.:Delay==29 ? .34:Delay==76 ? .21:.12;
            Place(Out,T+Delay,980,Delay==29 || Delay==139 ? -Side:Side,
                [T,Delay,Gain,Airflow=Air{},Room=Air{}](int N) mutable
            {
                const double W=Noise(N+T*311);
                const double Snap=Airflow.Band(W,.06,Delay ? .37:.88);
                const double Tail=Room.Band(W,.008,.127);
                return Gain*(16000.*Snap*std::exp(-N/472.)+11800.*Tail*std::exp(-N/7280.)+
                    6460.*std::sin(Tau*(84.+111.*std::exp(-N/474.))*N/Rate)*std::exp(-N/2070.));
            });
        }
    }
    for (int J=0;J<43;++J)
    {
        const int At=564+int(701.*(1.+Noise(J+174)));
        const double Speed=1.21+.46*Noise(J+662);
        const double Gain=(6500.-At*2.7)*(1.+.41*Noise(J+833));
        Place(Out,At,99,.63+.34*Noise(J+13),[=](int N)
        {
            return Gain*Impulses::At(Metal().Steel,int(N*Speed));
        });
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Cue Event)
{
    using namespace RiverFoley;
    switch (Event)
    {
    case Cue::Weak: return BusMotor(false);
    case Cue::Cable: return Lead();
    case Cue::Start: return BusMotor(true);
    case Cue::Locker: return Compartment();
    case Cue::Keys:
    {
        // Узнаваемая связка с громкой связи Бати (№14).
        Pcm Out(2*850*Ms);
        PosadkaRow::Venue::DoorAndKeys(Out,40,1.);
        return Out;
    }
    case Cue::Warning:
    {
        // Утюг хватает друга за рукав и дважды бьёт по металлической дверце.
        auto Out=PosadkaChapters::RoofReply(false);
        Out.resize(2*720*Ms);
        Place(Out,3,491,.94,[Sleeve=Air{}](int N) mutable
        {
            return 5370.*Sleeve.Band(Noise(N+3087),.028,.31)*Soft(N,26*Ms)*Soft(491*Ms-N,247*Ms);
        });
        return Out;
    }
    case Cue::Ambush: return Hall();
    case Cue::Tap:
    {
        // Свой стук по ячейке слева. Гаснет до второго нажатия даже
        // при самом коротком допустимом промежутке в 160 мс.
        Pcm Out(2*130*Ms);
        Place(Out,2,126,-.79,[](int N)
        {
            const double Palm=PosadkaRow::Venue::Car().Body[N];
            return .83*Palm*Soft(126*Ms-N,58*Ms)+3810.*Impulses::At(Metal().Sheet,N);
        });
        return Out;
    }
    }
    return {};
}
}
