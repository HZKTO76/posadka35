// №39. Без аргументов — CSV. Имя события — PCM16 LR 48 кГц в stdout.
#include "../Source/Posadka35/PosadkaAppraisalSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaAppraisal::Event;
using PosadkaAppraisal::Foley::Sound;
using PosadkaAppraisal::Foley::CueMs;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const int X=Clip.at(2*N+Ch);
        Sum+=double(X)*X;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

void Contact(const Pcm& Clip,int At,int Ch)
{
    // Контакт может прийтись на середину игрового кадра.
    const int Start=At*48;
    assert(!Rms(Clip,Ch,At-26,At));
    int First=Start;
    while (std::abs(int(Clip.at(2*First+Ch)))<350) ++First;
    assert(First<Start+48);
    assert(Rms(Clip,Ch,At,At+8)>760.);
    for (int Hz:{30,60,120})
    {
        const int Span=48000/Hz,Frame=At*Hz/1000;
        assert(First/Span==Frame);
        if (At==2000) assert(Start==Span*Frame);
        int Peak=0;
        for (int N=Start;N<Start+Span;++N)
            Peak=std::max(Peak,std::abs(int(Clip.at(2*N+Ch))));
        assert(Peak>2460);
    }
}

void Doorway(const Pcm& Shop)
{
    // Один и тот же скрип на входе и выходе. Удар крыла совпадает
    // с чистым звуком из №38, а после него различимы часы и ключи.
    const auto Door=Sound(Event::Door);
    const auto Bird=PosadkaMarket::Foley::Detail::Sign(PosadkaMarket::Event::Bird);
    assert(std::equal(Shop.begin(),Shop.begin()+700*96,Door.begin()));
    assert(std::equal(Bird.begin()+304*96,Bird.begin()+557*96,Shop.begin()+446*96));
    assert(Rms(Shop,0,37,401)>600. && Rms(Shop,0,446,525)>1100.);
    assert(Rms(Door,0,1029,1131)>Rms(Shop,0,1029,1131)*2.);
    for (int At:{802,1302,1802,2302,2802})
        assert(Rms(Shop,0,At,At+16)>1.25*Rms(Shop,0,At-30,At));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Shop","Lower","Weigh","Miss","Stamp","Alarm","Lift","Listen","Door","Phone","Reply","Close"};
    constexpr int Span[]={3200,1600,3200,1800,2400,3400,1600,3000,3000,3000,3400,2600};
    constexpr int Count=int(Event::Close)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    static_assert(CueMs(Event::Lower)==950 && CueMs(Event::Lift)==480);
    static_assert(CueMs(Event::Weigh)==2000 && CueMs(Event::Weigh,1)==2117);
    static_assert(CueMs(Event::Weigh,-1)==-1 && CueMs(Event::Weigh,2)==-1);
    if (argc!=1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<Count;++I)
            if (std::string_view(argv[1])==Names[I])
            {
                const auto Clip=Sound(Event(I));
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    for (int Hz:{30,60,120})
    {
        PosadkaAppraisal::Take V;
        V.Cut(PosadkaAppraisal::Phase::Weigh);
        assert(V.Sound()==Event::Weigh);
        for (int F=0;F<=32*Hz/10;++F)
        {
            assert(V.Window()==(F>=CueMs(Event::Weigh)*Hz/1000 && F<32*Hz/10));
            V.Advance(1./Hz,0,false);
        }
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue1_ms,cue2_ms");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const auto Clip=Sound(Cue);
        assert(Clip.size()==size_t(Span[I])*96 && Clip==Sound(Cue));
        int Peak=0;
        size_t Different=0;
        for (size_t N=0;N<Clip.size();N+=2)
        {
            Peak=std::max({Peak,std::abs(int(Clip[N])),std::abs(int(Clip[N+1]))});
            if (Clip[N]!=Clip[N+1]) ++Different;
        }
        const double L=Rms(Clip,0,0,Span[I]),R=Rms(Clip,1,0,Span[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d\n",I,Names[I],Span[I],
            Clip.size()/2,Peak,L,R,CueMs(Cue),CueMs(Cue,1));
        assert(Peak>2400 && Peak<30000 && L>160. && R>160. && Different>Clip.size()/16);
        if (Cue==Event::Shop) Doorway(Clip);
        for (int Ch:{0,1})
        {
            assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Span[I]-8,Span[I]));
            for (int At:{CueMs(Cue),CueMs(Cue,1)})
                if (At>=0) Contact(Clip,At,Ch);
            if (Cue==Event::Weigh)
            {
                assert(!Rms(Clip,Ch,1900,2000));
                assert(Rms(Clip,Ch,2000,2008)>2.*Rms(Clip,Ch,19,1800));
            }
            if (Cue==Event::Phone) assert(Rms(Clip,Ch,900,1700)>2.*Rms(Clip,Ch,2000,2500));
            if (Cue==Event::Reply) assert(Rms(Clip,Ch,690,725)>Rms(Clip,Ch,1040,1120));
            if (Cue==Event::Alarm) assert(Rms(Clip,Ch,1860,1930)>Rms(Clip,Ch,1610,1690)*2.);
        }
    }
    std::fprintf(stderr,"AppraisalSound: 12 stereo clips, contacts and double detent at 30/60/120 Hz, matching door and wing\n");
}
