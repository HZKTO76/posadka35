// №45. Проверка стерео PCM игры и меток на границах кадров.
// ./SpareSound > spare-sound.csv
#include "../Source/Posadka35/PosadkaSpareSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaSpare::Foley;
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

int Attack(const Pcm& S,int At)
{
    for (int I=(At-8)*96;I<(At+8)*96;++I)
        if (std::abs(int(S.at(I)))>3400) return I/2;
    return -1;
}

// Сравниваем уже сведённые дорожки. У телефона сводим стерео в моно,
// у исходного сигнала из №44 сравниваем прямой звук правого канала.
double Similarity(const Pcm& Roll,int From,const Pcm& Other,int Start,int Span,bool Phone)
{
    double RR=0.,XX=0.,RX=0.;
    for (int I=0;I<Span*48;++I)
    {
        const int A=2*(From*48+I),B=2*(Start*48+I);
        const double R=Phone ? .5*(Roll.at(A)+Roll.at(A+1)):Roll.at(A+1);
        const double X=Other.at(Phone ? B:B+1);
        RR+=R*R; XX+=X*X; RX+=R*X;
    }
    assert(RR>0. && XX>0.);
    return RX/std::sqrt(RR*XX);
}

void Pass(const Pcm& Mix,int Begin,int End,int StartEar)
{
    assert(Rms(Mix,Begin,Begin+160,StartEar)>1.11*Rms(Mix,Begin,Begin+160,1-StartEar));
    assert(Rms(Mix,End,End+160,1-StartEar)>1.17*Rms(Mix,End,End+160,StartEar));
    assert(Rms(Mix,Begin+230,End-180)>1.46*Rms(Mix,130,360));
}
}

int main()
{
    constexpr const char* Names[]={"Arrival","Ring","Spare","Coin","Return","Roll","Miss",
        "Listen","Friend","Glove","Crew","Exit","ReturnQuiet"};
    constexpr int Length[]={6000,2000,2000,2000,4000,4000,2000,4000,6000,6000,6000,4000,4000};
    constexpr int Count=int(Event::Exit)+1;
    static_assert(std::size(Names)==Count+1 && std::size(Length)==Count+1);
    static_assert(CueMs(Event::Roll)==1000 && SpinEndMs==2800 && FirstTapMs==3000 && SecondTapMs==3500);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());

    const auto Ring=Sound(Event::Ring),Key=Sound(Event::Spare);
    for (int At:{437,489}) assert(Rms(Ring,At,At+31)>3.*Rms(Key,At,At+31));
    const auto Back=Sound(Event::Return),Quiet=Sound(Event::Return,true);
    assert(std::equal(Back.begin(),Back.begin()+1776*96,Quiet.begin()));
    assert(std::equal(Back.begin()+3400*96,Back.end(),Quiet.begin()+3400*96));
    const double Delta=20.*std::log10(Rms(Quiet,2050,3370)/Rms(Back,2050,3370));
    assert(std::abs(Delta)<1.2 && Rms(Back,2540,2740)>1.8*Rms(Quiet,2540,2740));
    Pass(Back,500,1500,0);
    Pass(Sound(Event::Friend),800,1600,1);

    // Три исхода различаются физическим действием. Измеряем огибающую
    // движения ручки, замка и крышки, а также пуск и остановку двигателя.
    const auto Log=Sound(Event::Crew),Lid=Sound(Event::Glove);
    assert(Rms(Log,400,1850)>1.7*Rms(Log,4000,4500));
    assert(Rms(Log,2400,2450)>1.8*Rms(Log,2230,2380));
    for (int At:{550,1600,3400})
        assert(Rms(Lid,At,At+69)>3.*Rms(Lid,2300,2600));
    const auto In=Sound(Event::Arrival),Out=Sound(Event::Exit);
    assert(Rms(In,200,760)>2.4*Rms(In,1280,1460));
    assert(Rms(Out,1290,3500)>2.4*Rms(Out,90,310));

    const auto Roll=Sound(Event::Roll),Listen=Sound(Event::Listen);
    const auto Tap=PosadkaLatch::Foley::Sound(PosadkaLatch::Foley::Event::Knock);
    const double Disc=Similarity(Roll,1000,Listen,1000,1800,true);
    assert(Disc>.74 && Disc<.99);
    for (int Beat:{FirstTapMs,SecondTapMs})
    {
        assert(Similarity(Roll,Beat,Tap,150,107,false)>.92);
        assert(Similarity(Roll,Beat,Listen,Beat,107,true)>.38);
    }
    for (const auto* S:{&Roll,&Listen})
    {
        assert(Rms(*S,2640,2780)>1.9*Rms(*S,2810,2850));
        for (int At:{1000,FirstTapMs,SecondTapMs})
        {
            const int Frame=Attack(*S,At);
            assert(Frame>=At*48 && Frame<(At+1)*48);
            for (int Hz:{30,60,120}) assert(Frame/(48000/Hz)==At*Hz/1000);
        }
    }

    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,onset_frame,tap_a_frame,tap_b_frame,replay_corr,gate_delta_db");
    for (int I=0;I<=Count;++I)
    {
        const bool Jam=I==Count;
        const auto E=Jam ? Event::Return:Event(I);
        const auto S=Sound(E,Jam);
        const int Ms=Length[I],At=CueMs(E);
        assert(S.size()==size_t(Ms*96) && S==Sound(E,Jam));
        if (E!=Event::Return) assert(S==Sound(E,true));
        int Peak=0,Stereo=0;
        for (int J=0;J<Ms*96;++J)
        {
            Peak=std::max(Peak,std::abs(int(S[J])));
            if (J%2) Stereo+=S[J]!=S[J-1];
        }
        const double Left=Rms(S,0,Ms,0),Right=Rms(S,0,Ms,1);
        assert(Peak>4000 && Peak<28000 && Stereo>Ms*24 && Left>300. && Right>300.);
        assert(!Rms(S,0,5) && !Rms(S,Ms-5,Ms));
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,%d,",int(E),Names[I],Ms,Ms*48,Peak,Left,Right,At);
        if (E!=Event::Exit && E!=Event::Crew && E!=Event::Arrival)
        {
            const int Hit=Attack(S,At);
            assert(Hit>=At*48 && Hit<(At+1)*48);
            std::printf("%d",Hit);
        }
        if (E==Event::Roll || E==Event::Listen)
            std::printf(",%d,%d,%.4f,\n",Attack(S,FirstTapMs),Attack(S,SecondTapMs),Disc);
        else if (Jam) std::printf(",,,,%.3f\n",Delta);
        else std::puts(",,,,");
    }
}
