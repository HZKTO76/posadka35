// №61. Реальные RentCylinder и ReturnCylinder, контроллер и акторы UE заменены.
// Перед сборкой sed '/^#include/d' Source/Posadka35/PosadkaCylinderCar.cpp > "$w/CylinderCar.inl".
#include "PosadkaLineup.h"
#include "PosadkaStyle.h"
#include "PosadkaFleetWheels.h"
#include "PosadkaFleetPaint.h"
#include "PosadkaFleetRide.h"
#include "PosadkaFilmLibrary.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace PosadkaStory { enum class Hero {Tsarev,Utyug}; }
#define UE_LOG(...) ((void)0)
template<class T> bool IsValid(const T* Object){return Object!=nullptr;}
template<class T> struct TSharedPtr : std::shared_ptr<T>
{
    using std::shared_ptr<T>::shared_ptr;
    void Reset(){this->reset();}
};
template<class T> auto MakeShared(){return TSharedPtr<T>(new T);}
struct FString : std::string
{
    using std::string::string;
    bool IsEmpty() const {return empty();}
    void Reset(){clear();}
};
struct FTransform
{
    static const FTransform Identity;
    double X=0.,Y=0.,Z=0.,Yaw=0.;
    bool Equals(const FTransform& T) const {return X==T.X && Y==T.Y && Z==T.Z && Yaw==T.Yaw;}
};
const FTransform FTransform::Identity{};
struct FRotator {int Yaw=0;};

