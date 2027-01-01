// One passenger at the station and in the first shot after a good photo.
// Use the same story clocks for both wardrobe-independent pose and mesh tests.
#pragma once
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include "../Source/Posadka35/PosadkaPhoneClose.h"
#ifndef P35_STATION_BASE
#include "../Source/Posadka35/PosadkaStationPose.h"
#endif

namespace StationReview
{
struct Run
{
    PosadkaStory::Campaign Story;
    PosadkaStory::PhoneTake Take;
    PosadkaPassenger::Frame Pose{};
    bool Active=false;
    Run(bool Utug,bool Square)
    {
        using namespace PosadkaStory;
        Story.Place=Square ? Stop::Square:Stop::Station;
        Story.Mode=Square ? Phase::Scene:Phase::Brake;
        Story.Lead=Story.StationDriver=Utug ? Hero::Tsarev:Hero::Utyug;
        Story.Caught=Square;
        Story.Framing=NumberView::Rear;
    }

    void Step(int Tick,int Hz,float Yaw=-12.f,float Pitch=-3.f,bool Miss=false)
    {
        using namespace PosadkaStory;
        if (Story.Mode==Phase::Brake)
        {
            // Часы сигнала управляют мимикой. Время после торможения
            // ещё не идёт, пока водитель только готовится нажать ручник.
            Story.Brake.Time=double(Tick)/Hz;
            Story.Time=0;
        }
        else Story.Time=double(Tick)/Hz;
        if (Tick==Hz && Story.Mode==Phase::Brake)
        {
            Story.Mode=Phase::Travel;
            Story.Place=Miss ? Stop::Paint:Stop::Square;
            Story.Caught=!Miss;
        }
        const bool Update=Take.Tick(Story,Tick ? 1.f/Hz:0.f,Yaw,Pitch);
#ifdef P35_STATION_BASE
        const bool Show=PosadkaPassenger::PhoneInsert(Story);
        if (Update || Show || Active)
        {
            const bool Utug=Take.Actor==Hero::Utyug;
            Pose=Show ? PosadkaPassenger::ShowPrint(Utug,float(Story.Time)):
                PosadkaPassenger::At(Utug,Take.Raise(),Take.Yaw,Take.Pitch,Take.Seconds,Take.Turn);
        }
#else
        const bool Show=PosadkaPassenger::Showing(Story);
        if (Update || Show || Active) Pose=PosadkaPassenger::Compose(Story,Take);
#endif
        Active=Show;
    }
};
}
