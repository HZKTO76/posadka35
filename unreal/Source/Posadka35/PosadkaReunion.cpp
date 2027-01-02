// Бытовой эпизод не меняет Possess, положение актёров или режим камеры.
#include "PosadkaMode.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaCar.h"
#include "PosadkaKros.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include <cmath>

void APosadkaMode::ToggleCompanion()
{
    Companion->CallPartner();
    if (!Companion->Follows()) StreetTalk.StopTalking();
    else
    {
        // Q обрабатывается после TickReunion. Уже на следующем кадре Tab
        // может сбросить маршрут и скорость в HandOver.
        Downtime.Clear();
        Companion->PlayMoment(-1,true,0.f,nullptr);
    }
}

void APosadkaMode::TickReunion(float Dt,bool Switched)
{
    using namespace PosadkaReunion;
    const bool WasActive=Reunion.Now().Active();
    const bool WasPlaying=Downtime.LastAction().Playing();
    Situation S;
    // Стрельба и поездка в больницу продолжаются при передаче управления.
    // Не перебивать их случайным разговором у машины.
    const bool Emergency=bChapters && Chapters.Book.Page>=16 && Chapters.Book.Page<=21;
    S.Present=!Emergency && (bStory || bFreeDuo) && IsValid(Walker) && IsValid(Companion) &&
        !bGarage && !bMap && !Trial.Marked() && !IsValid(Kros) && !Pursuit.Stars && !Car->TyreState().Overturned &&
        Driver->GetPawn()==Walker && Driver->GetViewTarget()==Walker &&
        (Story.Mode==PosadkaStory::Phase::Travel || Story.Mode==PosadkaStory::Phase::Finished);
    if (!S.Present)
    {
        Reunion.Leave();
        Downtime.Clear();
    }
    else
    {
        S.Gap=Walker->GetDistanceTo(Companion);
        // В пределах разговора достаточно прямой видимости. На другой
        // стороне улицы хотя бы один из двоих должен смотреть в сторону второго.
        const auto ToOther=Companion->GetActorLocation()-Walker->GetActorLocation();
        const auto Cone=S.Gap*.26;
        const bool Looking=FVector::DotProduct(Walker->GetControlRotation().Vector(),ToOther)>Cone ||
            FVector::DotProduct(Companion->GetActorForwardVector(),ToOther)<-Cone;
        if (S.Gap<=1200. || (S.Gap<=3000. && Looking))
        {
            const FVector Eye(0,0,73);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaReunionSight),false,Walker);
            Query.AddIgnoredActor(Companion);
            S.Clear=!GetWorld()->LineTraceTestByChannel(Walker->GetActorLocation()+Eye,
                Companion->GetActorLocation()+Eye,ECC_Visibility,Query);
        }
        S.Switched=Switched;
        S.FreeCity=bFreeDuo && !bChapters && !bStory;
        S.Utug=Story.Lead==PosadkaStory::Hero::Utyug;
        if (WasActive || Switched)
        {
            float DX=0,DY=0;
            Driver->GetInputMouseDelta(DX,DY);
            S.Cancel=Walker->GetVelocity().SizeSquared()>25. || Companion->GetVelocity().SizeSquared()>25. ||
                FMath::Abs(DX)+FMath::Abs(DY)>2.f || FMath::Abs(Driver->GetInputAnalogKeyState(EKeys::MouseWheelAxis))>.01f;
            for (const auto& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::SpaceBar,EKeys::BackSpace,
                 EKeys::F,EKeys::Q,EKeys::M,EKeys::V,EKeys::O,EKeys::R,EKeys::F6,EKeys::PageDown})
                if (Driver->IsInputKeyDown(Key)) S.Cancel=true;
            S.Rain=Weather.Rain.Value()>.025;
            S.Night=Weather.Read().Lamps>.5;
            S.ByCar=Walker->GetDistanceTo(Car)<600.;
            if (Switched)
            {
                // Даже когда до Tab напарник не успел начать своё занятие.
                const auto MeetingAt=Walker->GetActorLocation();
                S.Near=Downtime.Town.At(MeetingAt.X,MeetingAt.Y,S.FreeCity);
            }
        }
        if (!Switched && !WasActive)
        {
            const bool Idle=!Companion->Follows() && Companion->GetVelocity().SizeSquared()<=25.;
            Downtime.Wait(Dt,Idle,!S.Clear || S.Gap>500.,!S.Utug,Reunion.Last(),[&]()
            {
                Situation Context;
                Context.Present=Companion->RestingOnGround();
                Context.Utug=!S.Utug;
                Context.Rain=Weather.Rain.Value()>.025;
                Context.Night=Weather.Read().Lamps>.5;
                Context.ByCar=Companion->GetDistanceTo(Car)<600.;
                const auto IdleAt=Companion->GetActorLocation();
                Context.Near=Downtime.Town.At(IdleAt.X,IdleAt.Y,S.FreeCity);
                return Context;
            });
        }
        // После успешного Tab бывший Companion уже стал Walker.
        Reunion.Tick(Dt,S,Switched ? unsigned(FMath::RandHelper(840)):0u,&Downtime.LastAction());
        if (Switched || WasActive) Downtime.Clear();
    }
    const auto& Shot=Reunion.Now();
    if (Shot.Active())
    {
        StreetTalk.StopTalking();
        Talk.StopTalking();
    }
    if (!WasActive && !Shot.Active() && !Switched)
    {
        const auto& Action=Downtime.LastAction();
        if (IsValid(Companion) && (Action.Playing() || WasPlaying))
            Companion->PlayMoment(Action.Playing() ? Action.Beat:-1,true,float(Action.Elapsed),nullptr);
        return;
    }
    if (IsValid(Walker)) Walker->PlayMoment(Shot.Beat,true,float(Shot.Seconds),
        Shot.Pair ? Companion:nullptr,float(Shot.Entry),&Shot);
    if (IsValid(Companion)) Companion->PlayMoment(Shot.Pair ? Shot.Beat:-1,false,float(Shot.Seconds),nullptr,0.f,&Shot);
    if (Shot.Pair && IsValid(Walker) && IsValid(Companion))
    {
        Walker->LookAtPartner(*Companion,float(Shot.Seconds));
        Companion->LookAtPartner(*Walker,float(Shot.Seconds));
    }
}

