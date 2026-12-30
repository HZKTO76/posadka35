// c++ -std=c++20 -O2 Tests/HoodEdgeReach.cpp -o HoodEdgeReach
// Finite upright post just outside the primary strip. Distances in metres.
#include "../Source/Posadka35/PosadkaHoodFace.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaPanels;
using PosadkaSoft::Vec;

int Check(double Centre,int Side,double Width,int Mode)
{
    const double End=Centre+Side*.345;
    const double Target=End+Side*(Mode==1 ? .005:.04);
    const double Y=.87;
    int Rays=0;
    HoodFace Face{};
    Face.Normal={1.,0.,0.};
    Face.Covered=[&](Vec P,double Depth)
    {
        if (++Rays>28 || P.Y!=Y || std::abs(P.X)>1.e-10 || Depth<0. || Depth>.09)
            throw std::runtime_error("probe outside the real face");
        return Mode!=2 && std::abs(-P.Z-Target)<=Width*.5;
    };
    HoodFootprint Strip;
    for (int J=0;J<24;++J) Strip.Consider(Face,{-.045,Y,-(Centre+(J-11.5)*.03)});
    // The main strip is continuous. These actual points require longer probes.
    for (int J:{-1,1}) Strip.Consider(Face,{Mode==3 ? -.095:-.08,Y,-(Centre+J*.385)});
    Vec Hit{};
    const bool Found=Strip.Find(Face,Hit);
    if (Found!=(Mode<2)) throw std::runtime_error("miss or false contact");
    if (Found && std::abs(-Hit.Z-(Mode==1 ? End:Target))>1.e-10) throw std::runtime_error("changed lever");
    if (Mode==1 && Rays>24) throw std::runtime_error("retried a hit");
    if (Rays>26) throw std::runtime_error("more than two outside probes");
    return Rays;
}
}

int main()
{
    std::cout<<"centre_m,side,width_m,case,rays\n";
    for (double Centre:{-1.,0.,1.}) for (int Side:{-1,1}) for (double Width:{.04,.06})
    {
        const char* Names[]={"outer","primary","empty","too_deep"};
        for (int Mode=0;Mode<4;++Mode)
        {
            const int Rays=Check(Centre,Side,Width,Mode);
            std::cout<<Centre<<','<<Side<<','<<Width<<','<<Names[Mode]<<','<<Rays<<'\n';
        }
    }
}
