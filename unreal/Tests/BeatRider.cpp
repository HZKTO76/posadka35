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
    PosadkaPassenger::Frame Hands{};
    PosadkaFace::Cue Expression{};
    bool IsVisible()const{return Shown;}
    bool HasRole(bool Utug)const{return Driver==Utug;}
    void SetVisibility(bool V,bool){Shown=V;}
    void SetupAttachment(int*){}
    void SeatPassenger(bool Utug){assert(!Utug);Driver=Utug;}
    void RegisterComponent(){}
    bool Photograph(bool Utug,PosadkaPassenger::Frame Grip,float Seconds,const PosadkaFace::Cue* Face)
    {
        assert(!Driver && HasRole(Utug) && Grip.Y>0.f && Seconds>=0 && Face->Tension>0);
        Hands=Grip;
        Expression=*Face;
        ++Updates;
        return !Fail;
    }
};
struct APosadkaCar
{
    bool Live=true,Park=false;
    UPosadkaHero PilotSeat,Rider,*Pilot=&PilotSeat;
    int Dummy=0,*Body=&Dummy,Riders=0;
    bool IsParked()const{return Park;}
    struct Reaction
    {
        int Calls=0;
        void Blend(PosadkaFace::Cue&,bool Right,bool Utug){assert(Right && !Utug);++Calls;}
    } RoadFace;
};
template<class T>T* NewObject(APosadkaCar* Owner){++Owner->Riders;return &Owner->Rider;}
namespace PosadkaStory
{
    UProceduralMeshComponent Phone;
    bool Fail=false;
    UProceduralMeshComponent* MakeHandset(int*){Phone={};return Fail ? nullptr:&Phone;}
}
struct APosadkaMode
{
    APosadkaCar V,*Car=&V;
    struct Player
    {
        void* Pawn;
        bool Live=true;
        void* GetPawn() const{return Pawn;}
    } User{&V},*Driver=&User;
    struct Pedestrian
    {
        APosadkaCar* Owner;
        bool Live=true;
        bool HoldsCar(const APosadkaCar* Parked) const{return Owner==Parked;}
    } DriverOnFoot{&V},Friend{&V},*Walker=nullptr,*Companion=nullptr;
    PosadkaChapters::Rehearsal Chapters;
    PosadkaStory::Campaign Story;
    bool bChapters=true,bGarage=false,bBeatRider=false;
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
        auto& Rider=M.V.Rider;
        const auto Check=[&](bool V)
        {
            const int Before=M.V.RoadFace.Calls;
            M.TickBeatRider(1.f/Hz);
            assert(M.bBeatRider==V && M.V.Rider.Shown==V && PosadkaStory::Phone.Shown==V);
            if (!V) return;
            assert(M.HandsetMesh->At.Z>89. && M.HandsetMesh->At.Z<93.);
            assert(M.V.Riders==1 && M.Passenger==&Rider && M.V.RoadFace.Calls==Before+int(!M.V.Park));
            const auto& G=Rider.Hands;
            assert(G==PosadkaBeat::Hands(M.BeatRide,float(M.RiderClock)));
            assert(G.X==M.HandsetMesh->At.X && G.Y==M.HandsetMesh->At.Y && G.Z==M.HandsetMesh->At.Z);
            assert(Rider.Expression==PosadkaBeat::Expression(M.BeatRide,false,M.BeatRide.Track(M.Chapters.Book)));
        };
        M.Chapters.Book.Page=18;
        M.BeatRide.Taken=true;
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        Check(false);
        M.Story.Lead=PosadkaStory::Hero::Utyug;
        PosadkaStory::Fail=true;Check(false);
        PosadkaStory::Fail=false;Check(true);
        for (bool* Flag:{&M.bGarage,&M.V.Park,&M.V.Rider.Fail})
        {
            *Flag=true;Check(false);*Flag=false;Check(true);
        }
        M.V.Pilot->Driver=false;Check(false);
        M.V.Pilot->Driver=true;Check(true);
        M.User.Pawn=nullptr;Check(false);
        M.User.Pawn=M.Car;Check(true);
        M.HandsetMesh->Live=false;Check(true);
        // Одна реплика, F, три секунды у стоянки и снова за руль.
        M.BeatRide.Taken=false;Check(false);
        assert(M.RiderClock==0.);
        M.BeatRide.Taken=true;
        const int Before=Rider.Updates;
        float Jaw=0.f,Low=1000.f,High=0.f;
        for (int I=0;I<6*Hz;++I)
        {
            if (I<2*Hz) M.BeatRide.T=double(I)/Hz;
            if (I==2*Hz)
            {
                M.BeatRide.Interrupt();
                M.V.Park=true;M.Walker=&M.DriverOnFoot;M.User.Pawn=M.Walker;
            }
            if (I==5*Hz) {M.V.Park=false;M.Walker=nullptr;M.User.Pawn=M.Car;}
            Check(true);
            Jaw=std::max(Jaw,Rider.Expression.Jaw);
            if (M.V.Park)
            {
                Low=std::min(Low,Rider.Hands.Z);
                High=std::max(High,Rider.Hands.Z);
            }
        }
        assert(Rider.Updates==Before+6*Hz && std::abs(M.RiderClock-6.)<1.e-5);
        assert(High-Low>.2f && Jaw>0.f);
        // Пеший Царёв уже есть либо водитель не владеет этой стоянкой.
        M.Walker=&M.DriverOnFoot;Check(false);
        M.V.Park=true;Check(false);
        M.User.Pawn=M.Walker;Check(true);
        M.Companion=&M.Friend;Check(false);
        M.Companion=nullptr;Check(true);
        M.Walker->Owner=nullptr;Check(false);
        M.Walker->Owner=M.Car;Check(true);
        M.User.Live=false;Check(false);
        M.User.Live=true;Check(true);
        M.V.Park=false;Check(false);
        M.Walker=nullptr;M.User.Pawn=M.Car;Check(true);
        M.Variant=0;Check(false);
        M.Variant=3;Check(true);
        M.BeatRide.Taken=false;Check(false);
        M.BeatRide.Taken=true;Check(true);
        M.Chapters.Book.Page=19;Check(false);
        std::printf("Beat rider: %d Hz, %d frames, phone travel %.3f cm, peak jaw %.3f, one rider OK\n",
                    Hz,6*Hz,High-Low,Jaw);
    }
    std::puts("Beat passenger: 3 rates, switches, missing phone, exit, failure and recovery OK");
}
