// Харовск. Вдали выводятся кварталы, вблизи добавляются дворы, зелень и местный свет.
#include "PosadkaMode.h"
#include "PosadkaMountedStory.h"
#include "Components/AudioComponent.h"
#include "PosadkaRescueSet.h"
#include "PosadkaNorthMap.h"
#include "PosadkaForest.h"
#include "PosadkaForestRange.h"
#include "PosadkaKubena.h"
#include "PosadkaPorchChecks.h"
#include "PosadkaStationLights.h"
#include "PosadkaWheelMount.h"
#include "PosadkaEstateParts.h"
#include "Engine/StaticMeshSocket.h"
#include "PosadkaBrakePose.h"
#include "PosadkaFleetOrbit.h"
#include "PosadkaCar.h"
#include "PosadkaPanelData.h"
#include "PosadkaCivilCar.h"
#include "PosadkaFleet.h"
#include "PosadkaCabin.h"
#include "PosadkaSamaraDials.h"
#include "PosadkaBayLight.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaShower.h"
#include "PosadkaBench.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PosadkaHud.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaPassAudio.h"
#include "PosadkaMeadow.h"
#include "Camera/CameraTypes.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Scene.h"
#include "CollisionQueryParams.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
const FVector Bay(0, 0, -40000);
const TCHAR* const PrintNames[] = {TEXT("WrapRight"),TEXT("WrapBack"),TEXT("WrapLeft"),TEXT("WrapFront"),TEXT("WrapAtlas")};

FVector ReadVector(const TArray<TSharedPtr<FJsonValue>>& A)
{
    return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber());
}

bool ValidLocalWheel(const TSharedPtr<FJsonValue>& Entry,int32 Corner,double Radius)
{
    const TSharedPtr<FJsonObject>* Wheel=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Position=nullptr;
    FString Mesh;
    if (!Entry || !Entry->TryGetObject(Wheel) || !*Wheel ||
        !(*Wheel)->TryGetStringField(TEXT("model"),Mesh) || Mesh.IsEmpty() ||
        !(*Wheel)->TryGetArrayField(TEXT("position"),Position) || Position->Num()!=3) return false;
    FVector P;
    for (int32 I=0;I<3;++I)
        if (!(*Position)[I] || !(*Position)[I]->TryGetNumber(P[I])) return false;
    return !P.ContainsNaN() && P.X*(Corner<2 ? 1. : -1.)>=50. &&
        P.Y*(Corner%2 ? 1. : -1.)>=30. && FMath::Abs(P.Z-Radius)<2.;
}

AActor* MakeGroup(UWorld* World, const FVector& Origin)
{
    AActor* Group = World->SpawnActor<AActor>();
    if (!Group) return nullptr;
    USceneComponent* Root = NewObject<USceneComponent>(Group);
    Root->SetMobility(EComponentMobility::Static);
    Root->SetWorldLocation(Origin);
    Group->SetRootComponent(Root);
    Root->RegisterComponent();
    return Group;
}

UStaticMesh* FindModel(const FString& Key)
{
    const FString Path = FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"), *Key, *Key);
    return LoadObject<UStaticMesh>(nullptr, *Path);
}

UStaticMeshComponent* Place(USceneComponent* Parent, const FString& Key, bool bSolid, FString& Error)
{
    UStaticMesh* Model = FindModel(Key);
    if (!Model)
    {
        Error = FString::Printf(TEXT("Нет меша SM_%s. Запустите Prepare.ps1."), *Key);
        return nullptr;
    }
    auto* Mesh = NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetMobility(Parent->Mobility);
    Mesh->SetupAttachment(Parent);
    Mesh->SetStaticMesh(Model);
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    Mesh->SetCollisionObjectType(bSolid ? ECC_WorldStatic : ECC_WorldDynamic);
    if (bSolid) Mesh->SetCollisionResponseToAllChannels(ECR_Block);
    Mesh->RegisterComponent();
    return Mesh;
}

void BayLight(AActor* Owner,const PosadkaBay::Lamp& Spec)
{
    const FVector Position(Spec.X,Spec.Y,Spec.Z),Focus(Spec.AimX,Spec.AimY,Spec.AimZ);
    auto* Light = NewObject<URectLightComponent>(Owner);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetupAttachment(Owner->GetRootComponent());
    Light->SetRelativeLocationAndRotation(Position, (Focus - Position).Rotation());
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(Spec.Lumens);
    Light->SetLightColor(FLinearColor(Spec.R,Spec.G,Spec.B));
    Light->SetSourceWidth(Spec.Width);
    Light->SetSourceHeight(Spec.Height);
    Light->SetAttenuationRadius(Spec.Range);
    Light->SetCastShadows(Spec.Shadow);
    Light->RegisterComponent();
}
}

APosadkaMode::APosadkaMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = APosadkaCar::StaticClass();
    HUDClass = APosadkaHud::StaticClass();
}

void APosadkaMode::BeginPlay()
{
    Super::BeginPlay();
    bTakingShots=FParse::Param(FCommandLine::Get(),TEXT("PosadkaShots"));
    const FString Source = FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/world.json");
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *Source) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Data) || !Data.IsValid() ||
        Data->GetIntegerField(TEXT("version")) != 1 ||
        Data->GetArrayField(TEXT("vehicles")).Num()!=int32(PosadkaDrive::Fleet.size()) || Data->GetArrayField(TEXT("starts")).IsEmpty())
    {
        Error = TEXT("Не удалось загрузить данные Харовска. Проверьте Content/PosadkaData/runtime.");
        return;
    }
    const auto& CityTiles=Data->GetArrayField(TEXT("tiles"));
    const TSharedPtr<FJsonObject>* WaterTile=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* WaterOrigin=nullptr;
    FString WaterOwner;
    if (!CityTiles.IsValidIndex(PosadkaKubena::Tile) || !CityTiles[PosadkaKubena::Tile] ||
        !CityTiles[PosadkaKubena::Tile]->TryGetObject(WaterTile) || !*WaterTile ||
        !(*WaterTile)->TryGetStringField(TEXT("deco"),WaterOwner) || WaterOwner!=TEXT("detail_73") ||
        !(*WaterTile)->TryGetArrayField(TEXT("center"),WaterOrigin) || WaterOrigin->Num()!=3 ||
        !(*WaterOrigin)[0] || !(*WaterOrigin)[1] || !(*WaterOrigin)[2] ||
        !ReadVector(*WaterOrigin).Equals(FVector(-143000.,-39000.,0.),.1))
    {
        Error=TEXT("Изменился владелец поверхности Кубены. Проверьте world.json.");
        return;
    }
    if (!PosadkaNorthMap::Append(*Data))
    {
        Error=TEXT("Изменились оси Молодёжной улицы. Проверьте world.json и запекание проезда.");
        return;
    }
    const auto& Vehicles=Data->GetArrayField(TEXT("vehicles"));
    for (int32 I=0; I<Vehicles.Num(); ++I)
    {
        const auto& Spec=PosadkaDrive::Fleet[I];
        const auto& Config=Vehicles[I]->AsObject();
        if (!Config.IsValid() || Config->GetStringField(TEXT("type"))!=UTF8_TO_TCHAR(Spec.Type) ||
            Config->GetStringField(TEXT("type"))!=UTF8_TO_TCHAR(PosadkaFleet::Cabin(I).Id) ||
            Config->GetArrayField(TEXT("wheels")).Num()!=4 ||
            FMath::Abs(Config->GetNumberField(TEXT("radius"))-Spec.WheelRadius*100.)>.01)
        {
            Error=FString::Printf(TEXT("Не совпадают кузов и ходовая машины %d. Проверьте world.json"),I+1);
            return;
        }
        if (I && Config->HasField(TEXT("localOverride")))
        {
            const auto& Wheels=Config->GetArrayField(TEXT("wheels"));
            for (int32 K=0;K<4;++K)
                if (!ValidLocalWheel(Wheels[K],K,Spec.WheelRadius*100.))
                {
                    Error=FString::Printf(TEXT("Проверьте модель и координаты колеса %d у импортированной машины %d в world.json"),K+1,I+1);
                    return;
                }
        }
    }
    if (!LoadCatalog())
    {
        Error = TEXT("Нет каталога мастерской. Обновите экспорт PosadkaData.");
        return;
    }
    Driver = GetWorld()->GetFirstPlayerController();
    if (!Driver) return;
    Car = Cast<APosadkaCar>(Driver->GetPawn());
    if (!Car)
    {
        Car = GetWorld()->SpawnActor<APosadkaCar>();
        if (!Car) { Error = TEXT("Ошибка создания машины"); return; }
        Driver->Possess(Car);
    }
    if (!Car->LoadBody())
    {
        Error=TEXT("Не удалось загрузить семь решёток кузовов. Проверьте файлы .soft");
        Car->SetParked(true);
        return;
    }
    if (!Car->LoadSuspension())
    {
        Error=TEXT("Не удалось загрузить профили арок и шин stance.bin");
        Car->SetParked(true);
        return;
    }
    Meadow=GetWorld()->SpawnActor<APosadkaMeadow>();
    if (!Meadow || !Meadow->Load(Data))
    {
        Car->SetParked(true);
        Error=TEXT("Не удалось загрузить покров Харовска. Проверьте модели и flora.bin");
        return;
    }
    if (!LoadTraffic())
    {
        Car->SetParked(true);
        Error=TEXT("Не удалось загрузить маршруты Харовска, машины потока или светофоры");
        return;
    }
    Upscale.Init();
    Quality = Upscale.Status();
    Environment();
    if (!Error.IsEmpty()) { Car->SetParked(true); return; }
    Shower=GetWorld()->SpawnActor<APosadkaShower>();
    if (!Shower || !Shower->Start(this))
    {
        Car->SetParked(true);
        Error=TEXT("Нет материала дождя или параметров MPC_Weather. Повторите Prepare.ps1.");
        return;
    }
    // Изолированный запуск, до чтения профиля, демонстраций и магазина.
    if (bTakingShots)
    {
        BeginShots();
        return;
    }
    const bool Smoke=FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"));
    const bool Tour=!Smoke && FParse::Param(FCommandLine::Get(),TEXT("StanceTour"));
    const bool ShowMotor=!Smoke && FParse::Param(FCommandLine::Get(),TEXT("MotorTour"));
    const bool ShowParts=!Smoke && FParse::Param(FCommandLine::Get(),TEXT("PartsTour"));
    bBenchEnabled=Tour || ShowParts || ShowMotor || (!Smoke && FParse::Param(FCommandLine::Get(),TEXT("Sever35")));
    bKharovsk=!Smoke && FParse::Param(FCommandLine::Get(),TEXT("Kharovsk"));
    if (bKharovsk && bBenchEnabled)
    {
        Car->SetParked(true);
        Error=TEXT("Для запуска «Харовска» уберите -Sever35 и ключи демонстрационных туров");
        return;
    }
    if (!Smoke && !BudgetMode()) { Car->SetParked(true); return; }
    if (!Smoke)
    {
        LoadBuild();
        LoadFleetRide();
    }
    if (!Error.IsEmpty()) { Car->SetParked(true); return; }
    if (!Smoke && FParse::Param(FCommandLine::Get(),TEXT("Crossing"))) StartIndex=-1;
    bStory=!Smoke && !Shop.Budget && !bBenchEnabled && !bKharovsk &&
        FParse::Param(FCommandLine::Get(),TEXT("PosadkaStory"));
    bChapterProbe=Smoke && FParse::Param(FCommandLine::Get(),TEXT("PosadkaPackage")) &&
        FParse::Param(FCommandLine::Get(),TEXT("PosadkaChapters")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("PosadkaStory"));
    bFreeDuo=(!Smoke || bChapterProbe) && !Shop.Budget && !bBenchEnabled && !bKharovsk && !bStory;
    bChapters=bFreeDuo && FParse::Param(FCommandLine::Get(),TEXT("PosadkaChapters"));
    bStudioTrial=bChapters && !Smoke && FParse::Param(FCommandLine::Get(),TEXT("PosadkaStudioTrial"));
    bBankTrial=bChapters && !Smoke && !bStudioTrial && FParse::Param(FCommandLine::Get(),TEXT("PosadkaBankTrial"));
    if (bChapters && !Smoke && !bStudioTrial && !bBankTrial)
    {
        const int32 Concert=FParse::Param(FCommandLine::Get(),TEXT("PosadkaReturnedTickets")) ? 3:
                            FParse::Param(FCommandLine::Get(),TEXT("PosadkaFreeSet")) ? 2:1;
        if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaSignalTrial")))
            SignalTrial=Concert+(FParse::Param(FCommandLine::Get(),TEXT("PosadkaPost")) ? 3:0);
        else if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaApronTrial"))) ApronTrial=Concert;
        else if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaCinemaTrial"))) CinemaTrial=Concert;
    }
    int32 First=(bStory || bChapters) ? PosadkaLineup::Torp : 0;
    FString WantedCar;
    if (!Smoke && FParse::Value(FCommandLine::Get(),TEXT("-Car="),WantedCar))
    {
        First=INDEX_NONE;
        for (int32 I=0; I<PosadkaLineup::Count; ++I)
            if (WantedCar.Equals(UTF8_TO_TCHAR(PosadkaLineup::Cars[I].Spec.Type),ESearchCase::IgnoreCase)) First=I;
        if (WantedCar.Equals(TEXT("vaz2114"),ESearchCase::IgnoreCase)) First=3;
        if (WantedCar.Equals(TEXT("vaz2170"),ESearchCase::IgnoreCase)) First=4;
        if (WantedCar.Equals(TEXT("vaz1118"),ESearchCase::IgnoreCase)) First=5;
        if (First==INDEX_NONE || (First && (bBenchEnabled || bKharovsk)))
        {
            Error=First==INDEX_NONE ? TEXT("Неизвестная модель в -Car") : TEXT("Демонстрация тюнинга доступна на «Сарае»");
            Car->SetParked(true);
            return;
        }
    }
    if (!Shop.Budget) LoadFilms();
    SelectCar(First);
    if (!Error.IsEmpty()) return;
    GoToStart();
    if ((bStory || bFreeDuo) && Error.IsEmpty()) ReadStoryPoints();
    if (bStory && Error.IsEmpty())
    {
        LoadStoryMaster();
        BeginStory();
    }
    else if (bFreeDuo && Error.IsEmpty())
    {
        bStoryRehearsal=bChapters || FParse::Param(FCommandLine::Get(),TEXT("StoryRehearsal"));
        if (bChapters) BeginChapters();
        RestoreLead();
    }
    if (Shop.Budget && Error.IsEmpty()) Workshop();
    if ((bBenchEnabled || bKharovsk) && Error.IsEmpty())
    {
        Workshop();
        if (!Error.IsEmpty()) return;
        Rig.Look(PosadkaOrbit::WrapView(0,PosadkaOrbit::Overview));
        DemoNotice(5.f);
        if (bKharovsk)
        {
            Rig.Tick(2.,16./9.,true);
            ReturnView=Rig.Pose();
            Stickers.Open(true);
            Stickers.Do(PosadkaStickers::Action::Tab,1);
            // Номер и страница зависят от порядка слоёв в образце.
            for (int I=0;I<int(Stickers.Draft.Layers.size());++I)
                if (Stickers.Draft.Layers[I].Text=="ХАРОВСК")
                {
                    Stickers.Do(PosadkaStickers::Action::Select,I);
                    break;
                }
            if (!Stickers.Current() || Stickers.Current()->Text!="ХАРОВСК")
            {
                Error=TEXT("В образце «Харовск» нет слоя с надписью ХАРОВСК");
                return;
            }
            Rig.ShowCard(false);
            Rig.Look(PosadkaOrbit::StickerView(Stickers.Face));
            LookAround(2.f);
        }
        else if (ShowMotor)
        {
            Rig.Tick(2.,16./9.,true);
            OpenPerformance();
            MotorTour.Running=true;
        }
        else if (ShowParts)
        {
            Rig.Tick(2.,16./9.,true);
            BodyTour.Running=true;
        }
        else if (Tour)
        {
            Rig.Tick(2.,16./9.,true);
            ReturnView=Rig.Pose();
            Suspension.Open(Style);
            Rig.ShowCard(true,Suspension.PanelShift);
            Rig.Look(Suspension.View(Style));
            LookAround(1.f);
            RideTour.Running=true;
        }
    }
    if (!Error.IsEmpty()) Car->SetParked(true);
}

void APosadkaMode::Environment()
{
    UWorld* World = GetWorld();
    auto* Key = World->SpawnActor<ADirectionalLight>();
    auto* Fill = World->SpawnActor<ASkyLight>();
    auto* Second = World->SpawnActor<ADirectionalLight>();
    auto* Air = World->SpawnActor<ASkyAtmosphere>();
    auto* Mist = World->SpawnActor<AExponentialHeightFog>();
    Street = MakeGroup(World,FVector::ZeroVector);
    int32 LensId=0;
    if (!Data->TryGetNumberField(TEXT("streetLens"),LensId))
    {
        Error=TEXT("Экспорт Харовска устарел. Нет отдельной оптики фонарей.");
        return;
    }
    StreetGlassSlot=FString::Printf(TEXT("MI_%d_"),LensId);
    Atmosphere = Air ? Air->FindComponentByClass<USkyAtmosphereComponent>() : nullptr;
    Haze = Mist ? Mist->FindComponentByClass<UExponentialHeightFogComponent>() : nullptr;
    Moon = Second ? Second->FindComponentByClass<UDirectionalLightComponent>() : nullptr;
    WeatherParams=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Posadka/MPC_Weather.MPC_Weather"));
    Sun = Key ? Key->FindComponentByClass<UDirectionalLightComponent>() : nullptr;
    Sky = Fill ? Fill->GetLightComponent() : nullptr;
    if (!Sun || !Sky || !Moon || !Haze || !Atmosphere || !Street || !WeatherParams)
    {
        Error = TEXT("Не удалось загрузить освещение улицы");
        return;
    }
    // Общий профиль камеры для улицы и мастерской. Не меняет алгоритмы GI,
    // отражений и масштабирования, выбранные движком и пользователем.
    Grade=NewObject<UPostProcessComponent>(Street);
    Grade->SetupAttachment(Street->GetRootComponent());
    Grade->bUnbound=true;
    auto& Profile=Grade->Settings;
    Profile.bOverride_AutoExposureMethod=true;
    Profile.AutoExposureMethod=EAutoExposureMethod::AEM_Histogram;
    Profile.bOverride_AutoExposureLowPercent=true;
    Profile.AutoExposureLowPercent=64.f;
    Profile.bOverride_AutoExposureHighPercent=true;
    Profile.AutoExposureHighPercent=89.f;
    Profile.bOverride_AutoExposureSpeedUp=true;
    Profile.AutoExposureSpeedUp=5.5f;
    Profile.bOverride_AutoExposureSpeedDown=true;
    Profile.AutoExposureSpeedDown=3.5f;
    Profile.bOverride_AutoExposureMinBrightness=true;
    Profile.bOverride_AutoExposureMaxBrightness=true;
    Profile.bOverride_AutoExposureBias=true;
    Profile.bOverride_ColorSaturation=true;
    Profile.bOverride_ColorContrast=true;
    Profile.bOverride_BloomIntensity=true;
    Profile.bOverride_VignetteIntensity=true;
    Profile.VignetteIntensity=.19f;
    Profile.bOverride_LensFlareIntensity=true;
    Profile.bOverride_LumenFrontLayerTranslucencyReflections=true;
    Profile.LumenFrontLayerTranslucencyReflections=true;
    Profile.LensFlareIntensity=.045f;
    Grade->RegisterComponent();
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(.54f);
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetAtmosphereSunLightIndex(1);
    Moon->SetAtmosphereSunLight(true);
    Moon->SetWorldRotation(FRotator(-22,116,0));
    Moon->SetLightColor(FLinearColor(.42f,.56f,1.f));
    Moon->SetLightSourceAngle(.52f);
    Atmosphere->SetMobility(EComponentMobility::Movable);
    // Берём стандартный объёмный слой UE. Значения высот в километрах.
    if (auto* Layer=World->SpawnActor<AVolumetricCloud>())
    {
        Clouds=Layer->FindComponentByClass<UVolumetricCloudComponent>();
        if (Clouds)
        {
            Clouds->SetMobility(EComponentMobility::Movable);
            Clouds->SetViewSampleCountScale(.85f);
            Clouds->SetTracingMaxDistance(48.f);
            Clouds->SetVisibleInRealTimeSkyCaptures(true);
        }
    }
    Haze->SetMobility(EComponentMobility::Movable);
    Haze->SetFogHeightFalloff(.21f);
    Haze->SetStartDistance(450.f);
    Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogDistance(10400.f);
    Haze->SetVolumetricFogScatteringDistribution(.32f);
    for (const auto& Entry : Data->GetArrayField(TEXT("tiles")))
        for (const auto& Light : Entry->AsObject()->GetArrayField(TEXT("lights")))
        {
            const FVector P=ReadVector(Light->AsArray());
            StreetPool.Sites.push_back({P.X,P.Y,PosadkaStationLights::Height(P.X,P.Y,P.Z)-16.});
        }
    if (FParse::Param(FCommandLine::Get(),TEXT("Dusk")))
        Weather.Reset(PosadkaWeather::Phase::Blue,true);
    if (FParse::Param(FCommandLine::Get(),TEXT("Rain")))
        Weather.Reset(Weather.Target,true,true);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    InstallHeadlights();
    TimeOfDay();
}

