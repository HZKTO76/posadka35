// Выполняем TickBeatRider без движка, включая перемену водителя и потерю сетки.
#include "PosadkaBeatPose.h"
#include "PosadkaTwoKeys.h"
#include <cassert>
#include <cstdio>

namespace PosadkaLineup { inline constexpr int Torp=3; }
struct FVector {double X,Y,Z;};
using FRotator=FVector;
template<class T> bool IsValid(T* P){return P && P->Live;}
struct UProceduralMeshComponent
{
    bool Live=true,Shown=false;
    FVector At{};
    void SetVisibility(bool Visible){Shown=Visible;}
    void SetRelativeLocationAndRotation(FVector Pos,FRotator){At=Pos;}
};
struct UPosadkaHero
{
    bool Live=true,Driver=true,Shown=false,Fail=false;
    int Updates=0;
    bool IsVisible()const{return Shown;}
    bool HasRole(bool Utug)const{return Driver==Utug;}
    void SetVisibility(bool V,bool){Shown=V;}
    void SetupAttachment(int*){}
    void SeatPassenger(bool Utug){assert(!Utug);Driver=Utug;}
    void RegisterComponent(){}
    bool Photograph(bool Utug,PosadkaPassenger::Frame Grip,float Seconds,const PosadkaFace::Cue* Face)
    {
        assert(!Driver && HasRole(Utug) && Grip.Y>0.f && Seconds>=0 && Face->Tension>0);
        ++Updates;
        return !Fail;
    }
};
struct APosadkaCar
{
    bool Live=true,Park=false;
    UPosadkaHero PilotSeat,Rider,*Pilot=&PilotSeat;
    int Dummy=0,*Body=&Dummy;
    bool IsParked()const{return Park;}
    struct Reaction
    {
        void Blend(PosadkaFace::Cue&,bool Right,bool Utug){assert(Right && !Utug);}
    } RoadFace;
};
template<class T>T* NewObject(APosadkaCar* Owner){return &Owner->Rider;}
namespace PosadkaStory
{
    UProceduralMeshComponent Phone;
    bool Fail=false;
    UProceduralMeshComponent* MakeHandset(int*){Phone={};return Fail ? nullptr:&Phone;}
}
struct APosadkaMode
{
    APosadkaCar V,*Car=&V;
    struct Player {APosadkaCar* Pawn;APosadkaCar* GetPawn() const{return Pawn;}} User{&V},*Driver=&User;
    PosadkaChapters::Rehearsal Chapters;
    PosadkaStory::Campaign Story;
    bool bChapters=true,Walker=false,bGarage=false,bBeatRider=false;
    int Variant=3;
    PosadkaBeat::Drive BeatRide;
    double RiderClock=0.;
    UProceduralMeshComponent* HandsetMesh=nullptr;
    UPosadkaHero* Passenger=nullptr;
    void TickBeatRider(float);
    void HidePassenger()
    {
        if (IsValid(Passenger)) Passenger->SetVisibility(false,true);
        if (IsValid(HandsetMesh)) HandsetMesh->SetVisibility(false);
    }
};
#include "BeatRider.inl"

int main()
{
    for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        const auto Check=[&](bool V)
        {
            M.TickBeatRider(1.f/Hz);
            assert(M.bBeatRider==V && M.V.Rider.Shown==V && PosadkaStory::Phone.Shown==V);
            if (V) assert(M.HandsetMesh->At.Z>89. && M.HandsetMesh->At.Z<93.);
        };
        M.Chapters.Book.Page=18;
        M.BeatRide.Taken=true;
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        Check(false);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        PosadkaStory::Fail=true;Check(false);
        PosadkaStory::Fail=false;Check(true);
        for (bool* Flag:{&M.Walker,&M.bGarage,&M.V.Park,&M.V.Rider.Fail})
        {
            *Flag=true;Check(false);*Flag=false;Check(true);
        }
        M.V.Pilot->Driver=false;Check(false);
        M.V.Pilot->Driver=true;Check(true);
        M.User.Pawn=nullptr;Check(false);
        M.User.Pawn=M.Car;Check(true);
        M.HandsetMesh->Live=false;Check(true);
        M.BeatRide.Taken=false;Check(false);
        M.BeatRide.Taken=true;Check(true);
        M.Chapters.Book.Page=19;Check(false);
    }
    std::puts("Beat passenger: 3 rates, switches, missing phone, exit, failure and recovery OK");
}
