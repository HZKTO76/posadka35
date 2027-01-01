// Выражение следует за тем, кто говорит, а не за местом в автомобиле.
#pragma once
#include "PosadkaExpression.h"
#include "PosadkaFinale.h"
#include "PosadkaFirstTake.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaPhoneTake.h"
#include "PosadkaEncorePose.h"

namespace PosadkaFace
{
// Накладываем поворот на исходную посадку при текущем угле руля.
// Шея ведёт основание головы, обе кисти и позвоночник остаются на месте.
inline void DriverLook(const Cue& Face,float* Bones)
{
    if (Face.DriverYaw==0.f && Face.DriverPitch==0.f) return;
    using namespace PosadkaPassenger;
    for (int I:{3,4})
    {
        const float W=I==3 ? .47f:1.f;
        const Vec Bind=I==3 ? Vec{0,1.49f,-.005f}:Vec{0,1.57f,.007f};
        const Mount Turn({0,0,0,Face.DriverPitch*W,Face.DriverYaw*W,0,0,0});
        const Axes Delta{Turn.Right*(-1.f),Turn.Up,Turn.Forward};
        Delta.InChest(Get(Bones,I)).Put(Bones,I,Bind,Get(Bones,I-1).Point(Bind));
    }
}

inline void SeatEyes(PosadkaDuoPose::Layer& Layer,const Cue& Face,bool Utug,float Seconds)
{
    if (Utug) Layer.Closed=PosadkaRig::Blink(Seconds*(166.f/160.f)+1.57f);
    Layer.EyeYaw+=Face.Glance;
    Layer.EyePitch+=Face.Pitch;
}

// Вставка снимается в другом масштабе. В общем плане глаза переводятся
// с дисплея на водителя чуть раньше головы, веки прикрываются на повороте.
inline void PassengerEyes(PosadkaDuoPose::Layer& Layer,const PosadkaPassenger::Frame& F)
{
    if (F.Close) return;
    if (F.Intent>.5f) Layer.Clock=0;
    Layer.EyeYaw+=(-.075f-Layer.EyeYaw)*F.Intent-.11f*F.EyeLead;
    Layer.EyePitch+=(-.045f-Layer.EyePitch)*F.Intent;
    Layer.Closed+=(.03f-Layer.Closed)*F.Intent;
    Layer.Closed+=(1.f-Layer.Closed)*F.Shut;
}

// Во время спуска таймер ручника может уже завершиться. Пассажир
// ещё проверяет снимок, пока держит телефон у лица. Сохраняем речь,
// прищур при точной наводке и отдельную реакцию на дорогу поверх неё.
inline Cue FramingPhoto(const PosadkaPassenger::Frame& F,Cue Line)
{
    if (F.Lift<=0.f || F.Close) return Line;
    const float Watch=F.Lift*(1.f-Line.Smile);
    Line.Tension=std::max(Line.Tension,.36f*Watch);
    Line.Squint=std::max(Line.Squint,.12f*Watch);
    Line.Brow=std::min(Line.Brow,-.43f*Watch);
    if (F.Utug) Line.Downturn=std::max(Line.Downturn,.82f*Watch);
    return Line;
}

inline void SeatBrow(const PosadkaRig::Model& Avatar,const PosadkaRig::Vertex& V,
                     Vec& P,float Amount,bool Utug,float Weight)
{
    if (Weight<=0.f) return Brow(V,P,Amount,Utug);
    if (Weight>=1.f) return PosadkaPassenger::Brow(Avatar,V,P);
    Vec Screen{},Line{};
    PosadkaPassenger::Brow(Avatar,V,Screen);
    Brow(V,Line,Amount,Utug);
    P=P+Screen*Weight+Line*(1.f-Weight);
}

inline Cue Recording(bool Utug,bool Encore,float T,float Hold=0.f,bool Solo=false)
{
    const auto D=Encore ? PosadkaEncore::Speech(Utug,T,Solo):PosadkaFirst::Speech(Utug,T);
    Cue C;
    C.Jaw=D.Jaw; C.Round=D.Round;
    if (Encore)
    {
        const float Bet=Beat(T,3.19f,3.76f,4.58f,6.16f);
        const float Answer=Beat(T,11.39f,12.27f,13.5f,14.51f);
        C.Smile=Utug ? .79f*Bet+.49f*Answer:.48f*Beat(T,3.73f,4.33f,5.62f,6.44f)+.34f*Answer;
        C.Tension=(Utug ? .14f:.47f)*Beat(T,6.5f,7.6f,8.67f,9.51f);
        C.Brow=.58f*Bet-.51f*C.Tension+.25f*Answer;
        if (Utug)
        {
            const float Ask=Beat(T,5.21f,5.58f,5.94f,6.36f);
            C.Brow+=.39f*Ask;
            C.Smile*=1.f-.76f*Ask;
        }
        const float React=Beat(T,14.53f,15.11f,15.52f,15.98f);
        if (Solo)
        {
            C.Tension+=(Utug ? .54f:.38f)*React;
            C.Brow-=(Utug ? .49f:.29f)*React;
        }
        else C.Smile+=(Utug ? .31f:.19f)*React;
    }
    else
    {
        const float Reply=Beat(T,2.04f,2.62f,3.28f,4.36f);
        C.Smile=Utug ? .57f*Reply:.23f*Beat(T,2.84f,3.38f,3.87f,4.66f);
        C.Tension=Utug ? .29f*Beat(T,5.01f,5.6f,6.11f,6.9f):.25f*Beat(T,.09f,.52f,1.42f,2.24f);
        C.Brow=(Utug ? .38f:.15f)*Reply-.48f*C.Tension;
        if (Hold!=0.f)
        {
            // На удержании ключа часы музыки стоят. Завершаем слог
            // и отвечаем движением бровей, не застывая с открытым ртом.
            const float Wait=std::abs(Hold);
            const float After=T-float(PosadkaStory::FirstTake::KeyContact);
            const float Pause=Ramp(Wait,0.f,.14f)*(1-Ramp(After,0.f,.22f));
            C.Jaw*=1-Pause;
            C.Round*=1-Pause;
            const float Check=Beat(Wait+After,.07f,.36f,.57f,1.34f)*(1-Ramp(After,0.f,.38f));
            C.Brow+=(Utug ? .42f:-.31f)*Check;
            C.Tension+=(Utug ? .09f:.23f)*Check;
        }
    }
    C.Squint=.16f*C.Smile+.08f*C.Tension;
    return C;
}

// Уличный диалог и передача руля живут отдельно от четырёхсекундных планов.
// Напарник отвечает в своей половине разговора, даже если поменялся водитель.
template<class Conversation>
inline Cue Passing(const PosadkaStory::Campaign& C,PosadkaStory::Hero Actor,const Conversation& Chat)
{
    Cue Result;
    if (C.Mode!=PosadkaStory::Phase::Travel || !Chat.Words()) return Result;
    const bool Speaking=Actor==Chat.Speaker();
    const float T=Chat.LineTime();
    if (Speaking) Say(Result,Chat.Words(),T,3.5f);
    const float W=Speaking ? Beat(T,.04f,.29f,1.84f,3.35f):Beat(T,.31f,.61f,1.59f,3.f);
    const bool Fond=C.Place==PosadkaStory::Stop::Station && C.Together;
    if (Fond) Result.Smile=(Speaking ? .36f:.42f)*W;
    else Result.Tension=(Speaking ? .21f:.12f)*W;
    Result.Brow=(Speaking ? .25f:-.19f)*W;
    Result.Squint=.08f*W;
    return Result;
}

inline Cue Story(const PosadkaStory::Campaign& C,PosadkaStory::Hero Actor,
                 PosadkaStory::Line Line,double Clock,bool Argument)
{
    using namespace PosadkaStory;
    Cue Result;
    const bool Utug=Actor==Hero::Utyug;
    if (C.Mode==Phase::Brake)
    {
        if (C.Tripod)
        {
            const float Watch=Ramp(float(C.Time),.06f,.46f);
            const float Sharp=Ramp(float(C.Focus),0.f,.40f);
            // Водитель ждёт. Напарник прищуривается, поймав номер.
            if (Actor==C.Lead) return {0,.13f*Watch,.19f*Watch,.032f*Watch};
            return {0,.18f*Watch,-.31f*Watch,.08f*Watch+.18f*Sharp};
        }
        const float Alert=Ramp(float(C.Brake.Time),.04f,.53f)*(1-Ramp(float(C.Time),2.42f,2.89f));
        return {0,.36f*Alert,-.43f*Alert,.12f*Alert};
    }
    if (C.Tragedy() && C.Place==Stop::End && C.Time>=20. &&
        Utug==(C.Final==Ending::TsarevAlone)) return {};
    if (C.Mode!=Phase::Scene && !Argument) return Result;
    const bool Speaking=Line.Speaker && std::string_view(Line.Speaker)==Name(Actor);
    const float T=float(std::fmod(Clock,4.));
    const float Active=Beat(T,.04f,.38f,2.93f,3.92f);
    const float Reaction=Beat(T,.24f,.61f,2.02f,3.72f);
    const bool Danger=C.Tragedy() || Argument || C.Place==Stop::Square ||
                      (C.WitnessStopsLive() && C.Time<16.);
    const bool Warm=Finale(C) && !Danger && C.Final==Ending::Premiere &&
        (C.Time>=16. || (C.Time<12. && C.Mix!=Job::Broken && C.Keys!=Job::Broken));
    if (Speaking && Line.Words) Say(Result,Line.Words,T,4.f);
    const float Amount=Speaking ? Active:Reaction;
    if (Danger)
    {
        Result.Tension=(C.Tragedy() ? .95f:.68f)*Amount;
        Result.Brow=-.84f*Amount;
        Result.Squint=(Speaking ? .11f:.18f)*Amount;
    }
    else if (Warm)
    {
        Result.Smile=(Utug ? .57f:.42f)*Amount;
        Result.Brow=(Speaking ? .22f:.33f)*Amount;
        Result.Squint=.1f*Amount;
    }
    else
    {
        Result.Brow=(Speaking ? .25f:-.21f)*Amount;
        Result.Tension=.17f*Amount;
    }
    // За рулём разрешаем отвести взгляд от дороги только в остановленном плане.
    if (PhoneTake::Seated(C) && Line.Speaker && Name(Campaign::Other(Actor))==std::string_view(Line.Speaker))
    {
        Result.Glance=(Actor==C.Lead ? .143f:-.083f)*Beat(T,.16f,.32f,1.3f,1.68f);
        Result.Pitch=-.032f*Beat(T,1.22f,1.55f,1.76f,2.28f);
    }
    // На вставке PhoneClose удерживает взгляд и брови. Пассажир уже
    // произносит первую реплику Грому, её артикуляция переживает склейку.
    if (PosadkaPassenger::PresentPhoto(C) && Actor==C.Partner() && !Argument)
    {
        if (PosadkaPassenger::PhoneInsert(C))
        {
            Cue Mouth;
            Mouth.Jaw=Result.Jaw;
            Mouth.Round=Result.Round;
            return Mouth;
        }
        // Артикуляция привязана к реплике, реакция щёк и век к склейке.
        const float Weight=Ramp(float(C.Time-PosadkaPassenger::InsertEnd),0.f,.18f);
        Result.Tension*=Weight;
        Result.Squint*=Weight;
    }
    return Result;
}
}
