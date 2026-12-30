// №30. Команды того же холста, что у игрока. Печать фаз звука в тиках 1/120 с.
#include "DelightsReview.h"
#include "../Source/Posadka35/PosadkaDelightsDisplay.h"
#include "../Source/Posadka35/PosadkaDelightsCues.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace D=PosadkaDelights;
using D::Phase;

void Check(const D::Take& V,float W,float H,int Frame=-1)
{
    int Labels=0,Boxes=0;
    const auto Put=[&](char Code,float X,float Y,float Width,float Height,unsigned Color,const char* Text)
    {
        assert(Width>0 && Height>0 && X>=0 && Y>=H-136 && X+Width<=W && Y+Height<=H);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,Height,Color,Text);
    };
    D::Display(V,W,H,[&](float X,float Y,float B,float L,unsigned C)
        {
            assert(!Labels);
            Put('B',X,Y,B,L,C,"");
            ++Boxes;
        },
        [&](const char* P,float X,float Y,float Size,float Limit,unsigned C)
        {
            const std::string_view Line=P;
            assert(!Line.empty() && Size>=23 && Line.find_first_of("\t\n")==Line.npos);
            const auto Has=[&](std::string_view Text){return Line.find(Text)!=Line.npos;};
            if (V.Now==Phase::Show)
            {
                if (Labels==0) assert(Has("Балкон")==(V.Mix!=2) && Has("стук")==(V.Mix==3));
                if (Labels==1)
                {
                    const int I=V.Next();
                    assert(Has("СЕЙЧАС")==bool(I<6 && V.Lit(I) && !(V.Tried&(1u<<I))));
                }
                if (Labels>=3)
                {
                    const int I=Labels-3;
                    const unsigned Bit=1u<<I;
                    assert(Has("Точно")==bool(V.Hits&Bit));
                    assert(Has("Мимо")==bool(!(V.Hits&Bit) && (I<V.Next() || (V.Tried&Bit))));
                }
            }
            else if (V.Now==Phase::Choose && Labels==1) assert(Has("3   ")==V.Solo());
            else if (V.Now==Phase::Review && Labels==0) assert(Has("прачечной")==V.Ticket());
            else if (V.Now==Phase::Ready && Labels==1) assert(Has("4 из 6") && Has("шестую"));
            else if (V.Now!=Phase::Choose && V.Now!=Phase::Ready && V.Now!=Phase::Review)
                assert(Line==(Labels ? D::Line(V):D::Speaker(V)));
            Put('T',X-Limit*.5f,Y-Size*.5f,Limit,Size,C,P);
            ++Labels;
        });
    assert(Labels==(!V.Active() ? 0:V.Now==Phase::Show ? 9:V.Now==Phase::Choose || V.Now==Phase::Ready ? 3:2));
    assert(V.Now==Phase::Show ? Boxes>=8:Boxes==(V.Active() ? 2:0));
}

void Export(int Mix,bool Audio)
{
    auto N=DelightsReview::Start(Mix);
    const auto& V=N.Show;
    const auto Emit=[&](int Tick)
    {
        if (const auto Cue=D::Cue(V)) std::printf("%d %d %u\n",Tick,int(*Cue),V.Late);
    };
    if (Audio) Emit(0);
    for (int I=0;I<DelightsReview::Ticks;++I)
    {
        if (!Audio && I%20==0) Check(V,1280,720,I/20);
        const auto Before=V.Now;
        DelightsReview::Next(N,I,120,Mix);
        // Нажатие — начало тика, автоматическая смена плана — его конец.
        if (Audio && Before!=V.Now) Emit(I+(Before==Phase::Ready || Before==Phase::Choose ? 0:1));
    }
    assert(V.Review() && V.Choice==Mix && V.Hits==63 && V.Ticket()==(Mix!=2));
}
}

int main(int argc,char** argv)
{
    if (argc==3)
    {
        const std::string_view Cmd=argv[1],Mix=argv[2];
        if (Mix.size()!=1 || Mix[0]<'1' || Mix[0]>'3' || (Cmd!="--audio" && Cmd!="--frames")) return 2;
        Export(Mix[0]-'0',Cmd=="--audio");
        return 0;
    }
    if (argc!=1) return 2;
    Check({},1280,720);
    int Count=0;
    for (int Hz:{30,60,120}) for (int Mix:{1,2,3})
    {
        auto N=DelightsReview::Start(Mix);
        auto& V=N.Show;
        for (int I=0;I<DelightsReview::Ticks;I+=120/Hz)
        {
            for (auto Size:{std::pair{1280,960},{1280,720},{1720,720},{2560,720}})
            {
                Check(V,float(Size.first),float(Size.second));
                ++Count;
            }
            DelightsReview::Next(N,I,Hz,Mix);
        }
        assert(V.Review() && V.Choice==Mix && V.Marked());
        V.Cut(Phase::Choose);
        V.Choice=0;
        V.Advance(1./Hz,{true});
        // После слишком раннего нажатия повторная вспышка не предлагается.
        for (int I=1;I<6*Hz;++I)
        {
            Check(V,1280,720);
            V.Advance(1./Hz,{I==int(std::round(.61*Hz))});
            ++Count;
        }
        assert(V.Now==Phase::Answer && V.Tried==1 && !V.Hits);
        Check(V,1280,720);
        for (int I=0;I<4*Hz && V.Now!=Phase::Choose;++I) V.Advance(1./Hz);
        assert(V.Now==Phase::Choose && !V.Solo());
        Check(V,1280,720);
    }
    std::printf("DelightsHud: %d layouts, three recordings, missed cue, replay and review OK\n",Count);
}