enum class Fault { None, Spawn, Grid, Arch, Role, Outfit, Transform, Build, Possess, Return };
struct Audio
{
    bool Paused=false;
    bool IsPlaying() const {return true;}
    void SetPaused(bool B){Paused=B;}
};
struct Actor
{
    bool Partner=false,CanChange=true;
    int Costume=2;
    bool HasRole(bool B) const {return B==Partner;}
    bool SetPartner(bool B){Partner=B;return CanChange;}
    int OutfitName() const {return Costume;}
};
struct APosadkaCar
{
    Fault Failure=Fault::None;
    int Version=PosadkaLineup::Torp;
    Audio Engine;
    Audio* MotorAudio=&Engine;
    Actor Hero;
    Actor* Pilot=&Hero;
    FTransform Position{1073.,2176.,34.,21.};
    bool Tick=true,Hidden=false,Collision=true,Destroyed=false,Parked=false;
    float Wet=0.f;
    std::array<float,4> Pressure{1.f,.3f,0.f,.8f};
    int MissingWheel=2;
    bool LoadBody() const {return Failure!=Fault::Grid;}
    bool LoadSuspension() const {return Failure!=Fault::Arch;}
    bool IsHidden() const {return Hidden;}
    void SetActorHiddenInGame(bool B){Hidden=B;}
    bool IsActorTickEnabled() const {return Tick;}
    void SetActorTickEnabled(bool B){Tick=B;}
    bool GetActorEnableCollision() const {return Collision;}
    void SetActorEnableCollision(bool B){Collision=B;}
    bool SetActorTransform(FTransform T){Position=T;return Failure!=Fault::Transform;}
    FTransform GetActorTransform() const {return Position;}
    FTransform GetActorLocation() const {return Position;}
    void SetRoadWetness(float V){Wet=V;}
    void SetParked(bool B){assert(Version==PosadkaLineup::Troyka);Parked=B;}
    int VersionIndex() const {return Version;}
    void Destroy(){assert(!Destroyed);Destroyed=true;}
};
struct Controller
{
    bool Refuse=false;
    APosadkaCar* Pawn=nullptr;
    APosadkaCar* Camera=nullptr;
    FRotator View{57};
    bool HasAuthority() const {return true;}
    void Possess(APosadkaCar* Target)
    {
        if (Refuse){Refuse=false;Pawn=nullptr;return;}
        Pawn=Target;
        Pawn->Position.Yaw=186.;
        View={};
    }
    APosadkaCar* GetPawn() const {return Pawn;}
    FRotator GetControlRotation() const {return View;}
    void SetControlRotation(FRotator R){View=R;}
    void SetViewTarget(APosadkaCar* Target){Camera=Target;}
};
struct World
{
    Fault Failure=Fault::None;
    APosadkaCar Rental;
    int Spawns=0;
    template<class T> T* SpawnActor()
    {
        ++Spawns;
        if (Failure==Fault::Spawn) return nullptr;
        Rental.Destroyed=false;
        Rental.Failure=Failure;
        Rental.Hero.CanChange=Failure!=Fault::Role;
        Rental.Hero.Costume=Failure==Fault::Outfit ? 99:2;
        return &Rental;
    }
};
struct FPosadkaCylinderCar;
struct APosadkaMode
{
    bool bChapters=true,bGarage=false,Walker=false;
    struct {struct {int Page=61;} Book;} Chapters;
    struct {PosadkaStory::Hero Lead=PosadkaStory::Hero::Tsarev;} Story;
    struct {int Stars=0;} Pursuit;
    struct {float Wet=.7f; bool Headlights=true; auto Read() const {return *this;}} Weather;
    FString Error;
    APosadkaCar Own;
    APosadkaCar* Car=&Own;
    APosadkaCar* CylinderOwn=nullptr;
    TSharedPtr<FPosadkaCylinderCar> CylinderState;
    World Scene;
    Controller Player{false,&Own,&Own};
    Controller* Driver=&Player;
    int Selection=3,Variant=3,Model=3;
    int Rig=7,Hood=2,Mounted=4;
    PosadkaFilms::Library Films;
    PosadkaStickers::Editor Stickers;
    PosadkaStyle::FleetWheels FleetWheels;
    PosadkaStance::FleetRide FleetRide;
    PosadkaLacquer::FleetPaint FleetPaint;
    bool bFleetValid=true,bWheelsValid=true,bAppliedStickers=true;
    std::vector<int> Parts{2,3,4},FleetPanels{7},Fitted{15},GaugeNeedles{9},Headlights{10,11};
    int HeadLens=1,RightLens=2,TailLens=3,HatchLens=4,RackLens=5,RackBeam=6,FogLens=7;
    int FogBeams=8,BrakeReflections=9,LensMask=10;
    int AppliedFace[2]{3,4},AppliedLip[2]{9,2};
    bool AppliedStamped[2]{false,true};
    PosadkaLacquer::Mix AppliedBody;
    PosadkaStyle::FleetWheels::Paint AppliedWheels;
    struct Manual {std::optional<bool> On; bool Get(bool B) const {return On.value_or(B);}} ManualBeams{false};
    int Streams=0,Traffic=0;
    bool On=false;
    bool CanPassKey() const {return !Pursuit.Stars && Driver->GetPawn()==Car && Driver->Camera==Car;}
    World* GetWorld(){return &Scene;}
    void InstallHeadlights(){assert(Headlights.empty());Headlights={23,24};}
    void Lamps(bool B){On=B;}
    void SelectCar(int Version)
    {
        assert(Car!=&Own && CylinderOwn==&Own && Version==PosadkaLineup::Troyka);
        assert(Parts.empty() && FleetPanels.empty() && Fitted.empty() && GaugeNeedles.empty());
        assert(!bAppliedStickers && !bWheelsValid && !bFleetValid && LensMask==0);
        assert(Films.Model==0 && FleetPaint.Saved[3].Tint<0 && FleetRide.Saved[3].Value[0]!=61);
        Car->Version=Variant=Model=Version;Selection=PosadkaLineup::Cars[Version].Base;
        Car->Pressure.fill(1.f);Car->MissingWheel=-1;
        FleetPaint.Saved[1].Tint=0xaacc00;
        AppliedFace[0]=11;HeadLens=24;
        Parts={12,13,14};Films.Model=Version;
        if (Scene.Failure==Fault::Build) Error.push_back('!');
        if (Scene.Failure==Fault::Possess) Driver->Refuse=true;
    }
    void UpdateLenses(){assert(Car==&Own && !On);}
    void Stream(FTransform Where,bool Force){assert(Force && Where.Equals(Own.Position));++Streams;}
    void UpdateTraffic(float Dt){assert(Dt==0.f);++Traffic;}
    int DoorResets=0;
    void ResetDoorPanels(){assert(Car==&Own && !CylinderOwn && !CylinderState); ++DoorResets;}
    bool RentCylinder();
    bool ReturnCylinder();
};

#include "CylinderCar.inl"

