// Тот же удар, что в RimFrame. Сравнение с дорожкой без звука обода при
// неизменной траектории. Выход — 3 секунды звука колеса, PCM16, 48 кГц моно.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSound.h"
#include <cstdio>
#include <fstream>
#include <string_view>
#include <vector>

namespace
{
using namespace BeadTest;
using PosadkaSound::TyreNoise;
using Clip=std::vector<std::int16_t>;
constexpr int Block=TyreNoise::Samples,Edge=216,Next=311;

Clip Run(int Hz,int Chunk,bool Metal,bool Pair)
{
    Rig R(3,1,0,Impact::Sidewall);
    TyreNoise Audio;
    constexpr int Duration=360;
    const int Group=120/Hz;
    Clip Samples(Block*Duration);
    int Strikes=0;
    for (int K=0;K<Duration;K+=Group)
    {
        for (int Tick=K;Tick<K+Group;++Tick)
        {
            PosadkaDrive::Controls Keys;
            if (Tick>=60 && Tick<210) Keys.Steering=-1.;
            R.OnRoad(Keys,Tick==Edge ? .04 : Pair && Tick==Next ? .045 : 0.);
            std::array<double,4> Impulses{};
            for (int I=0;I<4;++I)
            {
                const double J=R.Arch.Wheel[I].RimImpulse;
                if (J>0.)
                {
                    Check(I==1 && (Tick==Edge || (Pair && Tick==Next)) && R.Supported,"wrong corner or duplicate strike");
                    ++Strikes;
                }
                if (Metal) Impulses[I]=J;
            }
            const bool Touch[4]={false,R.Supported,false,false};
            Audio.Step(R.D.Tyres,R.Spin,Touch,R.D.Spec.WheelRadius,Impulses);
        }
        for (int N=0;N<Block*Group;N+=Chunk)
            Audio.Mix(Samples.data()+K*Block+N,std::min(Chunk,Block*Group-N));
    }
    Check(Strikes==1+int(Pair),"missing rim sound event");
    return Samples;
}

int Peak(const Clip& S,int A,int B)
{
    int Maximum=0;
    for (int K=A;K<B;++K) Maximum=std::max(Maximum,std::abs(int(S.at(K))));
    return Maximum;
}

void Silence()
{
    TyreNoise Audio;
    PosadkaTyres::Damage T;
    T.SetRim(0,2);
    T.Pierce(1);
    T.Air[1]=0.;
    T.Rims[1].Fold(100.,.8,19.1,0,1.);
    double Spin[4]={};
    bool Touch[4]={};
    const std::array<double,4> Force{0.,120.,0.,0.};
    Clip Sound(Block*32);
    Audio.Reset(T);
    Audio.Step(T,Spin,Touch,.285,Force);
    Audio.Mix(Sound.data(),Block);
    Check(!Peak(Sound,0,Block),"metal sound while airborne");
    Touch[1]=true;
    Audio.Step(T,Spin,Touch,.285,Force);
    Audio.Mix(Sound.data(),Block);
    Check(Peak(Sound,0,Block)>5000,"no metal transient");
    Sound.assign(Block*32,0);
    Audio.Reset(T);
    for (int I=0;I<32;++I)
    {
        Audio.Step(T,Spin,Touch,.285);
        Audio.Mix(Sound.data()+I*Block,Block);
    }
    Check(!Peak(Sound,0,Block*32),"parked dent rings");
    Audio.Step(T,Spin,Touch,.285,Force);
    T.Restore();
    Audio.Reset(T);
    Audio.Mix(Sound.data(),Block);
    Check(!Peak(Sound,0,Block),"repair left a queued contact");
}
}

int main(int Argc,char** Argv)
{
    Silence();
    const bool Pair=Argc>1 && std::string_view(Argv[1])=="--pair";
    const auto S=Run(120,Block,true,Pair);
    Check(S==Run(30,137,true,Pair) && S==Run(60,256,true,Pair),"frame dependent rim audio");
    const auto B=Run(120,Block,false,Pair);
    int Previous=0;
    for (const int Tick:{Edge,Next})
    {
        if (Tick==Next && !Pair) break;
        const int On=Tick*Block,Off=On+TyreNoise::Rate/5;
        Check(std::equal(S.begin()+Previous,S.begin()+On,B.begin()+Previous),"sound outside impact");
        Check(S.at(On)!=B.at(On),"no impulse at contact time");
        Check(Peak(S,On,Off)>Peak(B,On,Off),"invalid impact peak");
        Previous=Off;
    }
    Check(std::equal(S.begin()+Previous,S.end(),B.begin()+Previous),"lingering impact");
    Check(Peak(S,0,int(S.size()))<32767,"audio clipping");
    std::puts("time_s,peak_without_rim,peak_with_rim");
    for (int K=0;K<360;++K)
        std::printf("%.9f,%d,%d\n",K*StepTime,Peak(B,K*Block,(K+1)*Block),Peak(S,K*Block,(K+1)*Block));
    if (Argc==2+int(Pair))
    {
        std::ofstream File(Argv[1+int(Pair)],std::ios::binary);
        File.exceptions(std::ios::badbit|std::ios::failbit);
        File.write(reinterpret_cast<const char*>(S.data()),std::streamsize(S.size()*sizeof(S[0])));
    }
}
