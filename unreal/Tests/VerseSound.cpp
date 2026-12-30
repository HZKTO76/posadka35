// c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -UNDEBUG Tests/VerseSound.cpp Source/Posadka35/PosadkaMaster.cpp -o /tmp/VerseSound
// /tmp/VerseSound [Content/PosadkaStory/Music/r02.mp3 [truth.raw excuse.raw]] > verse.csv
// Вместо пути к MP3 можно передать - для прогона только звуков площадки.
// Выгрузка LR PCM16 48 кГц с сохранённым ответом по крыше.
#include "../Source/Posadka35/PosadkaVerseSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using PosadkaVerse::TakeAudio;
using PosadkaVerse::RecorderAudio::Frames;
using PosadkaVerse::RecorderAudio::Ms;
using Pcm=std::vector<int16_t>;
using PosadkaSound::Master;

double Rms(const Pcm& B,int From,int To)
{
    double Energy=0.;
    for (int I=2*Ms*From;I<2*Ms*To;++I) Energy+=double(B[I])*B[I];
    return std::sqrt(Energy/(2*Ms*(To-From)));
}
int Peak(const Pcm& B,int From,int To)
{
    int High=0;
    for (int I=2*Ms*From;I<2*Ms*To;++I) High=std::max(High,std::abs(int(B[I])));
    return High;
}
Pcm Difference(const Pcm& A,const Pcm& B)
{
    assert(A.size()==B.size());
    Pcm Delta(A.size());
    for (int I=0;I<int(A.size());++I)
    {
        const int D=int(A[I])-int(B[I]);
        assert(D>=-32768 && D<=32767);
        Delta[I]=int16_t(D);
    }
    return Delta;
}

void Check(const Pcm& Mix,bool Music,bool Truth,bool Roof,const Pcm& Track)
{
    assert(Mix.size()==768000 && Mix[0]==0 && Mix[1]==0 && Mix.back()==0 && Mix[Mix.size()-2]==0);
    const int Top=Peak(Mix,0,8000);
    assert(Top<30000 && Rms(Mix,900,1700)>120. && Peak(Mix,260,267)>4100);
    for (int At:{2100,5400})
    {
        const double Quiet=Rms(Mix,At-45,At-16),Strike=Rms(Mix,At,At+8);
        assert(Strike>2.7*Quiet && Peak(Mix,At-1,At)<3800);
        assert(Peak(Mix,At,At+1)>9400);
        std::printf("%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f\n",Music,Truth,Roof,
            At,Top,Peak(Mix,At,At+8),Quiet,Strike,Rms(Track,0,8000));
    }
}

void Save(const char* Path,const Pcm& Mix)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(Mix.size()*sizeof(int16_t)));
    Out.close();
    assert(Out);
}
}

int main(int argc,char** argv)
{
    assert(argc==1 || argc==2 || argc==4);
    const char* Path=argc==1 ? "Content/PosadkaStory/Music/r02.mp3":argv[1];
    Master Song;
    const bool Load=std::string_view(Path)!="-";
    assert(TakeAudio(&Song,true,true)==TakeAudio(nullptr,true,true));
    if (Load)
    {
        std::ifstream In(Path,std::ios::binary);
        std::vector<uint8_t> Data(Master::Bytes);
        In.read(reinterpret_cast<char*>(Data.data()),Master::Bytes);
        if (!In || In.peek()!=std::ifstream::traits_type::eof() || !Song.Load(Data.data(),Master::Bytes))
        {
            std::fprintf(stderr,"Can't load r02 from %s\n",Path);
            return 1;
        }
    }
    Pcm Reference(Frames*2);
    if (Load) Song.OnTheBet(Reference.data(),Frames,0.);
    std::puts("r02,truth,roof,cue_ms,peak,cue_peak,before_rms,cue_rms,track_rms");
    for (bool Truth:{true,false})
    {
        for (bool Roof:{false,true})
        {
            const auto Fx=TakeAudio(nullptr,Truth,Roof);
            assert(Fx==TakeAudio(nullptr,Truth,Roof));
            Pcm Track(Frames*2);
            Check(Fx,false,Truth,Roof,Track);
            const auto Mix=TakeAudio(&Song,Truth,Roof);
            if (Load)
            {
                Track=Difference(Mix,Fx);
                // В сравнении с исходным дублем остаётся только мастер Царёва.
                assert(Peak(Track,0,334)==0 && Peak(Track,7630,8000)==0);
                assert(Rms(Track,0,8000)>55. && Peak(Track,0,8000)<3300);
                for (int I=2*Ms*700;I<2*Ms*1700;++I)
                    assert(Track[I]==std::lround(.29*Reference[I]));
                Check(Mix,true,Truth,Roof,Track);
            }
            else assert(Mix==Fx);
            if (Roof)
            {
                const auto Knock=Difference(Mix,TakeAudio(&Song,Truth,false));
                assert(Peak(Knock,0,6620)==0 && Peak(Knock,7238,8000)==0);
                assert(Peak(Knock,6620,6660)>4800 && Peak(Knock,6898,6950)>3700);
                if (argc==4) Save(argv[Truth ? 2:3],Mix);
            }
            if (Truth)
            {
                const auto Choice=Difference(Mix,TakeAudio(&Song,false,Roof));
                assert(Peak(Choice,0,2660)==0 && Peak(Choice,4923,8000)==0);
                assert(Rms(Choice,2800,4250)>780.);
            }
        }
    }
}
