// №44. Независимая проверка выданных игрой PCM, включая склейки.
// ./LatchSound > latch-sound.csv
#include "../Source/Posadka35/PosadkaLatchSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaLatch::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& S,int From,int To,int Ear=-1)
{
    double Sum=0.;
    for (int I=From*48;I<To*48;++I)
        for (int C:{0,1}) if (Ear<0 || Ear==C)
        {
            const double X=S.at(2*I+C);
            Sum+=X*X;
        }
    return std::sqrt(Sum/((To-From)*(Ear<0 ? 96:48)));
}

int Onset(const Pcm& S,int From,int To,int Threshold)
{
    for (int I=From*96;I<To*96;++I)
        if (std::abs(int(S.at(I)))>Threshold) return I/2;
    return -1;
}

int DoubleTap(const Pcm& S)
{
    // Любой целый кадр между 0,30 и 0,70 с. Берём обе границы,
    // даже если крайний кадр не принимается игровым таймером.
    int Pairs=0;
    for (int Hz:{30,60,120})
        for (int F=3*Hz/10;F<=7*Hz/10;++F)
        {
            const int Next=F*(48000/Hz);
            Pcm Pair(S.begin(),S.begin()+2*Next);
            Pair.insert(Pair.end(),S.begin(),S.begin()+300*96);
            assert(!Pair[2*Next-2] && !Pair[2*Next-1] && !Pair[2*Next] && !Pair[2*Next+1]);
            const int A=Onset(Pair,0,300,2000),B=Onset(Pair,300,Next/48+299,2000);
            assert(A>=150*48 && A<151*48 && B-A==Next);
            ++Pairs;
        }
    return Pairs;
}
}

int main()
{
    constexpr const char* Names[]={"Arrival","Knock","Miss","Neighbours","Fight","Proof","Tray","Exit","Witness"};
    constexpr int Length[]={6000,3000,2000,6000,6000,6000,4000,4000,6000};
    constexpr int Count=int(Event::Exit)+1;
    static_assert(std::size(Length)==Count+1 && std::size(Names)==Count+1);
    static_assert(CueMs(Event::Knock)==150 && CueMs(Event::Tray)==1800);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    const auto Tap=Sound(Event::Knock),Tray=Sound(Event::Tray);
    const int Pairs=DoubleTap(Tap);
    assert(Pairs==87 && !Rms(Tap,290,3000));
    assert(Rms(Tap,150,210,1)>1.27*Rms(Tap,150,210,0));
    assert(Rms(Tap,150,210)>7.*Rms(Tap,40,136));
    const int Stop=Onset(Tray,1800,1810,3500);
    const double SlideDb=20.*std::log10(Rms(Tray,1800,1910)/Rms(Tray,1480,1730));
    assert(Stop>=1800*48 && Stop<1801*48 && SlideDb>6.);
    assert(Rms(Tray,1818,1880,1)>1.19*Rms(Tray,1818,1880,0));
    const auto Tape=PosadkaHome::Foley::Detail::Recorder();
    const auto Proof=Sound(Event::Proof),Witness=Sound(Event::Proof,true);
    assert(std::equal(Tape.begin()+32*96,Tape.begin()+2354*96,Proof.begin()+352*96));
    assert(!std::equal(Tape.begin()+32*96,Tape.begin()+2354*96,Witness.begin()+352*96));
    assert(std::equal(Proof.begin()+2820*96,Proof.end(),Witness.begin()+2820*96));
    assert(Rms(Witness,1541,1630,0)>Rms(Witness,1541,1630,1));
    assert(Rms(Sound(Event::Fight),1232,1373)>4.*Rms(Sound(Event::Fight),3030,3350));
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,onset_frame,double_taps,stop_over_slide_db");
    for (int I=0;I<=Count;++I)
    {
        const auto E=I==Count ? Event::Proof:Event(I);
        const auto S=Sound(E,I==Count);
        const int Ms=Length[I],At=CueMs(E);
        assert(S.size()==size_t(Ms*96) && S==Sound(E,I==Count));
        if (E!=Event::Proof) assert(S==Sound(E,true));
        int Peak=0,Stereo=0;
        for (int J=0;J<Ms*96;++J)
        {
            Peak=std::max(Peak,std::abs(int(S[J])));
            if (J%2) Stereo+=S[J]!=S[J-1];
        }
        const double Left=Rms(S,0,Ms,0),Right=Rms(S,0,Ms,1);
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,%d,",int(E),Names[I],Ms,Ms*48,Peak,Left,Right,At);
        if (E==Event::Knock) std::printf("%d,%d,\n",Onset(S,0,300,2000),Pairs);
        else if (E==Event::Tray) std::printf("%d,,%.2f\n",Stop,SlideDb);
        else {assert(At==-1);std::puts(",,");}
        assert(Peak>2300 && Peak<30000 && Stereo>Ms*(E==Event::Knock ? 2:24));
        assert(Left>105. && Right>105.);
        assert(!Rms(S,0,5) && !Rms(S,Ms-5,Ms));
    }
}
