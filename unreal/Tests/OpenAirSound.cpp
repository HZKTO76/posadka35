// №48. ./OpenAirSound [путь/к/r02.mp3] > openair-sound.csv
#include "../Source/Posadka35/PosadkaOpenAirSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace PosadkaOpenAir;
using namespace PosadkaOpenAir::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const double X=Clip.at(2*N+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

int Peak(const Pcm& Clip,int Ch,int Begin,int Frames)
{
    int Max=0;
    for (int N=Begin;N<Begin+Frames;++N)
        Max=std::max(Max,std::abs(int(Clip.at(2*N+Ch))));
    return Max;
}

void VerifyCues(Take V,const Pcm& Clip)
{
    static_assert(SignalMs(-1)==-1 && SignalMs(3)==-1);
    static_assert(SignalMs(0)==1000 && SignalMs(1)==3000 && SignalMs(2)==5000);
    static const auto Coin=[](){
        Pcm Tape(4000*96);
        PosadkaSpare::Foley::Detail::Replay(Tape);
        return Tape;
    }();
    constexpr int First=PosadkaSpare::Foley::CueMs(PosadkaSpare::Foley::Event::Listen);
    for (int I=0;I<3;++I)
    {
        const int At=SignalMs(I);
        for (int Ch:{0,1})
        {
            assert(!Rms(Clip,Ch,At-24,At));
            assert(Rms(Clip,Ch,At,At+20)>900.);
        }
        if (V.Pick==2)
            assert(std::equal(Coin.begin()+First*96,Coin.begin()+(First+130)*96,Clip.begin()+At*96));
    }
    V.Assist=true;
    assert(Sound(V)==Clip);
    for (int Hz:{30,60,120})
    {
        Take Run=V;
        Run.Assist=false;
        for (int Frame=0;Frame<6*Hz;++Frame)
        {
            assert(Run.Now==Phase::Answer);
            const bool Strike=Frame*1000==SignalMs(Run.Hits)*Hz;
            if (Strike)
            {
                assert(Run.Window());
                for (int Ch:{0,1}) assert(Peak(Clip,Ch,Frame*(48000/Hz),48000/Hz)>2800);
            }
            Run.Advance(1./Hz,0,Strike);
        }
        assert(Run.Now==Phase::Play && Run.Passed && Run.Hits==3);
    }
}

// Проверка обеих дорожек во всех отсчётах, включая короткий спад на обрыве.
double VerifyRecording(const PosadkaSound::Master& Music,const Pcm& Dry,const Pcm& Clip)
{
    static_assert(StartMs==200 && UnplugMs==2000);
    Pcm Source((UnplugMs-StartMs)*96);
    Music.OnTheBet(Source.data(),int(Source.size()/2),3.2);
    double Sum=0.;
    for (int N=0;N<int(Dry.size());++N)
    {
        const int Level=int(Clip[N])-int(Dry[N]);
        if (N<StartMs*96 || N>=UnplugMs*96) assert(!Level);
        else
        {
            using PosadkaCafe::WindowSound::Soft;
            const double Gain=.78*Soft(N/2-StartMs*48,34*48)*Soft(UnplugMs*48-N/2,2*48);
            assert(Level==std::lround(Gain*Source[N-StartMs*96]));
            Sum+=double(Level)*Level;
        }
    }
    const double Level=std::sqrt(Sum/Source.size());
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
    constexpr const char* Names[]={"Idle","Entrance","Choose","Check","Drop","Answer",
                                    "Miss","Play","Offer","Review"};
    constexpr int Length[]={0,6000,0,4000,2000,6000,2000,8000,6000,0};
    constexpr int Count=int(Phase::Review)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    std::puts("master,single,pick,event,duration_ms,peak,rms_l,rms_r,stem_rms,cue1_ms,cue2_ms,cue3_ms");
    for (bool Single:{false,true}) for (int Pick:{1,2})
    {
        Take V;
        V.Pick=Pick;
        V.Single=Single;
        V.Coin=true;
        V.Tow=Pick==2;
        for (int I=0;I<Count;++I)
        {
            V.Cut(Phase(I));
            const auto Dry=Sound(V);
            const auto Clip=Sound(V,&Music);
            assert(Clip.size()==size_t(Length[I])*96 && Dry==Sound(V,&Empty));
            assert(Dry.size()==Clip.size() && Clip==Sound(V,&Music));
            assert(V.Audible()==!Clip.empty());
            if (!V.Audible()) continue;
            const int Max=std::max(Peak(Clip,0,0,Length[I]*48),Peak(Clip,1,0,Length[I]*48));
            const double Left=Rms(Clip,0,0,Length[I]),Right=Rms(Clip,1,0,Length[I]);
            double Stem=0.;
            if (Music.Ready() && V.Now==Phase::Check) Stem=VerifyRecording(Music,Dry,Clip);
            else assert(Dry==Clip);
            const bool Qte=V.Now==Phase::Answer;
            std::printf("%d,%d,%d,%s,%d,%d,%.2f,%.2f,%.2f,%d,%d,%d\n",int(Music.Ready()),int(Single),
                Pick,Names[I],Length[I],Max,Left,Right,Stem,Qte ? SignalMs(0):-1,Qte ? SignalMs(1):-1,Qte ? SignalMs(2):-1);
            assert(Max>2400 && Max<30000 && Left>120. && Right>120. && Left!=Right);
            for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Length[I]-5,Length[I]));
            if (Qte) VerifyCues(V,Clip);
            Take Alt=V;
            if (V.Now==Phase::Entrance) {Alt.Tow=!V.Tow;assert(Sound(Alt)!=Clip);}
            if (Qte || V.Now==Phase::Play)
            {
                Alt.Coin=false;
                assert((Sound(Alt)==Clip)==(Pick==1));
                Alt=V;
                Alt.Single=!V.Single;
                assert(Sound(Alt)!=Clip);
            }
        }
    }
}
