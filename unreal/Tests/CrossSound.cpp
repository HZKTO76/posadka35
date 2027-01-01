// №93. CrossSound [каталог для cross16.raw … cross23.raw] > cross-sound.csv
// Вывод RAW необязателен, стерео LR 48 кГц, int16 в порядке байтов машины.
#include "../Source/Posadka35/PosadkaCrossSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaCross::Foley;
using Audio=std::vector<int16_t>;
constexpr int Ms=48,Rate=48000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);

int Peak(const Audio& A,int Begin,int End)
{
    int Maximum=0;
    for (int I=2*Begin*Ms;I<2*End*Ms;++I)
        Maximum=std::max(Maximum,std::abs(int(A.at(I))));
    return Maximum;
}

double Rms(const Audio& A,int Begin,int End,int Ch)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Begin)*Ms));
}

void Check(int Id,int End,const char* Folder)
{
    const Audio A=F::Sound(Id);
    assert(A==F::Sound(Id) && End==F::SpanMs(Id));
    assert(A.size()==size_t(2*End*Ms));
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    const bool Loop=Id>=18 && Id<=21;
    const int Max=Peak(A,0,End),Spare=32767-32768*72/100-Max;
    int Stereo=0,Seam=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    assert(Stereo>.965*End*Ms && Spare>0 && Max>650);
    for (int Ch:{0,1})
    {
        // Вход и выход петли продолжают одну линейную интерполяцию.
        // Проверяем обе стороны склейки и отсутствие тишины перед ней.
        const size_t K=A.size()-2+Ch;
        const int Error=std::abs(A[Ch]-2*A[K]+A[K-2]);
        Seam=std::max(Seam,Error);
        if (Loop)
        {
            assert(Error<=2);
            assert(Rms(A,0,18,Ch)>42. && Rms(A,End-18,End,Ch)>42.);
        }
        else assert(!Peak(A,0,4) && !Peak(A,End-4,End));
        for (int At=100;At<End-355;At+=100) assert(Rms(A,At,At+100,Ch)>54.);
    }
    // Отделяем точечные события от мотора, ветра и потока.
    auto Fx=F::Detail::Outside(Id);
    for (size_t J=0;J<A.size();++J) Fx[J]=int16_t(A[J]-Fx[J]);
    if (Loop) assert(!Peak(Fx,0,End));
    if (Id==16 || Id==17)
    {
        assert(Peak(Fx,Id==16 ? 324:751,Id==16 ? 430:843)>1000);
        assert(Peak(Fx,3070,3943)>540 && Peak(Fx,5480,6117)>385);
    }
    if (Id==22 || Id==23)
    {
        assert(Peak(Fx,182,901)>510 && Peak(Fx,2772,3625)>900);
        assert(Peak(Fx,3626,4092)>475 && !Peak(Fx,4093,End));
    }
    if (Folder)
    {
        const auto File=std::filesystem::path(Folder)/("cross"+std::to_string(Id)+".raw");
        std::ofstream Out(File,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(int16_t)));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%s,%d,%d,%d,%.3f,%.3f,%d,%d,%d\n",Id,Id%2 ? "bridge":"tower",
        End,int(Loop),Max,Rms(A,0,End,0),Rms(A,0,End,1),Stereo,Seam,Spare);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,15,24,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    std::puts("cue,site,ms,loop,peak_pcm,rms_l,rms_r,stereo_frames,seam_error_pcm,spare_pcm");
    for (int Id=16;Id<=23;Id+=2)
    {
        const int End=Id==16 ? 9000:Id==20 ? 3000:6000;
        Check(Id,End,Folder);
        Check(Id+1,End,Folder);
        assert(F::Sound(Id)!=F::Sound(Id+1));
    }
}
