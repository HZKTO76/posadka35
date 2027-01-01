// №93. StairsSound [каталог для stairs24.raw … stairs26.raw] > stairs-sound.csv
// Проверка самих отсчётов на выходе C++, стерео LR PCM16 48 кГц.
#include "../Source/Posadka35/PosadkaStairsSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaStairs::Foley;
using Audio=std::vector<int16_t>;
constexpr int Rate=48000,Ms=Rate/1000,End=9000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::DiscMs==884 && F::FirstMs==4600 && F::ReplyMs==5350 && F::SecondMs==6200);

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

void Verify(int Id,const char* Folder)
{
    const auto A=F::Sound(Id);
    assert(F::SpanMs(Id)==End && A.size()==2*Ms*End && A==F::Sound(Id));
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    const int Max=Peak(A,0,End);
    assert(Max>15000 && Max<20500 && !Peak(A,0,4) && !Peak(A,End-4,End));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    assert(Stereo>.97*End*Ms);
    for (int Ch:{0,1})
    {
        assert(Rms(A,0,End,Ch)>375.);
        assert(Rms(A,4200,4570,Ch)>100.);
        assert(Rms(A,8080,8300,Ch)>25.);
    }

    // До выстрела нет обработки уличного шума. Сверяем фон на паузах.
    const auto Street=PosadkaCross::Foley::Detail::Outside(16);
    assert(std::equal(A.begin(),A.begin()+179*2*Ms,Street.begin()));
    assert(std::equal(A.begin()+4200*2*Ms,A.begin()+4600*2*Ms,Street.begin()+4200*2*Ms));
    assert(Peak(A,879,884)<1750 && Peak(A,884,892)>4150 && Peak(A,1000,1006)>2400);
    for (int At:{1620,2300,2980,3660})
        assert(Rms(A,At+14,At+20,1)>800.);
    // В укрытии нет второго ряда шагов. При совместном выходе левая
    // подошва Утюга даёт добавочный удар вскоре после шага Царёва.
    for (int At:{2330,3000,3670}) assert((Rms(A,At+16,At+22,0)>950.)==(Id!=25));

    // Находим атаки по уровню без знания cue. Между ними и после
    // последнего падения постороннего выстрела быть не должно.
    std::vector<int> Found;
    for (int I=0;I<End;++I)
        if (Peak(A,I,I+1)>10000 && (Found.empty() || I-Found.back()>5)) Found.push_back(I);
    std::vector<int> Expected{4600};
    if (Id==26) Expected.push_back(5350);
    if (Id!=25) Expected.push_back(6200);
    assert(Found==Expected);
    for (int At:Found)
    {
        const int Near=At==5350 ? 0:1;
        assert(Peak(A,At-6,At)<2200 && Peak(A,At,At+1)>15000);
        assert(Rms(A,At,At+6,Near)>1.13*Rms(A,At,At+6,1-Near));
        // Дальний отзвук сначала у правого фасада, потом у левого.
        assert(Rms(A,At+157,At+163,1)>1.17*Rms(A,At+157,At+163,0));
        assert(Rms(A,At+219,At+225,0)>1.18*Rms(A,At+219,At+225,1));
    }
    assert(Peak(A,5400,5410)>3200 && Peak(A,5680,5690)>4500);
    assert((Peak(A,5290,5300)>3500)==(Id!=24));
    assert((Peak(A,7070,7080)>3200)==(Id!=25));
    assert((Peak(A,6890,6900)>3500)==(Id==26));
    assert((Peak(A,7200,7210)>4500)==(Id!=25));
    if (Folder)
    {
        const auto File=std::filesystem::path(Folder)/("stairs"+std::to_string(Id)+".raw");
        std::ofstream Out(File,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%d,%zu,%zu,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",Id,End,A.size()/2,
        Found.size(),Found.front(),Id==26 ? Found[1]:0,Id!=25 ? Found.back():0,
        Max,32767-Max,Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int I:{std::numeric_limits<int>::min(),-1,0,23,27,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(I) && F::Sound(I).empty());
    std::puts("cue,ms,frames,shots,first_ms,reply_ms,second_ms,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    for (int I=24;I<=26;++I) Verify(I,Folder);
}
