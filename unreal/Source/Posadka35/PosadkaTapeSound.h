// №93 «Сторона Б». Пустой бокс, дека и автоматическая копия.
// Стерео PCM16 LR 48 кГц, без музыки и речи.
#pragma once
#include "PosadkaBogSound.h"

namespace PosadkaTape::Foley
{
using PosadkaCafe::WindowSound::Pcm;
inline constexpr int StartMs=350,EarlyStopMs=1650,CopyStopMs=4850;
inline constexpr int FirstMarkMs=5150,SecondMarkMs=5500;
inline constexpr int SpanMs(int Id){return Id>=49 && Id<=51 ? 6000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaBend::Foley::Detail::Strike;
static_assert(SpanMs(49)==PosadkaBog::Foley::SpanMs(41));

// На пуске клавиша утапливается до защёлки. При автостопе пружина
// сперва отводит головку, затем клавиша с отскоком бьёт по упору.
inline void Key(Pcm& Out,int At,bool Release)
{
    constexpr int Length=196;
    Pcm Dry(2*Ms*Length);
    Strike(Dry,0,0.,Release ? 653.:817.,Release ? .53:.39,.012);
    Strike(Dry,4,0.,193.,.23,.024);
    Strike(Dry,Release ? 23:39,0.,382.,.54,.016);
    Strike(Dry,Release ? 27:45,0.,1479.,.31,.009);
    Strike(Dry,Release ? 36:57,0.,578.,.14,.011);
    Place(Dry,3,Release ? 21:37,0.,[At,Slide=Air{}](int I) mutable
    {
        return 1880.*Slide.Band(Noise(I+At*47),.067,.38);
    });
    // Короткие отражения от верстака и стен гаража.
    const auto Path=[&](int Delay,double Side,double Gain,double Filter)
    {
        Place(Out,At+Delay,Length,Side,[&Dry,Gain,Filter,Y=0.](int I) mutable
        {
            Y+=Filter*(Dry[2*I]-Y);
            return Gain*Y;
        });
    };
    Path(0,-.39,1.,1.);
    Path(4,.32,.21,.66);
    Path(13,-.82,.14,.4);
    Path(22,.77,.11,.26);
    Path(43,-.53,.071,.19);
    Path(67,.45,.045,.12);
}

// При 4,76 см/с тонвал диаметром 2 мм делает 7,58 об/с. Пассик
// передаёт неравномерность вращения. Лента отходит от головки за
// несколько миллисекунд, а маховик продолжает вращаться по инерции.
inline void Deck(Pcm& Out,int StopMs)
{
    Key(Out,StartMs,false);
    const int Run=(StopMs-StartMs)*Ms;
    Place(Out,StartMs,StopMs-StartMs+230,-.39,
        [Run,Drift=Air{},Roller=Air{},Tape=Air{},Angle=0.](int I) mutable
    {
        const double Power=Soft(I-11*Ms,132*Ms)*Soft(Run+230*Ms-I,230*Ms);
        const double Flutter=Drift.Band(Noise(78392-I),.00021,.0017);
        Angle+=Tau*7.58*Power*(1.+.31*Flutter)/Rate;
        const double Rub=1.+.18*std::sin(Angle)+.24*std::sin(.071*Angle);
        const double Belt=Roller.Band(Noise(I-27873),.013,.113);
        const double Motor=207.*std::sin(15.8*Angle)+87.*std::sin(47.4*Angle);
        const double Contact=Soft(I-39*Ms,28*Ms)*Soft(Run+7*Ms-I,7*Ms);
        const double Hiss=Tape.Band(Noise(I+368204),.16,.72);
        return Power*(Motor+Rub*1670.*Belt)+Contact*892.*Hiss;
    });
    Key(Out,StopMs,true);
}

// Справа, у системного блока, диск пишет буфер короткими сериями.
// При закрытии записи слышен один щелчок на каждое имя.
inline void Copy(Pcm& Out,bool Both)
{
    for (int At:{1813,2249,2804,3093,3769,4376,CopyStopMs+86})
    {
        Strike(Out,At,.68,1457.,.082,.006);
        Strike(Out,At+9,.68,913.,.11,.009);
        Strike(Out,At+17,.68,1063.,.056,.006);
    }
    Strike(Out,FirstMarkMs,.59,1163.,.35,.012);
    Strike(Out,FirstMarkMs+18,.55,493.,.21,.022);
    if (Both)
    {
        Strike(Out,SecondMarkMs,.55,973.,.34,.013);
        Strike(Out,SecondMarkMs+21,.52,493.,.22,.019);
    }
}
}

inline Pcm Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    auto Out=PosadkaBog::Foley::Detail::Garage();
    Detail::Deck(Out,Id==49 ? EarlyStopMs:CopyStopMs);
    if (Id>=50) Detail::Copy(Out,Id==51);
    return Out;
}
}
