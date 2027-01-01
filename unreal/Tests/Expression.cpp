// Runtime dialogue and facial timing, without UE or pre-recorded voices.
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaWalkTalk.h"
#include "StationGesture.h"
#include <cassert>
#include <cstdio>
#include <string_view>
#include <type_traits>

namespace
{
using PosadkaFace::Cue;
using namespace PosadkaStory;

void valid(Cue F)
{
    for (float x:{F.Jaw,F.Smile,F.Tension,F.Squint}) assert(x>=0 && x<=1);
    for (float x:{F.Round,F.Brow,F.Glance,F.Pitch}) assert(std::abs(x)<=1);
    assert(F.Lids(1.f)==1.f && F.Lids(0)==F.Squint && F.Lids(.5f)>=.5f);
}

template<class Chat>
void passing(Campaign C,int Hz)
{
    C.Place=Stop::Station;
    C.Together=true;
    Chat Dialog;
    auto step=[&](double Dt,bool Begin)
    {
        if constexpr (std::is_same_v<Chat,HandoffTalk>) Dialog.Tick(C,Dt,true,Begin);
        else Dialog.Tick(C,Dt,true,200.);
    };
    step(0,true);
    int Said[2]{};
    for (int I=0;I<7*Hz;++I)
    {
        assert(Dialog.Words());
        for (auto Actor:{C.Lead,C.Partner()})
        {
            const auto Face=PosadkaFace::Passing(C,Actor,Dialog);
            valid(Face);
            if (Dialog.Speaker()!=Actor) assert(!Face.Jaw && !Face.Round);
            if (Face.Jaw>.1f) ++Said[int(Actor)];
        }
        step(1./Hz,false);
    }
    assert(!Dialog.Words() && Said[0]>Hz/4 && Said[1]>Hz/4);
    for (auto A:{C.Lead,C.Partner()}) assert(PosadkaFace::Passing(C,A,Dialog)==Cue{});
}

void WatchNumber(bool Utug,int Hz,bool Miss)
{
    StationReview::Run R(Utug,false);
    PosadkaFace::Cue Previous{};
    for (int Tick=0;Tick<=3*Hz;++Tick)
    {
        R.Step(Tick,Hz,-12.f,-3.f,Miss);
        const auto& C=R.Story;
        const auto Line=PosadkaFace::Story(C,C.Partner(),{},C.Time,false);
        const auto F=PosadkaFace::FramingPhoto(R.Pose,Line);
        assert(F.Smile==0 && F.Jaw==0 && F.Round==0);
        assert(std::abs(Previous.Downturn-F.Downturn)*Hz<3.f);
        assert(std::abs(Previous.Brow-F.Brow)*Hz<2.f);
        if (R.Take.Ready())
        {
            assert(F.Tension>=.35f && F.Brow<=-.42f);
            assert(F.Downturn==(Utug ? .82f:0.f));
        }
        if (Tick==Hz && !Miss) assert(F==Previous);
        Previous=F;
    }
    assert(Previous==PosadkaFace::Cue{});
}

void session(int Hz,Hero Lead)
{
    Campaign C;
    C.Lead=Lead;
    for (bool Miss:{false,true}) WatchNumber(C.Partner()==Hero::Utyug,Hz,Miss);
    passing<WalkTalk>(C,Hz);
    passing<HandoffTalk>(C,Hz);
    C.Mode=Phase::Brake;
    C.Brake.Time=.61;
    assert(PosadkaFace::Story(C,Lead,{},0,false).Brow<-.3f);
    C.Mode=Phase::Scene;
    int Poses=0,Voiced=0,Glances=0,Reactions=0;
    for (auto At:{Stop::Start,Stop::Projector,Stop::Parts,Stop::Shop,Stop::Paint,
                  Stop::Square,Stop::Garage,Stop::End})
    for (auto End:{Ending::Premiere,Ending::SecondTake,Ending::TsarevAlone,Ending::UtyugAlone})
    {
        if (At!=Stop::End && End!=Ending::Premiere) continue;
        C.Place=At;
        C.Final=At==Stop::End ? End:Ending::Pending;
        C.Caught=true;
        C.StationDriver=Lead;
        const auto Saved=C.Encode();
        for (int I=0;I<C.Duration()*Hz;++I)
        {
            C.Time=double(I)/Hz;
            const auto L=CurrentLine(C);
            for (auto Actor:{Lead,C.Partner()})
            {
                const Cue F=PosadkaFace::Story(C,Actor,L,C.Time,false);
                valid(F);
                assert(F==PosadkaFace::Story(C,Actor,L,C.Time,false));
                if (L.Speaker!=std::string_view(Name(Actor))) assert(!F.Jaw && !F.Round);
                if (Actor!=Lead && PosadkaPassenger::PhoneInsert(C))
                {
                    assert(std::string_view(L.Speaker)==Name(Actor));
                    Cue Mouth;
                    PosadkaFace::Say(Mouth,L.Words,float(C.Time),4.f);
                    assert(F==Mouth);
                }
                if (C.Tragedy() || At==Stop::Square) assert(!F.Smile);
                if (C.Tragedy() && C.Time>=20. && Actor==(End==Ending::TsarevAlone ? Hero::Utyug:Hero::Tsarev))
                    assert(F==Cue{});
                if (F.Glance) assert(PhoneTake::Seated(C) && (F.Glance>0)==(Actor==Lead));
                ++Poses;
                Voiced+=F.Jaw>.02f;
                Glances+=F.Glance!=0;
                Reactions+=F.Tension>.2f;
            }
        }
        assert(C.Encode()==Saved);
    }
    assert(Glances>Hz && Voiced>10*Hz && Reactions>20*Hz);
    C.Place=Stop::Square;
    C.Final=Ending::Pending;
    C.Mode=Phase::Choice;
    const Line L{Shot::Driver,Name(Lead),"Брат, подожди."};
    assert(PosadkaFace::Story(C,Lead,L,.5,true).Tension>.4f);
    assert(PosadkaFace::Story(C,Lead,L,.5,false)==Cue{});
    for (bool Encore:{false,true})
    {
        const bool Friend=Lead==Hero::Utyug;
        const float At=Encore ? 4.47f:3.4f;
        assert(PosadkaFace::Recording(Friend,Encore,At).Smile>.1f);
        assert(PosadkaFace::Recording(Friend,Encore,0.f)==Cue{});
        assert(PosadkaFace::Recording(Friend,Encore,Encore ? 16.f:12.f)==Cue{});
        for (int I=0;I<(Encore ? 16:12)*Hz;++I) valid(PosadkaFace::Recording(Friend,Encore,float(I)/Hz));
    }
    for (float Hold:{-.5f,.5f})
    {
        const auto Key=PosadkaFace::Recording(false,false,10.25f,Hold);
        assert(Key.Jaw==0 && Key.Brow<0 && PosadkaFace::Recording(true,false,10.25f,Hold).Brow>0);
        const float Resumed=PosadkaFace::Recording(false,false,10.61f,Hold).Jaw;
        assert(Resumed>.4f && Resumed==PosadkaFirst::Speech(false,10.61f).Jaw);
    }
    int Blinks[2]{};
    for (int I=0;I<16*Hz;++I)
    {
        const float T=float(I)/Hz;
        const PosadkaDuoPose::State Body;
        auto Left=Body.Frame(T,false,true),Right=Body.Frame(T,true,true);
        PosadkaFace::SeatEyes(Left,{},false,T);
        PosadkaFace::SeatEyes(Right,{},true,T);
        assert(!(Left.Closed>.95f && Right.Closed>.95f));
        Blinks[0]+=Left.Closed>.95f;
        Blinks[1]+=Right.Closed>.95f;
    }
    assert(Blinks[0] && Blinks[1]);
    std::printf("%d,%s,%d,%d,%d,%d,%d,%d\n",Hz,Lead==Hero::Utyug?"utug":"tsarev",Poses,Voiced,
        Glances,Reactions,Blinks[0],Blinks[1]);
}
}

