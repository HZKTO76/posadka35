// Из unreal/ — CLIPS=1 bash Tests/RowSound.sh /tmp/row
#include "../Source/Posadka35/PosadkaRowSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using namespace PosadkaRow;
using PosadkaSound::Master;
using Venue::Pcm;
constexpr int Samples=96; // стереосэмплов в 1 мс

double Rms(const Pcm& Wave,int From,int To,int Channel=0)
{
    double Sum=0.;
    for (int I=From*Samples+Channel;I<To*Samples;I+=2)
    {
        const double V=Wave.at(I);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48*(To-From)));
}
int Peak(const Pcm& Wave,int From,int To)
{
    int Top=0;
    for (int I=From*Samples;I<To*Samples;++I) Top=std::max(Top,std::abs(int(Wave.at(I))));
    return Top;
}
void Add(Pcm& Base,const Pcm& Layer,int At)
{
    assert(Base.size()==Layer.size() && !Peak(Layer,0,At));
    for (int I=At*Samples;I<int(Base.size());++I)
    {
        const int V=int(Base[I])+Layer[I];
        assert(std::abs(V)<30000);
        Base[I]=int16_t(V);
    }
}
void Report(const char* Scene,int Pick,bool Passed,const Pcm& Result)
{
    const int End=int(Result.size())/Samples;
    const int Top=Peak(Result,0,End);
    assert(!Peak(Result,End-1,End) && !Result[0] && !Result[1] && Top>4200 && Top<30000);
    std::printf("%s,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",Scene,Pick,Passed,End,Top,
        Rms(Result,300,5700),Rms(Result,300,5700,1),Rms(Result,7000,8500),Rms(Result,7000,8500,1));
}

// Моделируем переход с личной трубки на громкую связь в момент закрытия окна.
Pcm Replay(Pcm Private,int Fps)
{
    const auto Speaker=Call(1),Record=Capture();
    const int At=int(std::ceil(6.7*Fps))*48000/Fps*2;
    std::copy(Speaker.begin()+At,Speaker.end(),Private.begin()+At);
    Add(Private,Record,At/Samples);
    return Private;
}

void Check(const Master& Song)
{
    const Master Missing;
    for (int Bad:{0,4})
        assert(Front(&Song,Bad,false).empty() && Handoff(Bad).empty() && Call(Bad).empty());
    std::puts("scene,pick,success,duration_ms,peak,rms_300_5700_L,rms_300_5700_R,rms_7000_8500_L,rms_7000_8500_R");
    const auto Dry=Front(nullptr,1,false);
    assert(Dry==Front(&Missing,1,false) && Peak(Dry,5800,5830)>4400);
    const auto Quiet=Front(&Song,1,true);
    assert(!Peak(Quiet,8460,12000) && Quiet==Front(&Song,3,true));
    Report("refusal",1,false,Quiet);
    for (int Pick:{1,2,3})
    {
        const auto Base=Front(&Song,Pick,false);
        assert(Base.size()==12000*Samples && Rms(Base,300,5700)>3.*Rms(Dry,300,5700));
        assert(std::equal(Base.begin()+5800*Samples,Base.end(),Dry.begin()+5800*Samples));
        assert(std::equal(Base.begin(),Base.begin()+7350*Samples,Quiet.begin()));
        if (Pick==2) assert(Base==Front(&Song,2,true));
        assert(Peak(Base,6495,6510)>2500 && Peak(Base,6773,6790)>2500);
        const auto Layer=Handoff(Pick);
        assert(!Peak(Layer,0,7350) && Peak(Layer,7350,7370)>3900);
        Report("front",Pick,false,Base);
        Pcm Result;
        for (int Hz:{30,60,120})
        {
            Pcm Mixed=Base;
            Add(Mixed,Layer,int(std::ceil(7.1*Hz))*1000/Hz);
            assert(Result.empty() || Result==Mixed);
            Result=std::move(Mixed);
        }
        if (Pick==2) assert(!Peak(Layer,9900,12000));
        else assert(Peak(Layer,10000,11600)>1500);
        if (Pick==3) assert(Peak(Layer,9242,9260)>5300);
        Report("front",Pick,true,Result);
    }
    const auto Open=Call(1),Personal=Call(2),Arm=Call(3);
    assert(Open.size()==10000*Samples && Arm==Personal && Open!=Personal);
    assert(!Rms(Personal,0,10000,1) && Rms(Open,6000,6500,1)>Rms(Open,6000,6500));
    assert(Peak(Open,6000,6050)>3300 && Peak(Open,6195,6230)>2800 && Peak(Personal,5900,6500)<1050);
    const auto Saved=Replay(Arm,30),Layer=Capture();
    assert(Saved==Replay(Arm,60) && Saved==Replay(Arm,120));
    assert(!Peak(Layer,0,6820) && Peak(Layer,6820,6850)>4200 && Peak(Layer,7210,7230)>2800);
    assert(std::equal(Saved.begin(),Saved.begin()+6700*Samples,Personal.begin()));
    Report("call",1,false,Open);
    Report("call",2,false,Personal);
    Report("call",3,true,Saved);
}
}

int main(int argc,char** argv)
{
    assert(argc==2 || argc==3);
    Master Song;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes(Master::Bytes);
    File.read(reinterpret_cast<char*>(Bytes.data()),Master::Bytes);
    assert(File && File.peek()==std::ifstream::traits_type::eof() && Song.Load(Bytes.data(),Master::Bytes));
    if (argc==2) {Check(Song);return 0;}
    const std::string_view Clip=argv[2];
    Pcm Result;
    if (Clip=="mix13") { Result=Front(&Song,3,false);Add(Result,Handoff(3),7100); }
    else if (Clip=="refusal13") Result=Front(&Song,1,true);
    else if (Clip=="speaker14") Result=Call(1);
    else if (Clip=="private14") Result=Call(2);
    else if (Clip=="record14") Result=Replay(Call(3),60);
    else return 2;
    return std::fwrite(Result.data(),2,Result.size(),stdout)==Result.size() ? 0:1;
}
