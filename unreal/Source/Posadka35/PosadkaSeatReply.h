// «Два ключа». Собеседник справа. Время обеих реплик задаёт HandoffTalk.
// Не управляем предметом, местами героев, QTE или артикуляцией.
#pragma once
#include "PosadkaHandoff.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaExpression.h"

namespace PosadkaPassenger
{
class SeatReply
{
    PosadkaStory::Hero Actor{};
    float Turn=0,Look=0,Nod=0,Blink=0,Concern=0,Question=0;
    float Release=0;
    bool Active=false;

public:
    // Возвращаем true также на первом кадре покоя. Иначе при лимите
    // в 24 Гц на экране может задержаться последняя гласная.
    bool Tick(const PosadkaStory::Campaign& C,const PosadkaStory::HandoffTalk& Talk,float Dt)
    {
        using namespace PosadkaStory;
        const bool Previous=Active;
        if (Actor!=C.Partner() || (C.Mode!=Phase::Travel && C.Mode!=Phase::Brake))
            *this={};
        if (C.Mode!=Phase::Travel || !Talk.Words())
        {
            if (Active)
            {
                Release+=std::clamp(Dt,0.f,.1f);
                if (Release>=.48f || (Turn==0.f && Look==0.f && Nod==0.f && Blink==0.f &&
                    Concern==0.f && Question==0.f)) *this={};
            }
            return Previous;
        }

        Active=true;
        Actor=C.Partner();
        Release=0;
        const bool Utug=Actor==Hero::Utyug;
        const bool Attempt=Talk.AfterAttempt();
        const bool Got=Talk.ShowPhoto();
        const bool Miss=Attempt && !Got;
        // Единая шкала без скачка при смене говорящего на 3,5 с.
        const float T=Talk.LineTime()+(Talk.Speaker()==Actor ? 0.f:3.5f)-(Utug ? .048f:0.f);
        const auto Pulse=[T](float A,float B,float D,float E)
        {
            return PosadkaFace::Beat(T,A,B,D,E);
        };
        // Если номер размыт, сперва рассматриваем кадр. В удачном дубле
        // успеваем встретить взгляд водителя, пока телефон ещё поднят.
        const float Start=Miss ? .83f:Got ? .05f:.18f;
        const float End=Miss ? 2.14f:Got ? 1.19f:1.73f;
        const float Side=Miss ? .88f:Got ? .80f:1.f;
        const float Ask=Pulse(Start+.095f,Start+.69f,End,End+.59f);
        const float Eyes=Pulse(Start,Start+.155f,End-.11f,End+.12f);
        // Последние слова вопроса, пауза, ответ за рулём. Утюг кивает
        // раньше, Царёв чуть дольше слушает.
        const float Wait=Got ? 2.82f:Miss ? 3.21f:3.04f;
        const float Listen=Pulse(Wait+.105f,Wait+.76f,5.28f,6.11f);
        const float Hear=Pulse(Wait,Wait+.17f,5.17f,5.43f);
        Turn=Side*Ask+Listen;
        Look=Side*Eyes+Hear;
        const float Yes=Utug ? 4.18f:4.43f;
        Nod=Pulse(Yes,Yes+.19f,Yes+.23f,Yes+.52f);
        Blink=Pulse(Wait+.016f,Wait+.078f,Wait+.103f,Wait+.206f);
        Concern=Miss ? Pulse(.27f,.82f,1.44f,2.77f):0.f;
        Question=(Got ? .52f:1.f)*Pulse(2.62f,3.06f,3.21f,3.72f);
        return true;
    }

    void Apply(Frame& F,PosadkaFace::Cue& Line) const
    {
        if (!Active || F.Close || F.Utug!=(Actor==PosadkaStory::Hero::Utyug)) return;
        const float W=1.f-Ease(.0f,.48f,Release);
        const float Head=Turn*W;
        const float Eyes=Look*W;
        F.HeadYaw+=((F.Utug ? -31.f:-34.f)-F.HeadYaw)*Head;
        F.HeadPitch+=(-1.5f-F.HeadPitch)*Head-3.6f*Nod*W;
        F.Glance+=Eyes*(1.f-F.Glance);
        F.EyeLead+=.44f*(Eyes-Head);
        F.Shut+=(1.f-F.Shut)*Blink*W;
        // Во время кивка удерживаем взгляд на собеседнике.
        Line.Pitch+=.048f*Nod*W;
        Line.Brow=std::clamp(Line.Brow+(.22f*Question-.44f*Concern)*W,-1.f,1.f);
        Line.Tension=std::max(Line.Tension,.33f*Concern*W);
        Line.Downturn=std::max(Line.Downturn,(F.Utug ? .66f:.22f)*Concern*W);
    }
};
}
