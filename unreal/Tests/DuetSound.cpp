// №41. ./DuetSound [путь/к/r02.mp3] > duet-sound.csv
#include "../Source/Posadka35/PosadkaDuetSound.h"
#include "../Source/Posadka35/PosadkaDuetRun.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace PosadkaDuet::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const auto V=double(Clip.at(2*N+Ch));
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Begin)*48.));
}

void Matches(const Pcm& Clip,int At)
{
    static const auto Old=PosadkaProof::Foley::Sound(PosadkaProof::Event::First);
    static constexpr int Begin=PosadkaProof::Foley::CueMs(PosadkaProof::Event::First)-409;
    assert(std::equal(Old.begin()+Begin*96,Old.begin()+(Begin+663)*96,Clip.begin()+(At-409)*96));
    for (int Ch:{0,1})
    {
        assert(Rms(Clip,Ch,At-358,At-151)>680.);
        assert(!Rms(Clip,Ch,At-40,At));
        assert(Rms(Clip,Ch,At,At+35)>1650.);
    }
}

void Signals(const Pcm& Clip)
{
    using PosadkaDuet::Phase;
    static_assert(CueMs(-1)==-1 && CueMs(3)==-1);
    static_assert(CueMs(0)==1000 && CueMs(1)==2300 && CueMs(2)==3600);
    for (int I=0;I<3;++I) Matches(Clip,CueMs(I));
    for (int Hz:{30,60,120})
    {
        PosadkaDuet::Take V;
        V.Pick=2;
        V.Cut(Phase::Start);
        for (int F=0;F<48*Hz/10;++F)
        {
            assert(V.Now==Phase::Start && V.Sound()==Event::Start);
            const bool Strike=V.Hits<3 && F*1000==CueMs(V.Hits)*Hz;
            if (Strike)
            {
                assert(V.Window());
                const int N=F*(48000/Hz);
                assert(N==48*CueMs(V.Hits));
                for (int Ch:{0,1})
                {
                    int Peak=0;
                    for (int D=0;D<48000/Hz;++D)
                        Peak=std::max(Peak,std::abs(int(Clip.at(2*(N+D)+Ch))));
                    assert(Peak>4000);
                }
            }
            V.Advance(1./Hz,0,Strike);
        }
        assert(V.Passed && V.Hits==3 && V.Now==Phase::Play && V.Sound()==Event::Remix);
    }
}

double Stem(Event Cue,const Pcm& Musical,const Pcm& Dry,const PosadkaSound::Master& Music)
{
    if (!Music.Ready() || (Cue!=Event::Remix && Cue!=Event::Read))
    {
        assert(Dry==Musical);
        return 0.;
    }
    Pcm Source(Dry.size());
    Music.OnTheBet(Source.data(),8*48000,8.);
    // Сравнение всей открытой части дорожки с непрерывным проходом
    // декодера. Проверяем оба канала, фазу и уровень при склейке пакетов.
    const double Gain=Cue==Event::Remix ? .82:.205;
    double Total=0.;
    for (int N=177*96;N<7865*96;++N)
    {
        const auto V=int(Musical[N])-int(Dry[N]);
        assert(V==std::lround(Gain*Source[N]));
        Total+=double(V)*V;
    }
    const double Level=std::sqrt(Total/(96.*(7865.-177.)));
    assert(Level>100.);
    return Level;
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    PosadkaSound::Master Music,Empty;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        std::vector<uint8_t> Bytes(PosadkaSound::Master::Bytes);
        if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) || File.peek()!=EOF ||
            !Music.Load(Bytes.data(),int(Bytes.size()))) return 1;
    }
    constexpr const char* Names[]={"Arrival","Foyer","Stage","Start","Miss","Deal","Remix","Read",
                                  "Refund","Receipts","Call","Close"};
    constexpr int Length[]={3200,3200,3200,4800,2400,6400,8000,8000,8000,8000,3200,3200};
    constexpr int Count=int(Event::Close)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("master,event,name,duration_ms,frames,peak,rms_l,rms_r,stem_rms,cue1_ms,cue2_ms,cue3_ms");
    double Remix=0.;
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const auto Dry=Sound(Cue);
        const auto Clip=Sound(Cue,&Music);
        assert(Clip.size()==size_t(Length[I])*96 && Dry==Sound(Cue,&Empty));
        assert(Dry.size()==Clip.size() && Clip==Sound(Cue,&Music));
        int Peak=0;
        size_t Different=0;
        for (size_t N=0;N<Clip.size();N+=2)
        {
            Peak=std::max({Peak,std::abs(int(Clip[N])),std::abs(int(Clip[N+1]))});
            if (Clip[N]!=Clip[N+1]) ++Different;
        }
        const double Left=Rms(Clip,0,0,Length[I]),Right=Rms(Clip,1,0,Length[I]);
        const double Level=Stem(Cue,Clip,Dry,Music);
        if (Cue==Event::Remix) Remix=Level;
        if (Cue==Event::Read) assert(std::abs(Remix-4.*Level)<1.);
        const bool Qte=Cue==Event::Start;
        std::printf("%d,%d,%s,%d,%zu,%d,%.2f,%.2f,%.2f,%d,%d,%d\n",int(Music.Ready()),I,Names[I],Length[I],
            Clip.size()/2,Peak,Left,Right,Level,Qte ? CueMs(0):-1,Qte ? CueMs(1):-1,Qte ? CueMs(2):-1);
        assert(Peak>2400 && Peak<30000 && Left>160. && Right>160. && Different>Clip.size()/16);
        for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Length[I]-5,Length[I]));
        if (Qte) Signals(Clip);
        if (Cue==Event::Remix || Cue==Event::Read) Matches(Dry,3586);
        if (Cue==Event::Receipts) for (int At:{1493,4712}) Matches(Clip,At);
    }
}