void APosadkaMode::InstallHeadlights()
{
    for (int32 Side : {-1, 1})
    {
        auto* Beam = NewObject<USpotLightComponent>(Car);
        Beam->SetupAttachment(Car->Body);
        Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetRelativeLocationAndRotation(FVector(216, Side*61, 59), FRotator(-3.1, Side*4.0, 0));
        Beam->SetIntensityUnits(ELightUnits::Lumens);
        Beam->SetIntensity(1150);
        Beam->SetLightColor(FLinearColor(1.f,.84f,.61f));
        Beam->SetOuterConeAngle(25.f);
        Beam->SetInnerConeAngle(11.f);
        Beam->SetSourceRadius(7);
        Beam->SetAttenuationRadius(6500);
        Beam->SetCastShadows(true);
        Beam->RegisterComponent();
        Headlights.Add(Beam);
    }
}

void APosadkaMode::Lamps(bool bOn)
{
    for (auto* Beam : Headlights) Beam->SetVisibility(bOn && !bGarage);
}

void APosadkaMode::TimeOfDay()
{
    const auto S=Weather.Read();
    const bool bInterior=bGarage || IsValid(FirstRoom);
    const auto Camera=PosadkaWeather::Meter(S,bInterior);
    auto& Profile=Grade->Settings;
    Profile.AutoExposureMinBrightness=Camera.MinEV;
    Profile.AutoExposureMaxBrightness=Camera.MaxEV;
    Profile.AutoExposureBias=Camera.Bias;
    Profile.ColorSaturation=FVector4(1.,1.,1.,Camera.Saturation);
    Profile.ColorContrast=FVector4(1.,1.,1.,Camera.Contrast);
    Profile.BloomIntensity=Camera.Bloom;
    // Меняем яркость по кузову, не по лампам или тёмному углу мастерской.
    Profile.AutoExposureLowPercent=bInterior ? 53.f : 64.f;
    Profile.AutoExposureHighPercent=bInterior ? 82.f : 89.f;
    Profile.AutoExposureSpeedUp=bInterior ? 2.f : 5.5f;
    Profile.AutoExposureSpeedDown=bInterior ? 1.6f : 3.5f;
    Profile.VignetteIntensity=bInterior ? .31f : .19f;
    // Закрытый бокс освещают только его прямоугольные светильники. Внешние
    // источники в десятки тысяч люкс просвечивали через односторонние стены.
    Sun->SetVisibility(!bInterior);
    Moon->SetVisibility(!bInterior);
    Sky->SetVisibility(!bInterior);
    Lamps(ManualBeams.Get(S.Headlights));
    if (StreetGlass) StreetGlass->SetScalarParameterValue(TEXT("Emission"),float(850.*S.Lamps));
    Sun->SetWorldRotation(FRotator(-S.Elevation,S.Azimuth,0));
    Sun->SetLightColor(FLinearColor(float(S.SunColor[0]),float(S.SunColor[1]),float(S.SunColor[2])));
    Sun->SetIntensity(float(S.SunLux));
    Moon->SetIntensity(float(S.MoonLux));
    Sky->SetIntensity(float(S.Sky));
    Haze->SetFogDensity(float(S.Fog));
    // Туман в бокс на глубине 400 м проникать не должен.
    Haze->SetVisibility(!bInterior);
    const float Ambient=float(PosadkaWeather::Smooth(-10.,10.,S.Elevation));
    Haze->SetFogInscatteringColor(FLinearColor(.34f,.47f,.66f)*Ambient+FLinearColor(.002f,.004f,.009f));
    if (AppliedWetness!=float(S.Wet))
    {
        auto* Instance=GetWorld()->GetParameterCollectionInstance(WeatherParams);
        if (!Instance || !Instance->SetScalarParameterValue(TEXT("RoadWetness"),float(S.Wet)))
        {
            Error=TEXT("Нет параметра RoadWetness. Обновите материалы через Prepare.ps1.");
            return;
        }
        AppliedWetness=float(S.Wet);
        Car->SetRoadWetness(AppliedWetness);
        Atmosphere->SetMieScatteringScale(.003996f+.0024f*AppliedWetness);
        if (Clouds)
        {
            Clouds->SetLayerBottomAltitude(2.45f-1.14f*AppliedWetness);
            Clouds->SetLayerHeight(1.95f+.68f*AppliedWetness);
        }
    }
}

void APosadkaMode::UpdateStreet(const FVector& Location)
{
    const double Power=bGarage ? 0. : Weather.Read().Lamps;
    if (Power==LampPower && (Power==0. || FVector::DistSquared2D(Location,LightOrigin)<40000.)) return;
    LampPower=Power;
    LightOrigin=Location;
    const auto Previous=StreetPool.Slots;
    StreetPool.Update(Location.X,Location.Y,Power);
    for (int32 I=0;I<PosadkaWeather::StreetPool::Capacity;++I)
    {
        const auto& Slot=StreetPool.Slots[I];
        const auto& Old=Previous[I];
        if (Slot.Id==Old.Id && Slot.Lumens==Old.Lumens && Slot.Shadow==Old.Shadow) continue;
        if (Slot.Id<0)
        {
            if (StreetLights.IsValidIndex(I)) StreetLights[I]->SetVisibility(false);
            continue;
        }
        // Создаём по потребности, не больше 72 компонентов на город. При смене
        // времени суток не нужно разбирать кварталы и снова создавать деревья.
        while (StreetLights.Num()<=I)
        {
            auto* Cone=NewObject<USpotLightComponent>(Street);
            Cone->SetupAttachment(Street->GetRootComponent());
            Cone->SetMobility(EComponentMobility::Movable);
            Cone->SetVisibility(false);
            Cone->SetRelativeRotation(FRotator(-90,0,0));
            Cone->SetIntensityUnits(ELightUnits::Lumens);
            Cone->SetLightColor(FLinearColor(1.f,.56f,.26f));
            Cone->SetOuterConeAngle(73.f);
            Cone->SetInnerConeAngle(49.f);
            Cone->SetAttenuationRadius(2100.f);
            Cone->SetSourceRadius(12.f);
            Cone->SetVolumetricScatteringIntensity(.48f);
            Cone->RegisterComponent();
            StreetLights.Add(Cone);
        }
        auto* Lamp=StreetLights[I];
        if (Old.Id!=Slot.Id)
        {
            const auto P=StreetPool.Sites[Slot.Id];
            Lamp->SetWorldLocation(FVector(P.X,P.Y,P.Z));
        }
        Lamp->SetCastShadows(Slot.Shadow);
        Lamp->SetIntensity(Slot.Lumens);
        Lamp->SetVisibility(Slot.Lumens>0.f);
    }
}

void APosadkaMode::BuildTile(int32 Index, bool bDetail)
{
    const auto& Tile = Data->GetArrayField(TEXT("tiles"))[Index]->AsObject();
    const FVector Center = ReadVector(Tile->GetArrayField(TEXT("center")));
    AActor* Group = MakeGroup(GetWorld(), Center);
    if (!Group) { Error=TEXT("Не удалось создать участок города"); return; }
    (bDetail ? DetailTiles : ActiveTiles).Add(Index, Group);
    const FString Mesh = Tile->GetStringField(bDetail ? TEXT("deco") : TEXT("mesh"));
    if (!Mesh.IsEmpty())
    {
        auto* Chunk=Place(Group->GetRootComponent(), Mesh, !bDetail, Error);
        if (!Chunk) return;
        // Линзы разбиты по участкам, зато интенсивность у всего города общая.
        const auto& Materials=Chunk->GetStaticMesh()->GetStaticMaterials();
        for (int32 I=0;I<Materials.Num();++I)
        {
            if (!Materials[I].MaterialSlotName.ToString().StartsWith(StreetGlassSlot)) continue;
            if (!StreetGlass)
            {
                StreetGlass=UMaterialInstanceDynamic::Create(Chunk->GetMaterial(I),this);
                if (!StreetGlass) { Error=TEXT("Не удалось создать материал фонарей"); return; }
                StreetGlass->SetScalarParameterValue(TEXT("Emission"),float(850.*Weather.Read().Lamps));
            }
            Chunk->SetMaterial(I,StreetGlass);
        }
    }
    if (!bDetail) return;
    // Профлист раньше был частью декора без коллизии. Владелец, начало
    // координат, время загрузки и выгрузки остаются общими с этой плиткой.
    if (Mesh==TEXT("detail_15") || Mesh==TEXT("detail_34"))
    {
        const FString Panels=Mesh==TEXT("detail_15") ? TEXT("fence_15") : TEXT("fence_34");
        if (!Place(Group->GetRootComponent(),Panels,false,Error)) return;
    }
    UpdatePlants(Index,Group,Center,Center,false);
}

void APosadkaMode::UpdatePlants(int32 Index,AActor* Group,const FVector& Center,const FVector& Location,bool bTrees)
{
    const auto& Tile=Data->GetArrayField(TEXT("tiles"))[Index]->AsObject();
    const bool bNorth=Tile->GetStringField(TEXT("deco"))==TEXT("detail_96");
    const FVector D=Location-Center;
    const double Gap=FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))-PosadkaForestRange::Half;
    for (const auto& Element : Tile->GetArrayField(TEXT("foliage")))
    {
        const auto& Plants = Element->AsObject();
        bool Trunk=false;
        Plants->TryGetBoolField(TEXT("trunk"),Trunk);
        if (Trunk!=bTrees) continue;
        const FString TreeName=Plants->GetStringField(TEXT("mesh"));
        const int32 Species=TreeName.StartsWith(TEXT("nature_")) ? FCString::Atoi(*TreeName+7) : 0;
        const auto& Items=Plants->GetArrayField(TEXT("instances"));
        if (Trunk)
        {
            if (Species<PosadkaForestRange::First || Species>=PosadkaForestRange::First+PosadkaForestRange::Count)
            {
                Error=FString::Printf(TEXT("Неизвестный вид дерева %s"),*TreeName);
                return;
            }
            const int32 Id=PosadkaForestRange::Key(Index,Species);
            auto* Existing=TreeGroups.FindRef(Id);
            const bool bLive=Existing!=nullptr;
            bool bNeeded=PosadkaForestRange::InDetail(Gap,bLive);
            if (!bNeeded && PosadkaForestRange::Wanted(D.X,D.Y,bLive))
            {
                // В дальнем кольце достаточно одного подходящего дерева.
                // Загружается вся группа с прежним порядком экземпляров.
                for (const auto& Item:Items)
                {
                    FVector P=ReadVector(Item->AsArray());
                    if (PosadkaForest::Place(bNorth,Species,P.X,P.Y,P.Z) &&
                        PosadkaForestRange::RootWanted(P.X-Location.X,P.Y-Location.Y,bLive))
                    {
                        bNeeded=true;
                        break;
                    }
                }
            }
            if (Existing && !bNeeded)
            {
                TreeGroups.Remove(Id);
                Existing->DestroyComponent();
            }
            if (bLive || !bNeeded) continue;
        }
        UStaticMesh* Tree = FindModel(TreeName);
        if (!Tree) { Error = TEXT("Не загружены модели деревьев"); return; }
        auto* Inst = NewObject<UInstancedStaticMeshComponent>(Group);
        Inst->SetMobility(EComponentMobility::Static);
        Inst->SetupAttachment(Group->GetRootComponent());
        Inst->SetStaticMesh(Tree);
        // У дерева только ствол участвует в столкновениях. Ветви и листья прозрачны для камеры.
        Inst->SetCanEverAffectNavigation(false);
        Inst->SetGenerateOverlapEvents(false);
        Inst->SetCollisionEnabled(Trunk ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        if (Trunk)
        {
            Inst->SetCollisionObjectType(ECC_WorldStatic);
            Inst->SetCollisionResponseToAllChannels(ECR_Block);
        }
        Inst->SetCullDistances(31000, 39000);
        TArray<FTransform> Batch;
        Batch.Reserve(Items.Num());
        for (const auto& Item : Items)
        {
            const auto& Values = Item->AsArray();
            FVector Point=ReadVector(Values);
            if (!PosadkaForest::Place(bNorth,Species,Point.X,Point.Y,Point.Z)) continue;
            Batch.Emplace(FRotator(0, Values[3]->AsNumber(), 0), Point-Center, FVector(Values[4]->AsNumber()));
        }
        Inst->AddInstances(Batch, false, false, false);
        Inst->RegisterComponent();
        if (Trunk) TreeGroups.Add(PosadkaForestRange::Key(Index,Species),Inst);
    }
}

void APosadkaMode::Stream(const FVector& Location, bool bForce)
{
    UpdateStreet(Location);
    Meadow->Follow(Location,bForce);
    if (!bForce && FVector::DistSquared2D(LastStream, Location)<FMath::Square(1200.0)) return;
    LastStream = Location;
    const auto& Tiles = Data->GetArrayField(TEXT("tiles"));
    // Кубена простирается за пределы плитки декора на сотни метров.
    // Сохраняем локальные координаты меша и независимую загрузку дворов.
    const FVector WaterCenter=ReadVector(Tiles[PosadkaKubena::Tile]->AsObject()->GetArrayField(TEXT("center")));
    const FVector WaterOffset=Location-WaterCenter;
    const bool bNeedWater=PosadkaKubena::Wanted(WaterOffset.X,WaterOffset.Y,Kubena!=nullptr);
    if (bNeedWater && !Kubena)
    {
        Kubena=MakeGroup(GetWorld(),WaterCenter);
        if (!Place(Kubena->GetRootComponent(),TEXT("kubena_73"),false,Error))
        {
            Kubena->Destroy();
            Kubena=nullptr;
            return;
        }
    }
    else if (!bNeedWater && Kubena)
    {
        Kubena->Destroy();
        Kubena=nullptr;
    }
    for (int32 I = 0; I < Tiles.Num(); ++I)
    {
        const FVector Center=ReadVector(Tiles[I]->AsObject()->GetArrayField(TEXT("center")));
        const FVector D=Location-Center;
        const bool bInRange=PosadkaForestRange::Wanted(D.X,D.Y,true);
        // Стволы принадлежат основной плитке. Очищаем ссылки до её удаления,
        // в том числе при смене стартовой позиции и ракурса Shots.
        if (!bInRange && ActiveTiles.Contains(I))
        {
            for (int32 K=0;K<PosadkaForestRange::Count;++K)
            {
                UInstancedStaticMeshComponent* Tree=nullptr;
                if (TreeGroups.RemoveAndCopyValue(PosadkaForestRange::Key(I,PosadkaForestRange::First+K),Tree))
                    Tree->DestroyComponent();
            }
        }
        const double Gap = FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y))-13000;
        for (int32 Layer = 0; Layer < 2; ++Layer)
        {
            auto& Loaded = Layer ? DetailTiles : ActiveTiles;
            const double Radius = Layer ? 33000 : 76000;
            if (Gap < Radius && !Loaded.Contains(I))
            {
                BuildTile(I, Layer != 0);
                if (!Error.IsEmpty())
                {
                    // BuildTile регистрирует группу до установки коллизии и декора.
                    // При возврате со скорой Stream должен собрать участок заново.
                    if (Loaded.Contains(I))
                    {
                        Loaded.FindChecked(I)->Destroy();
                        Loaded.Remove(I);
                    }
                    return;
                }
            }
            else if (Gap > Radius+6000 && Loaded.Contains(I))
            {
                // В №22 камера уезжает со скорой. Под капсулой Утюга и
                // припаркованной Читыркой оставляем только основу с коллизией.
                // При нападении на конвой №92 Читырка тоже остаётся на стоянке.
                if ((bWestStream || bClashStream) && !Layer &&
                    ((IsValid(Walker) && FVector::DistSquared2D(Center,Walker->GetActorLocation())<FMath::Square(25000.)) ||
                     (IsValid(Car) && FVector::DistSquared2D(Center,Car->GetActorLocation())<FMath::Square(25000.)))) continue;
                Loaded.FindChecked(I)->Destroy();
                Loaded.Remove(I);
            }
        }
        if (bInRange)
        {
            AActor* Group=ActiveTiles.FindRef(I);
            if (!Group) { Error=TEXT("Отсутствует основная плитка для деревьев"); return; }
            UpdatePlants(I,Group,Center,Location,true);
            if (!Error.IsEmpty()) return;
        }
    }
}

void APosadkaMode::GoToStart()
{
    ResetDoorPanels();
    const auto& Approach=PosadkaTraffic::CrossingStart;
    FVector Location(100.*Approach.X,100.*Approach.Y,-393.);
    double Yaw=FMath::RadiansToDegrees(Approach.Heading);
    Route=TEXT("ул. Энергетиков");
    if (StartIndex>=0)
    {
        const auto& Start=Data->GetArrayField(TEXT("starts"))[StartIndex]->AsObject();
        Location=ReadVector(Start->GetArrayField(TEXT("position")));
        Yaw=Start->GetNumberField(TEXT("yaw"));
        Route=Start->GetStringField(TEXT("name"));
    }
    Stream(Location, true);
    Car->SetActorLocationAndRotation(Location, FRotator(0,Yaw,0));
    Car->SetParked(false);
    // В том числе при автоматическом возврате после падения под карту.
    if (bChapters && LineOrder.Active())
    {
        StopLineSound();
        LineRun={};
    }
    if (bChapters && EscapeOrder.Active())
    {
        StopEscapeSound();
        EscapeRun={};
    }
    UpdateTraffic(0,true);
    Driver->SetViewTarget(Car);
}

void APosadkaMode::UpdateGauges()
{
    for (int32 I=0; I<GaugeNeedles.Num(); ++I)
    {
        const auto Gauge=PosadkaSamaraDials::Get(Variant,I);
        const double Reading=I ? Car->Tachometer() : Car->GetSpeedKmh();
        GaugeNeedles[I]->SetRelativeRotation(FQuat(FVector::ForwardVector,-Gauge.Angle(Reading)));
    }
}

