// №81. ./LineSound > line-sound.csv
// Пробы для измерения панорамы и приглушения фона остаются в памяти теста.
#include "LineTakes.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaLine;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Dialogue::Limit;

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


// Проверяем точные отсчёты запуска. Вторая часть звонка звучит поверх
// перехода шума фуры с левой стороны дороги на правую.
void Cues()
{
    PosadkaChapters::Reading Book;
    Book.ExitOrder=true;
    bool Heard=false;
    const auto Detour=Dialogue::Render(Beat::Detour,Book,1,[&](const Audio&,const Dialogue::Line& L)
    {
        assert(!Heard && L.StartMs==0 && L.Part.Actor==Voice::Tsarev);
        assert(std::string_view(L.Part.Id)=="m81_swap");Heard=true;
    });
    assert(Heard && Detour.size()==3*96000 && Peak(Detour)>0);
    const auto Phone=Foley::Sound(Beat::Call);
    assert(Phone.size()==12*96000);
    assert(Rms(Phone,1,58,232)>750. && Rms(Phone,0,4350,4900)>Rms(Phone,1,4350,4900));
    assert(Rms(Phone,0,6100,6990)<Rms(Phone,1,6100,6990));
    assert(Foley::Signal(0).empty() && Foley::Signal(5).empty());
    for (int Kind:{1,2,3,4})
    {
        const auto Tap=Foley::Signal(Kind);
        const int Span=int(Tap.size()/96);
        assert(Tap==Foley::Signal(Kind) && Peak(Tap)>1500 && Peak(Tap)<19000);
        for (int Ch:{0,1}) assert(!Rms(Tap,Ch,0,4) && !Rms(Tap,Ch,Span-9,Span));
        if (Kind==3)
        {
            for (int At:{50,520})
            {
                assert(!Rms(Tap,1,At-25,At));
                assert(Rms(Tap,1,At,At+36)>1200.);
            }
        }
    }
}
Tape Probe(int Length)
{
    Tape Data(48*Length);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Y=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*701.*double(I)/48000.)));
        Data[I]=uint8_t(Y);Data[I+1]=uint8_t(Y>>8);
    }
    return Data;
}

void Invalid(const Audio& Bed,const Dialogue::Line& L)
{
    auto Out=Bed;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Bed);
    };
    Check({});Check(Probe(99));Check(Probe(Slot+1));Check(Tape(4800));
    auto Data=Probe(100);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    assert(Out==Bed);
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Сравниваем с эталоном общего микшера и отдельным телефонным каналом.
// Вне заданного слота не должен измениться ни один отсчёт.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    const bool Filtered=L.Part.Actor==Voice::Batya;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(L.Part.Actor),L.Part.Text,0,Slot,
        Filtered ? 53:60,Filtered ? 64:60};
    Audio Solo(Slot*96);
    assert(PosadkaConvoy::Dialogue::Mix(Solo,Mic,Data.data(),Data.size()));
    if (Filtered)
    {
        Audio Speaker(Slot*96);
        assert(PosadkaOpenAir::Dialogue::Transmit(Speaker,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
        assert(Speaker!=Solo);
        Solo.swap(Speaker);
    }
    const double A=Rms(Solo,0,0,Slot),B=Rms(Solo,1,0,Slot);
    assert(A>600. && B>600. && (A<B)==Filtered);
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N-I];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Slots()
{
    std::set<std::string_view> Seen;
    int Lines=0,Phone=0;
    const auto Data=Probe(Slot);
    std::puts("phase,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db,phone");
    LineTakes([&](const char* Scene,Beat Part,const auto& B,int Pick,const auto&)
    {
        const int Span=Parts(Part)*Slot;
        const auto Bed=Foley::Sound(Part);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(Part,B,Pick,[](Audio&,const auto&){return false;}));
        if (!Span) return;
        const int High=Peak(Bed);
        assert(High>90 && High<13500);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[4]{};
        int N=0;
        const auto Track=Dialogue::Render(Part,B,Pick,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int SlotIndex=L.StartMs/Slot;
            assert(SlotIndex==N && L.StartMs%Slot==0 && N<Parts(Part));
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[SlotIndex]=CheckMix(Copy,Out,L,Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000 && N==Parts(Part));
        for (int I=0;I<N;++I)
        {
            const auto W=Cue(Part,I,B,Pick);
            const int Start=I*Slot,End=Start+Slot;
            assert(!W.Silent);
            std::printf("%s,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f,%d\n",
                Scene,Pick,W.Id,Dialogue::Actor(W.Actor),Start,End,High,HighMix,
                Rms(Track,0,Start,End),Rms(Track,1,Start,End),Duck[I],W.Actor==Voice::Batya);
            ++Lines;Phone+=W.Actor==Voice::Batya;
        }
    });
    assert(Lines==25 && Phone==6 && Seen.size()==std::size(Sheet));
}
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--gate")
    {
        // Ответ из-за ворот в 50 и 520 мс. В 1100 мс игрок нажимает E.
        auto Pcm=Foley::Signal(3);
        constexpr int Press=1100;
        for (int Hz:{30,60,120}) assert(Press*Hz%1000==0);
        assert(Pcm.size()<Press*96);
        Pcm.resize(Press*96);
        const auto Last=Foley::Signal(4);
        Pcm.insert(Pcm.end(),Last.begin(),Last.end());
        assert(Pcm.size()==1525*96 && !Rms(Pcm,0,810,Press));
        return std::fwrite(Pcm.data(),2,Pcm.size(),stdout)==Pcm.size() ? 0:1;
    }
    if (argc==2 && std::string_view(argv[1])=="--call")
    {
        const auto Pcm=Foley::Sound(Beat::Call);
        return std::fwrite(Pcm.data(),2,Pcm.size(),stdout)==Pcm.size() ? 0:1;
    }
    if (argc!=1) return 2;
    Cues();
    Slots();
}
