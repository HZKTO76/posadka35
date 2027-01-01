// №93 «Сторона Б». TapeSound [каталог для tape49.raw … tape51.raw] > TapeSound.csv
#include "../Source/Posadka35/PosadkaTapeSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaTape::Foley;
using F::Pcm;
constexpr int Rate=48000,Ms=Rate/1000,End=6000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::StartMs==350 && F::EarlyStopMs==1650 && F::CopyStopMs==4850);
static_assert(F::FirstMarkMs==5150 && F::SecondMarkMs==5500);

int Peak(const Pcm& A,int From,int To)
{
    int High=0;
    for (int I=From*2*Ms;I<To*2*Ms;++I) High=std::max(High,std::abs(int(A.at(I))));
    return High;
}

double Rms(const Pcm& A,int From,int To,int Ch)
{
    double Sum=0.;
    for (int I=From*Ms;I<To*Ms;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((To-From)*Ms));
}

void Verify(int Id,const Pcm& A,const Pcm& Garage)
{
    assert(F::SpanMs(Id)==End && A.size()==End*Ms*2 && A==F::Sound(Id));
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    const int Max=Peak(A,0,End);
    assert(Max<16000 && !Peak(A,0,4) && !Peak(A,End-4,End));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    assert(Stereo>.97*Ms*End);

    // После вычитания общего фона можно отличить мотор от уличного
    // шума, а выбег и щелчки диска от часов и капель у ворот.
    auto Deck=A;
    for (std::size_t I=0;I<A.size();++I) Deck[I]-=Garage.at(I);
    const int Stop=Id==49 ? 1650:4850;
    assert(!Peak(Deck,0,350) && Peak(Deck,350,355)>3900);
    for (int T=600;T+100<=Stop;T+=100)
    {
        assert(Rms(Deck,T,T+100,0)>250.);
        assert(Rms(Deck,T,T+100,1)>190.);
    }
    assert(Rms(Deck,600,1400,0)>1.15*Rms(Deck,600,1400,1));
    assert(Peak(Deck,Stop-30,Stop)<2000 && Peak(Deck,Stop,Stop+5)>5000);
    for (int Ch:{0,1})
    {
        const double Tail=Rms(Deck,Stop+144,Stop+169,Ch);
        assert(Tail>20. && Tail<Rms(Deck,Stop+55,Stop+80,Ch));
        assert(Rms(Deck,Stop+209,Stop+228,Ch)<10.);
    }
    assert(!Peak(Deck,Stop+235,5150));
    assert((Peak(Deck,5150,5156)>3000)==(Id>=50));
    assert((Peak(Deck,5500,5506)>3000)==(Id==51));
    for (int At:{5150,5500})
        if (Id>=(At==5150 ? 50:51))
            assert(Rms(Deck,At,At+60,1)>1.2*Rms(Deck,At,At+60,0));
    assert(!Peak(Deck,Id==49 ? 1885:Id==50 ? 5300:5640,End));

    std::printf("%d,%d,%zu,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",Id,End,A.size()/2,
        Peak(A,350,360),Peak(A,1650,1660),Peak(A,4850,4860),Peak(A,5150,5160),
        Peak(A,5500,5510),Max,32767-Max,Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    if (Argc==2) std::filesystem::create_directories(Argv[1]);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,48,52,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    const auto Garage=PosadkaBog::Foley::Sound(41);
    std::puts("cue,ms,frames,start_pcm,early_stop_pcm,copy_stop_pcm,first_pcm,second_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    Pcm Previous;
    for (int Id=49;Id<=51;++Id)
    {
        auto A=F::Sound(Id);
        Verify(Id,A,Garage);
        if (Id>49)
        {
            const int Until=Id==50 ? 1650:5500;
            assert(std::equal(A.begin(),A.begin()+Until*Ms*2,Previous.begin()));
        }
        if (Argc==2)
        {
            const auto Path=std::filesystem::path(Argv[1])/("tape"+std::to_string(Id)+".raw");
            std::ofstream Out(Path,std::ios::binary);
            Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
            Out.close();
            assert(Out.good());
        }
        Previous.swap(A);
    }
}