void APosadkaMode::SelectCar(int32 Index)
{
    const auto& Cars = Data->GetArrayField(TEXT("vehicles"));
    const int32 Previous=Variant;
    Variant=(Index%PosadkaLineup::Count+PosadkaLineup::Count)%PosadkaLineup::Count;
    const auto& Entry=PosadkaLineup::Cars[Variant];
    PosadkaOrbit::SetVehicle(Rig,Variant);
    Selection=Entry.Base;
    if (Previous!=Variant && (Previous>=PosadkaLineup::Original || Variant>=PosadkaLineup::Original))
    {
        FleetPaint={};
        FleetWheels={};
        bFleetValid=bWheelsValid=false;
        if (!CylinderOwn && !Shop.Budget && !FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke")))
        {
            LoadFleetPaint();
            LoadFleetWheels();
        }
    }
    Hood={};
    Mounted={};
    Car->Panels({});
    const auto& Config = Cars[Selection]->AsObject();
    // Внешний кузов поставляется со своими цельными колёсами.
    // Производные версии с отдельной штамповкой используют свои ступицы.
    const bool FactoryShell=!Config->HasField(TEXT("localOverride"));
    const bool Imported=Selection && !FactoryShell && (Variant==Selection || !PosadkaLineup::SplitRims(Variant));
    if (!Car->SetModel(Selection,Variant,Imported))
    {
        Error=TEXT("Не удалось восстановить состояние кузова");
        return;
    }
    for (auto* Component : FleetPanels) Component->DestroyComponent();
    FleetPanels.Reset();
    for (auto* Needle:GaugeNeedles) Needle->DestroyComponent();
    GaugeNeedles.Reset();
    for (auto* Component : Parts) Component->DestroyComponent();
    Parts.Reset();
    for (auto& Pair : Fitted) Pair.Value->DestroyComponent();
    Fitted.Reset();
    const bool UseTitle=*Entry.Name && (Variant!=PosadkaLineup::Klassik || FactoryShell);
    Model = UseTitle ? FString(UTF8_TO_TCHAR(Entry.Name)) : Config->GetStringField(TEXT("name"));
    Films.Switch(Variant,Stickers);
    bAppliedStickers=false;
    // Старый кузов уже снят. Подготовим атлас до первой установки его
    // на новый набор компонентов, даже при запуске с -Car=matiz.
    if (!Stickers.Installed.empty()) UpdateStickers(false);
    if (!Error.IsEmpty()) return;
    if (Selection == 0)
    {
        SyncStyle();
        return;
    }
    // В Parts остаются кузов, руль и четыре штатных колеса. Панели имеют
    // ту же локальную систему координат, но отдельные крепления и материалы.
    const FString Prefix=FString(TEXT("panel_"))+UTF8_TO_TCHAR(Entry.Spec.Type)+TEXT("_");
    for (int32 I=0; I<=APosadkaCar::PanelMeshes; ++I)
    {
        auto* Part=Place(Car->Body,Prefix+FString::FromInt(I),false,Error);
        if (!Part) return;
        if (I) FleetPanels.Add(Part);
        else Parts.Add(Part);
        if (!I && Part->GetMaterialIndex(FName(UTF8_TO_TCHAR(PosadkaFleet::SplitName())))==INDEX_NONE)
        {
            Error=TEXT("Кузов со встроенным рулём. Обновите меши через Prepare.ps1.");
            return;
        }
    }
    if (Variant==PosadkaLineup::Torp && Parts[0]->GetStaticMesh()->FindSocket(TEXT("P35Handbrake")))
    {
        Car->BrakeLever=Place(Car->Body,TEXT("torp_handbrake"),false,Error);
        if (!Car->BrakeLever) return;
    }
    if (Variant==PosadkaNiva::Model)
    {
        for (int32 I=0;I<2;++I)
        {
            const auto Key=PosadkaNiva::Mirror(I);
            Car->MirrorHead[I]=Place(FleetPanels[9+I],UTF8_TO_TCHAR(Key.c_str()),false,Error);
            if (!Car->MirrorHead[I]) return;
        }
    }
    const bool FactoryDash=PosadkaLineup::Samara(Variant) && (Variant!=2 || FactoryShell);
    for (int32 I=0; FactoryDash && I<PosadkaSamaraDials::Count(Variant); ++I)
    {
        auto* Needle=Place(Car->Body,TEXT("samara_pointer"),false,Error);
        if (!Needle) return;
        const auto Gauge=PosadkaSamaraDials::Get(Variant,I);
        const auto& P=Gauge.Center;
        Needle->SetRelativeLocation(FVector(P.X-PosadkaSamaraDials::Standoff,P.Y,P.Z));
        Needle->SetRelativeScale3D(FVector(1.,1.,Gauge.Radius/PosadkaSamaraDials::ReferenceRadius));
        GaugeNeedles.Add(Needle);
    }
    UpdateGauges();
    const auto* WheelName=FactoryDash ? TEXT("samara_steering") : TEXT("saray_steering");
    if (auto* Rim=Place(Car->SteeringColumn,WheelName,false,Error))
    {
        const auto& A=PosadkaFleet::Cabin(0).Pivot;
        const auto& B=PosadkaLineup::Layout(Variant).Pivot;
        Rim->SetRelativeLocation(FVector(B.X-A.X,B.Y-A.Y,B.Z-A.Z));
        Parts.Add(Rim);
    }
    const bool Compact=Variant==PosadkaLineup::Matiz;
    const int32 Cover=!Imported && PosadkaLineup::PressedDisc(Variant) ? Variant : 0;
    const auto& Wheels = Config->GetArrayField(TEXT("wheels"));
    const auto Mount=[&](int32 I)
    {
        const auto Hub=PosadkaLineup::Hub(I,Variant);
        if (!Imported && PosadkaLineup::CustomHubs(Variant)) return FVector(Hub.X,Hub.Y,Hub.Z);
        const auto& WheelSet=Cars[Entry.Source]->AsObject()->GetArrayField(TEXT("wheels"));
        return ReadVector(WheelSet[I]->AsObject()->GetArrayField(TEXT("position")));
    };
    for (int32 I=0; I<4; ++I)
    {
        const auto& Wheel = Wheels[I]->AsObject();
        Car->SetMount(I,Mount(I));
        const FString Stock=(Compact || Cover) ? FString(UTF8_TO_TCHAR(PosadkaFactory::PressedTyre(Variant,I).c_str())) :
            PosadkaLineup::Offroad(Variant) ? FString(UTF8_TO_TCHAR(PosadkaFactory::Part(true,I).c_str())) :
            Wheel->GetStringField(TEXT("model"));
        if (auto* Part = Place(Car->Wheels[I], Stock, false, Error)) Parts.Add(Part);
    }
    const auto Centre=[&](int32 I)
    {
        const FVector P=Mount(I);
        return PosadkaOrbit::Vec{P.Y*.01,P.Z*.01,P.X*.01};
    };
    const int32 BodyId=PosadkaStyle::FleetWheels::BodyIndex(Variant,Imported);
    if (Parts.Num()!=6 || !FleetWheels.Init(Style,Selection,Centre(1),Centre(3),Imported,Compact,Variant==PosadkaNiva::Model,BodyId,
        FactoryShell,PosadkaLineup::Offroad(Variant)))
    {
        if (Error.IsEmpty()) Error=TEXT("Не удалось собрать каталог колёс");
        return;
    }
    FleetWheels.Menu.Ride=FleetRide.Saved[Variant];
    AppliedBody={};
    Car->Panels(FleetPanels);
    SyncStyle();
    if (Car->IsDamaged()) Car->BindDamage();
    UpdateLenses(true);
}

void APosadkaMode::SyncEngineParts()
{
    using FEngineParts=PosadkaPerf::EngineParts;
    const auto Wanted=FEngineParts::Resolve(Style,Performance,Hood);
    if (Wanted==Mounted) return;

    // Детали имеют те же локальные координаты, что кузов. При смене уровня
    // заменяем только этот узел и сохраняем компоненты соседних деталей.
    static const FString Keys[]={TEXT("motorAir"),TEXT("motorBoost")};
    for (int32 I=0; I<FEngineParts::Count; ++I)
    {
        auto* Component=Fitted.FindRef(Keys[I]);
        if (Wanted.Level[I]!=Mounted.Level[I])
        {
            UStaticMeshComponent* Replacement=nullptr;
            if (Wanted.Level[I]>=0)
            {
                const auto ModelId=FEngineParts::Model(I,Wanted.Level[I]);
                Replacement=Place(Car->Body,UTF8_TO_TCHAR(ModelId.c_str()),false,Error);
                if (!Replacement) return;
                if (Car->IsDamaged()) Car->BindDamage(Replacement);
            }
            if (Component) Component->DestroyComponent();
            if (Replacement) Fitted.Add(Keys[I],Replacement);
            else Fitted.Remove(Keys[I]);
            Component=Replacement;
        }
        if (Component) Component->SetVisibility(Wanted.Visible);
    }
    Mounted=Wanted;
}

UStaticMeshComponent* APosadkaMode::FitMesh(const FString& Key,USceneComponent* Parent,
    const std::string& ModelId,double Offset,bool& NewPart)
{
    UStaticMeshComponent* Mesh = Fitted.FindRef(Key);
    const FString Asset(UTF8_TO_TCHAR(ModelId.c_str()));
    if (Mesh && Mesh->GetStaticMesh()->GetFName() != FName(*(TEXT("SM_") + Asset)))
    {
        Fitted.Remove(Key);
        Mesh->DestroyComponent();
        Mesh = nullptr;
    }
    if (Asset.IsEmpty()) return nullptr;
    NewPart = !Mesh;
    if (!Mesh)
    {
        Mesh = Place(Parent, Asset, false, Error);
        if (!Mesh) return nullptr;
        Fitted.Add(Key, Mesh);
    }
    // При смене капота пересобираются крылья, при смене бампера — крепления
    // номера. Не оставляем прежний аксессуар на уничтоженном компоненте.
    if (Mesh->GetAttachParent()!=Parent)
        Mesh->AttachToComponent(Parent,FAttachmentTransformRules::SnapToTargetIncludingScale);
    Mesh->SetRelativeLocation(FVector(0, Offset, 0));
    return Mesh;
}

// -PosadkaSmoke. Проверяем реальные компоненты в гараже, не записывая примерку в профиль.
bool APosadkaMode::CheckFleetWheels()
{
    if (!Selection || !Car || !Car->IsParked() || Parts.Num()!=6 || !Error.IsEmpty()) return false;
    using Act=PosadkaStyle::Action;
    auto& Menu=FleetWheels.Menu;
    auto Previous=Menu;
    // 1 и 10 требуют разного вылета тормозов. Ожидания берём из исходного
    // каталога, чтобы обнаружить и ошибку выбора оси, и подмену сторон.
    const auto Check=[this](int32 Mask,int32 RearSize=0)
    {
        SyncWheels();
        if (!Car->CheckWheelLinks(Mask)) return false;
        const int32 ModifiedAxles=(Mask&1)+(Mask>>1);
        const int32 OriginalHubs=FleetWheels.Menu.FactoryHubs ? 2*(2-ModifiedAxles) : 0;
        const bool SeparateTyre=Car->SplitWheels();
        if (Car->bImportedWheels && (SeparateTyre || FleetWheels.Menu.FactoryHubs || FleetWheels.Menu.HasBodyKit()))
            return false;
        if (!Error.IsEmpty() || Fitted.Num()!=10*ModifiedAxles+OriginalHubs*(SeparateTyre ? 2 : 1)) return false;
        PosadkaTyres::Damage Expected;
        if (SeparateTyre || (Mask&1)) Expected.SetRim(0,(Mask&1) ? 0 : FleetWheels.Menu.FactorySize);
        if (SeparateTyre || (Mask&2)) Expected.SetRim(1,(Mask&2) ? RearSize : FleetWheels.Menu.FactorySize);
        if (Car->TyreState().RimRadius!=Expected.RimRadius) return false;
        for (int32 K=0; K<4; ++K)
        {
            const bool Rear=K>=2;
            const bool Modified=(Mask&(Rear ? 2 : 1))!=0;
            const auto* Mount=Fitted.FindRef(FString::Printf(TEXT("wheelMount%d"),K));
            if (Modified)
            {
                const auto MountId=PosadkaWheelMount::Asset(PosadkaWheelMount::Family(Variant),
                    PosadkaWheelMount::Design(Rear ? 10 : 1));
                const auto* Disc=Fitted.FindRef(FString::Printf(TEXT("rims%d"),K));
                const auto* Socket=Disc ? Disc->GetStaticMesh()->FindSocket(TEXT("P35WheelMount")) : nullptr;
                if (!Mount || !Socket || !Mount->IsVisible() || Mount->GetAttachParent()!=Car->Wheels[K] ||
                    Mount->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(MountId.c_str())) ||
                    !Mount->GetRelativeLocation().Equals(Socket->RelativeLocation,.001) ||
                    !Mount->GetComponentScale().Equals(FVector::OneVector,.001)) return false;
            }
            else if (Mount) return false;
            const auto* Stock=Parts[2+K];
            if (!Stock || Stock->GetAttachParent()!=Car->Wheels[K] || Stock->IsVisible()==Modified) return false;
            if (!Modified)
            {
                if (Car->bImportedWheels)
                {
                    const auto& Config=Data->GetArrayField(TEXT("vehicles"))[Selection]->AsObject();
                    const auto& Wheel=Config->GetArrayField(TEXT("wheels"))[K]->AsObject();
                    const FName ExpectedMesh(*(TEXT("SM_")+Wheel->GetStringField(TEXT("model"))));
                    if (!Stock->GetStaticMesh() || Stock->GetStaticMesh()->GetFName()!=ExpectedMesh) return false;
                }
                if (SeparateTyre)
                {
                    auto* Rubber=Stock->GetMaterial(0);
                    if (!Rubber || !Rubber->GetMaterial() ||
                        Rubber->GetMaterial()->GetFName()!=FName(TEXT("M_StockTyre"))) return false;
                    const auto* Disc=Fitted.FindRef(FString(TEXT("rims"))+FString::FromInt(K));
                    if (!Disc || Disc->GetAttachParent()!=Car->Wheels[K] || !Disc->IsVisible()) return false;
                    if (PosadkaLineup::DaewooCover(Variant))
                    {
                        const auto TyreName=PosadkaFactory::PressedTyre(Variant,K);
                        const auto RimName=PosadkaFactory::Daewoo(Variant==PosadkaLineup::Tico,K,PosadkaFactory::Diameter(true));
                        if (Stock->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(TyreName.c_str())) ||
                            Disc->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(RimName.c_str()))) return false;
                    }
                }
                const auto* Brake=Fitted.FindRef(FString(TEXT("disc"))+FString::FromInt(K));
                if (FleetWheels.Menu.FactoryHubs && (!Brake || Brake->GetAttachParent()!=Car->Hubs[K])) return false;
                continue;
            }
            for (const char* Id:{"rims","tyre","disc","caliper"})
            {
                const auto* Slot=Style.Find(Id);
                const FString Key=FString(UTF8_TO_TCHAR(Id))+FString::FromInt(K);
                const auto* Part=Fitted.FindRef(Key);
                if (!Slot || !Part || !Part->IsVisible() || !Part->GetStaticMesh()) return false;
                const bool Hub=Slot->Id=="disc" || Slot->Id=="caliper";
                const double Y=Hub ? (Rear ? 3.1 : 1.6)*(K%2 ? -1. : 1.) : 0.;
                const auto& Choice=Slot->Options[Slot->Id=="rims" ? (Rear ? 10 : 1) : 0];
                const auto& Name=Choice.BySize[Rear ? RearSize : 0][K];
                const FString Asset=FString(TEXT("SM_"))+UTF8_TO_TCHAR(Name.c_str());
                if (Part->GetStaticMesh()->GetFName()!=FName(*Asset) ||
                    Part->GetAttachParent()!=(Slot->Id=="caliper" ? Car->Hubs[K] : Car->Wheels[K]) ||
                    !Part->GetRelativeLocation().Equals(FVector(0,Y,0),.01)) return false;
            }
        }
        return true;
    };
    Menu.Close();
    Menu.Factory(Menu.Installed);
    Menu.WheelLacquer={};
    // Внешняя модель может использовать цельную шину без секции резины.
    bool Passed=Check(0) && (Car->bImportedWheels || Car->TestTornWheel(1));
    for (int32 A=0; Passed && A<2; ++A)
    {
        Menu.Do(Act::OpenWheels);
        Menu.Do(A ? Act::Rear : Act::Front);
        Menu.Do(Act::PickOption,A ? 10 : 1);
        Passed=Check(1<<A);
        Menu.Comparing=true;
        Passed=Passed && Check(0);
        Menu.Comparing=false;
        Passed=Passed && Check(1<<A);
        Menu.Close();
        Passed=Passed && Check(0);
    }
    if (Passed)
    {
        Menu.Do(Act::OpenWheels);
        Menu.Do(Act::Front);
        Menu.Pick(1);
        Menu.Do(Act::Apply);
        Menu.Do(Act::Rear);
        Menu.Pick(10);
        Menu.Do(Act::Apply);
        Menu.Focus(Menu.SectionOf("rimSize"));
        Menu.Pick(1);
        Passed=Check(3,1) && Car->TestTornWheel(2);
        Menu.Pick(3);
        Passed=Passed && Check(3,3);
        Menu.Close();
        Passed=Passed && Check(3);
    }
    Menu=std::move(Previous);
    SyncWheels();
    return Passed && Error.IsEmpty();
}

// На сменном колесе вращаются диск, крепёж, шина и ротор. Штатные тормоза
// собраны одним узлом с суппортом и поворачиваются вместе с кулаком.
void APosadkaMode::SyncWheels()
{
    const auto& Menu=VehicleMenu();
    const auto& Assembly=Menu.Visible();
    auto RimMix=Enamel.Active && !Enamel.BodyOnly ? Enamel.VisibleWheels() : Menu.VisibleWheels();
    const auto WheelPreview=RimMix;
    // Цвет комплекта действует только на нетронутые зоны штамповок.
    // Исходные настройки индикатора, лака и профиля при этом не меняются.
    const int32 DefaultRimTint=Variant==PosadkaNiva::Model ?
        PosadkaNiva::RimTint(Assembly.at(PosadkaNiva::Id)!=0) : Menu.FactoryTint;
    if (DefaultRimTint>=0)
        for (int32 K=0;K<4;++K)
            if (RimMix[K].Tint<0 && !Assembly.at(PosadkaStyle::WheelKey("rims",K>=2)) &&
                !Assembly.at(PosadkaStyle::WheelKey(K%2 ? "rimLip" : "rimFace",K>=2)))
                RimMix[K].Tint=DefaultRimTint;
    const bool Stamped[]={Menu.StampedRim(false),Menu.StampedRim(true)};
    const auto* Faces = Menu.Find("rimFace");
    const auto* Lips = Menu.Find("rimLip");
    const int32 Face[2] = {Assembly.at("rimFace"),Assembly.at("rimFace.rear")};
    const int32 Lip[2] = {Assembly.at("rimLip"),Assembly.at("rimLip.rear")};
    const bool Stock[]={Selection && FleetWheels.Original(0,&WheelPreview),Selection && FleetWheels.Original(1,&WheelPreview)};
    if (Selection)
        for (int32 K=0;K<4;++K) Parts[2+K]->SetVisibility(Stock[K/2] && !FleetWheels.TrailTyre(K>=2));
    for (const auto& Slot : Menu.Slots)
    {
        if (!Slot.Wheel() || Slot.Options.front().BySize.empty()) continue;
        const FString Key(UTF8_TO_TCHAR(Slot.Id.c_str()));
        for (int32 K=0;K<4;++K)
        {
            const int32 Pair=K/2;
            const bool Hub=Menu.WheelPart(Slot,K).FixedToHub;
            const double Offset=Hub ? Menu.Lateral(K,true)-Menu.Lateral(K,false) : 0.;
            const FString WheelKey=Key+FString::FromInt(K);
            bool NewPart=false;
            const auto& ModelId=Selection ? FleetWheels.Mesh(Slot,K,&WheelPreview) : Menu.WheelMesh(Slot,K);
            // Вылет тормозов считается по ступице. Сменный ротор вращается
            // вместе с колесом. Поворотный кулак несёт неподвижный суппорт.
            const bool Stationary=Hub && !ModelId.starts_with("mod_disc_");
            auto* Mesh=FitMesh(WheelKey,Stationary ? Car->Hubs[K] : Car->Wheels[K],ModelId,Offset,NewPart);
            if (Slot.Id!="rims") continue;

            // При переходе на цельное штатное колесо или при сравнении с ним
            // удаляем прежнее крепление, даже если отдельного диска уже нет.
            const auto* Socket=Mesh ? Mesh->GetStaticMesh()->FindSocket(TEXT("P35WheelMount")) : nullptr;
            const FString MountKey=FString::Printf(TEXT("wheelMount%d"),K);
            const auto Index=Assembly.at(PosadkaStyle::WheelKey("rims",Pair!=0));
            const std::string MountName=Socket ? PosadkaWheelMount::Asset(PosadkaWheelMount::Family(Variant),
                PosadkaWheelMount::Design(Index)) : std::string{};
            bool NewMount=false;
            if (auto* Mount=FitMesh(MountKey,Car->Wheels[K],MountName,Socket ? Socket->RelativeLocation.Y : 0.,NewMount))
            {
                // Протектор меняет масштаб в двух направлениях. Шпильки,
                // гайки и центрирующее кольцо сохраняют размеры в миллиметрах.
                const auto Fit=PosadkaWheelMount::Scale(Variant,K);
                Mount->SetRelativeScale3D(FVector(Fit.Radial,Fit.Axial,Fit.Radial));
                Mount->SetRelativeRotation(FRotator(0,Fit.Side>0 ? 0. : 180.,0));
            }
            if (!Mesh) continue;
            if (!NewPart && AppliedFace[Pair]==Face[Pair] && AppliedLip[Pair]==Lip[Pair] &&
                AppliedStamped[Pair]==Stamped[Pair] && RimMix[Pair*2]==AppliedWheels[Pair*2] &&
                RimMix[Pair*2+1]==AppliedWheels[Pair*2+1]) continue;
            for (int32 I=0;I<Mesh->GetNumMaterials();++I)
            {
                auto* Material=Mesh->GetMaterial(I);
                if (!Material || !Material->GetMaterial()) continue;
                const FName Type=Material->GetMaterial()->GetFName();
                const bool Main=Type==FName(TEXT("M_RimFace"));
                if (!Main && Type!=FName(TEXT("M_RimLip"))) continue;
                // У диска и обода разные материалы. Заводской цвет берём из
                // экземпляра ассета без повторного преобразования в sRGB.
                const int Channel=2*Pair+int(!Main);
                const auto& Rim=RimMix[Channel];
                const auto& Old=AppliedWheels[Channel];
                const int Shade=Main ? Face[Pair] : Lip[Pair];
                const int Previous=Main ? AppliedFace[Pair] : AppliedLip[Pair];
                if (!NewPart && Rim==Old && Previous==Shade && Stamped[Pair]==AppliedStamped[Pair]) continue;
                auto* Instance=Cast<UMaterialInstanceDynamic>(Material);
                if (Instance && ((Rim.Tint<0 && !Shade && (Old.Tint>=0 || Previous)) ||
                                 (Rim.Surface[0]<0 && Old.Surface[0]>=0)))
                {
                    Mesh->SetMaterial(I,nullptr);
                    Instance=nullptr;
                }
                const bool Factory=Menu.FactoryHubs &&
                    Assembly.at(PosadkaStyle::WheelKey("rims",Pair!=0))==0;
                if (Rim.Empty() && !Shade && !Factory) continue;
                if (!Instance) Instance=Mesh->CreateDynamicMaterialInstance(I);
                if (!Instance) { Error=TEXT("Не удалось создать материал диска"); return; }
                if (Factory)
                {
                    if (!Menu.FactoryAlloy)
                    {
                        constexpr float Grey=23.f/255.f;
                        Instance->SetVectorParameterValue(TEXT("RimColor"),FLinearColor(Grey,Grey,Grey));
                    }
                    const auto Surface=PosadkaLacquer::FactoryRim(!Main,Menu.FactoryAlloy);
                    Instance->SetScalarParameterValue(TEXT("Roughness"),float(Surface[0]));
                    Instance->SetScalarParameterValue(TEXT("Metallic"),float(Surface[1]));
                }
                if (Rim.Tint>=0 || Shade)
                {
                    const auto& Hex=(Main ? Faces : Lips)->Options[Shade].Color;
                    const FColor Tone=Rim.Tint>=0 ? FColor(uint8(Rim.Tint>>16),uint8(Rim.Tint>>8),uint8(Rim.Tint)) :
                        FColor::FromHex(UTF8_TO_TCHAR(Hex.c_str()));
                    Instance->SetVectorParameterValue(TEXT("RimColor"),FLinearColor::FromSRGBColor(Tone));
                }
                if (Rim.Surface[0]>=0)
                {
                    const auto Params=PosadkaLacquer::RimParameters(Rim.Surface,!Main,Stamped[Pair]);
                    static const FName RimKeys[]={TEXT("Roughness"),TEXT("Metallic"),TEXT("ClearCoat"),TEXT("ClearCoatRoughness")};
                    for (int32 J=0;J<4;++J) Instance->SetScalarParameterValue(RimKeys[J],float(Params[J]));
                    Instance->SetScalarParameterValue(TEXT("PearlStrength"),float(PosadkaLacquer::PearlStrength(Rim.Surface)));
                }
            }
        }
    }
    for (int32 Axle=0; Axle<2; ++Axle)
    {
        AppliedFace[Axle]=Face[Axle];
        AppliedLip[Axle]=Lip[Axle];
        AppliedStamped[Axle]=Stamped[Axle];
    }
    AppliedWheels=RimMix;
    // Монолитные штатные колёса сохраняют старую просадку. У разборных
    // на каждой оси отдельно сжимается только материал шины.
    for (int32 Axle=0;Axle<2;++Axle)
    {
        // Перекраска и сравнение в каталоге не переносят замин на другой
        // тип обода. Состояние возвращается при отмене примерки.
        Car->Drive.Tyres.RimDesign[Axle]=Assembly.at(PosadkaStyle::WheelKey("rims",Axle!=0));
        if (Car->SplitWheels() || !Stock[Axle])
            Car->Drive.Tyres.SetRim(Axle,Menu.Diameter(Axle!=0));
        else Car->Drive.Tyres.RimRadius[Axle]=0.;
    }
    for (int32 K=0;K<4;++K) Car->FitTyre(K);
    Car->SyncWheelLinks();
}

