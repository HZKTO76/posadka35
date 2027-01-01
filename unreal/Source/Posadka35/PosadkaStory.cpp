// Опциональная дорожная история для -PosadkaStory. Контрольные точки
// относятся к общему делу, машина и её повреждения остаются в симуляции.
#include "PosadkaStory.h"
#include "PosadkaMode.h"
#include "PosadkaTwoKeys.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaFinale.h"
#include "PosadkaDelivery.h"
#include "Components/StaticMeshComponent.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaKros.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/RectLightComponent.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void APosadkaMode::ReadStoryPoints()
{
    Downtime.Seed(FPlatformTime::Cycles());
    const TArray<TSharedPtr<FJsonValue>>* Points=nullptr;
    if (!Data->TryGetArrayField(TEXT("poi"),Points)) return;
    for (const auto& Entry:*Points)
    {
        const TSharedPtr<FJsonObject>* Object=nullptr;
        const TArray<TSharedPtr<FJsonValue>>* P=nullptr;
        FString Id;
        double X,Y;
        if (!Entry || !Entry->TryGetObject(Object) || !*Object ||
            !(*Object)->TryGetStringField(TEXT("id"),Id) || Id.IsEmpty() ||
            !(*Object)->TryGetArrayField(TEXT("position"),P) || P->Num()<2 ||
            !(*P)[0] || !(*P)[1] || !(*P)[0]->TryGetNumber(X) || !(*P)[1]->TryGetNumber(Y) ||
            !FMath::IsFinite(X) || !FMath::IsFinite(Y)) continue;
        StoryPoints.Add(Id,FVector2D(X,Y));
    }
    for (auto& Point:Downtime.Town.Points)
    {
        if (const auto* Coord=StoryPoints.Find(UTF8_TO_TCHAR(Point.Name())))
        {
            Point.X=Coord->X;
            Point.Y=Coord->Y;
            Point.Valid=true;
        }
    }
}

void APosadkaMode::BeginStory()
{
    using PosadkaStory::Stop;
    bStoryRehearsal=FParse::Param(FCommandLine::Get(),TEXT("StoryRehearsal"));
    // Только явная репетиция. Ошибка чтения сохранения ниже тоже выставляет bStoryRehearsal.
    bKrosPending=bStoryRehearsal && FParse::Param(FCommandLine::Get(),TEXT("KrosCarry"));
    for (Stop At:{Stop::Projector,Stop::Parts,Stop::Shop,Stop::Station,Stop::Paint,Stop::Square,Stop::Garage})
    {
        if (StoryPoints.Contains(UTF8_TO_TCHAR(PosadkaStory::PointId(At)))) continue;
        bStory=false;
        Error=TEXT("В карте Харовска нет точки маршрута «Два ключа»");
        return;
    }
    RestoreLead();
}

FString APosadkaMode::StoryPoint() const
{
    return UTF8_TO_TCHAR(PosadkaStory::PointId(Dispute.Target(Story)));
}

double APosadkaMode::StoryDistance(PosadkaStory::Stop Destination) const
{
    if (Destination==PosadkaStory::Stop::Start || Destination==PosadkaStory::Stop::End) return 0.;
    const auto* Target=StoryPoints.Find(UTF8_TO_TCHAR(PosadkaStory::PointId(Destination)));
    if (!Target || !Car) return -1.;
    const auto P=Car->GetActorLocation();
    return .01*FVector2D::Distance(FVector2D(P.X,P.Y),*Target);
}

