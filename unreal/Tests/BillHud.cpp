// №27. Отдельно выводит команды холста и такты звуков для того же дубля, что BillCast.
#include "BillReview.h"
#include "../Source/Posadka35/PosadkaBillDisplay.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace S=PosadkaBill;
void Check(const S::Take& N,float W,float H,int Frame=-1)
{
    int Labels=0;
    const auto Box=[&](char Code,float X,float Y,float Width,float Height,unsigned Color,const char* Words)
    {
        assert(Width>0 && Height>0 && X>=0 && Y>=0 && X+Width<=W && Y+Height<=H);
        if (N.Now==S::Phase::Bag) assert(Y+Height<=86);
        else assert(Y>=H-118);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,Height,Color,Words);
    };
    S::Display(N,W,H,[&](float X,float Y,float B,float D,unsigned C){Box('B',X,Y,B,D,C,"");},
        [&](const char* P,float X,float Y,float Size,float Limit,unsigned C)
        {
            const std::string_view Line=P;
            assert(!Line.empty() && Size>=22 && Line.find_first_of("\t\n")==Line.npos);
            if (N.Now==S::Phase::Fork && Labels==1)
                assert(Line.starts_with("2    Данк")==N.Trusted);
            if (N.Now==S::Phase::Shots && !Labels)
            {
                assert((Line=="E    Перехвати поручень!")==N.Window());
                if (!N.Caught && N.PressedAt>=0.)
                    assert(Line==(N.PressedAt<.5 ? "Слишком рано":"Слишком поздно"));
            }
            if (N.Now==S::Phase::Run && Labels<2) assert(X+Limit*.5f<W*.5f);
            Box('T',X-Limit*.5f,Y-Size*.5f,Limit,Size,C,P);
            ++Labels;
        });
    assert(Labels==(N.Now==S::Phase::Run ? 3:N.Now==S::Phase::Shots || N.Now==S::Phase::Jam ? 1:2));
}
}
int main(int argc,char** argv)
{
    using namespace BillReview;
    auto N=Start();
    if (argc>4) return 2;
    const bool Miss=argc==4;
    if (Miss && std::string_view(argv[3])!="--miss") return 2;
    const std::string_view Route=argc>=3 ? argv[2]:"2";
    if (Route!="1" && Route!="2") return 2;
    const int Door=Route=="1" ? 1:2;
    if (argc>=2 && std::string_view(argv[1])=="--frames")
    {
        for (int I=0;I<Ticks;I+=20) Check(At(I,Door,Miss),1280,720,I/20);
        return 0;
    }
    if (argc>=2 && std::string_view(argv[1])=="--audio")
    {
        std::printf("0 %d 0\n",int(S::Foley::Event::Entry));
        for (int I=0;I<Ticks;++I)
        {
            const auto Before=N;
            const auto Key=Keys(I,Door,Miss);
            N.Advance(1./120.,Key);
            if (const auto Cue=S::Cue(Before,N))
                std::printf("%d %d 0\n",I+(Key.Pick || Key.Act ? 0:1),int(*Cue));
        }
        assert(N.Ready() && N.Caught!=Miss && N.Choice==Door);
        return 0;
    }
    if (argc!=1) return 2;
    int Count=0;
    for (int Hz:{30,60,120}) for (int Path:{0,1,2,3,4})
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
            auto K=Keys(I,Path==3 ? 2:1);
            if (I==552 && (Path==1 || Path==4)) K.Act=false;
            if (I==636 && Path==4) K.Act=true;
            if (I==480 && Path==2) K.Act=true;
            K.Held=N.Now==S::Phase::Jam;
            N.Advance(1./Hz,K);
        }
        assert(N.Ready() && N.Caught==(Path==0 || Path==3));
    }
    std::printf("BillHud: %d layouts\n",Count);
}
