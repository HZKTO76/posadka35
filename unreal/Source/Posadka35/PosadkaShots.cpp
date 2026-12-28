// Захват штатного игрового viewport. Работает только с ключом -PosadkaShots.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaShotPlan.h"
#include "PosadkaShower.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

struct FPosadkaShotRun
{
    PosadkaShots::Sequence Sequence;
    FString Folder, Image;
    FString Poses=TEXT("shot,eye_x,eye_y,eye_z,pitch,yaw,roll,hfov,hour,wet,rain,width,height\n");
    FString Samples=TEXT("shot,sample,wall_ms,game_ms,render_ms,rhi_ms,gpu_ms\n");
    double Previous=0.;
    double RequestTime=0.;
};

void APosadkaMode::BeginShots()
{
    FString Token;
    if (!FParse::Value(FCommandLine::Get(),TEXT("-P35Run="),Token) || Token.Len()!=32 ||
        !FPaths::DirectoryExists(FPaths::ProjectSavedDir()/TEXT("Shots")))
    {
        Error=TEXT("Запустите съёмку через Shots.ps1");
        return;
    }
    for (int32 I=0;I<Token.Len();++I)
        if (!((Token[I]>='a' && Token[I]<='f') || (Token[I]>='0' && Token[I]<='9')))
        {
            Error=TEXT("Неверный идентификатор съёмки");
            return;
        }
    ShotRun=MakeShared<FPosadkaShotRun>();
    ShotRun->Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Shots")/Token);
    ShotCamera=GetWorld()->SpawnActor<ACameraActor>();
    if (!ShotCamera || !FPaths::DirectoryExists(ShotRun->Folder))
    {
        Error=TEXT("Нет камеры или каталога для кадров");
        return;
    }
    ShotCamera->GetCameraComponent()->bConstrainAspectRatio=false;
    ShotCamera->GetCameraComponent()->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    // Поза водителя и дождь фиксируются по номеру кадра независимо от FPS.
    Car->SetActorTickEnabled(false);
    Shower->SetActorTickEnabled(false);
    SelectCar(0);
}

void APosadkaMode::PlaceShot()
{
    using PosadkaShots::Space;
    const auto& View=PosadkaShots::Views[ShotRun->Sequence.Index];
    Weather.Reset(View.Light,View.Rain,View.Rain);
    if (bGarage!=(View.Anchor==Space::Garage)) Workshop();
    if (!Error.IsEmpty()) return;
    if (!bGarage)
    {
        StartIndex=View.Anchor==Space::Crossing ? -1 : 0;
        GoToStart();
        if (!Error.IsEmpty()) return;
    }
    TimeOfDay();
    UpdateLenses();
    if (!Error.IsEmpty()) return;
    if (!View.Rain) Shower->HideWeather();
    if (bGarage)
    {
        Car->Pilot->SetVisibility(View.Portrait,true);
        if (View.Portrait)
        {
            Car->Pilot->Drive(0.f,0.f);
            if (!Car->DriverVisible()) { Error=TEXT("Нет модели Царёва"); return; }
        }
    }
    const auto WorldPoint=[&](PosadkaShots::Point P)
    {
        const FVector V(P.X,P.Y,P.Z);
        return View.Anchor==Space::City ? V : Car->GetActorTransform().TransformPosition(V);
    };
    const FVector Eye=WorldPoint(View.Eye);
    const FVector Aim=WorldPoint(View.Aim);
    // Стартовый зазор обычно выбирает подвеска на первых тиках поездки.
    // Для неподвижного кадра ставим машину на дорогу, не смещая камеру.
    if (View.Anchor==Space::Start || View.Anchor==Space::Crossing)
    {
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaShotsGround),true,Car);
        double Dz=0.;
        for (const auto* Wheel:Car->Wheels)
        {
            const FVector Hub=Wheel->GetComponentLocation();
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByObjectType(Hit,Hub+FVector(0,0,15),Hub-FVector(0,0,65),
                    FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Hit.ImpactNormal.Z<.6)
            {
                Error=TEXT("Не найдена дорога под колесом для съёмки");
                return;
            }
            Dz+=Hit.ImpactPoint.Z+100.*PosadkaDrive::Fleet[0].WheelRadius-Hub.Z;
        }
        Car->SetActorLocation(Car->GetActorLocation()+FVector(0,0,Dz*.25));
    }
    if (!bGarage) Stream(Eye,true);
    ShotCamera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    ShotCamera->GetCameraComponent()->SetFieldOfView(View.Fov);
    Driver->SetViewTarget(ShotCamera);
    Driver->bShowMouseCursor=false;
    ShotRun->Image=ShotRun->Folder/(FString(UTF8_TO_TCHAR(View.Key))+TEXT(".png"));
    if (FPaths::FileExists(ShotRun->Image)) Error=TEXT("Файл кадра уже существует");
}

