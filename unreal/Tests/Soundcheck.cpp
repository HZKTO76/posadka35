// Из unreal/ — bash Tests/Soundcheck.sh /tmp/soundcheck
// Моделируем PlayChapterSignal: один непрерывный стереофон и три
// запуска ответа с отбрасыванием уже прозвучавших кадров.
#include "../Source/Posadka35/PosadkaSoundcheck.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>

namespace
{
using namespace PosadkaSoundcheck;
using PosadkaSound::Master;
using Booth::Pcm;
constexpr int Hz=48000;

double Rms(const Pcm& Wave,int From,int Length,int Channel)
{
    double Sum=0.;
    for (int I=From*48;I<(From+Length)*48;++I)
    {
        const double A=Wave.at(2*I+Channel);
        Sum+=A*A;
    }
    return std::sqrt(Sum/(Length*48));
}
int Peak(const Pcm& Wave,int From,int Length)
{
    int Top=0;
    for (int I=From*96;I<(From+Length)*96;++I) Top=std::max(Top,std::abs(int(Wave.at(I))));
    return Top;
}
void Save(const char* Name,const Pcm& Wave)
{
    std::ofstream Out(Name,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Wave.data()),std::streamsize(Wave.size()*2));
    Out.close();
    assert(Out);
}

void Boundary(bool Tape)
{
    Set S;
    assert(!S.Active && !S.Advance(.1,true) && !S.Success());
    S.Start(Tape);
    for (double Dt:{0.,-.1,std::nan(""),std::numeric_limits<double>::infinity()})
        assert(!S.Advance(Dt,true) && !S.T && !S.Hits);
    assert(!S.Advance(1.,true) && S.T==.1 && !S.Hits);
    for (int I=0;I<3;++I)
    {
        S.Start(Tape);
        S.T=S.At(I)-.1;
        assert(!S.Advance(.09,true) && !S.Hits && !S.Window());
        assert(!S.Advance(.01,true) && S.Hits==(1<<I) && !S.Window());
        S.Start(Tape);
        S.T=S.At(I)+S.Width-.01;
        assert(S.Window()==(1<<I) && S.Resolved()==I);
        assert(!S.Advance(.1,true) && S.Hits==(1<<I) && S.Resolved()==I+1);
        S.Start(Tape);
        S.T=S.At(I)+S.Width;
        assert(!S.Window() && !S.Advance(.02,true) && !S.Hits);
    }
    S.Start(!Tape);
    assert(!S.T && !S.Hits && S.Active && S.Tape!=Tape && !S.Resolved());
    assert(Answer(nullptr,S,-1).empty() && Answer(nullptr,S,0).empty() && Answer(nullptr,S,3).empty());
}

