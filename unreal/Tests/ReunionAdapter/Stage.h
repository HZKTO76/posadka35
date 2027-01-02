#pragma once
#include "PosadkaPastime.h"
#include "PosadkaExpression.h"
#include "PosadkaShotRelease.h"
#include "PosadkaDuoPose.h"
#include "PosadkaPlant.h"
#include "PosadkaWalkTalk.h"
#include "PosadkaProof.h"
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
struct Actor;
struct FCollisionQueryParams
{
    const Actor* Owner;
    const Actor* Ignored=nullptr;
    FCollisionQueryParams(int,bool,const Actor* Who):Owner(Who){}
    void AddIgnoredActor(const Actor* Other){assert(Owner!=Other);Ignored=Other;}
};
enum {ECC_Visibility,ECC_Camera};
namespace FMath
{
    using std::abs;
    double Abs(double V){return abs(V);}
    template<class T> T Clamp(T V,T A,T B){return std::clamp(V,A,B);}
    float Max(float A,float B){return std::max(A,B);}
    float Fmod(float A,float B){return std::fmod(A,B);}
    float FInterpConstantTo(float V,float Target,float Dt,float Rate)
    {return V+Clamp(Target-V,-Dt*Rate,Dt*Rate);}
    float SmoothStep(float A,float B,float V)
    {
        const float T=Clamp((V-A)/(B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    int RandHelper(int N){assert(N==840);return 2;}
    FVector Lerp(FVector A,FVector B,double T){return A+(B-A)*T;}
}
struct World
{
    int Obstacle=0;
    bool Hidden=false;
    bool LineTraceTestByChannel(FVector A,FVector B,int Channel,const FCollisionQueryParams&) const;
    bool SweepTestByChannel(FVector,FVector End,int,int Channel,float Radius,const FCollisionQueryParams&) const
    {assert(Channel==ECC_Camera && Radius==14);return Obstacle==2 || Obstacle*End.Y>0;}
};
struct Actor
{
    World* Stage=nullptr;
    bool Alive=true;
    FVector Here{0,0,89},Motion{},Facing{1,0,0};
    FVector GetActorLocation() const{return Here;}
    FVector GetActorForwardVector() const{return Facing;}
    FVector GetActorRightVector() const{return {-Facing.Y,Facing.X,0};}
    FVector GetControlRotation() const{return Facing;}
    FVector GetVelocity() const{return Motion;}
    double GetDistanceTo(const Actor* A) const{return std::sqrt((A->Here-Here).SizeSquared());}
    World* GetWorld() const{return Stage;}
};
bool World::LineTraceTestByChannel(FVector A,FVector B,int Channel,const FCollisionQueryParams& Q) const
{
    const FVector Eye{0,0,73};
    assert(Channel==ECC_Visibility && Q.Owner && Q.Ignored);
    assert((A-(Q.Owner->Here+Eye)).SizeSquared()==0.);
    assert((B-(Q.Ignored->Here+Eye)).SizeSquared()==0.);
    return Hidden;
}
bool IsValid(Actor* A){return A && A->Alive;}
// The four UPosadkaHero methods come directly from PosadkaHero.cpp.
// Only state storage and the rendering boundary are stand-ins.
struct UPosadkaHero
{
    struct State
    {
        int Moment=-1;
        bool bActing=false,bFirst=false,bSeated=false,bFreed=false;
        float Latch=-1.f;
        float Weight=0,MomentTime=0,TalkTime=-1,TalkYaw=0,TalkPitch=0;
        float Seconds=0,FloorGapCm=0,LastVertical=0;
        PosadkaLocomotion::State Walk;
        PosadkaLocomotion::Feet Soles;
        PosadkaDuoPose::State Duo;
        PosadkaFace::Cue Line;
        PosadkaActing::Release Exit;
    } Current,*Pose=&Current;
    bool bPartner=false,Seen=false;
    bool Ready() const{return true;}
    bool IsVisible() const{return Seen;}
    void SetVisibility(bool Show,bool){Seen=Show;}
    void UpdatePose(float,float,bool){}
    void PerformMoment(int,bool,float,const PosadkaReunion::Moment*);
    void ShowForShot();
    void LookAtPartner(float,float,float);
    PosadkaLocomotion::Root FootOrigin()const{return {};}
    void Advance(float,float,bool,const FVector&,float,float LatchTime=-1.f,bool bFreed=false);
    int ActiveBeat() const{return Pose->bActing ? Pose->Moment:-1;}
};
struct APosadkaWalker:Actor
{
    struct Appearance:UPosadkaHero
    {
        int Looks=0;
        void LookAtPartner(float T,float H,float V)
        {
            assert(Pose->bActing && Pose->TalkTime<0 && T>=0 && T<6);
            UPosadkaHero::LookAtPartner(T,H,V);
            assert(Pose->TalkTime==T);
            ++Looks;
        }
    } Model,*Hero=&Model;
    struct Ref
    {
        APosadkaWalker* Value=nullptr;
        void operator=(APosadkaWalker* P){Value=P;}
        APosadkaWalker* Get() const{return Value;}
    } ReplyActor;
    bool HasHero() const{return true;}
    bool bWaiting=false,bThirdPerson=false,bMomentVisible=false;
    bool bMomentMirrored=false;
    int MomentBeat=-1;
    float MomentTime=0;
    bool MomentCamera(FMinimalViewInfo&);
    bool Ground=true,Follow=false;
    bool RestingOnGround() const{return bWaiting && Ground;}
    void CallPartner(){Follow=!Follow;}
    bool Follows() const{return Follow;}
    void PlayMoment(int,bool,float,APosadkaWalker*,float=0,const PosadkaReunion::Moment* =nullptr);
    void LookAtPartner(const APosadkaWalker&,float);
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
    struct {struct {int Page=0;} Book;} Chapters;
    bool bChapters=false;
    bool bStory=true,bFreeDuo=false,bGarage=false,bMap=false;
    PosadkaStory::Campaign Story;
    PosadkaStory::Proof Trial;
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
        Walker->Hero->bPartner=Story.Lead==PosadkaStory::Hero::Utyug;
        Companion->Hero->bPartner=!Walker->Hero->bPartner;
        Walker->bWaiting=false;
        Companion->bWaiting=true;
        User.Pawn=Walker;
        TickReunion(0,true);
    }
};
