// №51. Звук жеста без музыки и речи. Необязательный файл для сверки с Blender.
#include "PosadkaStudioSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>

int main(int argc,char** argv)
{
    using namespace PosadkaStudio;
    if (argc>2) return 2;
    std::puts("source,samples_per_channel,peak,frame30,frame60,frame120");
    for (bool Friend:{false,true})
    {
        const auto Cue=Foley::Transfer(Friend);
        assert(Cue.size()==2600*96 && Cue==Foley::Transfer(Friend));
        int Peak=0;
        for (int I=0;I<int(Cue.size());++I)
        {
            if (I<200*96 || I>=2370*96) assert(!Cue[I]);
            Peak=std::max(Peak,std::abs(int(Cue[I])));
        }
        assert(Peak>2000 && Peak<16384);
        const auto Energy=[&](bool Right,int Start,int End)
        {
            double Power=0.;
            for (int I=96*Start+int(Right);I<96*End;I+=2) Power+=double(Cue[I])*Cue[I];
            return Power;
        };
        assert(Energy(!Friend,210,634)>1.5*Energy(Friend,210,634));
        assert(Energy(Friend,1190,1320)>1.5*Energy(!Friend,1190,1320));
        assert(Energy(false,1890,1950)+Energy(true,1890,1950)>1.e8);
        std::printf("%d,%zu,%d",int(Friend),Cue.size()/2,Peak);
        for (int Hz:{30,60,120})
        {
            Take V;
            V.Friend=Friend;V.Cut(Phase::Desk);
            int Starts=0,At=-1;
            for (int I=1;I<=Hz*26/10;++I)
            {
                const bool Was=V.Handling();
                V.Advance(1./Hz,0,false,I==1);
                if (V.Handling() && !Was) {++Starts;At=I;}
            }
            assert(Starts==1 && At==int(std::ceil(.12*Hz)) && !V.Handling());
            std::printf(",%d",At);
        }
        std::puts("");
        if (argc==2 && Friend)
        {
            std::ofstream Out(argv[1],std::ios::binary);
            Out.write(reinterpret_cast<const char*>(Cue.data()),std::streamsize(Cue.size()*sizeof(int16_t)));
            assert(Out);
        }
    }
}
