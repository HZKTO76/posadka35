// №91. Палец следует за углом документа при отпускании и повторном нажатии.
#include "PosadkaDeskPose.h"
#include <cassert>
#include <cstdio>

namespace X=PosadkaDesk;
void Check(int Hz,int Stop,int Resume)
{
    X::Take V;
    V.Pick=3;
    V.Cut(X::Phase::Paper);
    double Progress=0.,Speed=0.,Maximum=0.,Jump=0.;
    int Exit=0;
    for (int I=-Hz;I<3*Hz;++I)
    {
        const bool Hold=(I>=0 && I<Stop) || I>=Resume;
        const double Prior=X::PaperAngle(V);
        V.Advance(1./Hz,0,Hold);
        Progress=std::clamp(Progress+(Hold ? 1.:-2.)/Hz,0.,1.);
        assert(std::abs(V.Turn-Progress)<1.e-6);
        const auto Page=X::Motion<X::Frame>(V,X::Document);
        const auto Ink=X::Motion<X::Frame>(V,X::Record);
        assert(Ink.Yaw==Page.Yaw && Page.Yaw>=0. && Page.Yaw<=180.);
        const auto P=X::UtugFinger(V,false),Goal=X::Attach(Page,{9.86,0.,.15});
        assert(std::hypot(P.X-Goal.X,P.Y-Goal.Y,P.Z-Goal.Z)<1.e-6);
        const double Rate=9.86*X::Rad*(Page.Yaw-Prior)*Hz;
        Maximum=std::max(Maximum,std::abs(Rate-Speed));
        if (I==Stop) Jump=std::abs(Rate-Speed);
        Speed=Rate;
        if (I<0) assert(!Page.Yaw);
        if (V.Now==X::Phase::Exit)
        {
            assert(Page.Yaw==180. && Progress+1.e-6>=1. && Hold);
            Exit=I+1;
            break;
        }
        assert(V.Now==X::Phase::Paper && Progress+1.e-6<1.);
    }
    assert(Exit);
#ifndef P35_PRE_STRIKE
    assert(Maximum<95. && Jump<95.);
#endif
    std::printf("%d,%d,%d,%d,%.4f,%.4f\n",Hz,Stop,Resume,Exit,Jump,Maximum);
}
int main()
{
    std::puts("hz,release_tick,resume_tick,exit_tick,release_delta_cm_s,peak_delta_cm_s");
    for (int Hz:{30,60,120})
        for (int Stop:{1,Hz/10,Hz/3,Hz/2,Hz*9/10,Hz-1})
            for (int Pause:{1,Hz/10,Hz/3,Hz}) Check(Hz,Stop,Stop+Pause);
}
