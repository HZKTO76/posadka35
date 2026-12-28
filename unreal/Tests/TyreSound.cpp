// Звук шин ВАЗ-2114 без двигателя, удара кузова и окружения.
// Из unreal — c++ -O2 -std=c++20 Tests/TyreSound.cpp -o Saved/TyreSound
// Saved/TyreSound [папка для монофонического PCM16, 48 кГц]
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSound.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>
#include <limits>

namespace
{
using namespace BeadTest;
using PosadkaSound::TyreNoise;
using Audio=std::vector<std::int16_t>;
constexpr int N=TyreNoise::Samples;
static_assert(StepTime*TyreNoise::Rate==N);

Audio Run(Impact Hit,int Turn,int Hz,int Chunk)
{
    TyreNoise Sound;
    Rig R(3,1,0,Hit);
    Audio Pcm(Steps*N);
    const int Group=120/Hz;
    for (int K=0;K<Steps;K+=Group)
    {
        for (int J=0;J<Group;++J)
        {
            R.Step(K+J,Turn,Hit);
            const bool On=R.Supported;
            const bool Touch[4]={On,On,On,On};
            Sound.Step(R.D.Tyres,R.Spin,Touch,R.D.Spec.WheelRadius);
        }
        for (int I=0;I<Group*N;I+=Chunk)
            Sound.Mix(Pcm.data()+K*N+I,std::min(Group*N-I,Chunk));
    }
    return Pcm;
}

double RMS(const Audio& A,double From,double Until)
{
    double S=0.;
    const int Start=int(From*TyreNoise::Rate),Stop=int(Until*TyreNoise::Rate);
    for (int I=Start;I<Stop;++I) S+=double(A.at(I))*A.at(I);
    return std::sqrt(S/(Stop-Start));
}

void Rotation()
{
    const bool Ground[4]={true,true,true,true};
    double Phase[4]={};
    PosadkaTyres::Damage T;
    T.Pierce(1);
    T.Air[1]=0.;
    T.Carcass[1].Tear=1.;
    T.Carcass[1].Angle=1.6;
    for (double Direction:{-1.,1.})
    for (bool Landed:{false,true})
    {
        TyreNoise Sound;
        Sound.Reset(T);
        bool Touch[4]={true,Landed,true,true};
        constexpr double Pi=std::numbers::pi;
        // Начало на исправном участке. До удара 9,5 шагов, фаза меняет знак.
        Phase[1]=std::remainder(1.6+Pi*.5-Direction*.33*9.5,2.*Pi);
        Audio Pcm(50*N);
        for (int K=0;K<50;++K)
        {
            Sound.Step(T,Phase,Touch,.285);
            Sound.Mix(Pcm.data()+K*N,N);
            Phase[1]=std::remainder(Phase[1]+Direction*.33,2.*Pi);
        }
        const auto First=std::find_if(Pcm.begin(),Pcm.end(),[](auto X){return X!=0;})-Pcm.begin();
        if (Landed) Check(std::abs(First-10.5*N)<=1,"lost contact phase");
        else Check(First==50*N,"flap in flight");
        Sound.Reset(T);
        Audio Dry{-32768,-30000,-7,0,2,30000,32767};
        const auto Copy=Dry;
        for (int J=0;J<200;++J) Sound.Step(T,Phase,Ground,.285);
        Sound.Mix(Dry.data(),int(Dry.size()));
        Check(Dry==Copy,"stationary or restored tyre replayed its failure");
        Sound.Reset({});
        Sound.Step(T,Phase,Ground,.285);
        Sound.Mix(Dry.data(),int(Dry.size()));
        Check(Dry!=Copy && Dry[0]<0 && Dry.back()>0,"mixed signal wrapped");
        Sound.Reset({});
        Sound.Mix(Dry.data(),int(Dry.size()));
        Sound.Step({},Phase,Ground,.285);
        Sound.Mix(Pcm.data(),0);
        Audio Clean(2*N);
        Sound.Mix(Clean.data(),int(Clean.size()));
        Check(Clean==Audio(Clean.size()),"repair left queued samples");
    }
}
}

int main(int Argc,char** Argv)
{
    using namespace BeadTest;
    Rotation();
    if (Argc==2) std::filesystem::create_directories(Argv[1]);
    std::puts("scenario,peak_dbfs,rms_0_100ms_dbfs,rms_2_3s_dbfs,rms_5_6s_dbfs");
    for (auto Mode:{Impact::Stock,Impact::Spike,Impact::Sidewall,Impact::Kerb})
    {
        const int Turn=Mode==Impact::Kerb ? 0 : -2;
        const auto S=Run(Mode,Turn,120,400);
        Check(S==Run(Mode,Turn,60,137) && S==Run(Mode,Turn,30,256),"frame dependent synthesis");
        int Peak=0;
        for (int V:S) Peak=std::max(Peak,std::abs(V));
        if (Mode==Impact::Stock) { Check(!Peak,"healthy tyre noise"); continue; }
        const auto DB=[](double V){return V>0. ? 20.*std::log10(V/32768.) : -std::numeric_limits<double>::infinity();};
        std::printf("%s,%.2f,%.2f,%.2f,%.2f\n",Names[int(Mode)],DB(Peak),DB(RMS(S,0.,.1)),
                    DB(RMS(S,2.,3.)),DB(RMS(S,5.,6.)));
        Check(Peak>2000 && Peak<32767,"invalid level");
        if (!Turn) Check(RMS(S,5.,6.)==0.,"rolling noise while stopped");
        if (Argc==2)
        {
            const auto P=std::filesystem::path(Argv[1])/(std::string(Names[int(Mode)])+".pcm");
            std::ofstream Out(P,std::ios::binary);
            Out.exceptions(std::ios::badbit|std::ios::failbit);
            Out.write(reinterpret_cast<const char*>(S.data()),std::streamsize(S.size()*sizeof(S[0])));
        }
    }
}