Pcm Run(const Master& Song,const Pcm& Background,bool Tape,int Mask,int Fps)
{
    Set S;
    S.Start(Tape);
    Pcm Mix=Background;
    int Count=0,Visible[3]{};
    double Left[3]{},Right[3]{};
    for (int I=0;I<10*Fps;++I)
    {
        const int Step=S.Resolved();
        const bool Prompt=S.Window()!=0;
        if (Prompt) ++Visible[Step];
        // Только нажатия по видимой метке. Промах — нажатие до открытия.
        bool Press=false;
        if (Step<3)
        {
            const double Target=S.At(Step)+((Mask&(1<<Step)) ? .28:-.17);
            Press=I==int(std::lround(Target*Fps));
        }
        const bool Done=S.Advance(1./Fps,Press);
        assert(Done==(I==10*Fps-1));
        if (S.Resolved()==Step) continue;
        assert(S.Resolved()==Step+1 && Step==Count);
        const auto Layer=Answer(&Song,S,Step);
        const int Begin=2*int(S.T*Hz),End=int(Layer.size());
        const int Mark=S.MarkMs(Step)+Booth::ReplyMs;
        assert(End<=int(Mix.size()) && Begin<End && !Peak(Layer,0,Mark));
        if (Step<2) assert(End/96<S.MarkMs(Step+1)+700);
        assert(Peak(Layer,Mark,190)>2400 && !Layer[End-1] && !Layer[End-2]);
        Left[Step]=Rms(Layer,Mark+260,680,0);
        Right[Step]=Rms(Layer,Mark+260,680,1);
        if (!(Mask&(1<<Step))) assert(!Left[Step] && !Right[Step]);
        else if (Step==0) assert(Left[0]>3*Right[0]);
        else if (Step==1) assert(Right[1]>3*Left[1]);
        else assert(Left[2]>150. && Right[2]>150.);
        for (int J=Begin;J<End;++J)
        {
            const int Sum=int(Mix[J])+int(Layer[J]);
            assert(Sum>=-32767 && Sum<=32767);
            Mix[J]=int16_t(Sum);
        }
        ++Count;
    }
    assert(!S.Active && S.T==10. && S.Hits==Mask && Count==3 && S.Success()==(Mask==7));
    assert(!S.Advance(.02,true) && S.Hits==Mask);
    for (int J=0;J<3;++J) assert(Visible[J]>=Fps/5);
    const int Top=Peak(Mix,0,10000);
    assert(Top<30000 && !Mix.front() && !Mix.back() && Rms(Mix,500,9300,0)>500.);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n",
        Fps,Tape,Mask,S.Success(),Visible[0],Visible[1],Visible[2],Top,
        Left[0],Right[0],Left[1],Right[1],Left[2],Right[2]);
    return Mix;
}
}

int main(int argc,char** argv)
{
    assert(argc==2 || argc==4);
    Master Song;
    std::ifstream Source(argv[1],std::ios::binary);
    std::vector<uint8_t> Data(Master::Bytes);
    Source.read(reinterpret_cast<char*>(Data.data()),Master::Bytes);
    assert(Source && Source.peek()==std::ifstream::traits_type::eof() && Song.Load(Data.data(),Master::Bytes));
    std::puts("fps,tape,hits,success,visible_a,visible_b,visible_pair,peak,rms_a_l,rms_a_r,rms_b_l,rms_b_r,rms_pair_l,rms_pair_r");
    for (bool Tape:{false,true})
    {
        Boundary(Tape);
        const auto Background=Bed(&Song,Tape);
        const auto Cues=Bed(nullptr,Tape);
        const Master Missing;
        assert(Cues==Bed(&Missing,Tape));
        assert(Background.size()==2*Hz*10 && Background!=Cues);
        Set S;
        S.Start(Tape);
        for (int I=0;I<3;++I)
        {
            const int At=S.MarkMs(I);
            assert(Peak(Cues,At,25)>4000);
            assert(Peak(Background,At,25)>3800);
            // Потеря UFS не убирает подсказку и физический ответ.
            S.T=S.At(I)+S.Width;
            S.Hits=1<<I;
            const auto Strike=Answer(nullptr,S,I);
            S.Hits=0;
            const auto Fault=Answer(&Missing,S,I);
            assert(Strike!=Fault && Peak(Strike,At+Booth::ReplyMs,60)>2400);
            assert(Peak(Fault,At+Booth::ReplyMs,60)>2400);
        }
        Pcm WithoutFriend;
        for (int Mask=0;Mask<8;++Mask)
        {
            const auto Mix=Run(Song,Background,Tape,Mask,30);
            for (int Fps:{60,120}) assert(Mix==Run(Song,Background,Tape,Mask,Fps));
            if (Mask==5) WithoutFriend=Mix;
            if (Mask==7)
            {
                // Промах Утюга меняет только окно второго кабинета.
                const int Begin=(S.MarkMs(1)+Booth::ReplyMs)*96;
                const int End=Begin+Booth::LengthMs*96;
                assert(WithoutFriend!=Mix && std::equal(Mix.begin(),Mix.begin()+Begin,WithoutFriend.begin()));
                assert(std::equal(Mix.begin()+End,Mix.end(),WithoutFriend.begin()+End));
            }
            if (argc==4 && Tape && (Mask==5 || Mask==7)) Save(argv[Mask==7 ? 2:3],Mix);
        }
    }
}