void APosadkaWalker::LookAtPartner(const APosadkaWalker& Other,float Seconds)
{
    if (!HasHero()) return;
    const auto Delta=Other.GetActorLocation()-GetActorLocation();
    const double Ahead=FVector::DotProduct(GetActorForwardVector(),Delta);
    const double Right=FVector::DotProduct(GetActorRightVector(),Delta);
    const double Distance=std::hypot(Ahead,Right);
    if (Distance>45.)
        Hero->LookAtPartner(Seconds,float(std::atan2(Right,Ahead)),float(std::atan2(Delta.Z,Distance)));
}

void APosadkaWalker::PlayMoment(int Beat,bool First,float Seconds,APosadkaWalker* Other,float Entry,const PosadkaReunion::Moment* Shot)
{
    const float NextTime=Other ? Seconds:float(3.*Seconds/PosadkaReunion::SoloSeconds(Beat,Entry));
    // На ответе заново выбираем плечо относительно второго актёра.
    if (!First || Beat!=MomentBeat || NextTime<MomentTime || (MomentTime<3.f && NextTime>=3.f))
        bMomentMirrored=false;
    MomentBeat=First ? Beat:-1;
    MomentTime=NextTime;
    ReplyActor=Other;
    if (MomentBeat<0 && bMomentVisible)
    {
        if (HasHero()) Hero->SetVisibility(bWaiting || bThirdPerson,true);
        bMomentVisible=false;
    }
    if (HasHero()) Hero->PerformMoment(Beat,First,Seconds+Entry,Shot);
}

bool APosadkaWalker::MomentCamera(FMinimalViewInfo& Out)
{
    if (MomentBeat<0 || bWaiting || !HasHero()) return false;
    // Один проезд перед новым героем, ответ на встречном крупном плане.
    // Сначала проверяем свободный путь на всей длине короткой дуги.
    auto* Subject=MomentTime>=3.f ? ReplyActor.Get():this;
    if (!IsValid(Subject)) return false;
    const double T=FMath::Clamp((double(MomentTime)-(Subject==this ? 0.:3.))/3.,0.,1.);
    const double Ease=T*T*(3.-2.*T);
    const double Side=Subject==this ? 1.:-1.;
    const auto Aim=Subject->GetActorLocation()+FVector(0,0,52);
    const auto Forward=Subject->GetActorForwardVector(),Right=Subject->GetActorRightVector();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaReunionCamera),false,Subject);
    // Продолжаем проезд по той же дуге, даже если исходная сторона освободилась.
    const double Preferred=bMomentMirrored ? -Side:Side;
    for (const double Flank:{Preferred,-Preferred})
    {
        const FVector A=Aim+Forward*191.+Right*(Flank*81.)+FVector(0,0,18);
        const FVector B=Aim+Forward*169.+Right*(Flank*53.)+FVector(0,0,12);
        const auto Eye=FMath::Lerp(A,B,Ease);
        const auto Clear=[&](FVector Start,FVector End)
        {
            return !GetWorld()->SweepTestByChannel(Start,End,FQuat::Identity,ECC_Camera,
                FCollisionShape::MakeSphere(14.f),Query);
        };
        if (!Clear(Aim,A) || !Clear(Aim,B) || !Clear(A,B) || !Clear(Aim,Eye)) continue;
        bMomentMirrored=Flank!=Side;
        Out.Location=Eye;
        Out.Rotation=(Aim-Eye).Rotation();
        Out.FOV=66.f;
        if (!bMomentVisible)
        {
            Hero->ShowForShot();
            bMomentVisible=true;
        }
        return true;
    }
    return false;
}
