// №92. ./TermsSound > terms-sound.csv. Не требует реплик или UE.
#include "../Source/Posadka35/PosadkaTermsSound.h"
#include "../Source/Posadka35/PosadkaTermsLines.h"
#include "../Source/Posadka35/PosadkaTermsPose.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using Audio=std::vector<int16_t>;
using PosadkaTerms::Foley::Sound;
using PosadkaTerms::Scene;
using PosadkaTerms::Take;
constexpr int Rate=48000,Ms=48;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);

int Peak(const Audio& A,int Begin,int End)
{
    int Max=0;
    for (int I=Begin*2*Ms;I<End*2*Ms;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}
double Rms(const Audio& A,int Begin,int End,int Ch)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(Ms*(End-Begin)));
}

Take Start()
{
    PosadkaChapters::Reading B;
    B.Page=92;
    PosadkaClash::Take Prologue;
    Prologue.Begin(B,false);
    Prologue.Game.Now=PosadkaBend::Phase::Done;
    Prologue.Clock=16.;
    Take V;
    V.Begin(Prologue,B);
    return V;
}

void Timing(int Hz,int Pick)
{
    auto V=Start();
    const double Dt=1./Hz;
    for (int I=0;I<7*Hz;++I)
    {
        assert(V.Now==Scene::Walk);
        V.Advance(Dt);
    }
    assert(V.Now==Scene::Offer);
    for (int I=0;I<30*Hz && V.Now!=Scene::Choose;++I) V.Advance(Dt);
    assert(V.Now==Scene::Choose);
    V.Advance(Dt,Pick);
    assert(V.Now==Scene::Confirm && !V.Pick);
    for (int I=0;I<Hz && V.Now==Scene::Confirm;++I) V.Advance(Dt,0,true);
    assert(V.Pick==Pick);
    bool Hit=false;
    for (int I=0;I<7*Hz;++I)
    {
        assert(V.Now==Scene::Result);
        if (Pick==2 && !Hit && PosadkaTerms::Players::SinceShot(V)>=-1.e-6)
        {
            Hit=true;
            assert(V.T>=1.25-1.e-6 && V.T<1.25+Dt+1.e-6 && V.Speaker()<0);
        }
        V.Advance(Dt);
    }
    assert(V.Now==Scene::End && Hit==(Pick==2));
}

void Cues(const Audio& A,int Cue)
{
    assert(A==Sound(Cue) && A.size()==2*Rate*7);
    assert(!Peak(A,0,6) && !Peak(A,6994,7000));
    const int Full=Peak(A,0,7000);
    int Different=0;
    for (int I=0;I<7*Rate;++I) Different+=A[2*I]!=A[2*I+1];
    assert(Different>Rate*6 && Full<20500);
    // В допустимых интервалах реплик проверяем запас до клиппинга даже
    // при максимальном уровне исходника и без ослабления фонового канала.
    int Under=0;
    for (int Choice=0;Choice<3;++Choice)
    {
        auto V=Start();
        if (Cue!=1) {V.Cut(Scene::Result);V.Pick=Cue-1;}
        V.Protocol=Choice==1;V.Asked=Choice==2;
        assert(PosadkaTerms::Dialogue::Length(V)==7000);
        int Count=0;
        PosadkaTerms::Dialogue::Place(V,[&](const PosadkaTerms::Line& L,int At)
        {
            Under=std::max(Under,Peak(A,At,At+L.Limit));
            ++Count;
        });
        assert(Count==(Cue==1 ? 1:2));
    }
    assert(Under+32768*70/100<32767);
    std::printf("%d,7000,%d,%.3f,%.3f,%d,%d,%d\n",Cue,Full,Rms(A,0,7000,0),Rms(A,0,7000,1),
                Under,32767-Under-32768*70/100,Different);
    for (int Ch:{0,1})
    {
        if (Cue==1)
        {
            assert(Peak(A,20,160)>6000 && Peak(A,20,160)==Full);
            assert(Rms(A,4820,5130,Ch)>380.);
            for (int Id=0;Id<3;++Id)
            {
                const PosadkaTerms::Players::Path Path(Start(),Id);
                for (int I=1;I<=Path.Steps;++I)
                {
                    const int At=int(std::lround(1000.*(Path.Delay+Path.Span*I/Path.Steps)));
                    assert(Rms(A,At,At+75,Ch)>195.);
                }
            }
        }
        if (Cue==2)
        {
            assert(Full>1200 && Full<3000);
            assert(Rms(A,265,580,Ch)>240. && Rms(A,1650,1790,Ch)>185.);
            assert(Rms(A,4000,6250,Ch)<95.);
        }
        if (Cue==3)
        {
            assert(Peak(A,0,1250)<1000 && Peak(A,1250,1254)==Full && Full>12000);
            assert(Rms(A,1250,1260,Ch)>1800. && Rms(A,1436,1470,Ch)>280.);
            assert(Rms(A,1790,1870,Ch)>450. && Rms(A,2380,2460,Ch)>450.);
            assert(Rms(A,2750,2860,Ch)>130. && Rms(A,3200,3720,Ch)<54.);
        }
    }
}
}
int main()
{
    for (int Cue:{std::numeric_limits<int>::min(),-1,0,4,42,std::numeric_limits<int>::max()})
        assert(Sound(Cue).empty());
    for (int Hz:{30,60,120}) for (int Pick:{1,2}) Timing(Hz,Pick);
    std::puts("cue,ms,peak_pcm,rms_l,rms_r,peak_under_dialogue,spare_pcm,stereo_frames");
    for (int Cue:{1,2,3}) Cues(Sound(Cue),Cue);
}
