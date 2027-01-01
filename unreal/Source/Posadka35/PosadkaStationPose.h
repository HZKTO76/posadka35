// «Два ключа». Движение актёра между поиском номера и показом снимка.
// Спуск, выдержка, вход в сцену и смена водителя остаются у Campaign.
#pragma once
#include "PosadkaPhoneTake.h"
#include "PosadkaPhoneClose.h"

namespace PosadkaPassenger
{
// После склейки камера уже видит обоих. Доводим движение рук с той же
// частотой, что и вставку, даже когда PhoneTake перешёл в режим покоя.
inline bool Showing(const PosadkaStory::Campaign& C)
{
    return PresentPhoto(C) && C.Time<InsertEnd+.90;
}

inline Frame Compose(const PosadkaStory::Campaign& C,const PosadkaStory::PhoneTake& Take)
{
    const bool Utug=Take.Actor==PosadkaStory::Hero::Utyug;
    if (PhoneInsert(C)) return ShowPrint(Utug,float(C.Time));

    const float A=Take.Raise();
    Frame F=At(Utug,A,Take.Yaw,Take.Pitch,Take.Seconds,Take.Turn);
    if (Showing(C))
    {
        const float T=float(C.Time-InsertEnd);
        const auto From=ShowPrint(Utug,float(C.Time));
        const float Beat=T-(Utug ? .045f:0.f);
        // Взгляд уходит с дисплея раньше подбородка. Затем локти
        // опускаются, и к следующей реплике телефон лежит в руках.
        const float Hands=Ease(.06f,.80f,Beat);
        const float Head=Ease(.085f,.56f,Beat);
        const float Eyes=Ease(.010f,.194f,Beat);
        F.Offer=1.f-Hands;
        F.Intent=1.f-Ease(.0f,.255f,Beat);
        F.EyeLead=Eyes-Head;
        F.Shut=Ease(.04f,.107f,Beat)*Ease(.226f,.133f,Beat);
        F.X=From.X+(F.X-From.X)*Hands+.65f*4.f*Hands*(1.f-Hands);
        F.Y=From.Y+(F.Y-From.Y)*Hands;
        F.Z=From.Z+(F.Z-From.Z)*Hands;
        F.Pitch=From.Pitch+(F.Pitch-From.Pitch)*Hands;
        F.Yaw=From.Yaw+(F.Yaw-From.Yaw)*Hands;
        F.HeadPitch=From.HeadPitch+(F.HeadPitch-From.HeadPitch)*Head;
        F.HeadYaw=From.HeadYaw+(F.HeadYaw-From.HeadYaw)*Head;
        F.Glance*=Eyes;
    }
    else if (A>0.f && A<1.f)
    {
        // Локти сначала выходят из покоя, запястья довершают наводку.
        // При полной высоте оптика в точности соответствует StationEye.
        const float Arc=4.f*A*(1.f-A);
        const float Side=Utug ? -1.2f:1.f;
        F.X=12.f-4.f*A+.68f*Arc;
        // Номер сначала ловит взгляд. Сдвиг рук догоняет поворот,
        // чтобы остановка наводки не давала толчок поперёк кузова.
        const float Lag=Ease(.85f,0.f,A);
        F.Y+=(Utug ? -.65f:.52f)*Arc-Take.Yaw*.27f*A*Lag;
        F.Yaw-=(Take.Yaw-Side)*A*(1.f-A)*(1.f-A);
        F.Pitch-=.85f*Arc;
        F.HeadPitch+=1.7f*Arc;
        F.EyeLead=-Take.Yaw*Arc/35.f;
    }
    return F;
}
}