void APosadkaMode::SyncStyle()
{
    if (Selection)
    {
        if (Parts.Num()!=6 || FleetPanels.Num()!=APosadkaCar::PanelMeshes)
        {
            if (Error.IsEmpty()) Error=TEXT("Неполная сборка кузова или колёс");
            return;
        }
        bool bRebindLenses=false;
        const bool Niva=Variant==PosadkaNiva::Model;
        const bool Samara=FleetWheels.Menu.SamaraBody();
        if (Variant==PosadkaLineup::Matiz || Niva || Samara)
        {
            // Меняем геометрию на прежнем креплении. При отрыве его
            // трансформация и застывшее поле повреждений остаются в Car.
            const auto& Menu=FleetWheels.Menu;
            static_assert(PosadkaMatiz::PanelCount==APosadkaCar::PanelMeshes+1);
            for (int K=0;K<PosadkaMatiz::PanelCount;++K)
            {
                if (Samara ? !PosadkaSamara::ForPanel(Variant,K) :
                    Niva ? !PosadkaNiva::TrailPanel(K) : !PosadkaMatiz::ForPanel(K)) continue;
                auto* Panel=K ? FleetPanels[K-1] : Parts[0];
                const auto Asset=Samara ? PosadkaSamara::InstalledAsset(Variant,K,Menu.Visible()) :
                    Niva ? PosadkaNiva::Asset(K,Menu.Visible().at(PosadkaNiva::Id)!=0) :
                    PosadkaMatiz::InstalledAsset(K,Menu.Visible());
                const FString Key(UTF8_TO_TCHAR(Asset.c_str()));
                if (Panel->GetStaticMesh()->GetFName()==FName(*(TEXT("SM_")+Key))) continue;
                auto* Mesh=FindModel(Key);
                if (!Mesh || !Panel->SetStaticMesh(Mesh))
                {
                    Error=FString::Printf(TEXT("Не удалось установить SM_%s. Повторите Prepare.ps1."),*Key);
                    return;
                }
                Panel->EmptyOverrideMaterials();
                if (K==0 || K==5 || K==6 || (Samara && K==2)) bRebindLenses=true;
                // Даже при заводской эмали на сменной детали надо
                // восстановить текущее поле деформации и атлас оклейки.
                if (Samara && Car->IsDamaged()) Car->BindDamage(Panel);
                bAppliedStickers=false;
                AppliedBody={};
            }
        }
        if (Niva) Car->Expedition(FleetWheels.Menu.Visible().at(PosadkaNiva::Id)!=0);
        SyncFleetPaint();
        // После смены кузова или фар старые экземпляры материалов сняты.
        if (bRebindLenses) UpdateLenses(true);
        SyncWheels();
        Car->PreviewRide(FleetWheels.Menu,Suspension,0.,true);
        return;
    }
    // Меняем только несовпавшие узлы. Выбор слоя лака не требует пересборки сеток.
    const auto& Assembly = Style.Visible();
    const int32 Color = Assembly.at("color"), Finish = Assembly.at("finish");
    const auto Wrap = PosadkaStyle::Prints(Assembly);
    const bool HasWrap = PosadkaStyle::WrapAt(Assembly,0)!=0;
    const bool HasStickers = StickerTexture && !Films.Visible(Stickers).empty();
    const int32 Opacity = Assembly.at("wrapOpacity");
    const auto Mix=Enamel.Active && !Enamel.Comparing ? Enamel.Pages[0].Draft : Style.VisibleMix();
    const bool Coating = AppliedColor != Color || AppliedFinish != Finish || Mix!=AppliedMix;
    const auto Surface=PosadkaLacquer::Parameters(Mix.Surface);
    const bool Repaint = Coating || AppliedWrap!=Wrap || AppliedOpacity!=Opacity || bAppliedStickers!=HasStickers;
    UTexture2D* Atlases[5]{};
    if (HasWrap)
    {
        const auto& Library=Style.Find("wrap")->Options;
        for (int32 I=0; I<5; ++I)
        {
            // Если рисунок общий, текстуру запрашиваем один раз.
            for (int32 K=0; K<I; ++K)
                if (Wrap[K]==Wrap[I]) { Atlases[I]=Atlases[K]; break; }
            if (Atlases[I]) continue;
            const FString Id(UTF8_TO_TCHAR(Library[Wrap[I]].Atlas.c_str()));
            const FString Path=FString::Printf(TEXT("/Game/Posadka/Textures/%s.%s"),*Id,*Id);
            Atlases[I]=LoadObject<UTexture2D>(nullptr,*Path);
            if (!Atlases[I]) { Error=FString::Printf(TEXT("Нет винила %s"),*Id); return; }
        }
    }
    const auto Print=[&](UMaterialInstanceDynamic* Instance)
    {
        if (HasWrap)
            for (int32 Zone=0; Zone<5; ++Zone)
                Instance->SetTextureParameterValue(FName(PrintNames[Zone]),Atlases[Zone]);
        Instance->SetScalarParameterValue(TEXT("WrapEnabled"),HasWrap ? Opacity*.01f : 0.f);
        if (HasStickers) Instance->SetTextureParameterValue(TEXT("StickerAtlas"),StickerTexture);
        Instance->SetScalarParameterValue(TEXT("StickerEnabled"),HasStickers ? 1.f : 0.f);
    };
    const auto& Swatch = Style.Find("color")->Options[Color].Color;
    const auto& Coat = Style.Find("finish")->Options[Finish].Finish;
    auto Attach = [&](const FString& Key,USceneComponent* Parent,const std::string& Filename)
    {
        bool NewPart=false;
        auto* Mesh=FitMesh(Key,Parent,Filename,0.,NewPart);
        if (!Mesh || (!NewPart && !Repaint)) return;
        for (int32 I=0;I<Mesh->GetNumMaterials();++I)
        {
            auto* Material=Mesh->GetMaterial(I);
            if (!Material || !Material->GetMaterial() || Material->GetMaterial()->GetFName()!=FName(TEXT("M_CrashPaint"))) continue;
            // Не создаём новый материал на каждом шаге ползунка. Возвращаясь
            // к заводской эмали, снимаем также все переопределения параметров.
            UMaterialInstanceDynamic* Paint=nullptr;
            if (auto* Current = Cast<UMaterialInstanceDynamic>(Material))
            {
                if (!Coating && (HasWrap || HasStickers))
                {
                    Print(Current);
                    continue;
                }
                if (!Mix.Empty() && (Mix.Tint>=0)==(AppliedMix.Tint>=0) &&
                    (Mix.Surface[0]>=0)==(AppliedMix.Surface[0]>=0) &&
                    AppliedColor==Color && AppliedFinish==Finish) Paint=Current;
                else Mesh->SetMaterial(I, nullptr);
            }
            if (!Color && !Finish && !HasWrap && !HasStickers && Mix.Empty()) continue;
            if (!Paint) Paint=Mesh->CreateDynamicMaterialInstance(I);
            if (!Paint) { Error = TEXT("Не удалось создать материал детали"); return; }
            if (Mix.Tint>=0)
            {
                const FColor SRGB(uint8(Mix.Tint>>16),uint8(Mix.Tint>>8),uint8(Mix.Tint));
                Paint->SetVectorParameterValue(TEXT("PaintColor"),FLinearColor::FromSRGBColor(SRGB));
            }
            else if (Color)
            {
                Paint->SetVectorParameterValue(TEXT("PaintColor"),
                    FLinearColor::FromSRGBColor(FColor::FromHex(UTF8_TO_TCHAR(Swatch.c_str()))));
            }
            Print(Paint);
            Paint->SetScalarParameterValue(TEXT("PearlStrength"),float(PosadkaLacquer::PearlStrength(Mix.Surface)));
            if (Mix.Surface[0]>=0 || !Coat.empty())
            {
                static const FName Names[] = {TEXT("Roughness"),TEXT("Metallic"),TEXT("ClearCoat"),
                    TEXT("ClearCoatRoughness"),TEXT("FlakeStrength")};
                for (int32 K = 0; K < 5; ++K)
                    Paint->SetScalarParameterValue(Names[K],float(Mix.Surface[0]>=0 ? Surface[K] : Coat[K]));
            }
        }
    };
    // Внутренняя основа выдерживает замену капота. Верхние кромки
    // тюнинговых капотов уже смоделированы в самих наборах.
    const bool StockCover=Assembly.at("hood")==0;
    const bool StockLights=Assembly.at("headlight")==0;
    Attach(TEXT("base"),Car->Body,"panel_saray_base");
    Attach(TEXT("wingL"),Car->Body,StockCover?"panel_saray_wingL":"panel_saray_sideL");
    Attach(TEXT("wingR"),Car->Body,StockCover?"panel_saray_wingR":"panel_saray_sideR");
    // Эти детали остаются на машине при смене обвесов. Подключаем тем же
    // путём, что основу, для общей эмали, винила и собственных полей вмятин.
    static const char* const Closures[]={"doorFL","doorFR","doorRL","doorRR","boot"};
    for (const char* Key : Closures)
        Attach(UTF8_TO_TCHAR(Key),Car->Body,std::string("panel_saray_")+Key);
    if (!Error.IsEmpty()) return;
    auto* Boot=Fitted.FindRef(TEXT("boot"));
    Attach(TEXT("steering"),Car->SteeringColumn,"saray_steering");
    const auto& Wheels = Data->GetArrayField(TEXT("vehicles"))[0]->AsObject()->GetArrayField(TEXT("wheels"));
    for (int32 I = 0; I < 4; ++I)
    {
        FVector P = ReadVector(Wheels[I]->AsObject()->GetArrayField(TEXT("position")));
        P.Y += Style.Lateral(I, false);
        Car->SetMount(I,P);
    }
    for (const auto& Slot : Style.Slots)
    {
        if (Slot.Wheel() || Slot.Id=="kit" || PosadkaStyle::Catalog::Cosmetic(Slot.Id)) continue;
        const FString Key(UTF8_TO_TCHAR(Slot.Id.c_str()));
        const auto& Choice=Slot.Options[Assembly.at(Slot.Id)];
        const auto& Asset=PosadkaStyle::FittedMesh(Choice,Assembly);
        if (Slot.Id=="hood" && StockCover) Attach(Key,Car->Body,"panel_saray_hood");
        else if (Slot.Id=="headlight")
        {
            // На всех комплектах у обеих ламп раздельные крепления и MID.
            Attach(Key,Car->Body,StockLights ? "panel_saray_lampL" : Asset+"_a");
            Attach(TEXT("lampR"),Car->Body,StockLights ? "panel_saray_lampR" : Asset+"_b");
            Attach(TEXT("grille"),Car->Body,StockLights ? "panel_saray_grille" : Asset+"_grille");
        }
        else if (Slot.Id=="splitter") Attach(Key,Car->Body,PosadkaEstate::SplitterMesh(Asset,Assembly.at("fbumper")));
        else if (Slot.Id=="spoiler" || Slot.Id=="trunk") Attach(Key,Boot,Asset);
        else if (Slot.Id=="mirror" || Slot.Id=="plateFrame" || Slot.Id=="plateBg")
        {
            // Разрезанные при запекании пары наследуют позу и поле своей
            // панели. Без переднего бампера сам номер остаётся на каркасе.
            const bool Mirror=Slot.Id=="mirror", Wing=Asset=="mod_mirror_3";
            auto* First=Fitted.FindRef(Mirror ? (Wing ? TEXT("wingL"):TEXT("doorFL")) : TEXT("fbumper"));
            auto* Second=Mirror ? Fitted.FindRef(Wing ? TEXT("wingR"):TEXT("doorFR")) : Boot;
            Attach(Key,First ? First : Car->Body,Asset.empty() ? "" : Asset+"_a");
            Attach(Key+TEXT("_b"),Second,Asset.empty() ? "" : Asset+"_b");
        }
        else Attach(Key,Car->Body,Asset);
    }
    SyncWheels();
    // Под штатным капотом в дорожной модели моторный отсек не рисуется.
    if (Performance.Active && Assembly.at("hood")!=6)
    {
        const auto* Covers=Style.Find("hood");
        if (!Covers || Covers->Options.size()<=6 || Covers->Options[6].Mesh.empty())
        {
            Error=TEXT("Нет модели моторного отсека");
            return;
        }
        Attach(TEXT("motorBay"),Car->Body,Covers->Options[6].Mesh);
    }
    InspectEngine(0.f);
    Attach(TEXT("panelFrame"),Car->Body,"panel_saray_4");
    TArray<UStaticMeshComponent*> Panels{Assembly.at("hood")==6 || Performance.Active ? nullptr : Fitted.FindRef(TEXT("hood")),
        Fitted.FindRef(TEXT("fbumper")),Fitted.FindRef(TEXT("rbumper")),Fitted.FindRef(TEXT("panelFrame")),
        Fitted.FindRef(TEXT("headlight")),Fitted.FindRef(TEXT("lampR")),
        Fitted.FindRef(TEXT("grille")),Fitted.FindRef(TEXT("wingL")),Fitted.FindRef(TEXT("wingR"))};
    for (const char* Key : Closures) Panels.Add(Fitted.FindRef(UTF8_TO_TCHAR(Key)));
    Car->Panels(Panels);
    Car->PreviewRide(Style,Suspension,0.,true);
    if (Car->IsDamaged()) Car->BindDamage();
    UpdateLenses(true);
    AppliedColor = Color;
    AppliedMix = Mix;
    AppliedFinish = Finish;
    AppliedWrap = Wrap;
    AppliedOpacity = Opacity;
    bAppliedStickers = HasStickers;
}

// Отдельная выгородка, без коллизий и переноса машины со сходки.
AActor* APosadkaMode::CreateRescueRoom()
{
    auto* Group=MakeGroup(GetWorld(),Bay+FVector(0,0,-4500.));
    if (Group)
        for (const auto& Fixture:PosadkaStory::Rescue::Lamps) BayLight(Group,Fixture);
    return Group;
}

AActor* APosadkaMode::CreateBay(FString& Reason)
{
    AActor* Group=MakeGroup(GetWorld(),Bay);
    if (!Group)
    {
        Reason=TEXT("Не удалось создать помещение гаража");
        return nullptr;
    }
    if (!Place(Group->GetRootComponent(),Data->GetStringField(TEXT("garage")),false,Reason))
    {
        Group->Destroy();
        return nullptr;
    }
    for (const auto& Spec:PosadkaBay::Fixtures) BayLight(Group,Spec);
    if (Debut.Open() || Remix.Open())
        for (const auto& Spec:PosadkaFirst::Practical) BayLight(Group,Spec);
    return Group;
}

void APosadkaMode::Workshop()
{
    bMap = false;
    bGarage = !bGarage;
    if (bGarage && Shower) Shower->HideWeather();
    Meadow->SetActorHiddenInGame(bGarage);
    BenchDelay=0;
    TimeOfDay();
    UpdateStreet(bGarage ? Car->GetActorLocation() : Saved.GetLocation());
    UpdateLenses();
    if (bGarage)
    {
        Saved = Car->GetActorTransform();
        Car->SetParked(true);
        Car->PreviewRide(VehicleMenu(),Suspension,0.,true);
        Room = CreateBay(Error);
        if (!Room) return;
        const FVector Spot = Bay + ReadVector(Data->GetArrayField(TEXT("garageCar")));
        Car->SetActorLocationAndRotation(Spot, FRotator(0,Data->GetNumberField(TEXT("garageYaw")),0));
        Orbit = GetWorld()->SpawnActor<ACameraActor>();
        if (!Orbit) { Error = TEXT("Камера гаража недоступна"); return; }
        if (!bTakingShots && !FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) WarmCatalog();
        Rig.Reset();
        PosadkaOrbit::SetVehicle(Rig,Variant,true);
        WheelMode.Reset();
        Reveal={};
        VehicleMenu().PinMode = bMirrorCard = false;
        PartCursor.Release();
        Marks.clear();
        Orbit->GetCameraComponent()->bConstrainAspectRatio = false;
        // Та же горизонтальная ось проекции, что в расчёте меток, в том числе на 21:9.
        Orbit->GetCameraComponent()->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Driver->bShowMouseCursor = true;
        Driver->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        LookAround(0);
        Driver->SetViewTarget(Orbit);
    }
    else
    {
        CatalogLoad.Reset();
        GarageAudio(-1);
        VehicleMenu().Close();
        RideTour.Running=MotorTour.Running=BodyTour.Running=false;
        if (Performance.Active) Performance.Close(Style,false);
        if (Enamel.Active) Enamel.Close();
        Hood={};
        if (!Selection) InspectEngine(0.f);
        if (Suspension.Active) Suspension.Close(VehicleMenu(),false);
        CloseLetterBox();
        bLetterGate=false;
        if (Stickers.Active)
        {
            Films.Close();
            Stickers.Close(false);
            UpdateStickers();
        }
        Driver->bShowMouseCursor = false;
        Driver->SetInputMode(FInputModeGameOnly());
        bOrbiting = bComparingMouse = bSlidingOpacity = false;
        SyncStyle();
        Car->SetActorTransform(Saved);
        Car->SetParked(false);
        Driver->SetViewTarget(Car);
        Orbit->Destroy();
        Room->Destroy();
        Orbit = nullptr;
        Room = nullptr;
    }
    UpdateTraffic(0);
}

void APosadkaMode::LookAround(float DeltaSeconds)
{
    const auto& Menu=VehicleMenu();
    Reveal.Tick(DeltaSeconds,Menu,Enamel.Active);
    // Сместить колесо вправо ещё при входе в метки. При выборе краски
    // на той же оси меняется только панель, камера держит прежний кадр.
    if (!Menu.Editing && !Enamel.Active && !Stickers.Active && !Suspension.Active && !Performance.Active)
        Rig.ShowCard(WheelMode.Active(),WheelMode.Active() ? WheelMode.CardShift : .12);
    int32 W=0,H=0;
    Driver->GetViewportSize(W,H);
    const auto Frame=Rig.Tick(DeltaSeconds,H>0 ? double(W)/H : 16./9.,true);
    if (Stickers.Active) Stickers.Transition(Rig.Progress());
    Car->PreviewRide(Menu,Suspension,DeltaSeconds);
    if (!Selection) InspectEngine(DeltaSeconds);
    LastStickerShot=Frame;
    LastStickerShot.Eye=Car->Ride.Body(Frame.Eye,true);
    LastStickerShot.Target=Car->Ride.Body(Frame.Target,true);
    if (Menu.Editing && Menu.Current().Wheel() && !Rig.Flying() && std::abs(Frame.Eye.Y)>40)
        bMirrorCard = Frame.Eye.Y<0;
    Marks.clear();
    if (Menu.PinMode && !Menu.Editing && !Stickers.Active && !Enamel.Active &&
        !Shop.Dialog.Active() && (!Rig.Flying() || PartCursor.Active()))
    {
        const float Unit = FMath::Min(W/1280.f,H/720.f);
        // Ступица учитывает сдвиг от удара, ход подвески, развал и поворот руля.
        // На диске используем оси ступицы без вращения самого колеса.
        const bool Left=Frame.Eye.Y<0;
        const auto AtHub=[this,Left](int Axle,PosadkaOrbit::Vec Offset)
        {
            const auto& Mount=Car->Hubs[2*Axle+(Left ? 0 : 1)]->GetRelativeTransform();
            const auto P=Mount.TransformPosition(FVector(Offset.X,Left ? -Offset.Y : Offset.Y,Offset.Z));
            return PosadkaOrbit::Vec{P.X,P.Y,P.Z};
        };
        if (WheelMode.Active() && Unit>0)
        {
            WheelMode.Mounted(Menu,Frame,Rig,W/Unit,H/Unit,DeltaSeconds,
                [&](PosadkaOrbit::Vec Offset){ return AtHub(WheelMode.Pointer.Axle,Offset); },Marks);
        }
        else if (Unit>0)
        {
            auto Points=Menu.Points();
            for (auto& A:Points)
            {
                if (A.Axle<0) A.Point=Car->Ride.Body(A.Point);
                else
                {
                    A.Point=AtHub(A.Axle,{0,6.8,0});
                    A.Fixed=true;
                }
            }
            Marks=PosadkaPins::Project(Points,Frame,W/Unit,H/Unit,PartCursor.Section,PartCursor.Axle,Rig.Flying(),Variant);
            PartCursor.Animate(Marks,DeltaSeconds,Rig);
        }
    }
    const FTransform Transform = Car->GetActorTransform();
    const FVector Eye = Transform.TransformPosition(FVector(Frame.Eye.X, Frame.Eye.Y, Frame.Eye.Z));
    const FVector Focus = Transform.TransformPosition(FVector(Frame.Target.X, Frame.Target.Y, Frame.Target.Z));
    Orbit->SetActorLocationAndRotation(Eye, (Focus-Eye).Rotation());
    Orbit->GetCameraComponent()->SetFieldOfView(float(Frame.Fov));
}

void APosadkaMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TickSession(DeltaSeconds);
    TickFreeRider(DeltaSeconds);
    // Every path through dialogue, map and chapters also releases old doors.
    UpdateDoorPanels(DeltaSeconds);
}

void APosadkaMode::TickSession(float DeltaSeconds)
{
    // A mission, menu or ownership change that consumes this tick must
    // also consume the request. Never finish a delayed F after a cut.
    const auto DoorBefore=Boarding;
    auto* const OnFoot=Walker;
    auto* const MateBefore=Companion;
    auto* const ParkedBefore=Car;
    Boarding={};
    if (KeysPlayer && (bTakingShots || !Driver || !Car || !Error.IsEmpty() || bLeadPending ||
        bMap || bGarage || Typing() || bLetterGate || DeltaSeconds<=0.f))
        StopKeysAudio();
    if (bTakingShots)
    {
        TickShots();
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke")))
    {
        if (Driver && Car && Error.IsEmpty())
        {
            if (bChapterProbe)
            {
                if (!TickChapterProbe()) return;
            }
            else CheckWorld();
        }
        if (!Driver || !Car || !Error.IsEmpty())
            UE_LOG(LogTemp, Error, TEXT("POSADKA_SMOKE_FAILED %s"), *Error);
        else
            UE_LOG(LogTemp, Display, TEXT("POSADKA_SMOKE_OK"));
        FPlatformMisc::RequestExit(false);
        SetActorTickEnabled(false);
        return;
    }
    // В этих состояниях TickWest уже не получит команду отмены.
    if ((WestRun.Active() || bWestStream) && (!IsValid(Driver) || !IsValid(Car) ||
        !Error.IsEmpty() || !bChapters || bMap || bGarage))
    {
        ClearWest();
        return;
    }
    if (Motel.Airlift.Road() && (!IsValid(Driver) || !IsValid(Car) || !Error.IsEmpty() || !bChapters || bMap || bGarage))
    {
        StopAirliftSound();
        Motel.Airlift={};
    }
    if ((Motel.Active() || Broadcast.Active() || Duty.Active() || BillRun.Active()) && (!IsValid(Driver) || !IsValid(Car) || !Error.IsEmpty() || !bChapters || bMap || bGarage))
    {
        if (Motel.Trip.Inside()) LeaveDawn();
        else if (Motel.Active()) StopStarlet();
        if (Broadcast.Active() || Duty.Active() || BillRun.Active()) StopBulletin();
        return;
    }
    // При закрытии дороги TickChapters больше не обслуживает побег.
    if (Chapters.Bend.Active() && (!IsValid(Driver) || !IsValid(Car) || !Error.IsEmpty() ||
        !bChapters || bMap || bGarage))
    {
        StopBendSound();
        Chapters.Close();
    }
    if (Familiar.Active() && (!IsValid(Driver) || !IsValid(Car) || !Error.IsEmpty() || !bChapters || bMap || bGarage))
    {
        Familiar={};StopFamiliarSound();
    }
    if ((FairGround || FairCamera || Fair.Active()) && (!IsValid(Driver) || !IsValid(Car) ||
        !Error.IsEmpty() || !bChapters || bMap || bGarage))
    {
        if (bMap || bGarage) {CloseFairView();StopFairSound();}
        else ClearFairWorld();
    }
    if (!Driver || !Car || !Error.IsEmpty()) return;
    if (bLeadPending)
    {
        RestoreLead();
        if (bLeadPending) return;
    }
    if (bChapters && !WestRun.Active() && (PosadkaRiver::Page(Chapters.Book.Page) || StrandedBus || RiverStore || RiverPier ||
                       Chapters.Book.Page==18 || Chapters.Book.Page==21 || Chapters.Book.Page==22 || ClinicCart))
        UpdateRiverWorld();
    if (bChapters && (PosadkaSmoke::Page(Chapters.Book.Page) || YardFence || SmokeMist || SmokeFire))
        UpdateSmokeWorld(DeltaSeconds);
    if (bChapters && (Chapters.Book.Page==10 || BoxSite)) UpdateBoxSite();
    if (bChapters && (Chapters.Book.Page==5 || LostCar || DitchAudio)) UpdateDitchWorld(DeltaSeconds);
    if (bGarage || bMap) { Talk.StopTalking(); StreetTalk.StopTalking(); }
    UpdateGauges();
    if (bGarage && Shop.Dialog.Active())
    {
        OrderInput(DeltaSeconds);
        GarageAudio();
        LookAround(DeltaSeconds);
        return;
    }
    if (Typing()) { LookAround(DeltaSeconds); return; }
    if (bLetterGate)
    {
        // Клавиша подтверждения не должна заодно закрывать редактор и сохранять весь проект.
        bLetterGate=Driver->IsInputKeyDown(EKeys::Enter) || Driver->IsInputKeyDown(EKeys::Escape) ||
                    Driver->IsInputKeyDown(EKeys::LeftMouseButton) || Driver->IsInputKeyDown(EKeys::BackSpace);
        return;
    }
    const auto Press = [this](const FKey& Key) { return Driver->WasInputKeyJustPressed(Key); };
    if (!bGarage && !bMap)
    {
        const auto PreviousLead=Story.Lead;
        const bool Handled=(bChapters && TickChapters(DeltaSeconds)) ||
            (bStory && TickStory(DeltaSeconds)) ||
            ((bFreeDuo || (bStory && Variant!=PosadkaLineup::Torp)) && TickDuo());
        if (DeltaSeconds>0.f && (bStory || Remix.Open() || KeysPlayer)) UpdateKeysAudio();
        // Передача ключей и остановка тика для диалога завершают дорожную реакцию.
        if (IsValid(Car) && (PreviousLead!=Story.Lead || !Car->IsActorTickEnabled())) Car->RoadFace={};
        if (bStory) { TickProof(DeltaSeconds); if (!Debut.Open() && !Remix.Open()) TickPassenger(DeltaSeconds); }
        if (FairGround || FairCamera || (bChapters && Chapters.Book.Page==31)) UpdateFairWorld();
        if (bChapters && (StrandedBus || RiverPier || RiverStore)) PoseRiver();
        if (bChapters && YardLeaf) PoseSmokeGate();
        if (bChapters && WardBase && !WestRun.Active()) PoseWard();
        if (bChapters && (BeatRide.Taken || bBeatRider)) TickBeatRider(DeltaSeconds);
        if (bChapters && (Chapters.Book.Page==22 || WestVan)) UpdateWestWorld(DeltaSeconds);
        if ((bChapters && Chapters.Book.Page==53) || YardWorks) UpdateBankYard();
        if (bChapters && (Chapters.Book.Page==47 || SoundVan)) UpdateConvoy();
        TickReunion(DeltaSeconds,PreviousLead!=Story.Lead && Press(EKeys::Tab));
        if (Handled) return;
    }
    else
    {
        if (bMap && !bGarage && bChapters)
        {
            TickChapterMap(DeltaSeconds);
            if (LineOrder.Active()) TickLine(DeltaSeconds,true);
        }
        Trial.Cancel(Driver->IsInputKeyDown(EKeys::E));
        TickReunion(0.f,false);
    }
    if (Press(EKeys::F8))
    {
        Upscale.Cycle();
        Quality = Upscale.Status();
    }
    const bool bBrake=bStory && Story.Mode==PosadkaStory::Phase::Brake;
    // При загрузке №58 или №81 с другой машиной оставляем доступ к выбору Читырки.
    const bool bLineDriving=LineOrder.Active() && Variant==PosadkaLineup::Torp;
    if (!CylinderOwn && !Walker && !bBrake && Press(EKeys::G) &&
        (bGarage || (!EscapeOrder.LocksGarage(Variant==PosadkaLineup::Torp) && !bLineDriving))) Workshop();
    if (bGarage && PhoneTake.Active) HidePassenger();
    if (bGarage && bBeatRider) TickBeatRider(0.f);
    if (!Error.IsEmpty()) return;
    if (bGarage)
    {
        if (!bKharovsk || !Stickers.Active) SaveTimer=FMath::Max(0.f,SaveTimer-DeltaSeconds);
        VehicleMenu().Strip.Tick(DeltaSeconds);
        if (Performance.Active) PerformanceInput(DeltaSeconds);
        else if (Enamel.Active) EnamelInput(DeltaSeconds);
        else if (Suspension.Active) RideInput(DeltaSeconds);
        else WorkshopInput(DeltaSeconds);
        if (BenchDelay>0)
        {
            if (!bGarage || VehicleMenu().Editing || Stickers.Active || Suspension.Active || Performance.Active || Enamel.Active) BenchDelay=0;
            else if (!Rig.Flying())
            {
                BenchDelay-=DeltaSeconds;
                if (BenchDelay<=0) Car->BenchImpact(BenchIndex);
            }
        }
        if (bGarage)
        {
            GarageAudio();
            LookAround(DeltaSeconds);
        }
        return;
    }
    if (!bBrake && Press(EKeys::M)) bMap = !bMap;
    OutfitWarning=FMath::Max(0.f,OutfitWarning-DeltaSeconds);
    if (!bMap && IsValid(Walker) && Press(EKeys::O) && !Pursuit.Stars && !Car->TyreState().Overturned &&
        !Press(EKeys::Tab) && !Press(EKeys::F) && !Press(EKeys::F6) && !Press(EKeys::R) &&
        !Press(EKeys::PageDown) && Walker->GetVelocity().SizeSquared()<1. &&
        (Story.Mode==PosadkaStory::Phase::Travel || Story.Mode==PosadkaStory::Phase::Finished) &&
        Walker->CanReturn(Car))
    {
        if (auto* Avatar=Walker->FindComponentByClass<UPosadkaHero>())
        {
            if (Avatar->ChangeClothes(Car->Pilot,(bStory || bFreeDuo) && !bStoryRehearsal && !FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))))
            {
                OutfitWarning=0.f;
                if (!Walker->ThirdPerson()) Walker->ToggleView();
            }
            else
            {
                OutfitWarning=3.f;
            }
        }
    }
    if (!bMap && !bBrake && IsValid(Walker) && IsValid(Companion) && Press(EKeys::Q) &&
        Walker->GetDistanceTo(Companion)<=PosadkaFollow::CallRange &&
        !Press(EKeys::F) && !Press(EKeys::Tab) && !Press(EKeys::R) && !Press(EKeys::PageDown))
    {
        ToggleCompanion();
    }
    if (!CylinderOwn && !bMap && !bBrake)
    {
        const bool Pressed=Press(EKeys::F);
        if (IsValid(Walker) && Walker==OnFoot && Companion==MateBefore && Car==ParkedBefore &&
            (Pressed || DoorBefore.Now!=PosadkaDoorway::Phase::Idle))
        {
            TickBoarding(DeltaSeconds,DoorBefore,Pressed);
        }
        else if (!Walker && !OnFoot && Car==ParkedBefore &&
            (Pressed || DoorBefore.Now==PosadkaDoorway::Phase::Unlatch) &&
            !EscapeOrder.Active() && !LineOrder.Active() &&
            !Press(EKeys::R) && !Press(EKeys::PageDown) && !Press(EKeys::Tab) && !Press(EKeys::F6) &&
            PosadkaDoorway::MayLeave(Car->bGrounded,Car->TyreState().Overturned,
                .036*Car->GetVelocity().Size(),Car->Drive.YawRate))
        {
            const bool Both=(bStory || bFreeDuo) && !(bChapters && ((Chapters.Book.Page>0 && Chapters.Book.Page<=8) ||
                PosadkaBeat::Injury(Chapters.Book.Page) || WardRun.Ready));
            TickDoorExit(DeltaSeconds,DoorBefore,Pressed,Both);
        }
    }
    if (Walker && PhoneTake.Active) HidePassenger();
    if (!Walker && Press(EKeys::L) && !Headlights.IsEmpty())
    {
        ManualBeams=!Headlights[0]->IsVisible();
        Lamps(ManualBeams.GetValue());
    }
    const FVector Position = Walker ? Walker->GetActorLocation() : Car->GetActorLocation();
    if (Press(EKeys::N)) { Weather.ToggleNight(); ManualBeams.Reset(); }
    else if (Press(EKeys::K)) { Weather.Next(); ManualBeams.Reset(); }
    if (Press(EKeys::B)) Weather.ToggleWet();
    else if (Press(EKeys::J)) Weather.ToggleRain();
    if (Weather.Tick(DeltaSeconds)) TimeOfDay();
    UpdateLenses();
    // При открытой карте TickChapters пропускается. Не проводить через
    // мастерскую и не ремонтировать временную машину при общем сбросе.
    if (CylinderOwn && Position.Z < -3000)
    {
        if (ReturnCylinder())
        {
            StopCylinderSound();
            CylinderRun={};
        }
        return;
    }
    if (CylinderOwn && Press(EKeys::F6)) return;
    if (!CylinderOwn && Press(EKeys::PageDown))
    {
        if (!TryReturn(true)) return;
        StartIndex = (StartIndex+1) % Data->GetArrayField(TEXT("starts")).Num();
        GoToStart();
    }
    else if (!CylinderOwn && (Press(EKeys::R) || Position.Z < -3000))
    {
        if (TryReturn(true)) { Car->Repair(); GoToStart(); }
    }
    else
    {
        Stream(Position, false);
        UpdateTraffic(DeltaSeconds);
    }
}

void APosadkaMode::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseLetterBox();
    StopBendSound();
    if (ChapterSignal.IsValid()) ChapterSignal->Stop();
    if (GateEcho.IsValid()) GateEcho->Stop();
    CloseSpotter();
    ClearSmokeWorld();
    bWestStream=false; // Во время выгрузки мира не возвращаем трафик и плитки ЦРБ.
    StopBulletin(false);
    ClearFairWorld();
    StopStarlet(false);
    ClearWest();
    ClearBankYard();
    StopLineSound();
    StopEscapeSound();
    StopBankYardSound();
    ClearConvoy();
    StopConvoySound();
    ClearRiver();
    if (IsValid(BoxSite)) BoxSite->Destroy();
    BoxSite=nullptr;
    // Мир уже разбирается. Не включать свет, управление и камеру заново.
    StopBeacon();
    ClearLostCar();
    if (Verse.Live()) StopVerse(false);
    if (FirstRoom || FirstEye) StopRecording(false);
    Starter={};
    StopRescue();
    StopFinaleAudio();
    StopKeysAudio();
    GarageAudio(-1);
    if (IsValid(PassAudio)) PassAudio->Silence();
    if (IsValid(Shower)) Shower->Destroy();
    if (Driver) Upscale.Init();
    Super::EndPlay(Reason);
}

void APosadkaMode::TickBoarding(float DeltaSeconds,PosadkaDoorway::Action Previous,bool Pressed)
{
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const bool Abort=Press(EKeys::R) || Press(EKeys::PageDown) || Press(EKeys::Tab) ||
        Press(EKeys::F6) || Press(EKeys::Q) || Press(EKeys::O) || Press(EKeys::E) ||
        Driver->IsInputKeyDown(EKeys::SpaceBar) || Driver->IsInputKeyDown(EKeys::W) ||
        Driver->IsInputKeyDown(EKeys::S) || Driver->IsInputKeyDown(EKeys::A) ||
        Driver->IsInputKeyDown(EKeys::D) || Driver->GetPawn()!=Walker ||
        Driver->GetViewTarget()!=Walker || !Walker->HoldsCar(Car);
    Boarding=Previous;
    const bool PartnerReady=!Abort && (!IsValid(Companion) || Companion->ReadyToBoard(Car));
    const bool Still=PartnerReady && Walker->ReadyToBoard(Car);
    const bool Clear=Still || (PartnerReady && Boarding.Now!=PosadkaDoorway::Phase::Approach &&
        (Pressed || Boarding.Waiting()) && Walker->CanReturn(Car));
    const unsigned Mask=Still && (Pressed || Previous.Now==PosadkaDoorway::Phase::Braking) ?
        DoorTargets(false,IsValid(Companion)):0;
    const bool bSillClear=Mask && SillClear(Mask);
    const bool LostPath=Previous.Through && !Abort && Still && !SillClear(Previous.Doors);
    if (Boarding.Step(DeltaSeconds,Pressed,Abort || LostPath,Clear,Still,Mask,bSillClear)) TryReturn(false);
}

bool APosadkaMode::FixedDoor(const PosadkaDoorway::Mark& Mark) const
{
    return IsValid(Car) && Car->Skin[Mark.Leaf()] && Mark.Fixed(Car->Bodies.Panels());
}

bool APosadkaMode::CanBoard() const
{
    return IsValid(Walker) && Walker->ReadyToBoard(Car) && (!IsValid(Companion) || Companion->ReadyToBoard(Car));
}

bool APosadkaMode::TryReturn(bool bForce)
{
    if (!Walker) return true;
    if (!bForce && IsValid(Companion) && !Companion->ReadyToBoard(Car)) return false;
    if (!Walker->Return(Car, Driver, bForce)) return false;
    if (IsValid(Companion)) Companion->Destroy();
    Companion=nullptr;
    Walker = nullptr;
    return true;
}

// Пуск с -PosadkaSmoke после запекания. Здесь уже используются реальные коллизии движка.
void APosadkaMode::CheckWeather()
{
    using PosadkaWeather::Phase;
    const auto Original=Weather;
    const auto Geometry=ActiveTiles;
    const auto Decor=DetailTiles;
    const auto Vegetation=TreeGroups;
    auto* Values=GetWorld()->GetParameterCollectionInstance(WeatherParams);
    const FVector Position=Car->GetActorLocation();
    for (const auto P : {Phase::Blue,Phase::Night,Phase::Dawn,Phase::Day})
    {
        const bool Wet=P==Phase::Blue || P==Phase::Night;
        Weather.Reset(P,Wet);
        TimeOfDay();
        UpdateLenses();
        UpdateStreet(Position);
        if (!Error.IsEmpty()) return;
        float Surface=0;
        int32 On=0;
        for (const auto* Cone : StreetLights) if (Cone->IsVisible()) ++On;
        const auto State=Weather.Read();
        const auto Metering=PosadkaWeather::Meter(State,false);
        if (!Grade->IsRegistered() || !Grade->bUnbound || !Sun->IsVisible() || !Sky->IsVisible() ||
            Grade->Settings.AutoExposureMinBrightness!=Metering.MinEV ||
            Grade->Settings.AutoExposureMaxBrightness!=Metering.MaxEV ||
            Grade->Settings.AutoExposureBias!=Metering.Bias)
        {
            Error=TEXT("Не применён профиль экспозиции улицы");
            return;
        }
        if (!Values || !Values->GetScalarParameterValue(TEXT("RoadWetness"),Surface) ||
            !FMath::IsNearlyEqual(Surface,float(State.Wet)) ||
            !Geometry.OrderIndependentCompareEqual(ActiveTiles) || !Decor.OrderIndependentCompareEqual(DetailTiles) ||
            !Vegetation.OrderIndependentCompareEqual(TreeGroups) ||
            !HeadLens || !RightLens || HeadLens==RightLens || !TailLens || !StreetGlass || bool(LensMask&1)!=State.Headlights ||
            (HeadLens->K2_GetScalarParameterValue(TEXT("Emission"))>0.f)!=(State.Headlights && Car->LampIntact(0)) ||
            (RightLens->K2_GetScalarParameterValue(TEXT("Emission"))>0.f)!=(State.Headlights && Car->LampIntact(1)) ||
            On>PosadkaWeather::StreetPool::Capacity || (On>0)!=(State.Lamps>0.) ||
            Headlights.Num()!=2 || Headlights[0]->IsVisible()!=State.Headlights ||
            Headlights[1]->IsVisible()!=State.Headlights)
        {
            Error=TEXT("Не пройдена проверка времени, света и покрытия улиц");
            return;
        }
    }
    Weather.Reset(Phase::Blue,true,true);
    TimeOfDay();
    Shower->UpdateRain(1.f/60.f,true);
    float Amount=0;
    if (!Shower->HasRain() || !Values || !Values->GetScalarParameterValue(TEXT("RainAmount"),Amount) || Amount<.99f)
        Error=TEXT("Нет ливня на улице");
    Shower->HideWeather();
    if (Shower->HasRain() || !Values || !Values->GetScalarParameterValue(TEXT("RainAmount"),Amount) || Amount!=0)
        Error=TEXT("Дождь не отключается в гараже");
    Weather=Original;
    TimeOfDay();
    UpdateLenses();
    UpdateStreet(Position);
}