void Trial(Fault Failure)
{
    APosadkaMode M;
    M.Scene.Failure=Failure;
    M.FleetPaint.Saved[3].Tint=0x11aa22;
    M.FleetRide.Saved[3].Value[0]=61;
    M.Films.Model=3;
    const auto Park=M.Own.Position;
    const auto Tyres=M.Own.Pressure;
    const bool Ride=Failure==Fault::None || Failure==Fault::Return;
    assert(M.RentCylinder()==Ride);
    if (Ride)
    {
        assert(M.CylinderOwn==&M.Own && M.Car==&M.Scene.Rental && M.Driver->Camera==M.Car);
        assert(M.Selection==1 && M.Variant==21 && M.Car->VersionIndex()==21);
        assert(M.Own.Hidden && !M.Own.Tick && !M.Own.Collision && M.Own.Engine.Paused);
        assert(!M.Car->Hidden && M.Car->Tick && M.On && M.Car->Wet==.7f);
        assert(!M.RentCylinder() && M.Scene.Spawns==1);
        M.Car->Position.X+=25000.;M.Car->Pressure.fill(0.f);M.Weather.Wet=.04f;
        M.Pursuit.Stars=2;
        assert(!M.ReturnCylinder());
        M.Pursuit.Stars=0;
        if (Failure==Fault::Return)
        {
            M.Driver->Refuse=true;M.Driver->View.Yaw=17;M.Car->Position.Yaw=91.;
            assert(!M.ReturnCylinder());
            assert(M.CylinderOwn==&M.Own && M.Car==&M.Scene.Rental && !M.Car->Destroyed);
            assert(M.Driver->Pawn==M.Car && M.Driver->Camera==M.Car);
            assert(M.Driver->View.Yaw==17 && M.Car->Position.Yaw==91.);
        }
        assert(M.ReturnCylinder() && M.Own.Wet==.04f && M.Streams==1 && M.Traffic==1);
    }
    assert(M.ReturnCylinder() && M.Error.IsEmpty());
    assert(!M.CylinderState && !M.CylinderOwn && M.Car==&M.Own && M.Driver->Pawn==M.Car);
    assert(M.Driver->Camera==M.Car && M.Driver->View.Yaw==57 && M.Own.Position.Equals(Park));
    assert(!M.Own.Hidden && M.Own.Tick && M.Own.Collision && !M.Own.Engine.Paused);
    assert(M.Own.MissingWheel==2 && M.Own.Pressure==Tyres && !M.Own.Destroyed);
    assert(M.Variant==3 && M.Selection==3 && M.Films.Model==3 && M.AppliedFace[0]==3);
    assert(M.Parts==std::vector<int>({2,3,4}) && M.Fitted.front()==15 && M.GaugeNeedles.front()==9);
    assert(M.Headlights.front()==10 && M.HeadLens==1 && M.AppliedStamped[1] && M.bAppliedStickers);
    assert(M.FleetPaint.Saved[3].Tint==0x11aa22 && M.FleetPaint.Saved[1].Tint<0 &&
        M.FleetRide.Saved[3].Value[0]==61 && M.bFleetValid && M.bWheelsValid);
    assert(M.Scene.Rental.Destroyed==(Failure!=Fault::Spawn));
    assert(M.Streams==int(Ride));
}
void GuardAndRecovery()
{
    APosadkaMode M;
    M.Chapters.Book.Page=60;
    assert(!M.RentCylinder());
    M.Chapters.Book.Page=61;M.bChapters=false;
    assert(!M.RentCylinder());
    M.bChapters=true;M.Walker=true;
    assert(!M.RentCylinder());
    M.Walker=false;M.Story.Lead=PosadkaStory::Hero::Utyug;
    assert(!M.RentCylinder());
    M.Story.Lead=PosadkaStory::Hero::Tsarev;M.Own.Hero.Partner=true;
    assert(!M.RentCylinder());
    M.Own.Hero.Partner=false;M.Pursuit.Stars=3;
    assert(!M.RentCylinder());
    M.Pursuit.Stars=0;M.Error.push_back('!');
    assert(!M.RentCylinder() && !M.Error.IsEmpty());
    M.Error.Reset();M.Variant=21;
    assert(!M.RentCylinder());
    M.Variant=3;M.Own.Tick=false;
    assert(!M.RentCylinder());
    M.Own.Tick=true;M.Own.Hidden=true;
    assert(!M.RentCylinder() && !M.Scene.Spawns);
    M.Own.Hidden=false;M.Own.Collision=false;
    const auto Park=M.Own.Position;
    for (int Hz:{30,60,120})
    {
        const int Before=M.DoorResets;
        assert(M.RentCylinder() && M.DoorResets==Before+1);
        assert(M.Car->Position.Equals(Park));
        APosadkaCar Other;
        M.Player.Pawn=&Other;
        assert(!M.ReturnCylinder() && M.Player.Pawn==&Other);
        M.Player.Pawn=M.Car;
        for (int I=0;I<Hz*3;++I)
        {
            M.Car->Position.X+=1200./Hz;
            if (I==Hz) M.Car->MissingWheel=0;
            assert(M.Own.Position.Equals(Park) && !M.Own.Tick && M.Own.MissingWheel==2);
        }
        M.Pursuit.Stars=4;
        M.Car->Position.Z=-3000.;
        assert(!M.ReturnCylinder());
        M.Car->Position.Z=-3000.01;
        assert(M.ReturnCylinder() && M.Pursuit.Stars==4);
        M.Pursuit.Stars=0;
        assert(M.Own.Position.Equals(Park) && M.Own.Tick && !M.Own.Collision);
    }
    assert(M.Scene.Spawns==3 && M.Streams==3 && M.Traffic==3 && M.Player.View.Yaw==57);
}
int main()
{
    GuardAndRecovery();
    for (auto F:{Fault::None,Fault::Spawn,Fault::Grid,Fault::Arch,Fault::Role,Fault::Outfit,
                 Fault::Transform,Fault::Build,Fault::Possess,Fault::Return}) Trial(F);
    std::puts("cases,failed_rent,failed_return_retry,rejected_starts,fall_returns\n10,8,1,10,3");
}