int main()
{
    PosadkaFace::Cue Open,Round,Wide,Quiet;
    PosadkaFace::Say(Open,"А",.21f,4);
    PosadkaFace::Say(Round,"у",.21f,4);
    PosadkaFace::Say(Wide,"И",.21f,4);
    PosadkaFace::Say(Quiet,"…",.21f,4);
    assert(Open.Jaw>.8f && Round.Jaw<Open.Jaw && Round.Round>.8f && Wide.Round<0 && Quiet==PosadkaFace::Cue{});
    for (const char* Word:{"аба","ама","апа"})
    {
        // At .15 + (1.24+.32)*.096 the lips meet between vowels.
        PosadkaFace::Cue Face;
        PosadkaFace::Say(Face,Word,.30f,4);
        assert(Face.Jaw==0 && Face.Round==0);
    }
    PosadkaFace::Cue Last;
    for (int I=0;I<=120;++I)
    {
        PosadkaFace::Cue Next;
        PosadkaFace::Say(Next,"Иуи",float(I)/120,4);
        assert(std::abs(Last.Round-Next.Round)<.21f);
        Last=Next;
    }
    std::puts("hz,driver,actor_frames,articulated,partner_glance,tension,tsarev_closed_frames,utug_closed_frames");
    for (int Hz:{30,60,120}) for (auto Lead:{Hero::Tsarev,Hero::Utyug}) session(Hz,Lead);
}
