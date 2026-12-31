// №43. Сверка по реальному стерео PCM. ./WallSound > wall-sound.csv
#include "../Source/Posadka35/PosadkaWallSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaWall::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& S,int From,int To,int Ear=-1)
{
    double Sum=0.;
    for (int I=From*48;I<To*48;++I)
        for (int Ch:{0,1}) if (Ear<0 || Ch==Ear)
        {
            const auto X=double(S.at(2*I+Ch));
            Sum+=X*X;
        }
    return std::sqrt(Sum/((To-From)*(Ear<0 ? 96:48)));
}

double Db(double Ratio){return 20.*std::log10(Ratio);}

int MaxStep(const Pcm& S,int From,int To)
{
    int Result=0;
    for (int I=From*96;I<To*96;++I)
        Result=std::max(Result,std::abs(S.at(I)-S.at(I-2)));
    return Result;
}

void Match(const Pcm& Raw,const Pcm& Play,int Source,int Target,int Span)
{
    assert(std::equal(Raw.begin()+Source*96,Raw.begin()+(Source+Span)*96,Play.begin()+Target*96));
}

// Ищем задержку без доступа к осциллятору. Сравниваем по двум
// микрофонам на отрезке без звона, отдельно для каждого уха.
double Lag(const Pcm& Wall,const Pcm& Pipe,int Ear)
{
    int Best=-1;
    double Score=1.e30,Gain=0.,Zero=0.;
    for (int L=0;L<=144;++L)
    {
        double Dot=0.,A2=0.,B2=0.;
        for (int I=3100*48;I<3320*48;++I)
        {
            const auto A=double(Wall.at(2*I+Ear)),B=double(Pipe.at(2*(I-L)+Ear));
            Dot+=A*B;
            A2+=A*A;
            B2+=B*B;
        }
        assert(B2>0.);
        const double Loss=A2-Dot*Dot/B2;
        if (!L) Zero=Loss;
        if (Loss<Score){Score=Loss;Best=L;Gain=Dot/B2;}
    }
    assert(Best==72 && std::abs(Gain-.8)<.01 && Score*20.<Zero);
    return Gain;
}
}

int main()
{
    constexpr const char* Names[]={"Arrival","Wall","Pipe","Difference","Miss","Voices","Full","Edit","Walk"};
    constexpr int Length[]={4000,5000,5000,5000,2000,8000,4000,4000,3200};
    constexpr int Count=int(Event::Walk)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    static_assert(CueMs(Event::Wall)==2100 && CueMs(Event::Pipe)==2100 && CueMs(Event::Difference)==3100);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    const auto Wall=Sound(Event::Wall),Pipe=Sound(Event::Pipe),Dry=Sound(Event::Difference);
    const auto Live=Sound(Event::Voices),Full=Sound(Event::Full),Edit=Sound(Event::Edit);
    const double L=Lag(Wall,Pipe,0),R=Lag(Wall,Pipe,1);
    const auto Drop=[&](int Ch){return Db(Rms(Wall,3100,3320,Ch)/Rms(Dry,3100,3320,Ch));};
    const double Reduction=std::min(Drop(0),Drop(1));
    const double Key=Db(Rms(Dry,3340,3660)/Rms(Dry,3100,3320));
    const double Knock=Db(Rms(Dry,4220,4400)/Rms(Dry,3970,4180));
    const int Jump=MaxStep(Dry,2930,3101);
    std::fprintf(stderr,"WallSound: lag 72 frames, gains %.5f %.5f, attenuation %.2f dB, "
        "keys +%.2f dB, answer +%.2f dB, transition step %d\n",L,R,Reduction,Key,Knock,Jump);
    assert(Reduction>23. && Key>13. && Knock>17.);
    assert(Rms(Dry,3340,3660,1)>1.33*Rms(Dry,3340,3660,0));
    assert(Rms(Dry,4220,4400,0)>1.3*Rms(Dry,4220,4400,1));
    assert(Jump<3300 && MaxStep(Dry,3100,3320)<900);
    Match(Wall,Dry,0,0,2930);
    for (int I=3100*96;I<5000*96;++I)
        assert(Dry.at(I)==Wall.at(I)-std::lround(.8*Pipe.at(I-144)));
    for (const auto& S:{&Wall,&Pipe})
        assert(Rms(*S,2100,2181)*7.<Rms(*S,1620,1880));
    Match(Dry,Live,3340,1340,1380);
    Match(Dry,Full,3340,740,1380);
    Match(Dry,Edit,3340,740,560);
    Match(Full,Edit,0,0,1320);
    assert(Rms(Full,1620,1740)>5.*Rms(Edit,1620,1740));
    assert(MaxStep(Edit,1330,1463)<900);
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,aligned_lead_samples,motor_drop_db,keys_above_bed_db,answer_above_bed_db,transition_step");
    for (int I=0;I<Count;++I)
    {
        const Event E=Event(I);
        const auto S=Sound(E);
        const int Ms=Length[I],At=CueMs(E);
        assert(S.size()==size_t(Ms*96) && S==Sound(E));
        int Peak=0,Stereo=0;
        for (int J=0;J<Ms*96;++J)
        {
            Peak=std::max(Peak,std::abs(int(S[J])));
            if (J%2) Stereo+=S[J]!=S[J-1];
        }
        const double Left=Rms(S,0,Ms,0),Right=Rms(S,0,Ms,1);
        assert(Peak>2400 && Peak<30000 && Stereo>Ms*24 && Left>130. && Right>130.);
        assert(!Rms(S,0,5) && !Rms(S,Ms-5,Ms));
        const bool Null=E==Event::Difference;
        if (E==Event::Pipe || E==Event::Wall || Null)
        {
            for (int Hz:{30,60,120})
            {
                const int Frame=At*Hz/1000;
                assert(Frame*(48000/Hz)==At*48);
            }
        }
        else assert(At==-1);
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,%d,",I,Names[I],Ms,Ms*48,Peak,Left,Right,At);
        if (Null) std::printf("72,%.2f,%.2f,%.2f,%d\n",Reduction,Key,Knock,Jump);
        else std::puts(",,,,");
    }
}
