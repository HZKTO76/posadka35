// №93. Два всплеска под мостом. Геометрия не требует Niagara и смены материалов.
#pragma once
#include "PosadkaCrossBridge.h"
#include "PosadkaWaveStage.h"

namespace PosadkaWave
{
inline PosadkaStory::Handset::Mesh Foam(int I)
{
    using namespace PosadkaCross::Bridge::Detail;
    PosadkaStory::Handset::Mesh M;
    const bool U=I>=Layers;
    Noise G{unsigned(176419+313*I)};
    const double Phase=U ? 2.31:.63;
    const Finish Mist{0xc3e1e9,.21f,.008f},Light{0x688996,.15f,.016f},Deep{0x173848,.095f,.021f};
    const auto Tint=[&](double,double V)
    {
        return Shade(V>.72 ? Mist:V>.41 ? Light:Deep,.63+.43*G.Next());
    };
    if (I%Layers==Crown)
    {
        // Прозрачные промежутки в веере. Каждое перо имеет свой вылет
        // и неодинаковую высоту краёв. Самый верх разбивается на капли.
        for (int J=0;J<31;++J)
        {
            const double Base=J*2.*Pi/31.+Phase,Arc=.093+.26*G.Next();
            const double H=26.+47.*G.Next(),R=9.+26.*G.Next(),Fold=G.Next()*2.*Pi;
            Drapery(M,8,8,[&](double K,double V)
            {
                const double A=Base+Arc*(K+.3*V);
                const double L=R+V*(9.+31.*V)+2.1*std::cos(22.*A+V)+
                    V*(1.7*std::sin(79.*A+Fold-7.*V)+1.3*std::cos(87.*A+Fold+12.*V));
                const double Lip=.79+.12*std::cos(38.*A+Fold)+.17*std::cos(91.*A+Fold);
                return PosadkaStory::Handset::Point{L*std::cos(A),L*std::sin(A),-12.+H*Lip*V};
            },Tint);
        }
        for (int J=0;J<422;++J)
        {
            const double A=G.Next()*2.*Pi,L=34.+94.*G.Next();
            const double X=L*std::cos(A),Y=L*std::sin(A),H=14.+G.Next()*108.;
            const double R=.18+.96*G.Next();
            Tube(M,Shade(Mist,.48+.51*G.Next()),R,5,0.,
                {{X,Y,H},{X+R*std::cos(A),Y+R*std::sin(A),H+R*(1.6+G.Next()*2.5)}});
        }
        return M;
    }
    const bool Wake=I%Layers==Trail;
    // Обрывки гребней с просветами для основной поверхности реки.
    for (int J=0;J<(Wake ? 14:29);++J)
    {
        const double Base=2.*Pi*G.Next(),Arc=.33+.84*G.Next();
        const double Radius=(Wake ? 23.:36.)+(Wake ? 48.:68.)*G.Next(),H=6.+5.*G.Next();
        const double Width=4.+G.Next()*6.;
        Drapery(M,12,4,[&](double K,double V)
        {
            const double A=Base+K*Arc;
            const double R=Radius+Width*V+1.63*std::cos(A*17.+Phase)+2.2*std::sin(A*4.);
            const double Ridge=std::sin(Pi*V)*std::sin(Pi*K);
            return PosadkaStory::Handset::Point{R*std::cos(A),R*std::sin(A),H*Ridge*(1.+.21*std::sin(A*41.))-2.94};
        },[&](double K,double V)
        {
            return Tint(K,.11+.77*std::sin(Pi*V)*G.Next());
        });
    }
    return M;
}
}
