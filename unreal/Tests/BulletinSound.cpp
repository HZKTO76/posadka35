// Без аргументов — CSV. BulletinSound 3 -2 выдаёт две дорожки в s16le 48 кГц LR.
#include "../Source/Posadka35/PosadkaBulletinSound.h"
#include <cassert>
#include <charconv>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaBulletin::Foley;
using Pcm=std::vector<int16_t>;
constexpr const char* Names[]={"Air","Names","Replay","Align","Matched","Missed","Save","Radio","Mix"};
constexpr int Length[]={3000,2400,2400,2400,2400,720,1420,1840,2150};
static_assert(std::size(Names)==int(Event::Mix)+1 && std::size(Length)==std::size(Names));

bool Number(std::string_view S,int& V)
{
    const auto End=S.data()+S.size();
    const auto Result=std::from_chars(S.data(),End,V);
    return Result.ec==std::errc() && Result.ptr==End;
}

double Rms(const Pcm& A,int Ch,int At,int Span)
{
    double Energy=0.;
    for (int I=At*48;I<(At+Span)*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/(Span*48));
}

// Найти сдвиг по двум гудкам, без доступа к исходному смещению.
int Estimate(const Pcm& A)
{
    double Best=-1.,Second=-1.;
    int Offset=99;
    for (int D=-6;D<=6;++D)
    {
        double Cross=0.,Left=0.,Right=0.;
        for (int I=1200*48;I<1676*48;++I)
        {
            const double L=A[2*I],R=A[2*(I+80*48*D)+1];
            Cross+=L*R;Left+=L*L;Right+=R*R;
        }
        const double Corr=Cross/std::sqrt(Left*Right);
        if (Corr>Best) {Second=Best;Best=Corr;Offset=D;}
        else Second=std::max(Second,Corr);
    }
    assert(Best>.8 && Best-Second>.43);
    return Offset;
}

void Report(Event Cue,int Offset)
{
    const int I=int(Cue),Ms=Length[I],Shift=80*Offset;
    const auto Clip=Sound(Cue,Offset);
    assert(Clip.size()==size_t(96*Ms) && Clip==Sound(Cue,Offset));
    assert(!Clip[0] && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
    int Peak=0;
    for (int V:Clip) Peak=std::max(Peak,std::abs(V));
    const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
    assert(L>80. && R>80. && Peak>1500 && Peak<28000);
    std::printf("%d,%s,%d,%d,%d,%.2f,%.2f",I,Names[I],Offset,Ms,Peak,L,R);
    if (Cue==Event::Align)
    {
        const auto Baseline=Sound(Cue);
        for (int Frame=0;Frame<Ms*48;++Frame)
        {
            assert(Clip[2*Frame]==Baseline[2*Frame]);
            const int Source=Frame-Shift*48;
            if (Frame>=24*48 && Frame<2374*48 && Source>=24*48 && Source<2374*48)
                assert(Clip[2*Frame+1]==Baseline[2*Source+1]);
        }
        const int FirstShot=560+Shift;
        assert(Rms(Clip,1,FirstShot,18)>14.*Rms(Clip,1,FirstShot-42,30));
        assert(Rms(Clip,0,968,105)>7.*Rms(Clip,0,885,67));
        for (int Ch:{0,1}) for (int Marker:{1200,1490})
        {
            const int At=Marker+(Ch ? Shift:0);
            assert(Rms(Clip,Ch,At+8,74)>2600.);
            assert(Rms(Clip,Ch,At+8,74)>1.35*Rms(Clip,Ch,At-51,43));
        }
        const int Found=Estimate(Clip);
        assert(Found==Offset);
        std::printf(",%d,960,%d,%d,%d\n",FirstShot,1200+Shift,1490+Shift,Found);
    }
    else
    {
        if (Cue==Event::Names)
            for (int At:{1200,1490}) assert(Rms(Clip,0,At+10,75)>2600.);
        if (Cue==Event::Matched)
        {
            const auto Pair=Sound(Event::Align);
            assert(std::equal(Clip.begin()+96*500,Clip.end(),Pair.begin()+96*500));
        }
        if (Cue==Event::Replay)
            for (int Ch:{0,1})
            {
                assert(Rms(Clip,Ch,560,18)<2.*Rms(Clip,Ch,450,48));
                assert(Rms(Clip,Ch,976,85)>5.*Rms(Clip,Ch,823,44));
                for (int Horn:{1200,1490}) assert(Rms(Clip,Ch,Horn+11,71)>2500.);
            }
        std::puts(",,,,,");
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=1)
    {
        int Cue=0,Offset=0;
        if (argc>3 || !Number(argv[1],Cue) || Cue<0 || Cue>int(Event::Mix) ||
            (argc==3 && (!Number(argv[2],Offset) || Offset<-6 || Offset>6))) return 2;
        const auto Clip=Sound(Event(Cue),Offset);
        return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(9)).empty());
    assert(Sound(Event::Align,std::numeric_limits<int>::min())==Sound(Event::Align,-6));
    assert(Sound(Event::Align,std::numeric_limits<int>::max())==Sound(Event::Align,6));
    assert(Sound(Event::Matched)!=Sound(Event::Missed));
    std::puts("event,name,offset,duration_ms,peak,rms_l,rms_r,shot_r_ms,car_l_ms,horn1_r_ms,horn2_r_ms,measured_offset");
    for (int I=0;I<=int(Event::Mix);++I)
    {
        if (Event(I)==Event::Align) for (int D=-6;D<=6;++D) Report(Event(I),D);
        else Report(Event(I),0);
    }
}
