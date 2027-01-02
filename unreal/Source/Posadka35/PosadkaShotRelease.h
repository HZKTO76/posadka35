// Возврат видимого пешего актёра из жеста встречи или от ручки двери.
// Храним только позу, без состояния задания, реплики или источника звука.
#pragma once
#include "PosadkaExpression.h"

namespace PosadkaActing
{
struct Release
{
    PosadkaFace::Cue Last;
    float Elapsed=.4f,Door=-1.f;
    bool Freed=false;

    void Advance(float Dt,bool Cut)
    {
        if (Cut) *this={};
        else Elapsed=std::min(.4f,Elapsed+Dt);
    }

    void Mark(const PosadkaFace::Cue& Shown,float Latch,bool Success)
    {
        Last=Shown;
        Door=Latch;
        Freed=Success;
        Elapsed=0.f;
    }

    float Fade(float Duration) const {return 1.f-PosadkaFace::Ramp(Elapsed,0.f,Duration);}
    static float ArmWeight(float Age) {return 1.f-PosadkaFace::Ramp(Age,0.f,.39f);}
    float Arms() const {return ArmWeight(Elapsed);}
    // Когда ладонь на макушке, два решения IK работают последовательно.
    // Отвод от волос, раскрытие локтя и опускание руки частично перекрываются.
    // Замедляем середину дуги, где оба поворота складываются.
    float Brush(float T) const
    {
        using PosadkaFace::Ramp;
        const float Hair=PosadkaFace::Beat(T,.86f,1.45f,2.27f,2.94f);
        const float Away=.17f*Ramp(Elapsed,0.f,.108f)+.38f*Ramp(Elapsed,0.f,.315f)
                         +.45f*Ramp(Elapsed,.22f,.39f);
        return Arms()*(1.f-Hair)+(1.f-Away)*Hair;
    }
    float Fingers() const {return Fade(.085f);}

    PosadkaFace::Cue Relax() const
    {
        // После обрыва речи губы смыкаются раньше, чем успеет уйти эмоция.
        const float Mood=Fade(.24f),Mouth=Fade(.115f);
        PosadkaFace::Cue C;
        C.Jaw=Last.Jaw*Mouth;
        C.Round=Last.Round*Mouth;
        C.Smile=Last.Smile*Mood;
        C.Tension=Last.Tension*Mood;
        C.Brow=Last.Brow*Mood;
        C.Squint=Last.Squint*Fade(.17f);
        C.Downturn=Last.Downturn*Mood;
        return C;
    }
};
}
