// Из unreal/. DelightsSound 4 25 выдаёт PCM16 LR, без аргументов — проверку и CSV.
#include "../Source/Posadka35/PosadkaDelightsSound.h"
#include <cassert>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaDelights::Foley;
using Pcm=std::vector<int16_t>;
using Master=PosadkaSound::Master;
using Balcony=PosadkaSteps::Foley::Event;

bool Load(Master& Song)
{
    std::ifstream File("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    std::vector<uint8_t> Bytes(Song.Bytes);
    if (!File.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes) || File.peek()!=EOF) return false;
    return Song.Load(Bytes.data(),Song.Bytes);
}

double Rms(const Pcm& A,int Ch,int Start,int Stop)
{
    double Energy=0.;
    for (int I=Start*48;I<Stop*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/((Stop-Start)*48));
}

void CheckTape(const Master& Song,const std::vector<Pcm>& Mix)
{
    // Сравнение по отсчётам с одноимённой записью №29. До первого
    // отражения от стены атаки совпадают без допуска даже в один отсчёт.
    const auto& Clean=Mix[int(Event::Clean)];
    assert(Clean==Sound(Event::Clean,&Song,63));
    const auto Bed=Sound(Balcony::Clean,&Song);
    const auto HallDry=Sound(Event::Clean);
    const auto ReelDry=Sound(Balcony::Clean);
    double Return=0.;
    for (size_t I=0;I<Bed.size();++I)
    {
        const int Tail=Clean[I]-Bed[I]-HallDry[I]+ReelDry[I];
        if (I<19*96) assert(!Tail);
        Return+=double(Tail)*Tail;
    }
    assert(Return/Bed.size()>110.*110.);
    for (unsigned Late=0;Late<64;++Late)
    {
        const auto Count=Sound(Event::Count,&Song,Late);
        const auto Duet=Sound(Event::Duet,&Song,Late);
        const auto Steps=Sound(Balcony::Voice,&Song,Late);
        assert(Count.size()==Clean.size() && Duet.size()==Count.size());
        for (int K=0;K<6;++K)
        {
            const int At=920+760*K+((Late & (1u<<K)) ? 165:0);
            bool Started=false;
            for (int I=(At-85)*96;I<(At+19)*96;++I)
            {
                const int Delta=Count[I]-Clean[I];
                assert(Delta==Steps[I]-Bed[I]);
                if (I<At*96) assert(!Delta);
                if (I<(At+5)*96 && std::abs(Delta)>1530) Started=true;
            }
            assert(Started);
            if (K>0)
                for (int I=At*96;I<(At+194)*96;++I) assert(Duet[I]==Count[I]);
        }
        // В ранней части дуэта присутствует и шум комнаты из №28.
        for (int At:{180,460})
        {
            double Impact=0.,Quiet=0.;
            for (int I=0;I<39*96;++I)
            {
                const int A=96*At+I,B=A-59*96;
                Impact+=std::abs(Duet[A]-Count[A]);
                Quiet+=std::abs(Duet[B]-Count[B]);
            }
            assert(Impact>3.*Quiet);
        }
        // Задержка на первом шаге слышна, в том числе поверх последних шумов комнаты.
        for (int I=885*96;I<1260*96;++I)
            assert(std::abs((Duet[I]-Count[I])-(Mix[4][I]-Mix[2][I]))<=2);
        assert(std::equal(Clean.begin()+5400*96,Clean.end(),Count.begin()+5400*96));
        assert(std::equal(Clean.begin()+5400*96,Clean.end(),Duet.begin()+5400*96));
    }
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Doors","Case","Count","Clean","Duet","Take","Give","Keep","Solo","Bell","Miss"};
    constexpr int Length[]={2400,1740,6000,6000,6000,1380,3000,3000,3000,860,1630};
    constexpr int N=sizeof(Names)/sizeof(*Names);
    static_assert(N==int(Event::Miss)+1);
    Master Song;
    if (argc!=1)
    {
        if (argc>3) return 2;
        unsigned Late=0;
        if (argc==3)
        {
            const std::string_view S=argv[2];
            const auto End=S.data()+S.size();
            const auto Value=std::from_chars(S.data(),End,Late);
            if (Value.ec!=std::errc{} || Value.ptr!=End || Late>63) return 2;
        }
        for (int I=0;I<N;++I)
            if (std::string_view(argv[1])==std::to_string(I) || std::string_view(argv[1])==Names[I])
            {
                if (I>=2 && I<=4 && !Load(Song)) return 3;
                const auto Clip=Sound(Event(I),&Song,Late);
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(N)).empty());
    assert(Sound(Event::Count,&Song,25)==Sound(Event::Count,nullptr,25));
    assert(Load(Song) && Song.Ready());
    std::vector<Pcm> Seen;
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,r02,steps,knocks");
    for (int I=0;I<N;++I)
    {
        const Event Cue=Event(I);
        const auto Clip=Sound(Cue,&Song);
        assert(Clip==Sound(Cue,&Song) && Clip.size()%96==0);
        const int Ms=int(Clip.size()/96);
        assert(Ms==Length[I]);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        Seen.push_back(Clip);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        const bool Tape=Cue>=Event::Count && Cue<=Event::Duet;
        assert(Tape==(Clip!=Sound(Cue)));
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R,
            Tape,Tape && Cue!=Event::Clean ? 6:0,Cue==Event::Duet ? 2:0);
        assert(L>=80. && R>=80. && Peak>1250 && Peak<27500);
        if (Cue==Event::Doors) assert(Rms(Clip,0,115,212)>2.*Rms(Clip,0,1840,2130));
        if (Cue==Event::Case) assert(Rms(Clip,1,897,950)>3.*Rms(Clip,1,19,63));
        if (Cue==Event::Take)
        {
            assert(Rms(Clip,0,105,210)>Rms(Clip,1,105,210));
            assert(Rms(Clip,0,1033,1141)<Rms(Clip,1,1033,1141));
        }
        if (Cue==Event::Solo) assert(Rms(Clip,1,2040,2650)>3.*Rms(Seen[6],1,2040,2650));
        if (Cue==Event::Bell) assert(Rms(Clip,1,52,173)>5.*Rms(Clip,1,682,838));
        if (Cue==Event::Miss) assert(Rms(Clip,0,463,501)>1280.);
    }
    CheckTape(Song,Seen);
    std::fprintf(stderr,"DelightsSound: 8 effects, 3 x 6s, all 64 timing masks from r02 checked\n");
}
