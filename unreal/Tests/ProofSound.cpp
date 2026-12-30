// №40. Без аргументов — CSV. Имя события — PCM16 LR 48 кГц в stdout.
#include "../Source/Posadka35/PosadkaProofSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaProof::Event;
using PosadkaProof::Foley::Sound;
using PosadkaProof::Foley::CueMs;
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

void Matches(const Pcm& Clip,int At)
{
    static const auto Shop=PosadkaAppraisal::Foley::Sound(PosadkaAppraisal::Event::Shop);
    static const auto Bird=PosadkaMarket::Foley::Detail::Sign(PosadkaMarket::Event::Bird);
    // Обе дорожки от первой фазы скрипа до полного затухания звона.
    const auto Start=Clip.begin()+(At-409)*96;
    assert(std::equal(Shop.begin()+37*96,Shop.begin()+700*96,Start));
    assert(std::equal(Bird.begin()+304*96,Bird.begin()+557*96,Clip.begin()+At*96));
    for (int Ch:{0,1})
    {
        assert(Rms(Clip,Ch,At-375,At-168)>680.);
        assert(!Rms(Clip,Ch,At-40,At));
        assert(Rms(Clip,Ch,At,At+35)>1650.);
    }
}

void Audit()
{
    using P=PosadkaProof::Phase;
    for (int Hz:{30,60,120})
    {
        PosadkaProof::Take V;
        V.Cut(P::Sync);
        assert(V.Sound()==Event::Ask && CueMs(V.Sound())==1400);
        for (int F=0;F<=22*Hz/10;++F)
        {
            assert(V.Window()==(F>=14*Hz/10 && F<22*Hz/10));
            V.Advance(1./Hz,0,false);
        }
        assert(V.Now==P::Retry && V.Sound()==Event::Retry);
        V.Advance(1./Hz,0,true);
        for (int I=0;I<14*Hz/10;++I) V.Advance(1./Hz,0,false);
        V.Advance(1./Hz,0,true);
        assert(V.Now==P::Lock && V.Sound()==Event::Lock);
    }
    const auto Wheel=Sound(Event::First),Mic=Sound(Event::Second),Watch=Sound(Event::Third);
    const Pcm* Records[]={&Wheel,&Mic,&Watch};
    constexpr int At[]={800,1400,2000};
    for (int I=0;I<3;++I)
    {
        const auto& Track=*Records[I];
        for (int K=0;K<3;++K)
        {
            // Каждая запись содержит идентичный фрагмент один раз.
            const auto Original=Wheel.begin()+(At[0]-409)*96;
            const auto Sample=Track.begin()+(At[K]-409)*96;
            assert(std::equal(Original,Original+663*96,Sample)==(K==I));
        }
        for (int Hz:{30,60,120})
        {
            const int N=(At[I]*Hz/1000)*(48000/Hz);
            assert(N==At[I]*48);
            for (int Ch:{0,1})
            {
                int Peak=0;
                for (int D=0;D<48000/Hz;++D)
                    Peak=std::max(Peak,std::abs(int(Track.at(2*(N+D)+Ch))));
                assert(Peak>4000);
            }
        }
    }
    // Вне совпавшего участка отличаем удар диска, дуновение
    // в мембрану и период анкера даже без подписей.
    assert(Rms(Wheel,0,49,122)>2.*Rms(Wheel,0,223,310));
    assert(Rms(Wheel,0,49,122)>1.23*Rms(Wheel,1,49,122));
    assert(Rms(Mic,1,302,417)>3.*Rms(Mic,1,779,870));
    for (int Tick:{58,558,1058,2558,3058})
    {
        const double Pulse=Rms(Watch,1,Tick,Tick+9);
        assert(Pulse>2.*Rms(Watch,1,Tick-35,Tick-7));
        assert(Pulse>1.25*Rms(Watch,0,Tick,Tick+9));
    }
    const auto Archive=Sound(Event::Archive),Both=Sound(Event::Double);
    assert(std::equal(Archive.begin(),Archive.begin()+1541*96,Both.begin()));
    assert(!std::equal(Archive.begin()+1541*96,Archive.end(),Both.begin()+1541*96));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Hall","First","Second","Third","Ask","Retry","Lock","Compare","Archive","Double","Close"};
    constexpr int Span[]={3200,3200,3200,3200,2400,2400,3000,3200,3200,3200,3400};
    constexpr int Count=int(Event::Close)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    static_assert(CueMs(Event::First)==800 && CueMs(Event::Second)==1400 && CueMs(Event::Third)==2000);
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
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,hinge_ms,wing_ms,matched_frames");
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
        const int At=CueMs(Cue);
        if (At>=0) Matches(Clip,At);
        const double L=Rms(Clip,0,0,Span[I]),R=Rms(Clip,1,0,Span[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d\n",I,Names[I],Span[I],
            Clip.size()/2,Peak,L,R,At<0 ? -1:At-409,At,At<0 ? 0:663*48);
        assert(Peak>2400 && Peak<30000 && L>160. && R>160. && Different>Clip.size()/16);
        for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Span[I]-5,Span[I]));
    }
    Audit();
    std::fprintf(stderr,"ProofSound: 11 stereo clips, distinct objects, matching 663 ms at 30/60/120 Hz\n");
}
