// c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG Tests/FinaleAudio.cpp -o /tmp/FinaleAudio
// /tmp/FinaleAudio [папка-для-WAV] > FinaleAudio.csv
#include "../Source/Posadka35/PosadkaFinaleAudio.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
using Track=PosadkaSound::FinaleTrack;
using PosadkaStory::Campaign;
using PosadkaStory::Ending;
using Samples=std::vector<std::int16_t>;
constexpr int Rate=Track::Rate,Channels=Track::Channels;
int At(double T) {return int(T*Rate+.5)*Channels;}
Campaign Scene(Ending E)
{
    Campaign C;
    C.Mode=PosadkaStory::Phase::Scene;
    C.Place=PosadkaStory::Stop::End;
    C.Final=E;
    C.Live=C.Tragedy();
    return C;
}

void Wave(const std::filesystem::path& File,const Samples& PCM)
{
    std::ofstream Out(File,std::ios::binary);
    const auto Word=[&](std::uint32_t V,int Bytes=2)
    {
        while (Bytes--) {Out.put(char(V&255u)); V>>=8;}
    };
    const auto Bytes=std::uint32_t(PCM.size()*2);
    Out<<"RIFF"; Word(36+Bytes,4); Out<<"WAVEfmt "; Word(16,4);
    Word(1); Word(Channels); Word(Rate,4); Word(Rate*Channels*2,4); Word(Channels*2);
    Word(16); Out<<"data"; Word(Bytes,4);
    for (auto S:PCM) Word(std::uint16_t(S));
    Out.close();
    assert(Out);
}

Samples Render(Campaign C,int Hz)
{
    Samples PCM;
    PCM.reserve(At(C.Duration()));
    Track Mix;
    std::array<std::int16_t,Track::Buffer*Channels> Packet;
    for (int Step=0;Step<32*Hz;++Step)
    {
        C.Time=double(Step)/Hz;
        const int Pending=(int(PCM.size())-At(C.Time))/Channels;
        assert(Track::Enabled(C,true) && Pending>=0 && Pending<=Track::Buffer);
        assert(Mix.Restart(C,Pending)==(Step==0));
        if (!Step) Mix.Start(C);
        const int Count=Mix.Fill(C,Pending,Packet.data());
        assert(Count>=0 && Pending+Count<=Track::Buffer);
        PCM.insert(PCM.end(),Packet.begin(),Packet.begin()+Count*Channels);
    }
    assert(int(PCM.size())==At(32.));
    assert(!PCM.front() && !PCM.back());
    return PCM;
}

double RMS(const Samples& PCM,double From,double To)
{
    double Sum=0.;
    for (int I=At(From);I<At(To);++I) Sum+=double(PCM[I])*PCM[I];
    return std::sqrt(Sum/(At(To)-At(From)));
}

