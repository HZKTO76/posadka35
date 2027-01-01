// №93. ./DiscSound > disc-sound.csv. Проверка кадров, стерео и запаса
// громкости на дорожках кабинета, без реплик и звукового устройства.
#include "../Source/Posadka35/PosadkaDiscSound.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
namespace F=PosadkaDisc::Foley;
namespace C=PosadkaPenthouse::Chime;
using Audio=std::vector<int16_t>;
constexpr int Ms=48,Rate=48000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);

int Peak(const Audio& A,int Begin,int End)
{
    int Max=0;
    for (int I=Begin*Ms*2;I<End*Ms*2;++I) Max=std::max(Max,std::abs(int(A.at(I))));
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
    return std::sqrt(Sum/((End-Begin)*Ms));
}

void Report(int Id,const char* Event,const Audio& A,int Begin,int End)
{
    const int Max=Peak(A,Begin,End);
    // На выходе к мосту реплики начинаются только через 3 с после склейки.
    const int Under=Id==14 ? (End<=3000 ? 0:Peak(A,std::max(3000,Begin),End)):Max;
    const int Spare=32767-Under-32768*72/100;
    assert(Spare>0 && Max<20500);
    std::printf("%d,%s,%d,%d,%d,%.3f,%.3f,%d\n",Id,Event,Begin,End,Max,
                Rms(A,Begin,End,0),Rms(A,Begin,End,1),Spare);
}

void Verify(int Id,int End)
{
    auto A=F::Sound(Id);
    assert(A==F::Sound(Id) && F::SpanMs(Id)==End && A.size()==size_t(2*Ms*End));
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    int Diff=0;
    for (int I=0;I<End*Ms;++I) Diff+=A[2*I]!=A[2*I+1];
    assert(Diff>End*Ms*.95 && Peak(A,0,End)>1500);
    Report(Id,"track",A,0,End);
    if (Id==10)
    {
        for (int Ch:{0,1})
        {
            const size_t J=A.size()-2+Ch;
            assert(std::abs(A[Ch]-2*A[J]+A[J-2])<=2);
            assert(Rms(A,0,16,Ch)>35. && Rms(A,End-16,End,Ch)>35.);
        }
    }
    else assert(!Peak(A,0,2) && !Peak(A,End-2,End));

    // Изолируем тиканье при ожидании, в остальных очередях вычитаем его с фоном.
    auto Bed=F::Detail::Room(Id);
    if (Id!=10) F::Detail::Clock(Bed,Id==11 ? .24:.57);
    Audio Fx(A.size());
    for (size_t I=0;I<A.size();++I) Fx[I]=int16_t(A[I]-Bed[I]);
    if (Id==9)
    {
        assert(Peak(Fx,109,590)>800 && Peak(Fx,2860,2865)>1400 && Peak(Fx,5850,6201)>500);
    }
    if (Id==10)
    {
        static_assert(F::TickMs==750);
        for (int At=375;At<End;At+=750)
        {
            Report(Id,"tick",Fx,At,At+93);
            assert(!Peak(Fx,At-375,At) && Peak(Fx,At,At+4)>1400);
            assert(Rms(Fx,At,At+20,1)>1.2*Rms(Fx,At,At+20,0));
            assert(!Peak(Fx,At+94,At+375));
        }
    }
    if (Id==11)
    {
        static_assert(C::Chimes[0]==300 && C::Chimes[1]==750 && C::Chimes[2]==1650);
        assert(Fx==C::Bell() && !Peak(Fx,0,300));
        for (int At:C::Chimes)
        {
            Report(Id,"bell",Fx,At,At+87);
            assert(Peak(Fx,At,At+10)>3900);
        }
    }
    if (Id==12 || Id==15)
    {
        static_assert(F::SlideMs==2400 && F::StopMs==3000);
        assert(!Peak(Fx,0,362) && (Peak(Fx,362,615)>2100)==(Id==15));
        if (Id==15)
        {
            const auto Hand=F::Sound(12);
            assert(std::equal(A.begin()+746*96,A.end(),Hand.begin()+746*96));
            Report(Id,"key",Fx,362,718);
        }
        Report(Id,"slide",Fx,2400,3000);
        Report(Id,"catch",Fx,3000,3070);
        assert(Peak(Fx,2400,2405)>2400 && Peak(Fx,3000,3005)>2900);
        assert(Rms(Fx,2760,2890,1)>1.19*Rms(Fx,2760,2890,0));
        assert(Rms(Fx,2600,2760,0)>300. && Rms(Fx,3400,3650,1)>180.);
    }
    if (Id==13 || Id==14)
    {
        if (Id==13)
        {
            assert(!Peak(Fx,0,3230) && Rms(Fx,5100,6000,0)>100.);
            Report(Id,"patrol",Fx,5100,6000);
        }
        else
        {
            static_assert(F::ShotMs==1000 && F::FallMs==1650);
            Report(Id,"shot",A,1000,1040);
            Report(Id,"fall",A,1650,1750);
            Report(Id,"hush",A,2180,3000);
            assert(!Peak(Fx,0,1000) && Peak(A,1000,1004)==Peak(A,0,End));
            assert(Peak(A,1000,1004)>12000 && Peak(A,1650,1655)>3500);
            for (int Ch:{0,1})
            {
                assert(Rms(A,2180,3000,Ch)<12.);
                assert(Rms(A,5100,5700,Ch)>50.);
            }
        }
        for (int I=0;I<8;++I)
        {
            const int At=6042+I*367;
            Report(Id,"steps",Fx,At,At+75);
            assert(Rms(Fx,At,At+75,1)>1.12*Rms(Fx,At,At+75,0));
        }
        assert(Rms(Fx,8611,8686,1)>2.*Rms(Fx,6042,6117,1));
    }
}
}

int main()
{
    for (int Id:{std::numeric_limits<int>::min(),-1,0,1,8,16,std::numeric_limits<int>::max()})
        assert(F::Sound(Id).empty() && !F::SpanMs(Id));
    std::puts("cue,event,begin_ms,end_ms,peak_pcm,rms_l,rms_r,spare_pcm");
    Verify(9,9000);Verify(10,6000);Verify(11,3000);Verify(12,6000);
    Verify(13,9000);Verify(14,9000);Verify(15,6000);
}
