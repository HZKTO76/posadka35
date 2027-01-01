// «Два ключа». Реальная смена фаз Campaign без игрового мира.
#pragma once
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaStationReaction.h"
#include "../Source/Posadka35/PosadkaHandoff.h"
#include <cassert>

namespace DriverReview
{
using namespace PosadkaStory;
enum class Route { Caught, Miss, Tripod, Release, Timeout, Skip, Blocked, Rolling, Second, Bypass };

struct DriverRun
{
    Campaign C;
    PosadkaFace::StationReaction Reaction;
    PosadkaFace::Cue Prior;
    HandoffTalk Talk;
    Input In;
    double Dt;
    int Steps=0;

    DriverRun(bool Utug,Route Way,int Hz):Dt(1./Hz)
    {
        C.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        C.Place=Stop::Station;
        C.SecondPass=Way==Route::Second;
        In.Plate=NumberView::Rear;
        In.Tripod=In.TripodHeld=Way==Route::Tripod || Way==Route::Release || Way==Route::Timeout;
        In.Press=Way==Route::Bypass;
        In.SpeedKmh=In.Tripod || In.Press ? 0.:16.;
        const bool Saved=C.Advance(Dt,In);
        Talk.Tick(C,Dt,true,false);
        if (In.Press)
        {
            Reaction.Tick(C,In,Dt,nullptr);
            assert(Saved && C.Place==Stop::Paint && C.LostSight);
            return;
        }
        assert(!Saved && C.Mode==Phase::Brake);
        while (C.Mode==Phase::Brake)
        {
            Prior=PosadkaFace::Story(C,C.Lead,{},C.Time,false);
            In.Tripod=false;
            if (Way==Route::Release && Steps>=Hz/2) In.TripodHeld=false;
            if (Way==Route::Skip && Steps>=Hz) In.Skip=true;
            if (Way==Route::Timeout || Way==Route::Blocked) In.Plate=NumberView::Hidden;
            In.Handbrake=Way!=Route::Miss && C.Brake.Open() &&
                (Way!=Route::Second || Steps*2>=5*Hz);
            if (Steps>=Hz && Way!=Route::Rolling) In.SpeedKmh=0.;
            const bool Done=C.Advance(Dt,In);
            Talk.Tick(C,Dt,!In.Skip,false);
            Reaction.Tick(C,In,Dt,C.Mode!=Phase::Brake ? &Prior:nullptr);
            if (Done) assert(C.Mode==Phase::Travel && C.Place!=Stop::Station);
            ++Steps;
            assert(Steps<=7*Hz);
        }
        assert(C.Mode==Phase::Travel);
        const bool Cancel=Way==Route::Release || Way==Route::Timeout;
        assert(C.Caught==(Way==Route::Caught || Way==Route::Tripod || Way==Route::Second));
        assert(C.Place==(Cancel ? Stop::Station:(C.Caught ? Stop::Square:Stop::Paint)));
        if (!Cancel) assert(C.StationDriver==C.Lead);
        In={};
    }

    void Step(double Speed=0.)
    {
        In.SpeedKmh=Speed;
        const bool Saved=C.Advance(Dt,In);
        assert(!Saved);
        Talk.Tick(C,Dt,true,false);
        Reaction.Tick(C,In,Dt,nullptr);
    }

    PosadkaFace::Cue Line() const { return PosadkaFace::Passing(C,C.Lead,Talk); }
    PosadkaFace::Cue Face() const { return Reaction.Apply(C,{}); }
};
}
