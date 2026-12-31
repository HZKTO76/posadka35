// №51. ./StudioSound [путь/к/r02.mp3] > studio-sound.csv
#include "../Source/Posadka35/PosadkaStudioSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace PosadkaStudio;
using namespace PosadkaStudio::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;
static_assert(StartMs==440 && SoloEndMs==1960 && MixEndMs==3960 && SignalMs==2000);

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*Ms;N<End*Ms;++N)
    {
        const double X=Clip.at(2*N+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(Ms*double(End-Begin)));
}

int Peak(const Pcm& Clip)
{
    int Max=0;
    for (const auto X:Clip) Max=std::max(Max,std::abs(int(X)));
    return Max;
}

void CheckSignal(Take V,const Pcm& Clip)
{
    for (int Ch:{0,1})
    {
        assert(!Rms(Clip,Ch,SignalMs-26,SignalMs));
        assert(Rms(Clip,Ch,SignalMs,SignalMs+8)>2300.);
    }
    V.Assisted=true;
    assert(Clip==Sound(V));
    for (int Hz:{30,60,120})
    {
        V.Cut(Phase::Cue);
        V.Assisted=false;
        for (int I=0;I<2*Hz;++I) V.Advance(1./Hz,0,false);
        assert(V.Now==Phase::Cue && V.InRange(V.T) && std::abs(V.T*1000.-SignalMs)<1.e-6);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Mix && V.T==0.);
        V.Cut(Phase::Cue);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Miss && V.T==0.);
    }
}

// Участок гаража из №45. Сначала сверяем створку, потом те же
// отсчёты диктофона или ключей на паузе между звуками ворот.
void CheckField(bool Coin)
{
    namespace Garage=PosadkaSpare::Foley;
    const auto& Field=Detail::Yard(Coin);
    Pcm Source(4000*96);
    Garage::Detail::Gate(Source,false);
    assert(std::equal(Source.begin()+2050*96,Source.begin()+2680*96,Field.begin()+171*96));
    if (Coin)
    {
        std::fill(Source.begin(),Source.end(),0);
        Garage::Detail::Replay(Source);
        constexpr int First=Garage::CueMs(Garage::Event::Listen);
        const auto& Keys=Detail::Yard(false);
        for (int I=0;I<16*96;++I)
            assert(Field[924*96+I]-Keys[924*96+I]==Source[First*96+I]);
    }
    else
    {
        std::fill(Source.begin(),Source.end(),0);
        Garage::Detail::Key(Source,1808,.37,.68,true);
        assert(std::equal(Source.begin()+1808*96,Source.begin()+2065*96,Field.begin()+1808*96));
    }
}

// Сверяем во всех отсчётах рендер с мастером и без него, затем отдельно
// вклад гаража и сумму каналов. На паузах и репликах нет ни одной дорожки.
double CheckTracks(Take V,const PosadkaSound::Master& Music,const Pcm& Dry,const Pcm& Clip)
{
    using PosadkaCafe::WindowSound::Soft;
    const bool Both=V.Now==Phase::Mix;
    const bool HasMusic=(Both || !V.Friend) && Music.Ready();
    const auto& Field=Detail::Yard(V.Coin);
    const int Count=((Both ? MixEndMs:SoloEndMs)-StartMs)*Ms;
    Pcm Source(Count*2),Channels(Dry.size());
    if (HasMusic) Music.OnTheBet(Source.data(),Count,3.2);
    Detail::Monitor(Channels,V,&Music);
    double Sum=0.;
    for (int I=0;I<int(Dry.size())/2;++I)
    {
        const int J=I-StartMs*Ms;
        const bool Active=J>=0 && J<Count;
        V.T=double(I)/48000.;
        const double Gate=Active ? Soft(J,11*Ms)*Soft(Count-J,52*Ms):0.;
        for (int Ch:{0,1})
        {
            const int N=2*I+Ch;
            const int Song=Active ? int(std::lround(V.Fader(false)*Gate*.76*Source[J*2+Ch])):0;
            const int Yard=Active ? int(std::lround(V.Fader(true)*Gate*.84*Field[J*2+Ch])):0;
            assert(Channels[N]==Song+Yard && int(Clip[N])-int(Dry[N])==Song);
            Sum+=double(Song)*Song;
        }
    }
    const double Level=std::sqrt(Sum/Source.size());
    assert(HasMusic ? Level>100.:!Level);
    V.Coin=!V.Coin;
    assert((Sound(V)==Dry)==(!Both && !V.Friend));
    if (Both)
    {
        V.Coin=!V.Coin;
        V.Friend=!V.Friend;
        V.Assisted=!V.Assisted;
        assert(Sound(V,&Music)==Clip);
    }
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
    constexpr const char* Names[]={"Idle","Entry","Desk","Listen","Cue","Miss","Mix","Choose","Answer","Review"};
    constexpr int Seconds[]={0,8,0,4,3,2,8,0,8,4};
    static_assert(std::size(Names)==std::size(Seconds) && std::size(Names)==int(Phase::Review)+1);
    for (bool Coin:{false,true}) CheckField(Coin);
    std::puts("master,deal,pick,friend,coin,event,duration_ms,peak,rms_l,rms_r,stem_rms,cue_ms");
    for (int Pick:{1,2,3}) for (bool Friend:{false,true}) for (bool Coin:{false,true})
    {
        Take V;
        V.Pick=Pick;V.Deal=Pick==3 ? 2:Pick==2 ? 3:1;
        V.Coin=Coin;V.Friend=Friend;
        for (int I=0;I<int(std::size(Names));++I)
        {
            V.Cut(Phase(I));
            const bool Listen=V.Now==Phase::Listen,Mix=V.Now==Phase::Mix;
            if ((!Listen && Friend) || (!Listen && !Mix && Coin) || ((Listen || Mix) && Pick!=1)) continue;
            const auto Dry=Sound(V);
            const auto Clip=Sound(V,&Music);
            const int Length=1000*Seconds[I];
            assert(Clip.size()==size_t(Length)*96 && Dry==Sound(V,&Empty));
            assert(Dry.size()==Clip.size() && Clip==Sound(V,&Music));
            assert(V.Audible()==!Clip.empty());
            if (!V.Audible()) continue;
            const int Max=Peak(Clip);
            const double Left=Rms(Clip,0,0,Length),Right=Rms(Clip,1,0,Length);
            double Stem=0.;
            if (Listen || Mix) Stem=CheckTracks(V,Music,Dry,Clip);
            else assert(Dry==Clip);
            const bool Cue=V.Now==Phase::Cue;
            if (Cue) CheckSignal(V,Clip);
            std::printf("%d,%d,%d,%d,%d,%s,%d,%d,%.2f,%.2f,%.2f,%d\n",int(Music.Ready()),
                V.Deal,Pick,int(Friend),int(Coin),Names[I],Length,Max,Left,Right,Stem,Cue ? SignalMs:-1);
            assert(Max>2400 && Max<30000 && Left>120. && Right>120. && Left!=Right);
            for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Length-5,Length));
        }
    }
}