// Отражённый свет от передней панели. Малый радиус и только диффузная
// составляющая, чтобы прямоугольник не читался на стекле и на кузове.
void APosadkaMode::StoryLight(bool bDriverShot,bool bRight)
{
    if (!bDriverShot)
    {
        if (StoryFill && StoryFill->IsVisible()) StoryFill->SetVisibility(false);
        return;
    }
    if (!StoryFill)
    {
        StoryFill=NewObject<URectLightComponent>(Car);
        StoryFill->SetupAttachment(Car->Body);
        StoryFill->SetMobility(EComponentMobility::Movable);
        StoryFill->SetVisibility(false);
        StoryFill->SetSourceWidth(32.f);
        StoryFill->SetSourceHeight(15.f);
        StoryFill->SetIntensityUnits(ELightUnits::Lumens);
        StoryFill->SetLightColor(FLinearColor(1.f,.897f,.802f));
        StoryFill->SetAttenuationRadius(88.f);
        StoryFill->SetVolumetricScatteringIntensity(0.f);
        StoryFill->SpecularScale=0.f;
        StoryFill->SetCastShadows(false);
        StoryFill->RegisterComponent();
    }
    if (!StoryFill->IsVisible() || (StoryFill->GetRelativeLocation().Y>0.)!=bRight)
    {
        const double Side=bRight ? 1.:-1.;
        const FVector From(16,51*Side,110),To(-29,36*Side,117);
        StoryFill->SetRelativeLocationAndRotation(From,(To-From).Rotation());
        StoryFill->SetIntensity(PosadkaStory::FillLumens(Weather.Read().SunLux));
        StoryFill->SetVisibility(true);
    }
}

void APosadkaMode::EndStoryShot()
{
    StopRescue();
    StopFinaleAudio();
    if (!bStoryDriving) return;
    StoryLight(false);
    bStoryDriving=false;
    Car->SetActorTickEnabled(true);
    if (Driver->GetViewTarget()==StoryCamera) Driver->SetViewTarget(Car);
}

bool APosadkaMode::InMemory() const
{
    return IsValid(Kros) && Driver && Driver->GetViewTarget()==Kros;
}

bool APosadkaMode::CanRecallWedding() const
{
    using PosadkaStory::Stop;
    if (!Story.Together || Story.Mode!=PosadkaStory::Phase::Travel || Story.Place!=Stop::Station ||
        bMissingCast || Walker || !Car || !Driver || Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car ||
        Pursuit.Stars || Variant!=PosadkaLineup::Torp || Car->TyreState().Overturned ||
        !(Car->GetVelocity().Size()*.036<1.)) return false;
    const double Metres=StoryDistance(Stop::Shop);
    return Metres>=0. && Metres<=PosadkaStory::Campaign::Radius(Stop::Shop);
}

bool APosadkaMode::StartKros()
{
    Talk.StopTalking();
    bKrosObstructed=false;
    Kros=GetWorld()->SpawnActor<APosadkaKros>();
    if (!Kros || !Kros->Start(Car,Driver))
    {
        bMissingCast=Kros && Kros->MissingCast();
        bKrosObstructed=!bMissingCast;
        if (Kros) Kros->Destroy();
        Kros=nullptr;
        UE_LOG(LogTemp,Warning,TEXT("POSADKA_KROS_SKIPPED"));
        return false;
    }
    Memory.Reset(Story.Lead,Driver->IsInputKeyDown(EKeys::E));
    // Мягкий свет из дверей у края кадра. Источник принадлежит сцене,
    // без теней и блика на мокром асфальте. Днём хватает солнца.
    if (Weather.Read().SunLux<1000.)
    {
        auto* Bounce=NewObject<URectLightComponent>(Kros);
        Bounce->SetupAttachment(Kros->GetRootComponent());
        Bounce->SetMobility(EComponentMobility::Movable);
        const FVector From(182,-145,225);
        Bounce->SetRelativeLocationAndRotation(From,(FVector(18,0,136)-From).Rotation());
        Bounce->SetSourceWidth(120.f);
        Bounce->SetSourceHeight(180.f);
        Bounce->SetIntensityUnits(ELightUnits::Lumens);
        Bounce->SetIntensity(850.f);
        Bounce->SetLightColor(FLinearColor(1.f,.79f,.59f));
        Bounce->SetAttenuationRadius(385.f);
        Bounce->SpecularScale=0.f;
        Bounce->SetVolumetricScatteringIntensity(0.f);
        Bounce->SetCastShadows(false);
        Bounce->RegisterComponent();
    }
    return true;
}

