// №64. ./CinemaSound [Content/PosadkaStory/Music/r02.mp3] > cinema-sound.csv
// Слова замещены тестовыми сигналами. Проверяем каждый отсчёт в момент нажатия.
#include "CinemaTakes.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaCinema;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Foley::BeatMs;
Tape Probe(int Ms,int Freq)
{
    Tape Data(48*Ms);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Y=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*Freq*double(I)/48000.)));
        Data[I]=uint8_t(Y);
        Data[I+1]=uint8_t(Y>>8);
    }
    return Data;
}

int Peak(const Audio& A)
{
    int High=0;
    for (int V:A) High=std::max(High,std::abs(V));
    return High;
}

double Rms(const Audio& A,int Ch,int Start,int End)
{
    double Sum=0.;
    for (int I=Start*48;I<End*48;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48.*(End-Start)));
}

void Invalid(const Audio& Bed,const Dialogue::Line& L)
{
    auto Out=Bed;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Bed);
    };
    Check({});
    Check(Probe(99,400));
    Check(Probe(Dialogue::Limit(L.Part.Actor)+1,400));
    Check(Tape(4800));
    auto Data=Probe(100,400);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Mayor,"m64_pier",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Mayor,"wrong",""},Slot},Data.data(),Data.size()));
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

double Level(Voice Role,int Freq)
{
    Audio Out(2*Slot*96);
    const auto Data=Probe(500,Freq);
    assert(Dialogue::Overlay(Out,{{Role,"m64_pier",""},Slot},Data.data(),Data.size()));
    return Rms(Out,0,Slot+71,Slot+460);
}

void Evidence(const Audio& Dry)
{
    // Конверт слева. После конца реплики мэра есть свободное место для вдоха.
    assert(Rms(Dry,0,1690,1920)>3.*Rms(Dry,0,1350,1560));
    assert(Rms(Dry,0,1690,1920)>Rms(Dry,1,1690,1920));
    const double First=Rms(Dry,1,4030,4140),Second=Rms(Dry,1,4360,4470);
    const double Gap=Rms(Dry,1,4260,4320);
    assert(First>Second && Second>2.*Gap);
    assert(First>Rms(Dry,0,4030,4140) && Second>Rms(Dry,0,4360,4470));
    assert(First<Level(Voice::Mayor,750) && Level(Voice::Mayor,750)<Level(Voice::Tsarev,750));
    assert(Level(Voice::Mayor,750)>1.6*Level(Voice::Mayor,9600));
}

// У всего показа один источник. Без нажатия повторяем r02 поверх той же
// записи камеры, при нажатии проверяем место и длительность сведения.
void Playback(const PosadkaSound::Master& Music)
{
    using PosadkaCafe::WindowSound::Soft;
    Take V;
    V.Cut(Phase::Play);
    const auto Dry=Foley::Sound(V);
    Evidence(Dry);
    const auto Base=Foley::Sound(V,&Music);
    constexpr int Frames=4800*48;
    Audio Track(Frames*2);
    Music.OnTheBet(Track.data(),Frames,8.41);
    assert(Music.Ready()==(Peak(Track)>3000));
    for (bool Friend:{false,true}) for (int Seen:{0,1})
    for (int Hz:{30,60,120}) for (int Delay:{-1,0,1})
    {
        V={};V.Friend=Friend;V.Seen=Seen;V.Cut(Phase::Play);
        V.T=V.Beat()+Delay*Take::Margin-1./Hz;
        V.Advance(1./Hz,0,true);
        assert(V.Hit && V.Lock==V.T);
        const int At=int(std::llround(V.T*48000.));
        const auto Full=Foley::Sound(V,&Music);
        if (Friend)
        {
            const auto& Before=Seen ? Dry:Base;
            assert(std::equal(Full.begin(),Full.begin()+2*At,Before.begin()));
            assert(!std::equal(Full.begin()+2*At,Full.begin()+2*(At+30*48),Before.begin()+2*At));
            const int After=2*(At+282*48);
            assert(std::equal(Full.begin()+After,Full.end(),Before.begin()+After));
        }
        else
        {
            assert(std::equal(Base.begin(),Base.begin()+2*At,Full.begin()));
            assert(std::equal(Dry.begin()+1600*96,Dry.end(),Full.begin()+1600*96));
            for (int I=0;I<Frames;++I)
            {
                const double Gain=.92*(1.-Soft(I-At,50*48))*Soft(I-8*48,39*48)*Soft(Frames-I-8*48,97*48);
                for (int Ch:{0,1})
                    assert(Full[2*I+Ch]-Dry[2*I+Ch]==std::lround(Gain*Track[2*I+Ch]));
            }
        }
        // В живой очереди новую громкость набираем ровно за 8 мс.
        auto Tail=Full;
        Foley::Resume(Tail,V);
        assert(Tail.size()+2*At==Full.size());
        for (int I=0;I<8*48;++I) for (int Ch:{0,1})
            assert(Tail[2*I+Ch]==int(Full[2*(I+At)+Ch])*I/(8*48));
        assert(std::equal(Tail.begin()+768,Tail.end(),Full.begin()+2*At+768));
        V.T+=1./Hz;
        assert(Foley::Sound(V,&Music)==Full);
    }
}

