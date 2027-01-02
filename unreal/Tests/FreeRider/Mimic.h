// Real story, hand transforms, mode tick and passenger logic. UE services,
// actor lifetimes and the input already consumed by TickSession are simulated.
#pragma once
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include "PosadkaExpression.h"
#include "PosadkaFreeRider.h"
#include "PosadkaHandset.h"
#include "PosadkaLineup.h"
#include "PosadkaStory.h"

using int32=int;
constexpr int32 INDEX_NONE=-1;
struct FVector { double X,Y,Z; };
struct FRotator { double Pitch,Yaw,Roll; };
struct Object { bool Alive=true; };
bool IsValid(const Object* O) {return O && O->Alive;}

class APosadkaCar;
class USceneComponent : public Object
{
public:
    APosadkaCar* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    bool Visible=true;
    APosadkaCar* GetOwner() const {return Owner;}
    bool IsVisible() const {return Visible;}
    void SetVisibility(bool V,bool=false){Visible=V;}
    void SetupAttachment(USceneComponent* P){Parent=P;}
    void DestroyComponent(){Visible=false; Alive=false;}
};
class UProceduralMeshComponent : public USceneComponent
{
public:
    FVector Pos{};
    FRotator Rot{};
    void SetRelativeLocationAndRotation(FVector P,FRotator R){Pos=P; Rot=R;}
};
class UPosadkaHero : public USceneComponent
{
public:
    bool Utug=false,Seated=false,Registered=false,Fail=false;
    int Photos=0;
    float Time=0.f;
    PosadkaPassenger::Frame Hands{};
    PosadkaFace::Cue Face{};
    bool HasRole(bool U) const {return U==Utug;}
    void SeatPassenger(bool U){assert(!Registered); Utug=U; Seated=true;}
    void RegisterComponent(){assert(Seated && Parent); Registered=true;}
    bool Photograph(bool U,const PosadkaPassenger::Frame& Frame,float Seconds,const PosadkaFace::Cue* Cue)
    {
        assert(Registered && Seated && U==Frame.Utug && Cue && std::isfinite(Seconds));
        ++Photos;
        if (Fail) return false;
        Utug=U;
        Hands=Frame;
        Time=Seconds;
        Face=*Cue;
        return true;
    }
};

class APosadkaCar : public Object
{
public:
    UPosadkaHero Lead,Riders[4],*Pilot=&Lead;
    USceneComponent Shell,*Body=&Shell;
    UProceduralMeshComponent Phones[4];
    int People=0,Requests=0,Devices=0;
    bool Parked=false,FailPhone=false;
    APosadkaCar(){Shell.Owner=Lead.Owner=this;}
    bool IsParked() const {return Parked;}
    struct
    {
        bool Active=false;
        bool Reflex() const {return Active;}
        void Blend(PosadkaFace::Cue& Face,bool Passenger,bool Utug) const
        {
            assert(Passenger);
            if (Active) Face.Tension=Utug ? .55f:.75f;
        }
    } RoadFace;
};
template<class T> T* NewObject(APosadkaCar* Car)
{
    assert(Car->People<4);
    auto* Obj=&Car->Riders[Car->People++];
    Obj->Owner=Car;
    return Obj;
}
UProceduralMeshComponent* PosadkaStory::MakeHandset(USceneComponent* Parent)
{
    auto* Car=Parent->GetOwner();
    ++Car->Requests;
    if (Car->FailPhone) return nullptr;
    assert(Car->Devices<4);
    auto* Device=&Car->Phones[Car->Devices++];
    Device->Owner=Car;
    Device->Parent=Parent;
    Device->Visible=false;
    return Device;
}

struct APlayerController : Object
{
    APosadkaCar* Pawn=nullptr;
    APosadkaCar* GetPawn() const {return Pawn;}
};
struct GameMode {void Tick(float){}};
class APosadkaMode : public GameMode
{
public:
    using Super=GameMode;
    APosadkaCar* Car=nullptr;
    APlayerController PC,*Driver=&PC;
    Object Foot,*Walker=nullptr;
    int Variant=PosadkaLineup::Torp;
    bool bFreeDuo=true,bStory=false,bChapters=false,bGarage=false,bMap=false,bTakingShots=false,bLeadPending=false;
    struct {bool Empty=true; bool IsEmpty()const{return Empty;}} Error;
    PosadkaStory::Campaign Story;
    UPosadkaHero* Passenger=nullptr;
    UProceduralMeshComponent* HandsetMesh=nullptr;
    int32 FreeRiderRole=INDEX_NONE;
    double FreeRiderSeconds=0.,FreeRiderIdle=0.;
    enum Action {None,Leave,Return,Swap,Refuse} Next=None;
    void Tick(float);
    void TickFreeRider(float);
    void UpdateDoorPanels(float){}
    void TickSession(float)
    {
        if (Next==Leave || Next==Return)
        {
            Car->Parked=Next==Leave;
            Walker=Car->Parked ? &Foot:nullptr;
            PC.Pawn=Walker ? nullptr:Car;
        }
        if (Next==Swap || Next==Refuse)
        {
            const bool Changed=Story.Transfer(0.,true,true,[&]()
            {
                if (Next==Refuse) return false;
                Car->Pilot->Utug=!Car->Pilot->Utug;
                return true;
            });
            assert(Changed==(Next==Swap));
        }
        Next=None;
    }
};
