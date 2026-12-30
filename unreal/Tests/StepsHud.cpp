// №29. Отдельно выводит команды холста и такты звуков для того же дубля, что StepsCast.
#include "StepsReview.h"
#include "../Source/Posadka35/PosadkaStepsDisplay.h"
#include "../Source/Posadka35/PosadkaStepsCues.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace S=PosadkaSteps;
void Check(const S::Take& N,float W,float H,int Frame=-1)
{
    int Labels=0;
    const auto Box=[&](char Code,float X,float Y,float Width,float Height,unsigned Color,const char* Words)
    {
        assert(Width>0 && Height>0 && X>=0 && Y>=0 && X+Width<=W && Y+Height<=H);
        assert(Y>=H-134);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,Height,Color,Words);
    };
    S::Display(N,W,H,[&](float X,float Y,float B,float D,unsigned C){Box('B',X,Y,B,D,C,"");},
        [&](const char* P,float X,float Y,float Size,float Limit,unsigned C)
        {
            const std::string_view Line=P;
            assert(!Line.empty() && Size>=22 && Line.find_first_of("\t\n")==Line.npos);
            if (!Labels && N.Now==S::Phase::Wait)
                assert(Line.starts_with(N.Left() ? "A ":"D ")==(N.Braced || N.T>=N.Open()-1.e-7));
            if (Labels==1 && (N.Now==S::Phase::Review || N.Now==S::Phase::Choose))
                assert((Line.find("3 ")!=Line.npos)==N.Echo);
            Box('T',X-Limit*.5f,Y-Size*.5f,Limit,Size,C,P);
            ++Labels;
        });
    assert(Labels==(N.Now==S::Phase::Play ? (N.Mix!=2 && *S::Count(N.T,N.Late) ? 2:1):
        N.Now==S::Phase::Choose || N.Now==S::Phase::Review ? 3:2));
}
}
int main(int argc,char** argv)
{
    using namespace StepsReview;
    if (argc==3)
    {
        const std::string_view Cmd=argv[1],Route=argv[2];
        if (Route.size()!=1 || Route[0]<'1' || Route[0]>'3' || (Cmd!="--audio" && Cmd!="--frames")) return 2;
        const int Mix=Route[0]-'0';
        auto N=Start();
        if (Cmd=="--audio") std::printf("0 %d 0\n",int(*S::Cue(N.Steps)));
        for (int I=0;I<Ticks;++I)
        {
            const auto From=N.Steps.Now;
            if (Cmd=="--frames" && !(I%20)) Check(N.Steps,1280,720,I/20);
            Next(N,I,120,Mix);
            if (Cmd=="--audio" && From!=N.Steps.Now)
                if (const auto Cue=S::Cue(N.Steps))
                    std::printf("%d %d 0\n",I+(From==S::Phase::Wait || From==S::Phase::Ready || From==S::Phase::Choose ? 0:1),int(*Cue));
        }
        assert(N.Steps.Saved() && N.Steps.Mix==Mix);
        return 0;
    }
    if (argc!=1) return 2;
    constexpr std::string_view Words[]={"Раз","Два","Три","Четыре","Пять","Шесть"};
    assert(!*S::Count(.919) && !*S::Count(5.48));
    for (int I=0;I<6;++I)
    {
        assert(Words[I]==S::Count((920+760*I)/1000.));
        assert(Words[I]==S::Count((1679+760*I)/1000.));
    }
    for (unsigned Mask=0;Mask<64;++Mask)
        for (int I=0;I<6;++I)
        {
            const int Ms=920+I*760+((Mask & (1u<<I)) ? 165:0);
            assert(Words[I]==S::Count(Ms/1000.,Mask) && Words[I]!=S::Count((Ms-1)/1000.,Mask));
        }
    int Count=0;
    for (int Hz:{30,60,120}) for (int Mix:{1,2,3})
    {
        auto N=Start();
        for (int I=0;I<Ticks;I+=120/Hz)
        {
            for (auto Dim:{std::pair{1280,960}, {1280,720}, {1720,720}, {2560,720}})
            {
                Check(N.Steps,float(Dim.first),float(Dim.second));
                ++Count;
            }
            Next(N,I,Hz,Mix);
        }
        auto& V=N.Steps;
        assert(V.Saved() && V.Mix==Mix && V.Together()==(Mix!=2));
        V.Echo=false;
        Check(V,1280,720);
        V.Cut(S::Phase::Wait);
        V.Advance(1./Hz,{true,false,false,0});
        assert(V.Now==S::Phase::Slip);
        for (int I=0;I<3*Hz;++I)
        {
            Check(V,1280,720);
            V.Advance(1./Hz);
        }
        assert(V.Braced);
    }
    std::printf("StepsHud: %d layouts + slip and rescue\n",Count);
}
