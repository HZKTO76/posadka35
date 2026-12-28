// Из unreal/ — c++ -std=c++20 -O3 Tests/BareSound.cpp -o Saved/Bare/sound/BareSound
// Saved/Bare/sound/BareSound Saved/Bare/drive/trace.csv Saved/Bare/sound/fr.pcm > Saved/Bare/sound/fr.csv
// ВАЗ-2114, FR. Только выход TyreNoise, PCM16 моно 48 кГц. Кадр 0 — до удара.
// Метки времени относятся к началу аудиоблока соответствующего шага.
#include "../Source/Posadka35/PosadkaTyreSound.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <stdexcept>

namespace
{
using PosadkaSound::TyreNoise;
using PosadkaTyres::Damage;
using Clip=std::vector<std::int16_t>;
constexpr int N=TyreNoise::Samples;
static_assert(N==400 && TyreNoise::Rate==48000);

void Check(bool Ok,const char* Message)
{
    if (!Ok) throw std::runtime_error(Message);
}

struct Frame
{
    Damage T;
    double Spin=0.,Impulse=0.,Slip=0.;
    bool Touch=false;
};

std::vector<Frame> Load(const char* File)
{
    std::ifstream Input(File);
    std::string Line;
    Check(bool(std::getline(Input,Line)),"missing BareDrive trace");
    std::vector<std::string> Keys;
    std::istringstream Header(Line);
    for (std::string Key; std::getline(Header,Key,',');) Keys.push_back(Key);
    std::vector<Frame> Frames;
    while (std::getline(Input,Line))
    {
        std::istringstream Stream(Line);
        std::vector<std::string> Fields;
        for (std::string Field;std::getline(Stream,Field,',');) Fields.push_back(Field);
        const auto Get=[&](const char* Name)
        {
            auto Key=std::find(Keys.begin(),Keys.end(),Name);
            Check(Key!=Keys.end(),"missing column");
            const double V=std::stod(Fields.at(Key-Keys.begin()));
            Check(std::isfinite(V),"invalid telemetry");
            return V;
        };
        Check(Get("tick")==double(Frames.size()) && std::abs(120.*Get("time_s")-Get("tick"))<1.e-6,
              "non-contiguous trace");
        auto& F=Frames.emplace_back();
        auto& T=F.T;
        T.StockFlange[0]=Get("flange_cm");
        T.Air[1]=Get("pressure");
        T.Carcass[1].Tear=Get("tear");
        T.Carcass[1].Angle=Get("tear_angle_rad");
        T.Bead[1].Shift=Get("bead_shift");
        T.Bead[1].Angle=Get("bead_angle_rad");
        T.Bead[1].Arc=Get("bead_half_arc_rad");
        T.Belt[1].Wear=Get("wear");
        Check(double(T.Bare(1))==Get("bare"),"wrong separation state");
        F.Touch=Get("load_n")>0.;
        F.Spin=Get("spin");
        F.Impulse=Get("impulse_ns");
        F.Slip=Get("metal_slip_mps");
    }
    return Frames;
}

Clip Run(const std::vector<Frame>& Frames,int Hz,int Chunk)
{
    TyreNoise Sound;
    const int Group=120/Hz,Steps=int(Frames.size());
    Clip Samples(Steps*N);
    for (int Tick=0;Tick<Steps;Tick+=Group)
    {
        const int End=std::min(Steps,Tick+Group);
        for (int K=Tick;K<End;++K)
        {
            const auto& F=Frames[K];
            const double Spin[]={0.,F.Spin,0.,0.};
            const bool Touch[]={false,F.Touch,false,false};
            Sound.Step(F.T,Spin,Touch,.285,{0.,F.Impulse,0.,0.},{0.,F.Slip,0.,0.});
        }
        for (int K=Tick*N;K<End*N;K+=Chunk)
            Sound.Mix(Samples.data()+K,std::min(Chunk,End*N-K));
    }
    return Samples;
}

int Peak(const Clip& S,int First,int Last)
{
    int P=0;
    for (int I=First;I<Last;++I) P=std::max(P,std::abs(int(S.at(I))));
    return P;
}

double RMS(const Clip& S,int First,int Last)
{
    double Energy=0.;
    for (int I=First;I<Last;++I) Energy+=double(S.at(I))*S[I];
    return std::sqrt(Energy/(Last-First));
}

// Сравниваем с уже потерянным протектором при той же фазе и скорости.
// Шум качения должен быть одинаков после затухания единственного отрыва.
void Controls()
{
    Damage T;
    T.SetRim(0,2);
    T.Pierce(1);
    T.Air[1]=0.;
    T.Carcass[1].Tear=1.;
    T.Bead[1].Shift=1.;
    T.Bead[1].Arc=std::numbers::pi;
    auto Bare=T;
    Bare.Belt[1].Wear=1.;
    auto Plain=Bare;
    Plain.Carcass[1]={};
    Plain.Bead[1]={};
    const bool Ground[]={true,true,true,true};
    const bool Air[]={true,false,true,true};
    double Spin[]={0.,3.1,0.,0.};
    const auto Loop=[&](const Damage& Start,const Damage& Final,double Rate)
    {
        TyreNoise Sound;
        Sound.Reset(Start);
        Spin[1]=3.1;
        Sound.Step(Start,Spin,Ground,.285);
        Clip Out(73*N);
        for (int K=1;K<73;++K)
        {
            Spin[1]=std::remainder(Spin[1]+Rate,2.*std::numbers::pi);
            Sound.Step(Final,Spin,Ground,.285);
            Sound.Mix(Out.data()+(K-1)*N,N);
        }
        Sound.Mix(Out.data()+72*N,N);
        return Out;
    };
    const auto Release=Loop(T,Bare,.62);
    const auto Rolling=Loop(Bare,Bare,.62);
    Check(Release[N]!=Rolling[N] && Peak(Release,N,2*N)>6000,"no release");
    Check(std::equal(Release.begin()+24*N,Release.end(),Rolling.begin()+24*N),"replayed release");
    Check(Rolling==Loop(Plain,Plain,.62),"phantom rubber on bare rim");
    Check(Rolling==Loop(Bare,Bare,-.62),"reverse or angle wrapping");
    const auto Slow=Loop(Bare,Bare,.08);
    Check(RMS(Slow,N,73*N)>1. && RMS(Slow,N,73*N)*2.<RMS(Rolling,N,73*N),"speed response");
    Check(Loop(Bare,Bare,0.)==Clip(73*N),"noise at rest");
    TyreNoise Sound;
    Clip Quiet(N);
    Sound.Reset(Bare);
    Sound.Step(Bare,Spin,Ground,.285);
    Sound.Mix(Quiet.data(),N);
    Spin[1]+=1.;
    Sound.Step(Bare,Spin,Ground,.285);
    Sound.Mix(Quiet.data(),N);
    Check(Peak(Quiet,0,N)>0,"no moving scrape");
    Quiet.assign(N,0);
    Sound.Step(Bare,Spin,Ground,.285);
    Sound.Mix(Quiet.data(),N);
    Check(!Peak(Quiet,0,N),"noise from stopped wheel");
    for (int K=0;K<20;++K)
    {
        Spin[1]+=.55;
        Sound.Step(Bare,Spin,Air,.285);
        Sound.Mix(Quiet.data(),N);
    }
    Check(!Peak(Quiet,0,N),"noise in flight");
    Sound.Reset(T);
    Sound.Step(T,Spin,Ground,.285);
    Spin[1]+=.7;
    Sound.Step(Bare,Spin,Ground,.285);
    Bare.Restore();
    Sound.Reset(Bare);
    Sound.Step(Bare,Spin,Ground,.285);
    Sound.Mix(Quiet.data(),N);
    Check(!Peak(Quiet,0,N),"repair replayed old audio");
}

void RearLock()
{
    // В APosadkaCar::Step при затянутом ручнике Spin заднего колеса не меняется.
    Damage T;
    T.SetRim(1,2);
    T.Pierce(3);
    T.Air[3]=0.;
    T.Belt[3].Wear=1.;
    TyreNoise Sound;
    Sound.Reset(T);
    const bool Ground[]={true,true,true,true};
    const bool Flight[]={true,true,true,false};
    double Spin[4]={};
    const auto Step=[&](bool Touch,double Turn,double Slip=0.)
    {
        Spin[0]+=1.;
        Spin[1]+=1.;
        Spin[3]+=Turn;
        Sound.Step(T,Spin,Touch ? Ground : Flight,.285,{},{0.,0.,0.,Slip});
        Clip Out(N);
        Sound.Mix(Out.data(),N);
        return Peak(Out,0,N);
    };
    Check(Step(true,.5)==0 && Step(true,.5)>0,"no rear noise after reset");
    Check(Step(true,0.)==0,"locked rear wheel still rolling");
    Check(Step(true,0.,12.)>0 && Step(true,0.)==0,"missing or lingering locked slide");
    Check(Step(false,0.,12.)==0 && Step(true,0.,7.)>0,"sliding without road contact");
    Check(Step(true,.5)>0 && Step(false,.5)==0,"rear wheel lifted");
    Check(Step(true,.5)==0 && Step(true,.5)>0,"wrong landing phase");
    T.Overturned=true;
    Check(Step(true,.5,12.)==0,"noise while overturned");
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    Controls();
    RearLock();
    const auto Frames=Load(argv[1]);
    const auto S=Run(Frames,120,N);
    Check(S==Run(Frames,60,137) && S==Run(Frames,30,256),"frame dependent mix");
    const int Steps=int(Frames.size());
    int At=0;
    for (int K=1;K<Steps;++K)
        if (Frames[K].T.Bare(1) && !Frames[K-1].T.Bare(1)) {Check(!At,"duplicate event"); At=K;}
    Check(At>1 && At+120<Steps && Frames[At].Touch,"release outside trace");
    Check(Peak(S,0,int(S.size()))<32767 && Peak(S,At*N,(At+1)*N)>6000,"clipping or no impact");
    Check(RMS(S,(At+30)*N,(At+120)*N)>100.,"missing scrape");
    std::cout<<"tick,time_s,bare,release,peak_pcm,rms_pcm\n";
    for (int K=0;K<Steps;++K)
        std::cout<<K<<','<<K/120.<<','<<Frames[K].T.Bare(1)<<','<<(K==At)<<','
                 <<Peak(S,K*N,(K+1)*N)<<','<<RMS(S,K*N,(K+1)*N)<<'\n';
    std::ofstream Out(argv[2],std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    Out.write(reinterpret_cast<const char*>(S.data()),std::streamsize(S.size()*sizeof(S[0])));
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