void Windows(const PosadkaSound::Master& Music)
{
    std::set<std::string_view> Seen;
    PosadkaSound::Master Empty;
    int Lines=0,Silent=0;
    std::puts("phase,utug,seen,hit,pick,key,actor,start_ms,end_ms,master,fx_peak,mix_peak,rms_l,rms_r");
    CinemaTakes([&](const char* Scene,const Take& V)
    {
        const auto Dry=Foley::Sound(V);
        const auto Bed=Foley::Sound(V,&Music);
        const int Span=Foley::SpanMs(V);
        const bool Master=Music.Ready() && V.Now==Phase::Play && !(V.Friend && (V.Seen&1));
        assert(Bed.size()==size_t(Span)*96 && Dry==Foley::Sound(V,&Empty) && (Bed!=Dry)==Master);
        assert(Bed==Dialogue::Render(V,&Music,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        const int High=Peak(Bed);
        assert(High>500 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        int N=0;
        const auto Track=Dialogue::Render(V,&Music,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Limit=Dialogue::Limit(L.Part.Actor);
            assert(L.StartMs%Slot==0 && std::string_view(L.Part.Id)==V.Say(L.StartMs/Slot).Id);
            const auto Data=Probe(Limit,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            const int I=L.StartMs*96,J=I+int(Data.size())*2;
            assert(std::equal(Copy.begin(),Copy.begin()+I,Out.begin()));
            assert(std::equal(Copy.begin()+J,Copy.end(),Out.begin()+J));
            assert(!std::equal(Copy.begin()+I,Copy.begin()+J,Out.begin()+I));
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Dialogue::Limit(W.Actor);
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                ++Silent;
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
            }
            else
            {
                assert(A>1300. && B>1300.);
                if (W.Actor==Voice::Victoria) assert(std::abs(A-B)<.01*A);
                else assert(W.Actor==Voice::Utug ? B>A:A>B);
                ++Lines;
                --N;
            }
            std::printf("%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%.2f,%.2f\n",
                Scene,int(V.Friend),V.Seen,int(V.Hit),V.Pick,W.Id,W.Silent ? "fx":Dialogue::Actor(W.Actor),
                First,End,int(Master),High,HighMix,A,B);
        }
        assert(!N);
        if (V.Now==Phase::Play) assert(std::equal(Track.begin()+3900*96,Track.end(),Bed.begin()+3900*96));
    });
    assert(Lines==38 && Silent==12 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    PosadkaSound::Master Music;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        std::vector<uint8_t> Bytes(PosadkaSound::Master::Bytes);
        if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) || File.peek()!=EOF ||
            !Music.Load(Bytes.data(),int(Bytes.size()))) return 1;
    }
    Playback(Music);
    Windows(Music);
}