void APosadkaMode::EndShots()
{
    if (Error.IsEmpty() && ShotRun &&
        (!FFileHelper::SaveStringToFile(ShotRun->Samples,*(ShotRun->Folder/TEXT("samples.csv"))) ||
         !FFileHelper::SaveStringToFile(ShotRun->Poses,*(ShotRun->Folder/TEXT("cameras.csv")))))
        Error=TEXT("Не удалось записать замеры или координаты");
    if (!Error.IsEmpty())
        UE_LOG(LogTemp,Error,TEXT("POSADKA_SHOTS_FAILED %s"),*Error);
    else
        UE_LOG(LogTemp,Display,TEXT("POSADKA_SHOTS_OK count=12"));
    SetActorTickEnabled(false);
    FPlatformMisc::RequestExit(false);
}

void APosadkaMode::TickShots()
{
    if (!ShotRun || !Driver || !Car || !ShotCamera || !Shower || !Error.IsEmpty())
    {
        if (Error.IsEmpty()) Error=TEXT("Игра не готова к съёмке");
        EndShots();
        return;
    }
    using Step=PosadkaShots::Sequence::Step;
    auto& Run=*ShotRun;
    const Step Next=Run.Sequence.Next();
    if (Next==Step::Finish) { EndShots(); return; }
    const auto& View=PosadkaShots::Views[Run.Sequence.Index];
    const FString NameOfShot(UTF8_TO_TCHAR(View.Key));
    const TCHAR* const Key=*NameOfShot;
    const double Now=FPlatformTime::Seconds();
    if (Next==Step::Wait)
    {
        if (!FScreenshotRequest::IsScreenshotRequested() && FPaths::FileExists(Run.Image))
        {
            UE_LOG(LogTemp,Display,TEXT("POSADKA_SHOT_OK %s"),Key);
            Run.Sequence.Advance(true);
        }
        else if (Now-Run.RequestTime>60.) Error=TEXT("Истекло ожидание ")+Run.Image;
        return;
    }
    if (Next==Step::Place) PlaceShot();
    else if (Next==Step::Settle || Next==Step::Measure)
    {
        if (View.Rain) Shower->UpdateRain(1.f/60.f);
        if (Next==Step::Measure)
        {
            // Последний доступный GPU-кадр асинхронен. Нули остаются
            // пропусками в отчёте. Чтение экрана начнётся после всей серии.
            const auto Ms=[](uint32 Cycles){return FPlatformTime::ToMilliseconds(Cycles);};
            Run.Samples+=FString::Printf(TEXT("%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f\n"),
                Key,Run.Sequence.Frame-PosadkaShots::Warmup,(Now-Run.Previous)*1000.,
                Ms(GGameThreadTime),Ms(GRenderThreadTime),Ms(GRHIThreadTime),Ms(RHIGetGPUFrameCycles(0)));
        }
    }
    else
    {
        int32 W=0,H=0;
        Driver->GetViewportSize(W,H);
        if (W!=PosadkaShots::Width || H!=PosadkaShots::Height)
            Error=FString::Printf(TEXT("Viewport %dx%d, expected 2560x1440"),W,H);
        else if (!Driver->PlayerCameraManager || Driver->GetViewTarget()!=ShotCamera ||
                 (View.Rain && !Shower->HasRain()) || FScreenshotRequest::IsScreenshotRequested())
            Error=FString::Printf(TEXT("Invalid capture state for %s"),Key);
        else
        {
            FVector Eye;
            FRotator Angles;
            Driver->GetPlayerViewPoint(Eye,Angles);
            const double Fov=Driver->PlayerCameraManager->GetFOVAngle();
            if (!Eye.Equals(ShotCamera->GetActorLocation(),.1) ||
                !Angles.Vector().Equals(ShotCamera->GetActorForwardVector(),.0001) ||
                FMath::Abs(Fov-View.Fov)>.05)
            {
                Error=FString::Printf(TEXT("Unexpected camera transform or FOV for %s"),Key);
                return;
            }
            const auto SkyState=Weather.Read();
            Run.Poses+=FString::Printf(TEXT("%s,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.3f,%.5f,%.3f,%.3f,%d,%d\n"),
                Key,Eye.X,Eye.Y,Eye.Z,Angles.Pitch,Angles.Yaw,Angles.Roll,Fov,SkyState.Hour,
                SkyState.Wet,Weather.Rain.Value(),W,H);
            Run.RequestTime=Now;
            FScreenshotRequest::RequestScreenshot(Run.Image,false,false,false);
        }
    }
    Run.Previous=Now;
    Run.Sequence.Advance();
}
