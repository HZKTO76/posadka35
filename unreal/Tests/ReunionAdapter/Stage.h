#pragma once
#include "PosadkaPastime.h"
#include "PosadkaWalkTalk.h"
#include <cassert>
#include <cstdio>
namespace EKeys {enum Key {None,W,A,S,D,SpaceBar,BackSpace,F,Q,M,V,O,R,F6,PageDown,MouseWheelAxis};}
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator+(FVector V) const{return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V) const{return {X-V.X,Y-V.Y,Z-V.Z};}
    FVector operator*(double K) const{return {X*K,Y*K,Z*K};}
    static double DotProduct(FVector A,FVector B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
    double SizeSquared() const{return DotProduct(*this,*this);}
    FVector Vector() const{return *this;}
    FVector Rotation() const{return *this;}
};
struct FMinimalViewInfo {FVector Location,Rotation; float FOV=0;};
struct FQuat {static constexpr int Identity=0;};
struct FCollisionShape {static float MakeSphere(float R){return R;}};
#define SCENE_QUERY_STAT(x) 1
struct FCollisionQueryParams
{
    const void* Owner;
    FCollisionQueryParams(int,bool,const void* Who):Owner(Who){}
    void AddIgnoredActor(const void* Other){assert(Owner!=Other);}
};
enum {ECC_Visibility,ECC_Camera};
namespace FMath
{
    using std::abs;
    double Abs(double V){return abs(V);}
    double Clamp(double V,double A,double B){return std::clamp(V,A,B);}
    int RandHelper(int N){assert(N==840);return 2;}
    FVector Lerp(FVector A,FVector B,double T){return A+(B-A)*T;}
}
struct World
{
    int Obstacle=0;
    bool Hidden=false;
    bool LineTraceTestByChannel(FVector A,FVector B,int Channel,const FCollisionQueryParams&) const
    {assert(Channel==ECC_Visibility && A.Z==162 && B.Z==162);return Hidden;}
    bool SweepTestByChannel(FVector,FVector End,int,int Channel,float Radius,const FCollisionQueryParams&) const
    {assert(Channel==ECC_Camera && Radius==14);return Obstacle==2 || (Obstacle==1 && End.Y>0);}
};
struct Actor
{
    World* Stage=nullptr;
    bool Alive=true;
    FVector Here{0,0,89},Motion{},Facing{1,0,0};
    FVector GetActorLocation() const{return Here;}
    FVector GetActorForwardVector() const{return Facing;}
    FVector GetActorRightVector() const{return {0,1,0};}
    FVector GetControlRotation() const{return Facing;}
    FVector GetVelocity() const{return Motion;}
    double GetDistanceTo(const Actor* A) const{return std::sqrt((A->Here-Here).SizeSquared());}
    World* GetWorld() const{return Stage;}
};
bool IsValid(Actor* A){return A && A->Alive;}
struct APosadkaWalker:Actor
{
    struct Appearance
    {
        bool Seen=false,First=false;
        int Beat=-1;
        void SetVisibility(bool Show,bool){Seen=Show;}
        float PoseTime=0;
        void PerformMoment(int B,bool F,float T){PoseTime=T;Beat=B;First=F;}
    } Model,*Hero=&Model;
    struct Ref
    {
        APosadkaWalker* Value=nullptr;
        void operator=(APosadkaWalker* P){Value=P;}
        APosadkaWalker* Get() const{return Value;}
    } ReplyActor;
    bool HasHero() const{return true;}
    bool bWaiting=false,bThirdPerson=false,bMomentVisible=false;
    int MomentBeat=-1;
    float MomentTime=0;
    bool MomentCamera(FMinimalViewInfo&);
    bool Ground=true,Follow=false;
    bool RestingOnGround() const{return bWaiting && Ground;}
    void CallPartner(){Follow=!Follow;}
    bool Follows() const{return Follow;}
    void PlayMoment(int,bool,float,APosadkaWalker*,float=0);
};
struct Controller
{
    Actor* Pawn=nullptr;
    Actor* GetPawn() const{return Pawn;}
    Actor* GetViewTarget() const{return Pawn;}
    EKeys::Key Key=EKeys::None;
    float X=0,Wheel=0;
    void GetInputMouseDelta(float& DX,float& DY) const{DX=X;DY=0;}
    float GetInputAnalogKeyState(EKeys::Key) const{return Wheel;}
    bool IsInputKeyDown(EKeys::Key K) const{return K==Key;}
};
struct APosadkaMode:Actor
{
    struct Vehicle:Actor
    {
        bool Overturned=false;
        const Vehicle& TyreState() const{return *this;}
    } Auto,*Car=&Auto;
    struct Sky
    {
        double Lamps=0;
        struct Moisture {double Wet=0;double Value() const{return Wet;}} Rain;
        const Sky& Read() const{return *this;}
    } Weather;
    struct Cops {int Stars=0;} Pursuit;
    Actor* Kros=nullptr;
    Controller User,*Driver=&User;
    APosadkaWalker A,B,*Walker=&A,*Companion=&B;
    bool bStory=true,bFreeDuo=false,bGarage=false,bMap=false;
    PosadkaStory::Campaign Story;
    PosadkaStory::WalkTalk StreetTalk;
    PosadkaStory::HandoffTalk Talk;
    PosadkaReunion::Life Reunion;
    PosadkaReunion::Pastime Downtime;
    World Level;
    APosadkaMode()
    {
        Stage=A.Stage=B.Stage=&Level;
        B.Here.X=1800.;
        B.bWaiting=true;
        User.Pawn=&A;
    }
    void ToggleCompanion();
    void TickReunion(float,bool);
    void Pass()
    {
        std::swap(Walker,Companion);
        Story.Lead=Story.Partner();
        Walker->bWaiting=false;
        Companion->bWaiting=true;
        User.Pawn=Walker;
        TickReunion(0,true);
    }
};
