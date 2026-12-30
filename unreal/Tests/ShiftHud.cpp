// №26. Отдельно выводит команды холста и такты звуков для того же дубля, что ShiftCast.
#include "ShiftReview.h"
#include "../Source/Posadka35/PosadkaShiftDisplay.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace S=PosadkaShift;
void Check(const S::Take& N,float W,float H,int Frame=-1)
{
    int Labels=0;
    const auto Box=[&](char Code,float X,float Y,float Width,float Height,unsigned Color,const char* Words)
    {
        assert(Width>0 && Height>0 && X>=0 && Y>=0 && X+Width<=W && Y+Height<=H);
        if (N.Now==S::Phase::Inspect || N.Now==S::Phase::Address) assert(Y>=H-88);
        if (N.Now==S::Phase::Search) assert(Y>=H-116);
        if (N.Now==S::Phase::Slide) assert(Y>=H-104);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,Height,Color,Words);
    };
    S::Display(N,W,H,[&](float X,float Y,float B,float D,unsigned C){Box('B',X,Y,B,D,C,"");},
        [&](const char* P,float X,float Y,float Size,float Limit,unsigned C)
        {
            const std::string_view Line=P;
            assert(!Line.empty() && Size>=23 && Line.find_first_of("\t\n")==Line.npos);
            if (N.Now==S::Phase::Decide && Labels==2)
                assert(Line.starts_with("3    Показать")==N.Trusted);
            if (N.Now==S::Phase::Slide && !Labels) assert((Line=="E    Лови!")==N.Window());
            Box('T',X-Limit*.5f,Y-Size*.5f,Limit,Size,C,P);
            ++Labels;
        });
    assert(Labels==(N.Now==S::Phase::Search || N.Now==S::Phase::Decide ? 3:2));
}
}
int main(int argc,char** argv)
{
    using namespace ShiftReview;
    auto N=Start();
    if (argc==2 && std::string_view(argv[1])=="--frames")
    {
        for (int I=0;I<Ticks;I+=15) Check(At(I),1280,720,I/15);
        return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--audio")
    {
        std::printf("0 %d 0\n",int(S::Foley::Event::Service));
        for (int I=0;I<Ticks;++I)
        {
            const auto Before=N;
            const auto Key=Keys(I);
            N.Advance(1./120.,Key);
            if (const auto Cue=S::Cue(Before,N))
                std::printf("%d %d 0\n",I+(Key.Step || Key.Pick || Key.Act ? 0:1),int(*Cue));
        }
        assert(N.Ready() && N.Clean());
        return 0;
    }
    if (argc!=1) return 2;
    int Count=0;
    for (int Hz:{30,60,120}) for (int Path:{0,1,2,3})
    {
        N=Start();
        N.Trusted=Path==3;
        N.Hurt=Path>=2;
        for (int I=0;I<Ticks;I+=120/Hz)
        {
            for (auto Dim:{std::pair{1280,960}, {1280,720}, {1720,720}, {2560,720}})
            {
                Check(N,float(Dim.first),float(Dim.second));
                ++Count;
            }
            auto K=Keys(I);
            if (I==792 && Path==1) K.Act=false;
            if (I==720 && Path==2) K.Act=true;
            if (I==1620) K.Pick=Path==3 ? 3:Path==1 ? 2:1;
            N.Advance(1./Hz,K);
        }
        assert(N.Ready() && N.Clean()==(Path==0 || Path==3));
    }
    std::printf("ShiftHud: %d layouts\n",Count);
}
