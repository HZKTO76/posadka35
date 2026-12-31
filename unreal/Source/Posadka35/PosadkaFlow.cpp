// Привязка дорожной симуляции к миру. Машины сохраняют слоты, меши и компоненты света при переезде.
#include "PosadkaMode.h"
#include "PosadkaConvoyTraffic.h"
#include "PosadkaTwoKeys.h"
#include "PosadkaTaxiSign.h"
#include "ProceduralMeshComponent.h"
#include "PosadkaCar.h"
#include "PosadkaCabin.h"
#include "PosadkaCivilCar.h"
#include "PosadkaCrossing.h"
#include "PosadkaWalker.h"
#include "PosadkaPassAudio.h"
#include "PosadkaNorthLanes.h"
#include "Dom/JsonValue.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

PosadkaTraffic::Pose* APosadkaMode::TrafficCar(APosadkaCivilCar* Civil)
{
    const int32 I=Civilians.IndexOfByKey(Civil);
    if (I==INDEX_NONE) return PatrolCar(Civil);
    if (!Traffic.Slots[I].Active()) return nullptr;
    return &Traffic.Slots[I].Car;
}

bool APosadkaMode::LoadTraffic()
{
    TArray<uint8> Bytes;
    const auto Path=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime/traffic.bin");
    const auto& Fleet=Data->GetArrayField(TEXT("vehicles"));
    if (Fleet.Num()<6 || !FFileHelper::LoadFileToArray(Bytes,*Path) ||
        !Traffic.Load(Bytes.GetData(),Bytes.Num()) || !PosadkaNorthLanes::Extend(Traffic)) return false;
    Crossing=GetWorld()->SpawnActor<APosadkaCrossing>();
    if (!Crossing || !Crossing->Ready()) return false;
    for (int32 I=0;I<PosadkaTraffic::Flow::Capacity;++I)
    {
        auto* Civil=GetWorld()->SpawnActor<APosadkaCivilCar>();
        if (!Civil || !Civil->Build(Fleet[PosadkaTraffic::Flow::Model(I)]->AsObject())) return false;
        Civil->Hide();
        Civilians.Add(Civil);
    }
    Traffic.Context=this;
    Traffic.Obstructed=[](void* Context,int I,const PosadkaTraffic::Pose& From,const PosadkaTraffic::Pose& To)
    {
        const auto* Mode=static_cast<APosadkaMode*>(Context);
        if (Mode->Roadblock.Barrier(From,To)) return true;
        const auto* Actor=Mode->Civilians[I];
        const auto& Box=PosadkaFleet::Cabin(From.Type);
        const double Z=Actor->GetActorLocation().Z+Box.CenterZ;
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaSlide),false,Actor);
        return Mode->GetWorld()->SweepSingleByObjectType(Hit,
            FVector(100.*From.X,100.*From.Y,Z),FVector(100.*To.X,100.*To.Y,Z),
            FQuat(FVector::UpVector,To.Heading),FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeBox(FVector(Box.Extent.X,Box.Extent.Y,Box.Extent.Z)),Query) &&
            Hit.ImpactNormal.Z<.65;
    };
    PassAudio=NewObject<UPosadkaPassAudio>(Car);
    PassAudio->SetupAttachment(Car->GetRootComponent());
    PassAudio->RegisterComponent();
    return true;
}

int32 APosadkaMode::UpdateTraffic(float Dt,bool Restart)
{
    if (bGarage)
    {
        UpdatePursuit(Dt,Restart);
        UpdateRoadblock(Dt,Restart);
        if (PassAudio) PassAudio->Silence();
        for (auto* Civil:Civilians) Civil->Hide();
        return 0;
    }
    const auto Obstacle=[](const AActor* Actor,bool Foot){
        const FVector Position=Actor->GetActorLocation()*.01;
        const FVector V=Actor->GetVelocity()*.01;
        return PosadkaTraffic::Occupant{Position.X,Position.Y,FMath::DegreesToRadians(Actor->GetActorRotation().Yaw),
            V.X,V.Y,Foot};
    };
    auto Player=Obstacle(Car,false);
    const auto& Dimensions=PosadkaLineup::Layout(Variant);
    Player.HalfLength=Dimensions.TrafficLength;
    Player.HalfWidth=Dimensions.TrafficWidth;
    const auto Pedestrian=Walker ? Obstacle(Walker,true) : PosadkaTraffic::Occupant{};
    const auto SkyState=Weather.Read();
    // Поток обновляется раньше ДПС. На этом шаге учитываем все оставшиеся
    // на дороге экипажи, включая отозванные и разбитые.
    std::array<PosadkaTraffic::Occupant,PosadkaPursuit::Chase::Capacity+2> Bodies{};
    std::size_t Count=0;
    const bool bStation=bStory && Story.Place==PosadkaStory::Stop::Station &&
        Variant==PosadkaLineup::Torp && !Pursuit.Stars && !Car->TyreState().Overturned;
    if (bStation && !StationPickup.Bound)
    {
        const auto* Point=StoryPoints.Find(UTF8_TO_TCHAR(PosadkaStory::PointId(PosadkaStory::Stop::Station)));
        if (Point) StationPickup.Bind(Traffic,.01*Point->X,.01*Point->Y);
    }
    StationPickup.Reserve(Traffic,Player,bStation,Restart);
    if (Restart) Traffic.Reset(Player);
    else for (const auto& Unit:Pursuit.Units)
        if (Unit.Active()) Bodies[Count++]=PosadkaTraffic::Body(Unit.Car);
    if (IsValid(Companion)) Bodies[Count++]=Obstacle(Companion,true);
    if (IsValid(SoundVan))
        Bodies[Count++]=PosadkaConvoy::Cab(Convoy.At,Convoy.Speed);
    StationPickup.Dispatch(Traffic,Player,Walker ? &Pedestrian : nullptr,{Bodies.data(),Count});
    Traffic.Advance(Dt,Player,Walker ? &Pedestrian : nullptr,SkyState.Wet,{Bodies.data(),Count});
    UpdatePursuit(Dt,Restart);
    UpdateRoadblock(Dt,Restart);
    Crossing->Update(Traffic.Seconds);
    int32 Visible=0;
    for (int32 I=0;I<Civilians.Num();++I)
    {
        auto& A=Traffic.Slots[I];
        if ((!A.Active() || !A.Car.Wreck) && Civilians[I]->IsDamaged()) Civilians[I]->ClearDamage();
        if (!A.Active()) Civilians[I]->Hide();
        else if (Civilians[I]->Place(A.Car,SkyState.Headlights,Dt)) ++Visible;
        // При отсутствии опоры оставляем место свободным до следующего пополнения.
        else A={};
        // После кадра отпускаем водителя, шашка остаётся до естественной
        // разгрузки машины. Не переодеваем обычный трафик перед игроком.
        auto* Civil=Civilians[I];
        if (A.Taxi() && !Civil->TaxiSign)
            Civil->TaxiSign=PosadkaStory::MakeTaxiSign(Civil->Body);
        if (Civil->TaxiSign) Civil->TaxiSign->SetVisibility(A.Taxi() && !A.Car.Wreck);
    }
    PassAudio->Update(Traffic,Walker ? Pedestrian : Player,Driver,float(SkyState.Wet),Restart);
    return Visible;
}
