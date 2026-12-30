// №28. Отдельно выводит команды холста и такты звуков для того же дубля, что DawnCast.
#include "DawnReview.h"
#include "../Source/Posadka35/PosadkaDawnDisplay.h"
#include "../Source/Posadka35/PosadkaDawnCues.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace S=PosadkaDawn;
void Check(const S::Take& N,float W,float H,int Frame=-1)
{
    int Labels=0;
    const auto Box=[&](char Code,float X,float Y,float Width,float Height,unsigned Color,const char* Words)
    {
        assert(Width>0 && Height>0 && X>=0 && Y>=0 && X+Width<=W && Y+Height<=H);
        assert(Y>=H-124);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,Height,Color,Words);
    };
    S::Display(N,W,H,[&](float X,float Y,float B,float D,unsigned C){Box('B',X,Y,B,D,C,"");},
        [&](const char* P,float X,float Y,float Size,float Limit,unsigned C)
        {
            const std::string_view Line=P;
            assert(!Line.empty() && Size>=22 && Line.find_first_of("\t\n")==Line.npos);
            if (N.Now==S::Phase::Count)
                assert(Line.starts_with("E ")==(!N.Missed && !N.Duet()));
            if (N.Ready() && !Labels) assert(Line.starts_with("Царёв")==N.Duet());
            Box('T',X-Limit*.5f,Y-Size*.5f,Limit,Size,C,P);
            ++Labels;
        });
    assert(Labels==(N.Now==S::Phase::Count ? 1:2));
}
}
int main(int argc,char** argv)
{
    using namespace DawnReview;
    if (argc==3)
    {
        const std::string_view Cmd=argv[1],Route=argv[2];
        if (Route.size()!=1 || Route[0]<'1' || Route[0]>'4' || (Cmd!="--audio" && Cmd!="--frames")) return 2;
        auto N=Start(Route[0]-'0');
        if (Cmd=="--audio") std::printf("0 %d 0\n",int(S::Foley::Event::Knock));
        for (int I=0;I<Ticks;++I)
        {
            const auto From=N.Trip.Now;
            if (Cmd=="--frames" && !(I%20)) Check(N.Trip,1280,720,I/20);
            Next(N,I,120);
            if (Cmd=="--audio" && From!=N.Trip.Now)
                if (const auto Cue=S::Cue(N.Trip))
                    std::printf("%d %d 0\n",I+(From==S::Phase::Ask ? 0:1),int(*Cue));
        }
        assert(N.Trip.Ready() && N.Trip.Duet());
        return 0;
    }
    if (argc!=1) return 2;
    int Count=0;
    for (int Hz:{30,60,120}) for (int Path:{1,2,3,4}) for (int Outcome:{0,1,2})
    {
        auto N=Start(Path);
        for (int I=0;I<Ticks;I+=120/Hz)
        {
            for (auto Dim:{std::pair{1280,960}, {1280,720}, {1720,720}, {2560,720}})
            {
                Check(N.Trip,float(Dim.first),float(Dim.second));
                ++Count;
            }
            Next(N,I,Hz,Outcome);
        }
        assert(N.Trip.Ready() && N.Trip.Duet()==(Outcome==0) && N.Trip.Silent==(Outcome==2));
    }
    std::printf("DawnHud: %d layouts\n",Count);
}