void APosadkaMode::CheckWorld()
{
    // В упакованной игре эти данные читаются из UFS даже при запуске с -nosound.
    const auto CheckClips=[this](const auto& Names)
    {
        for (const char* Name : Names)
        {
            const FString Path = FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/fx") /
                FString::Printf(TEXT("%s.pcm"), UTF8_TO_TCHAR(Name));
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<64 || Bytes.Num()%2)
            {
                Error = FString::Printf(TEXT("Не удалось прочитать звук %s"), *Path);
                return false;
            }
        }
        return true;
    };
    const char* const Tyres[]={"wtyre"};
    if (!CheckClips(PosadkaDrive::Motor::Names) || !CheckClips(PosadkaSound::RoomTone::Names) || !CheckClips(Tyres)) return;
    CheckWeather();
    if (!Error.IsEmpty()) return;
    if (!LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_brands.t_brands")))
    {
        Error = TEXT("Отсутствует атлас эмблем мастерской");
        return;
    }
    auto* RimAtlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_rimcards.t_rimcards"));
    auto* RimMarks=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_rimmarks.t_rimmarks"));
    if (!RimAtlas || RimAtlas->GetSizeX()!=2048 || RimAtlas->GetSizeY()!=1024 ||
        !RimMarks || RimMarks->GetSizeX()!=1024 || RimMarks->GetSizeY()!=256)
    {
        Error = TEXT("Не загружены миниатюры колёсных дисков");
        return;
    }
    auto* StampCards=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_stamps.t_stamps"));
    if (!StampCards || StampCards->GetSizeX()!=2048 || StampCards->GetSizeY()!=1024 || Stickers.Stamps.size()<=5)
    {
        Error = TEXT("Не загружен каталог наклеек мастерской");
        return;
    }
    auto* TreeData=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_tree_cells.t_tree_cells"));
    if (!TreeData || TreeData->GetSizeX()!=1024 || TreeData->GetSizeY()!=512)
    {
        Error=TEXT("Отсутствует таблица размещения деревьев либо изменён её размер");
        return;
    }
    // В Smoke проверяем и владельца каждой группы, и обратную связь.
    // Сверка указателей при смене погоды сама по себе не ловит потерю регистрации.
    const auto CheckTrees=[this]()
    {
        if (!Error.IsEmpty()) return false;
        const auto& Tiles=Data->GetArrayField(TEXT("tiles"));
        int32 Registered=0;
        for (const auto& Pair:ActiveTiles)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Components;
            Pair.Value->GetComponents(Components);
            Registered+=Components.Num();
            const auto& Tile=Tiles[Pair.Key]->AsObject();
            const bool bNorth=Tile->GetStringField(TEXT("deco"))==TEXT("detail_96");
            for (const auto& Entry:Tile->GetArrayField(TEXT("foliage")))
            {
                const auto& Plants=Entry->AsObject();
                if (!Plants->GetBoolField(TEXT("trunk"))) continue;
                const FString TreeName=Plants->GetStringField(TEXT("mesh"));
                const int32 Kind=FCString::Atoi(*TreeName+7);
                const int32 Id=PosadkaForestRange::Key(Pair.Key,Kind);
                auto* Inst=TreeGroups.FindRef(Id);
                int32 Expected=0;
                bool bRequired=DetailTiles.Contains(Pair.Key);
                for (const auto& Item:Plants->GetArrayField(TEXT("instances")))
                {
                    FVector Root=ReadVector(Item->AsArray());
                    if (!PosadkaForest::Place(bNorth,Kind,Root.X,Root.Y,Root.Z)) continue;
                    ++Expected;
                    if (FVector::DistSquared2D(LastStream,Root)<=FMath::Square(39000.0)) bRequired=true;
                }
                if (!Inst && !bRequired) continue;
                if (!IsValid(Inst) || !Inst->IsRegistered() || !Components.Contains(Inst) ||
                    Inst->GetOwner()!=Pair.Value || !Inst->GetStaticMesh() ||
                    Inst->GetStaticMesh()!=FindModel(TreeName) || Inst->GetInstanceCount()!=Expected ||
                    Inst->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly ||
                    Inst->GetCollisionObjectType()!=ECC_WorldStatic)
                {
                    Error=FString::Printf(TEXT("Нарушена загрузка деревьев %d, %s"),Pair.Key,*TreeName);
                    return false;
                }
            }
        }
        if (Registered!=TreeGroups.Num())
        {
            Error=TEXT("Остались лишние компоненты деревьев или потеряна связь с плиткой");
            return false;
        }
        return true;
    };
    Stream(FVector(-143000.,-39000.,0.),true);
    if (!Error.IsEmpty()) return;
    if (!IsValid(Kubena) || !DetailTiles.Contains(PosadkaKubena::Tile))
    {
        Error=TEXT("Не загружены Кубена и дворы в центре плитки 73");
        return;
    }
    // Возврат на Набережную после выгрузки. В этой точке декор 73
    // недоступен даже при тёплом старте, а берег уже в 15 м от дороги.
    Stream(FVector(65000.,0.,0.),true);
    if (!Error.IsEmpty()) return;
    if (Kubena || DetailTiles.Contains(PosadkaKubena::Tile))
    {
        Error=TEXT("Кубена или дворы 73 остались загружены вдали от берега");
        return;
    }
    Stream(FVector(-157730.,21280.,0.),true);
    if (!Error.IsEmpty()) return;
    auto* RiverMesh=IsValid(Kubena) ? Kubena->FindComponentByClass<UStaticMeshComponent>() : nullptr;
    if (DetailTiles.Contains(PosadkaKubena::Tile) || !RiverMesh || !RiverMesh->IsRegistered() ||
        RiverMesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
        RiverMesh->GetNumMaterials()!=1 || !RiverMesh->GetMaterial(0) ||
        RiverMesh->GetMaterial(0)->GetFName()!=FName(TEXT("MI_Kubena")) ||
        !RiverMesh->GetStaticMesh() || RiverMesh->GetStaticMesh()!=FindModel(TEXT("kubena_73")) ||
        !RiverMesh->GetComponentLocation().Equals(FVector(-143000.,-39000.,0.),.1))
    {
        Error=TEXT("Кубена не загрузилась отдельно от дворов у Набережной");
        return;
    }
    const FVector ForestEye(-15000.,-65000.,45.); // 05_forest
    Stream(ForestEye,true);
    if (!CheckTrees()) return;
    if (Kubena || DetailTiles.Contains(PosadkaKubena::Tile))
    {
        Error=TEXT("Кубена или дворы 73 не выгружены при переходе в бор");
        return;
    }
    // Проверяем материал приготовленной плитки и шесть точек на обеих линиях ворот.
    {
        using namespace PosadkaPitch;
        const FVector PitchCentre(100.*X0,100.*Y0,0.);
        Stream(PitchCentre,true);
        if (!CheckTrees()) return;
        const auto* FieldMesh=FindModel(TEXT("city_66"));
        if (!FieldMesh || !ActiveTiles.Contains(66) || !DetailTiles.Contains(14) || !DetailTiles.Contains(66))
        {
            Error=TEXT("У стадиона не зарегистрированы поле или плитки ворот");
            return;
        }
        int32 PitchSlots=0;
        for (const auto& Slot:FieldMesh->GetStaticMaterials())
            if (Slot.MaterialInterface && Slot.MaterialInterface->GetFName()==FName(TEXT("MI_Pitch"))) ++PitchSlots;
        if (PitchSlots!=1)
        {
            Error=TEXT("Стадион. Проверьте назначение MI_Pitch после запекания");
            return;
        }
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaPitchGround),true,Car);
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        for (const double D : {-4800.,4800.})
            for (const double W : {-371.,0.,371.})
            {
                const double H=100.*(D<0. ? GroundLeft : GroundRight);
                const FVector Point=PitchCentre+FVector(D*LX-W*LY,D*LY+W*LX,H);
                FHitResult Hit;
                const bool bHit=GetWorld()->LineTraceSingleByObjectType(Hit,Point+FVector(0.,0.,55.),
                    Point-FVector(0.,0.,25.),Static,Params);
                const auto* Floor=bHit ? Cast<UStaticMeshComponent>(Hit.GetComponent()) : nullptr;
                if (!Floor || Floor->GetStaticMesh()!=FieldMesh || FMath::Abs(Hit.ImpactPoint.Z-H)>.3 ||
                    Hit.ImpactNormal.Z<.99)
                {
                    Error=FString::Printf(TEXT("Стадион. Нет опоры под воротами в %.0f, %.0f"),Point.X,Point.Y);
                    return;
                }
            }
    }
    // Молодёжная, конец дороги 151. Сначала опора на настоящей плитке,
    // затем объём кузова. Отсутствие коллизии всей улицы не означает успех.
    {
        const FVector End205(-157730.,-125080.,0.);
        const FVector Along=FVector(-1240.,830.,0.).GetSafeNormal();
        const FVector Across(Along.Y,-Along.X,0.);
        Stream(End205,true);
        if (!CheckTrees()) return;
        // Проверяем позиции на зарегистрированных экземплярах после стриминга.
        // Коллизия у елей есть только на стволе, проход коробки не видит хвою.
        const auto VerifySpruce=[this](const PosadkaNorthRoad::SpruceMove& MoveTree)
        {
            const auto* Asset=FindModel(MoveTree.Species==9 ? TEXT("nature_9") : TEXT("nature_10"));
            const FVector OldRoot(MoveTree.OldX,MoveTree.OldY,MoveTree.OldZ);
            const FVector NewRoot(MoveTree.NewX,MoveTree.NewY,MoveTree.NewZ);
            int32 Matches=0;
            for(const auto& Pair:ActiveTiles)
            {
                TInlineComponentArray<UInstancedStaticMeshComponent*> Components;
                Pair.Value->GetComponents(Components);
                for(auto* Instances:Components)
                {
                    if(!Asset || Instances->GetStaticMesh()!=Asset) continue;
                    for(int32 I=0;I<Instances->GetInstanceCount();++I)
                    {
                        FTransform Pose;
                        if(!Instances->GetInstanceTransform(I,Pose,true) || Pose.GetLocation().Equals(OldRoot,.1))
                        {
                            Error=TEXT("Молодёжная. Не удалось подтвердить перенос ели");
                            return;
                        }
                        if(Pose.GetLocation().Equals(NewRoot,.1)) ++Matches;
                    }
                }
            }
            if(Matches!=1)
            {
                Error=FString::Printf(TEXT("Молодёжная. На месте ели %.0f, %.0f найдено %d экземпляров"),
                    NewRoot.X,NewRoot.Y,Matches);
                return;
            }
        };
        for(const auto& MoveTree:PosadkaNorthRoad::Spruces)
        {
            VerifySpruce(MoveTree);
            if (!Error.IsEmpty()) return;
        }
        for(const auto& MoveTree:PosadkaNorthRoad::EdgeSpruces)
        {
            VerifySpruce(MoveTree);
            if (!Error.IsEmpty()) return;
        }
        // Первой идёт ель №86 у крыши в уже загруженной плитке detail_96.
        const auto& RoofTree=PosadkaTreePlacement::Roofs[0];
        VerifySpruce({RoofTree.Kind,RoofTree.X,RoofTree.Y,RoofTree.Z,RoofTree.ToX,RoofTree.ToY,RoofTree.ToZ});
        if (!Error.IsEmpty()) return;
        const auto* Pavement=FindModel(TEXT("city_96"));
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaMolodezhnaya),true,Car);
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        FHitResult Hit;
        for (const double Longitudinal : {-900.,-400.,-100.})
            for (const double Lateral : {-175.,0.,175.})
            {
                const FVector P=End205+Along*Longitudinal+Across*Lateral;
                const bool Found=GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0.,0.,200.),
                    P+FVector(0.,0.,90.),Static,Params);
                const auto* Floor=Found ? Cast<UStaticMeshComponent>(Hit.GetComponent()) : nullptr;
                if (!Pavement || !Floor || Floor->GetStaticMesh()!=Pavement ||
                    Hit.ImpactPoint.Z<120. || Hit.ImpactPoint.Z>145. || Hit.ImpactNormal.Z<.9)
                {
                    Error=FString::Printf(TEXT("Молодёжная, узел 205. Нет опоры в точке %.0f, %.0f"),P.X,P.Y);
                    return;
                }
            }
        const FVector Centre=End205+FVector(0.,0.,245.);
        const auto Box=FCollisionShape::MakeBox(FVector(200.,110.,85.));
        if (GetWorld()->SweepSingleByObjectType(Hit,Centre-Along*800.,Centre-Along*200.,
            Along.Rotation().Quaternion(),Static,Box,Params))
        {
            Error=FString::Printf(TEXT("Молодёжная, узел 205. Перекрыт проезд на %.0f см"),Hit.Distance);
            return;
        }
        // Восстановленный участок до узла 206. Проверяем три колеи и
        // непрерывный габарит на высоте от 1,6 до 3,3 м в координатах мира.
        const auto& Bend=PosadkaNorthRoad::Road;
        FVector Last=Centre;
        for (int32 N=0;N<=34;++N)
        {
            const auto Sample=Bend.At(Bend.Length*N/34.);
            const FVector Axis(100.*Sample.X,100.*Sample.Y,0.);
            const FVector Cross(Sample.DY,-Sample.DX,0.);
            for (const double Offset : {-160.,0.,160.})
            {
                const FVector P=Axis+Cross*Offset;
                const bool Found=GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0.,0.,200.),
                    P+FVector(0.,0.,70.),Static,Params);
                const auto* Floor=Found ? Cast<UStaticMeshComponent>(Hit.GetComponent()) : nullptr;
                if (!Floor || Floor->GetStaticMesh()!=Pavement ||
                    Hit.ImpactPoint.Z<98. || Hit.ImpactPoint.Z>139. || Hit.ImpactNormal.Z<.97)
                {
                    Error=FString::Printf(TEXT("Молодёжная, поворот. Нет опоры в точке %.0f, %.0f"),P.X,P.Y);
                    return;
                }
            }
            const FVector Current=Axis+FVector(0.,0.,245.);
            if (N && GetWorld()->SweepSingleByObjectType(Hit,Last,Current,
                (Current-Last).Rotation().Quaternion(),Static,Box,Params))
            {
                Error=FString::Printf(TEXT("Молодёжная, поворот. Перекрыт проезд на шаге %d"),N);
                return;
            }
            Last=Current;
        }
    }
    Stream(ForestEye,true);
    if (!CheckTrees()) return;
    // Вдоль каждого бывшего крыльца. От боковой грани коробки до
    // расчётной кромки дороги у центра проверки оставляем 25 см.
    for (const auto& Station:PosadkaPorchChecks::Checks)
    {
        const FVector P=FVector(Station.X,Station.Y,Station.Height)*100.;
        const FVector Along=FVector(Station.DX,Station.DY,0.).GetSafeNormal();
        Stream(P,true);
        if (!Error.IsEmpty()) return;
        const auto* Pavement=FindModel(FString::Printf(TEXT("city_%d"),Station.Tile));
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaPorches),true,Car);
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        FHitResult Hit;
        const bool Found=GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0.,0.,50.),
            P-FVector(0.,0.,50.),Static,Params);
        const auto* Floor=Found ? Cast<UStaticMeshComponent>(Hit.GetComponent()) : nullptr;
        if (!Pavement || !Floor || Floor->GetStaticMesh()!=Pavement ||
            FMath::Abs(Hit.ImpactPoint.Z-P.Z)>2. || Hit.ImpactNormal.Z<.9)
        {
            Error=FString::Printf(TEXT("Харовск. Не совпадает покрытие у дома B%d"),Station.Building);
            return;
        }
        const FVector Centre(P.X,P.Y,Station.Top*100.+100.);
        const auto Box=FCollisionShape::MakeBox(FVector(200.,110.,85.));
        if (GetWorld()->SweepSingleByObjectType(Hit,Centre-Along*200.,Centre+Along*200.,
            Along.Rotation().Quaternion(),Static,Box,Params))
        {
            Error=FString::Printf(TEXT("Харовск. Перекрыт проезд у дома B%d на %.0f см"),Station.Building,Hit.Distance);
            return;
        }
    }
    const auto& Starts = Data->GetArrayField(TEXT("starts"));
    for (int32 I = -1; I < Starts.Num(); ++I)
    {
        StartIndex = I;
        GoToStart();
        if (!CheckTrees()) return;
        if (Meadow->Population()<50 || Meadow->IsHidden())
        {
            Error=FString::Printf(TEXT("Нет придорожной растительности на старте %d"),I);
            return;
        }
        if (UpdateTraffic(1.f/30.f)<3)
        {
            Error=FString::Printf(TEXT("Нет машин на полосах у старта %d"),I);
            return;
        }
        if (I==-1)
        {
            // В LoadTraffic первые пять акторов соответствуют моделям 1…5.
            // Проверяем даже скрытые машины, не дожидаясь их появления на маршруте.
            TSet<UTexture2D*> Fields;
            for (int32 J=0;J<5;++J)
            {
                if (!Civilians.IsValidIndex(J) || !IsValid(Civilians[J]) ||
                    !Civilians[J]->TestDamage(Car->StockBody(J+1),Fields))
                {
                    Error=FString::Printf(TEXT("Машина потока %d не прошла проверку удара, оптики и сброса"),J+1);
                    return;
                }
            }
        }
        for (auto* Wheel : Car->Wheels)
        {
            const FVector P = Wheel->GetComponentLocation();
            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaSmoke), true, Car);
            if (!GetWorld()->LineTraceSingleByObjectType(Hit, P + FVector(0,0,15), P - FVector(0,0,65),
                    FCollisionObjectQueryParams(ECC_WorldStatic), Params) || Hit.ImpactNormal.Z < .6)
            {
                Error = FString::Printf(TEXT("Нет опоры на старте %d"), I);
                return;
            }
        }
    }
    // Проверяем передачу управления на реальном участке улицы. В этот же
    // тик у Character ещё нет контакта с полом, поэтому возврат принудительный.
    StartIndex=0;
    GoToStart();
    if (!Car->DriverVisible()) { Error=TEXT("Не загружены тело и поза водителя"); return; }
    Walker=APosadkaWalker::Leave(Car,Driver);
    if (!Walker || Car->DriverVisible() || !Walker->HasHero() || Walker->ThirdPerson() ||
        !Walker->ToggleView() || !Walker->ThirdPerson())
    {
        Error=TEXT("Не загружены секции Царёва или камера от плеча");
        return;
    }
    FMinimalViewInfo Third;
    Walker->CalcCamera(1.f/60.f,Third);
    if (Third.Location.ContainsNaN() || FVector::Dist(Third.Location,Walker->GetActorLocation())<50. ||
        !FMath::IsNearlyEqual(Third.FOV,75.f) ||
        !Walker->ToggleView() || Walker->ThirdPerson() || !Walker->ToggleView() ||
        !TryReturn(true) || Walker || !Car->DriverVisible())
    {
        Error=TEXT("Ошибка выхода из машины, камеры или позы Царёва");
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaStory")))
    {
        // Win64 smoke also runs with -nosound. Read from the mounted package
        // and check actual decoded stereo without requiring an audio device.
        LoadStoryMaster();
        int16 MusicCheck[1024]{};
        StoryMaster.OnTheBet(MusicCheck,512,9.54);
        int32 LeftPeak=0,RightPeak=0;
        for (int32 J=0;J<512;++J)
        {
            LeftPeak=FMath::Max(LeftPeak,FMath::Abs(int32(MusicCheck[2*J])));
            RightPeak=FMath::Max(RightPeak,FMath::Abs(int32(MusicCheck[2*J+1])));
        }
        if (LeftPeak<500 || RightPeak<500)
        {
            Error=TEXT("Не читается стереозапись YA TSAREV из PosadkaStory/Music");
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("POSADKA_STORY_MUSIC_OK left=%d right=%d"),LeftPeak,RightPeak);
        if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaPackage")) &&
            !PosadkaMountedStory::Check(GetWorld(),Error)) return;
        if (!CheckStoryPair())
        {
            Error=TEXT("Ошибка передачи управления между Царёвым и Утюгом");
            return;
        }
    }
    Workshop();
    if (!Error.IsEmpty()) return;
    if (UpdateTraffic(0)!=0) { Error=TEXT("Трафик остался в гараже"); return; }
    if (Car->DriverVisible()) { Error=TEXT("Водитель остался в гараже"); return; }
    constexpr int32 NumCars=PosadkaLineup::Count;
    for (int32 I = 0; I < NumCars; ++I)
    {
        SelectCar(I);
        if ((I == 0 ? !Fitted.FindRef(TEXT("boot")) || !Fitted.FindRef(TEXT("doorFL")) ||
             !Fitted.FindRef(TEXT("doorFR")) || !Fitted.FindRef(TEXT("doorRL")) || !Fitted.FindRef(TEXT("doorRR")) :
             Parts.Num()!=6 || FleetPanels.Num()!=APosadkaCar::PanelMeshes || Parts[1]->GetAttachParent()!=Car->SteeringColumn) ||
             GaugeNeedles.Num()!=(I==2 && Data->GetArrayField(TEXT("vehicles"))[I]->AsObject()->HasField(TEXT("localOverride")) ?
                 0 : PosadkaSamaraDials::Count(I)) ||
             !Error.IsEmpty()) { Error = TEXT("Неполная машина в гараже"); return; }
        const bool bExpectedLever=I==PosadkaLineup::Torp &&
            !Data->GetArrayField(TEXT("vehicles"))[I]->AsObject()->HasField(TEXT("localOverride"));
        auto* Lever=Car->BrakeLever;
        if (bExpectedLever!=(Lever!=nullptr))
        {
            Error=TEXT("Неверное крепление ручника. Повторите Prepare.ps1.");
            return;
        }
        if (Lever)
        {
            constexpr auto P=PosadkaBrakePose::Pivot;
            const FVector Anchor(P.X,P.Y,P.Z);
            Car->SetLeverAngle(.165f);
            const auto Raised=Lever->GetRelativeTransform();
            Car->SetLeverAngle(0);
            if (Lever->GetAttachParent()!=Car->Body || !Lever->IsRegistered() ||
                Lever->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                !Raised.TransformPosition(Anchor).Equals(Anchor,.001) ||
                Raised.TransformPosition(FVector(-45.5,-1,48.5)).Z<52. ||
                !Lever->GetRelativeTransform().Equals(FTransform::Identity,.001))
            {
                Error=TEXT("Ошибка хода рычага ручника ВАЗ-2114");
                return;
            }
        }
        // Проверка сериализации опор в редакторе и после cook. Отсутствующий
        // по каталогу бампер или открытый моторный отсек не имеют панели.
        for (auto* Panel:Car->Skin)
        {
            if (!Panel) continue;
            auto* Mesh=Panel->GetStaticMesh();
            const auto* DataSet=Mesh ? Cast<UPosadkaPanelData>(
                Mesh->GetAssetUserDataOfClass(UPosadkaPanelData::StaticClass())) : nullptr;
            if (!DataSet || DataSet->Samples.IsEmpty())
            {
                Error=FString::Printf(TEXT("Нет опор детали %s у машины %d. Повторите Prepare.ps1."),
                    *GetNameSafe(Mesh),I);
                return;
            }
        }
        if (!I) continue;
        const bool FactoryShell=I>=PosadkaLineup::Original ||
            !Data->GetArrayField(TEXT("vehicles"))[I]->AsObject()->HasField(TEXT("localOverride"));
        if (I==PosadkaLineup::Klassik && !FactoryShell &&
            (!Car->bImportedWheels || FleetWheels.Menu.FactoryHubs || FleetWheels.Menu.HasBodyKit()))
        {
            Error=TEXT("Внешняя 2106 получила детали серийного кузова");
            return;
        }
        if (PosadkaLineup::SamaraKit(I,FactoryShell))
        {
            auto& Menu=FleetWheels.Menu;
            if (!Menu.SamaraBody()) { Error=TEXT("Нет комплекта деталей кузова"); return; }
            if (Menu.PairedHeadlights()!=PosadkaSamara::Paired(I))
            {
                Error=TEXT("Не совпал каталог передней оптики");
                return;
            }
            if (Menu.SedanSpoiler()!=PosadkaSamara::HasSpoiler(I))
            {
                Error=TEXT("Не совпал каталог спойлеров седана");
                return;
            }
            if (Menu.SedanSpoiler())
            {
                const auto& Slot=PosadkaSamara::RearWing;
                const int32 Section=Menu.SectionOf(Slot.Id);
                if (Section<0) { Error=TEXT("Нет раздела спойлеров"); return; }
                auto* Lid=FleetPanels[Slot.Panel-1];
                for (const int32 StyleId:{1,2,0})
                {
                    Menu.Focus(Section);
                    Menu.Pick(StyleId);
                    for (const bool Compare:{false,true,false})
                    {
                        Menu.Comparing=Compare;
                        SyncStyle();
                        if (!Error.IsEmpty()) return;
                        const auto Key=PosadkaSamara::Asset(I,Slot.Panel,Compare ? Menu.Installed.at(Slot.Id) : StyleId);
                        if (!Lid || Lid!=FleetPanels[Slot.Panel-1] || Lid->GetAttachParent()!=Car->Body ||
                            Lid->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(Key.c_str())))
                        {
                            Error=TEXT("Не совпали крышка или крепление при примерке спойлера");
                            return;
                        }
                    }
                    Menu.Close();
                    SyncStyle();
                    if (!Error.IsEmpty()) return;
                }
            }
            if (Menu.PairedHeadlights())
            {
                const int32 Section=Menu.SectionOf("headlights");
                if (Section<0) { Error=TEXT("Нет раздела блок-фар"); return; }
                for (const int32 StyleId:{1,2,0})
                {
                    Menu.Focus(Section);
                    Menu.Pick(StyleId);
                    for (const bool Compare:{false,true,false})
                    {
                        Menu.Comparing=Compare;
                        SyncStyle();
                        if (!Error.IsEmpty()) return;
                        for (const auto& Slot:PosadkaSamara::Headlamps)
                        {
                            const int32 Wanted=Compare ? Menu.Installed.at(Slot.Id) : StyleId;
                            const auto Key=PosadkaSamara::Asset(I,Slot.Panel,Wanted);
                            auto* Piece=FleetPanels[Slot.Panel-1];
                            auto* Lens=Slot.Panel==5 ? HeadLens : RightLens;
                            if (!Piece || Piece->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(Key.c_str())) ||
                                !Lens || Lens->GetOuter()!=Piece || Lens->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f)
                            {
                                Error=TEXT("Не совпали блок-фары или их материалы при примерке");
                                return;
                            }
                        }
                    }
                    Menu.Close();
                    SyncStyle();
                    if (!Error.IsEmpty()) return;
                }
            }
            for (const int32 StyleId:{1,2,0})
            {
                Menu.Focus(Menu.BodyKitSection());
                Menu.Pick(StyleId);
                for (const bool Compare:{false,true,false})
                {
                    Menu.Comparing=Compare;
                    SyncStyle();
                    if (!Error.IsEmpty()) return;
                    if ((I==PosadkaLineup::Twelve || I==PosadkaLineup::Eleven || I==PosadkaLineup::Lanos) &&
                        (!HatchLens || HatchLens==TailLens ||
                        HatchLens->GetOuter()!=FleetPanels[13] || HatchLens->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f))
                    {
                        Error=TEXT("Не подключён стоп-сигнал пятой двери");
                        return;
                    }
                    const int32 BumperStyle=Menu.Visible().at("fbumper");
                    const bool Fogs=PosadkaSamara::HasFog(I,BumperStyle);
                    if (I==PosadkaLineup::Tico && (HatchLens || !TailLens || TailLens->GetOuter()!=Parts[0]))
                    {
                        Error=TEXT("Фонари Tico должны оставаться на кузове");
                        return;
                    }
                    if (bool(FogLens)!=Fogs || (FogLens && (FogLens->GetOuter()!=FleetPanels[1] ||
                        FogLens->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f)) ||
                        ((Fogs || !FogBeams.IsEmpty()) && FogBeams.Num()!=2) ||
                        FogBeams.ContainsByPredicate([](const USpotLightComponent* Beam){ return !Beam || Beam->IsVisible(); }))
                    {
                        Error=TEXT("Ошибка примерки противотуманных фар");
                        return;
                    }
                    if (Fogs)
                    {
                        const auto Fog=PosadkaSamara::FogPosition(I,BumperStyle);
                        const auto RGB=PosadkaSamara::FogColor(I,BumperStyle);
                        const FLinearColor ExpectedTint(RGB[0],RGB[1],RGB[2]);
                        for (int32 K=0;K<2;++K)
                            if (!FogBeams[K]->GetRelativeLocation().Equals(FVector(Fog.X,K ? Fog.Y : -Fog.Y,Fog.Z),.01) ||
                                !FogBeams[K]->GetLightColor().Equals(ExpectedTint,.01f))
                            {
                                Error=TEXT("Противотуманная фара не совпала с бампером");
                                return;
                            }
                    }
                    for (const auto& Slot:PosadkaSamara::Parts)
                    {
                        auto* Piece=FleetPanels[Slot.Panel-1];
                        const int32 Wanted=Compare ? Menu.Installed.at(Slot.Id) : StyleId;
                        const auto Key=PosadkaSamara::Asset(I,Slot.Panel,Wanted);
                        const FString Expected=FString(TEXT("SM_"))+UTF8_TO_TCHAR(Key.c_str());
                        if (!Piece || !Piece->GetStaticMesh() || Piece->GetStaticMesh()->GetFName()!=FName(*Expected))
                        {
                            Error=TEXT("Ошибка примерки обвеса");
                            return;
                        }
                    }
                }
                Menu.Close();
                SyncStyle();
            }
        }
        if (I==PosadkaNiva::Model)
        {
            auto& Menu=FleetWheels.Menu;
            Menu.Focus(Menu.SectionOf(PosadkaNiva::Id));
            Menu.Pick(1);
            for (const bool Compare:{false,true,false})
            {
                Menu.Comparing=Compare;
                SyncStyle();
                bool Valid=Error.IsEmpty() && bool(RackLens)==!Compare && RackBeam && !RackBeam->IsVisible();
                for (int32 K=0;Valid && K<2;++K)
                {
                    const auto Key=PosadkaNiva::Mirror(K);
                    const auto* Head=Car->MirrorHead[K];
                    Valid=Head && Head->GetAttachParent()==FleetPanels[9+K] &&
                          Head->GetStaticMesh() && Head->GetStaticMesh()==FindModel(UTF8_TO_TCHAR(Key.c_str()));
                }
                for (int32 K=0;Valid && K<=APosadkaCar::PanelMeshes;++K)
                {
                    const auto Name=PosadkaNiva::Asset(K,!Compare);
                    const FString Asset=FString(TEXT("SM_"))+UTF8_TO_TCHAR(Name.c_str());
                    const auto* Panel=K ? FleetPanels[K-1] : Parts[0];
                    Valid=Panel && Panel->GetStaticMesh() && Panel->GetStaticMesh()->GetFName()==FName(*Asset);
                }
                for (int32 K=0;Valid && K<4;++K)
                {
                    const auto* Tyre=Fitted.FindRef(FString(TEXT("tyre"))+FString::FromInt(K));
                    const auto TyreName=PosadkaNiva::TrailTyre(K);
                    Valid=Parts[K+2]->IsVisible()==Compare && (Compare ? !Tyre :
                        Tyre && Tyre->GetAttachParent()==Car->Wheels[K] && Tyre->IsVisible() &&
                        Tyre->GetStaticMesh()==FindModel(UTF8_TO_TCHAR(TyreName.c_str())));
                }
                if (Valid)
                {
                    Car->MirrorRig.Side[0].Fold=.2;
                    Car->SyncMirrors();
                    Valid=Car->NeedsRepair() && !Car->MirrorHead[0]->GetRelativeRotation().IsNearlyZero();
                    Car->Repair();
                    Valid=Valid && !Car->MirrorRig.Broken() && Car->MirrorHead[0]->GetRelativeTransform().Equals(FTransform::Identity);
                }
                // При сравнении возвращается заводской профиль. После каждой
                // замены проверяем разрыв, выбор профиля CPD и ремонт.
                if (Valid && (!Compare || !Car->bImportedWheels))
                    Valid=Car->TestTornWheel(0,!Compare) && Car->TestTornWheel(1,!Compare);
                if (!Valid)
                {
                    Error=TEXT("Ошибка примерки экспедиционного обвеса 21214");
                    return;
                }
            }
            Menu.Close();
            SyncStyle();
        }
        if (I==PosadkaLineup::Matiz)
        {
            auto& Menu=FleetWheels.Menu;
            const auto InitialParts=Menu.Installed;
            // Проверяем и обычный обвес с ресничками, и замену самих
            // ресничек на тёмных фарах с широкими крыльями.
            Menu.Installed.at("lashes")=3;
            Menu.Installed.at("headlight")=1;
            Menu.Installed.at("fbumper")=PosadkaMatiz::TurboFront;
            Menu.Installed.at("rbumper")=PosadkaMatiz::TurboRear;
            for (const char* Key:{"kit","roofRails","headlight","lashes","vinyl","fbumper","rbumper"})
            {
                Menu.Focus(Menu.SectionOf(Key));
                for (int N=0;N<int(Menu.Current().Options.size());++N)
                {
                    Menu.Pick(N);
                    for (bool Compare:{false,true})
                    {
                        Menu.Comparing=Compare;
                        SyncStyle();
                        if (!Error.IsEmpty()) return;
                        for (int K=0;K<4;++K)
                        {
                            const double ExpectedY=PosadkaLineup::Hub(K,Variant).Y+Menu.Lateral(K,false)
                                +(K%2 ? 1. : -1.)*Menu.Ride.Track(K>=2);
                            if (FMath::Abs(Car->Wheels[K]->GetRelativeLocation().Y-ExpectedY)>.01 ||
                                FMath::Abs(Car->Hubs[K]->GetRelativeLocation().Y-ExpectedY)>.01)
                            {
                                Error=TEXT("Ошибка вылета ступицы Matiz при сравнении обвеса");
                                return;
                            }
                        }
                        for (int K=0;K<PosadkaMatiz::PanelCount;++K)
                        {
                            const auto* Slot=PosadkaMatiz::ForPanel(K);
                            if (!Slot) continue;
                            const auto Name=PosadkaMatiz::InstalledAsset(K,Menu.Visible());
                            const auto* Panel=K ? FleetPanels[K-1] : Parts[0];
                            if (Panel->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(Name.c_str())) ||
                                Panel->GetAttachParent()!=Car->Body)
                            {
                                Error=TEXT("Ошибка крепления обвеса Matiz при сравнении");
                                return;
                            }
                        }
                    }
                    Menu.Comparing=false;
                }
            }
            Menu.Installed=InitialParts;
            Menu.Close();
            SyncStyle();
        }
        if (!CheckFleetRide())
        {
            Error=FString::Printf(TEXT("Ошибка выворота или сравнения посадки на машине %d"),I+1);
            return;
        }
        if (!CheckFleetWheels())
        {
            Error=FString::Printf(TEXT("Не прошла проверка замены колёс на машине %d"),I+1);
            return;
        }
        if (!CheckFleetFilms())
        {
            Error=FString::Printf(TEXT("Ошибка оклейки машины %d"),I+1);
            return;
        }
        if (!CheckFleetPaint())
        {
            Error=FString::Printf(TEXT("Кузов %d не прошёл проверку окраски, удара и ремонта"),I+1);
            return;
        }
        Workshop();
        const auto& Version=PosadkaLineup::Cars[I];
        if (Selection!=Version.Base || Variant!=I || Car->ModelIndex()!=Version.Base || Car->VersionIndex()!=I || !Car->IsActorTickEnabled() || Car->IsParked() ||
            !Car->DriverVisible() || !HeadLens || !RightLens || HeadLens==RightLens || !TailLens || !Car->GetActorLocation().Equals(Saved.GetLocation(),.01))
        {
            Error=FString::Printf(TEXT("Не удался выезд из мастерской на машине %d"),I+1);
            return;
        }
        const auto& Mounts=Data->GetArrayField(TEXT("vehicles"))[Version.Source]->AsObject()->GetArrayField(TEXT("wheels"));
        for (int32 K=0; K<4; ++K)
        {
            FVector Expected=ReadVector(Mounts[K]->AsObject()->GetArrayField(TEXT("position")));
            if (!Car->bImportedWheels && PosadkaLineup::CustomHubs(I))
            {
                const auto Hub=PosadkaLineup::Hub(K,I);
                Expected=FVector(Hub.X,Hub.Y,Hub.Z);
            }
            if (!Car->Wheels[K]->GetRelativeLocation().Equals(Expected,.01) || !Car->Hubs[K]->GetRelativeLocation().Equals(Expected,.01))
            {
                Error=TEXT("Ступицы не совпали с выбранным кузовом");
                return;
            }
        }
        Workshop();
        if (!Error.IsEmpty() || !Car->IsParked() || Car->DriverVisible() || Selection!=Version.Base || Variant!=I)
        {
            Error=TEXT("Ошибка возврата выбранной машины в гараж");
            return;
        }
    }
    SelectCar(0);
    Suspension.Open(Style);
    Suspension.Draft.Value={61,1,7,10,12,15};
    Suspension.Steer=1;
    Car->PreviewRide(Style,Suspension,0.,true);
    const FTransform LowBody=Car->Body->GetRelativeTransform();
    const FTransform Steered=Car->Wheels[1]->GetRelativeTransform();
    Car->SetParked(true);
    const FTransform Column=Car->SteeringColumn->GetRelativeTransform();
    const FVector Pivot(16,-36,89.5);
    if (!Fitted.Contains(TEXT("steering")) || Column.GetRotation().IsIdentity() ||
        !Column.TransformPosition(Pivot).Equals(Pivot,.001) ||
        LowBody.GetLocation().Z>=0 || Car->Ride.Drop>Car->Ride.Limit+.0001 ||
        Car->Ride.Left<=0 || Car->Ride.Right<=Car->Ride.Left ||
        !LowBody.Equals(Car->Body->GetRelativeTransform()) ||
        !Steered.Equals(Car->Wheels[1]->GetRelativeTransform()) ||
        !Steered.Equals(Car->Hubs[1]->GetRelativeTransform()))
    {
        Error=TEXT("Ошибка подвески при парковке с выворотом");
        return;
    }
    Suspension.Comparing=true;
    Car->PreviewRide(Style,Suspension,0.,true);
    if (Car->Ride.Applied!=Style.Ride) { Error=TEXT("Не вернулась исходная посадка"); return; }
    Suspension.Close(Style,false);
    Car->PreviewRide(Style,Suspension,0.,true);
    Performance.Open(Style);
    SyncStyle();
    if (!Error.IsEmpty()) return;
    Dyno.Load(Style,Car->Ride.Drop);
    Performance.Draft.Level.fill(3);
    Dyno.Refresh(Style,Performance.Draft);
    for (int32 K=0;K<10;++K) InspectEngine(.1f);
    auto* Cover=Fitted.FindRef(TEXT("hood"));
    const auto CheckModules=[this](int32 Air,int32 Boost,bool Visible)
    {
        const auto MountedOnBody=[this,Visible](const TCHAR* Key,const FString& Asset)
        {
            auto* Part=Fitted.FindRef(Key);
            return Part && Part->GetStaticMesh() && Part->GetStaticMesh()==FindModel(Asset) &&
                   Part->GetAttachParent()==Car->Body && Part->IsVisible()==Visible &&
                   Part->GetRelativeTransform().Equals(FTransform::Identity);
        };
        return Error.IsEmpty() && MountedOnBody(TEXT("motorAir"),FString::Printf(TEXT("mod_air_%d"),Air)) &&
               MountedOnBody(TEXT("motorBoost"),FString::Printf(TEXT("mod_boost_%d"),Boost));
    };
    if (!Cover || !Fitted.FindRef(TEXT("motorBay")) || Cover->GetRelativeRotation().Pitch<63. ||
        Dyno.After.Sprint>=Dyno.Before.Sprint || Dyno.After.Braking>=Dyno.Before.Braking ||
        !CheckModules(3,3,true))
    {
        Error=TEXT("Не пройдена проверка моторного отсека и стенда");
        return;
    }
    for (int32 L=0; L<4; ++L)
    {
        auto* Compressor=Fitted.FindRef(TEXT("motorBoost"));
        Performance.Draft.Level[0]=L;
        InspectEngine(0);
        if (!CheckModules(L,Performance.Draft.Level[4],true) || Compressor!=Fitted.FindRef(TEXT("motorBoost")))
        {
            Error=TEXT("Ошибка замены воздушного фильтра");
            return;
        }
        auto* Filter=Fitted.FindRef(TEXT("motorAir"));
        Performance.Draft.Level[4]=L;
        InspectEngine(0);
        if (!CheckModules(L,L,true) || Filter!=Fitted.FindRef(TEXT("motorAir")) || Cover!=Fitted.FindRef(TEXT("hood")))
        {
            Error=TEXT("Ошибка замены наддува");
            return;
        }
    }
    Performance.Comparing=true;
    InspectEngine(0);
    if (!CheckModules(0,0,true)) { Error=TEXT("Ошибка сравнения узлов мотора"); return; }
    Performance.Comparing=false;
    Performance.SetTab(1);
    for (int32 K=0;K<10;++K) InspectEngine(.1f);
    if (!CheckModules(3,3,false)) { Error=TEXT("Под закрытым капотом остались видимые узлы"); return; }
    Performance.SetTab(0);
    for (int32 K=0;K<10;++K) InspectEngine(.1f);
    Performance.Close(Style,false);
    InspectEngine(.05f);
    if (!CheckModules(0,0,true)) { Error=TEXT("Не вернулся исходный двигатель"); return; }
    for (int32 K=0;K<10;++K) InspectEngine(.1f);
    if (Fitted.Contains(TEXT("motorBay")) || Fitted.Contains(TEXT("motorAir")) ||
        Fitted.Contains(TEXT("motorBoost")) || !Cover->GetRelativeTransform().Equals(FTransform::Identity))
    {
        Error=TEXT("Капот не закрыт после отмены примерки");
        return;
    }
    if (!Car->TestDamage()) { Error=TEXT("Не пройдена проверка мягкого кузова"); return; }
    if (!Car->TestTornWheel(1)) { Error=TEXT("Ошибка разрыва или ремонта шины ВАЗ-2104"); return; }
    // Вариант «Без капота» использует ту же сборку после выхода из редактора.
    Style.Installed.at("hood")=6;
    SyncStyle();
    Performance.Open(Style);
    Performance.Draft.Level[0]=2;
    Performance.Draft.Level[4]=1;
    Performance.Close(Style,true);
    InspectEngine(0);
    if (Fitted.Contains(TEXT("motorBay")) || !CheckModules(2,1,true) || !Car->TestDamage())
    {
        Error=TEXT("Ошибка сборки и деформации двигателя без капота");
        return;
    }
    Style.Installed.at("hood")=0;
    Style.Performance={};
    SyncStyle();
    // Материал должен держать параметры эмали при перетаскивании ползунка
    // и полностью возвращаться к исходному при сравнении и отмене.
    OpenEnamel();
    if (!Enamel.Active) return;
    Enamel.Page().Sample(8);
    Enamel.Page().Coat(2);
    SyncStyle();
    auto* Bodywork=Fitted.FindRef(TEXT("base"));
    int32 PaintSlot=INDEX_NONE;
    if (Bodywork)
        for (int32 Slot=0;Slot<Bodywork->GetNumMaterials();++Slot)
        {
            auto* Mat=Bodywork->GetMaterial(Slot);
            if (Mat && Mat->GetMaterial() && Mat->GetMaterial()->GetFName()==FName(TEXT("M_CrashPaint")))
            {
                PaintSlot=Slot;
                break;
            }
        }
    auto* SampleMID=PaintSlot!=INDEX_NONE ? Cast<UMaterialInstanceDynamic>(Bodywork->GetMaterial(PaintSlot)) : nullptr;
    if (!SampleMID || !FMath::IsNearlyEqual(SampleMID->K2_GetScalarParameterValue(TEXT("PearlStrength")),1.f) ||
        !SampleMID->K2_GetVectorParameterValue(TEXT("PaintColor")).Equals(
        FLinearColor::FromSRGBColor(FColor(160,20,50)),.001f))
    {
        Error=TEXT("Не удалось нанести колер на кузов");
        return;
    }
    Enamel.Page().Set(3,64);
    SyncStyle();
    const auto Params=PosadkaLacquer::Parameters(Enamel.Page().Draft.Surface);
    const FName Keys[]={TEXT("Roughness"),TEXT("Metallic"),TEXT("ClearCoat"),TEXT("ClearCoatRoughness"),TEXT("FlakeStrength")};
    for (int32 K=0;K<5;++K)
        if (Bodywork->GetMaterial(PaintSlot)!=SampleMID ||
            !FMath::IsNearlyEqual(SampleMID->K2_GetScalarParameterValue(Keys[K]),float(Params[K]),.001f))
        {
            Error=TEXT("Не обновились параметры покрытия кузова");
            return;
        }
    Enamel.Compare(true);
    SyncStyle();
    if (AppliedMix!=Style.Lacquer || SampleMID==Bodywork->GetMaterial(PaintSlot))
    {
        Error=TEXT("Не удалось вернуть исходное покрытие кузова");
        return;
    }
    // У штамповки две независимо окрашиваемые секции на каждом из четырёх колёс.
    // Проверяем реальные материалы, в том числе возврат к экземплярам исходного меша.
    Enamel.Compare(false);
    const int32 Swatches[]={27,12,18,31}, Finishes[]={2,3,5,2};
    for (int32 I=0;I<4;++I)
    {
        Enamel.Select(I+1);
        Enamel.Page().Sample(Swatches[I]);
        Enamel.Page().Coat(Finishes[I]);
    }
    Enamel.Select(3);
    Enamel.Page().Set(5,0); // На задней основе без лака видна фактура штампованного металла.
    const auto CheckCoatings=[&](bool Preview)
    {
        if (!Error.IsEmpty() || !Bodywork->GetStaticMesh()) return false;
        auto* BodyMaterial=Bodywork->GetMaterial(PaintSlot);
        if (Preview)
        {
            auto* BodyMID=Cast<UMaterialInstanceDynamic>(BodyMaterial);
            if (!BodyMID || AppliedMix!=Enamel.Pages[0].Draft ||
                !BodyMID->K2_GetVectorParameterValue(TEXT("PaintColor")).Equals(
                    FLinearColor::FromSRGBColor(FColor(160,20,50)),.001f)) return false;
            for (int32 K=0;K<5;++K)
                if (!FMath::IsNearlyEqual(BodyMID->K2_GetScalarParameterValue(Keys[K]),float(Params[K]),.001f))
                    return false;
        }
        else if (AppliedMix!=Style.Lacquer || AppliedWheels!=Style.WheelLacquer ||
                 BodyMaterial!=Bodywork->GetStaticMesh()->GetMaterial(PaintSlot)) return false;
        for (int32 I=0;I<4;++I)
        {
            auto* Wheel=Fitted.FindRef(FString::Printf(TEXT("rims%d"),I));
            if (!Wheel || !Wheel->GetStaticMesh()) return false;
            int32 Found=0;
            for (int32 Slot=0;Slot<Wheel->GetNumMaterials();++Slot)
            {
                auto* Material=Wheel->GetMaterial(Slot);
                if (!Material || !Material->GetMaterial()) return false;
                const FName Type=Material->GetMaterial()->GetFName();
                const bool Lip=Type==FName(TEXT("M_RimLip"));
                const bool Face=Type==FName(TEXT("M_RimFace"));
                if (Face || Lip) Found|=Face ? 1 : 2;
                if (!Preview || (!Face && !Lip))
                {
                    if (Material!=Wheel->GetStaticMesh()->GetMaterial(Slot)) return false;
                    continue;
                }
                const int32 Zone=2*(I/2)+int32(Lip);
                const int32 RGB=PosadkaLacquer::Colors[Swatches[Zone]].RGB;
                const auto Tint=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
                auto Finish=PosadkaLacquer::Coats[Finishes[Zone]].Surface;
                if (Zone==2) Finish[2]=0;
                const auto Values=PosadkaLacquer::RimParameters(Finish,Lip,true);
                auto* RimMID=Cast<UMaterialInstanceDynamic>(Material);
                if (!RimMID || !RimMID->K2_GetVectorParameterValue(TEXT("RimColor")).Equals(Tint,.001f) ||
                    !FMath::IsNearlyEqual(RimMID->K2_GetScalarParameterValue(TEXT("PearlStrength")),
                                           float(PosadkaLacquer::PearlStrength(Finish)),.001f)) return false;
                for (int32 K=0;K<4;++K)
                    if (!FMath::IsNearlyEqual(RimMID->K2_GetScalarParameterValue(Keys[K]),float(Values[K]),.001f))
                        return false;
            }
            if (Found!=3) return false;
        }
        return true;
    };
    for (bool Preview : {true,false,true})
    {
        Enamel.Compare(!Preview);
        SyncStyle();
        if (!CheckCoatings(Preview))
        {
            if (Error.IsEmpty()) Error=Preview ? TEXT("Ошибка совместной окраски кузова и дисков") :
                                                TEXT("Не вернулись заводские материалы при сравнении");
            return;
        }
    }
    Enamel.Close();
    Rig.ShowCard(false);
    Rig.Look(ReturnView);
    SyncStyle();
    if (!CheckCoatings(false))
    {
        if (Error.IsEmpty()) Error=TEXT("После отмены осталась примерка покрытия кузова или дисков");
        return;
    }
    // Проверяем обе половины после каждой смены бампера, крыла или аксессуара.
    // Модели уже в координатах кузова, дополнительный сдвиг недопустим.
    const auto CheckMounts=[this](const char* Id)
    {
        const auto& Build=Style.Visible();
        const auto* Slot=Style.Find(Id);
        if (!Slot || !Build.contains(Id)) return false;
        const auto& Asset=PosadkaStyle::FittedMesh(Slot->Options[Build.at(Id)],Build);
        const FString Key(UTF8_TO_TCHAR(Id));
        auto* A=Fitted.FindRef(Key);
        auto* B=Fitted.FindRef(Key+TEXT("_b"));
        if (Asset.empty()) return !A && !B;
        const bool Mirrors=Key==TEXT("mirror"), Wings=Asset=="mod_mirror_3";
        const FString Name(UTF8_TO_TCHAR(Asset.c_str()));
        return A && B && A!=B &&
            A->GetStaticMesh()==FindModel(Name+TEXT("_a")) && B->GetStaticMesh()==FindModel(Name+TEXT("_b")) &&
            A->GetAttachParent()==Fitted.FindRef(Mirrors ? (Wings ? TEXT("wingL"):TEXT("doorFL")) : TEXT("fbumper")) &&
            B->GetAttachParent()==Fitted.FindRef(Mirrors ? (Wings ? TEXT("wingR"):TEXT("doorFR")) : TEXT("boot")) &&
            A->GetRelativeTransform().Equals(FTransform::Identity) && B->GetRelativeTransform().Equals(FTransform::Identity);
    };
    const auto CheckOptics=[this]()
    {
        const auto& Build=Style.Visible();
        const int32 HeadlightOption=Build.at("headlight");
        const FString Prefix=FString::Printf(TEXT("mod_headlight_%d"),HeadlightOption);
        const FString Names[]={HeadlightOption ? Prefix+TEXT("_a") : FString(TEXT("panel_saray_lampL")),
                               HeadlightOption ? Prefix+TEXT("_b") : FString(TEXT("panel_saray_lampR")),
                               HeadlightOption ? Prefix+TEXT("_grille") : FString(TEXT("panel_saray_grille"))};
        const TCHAR* const Labels[]={TEXT("headlight"),TEXT("lampR"),TEXT("grille")};
        if (!HeadLens || !RightLens || HeadLens==RightLens) return false;
        for (int32 I=0;I<3;++I)
        {
            const auto* Part=Fitted.FindRef(Labels[I]);
            if (!Part || Part->GetStaticMesh()!=FindModel(Names[I]) || Part->GetAttachParent()!=Car->Body ||
                !Part->GetRelativeTransform().Equals(FTransform::Identity)) return false;
            if (I==2) continue;
            auto* Lens=I ? RightLens : HeadLens;
            if (Lens->GetOuter()!=Part || Lens->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f) return false;
            const auto& Slots=Part->GetStaticMesh()->GetStaticMaterials();
            bool Bound=false;
            for (int32 J=0;J<Slots.Num();++J)
                if (Part->GetMaterial(J)==Lens)
                    Bound=Slots[J].MaterialSlotName==FName(*FString::Printf(TEXT("MI_3_%d"),J));
            if (!Bound) return false;
        }
        const auto* Bumper=Fitted.FindRef(TEXT("fbumper"));
        if (!Bumper || !Bumper->GetStaticMesh()) return false;
        const int32 FrontOption=Build.at("fbumper");
        bool HasAux=false;
        const auto& Slots=Bumper->GetStaticMesh()->GetStaticMaterials();
        for (int32 J=0;J<Slots.Num();++J)
        {
            if (Slots[J].MaterialSlotName!=FName(*FString::Printf(TEXT("MI_3_%d"),J))) continue;
            HasAux=true;
            auto* Aux=Cast<UMaterialInstanceDynamic>(Bumper->GetMaterial(J));
            if (!Aux || Aux==HeadLens || Aux==RightLens || Aux->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f)
                return false;
        }
        return HasAux==(FrontOption==1 || FrontOption==2 || FrontOption==6);
    };
    for (int32 I = 0; I < int32(Style.Slots.size()); ++I)
    {
        Style.Focus(I);
        for (int32 K = 0; K < int32(Style.Current().Options.size()); ++K)
        {
            Style.Pick(K);
            SyncStyle();
            if (!Error.IsEmpty()) return;
            const auto& Id=Style.Current().Id;
            if ((Id=="mirror" || Id=="hood" || Id=="fbumper" || Id=="plateBg" || Id=="plateFrame") &&
                (!CheckMounts("mirror") || !CheckMounts("plateBg") || !CheckMounts("plateFrame")))
            {
                Error=TEXT("Неверное крепление зеркал или номера. Повторите Prepare.ps1.");
                return;
            }
            if ((Id=="headlight" || Id=="fbumper" || Id=="hood") && !CheckOptics())
            {
                Error=TEXT("Раздельная оптика или огни бампера не подключены. Повторите Prepare.ps1.");
                return;
            }
            if (Style.Current().Id=="hood" && K==1)
            {
                // Проверяем и родителя материала после запекания, и привязку
                // к полю смятия. Старый M_CrashSurface тоже мог пройти проверку поля.
                bool HasCarbon=false;
                if (auto* HoodMesh=Fitted.FindRef(TEXT("hood")))
                    for (int32 N=0; N<HoodMesh->GetNumMaterials(); ++N)
                    {
                        auto* M=HoodMesh->GetMaterial(N);
                        if (M && M->GetMaterial() && M->GetMaterial()->GetFName()==FName(TEXT("M_CrashCarbon")))
                            HasCarbon=true;
                    }
                if (!HasCarbon || !Car->TestDamage())
                {
                    Error=TEXT("Карбоновый капот не подключён к материалу деформации");
                    return;
                }
                Style.Do(PosadkaStyle::Action::Magnify);
                Rig.Look(Style.View());
                LookAround(2.f);
                if (!Style.Magnified || Rig.Pose().Lens<=0)
                {
                    Error=TEXT("Не удалось приблизить камеру к капоту");
                    return;
                }
                Style.Do(PosadkaStyle::Action::Magnify);
            }
            Rig.Look(Style.View());
            LookAround(.1f);
            if (!Error.IsEmpty()) return;
        }
        if (Style.Current().Id=="headlight")
        {
            Style.Pick(0);
            SyncStyle();
            if (!Error.IsEmpty() || !CheckOptics())
            {
                Error=TEXT("После тюнинга не восстановлена штатная оптика");
                return;
            }
        }
    }
    // Тест в редакторе и упакованном клиенте сверяет настоящие текстуры
    // и значения экземпляров на кузове, включая возврат к исходной эмали.
    Style.Focus(Style.SectionOf("wrap"));
    for (int32 I=int32(Style.Current().Options.size())-1; I>=0; --I)
    {
        Style.Pick(I);
        if (I) Style.Do(PosadkaStyle::Action::Strength,65);
        if (I==1)
        {
            Style.Do(PosadkaStyle::Action::Zones);
            for (int32 Zone=1; Zone<5; ++Zone)
            {
                Style.Do(PosadkaStyle::Action::Inspect,Zone);
                const int Tests[]={10,6,5,9};
                Style.Do(PosadkaStyle::Action::PickOption,Tests[Zone-1]);
            }
            Style.Do(PosadkaStyle::Action::Zones);
            // Наклейка должна работать поверх пяти разных рисунков и без них.
            Stickers.Open();
            if (!Stickers.Write("Харовск",0,false,Ink.Type) || !Stickers.Write("ХАРОВСК 35",1,true,Ink.Type))
            {
                Error=TEXT("Не удалось нанести надпись");
                return;
            }
            Stickers.Do(PosadkaStickers::Action::Undo);
            UpdateStickers();
            if (!Error.IsEmpty()) return;
            Stickers.Do(PosadkaStickers::Action::Redo);
            if (!Stickers.Current() || Stickers.Current()->Text!="ХАРОВСК 35")
            {
                Error=TEXT("Не удалось вернуть надпись");
                return;
            }
            Stickers.Add(5);
            UpdateStickers();
            if (!Error.IsEmpty()) return;
            if (!StickerTexture || StickerTexture->GetSizeX()!=2048 || StickerTexture->GetSizeY()!=2048 ||
                StickerTexture->GetNumMips()!=5 || StickerTexture->SRGB || !StickerTexture->NeverStream ||
                StickerTexture->GetPixelFormat(0)!=PF_B8G8R8A8 || !bAppliedStickers)
            {
                Error=TEXT("Не создана текстура наклеек");
                return;
            }
            auto* BeforeMove=StickerTexture;
            Stickers.Do(PosadkaStickers::Action::MoveX,10);
            UpdateStickers();
            if (!Error.IsEmpty()) return;
            if (BeforeMove!=StickerTexture || Ink.Width<=0 || Ink.Height<=0 || (Ink.Width==2048 && Ink.Height==2048))
            {
                Error=TEXT("Ошибка частичного обновления наклейки");
                return;
            }
        }
        SyncStyle();
        if (!Error.IsEmpty()) return;
        const auto& Option=Style.Current().Options[I];
        const FString Id(UTF8_TO_TCHAR(Option.Thumb.c_str()));
        const FString Path=FString::Printf(TEXT("/Game/Posadka/Textures/%s.%s"),*Id,*Id);
        if (!LoadObject<UTexture2D>(nullptr,*Path)) { Error=TEXT("Нет миниатюры винила"); return; }
        int32 Painted=0;
        for (const auto& Pair : Fitted)
        {
            for (int32 N=0; N<Pair.Value->GetNumMaterials(); ++N)
            {
                auto* Mat=Pair.Value->GetMaterial(N);
                if (!Mat || !Mat->GetMaterial() || Mat->GetMaterial()->GetFName()!=FName(TEXT("M_CrashPaint"))) continue;
                ++Painted;
                auto* Instance=Cast<UMaterialInstanceDynamic>(Mat);
                const float Amount=Instance ? Instance->K2_GetScalarParameterValue(TEXT("WrapEnabled")) : 0.f;
                if (!FMath::IsNearlyEqual(Amount,I ? .65f : 0.f))
                {
                    Error=TEXT("Ошибка плотности винила");
                    return;
                }
                if (I<=1 && (!Instance || Instance->K2_GetTextureParameterValue(TEXT("StickerAtlas"))!=StickerTexture ||
                    !FMath::IsNearlyEqual(Instance->K2_GetScalarParameterValue(TEXT("StickerEnabled")),1.f)))
                {
                    Error=TEXT("Ошибка материала наклеек");
                    return;
                }
                if (!I) continue;
                const auto Expected=PosadkaStyle::Prints(Style.Visible());
                for (int32 Zone=0; Zone<5; ++Zone)
                {
                    auto* Texture=Instance->K2_GetTextureParameterValue(FName(PrintNames[Zone]));
                    const auto& Name=Style.Current().Options[Expected[Zone]].Atlas;
                    if (!Texture || Texture->GetName()!=UTF8_TO_TCHAR(Name.c_str()))
                    {
                        Error=TEXT("Ошибка материала винила");
                        return;
                    }
                }
            }
        }
        if (!Painted) { Error=TEXT("Нет поверхностей для винила"); return; }
    }
    Stickers.Close(false);
    UpdateStickers();
    if (!Error.IsEmpty()) return;
    if (bAppliedStickers || !Stickers.Visible().empty())
    {
        Error=TEXT("Не удалось отменить примерку наклейки");
        return;
    }
    for (const auto& Pair : Fitted)
    {
        for (int32 N=0; N<Pair.Value->GetNumMaterials(); ++N)
        {
            auto* Instance=Cast<UMaterialInstanceDynamic>(Pair.Value->GetMaterial(N));
            if (Instance && Instance->GetMaterial() && Instance->GetMaterial()->GetFName()==FName(TEXT("M_CrashPaint")) &&
                !FMath::IsNearlyZero(Instance->K2_GetScalarParameterValue(TEXT("StickerEnabled"))))
            {
                Error=TEXT("После отмены наклейки остались на кузове");
                return;
            }
        }
    }
    // Загружаем смешанную сборку и проверяем уже установленные компоненты UE.
    // Сначала геометрия, затем повторная окраска без замены меша.
    Style.Close();
    const auto Original = Style.Installed;
    const PosadkaStyle::Build Wheels = {{"rims",9},{"rims.rear",5},{"rimSize",1},{"rimSize.rear",3},
        {"rimFace",5},{"rimFace.rear",4},{"rimLip",1},{"rimLip.rear",2}};
    for (const auto& [Key, Value] : Wheels)
    {
        const auto* Slot = Style.Find(Key.substr(0,Key.find('.')));
        if (!Slot || Value>=int(Slot->Options.size())) { Error=TEXT("Неполный каталог колёс"); return; }
        Style.Installed[Key]=Value;
    }
    SyncStyle();
    if (!Error.IsEmpty()) return;
    for (int32 Pass=0; Pass<2; ++Pass)
    {
        if (Pass)
        {
            std::swap(Style.Installed.at("rimFace"),Style.Installed.at("rimFace.rear"));
            SyncStyle();
            if (!Error.IsEmpty()) return;
        }
        for (int32 K=0; K<4; ++K)
        {
            auto* Wheel=Fitted.FindRef(FString::Printf(TEXT("rims%d"),K));
            const auto& Name=Style.WheelMesh(*Style.Find("rims"),K);
            if (!Wheel || Wheel->GetAttachParent()!=Car->Wheels[K] ||
                Wheel->GetStaticMesh()!=FindModel(UTF8_TO_TCHAR(Name.c_str())))
            {
                Error=FString::Printf(TEXT("Неверная модель диска %d"),K);
                return;
            }
            int32 Zones=0;
            for (int32 I=0; I<Wheel->GetNumMaterials(); ++I)
            {
                auto* Paint=Cast<UMaterialInstanceDynamic>(Wheel->GetMaterial(I));
                if (!Paint || !Paint->GetMaterial()) continue;
                const FName Type=Paint->GetMaterial()->GetFName();
                const bool Face=Type==FName(TEXT("M_RimFace"));
                if (!Face && Type!=FName(TEXT("M_RimLip"))) continue;
                const auto& Shade=Style.WheelPart(*Style.Find(Face ? "rimFace" : "rimLip"),K).Color;
                const auto Expected=FLinearColor::FromSRGBColor(FColor::FromHex(UTF8_TO_TCHAR(Shade.c_str())));
                if (Paint->K2_GetVectorParameterValue(TEXT("RimColor")).Equals(Expected,.001f))
                    Zones|=Face ? 1 : 2;
            }
            if (Zones!=3) { Error=FString::Printf(TEXT("Ошибка окраски диска %d"),K); return; }
        }
    }
    Style.Installed=Original;
    Style.TogglePreset();
    SyncStyle();
    Workshop();
    if (Error.IsEmpty() && UpdateTraffic(1.f/30.f)<3) Error=TEXT("Трафик не вернулся на улицу");
}