bool APosadkaMode::TickStory(float Dt)
{
    using PosadkaStory::Phase;
    const bool bWasFramed=Story.Framed();
    const bool bComparing=Reel.Open();
    const bool bInspecting=Order.Open();
    const bool bParts=Story.Place==PosadkaStory::Stop::Parts;
    if (Order.Copied && (!bParts || !bWasFramed)) Order={};
    const bool bDebut=Debut.Open();
    const bool bEncore=Remix.Open();
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const bool bReset=LostRescueView() || Press(EKeys::PageDown) || (!bDebut && !bEncore && !bComparing && !bInspecting && !IsValid(Kros) && Press(EKeys::R)) || Press(EKeys::F6) ||
        (Walker ? Walker->GetActorLocation() : Car->GetActorLocation()).Z < -3000.;
    const bool bClear=!bReset && Variant==PosadkaLineup::Torp && !Pursuit.Stars && !Car->TyreState().Overturned;
    if (!bClear || !Walker || IsValid(Kros) || Press(EKeys::BackSpace)) StreetTalk.StopTalking();
    if (!bClear || Walker || IsValid(Kros) || Press(EKeys::BackSpace))
    {
        Talk.StopTalking();
        AfterPhoto={};
    }
    if (!PosadkaStory::Confrontation::KeepPhoto(Story)) StationPhoto=nullptr;
    if (!bClear || Walker || IsValid(Kros))
    {
        if (Dispute.ShowingReceipt(Story)) ReleaseWaybills();
        Dispute={};
    }
    const double InspectDistance=bInspecting && bParts ? StoryDistance(Story.Place):0.;
    if ((bInspecting || bComparing || Errand.Open()) && (!bClear || Walker || IsValid(Kros) || bKrosPending ||
        Story.Mode!=Phase::Travel || (bInspecting && (!bParts || !CanPassKey() ||
            !(InspectDistance>=0. && InspectDistance<=Story.Radius()) || Order.Reverse()!=(Story.Lead==PosadkaStory::Hero::Tsarev))) ||
        (bComparing && Story.Place!=PosadkaStory::Stop::Projector) ||
        Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car))
    {
        // Вернуть ход машине, не перехватывая управление чужой камерой.
        Errand={};
        if (bInspecting)
        {
            Order={};
            ReleaseWaybills();
        }
        if (bComparing)
        {
            Reel={};
            ReleaseProjector();
        }
        bStoryDriving=false;
        Car->SetActorTickEnabled(true);
        return false;
    }
    if (bEncore)
    {
        const bool bHere=bClear && !Walker && !IsValid(Kros) && Driver->GetPawn()==Car &&
            (Story.Place==PosadkaStory::Stop::Shop || PosadkaStory::SideJob::AfterKeys(Story)) &&
            Story.Mode==Phase::Travel;
        if (bHere && Remix.Advance(Dt,Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E),
            Press(EKeys::BackSpace),Press(EKeys::R)) && UpdateEncore()) return true;
        StopEncore();
        return bClear;
    }
    if (bDebut)
    {
        if (!bClear || Walker || Driver->GetPawn()!=Car || Story.Place!=PosadkaStory::Stop::Start ||
            Story.Mode!=Phase::Scene)
        {
            StopFirstTake();
            if (Story.Place==PosadkaStory::Stop::Start) Story.Interrupt();
            return false;
        }
        if (Debut.Advance(Dt,Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E),
            Press(EKeys::BackSpace),Press(EKeys::R)) && UpdateFirstTake()) return true;
        StopFirstTake();
        // При внешней смене камеры не перехватываем её обычным планом.
        if (Driver->GetViewTarget()!=Car)
        {
            Story.Interrupt();
            return true;
        }
    }
    if (bKrosPending)
    {
        bKrosPending=false;
        if (bClear && !Walker && !Press(EKeys::BackSpace) && StartKros()) return true;
    }
    if (IsValid(Kros))
    {
        // Повтор перезапускает только воспоминание. R не сбрасывает машину.
        if (bClear && InMemory() && Memory.Advance(FMath::Min(double(Dt),.1),
            Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E),Press(EKeys::BackSpace),Press(EKeys::R)) &&
            Kros->Advance(float(Memory.Actors()),float(Memory.Camera()))) return true;
        Kros->Stop();
        Kros->Destroy();
        Kros=nullptr;
        if (bClear) return true;
    }
    if (!bClear)
    {
        Order={};
        if (bWasFramed || Story.Mode==Phase::Brake) Story.Interrupt();
        EndStoryShot();
        return false;
    }
    PosadkaStory::Input In;
    In.Metres=StoryDistance(Story.Place);
    In.GarageMetres=StoryDistance(PosadkaStory::Stop::Garage);
    In.SpeedKmh=(Walker ? Walker->GetVelocity() : Car->GetVelocity()).Size()*.036;
    In.Press=Press(EKeys::Enter) && In.SpeedKmh<1.;
    In.Skip=Press(EKeys::BackSpace);
    if (Errand.Open())
    {
        const bool One=Press(EKeys::One),Two=Press(EKeys::Two);
        const int Pick=One==Two ? 0:One ? 1:2;
        const bool AtStop=CanPassKey() && PosadkaStory::SideJob::At(Story,
            StoryDistance(PosadkaStory::SideJob::Destination(Story)),In.SpeedKmh);
        const bool bMix=Errand.IsMix();
        const bool bDone=Errand.Tick(Story,Dt,Pick,Press(EKeys::E),Driver->IsInputKeyDown(EKeys::E),In.Skip || !AtStop);
        if (bDone) RecordLead();
        if (!Errand.Open()) EndStoryShot();
        if (bMix && bDone)
        {
            Remix.Start(Story.Lead,Story.Mix,Driver->IsInputKeyDown(EKeys::E));
            if (!StartEncore()) StopEncore();
        }
        return true;
    }
    const auto PauseConversation=[this]()
    {
        Talk.StopTalking();
        // При остановке тика нельзя оставить водителя на середине гласной.
        if (IsValid(Car->Pilot)) Car->Pilot->Drive(0.f,float(Car->Drive.Steer/.62));
        bStoryDriving=true;
        Car->SetActorTickEnabled(false);
    };
    if (!Walker && !In.Press && !In.Skip && Press(EKeys::E) && !Press(EKeys::Tab) && !Press(EKeys::F) &&
        PosadkaStory::SideJob::RightHero(Story) && CanPassKey() &&
        Errand.Start(Story,StoryDistance(PosadkaStory::SideJob::Destination(Story)),In.SpeedKmh))
    {
        PauseConversation();
        return true;
    }
    if (bInspecting)
    {
        const bool Left=Press(EKeys::Left),Right=Press(EKeys::Right);
        const int Direction=int(Right || Driver->IsInputKeyDown(EKeys::Right))-
                            int(Left || Driver->IsInputKeyDown(EKeys::Left));
        if (!Order.Tick(Dt,Direction,Left || Right,Press(EKeys::E),Driver->IsInputKeyDown(EKeys::E),
            Press(EKeys::Tab) && !Press(EKeys::F),Press(EKeys::R),In.Skip,[this]
            {
                if (!PassKey()) return false;
                RecordLead(); // пока только смена водителя
                return true;
            })) return true;
        ReleaseWaybills();
        // Заказ нашёл Утюг, а копию держит Царёв. Не проверять CanStart
        // повторно и не пропускать диалог тем же нажатием Backspace.
        Story.Time=0.;
        Story.Mode=Phase::Scene;
    }
    else if (!Walker && bParts && Story.Mode==Phase::Travel && In.Press)
    {
        In.Press=!In.Skip && !Press(EKeys::Tab) && !Press(EKeys::F) && Story.CanStart() &&
            In.Metres>=0. && In.Metres<=Story.Radius() && CanPassKey();
        Order={};
        if (In.Press && LoadWaybills())
        {
            PauseConversation();
            Order.Start();
            return true;
        }
    }
    else if (bComparing)
    {
        // До выхода из просмотра остаёмся в Travel с камерой машины.
        // Обычный PassKey проверяет право управления и меняет сетку водителя.
        const bool Left=Press(EKeys::Left),Right=Press(EKeys::Right);
        const int Direction=int(Right || Driver->IsInputKeyDown(EKeys::Right))-
                            int(Left || Driver->IsInputKeyDown(EKeys::Left));
        if (!Reel.Tick(Dt,Direction,Left || Right,Press(EKeys::E),Driver->IsInputKeyDown(EKeys::E),
            Press(EKeys::Tab) && !Press(EKeys::F),Press(EKeys::R),In.Skip,[this]
            {
                if (!PassKey()) return false;
                RecordLead();
                return true;
            })) return true;

        ReleaseProjector();
        // CanStart проверял Царёва на входе. После передачи заключительный
        // план остаётся за Утюгом. Не повторяем Tab или пропуск на этом кадре.
        Story.Compared=Reel.Solved;
        Story.Time=0.;
        Story.Mode=Phase::Scene;
    }
    else if (!Walker && Story.Place==PosadkaStory::Stop::Projector && Story.Mode==Phase::Travel && In.Press)
    {
        In.Press=!In.Skip && !Press(EKeys::Tab) && !Press(EKeys::F) && Story.CanStart() &&
            In.Metres>=0. && In.Metres<=Story.Radius() && CanPassKey();
        Reel={};
        Story.Compared=false;
        // Если кадры недоступны, Advance запускает исходную сцену из ДК.
        if (In.Press && LoadProjector())
        {
            PauseConversation();
            Reel.Start();
            return true;
        }
    }
    // До вокзала у «Кубены» можно переиграть эпизод от лица напарника.
    // Уже сделанный выбор не повторяется и не вызывает SaveStory.
    if (In.Press && !In.Skip && !Press(EKeys::Tab) && CanRecallWedding())
    {
        StartKros();
        return true;
    }
    In.Handbrake=Driver->IsInputKeyDown(EKeys::SpaceBar);
    const bool bShooting=Story.Mode==Phase::Brake;
    In.TripodHeld=!Walker && Driver->IsInputKeyDown(EKeys::E);
    In.Tripod=In.TripodHeld && Press(EKeys::E) && !Press(EKeys::Tab) && !Press(EKeys::F) &&
        !In.Press && !In.Skip;
    if (!Walker && Story.Place==PosadkaStory::Stop::Station && In.Metres>=0. && In.Metres<=65. &&
        (bShooting || ((In.Tripod || Story.TripodArmed) && In.SpeedKmh<1.) || Story.PhotoSpeed(In.SpeedKmh)))
        In.Plate=StationPlate();
    if (Story.Mode==Phase::Choice)
        In.Pick=Press(EKeys::One) ? 1 : Press(EKeys::Two) ? 2 : Press(EKeys::Three) ? 3 : Press(EKeys::Four) ? 4 : 0;

    const bool bReading=Dispute.ShowingReceipt(Story);
    const bool bConsumed=bDebut || bComparing || bInspecting || (!Walker && Dispute.Tick(Story,Dt,Press(EKeys::E),In.Skip,In.Pick));
    if (bReading!=Dispute.ShowingReceipt(Story))
    {
        if (bReading) ReleaseWaybills();
        else LoadReceipt(); // Две фотографии, в том числе после загрузки профиля.
    }
    const bool bSwap=!bConsumed && Press(EKeys::Tab) && !Press(EKeys::F) && PassKey();
    // В движении пробел остаётся реальным ручником. Успех требует
    // фактической остановки по всем компонентам скорости.
    // Тот же предел накопления, что у физики машины после паузы редактора.
    const double Step=Story.Mode==Phase::Brake ? FMath::Min(double(Dt),.1) : double(Dt);
    const bool bShopChoice=Story.Mode==Phase::Choice && Story.Place==PosadkaStory::Stop::Shop;
    const auto BeforePhoto=bShooting ? PosadkaFace::Story(Story,Story.Lead,{},Story.Time,false):PosadkaFace::Cue{};
    const bool bCheckpoint=bSwap || (!Walker && !bConsumed && Story.Advance(Step,In));
    AfterPhoto.Tick(Story,In,Step,bShooting && Story.Mode!=Phase::Brake ? &BeforePhoto:nullptr);
    if (bCheckpoint)
    {
        if (bParts && bWasFramed && Story.Place==PosadkaStory::Stop::Shop)
        {
            Story.Receipt=Order.Copied;
            Order={};
        }
        if (bShooting && Story.Caught) TakeStationPhoto(In.Plate);
        if (!PosadkaStory::Confrontation::KeepPhoto(Story)) StationPhoto=nullptr;
        RecordLead();
    }
    const bool Walking=bClear && !bSwap && IsValid(Walker) && IsValid(Companion) &&
        Companion->Follows() && !In.Skip && !Press(EKeys::F) && !Press(EKeys::Q) && !Press(EKeys::BackSpace);
    StreetTalk.Tick(Story,Step,Walking,Walking ? Walker->GetDistanceTo(Companion):0.);
    Talk.Tick(Story,Step,!Walker && !In.Skip && !Press(EKeys::F),bSwap);
    if (!Story.Framed())
    {
        EndStoryShot();
        // В журнал попадает решение игрока. Пропуск, перезапуск, отсутствие
        // площадки или загрузка той же записи не повторяют выбор у магазина.
        if (bShopChoice && bCheckpoint && Story.Together && Story.Place==PosadkaStory::Stop::Station)
            StartKros();
        return bWasFramed || bSwap;
    }
    if (!bWasFramed && Story.Place==PosadkaStory::Stop::Start && Story.Mode==Phase::Scene)
    {
        // Обычная сцена уже поставлена на нулевой кадр. Первым
        // проигрываем воспоминание, не меняя водителя и контрольную точку.
        Debut.Start(Story.Lead,Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E));
        if (StartFirstTake()) return true;
        StopFirstTake(); // если декорации недоступны, сразу переходим к звонку
    }
    if (!StoryCamera)
    {
        StoryCamera=GetWorld()->SpawnActor<ACameraActor>();
        if (!StoryCamera)
        {
            Story.Interrupt();
            EndStoryShot();
            StoryWarning=TEXT("Не удалось создать камеру сцены");
            return true;
        }
        auto* Lens=StoryCamera->GetCameraComponent();
        Lens->bConstrainAspectRatio=false;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    }
    if (!bStoryDriving)
    {
        // Только на остановке. SetParked сбросил бы состояние подвески
        // и спрятал водителя, поэтому приостанавливаем тик самого Pawn.
        bStoryDriving=true;
        Car->SetActorTickEnabled(false);
    }
    FinaleAudio();
    MixerSignal.Tick(Story,Press(EKeys::E));
    if (ShowRescue()) return true;
    const double Clock=Dispute.Open() ? Dispute.Time : Story.Time;
    const int Cut=PosadkaStory::Cut(Clock);
    auto Line=Dispute.Open() ? Dispute.Exchange(Story):PosadkaStory::CurrentLine(Story,Reel.Solved,Order.Copied);
    Line.Words=MixerSignal.Reply(Story,Debut.Playback(Story,Line.Words));
    const auto Delivery=PosadkaFace::Story(Story,Story.Lead,Line,Clock,Dispute.Open());
    Car->Pilot->Drive(Dt,float(Car->Drive.Steer/.62),&Delivery);
    using PosadkaStory::Shot;
    const auto Plan=Line.Camera==Shot::Witness && (!IsValid(Passenger) || !Passenger->IsVisible())
        ? Shot::Establish:Line.Camera;
    const bool bClose=Plan==Shot::Witness && PosadkaPassenger::PhoneInsert(Story);
    const auto Frame=bClose ? PosadkaPassenger::CloseLens() :
        PosadkaStory::Finale(Story) ? PosadkaStory::FinalCamera(Story,Plan) :
        PosadkaStory::Frame(Plan,(Clock-4.*Cut)*.25);
    const auto T=bClose ? Car->Body->GetComponentTransform():Car->GetActorTransform();
    const auto Aim=T.TransformPositionNoScale(FVector(Frame.AimX,Frame.AimY,Frame.AimZ));
    auto Eye=T.TransformPositionNoScale(FVector(Frame.X,Frame.Y,Frame.Z));
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaStoryShot),false,Car);
    if (GetWorld()->SweepSingleByObjectType(Hit,Aim,Eye,FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(8.f),Query))
    {
        // У стены сохраняем внешний ракурс только если объектив ещё
        // снаружи автомобиля. Иначе оставляем обычную игровую камеру.
        Eye=Hit.Location;
        const FVector Local=T.InverseTransformPositionNoScale(Eye);
        if (Hit.bStartPenetrating || (FMath::Abs(Local.X)<222. && FMath::Abs(Local.Y)<101.))
        {
            StoryLight(false);
            Driver->SetViewTarget(Car);
            return true;
        }
    }
    StoryLight(Plan==Shot::Driver || Plan==Shot::Witness,Plan==Shot::Witness);
    StoryCamera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    StoryCamera->GetCameraComponent()->SetFieldOfView(float(Frame.Fov));
    if (Driver->GetViewTarget()!=StoryCamera) Driver->SetViewTarget(StoryCamera);
    return true;
}

