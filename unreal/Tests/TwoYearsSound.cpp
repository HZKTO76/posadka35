// №93. TwoYearsSound [каталог для gate37.raw] > two-years-sound.csv
// Проверка событий эпилога в стерео PCM16 LR 48 кГц, без UE и звуковой карты.
#include "../Source/Posadka35/PosadkaTwoYearsSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>

namespace
{
namespace F=PosadkaTwoYears::Foley;
using Audio=std::vector<int16_t>;
constexpr int Rate=48000,Ms=Rate/1000,End=12000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::StartMs==400 && F::StopMs==2000 && F::TouchMs==7390);
static_assert(F::FirstMs==10220 && F::SecondMs==10540);

int Peak(const Audio& A,int Begin,int Stop)
{
    int Max=0;
    for (int I=2*Ms*Begin;I<2*Ms*Stop;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Audio& A,int Begin,int Stop,int Ch)
{
    double Sum=0.;
    for (int I=Ms*Begin;I<Ms*Stop;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((Stop-Begin)*Ms));
}

void Contacts(const Audio& A)
{
    // До начала хода тихо. Ролики слышны и между стыками направляющей.
    assert(Peak(A,0,400)<1600 && Peak(A,400,407)>5000);
    for (int At:{830,1140,1450,1820})
        assert(Rms(A,At,At+30,0)>2.*Rms(A,7950,8100,0));
    assert(Peak(A,1980,2000)<1500 && Peak(A,2000,2007)>5500);
    assert(Rms(A,2000,2035,0)>1.35*Rms(A,2000,2035,1));

    // Восемь шагов Царёва слева, два шага Утюга навстречу и три
    // при развороте к машине. Последние две лежат за десятью секундами.
    for (int I=0;I<8;++I)
    {
        const int At=2210+610*I;
        assert(Peak(A,At,At+55)>1500);
        assert(Rms(A,At,At+50,0)>1.04*Rms(A,At,At+50,1));
    }
    for (int At:{5760,6370,9440,10050,10660})
    {
        assert(Peak(A,At,At+55)>950);
        assert(Rms(A,At,At+50,1)>1.09*Rms(A,At,At+50,0));
    }

    // Приветствие по центру кадра. Нет второго удара при размыкании рук.
    assert(Peak(A,7340,7390)<1400 && Peak(A,7390,7394)>4200 && Peak(A,7520,7600)<1400);
    const double Balance=Rms(A,7390,7404,0)/Rms(A,7390,7404,1);
    assert(Balance>.95 && Balance<1.05);

    // Две вспышки справа, один привод тяг центрального замка.
    for (int At:{10220,10540})
    {
        assert(Peak(A,At-5,At)<1450 && Peak(A,At,At+3)>2600);
        assert(Rms(A,At,At+6,1)>1.32*Rms(A,At,At+6,0));
    }
    assert(Peak(A,10317,10323)>4100 && Peak(A,10637,10643)<1700);
    assert(Rms(A,10250,10300,1)>2.3*Rms(A,10570,10620,1));
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,36,38,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    const auto A=F::Sound(37);
    assert(A==F::Sound(37) && F::SpanMs(37)==End && A.size()==2*Ms*End);
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,End);
    assert(Max>6000 && Max<18000 && Stereo>.97*End*Ms);
    assert(!Peak(A,0,4) && !Peak(A,End-4,End));
    for (int Ch:{0,1})
        assert(Rms(A,11100,11400,Ch)>45. && Rms(A,11100,11400,Ch)<350.);
    Contacts(A);
    if (Argc==2)
    {
        const std::filesystem::path Folder(Argv[1]);
        std::filesystem::create_directories(Folder);
        std::ofstream Out(Folder/"gate37.raw",std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::puts("cue,ms,frames,slide_pcm,stop_pcm,greeting_pcm,relay1_pcm,relay2_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    std::printf("37,%d,%zu,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",End,A.size()/2,
        Peak(A,400,407),Peak(A,2000,2007),Peak(A,7390,7394),Peak(A,10220,10223),
        Peak(A,10540,10543),Max,32767-Max,Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}
