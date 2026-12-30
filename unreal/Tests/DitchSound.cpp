// c++ -std=c++20 -O2 -UNDEBUG Tests/DitchSound.cpp Source/Posadka35/PosadkaMaster.cpp -o /tmp/DitchSound
// /tmp/DitchSound Content/PosadkaStory/Music/r02.mp3 /tmp/beacon.raw /tmp/rescue.raw > /tmp/ditch.csv
// Pass "-" as the input to export the effects without music.
#include "../Source/Posadka35/PosadkaDitchSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;

double Rms(const Pcm& Wave,int Begin,int End)
{
    double E=0.;
    for (int I=2*Ms*Begin;I<2*Ms*End;++I) E+=double(Wave[I])*Wave[I];
    return std::sqrt(E/(2*Ms*(End-Begin)));
}

int Peak(const Pcm& Wave,int Begin,int End)
{
    int P=0;
    for (int I=2*Ms*Begin;I<2*Ms*End;++I) P=std::max(P,std::abs(int(Wave[I])));
    return P;
}

void Report(const Pcm& Wave,const char* Name,int Duration,int At,int Before,int After)
{
    assert(Wave.size()==2U*Duration*Ms);
    const int Top=Peak(Wave,0,Duration);
    assert(Top>1024 && Top<30000 && Rms(Wave,0,Duration)>70.);
    int Width=0,Jump=0;
    for (std::size_t I=0;I<Wave.size();I+=2)
        Width=std::max(Width,std::abs(Wave[I]-Wave[I+1]));
    assert(Width>90);
    for (int C=0;C<2;++C)
        Jump=std::max(Jump,std::abs(Wave[C]-Wave[Wave.size()-2+C]));
    assert(Jump<650);
    std::printf("%s,%d,%d,%d,%.2f,%d,%d,%.2f,%.2f,%d\n",Name,Duration,At,Top,
        Rms(Wave,0,Duration),Jump,Width,Rms(Wave,At-Before,At),Rms(Wave,At,At+After),Peak(Wave,At,At+After));
}

void Save(const char* File,const Pcm& Wave)
{
    std::ofstream Out(File,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Wave.data()),std::streamsize(Wave.size()*sizeof(int16_t)));
    Out.close();
    assert(Out);
}
}

int main(int argc,char** argv)
{
    using PosadkaDitch::Beacon;
    using PosadkaDitch::RescueAudio;
    if (argc!=1 && argc!=2 && argc!=4) return 2;
    const char* File=argc>=2 ? argv[1]:"Content/PosadkaStory/Music/r02.mp3";
    PosadkaSound::Master Song;
    const auto Dry=Beacon(nullptr);
    assert(Dry==Beacon(&Song));
    if (std::string_view(File)!="-")
    {
        std::ifstream In(File,std::ios::binary);
        std::vector<uint8_t> Bytes(Song.Bytes);
        In.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes);
        if (!In || In.peek()!=std::ifstream::traits_type::eof() || !Song.Load(Bytes.data(),Song.Bytes))
        {
            std::fprintf(stderr,"Failed to load r02 from %s\n",File);
            return 1;
        }
    }
    const auto Mix=Beacon(&Song),Pull=RescueAudio();
    assert(Mix==Beacon(&Song) && Pull==RescueAudio());
    assert(Mix.size()==768000 && Dry.size()==Mix.size() && Pull.size()==384000);
    std::puts("layer,duration_ms,cue_ms,peak,rms,seam_step,stereo_delta,before_rms,cue_rms,cue_peak");
    Report(Dry,"forest",8000,742,16,8);
    for (int At=742;At<8000;At+=800)
        assert(Peak(Dry,At,At+8)>5500 && Rms(Dry,At,At+6)>5*Rms(Dry,At-12,At));
    if (Song.Ready())
    {
        // Cancel the ambient bed. Nothing from the damaged cone during either dropout.
        Pcm Radio(Mix.size());
        for (std::size_t I=0;I<Mix.size();++I)
        {
            const int D=int(Mix[I])-int(Dry[I]);
            assert(std::abs(D)<30000);
            Radio[I]=int16_t(D);
        }
        assert(Rms(Radio,0,8000)>410.);
        for (int At:{2300,6300})
        {
            Report(Mix,"r02",8000,At,100,80);
            assert(Peak(Radio,At-149,At-20)==0);
            assert(Rms(Radio,At-292,At-205)>360. && Rms(Radio,At,At+80)>790.);
            assert(Rms(Mix,At,At+80)>4*Rms(Mix,At-110,At-20));
        }
        // The first sample of the loop comes from the continuation at 15.66 s.
        // Compare both sides of the seam to an independent uninterrupted render.
        Pcm Reference((8*48000+2)*2);
        Song.OnTheBet(Reference.data(),int(Reference.size()/2),7.66);
        PosadkaDitch::RoadsideAudio::Speaker Driver;
        for (int I=0;I<=8*48000;++I)
        {
            const double V=Driver.Step(I,.5*(Reference[2*I]+Reference[2*I+1]));
            if (I>=8*48000-1)
                for (int C=0;C<2;++C)
                    assert(std::abs(V-Radio[(2*I+C)%Radio.size()])<=1.);
        }
    }
    else assert(Mix==Dry);

    Report(Pull,"rescue",4000,1800,60,8);
    assert(Pull.front()==0 && Pull[1]==0 && !Pull.back() && !Pull[Pull.size()-2]);
    assert(Peak(Pull,1800,1801)>9700 && Peak(Pull,0,1800)<6800);
    assert(Rms(Pull,1800,1808)>7.*Rms(Pull,1740,1800));
    assert(Rms(Pull,2200,2590)>310. && Rms(Pull,2920,3520)>280.);
    if (argc==4) { Save(argv[2],Mix); Save(argv[3],Pull); }
}
