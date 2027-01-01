// №92. Запуск из unreal без UE. ./BendSound > bend-sound.csv
#include "../Source/Posadka35/PosadkaBendSound.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using Audio=std::vector<int16_t>;
double Rms(const Audio& A,int Ch,int Start,int End)
{
    double Sum=0.;
    for (int I=Start*48;I<End*48;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48.*(End-Start)));
}
}

int main()
{
    using PosadkaBend::Foley::Sound;
    static_assert(PosadkaCafe::WindowSound::Rate==48000);
    constexpr int Length[]={0,1250,1100,450,1200,650,1200};
    for (int I:{std::numeric_limits<int>::min(),-1,0,7,42,std::numeric_limits<int>::max()})
        assert(Sound(I).empty());
    std::puts("cue,ms,peak_pcm,rms_l,rms_r,different_frames");
    for (int I=1;I<=6;++I)
    {
        const auto A=Sound(I);
        const int Span=Length[I],Frames=48*Span;
        assert(A.size()==size_t(2*Frames) && A==Sound(I));
        for (int J=1;J<I;++J) if (Span==Length[J]) assert(A!=Sound(J));
        int Peak=0,Different=0;
        for (int S:A) Peak=std::max(Peak,std::abs(S));
        for (int K=0;K<Frames;++K) Different+=A[2*K]!=A[2*K+1];
        const double L=Rms(A,0,0,Span),R=Rms(A,1,0,Span);
        std::printf("%d,%d,%d,%.2f,%.2f,%d\n",I,Span,Peak,L,R,Different);
        assert(Peak>1400 && Peak<23000 && L>110. && R>110. && Different>Frames/4);
        for (int Ch:{0,1})
        {
            assert(!Rms(A,Ch,0,4) && !Rms(A,Ch,Span-4,Span));
            assert(Rms(A,Ch,0,5)<20. && Rms(A,Ch,Span-12,Span)<100.);
            if (I==6) assert(!Rms(A,Ch,800,1200));
        }
        if (I==1) assert(Rms(A,1,760,1030)>1.35*Rms(A,1,100,305));
        if (I==2) assert(Rms(A,1,590,780)>300.);
        if (I==3) assert(L>R && !Rms(A,0,402,450));
        if (I==4) assert(Rms(A,1,761,969)>210.);
        if (I==5) assert(Rms(A,1,317,392)>Rms(A,1,505,620));
        if (I==6) assert(L>R);
    }
}