// Дополнение к -PosadkaSmoke -PosadkaStory. В штатном дымовом тесте
// персонаж ещё не успел получить первый контакт с полом после спавна.
bool APosadkaMode::CheckStoryPair()
{
    ReadStoryPoints();
    for (const auto& P:Downtime.Town.Points)
        if (!P.Valid || Downtime.Town.At(P.X,P.Y)!=P.Label) return false;
    Walker=APosadkaWalker::Leave(Car,Driver,&Companion);
    if (!Walker || !Companion || Walker==Companion || !Companion->HasHero()) return false;
    TGuardValue<bool> EnableStory(bStory,true);
    const auto CastReady=[this](bool bUtug) {
        if ((Story.Lead==PosadkaStory::Hero::Utyug)!=bUtug) return false;
        auto* Active=Walker->FindComponentByClass<UPosadkaHero>();
        auto* Other=Companion->FindComponentByClass<UPosadkaHero>();
        return Active && Other && Active->HasRole(bUtug) && Other->HasRole(!bUtug) &&
            Car->Pilot->HasRole(bUtug);
    };
    if (!CastReady(false)) return false;
    auto* const First=Walker;
    auto* const Second=Companion;
    const auto A=First->GetActorLocation(),B=Second->GetActorLocation();
    if (FVector::Dist(A,B)<66. || !Walker->ToggleView()) return false;
    for (int I=0;I<2;++I)
    {
        // Отсутствие имитируем только на стенде. Передача, камера,
        // материалы, жесты и восстановление проверяются на акторах уровня.
        PosadkaReunion::Situation Away;
        Away.Present=true;
        Away.Gap=3100.;
        Away.Utug=Story.Partner()==PosadkaStory::Hero::Utyug;
        Away.Rain=I==1;
        Away.Near=PosadkaReunion::Place::Club;
        for (int Step=0;Step<1024;++Step)
        {
            Reunion.Tick(.125,Away,0);
            Downtime.Wait(.125,true,true,Away.Utug,Reunion.Last(),[&](){return Away;});
            const auto& Pending=Downtime.LastAction();
            if (Step>=719 && Pending.Playing() && Pending.Elapsed>=1.) break;
        }
        const auto Waited=Downtime.LastAction();
        if (!Waited.Playing() || !Companion->RestingOnGround()) return false;
        Companion->PlayMoment(Waited.Beat,true,float(Waited.Elapsed),nullptr);
        if (!PassKey()) return false;
        TickReunion(0.f,true);
        if (!Reunion.Now().Active() || Reunion.Now().Beat!=Waited.Beat ||
            Reunion.Now().Entry!=Waited.Elapsed || Downtime.LastAction().Playing()) return false;
        const auto Before=Story.Encode();
        auto* Actor=Walker->FindComponentByClass<UPosadkaHero>();
        auto* Listener=Companion->FindComponentByClass<UPosadkaHero>();
        if (!Actor || !Listener) return false;
        const int Frames=FMath::CeilToInt(Reunion.Now().Duration()*16.);
        for (int Step=0;Step<Frames;++Step)
        {
            FMinimalViewInfo View;
            Walker->CalcCamera(.0625f,View);
            if (View.Location.ContainsNaN() || View.Rotation.ContainsNaN() ||
                !FMath::IsFinite(View.FOV) || View.FOV<30.f || View.FOV>100.f) return false;
            Actor->Advance(.0625f,0,false);
            Listener->Advance(.0625f,0,false);
            TickReunion(.0625f,false);
        }
        if (Reunion.Now().Active() || Story.Encode()!=Before) return false;
        if (!CastReady(I==0) || Driver->GetPawn()!=Walker || Companion->GetController() || !Walker->ThirdPerson() ||
            !First->GetActorLocation().Equals(A,.1) || !Second->GetActorLocation().Equals(B,.1)) return false;
    }
    if (Walker!=First || Story.Lead!=PosadkaStory::Hero::Tsarev || !TryReturn(true) ||
        Walker || Companion || Driver->GetPawn()!=Car || !Car->DriverVisible() ||
        !Car->Pilot->HasRole(false)) return false;
    UE_LOG(LogTemp,Display,TEXT("POSADKA_REUNION_OK"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_STORY_PAIR_OK"));
    return true;
}
