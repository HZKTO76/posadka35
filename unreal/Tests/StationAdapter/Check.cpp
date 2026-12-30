// Адаптер UE. Проверяем вызовы StationPlate и геометрию лучей, а не работу Chaos.
#include "PosadkaStation.h"
#include "PosadkaHandset.h"
#include "PosadkaPhoneTake.h"
#include "PosadkaStationLens.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using PosadkaStory::NumberView;
struct FVector
{
    double X,Y,Z;
    FVector operator-(FVector B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    static double DotProduct(FVector A,FVector B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }
    double Size() const {return std::hypot(X,Y,Z);}
    FVector GetSafeNormal() const
    {
        const double D=std::hypot(X,Y,Z);
        assert(D>0.);
        return {X/D,Y/D,Z/D};
    }
};
enum class EAxis { X };
struct FTransform
{
    FVector Centre;
    double C,S;
    FVector TransformPosition(FVector P) const
    {
        return {Centre.X+C*P.X-S*P.Y,Centre.Y+S*P.X+C*P.Y,Centre.Z+P.Z};
    }
    FVector InverseTransformPosition(FVector P) const
    {
        P=P-Centre;
        return {C*P.X+S*P.Y,C*P.Y-S*P.X,P.Z};
    }
    FVector GetUnitAxis(EAxis) const { return {C,S,0.}; }
};
struct Mesh
{
    FTransform Pose{};
    bool Visible=true;
    bool IsVisible() const {return Visible;}
    const FTransform& GetComponentTransform() const { return Pose; }
};
struct Sign
{
    bool Visible=true;
    bool IsVisible() const { return Visible; }
};
struct CarActor { Mesh* Body; };
struct CivilActor
{
    Mesh* Body;
    Sign* TaxiSign;
    bool bPlaced=true,Hidden=false,Damaged=false;
    bool IsHidden() const { return Hidden; }
    bool IsDamaged() const { return Damaged; }
};
template<class T> bool IsValid(const T* P) { return P!=nullptr; }
struct Pool : std::array<CivilActor*,PosadkaTraffic::Flow::Capacity>
{
    bool IsValidIndex(int I) const { return I>=0 && I<int(size()); }
};
#define SCENE_QUERY_STAT(Name) 0
enum Channel { ECC_Visibility };
struct FCollisionQueryParams
{
    const CarActor* Self;
    const CivilActor* Ignore=nullptr;
    FCollisionQueryParams(int,bool Complex,const CarActor* Actor): Self(Actor) { assert(!Complex); }
    void AddIgnoredActor(const CivilActor* Actor) { Ignore=Actor; }
};
struct World
{
    const CarActor* Player;
    const CivilActor* Taxi;
    int Block=-1,Rays=0;
    std::array<FVector,5> Ends{};
    FVector Origin{39964.,38976.,165.};
    bool LineTraceTestByChannel(FVector A,FVector B,Channel,const FCollisionQueryParams& Query)
    {
        assert(Query.Self==Player && Query.Ignore==Taxi);
        assert(Rays<5 && std::abs(A.X-Origin.X)<1e-6 && std::abs(A.Y-Origin.Y)<1e-6 && std::abs(A.Z-Origin.Z)<1e-6);
        Ends.at(Rays)=B;
        return Rays++==Block;
    }
};
struct APosadkaMode
{
    CarActor* Car;
    World* Level;
    PosadkaStory::StationRun StationPickup{};
    PosadkaTraffic::Flow Traffic{};
    Pool Civilians{};
    World* GetWorld() const { return Level; }
    Mesh* HandsetMesh=nullptr;
    Mesh* Passenger=nullptr;
    PosadkaStory::Campaign Story{};
    PosadkaStory::PhoneTake PhoneTake{};
    FVector StationEye(const FTransform&) const;
    NumberView StationPlate() const;
};
#include "StationPlate.inl"

static void Check(int Slot,bool Front)
{
    // Игрок повёрнут на +90°, такси слева или справа, встречное либо попутное.
    // Ожидаемые концы лучей заданы независимо от StationLens и FTransform.
    Mesh Cabin{{{40000.,39000.,50.},0.,1.}};
    const double X=Slot==2 ? 40330.:39670.;
    Mesh Shell{{{X,41000.,62.},0.,Front ? -1. : 1.}};
    Sign Lamp;
    CarActor Player{&Cabin};
    CivilActor Taxi{&Shell,&Lamp};
    World W{&Player,&Taxi};
    APosadkaMode Game{&Player,&W};
    auto& A=Game.Traffic.Slots[Slot];
    A.Path=4;
    A.Pickup=2340.;
    A.Car.Type=PosadkaTraffic::Flow::Model(Slot);
    Game.Traffic.Reserved=Slot;
    Game.Civilians[Slot]=&Taxi;
    const auto Read=[&](int Block=-1)
    {
        W.Rays=0;
        W.Block=Block;
        const auto V=Game.StationPlate();
        assert(V==(Block<0 ? (Front ? NumberView::Front:NumberView::Rear) : NumberView::Hidden));
        assert(W.Rays==(Block<0 ? 5 : Block+1));
        for (int I=0;I<W.Rays;++I)
        {
            const double Side=I==0 ? 0. : I<=2 ? -23.:23.;
            const double Height=I==0 ? 0. : I%2 ? -4.:4.;
            const auto P=W.Ends[I];
            assert(P.X==X+(Front ? Side:-Side));
            assert(std::abs(P.Y-(Front ? 40785.:40806.01))<1.e-6);
            assert(std::abs(P.Z-(Front ? 103.9:131.98)-Height)<1.e-6);
        }
    };
    Read();
    for (int I=0;I<5;++I) { Read(I); Read(); }
    Mesh Phone{{{39966.,39008.,163.},0.,1.}};
    Game.HandsetMesh=&Phone;
    Read();
    Game.Story.Tripod=true;
    Game.Passenger=&Cabin;
    W.Rays=0;
    assert(Game.StationPlate()==NumberView::Hidden && W.Rays==0);
    Game.PhoneTake.Active=Game.PhoneTake.Shooting=true;
    Game.PhoneTake.Lift=1.f;
    W.Origin={39972.,39008.412,165.19};
    Cabin.Visible=false;
    assert(Game.StationPlate()==NumberView::Hidden && W.Rays==0);
    Cabin.Visible=true;
    for (int I=0;I<5;++I) { Read(I); Read(); }
    Phone.Pose.C=1.; Phone.Pose.S=0.;
    W.Rays=0;
    assert(Game.StationPlate()==NumberView::Hidden && W.Rays==0);
    Phone.Pose.C=0.; Phone.Pose.S=1.;
    Read();
    Phone.Visible=false;
    W.Rays=0;
    assert(Game.StationPlate()==NumberView::Hidden && W.Rays==0);
    Game.Story.Tripod=false;
    W.Origin={39964.,38976.,165.};
    Read();
    Game.HandsetMesh=nullptr;
    Read();
    const auto Reject=[&](auto& Field,auto Bad)
    {
        const auto Saved=Field;
        Field=Bad;
        W.Rays=0;
        assert(Game.StationPlate()==NumberView::Hidden && W.Rays==0);
        Field=Saved;
        Read();
    };
    Reject(Game.Traffic.Reserved,-1);
    Reject(A.Path,-1);
    Reject(A.Pickup,-1.);
    Reject(A.Car.Type,1);
    Reject(A.Car.Wreck,true);
    Reject(Game.Civilians[Slot],nullptr);
    Reject(Game.Car,nullptr);
    Reject(Player.Body,nullptr);
    Reject(Taxi.Body,nullptr);
    Reject(Taxi.TaxiSign,nullptr);
    Reject(Lamp.Visible,false);
    Reject(Taxi.Hidden,true);
    Reject(Taxi.Damaged,true);
    Reject(Taxi.bPlaced,false);
    Reject(Cabin.Pose.S,-1.);                              // игрок отвернулся
    Reject(Shell.Pose,FTransform{Shell.Pose.Centre,1.,0.}); // такси боком
    Reject(Shell.Pose.Centre,FVector{39964.,39500.,62.});                   // слишком близко
    Reject(Shell.Pose.Centre,FVector{39964.,43000.,62.});                   // вне дальности
}
int main()
{
    for (int Slot:{2,7}) for (bool Front:{true,false}) Check(Slot,Front);
    std::puts("StationPlate OK: 2 slots x front/rear, 5 blocked rays, 18 invalid states and recovery");
}
