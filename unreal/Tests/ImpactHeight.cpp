// Испытания измерителя. Высоты в метрах относительно кузова.
#include "../Source/Posadka35/PosadkaImpactHeight.h"
#include "../Source/Posadka35/PosadkaImpactContacts.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <iostream>
#include <limits>
#include <stdexcept>

static void Check(bool Ok,const char* Reason)
{
    if (!Ok) throw std::runtime_error(Reason);
}

int main()
{
    using namespace PosadkaImpact;
    const double Nan=std::numeric_limits<double>::quiet_NaN();
    int Runs=0,Peak=0;
    double Error=0.;
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const auto Car=PosadkaLineup::Layout(I);
        const int Profile=PosadkaPanels::Profile(I,PosadkaLineup::Cars[I].Base);
        const double Min=(Car.CenterZ-Car.Extent.Z)*.01;
        const double Max=std::max((Car.CenterZ+Car.Extent.Z)*.01,PosadkaPanels::Cut[Profile].Roof);
        for (double Span:{.018,.055,.18,.40,.95,1.65})
            for (double F:{0.,.02,.25,.70,.85,1.})
                for (double Origin:{0.,.01,.33,.50,.96,1.})
                {
                    const double Low=Min+F*std::max(0.,Max-Min-Span),High=std::min(Max,Low+Span);
                    int Count=0;
                    const auto B=Measure(std::lerp(Low,High,Origin),Min,Max,[&](double Z)
                    {
                        ++Count;
                        return Z>=Low && Z<=High;
                    });
                    Peak=std::max(Peak,Count);
                    ++Runs;
                    if (Low==Min && High==Max) Check(!B.Half,"wall");
                    else
                    {
                        Check(B.Half>0.,"miss");
                        Error=std::max({Error,std::abs(B.Centre-B.Half-Low),std::abs(B.Centre+B.Half-High)});
                    }
                }
    }
    Check(Error<.0008 && Peak<=31,"precision/budget");
    const auto Rail=[](double Z){return (Z>.32 && Z<.50) || (Z>.70 && Z<.88);};
    for (double H:{.317,.41,.502,.70,.80,.88})
    {
        const auto B=Measure(H,.24,1.6,Rail);
        Check(std::abs(B.Half-.09)<.001 && std::abs(B.Centre-(H<.6 ? .41:.79))<.001,"separate edges");
    }
    for (double X:{Nan,-.01,3.5,.61})
        Check(!Measure(X,.24,1.6,Rail).Half,"unconfirmed height");
    Check(!Measure(.35,.8,.4,Rail).Half && !Measure(.35,.1,Nan,Rail).Half,"bad bounds");
    History H;
    const PosadkaSoft::Vec Low{.80,.41,-.42},High{.80,.79,-.42},In{-1.,0.,0.};
    Check(!H.Accept(7,Low,In,7.,Nan) && !H.Accept(7,Low,In,7.,-.09),"bad size");
    Check(H.Accept(7,Low,In,7.,.09) && H.Accept(7,High,In,7.,.09),"stacked rails");
    Check(!H.Accept(7,{.8,.44,-.42},In,7.,.09) && !H.Accept(7,High,In,7.,.09),"duplicates");
    H.Step(.09);
    Check(H.Accept(7,Low,In,7.,.09),"expiry");
    std::cout<<"ImpactHeight cases="<<Runs<<" max_edge_mm="<<Error*1000.<<" max_queries="<<Peak<<'\n';
}