void CheckResume(Campaign C,const Samples& PCM)
{
    Track Mix;
    std::array<std::int16_t,Track::Buffer*Channels> Packet{};
    assert(!Track::Enabled(C,false));
    Mix.Start(C);
    assert(Mix.Fill(C,Track::Buffer,Packet.data())==0);
    assert(Mix.Fill(C,0,Packet.data())==Track::Buffer);
    C.Time=19.4;
    assert(Mix.Restart(C,0));
    C.Time=24.;
    Mix.Start(C);
    assert(Mix.Fill(C,0,Packet.data())==Track::Buffer);
    assert(!Packet[0] && !Packet[1]);
    assert(std::equal(Packet.begin()+At(.01),Packet.end(),PCM.begin()+At(24.01)));
    C.Time=23.99;
    assert(Mix.Restart(C,Track::Buffer));
    C.Time=24.;
    const auto Previous=C.Final;
    C.Final=C.Final==Ending::Premiere ? Ending::SecondTake:Ending::Premiere;
    assert(Mix.Restart(C,Track::Buffer));
    C.Final=Previous;
    Mix={};
    C.Time=0.;
    Mix.Start(C);
    assert(Mix.Fill(C,0,Packet.data())==Track::Buffer);
    assert(std::equal(Packet.begin(),Packet.end(),PCM.begin()));
    C.Legacy=true;
    assert(!Track::Enabled(C,true));
    C.Legacy=false;
    C.Mode=PosadkaStory::Phase::Finished;
    assert(!Track::Enabled(C,true));
    C.Mode=PosadkaStory::Phase::Scene;
    for (double T:{-1.,32.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        C.Time=T;
        assert(!Track::Enabled(C,true));
    }
}

Samples CheckMixer(const Samples& Normal)
{
    using PosadkaStory::Job;
    auto C=Scene(Ending::Premiere);
    C.Together=C.Receipt=C.Live=true;
    C.Mix=Job::Broken;
    assert(C.WitnessStopsLive() && C.Resolve(2)==C.Final);
    auto Copy=C;
    const auto Bytes=C.Encode();
    assert(Copy.Decode(Bytes.data(),Bytes.size()));
    assert(!Copy.Advance(.01,{.Press=true}) && PosadkaStory::Finale(Copy));
    const auto PCM=Render(C,30);
    assert(PCM==Render(Copy,60));
    Copy.Lead=Copy.Partner();
    assert(PCM==Render(Copy,120));
    CheckResume(C,PCM);
    // Не подмешивать спецэффекты в обычную премьеру и не глушить площадь.
    assert(std::equal(PCM.begin(),PCM.begin()+At(8.),Normal.begin()));
    assert(std::equal(PCM.begin()+At(19.),PCM.end(),Normal.begin()+At(19.)));
    Samples Difference(PCM.size());
    for (std::size_t I=0;I<PCM.size();++I)
    {
        const int Delta=int(PCM[I])-Normal[I];
        assert(std::abs(Delta)<30000 && std::abs(int(PCM[I]))<30200);
        Difference[I]=std::int16_t(Delta);
    }
    const auto Meter=[&](double A,double B){return RMS(Difference,A,B);};
    // Выключается только линия. Шум площади остаётся в паузе.
    const auto PA=Meter(12.,13.),Drag=Meter(13.32,13.48),Gap=Meter(13.72,13.78);
    const auto Mic=Meter(15.,17.),Reply=Meter(18.12,18.16);
    assert(PA>1000. && Drag>PA && Gap<PA*.05 && RMS(PCM,13.72,13.78)>300.);
    assert(Mic>200. && Mic<PA*.6 && Reply>Mic*2.);
    assert(Meter(13.66,13.665)>Drag);
    std::cerr<<"Mixer Rescue delta RMS: PA="<<PA<<" slide="<<Drag<<" gap="<<Gap
             <<" mic="<<Mic<<" response="<<Reply<<'\n';
    // Пауза фокуса прямо во время движения фейдера. После шестимиллисекундного
    // входа волна совпадает до отсчёта с непрерывной дорожкой.
    Track Mix;
    C.Time=13.61;
    Mix.Start(C);
    std::array<std::int16_t,Track::Buffer*Channels> Packet{};
    assert(Mix.Fill(C,0,Packet.data())==Track::Buffer);
    assert(std::equal(Packet.begin()+At(.006),Packet.end(),PCM.begin()+At(C.Time)+At(.006)));
    assert(!Mix.Restart(C,Track::Buffer));
    C.Live=false;
    assert(Mix.Restart(C,Track::Buffer) && Render(C,60)==Normal);
    C.Live=true;
    C.Caught=true;
    assert(Mix.Restart(C,Track::Buffer) && Render(C,60)==Normal);
    C.Caught=false;
    C.Mix=Job::Missed;
    C.Keys=Job::Broken;
    assert(C.WitnessStopsLive() && Mix.Restart(C,Track::Buffer) && Render(C,60)==Normal);
    return PCM;
}

void Verify(Campaign C,const Samples& PCM,const char* Name)
{
    int Peak=0;
    for (auto S:PCM) Peak=std::max(Peak,std::abs(int(S)));
    assert(Peak<30200 && Peak>4000);
    const auto Level=[&](double A,double B){return RMS(PCM,A,B);};
    const double Road=Level(5.,6.),Brake=Level(17.4,19.1),Hit=Level(19.15,19.22);
    const double Pause=Level(19.61,21.58),Keys=Level(26.83,26.98);
    const double Tap1=Level(7.38,7.47),Tap2=Level(8.16,8.25),Scrape=Level(20.55,21.45);
    if (C.Tragedy())
    {
        assert(Brake>3*Road && Hit>Brake && Pause==0.);
        assert((Keys>Road)==(C.Final==Ending::UtyugAlone));
    }
    else
    {
        assert(Brake<2*Road && Hit<2*Road && Pause>0.);
        assert((Tap1>2*Road && Tap2>2*Road)==(C.Final==Ending::SecondTake));
        assert((Scrape>2*Road)==(C.Final==Ending::Premiere));
    }
    std::cout<<Name<<','<<Peak<<','<<Road<<','<<Brake<<','<<Hit<<','<<Pause<<','<<Keys<<','
             <<Tap1<<','<<Tap2<<','<<Scrape<<'\n';
}
}

int main(int argc,char** argv)
{
    assert(argc<=2);
    const bool Save=argc==2;
    const std::filesystem::path Folder=Save ? argv[1]:".";
    if (Save) std::filesystem::create_directories(Folder);
    assert(!Track::Enabled(Scene(Ending::Pending),true));
    std::cout<<"ending,peak,road_rms,brake_rms,impact_rms,pause_rms,keys_rms,tap1_rms,tap2_rms,scrape_rms\n";
    Samples Demo,FirstCrash;
    for (auto [Version,Name]:{std::pair{Ending::Premiere,"Premiere"},{Ending::SecondTake,"SecondTake"},
                              {Ending::TsarevAlone,"TsarevAlone"},{Ending::UtyugAlone,"UtyugAlone"}})
    {
        auto C=Scene(Version);
        const auto PCM=Render(C,30);
        assert(PCM==Render(C,60) && PCM==Render(C,120));
        CheckResume(C,PCM);
        Verify(C,PCM,Name);
        if (Version==Ending::Premiere)
        {
            const auto Rescue=CheckMixer(PCM);
            if (Save) Wave(Folder/"MixerRescue.wav",Rescue);
        }
        if (Version==Ending::TsarevAlone) FirstCrash=PCM;
        if (Version==Ending::UtyugAlone)
        {
            assert(!std::equal(PCM.begin()+At(19.15),PCM.begin()+At(19.6),FirstCrash.begin()+At(19.15)));
            assert(!std::equal(PCM.begin()+At(26.8),PCM.begin()+At(28.8),FirstCrash.begin()+At(26.8)));
        }
        if (!Save) continue;
        Wave(Folder/(std::string(Name)+".wav"),PCM);
        const double Begin=Version==Ending::Premiere ? 19.:Version==Ending::SecondTake ? 6.:16.;
        const double Duration=Version==Ending::UtyugAlone ? 13.:5.;
        const int Count=At(Duration),Edge=At(.08);
        for (int I=0;I<Count;++I)
        {
            const auto Gain=std::min({I,Count-I-1,Edge})/double(Edge);
            Demo.push_back(std::int16_t(PCM[At(Begin)+I]*Gain));
        }
    }
    if (Save) Wave(Folder/"FinaleAudio.wav",Demo);
}
