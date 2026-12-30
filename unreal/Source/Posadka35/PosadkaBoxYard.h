// Съезд с дороги 151 к боксам БПАН. MI_1, см в локальной системе въезда.
#pragma once
#include "PosadkaBoxRide.h"
#include "PosadkaFirstDeck.h"

namespace PosadkaBox
{
inline PosadkaStory::Handset::Mesh Fill(const Field& Land)
{
    using namespace PosadkaStory::Handset;
    Mesh M;
    constexpr unsigned W=66,H=114;
    for (int R=0;R<2;++R)
    {
        const auto Z=[&](double X,double Y)
        {
            const double Rise=Patch(R,X,Y);
            return Land.Level(R,X,Y)+.1*Rise-.44*(1.-Smooth(Rise/10.));
        };
        for (unsigned J=0;J<=H;++J) for (unsigned I=0;I<=W;++I)
        {
            const double X=Crest(R)+(int(I)-33)*.05,Y=(int(J)-57)*.05;
            const double D=Y-Lane(R)+.021*std::sin(X*3.);
            const double Track=std::exp(-72.*std::pow(std::abs(D)-.70,2.));
            const double Grit=std::sin(77.*X+34.*Y)*std::cos(66.*Y-11.*X);
            const double Damp=.55+.41*std::cos(1.6*X+3.*Y);
            const auto C=unsigned(42.+9.*Grit-16.*Track-15.*Damp);
            const auto N=PosadkaStory::FirstDeck::Detail::Unit(
                {Z(X-.02,Y)-Z(X+.02,Y),Z(X,Y-.02)-Z(X,Y+.02),4.});
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({100.*X,100.*Y,Z(X,Y)},N,
                {C*65536u+(C-4)*256u+C-7,float(.93-.31*Damp-.14*Track),0.f});
            if (I && J) M.Indices.insert(M.Indices.end(),{K-W-2,K-1,K,K-W-2,K,K-W-1});
        }
    }
    return M;
}

inline PosadkaStory::Handset::Mesh Markers(double Begin,double End)
{
    using namespace PosadkaStory::Handset;
    using PosadkaStory::FirstDeck::Detail::Shell;
    // Тяжёлые резиновые основания, полосы выгоревшей плёнки и полая вершина.
    Mesh M;
    constexpr Finish Base{0x0a0a09,.79f,0.f},Orange{0xa82505,.50f,0.f},
        Worn{0x761f09,.67f,0.f},White{0xb3b5ad,.31f,.16f};
    for (int I=0;I<4;++I)
    {
        const Point P{I<2 ? 0.:2460.,I%2 ? 246.:-246.,(I<2 ? Begin:End)-1.};
        Shell(M,P,Axis::Top,33.,33.,4.2,3.8,Base,5,.8);
        M.Part(P,Axis::Top,0,0,12,{{3.8,13.,-90.,Worn},{4.7,13.2,0.,Worn},{5.6,12.,13.,Worn},
            {16.,9.6,13.,Orange},{23.,8.,13.,White},{30.,6.4,13.,Orange},{37.,4.8,13.,White},
            {45.,3.,13.,Orange},{45.8,2.8,43.,Worn},{46.,2.55,79.,Orange},{46.,2.,90.,Orange},
            {45.6,1.7,154.,Worn},{40.,1.7,180.,Base},{39.,1.68,90.,Base}});
    }
    return M;
}
}
