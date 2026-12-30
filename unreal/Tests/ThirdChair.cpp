// Перед первым рядом. Прогоняем те же часы истории, позу пассажира и монтаж
// после смены героя в сохранении. В CSV время и углы в системе салона UE.
#include "../Source/Posadka35/PosadkaFinale.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include "../Source/Posadka35/PosadkaPassenger.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;

void Run(Hero Lead,int Hz,bool Van)
{
    Campaign C;
    C.Place=Stop::Square;
    C.Mode=Phase::Choice;
    C.Receipt=C.Together=true;
    if (Van) C.Keys=Job::Broken;
    else C.Mix=Job::Broken;
    assert(C.Advance(.01,{.Pick=2}) && C.WitnessStopsLive());
    C.Interrupt();
    if (Lead!=C.Lead) assert(C.Swap(0.,true,true));
    const auto Data=C.Encode();
    Campaign Replay;
    assert(Replay.Decode(Data.data(),Data.size()) && Replay.Lead==Lead);
    assert(!Replay.Advance(.01,{.Press=true}) && Finale(Replay));
    const float Dt=1.f/Hz;
    PhoneTake Take;
    const bool Author=Lead==Hero::Utyug;
    float AtCut=0,Listen=0,Answer=0,End=0,Peak=0,Last=0;
    double CutAt=0;
    Text Cue;
    for (int I=0;I<32*Hz;++I)
    {
        assert(Finale(Replay) && PhoneTake::Seated(Replay));
        Take.Tick(Replay,Dt,0,0);
        assert(Take.Actor==Replay.Partner() && Take.Raise()==0 && !Take.Shooting);
        const auto Pose=PosadkaPassenger::At(!Author,Take.Raise(),Take.Yaw,Take.Pitch,Take.Seconds,Take.Turn);
        const double T=Replay.Time;
        if (T>=20.)
        {
            Peak=std::max(Peak,std::abs(Pose.HeadYaw-Last)*Hz);
            const auto L=CurrentLine(Replay);
            if (T<24.)
            {
                if (Cue.empty()) Cue=L.Words;
                assert(Cue==L.Words && Text(L.Speaker)=="Утюг");
                if (T<ScrapeCut) assert(L.Camera==Shot::Wheel);
                else
                {
                    assert(L.Camera==(Author ? Shot::Driver:Shot::Witness));
                    const auto V=FinalCamera(Replay,L.Camera);
                    if (CutAt==0.)
                    {
                        CutAt=T;
                        AtCut=Pose.HeadYaw;
                        assert(std::abs(V.X-197.)<.01);
                    }
                }
            }
            else if (T<28.) assert(Text(L.Speaker)=="Каспер" && L.Camera==Shot::Rear);
            else
            {
                assert(Text(L.Speaker)=="Царёв" && Text(L.Words)=="Каспер, в первом ряду теперь три стула.");
                assert(L.Camera==(Author ? Shot::Witness:Shot::Driver));
            }
            if (I==26*Hz) Listen=Pose.HeadYaw;
            if (I==int(std::lround(28.5*Hz))) Answer=Pose.HeadYaw;
            if (I==30*Hz) End=Pose.HeadYaw;
        }
        Last=Pose.HeadYaw;
        assert(!Replay.Advance(Dt,{}));
    }
    assert(Replay.Mode==Phase::Finished && Replay.Encode()==Data);
    assert(CutAt>=ScrapeCut && CutAt<ScrapeCut+Dt+.00001 && AtCut<-28.);
    assert(End<-29.f && std::abs(Listen)<5.f && Peak<84.f);
    assert(Author ? Answer<-20.f:std::abs(Answer)<5.f);
    std::printf("%d,%s,%s,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f\n",Hz,Van ? "van":"mix",Name(Lead),
                CutAt,AtCut,Listen,Answer,End,Peak);
}
}

int main()
{
    std::puts("hz,rescue,driver,cut_s,yaw_at_cut_deg,yaw_26s_deg,yaw_28_5s_deg,yaw_30s_deg,peak_deg_s");
    for (auto Lead:{Hero::Tsarev,Hero::Utyug})
        for (int Hz:{30,60,120}) for (bool Van:{false,true}) Run(Lead,Hz,Van);
}
