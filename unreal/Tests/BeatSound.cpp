// Из unreal/ — CLIPS=1 bash Tests/BeatSound.sh Content/PosadkaData Saved/BeatSound
#include "../Source/Posadka35/PosadkaBeatSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string_view>

namespace
{
using PosadkaSound::Master;
using PosadkaBeat::Phrase;
using PosadkaBeat::Echo;
using Pcm=std::vector<int16_t>;
constexpr int Ms=96,End=5200;

double Rms(const Pcm& Wave,int Begin,int Stop,int C=0)
{
    double Sum=0.;
    for (int I=Begin*Ms+C;I<Stop*Ms;I+=2)
    {
        const double V=Wave.at(I);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48*(Stop-Begin)));
}
int Peak(const Pcm& Wave,int Begin,int Stop)
{
    int Max=0;
    for (int I=Begin*Ms;I<Stop*Ms;++I) Max=std::max(Max,std::abs(int(Wave.at(I))));
    return Max;
}
Pcm Play(Pcm Bed,const Pcm& Reply,double At)
{
    assert(Bed.size()==End*Ms && Bed.size()==Reply.size());
    const int From=2*int(std::lround(At*48000.));
    assert(std::all_of(Reply.begin(),Reply.begin()+From+2,[](int V){return !V;}));
    for (int I=From;I<int(Bed.size());++I)
    {
        const int Sum=Bed[I]+int(Reply[I]);
        assert(std::abs(Sum)<30000);
        Bed[I]=int16_t(Sum);
    }
    assert(Bed[0]==0 && Bed[1]==0 && !Peak(Bed,End-1,End));
    return Bed;
}

void Check(const Master& Song)
{
    Master Missing;
    for (int L:{-1,0,3}) for (int M:{-1,0,4}) if (L || M)
        assert(Phrase(&Song,L,M).empty() && Echo(&Song,L,M,true).empty());
    assert(Echo(&Song,0,1,true,std::numeric_limits<double>::quiet_NaN()).empty());
    assert(Echo(&Song,0,1,true,std::numeric_limits<double>::infinity()).empty());
    assert(Echo(&Song,2,0,true,-1.)==Echo(&Song,2,0,true,2.4));
    assert(Echo(&Song,2,0,true,5.2)==Echo(&Song,2,0,true,4.2));
    std::puts("line,mix,hit,at_ms,duration_ms,peak,opening_rms,ducked_rms,end_left_rms,end_right_rms");
    for (int L=0;L<3;++L) for (int M=0;M<4;++M)
    {
        const auto Bed=Phrase(&Song,L,M),Dry=Phrase(nullptr,L,M);
        assert(Dry==Phrase(&Missing,L,M));
        assert(Rms(Bed,201,2000)>2.8*Rms(Bed,2400,4130));
        assert(Rms(Bed,201,2000)>1.8*Rms(Dry,201,2000));
        const int Tap=421+L*93;
        assert(Rms(Dry,Tap,Tap+97,1)>1.39*Rms(Dry,Tap,Tap+97));
        const auto No=Echo(&Song,L,M,false);
        assert(No==Echo(nullptr,L,M,false,3.6));
        assert(Peak(No,4627,4650)>3300 && !Peak(No,0,4200));
        const auto Yes=Echo(nullptr,L,M,true,3.);
        assert(Yes==Echo(&Missing,L,M,true,3.));
        assert(Rms(Yes,3028,3110)>1.39*Rms(Yes,3028,3110,1));
        assert(Peak(Yes,3593,3618)>1800);
        const auto Quiet=Play(Bed,No,4.2);
        assert(!Peak(Dry,2400,End));
        const auto Early=Echo(&Song,L,M,true,2.4);
        const auto Later=Echo(&Song,L,M,true,3.0);
        // После ответного жеста оба дубля снова совпадают с точностью до отсчёта.
        assert(std::equal(Early.begin()+4000*Ms,Early.end(),Later.begin()+4000*Ms));
        for (int T:{2400,3000,4200,0})
        {
            const double Start=T ? T*.001:4.2;
            const auto Out=T ? Play(Bed,Echo(&Song,L,M,true,Start),Start):Quiet;
            if (T)
            {
                assert(Rms(Out,4330,4930)>1.7*Rms(Quiet,4330,4930));
                // Повторное воспроизведение у одного и того же кадра на всех частотах.
                for (int Hz:{30,60,120})
                {
                    const double Frame=std::lround(Start*Hz)/double(Hz);
                    assert(Out==Play(Bed,Echo(&Song,L,M,true,Frame),Frame));
                }
            }
            std::printf("%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",L,M,int(T!=0),T ? T:4200,
                End,Peak(Out,0,End),Rms(Bed,201,2000),Rms(Bed,2400,4130),Rms(Out,4330,4930),Rms(Out,4330,4930,1));
        }
    }
    for (int Hz:{30,60,120})
    {
        const double At=4.2-1./Hz;
        Play(Phrase(nullptr,1,2),Echo(nullptr,1,2,true,At),At);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=2 && argc!=3) return 2;
    Master Song;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes(Master::Bytes);
    File.read(reinterpret_cast<char*>(Bytes.data()),Master::Bytes);
    assert(File && File.peek()==std::ifstream::traits_type::eof() && Song.Load(Bytes.data(),Master::Bytes));
    if (argc==2) {Check(Song);return 0;}
    const std::string_view Name=argv[2];
    const int Mix=Name=="private18" ? 0:Name=="duet18" || Name=="miss18" || Name=="dry18" ? 1:
        Name=="crowd18" ? 2:Name=="solo18" ? 3:-1;
    if (Mix<0) return 2;
    const auto* Recording=Name=="dry18" ? nullptr:&Song;
    const bool Hit=Name!="miss18";
    const double At=Hit ? 3.:4.2;
    const auto Out=Play(Phrase(Recording,1,Mix),Echo(Recording,1,Mix,Hit,At),At);
    return std::fwrite(Out.data(),2,Out.size(),stdout)==Out.size() ? 0:1;
}
