// Actual chapter 4 recording, face cues, framing and stage. UE calls are recorded,
// not rendered. A rotated, translated chassis catches accidental world-space offsets.
#include "PosadkaStory.h"
#include "PosadkaLineup.h"
#include "PosadkaVerse.h"
#include "PosadkaFirstCamera.h"
#include <cassert>
#include <cstdio>
#include <cstdint>

using int32=std::int32_t;
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator-(FVector B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector Rotation() const {return *this;}
    bool Near(FVector B) const {return std::hypot(X-B.X,Y-B.Y,Z-B.Z)<1e-5;}
};
struct Object {bool Alive=true;};
template<class T> bool IsValid(T* O){return O && O->Alive;}
struct AActor:Object {};
struct Chassis:Object
{
    const Chassis& GetComponentTransform() const {return *this;}
    FVector TransformPositionNoScale(FVector V) const {return {425.-V.Y,275.+V.X,81.+V.Z};}
};
struct PilotSeat:Object
{
    bool Tsarev=true;
    float Steering=0;
    int Calls=0;
    double Time=0;
    PosadkaFace::Cue Face;
    bool HasRole(bool Utug) const {return Tsarev!=Utug;}
    void Drive(float Dt,float Angle,const PosadkaFace::Cue* C=nullptr)
    {
        assert(Alive && Tsarev);
        Time+=Dt;
        Steering=Angle;
        Face=C ? *C:PosadkaFace::Cue{};
        ++Calls;
    }
};
struct Vehicle:AActor
{
    Chassis Mount,*Body=&Mount;
    PilotSeat Hero,*Pilot=&Hero;
    struct {double Steer=-.31;} Drive;
    bool Tick=true,Visible=true;
    bool DriverVisible() const {return Visible;}
    bool IsActorTickEnabled() const {return Tick;}
    void SetActorTickEnabled(bool Value){assert(Value!=Tick); Tick=Value;}
};
enum Axis {AspectRatio_MaintainXFOV};
struct ACameraActor:AActor
{
    FVector At,Direction;
    bool bConstrainAspectRatio=true,Wide=false,Lens=true;
    float Fov=0;
    ACameraActor* GetCameraComponent(){return Lens ? this:nullptr;}
    void SetAspectRatioAxisConstraint(Axis){Wide=true;}
    void SetActorLocationAndRotation(FVector P,FVector D){At=P; Direction=D;}
    void SetFieldOfView(float F){Fov=F;}
    void Destroy(){assert(Alive); Alive=false;}
};
struct Controller:Object
{
    AActor *Pawn=nullptr,*View=nullptr;
    Controller* PlayerCameraManager=this;
    bool Reject=false;
    int Width=1920,Cuts=0;
    AActor* GetPawn() const {return Pawn;}
    AActor* GetViewTarget() const {return View;}
    void SetViewTarget(AActor* A){if(!Reject) View=A;}
    void SetGameCameraCutThisFrame(){++Cuts;}
    void GetViewportSize(int32& W,int32& H) const {W=Width; H=1080;}
};
struct Lamp:Object
{
    bool Lit=false;
    bool IsVisible() const {return Lit;}
};
#define SCENE_QUERY_STAT(x) 0
struct FHitResult {};
struct FCollisionQueryParams {int Name; bool Complex; AActor* Ignored;};
enum Channel {ECC_WorldStatic};
struct FCollisionObjectQueryParams {Channel Id;};
struct FQuat {static constexpr int Identity=0;};
struct FCollisionShape {static float MakeSphere(float R){return R;}};
struct APosadkaMode
{
    PosadkaVerse::Recording Verse;
    PosadkaStory::Campaign Story;
    Vehicle Player,*Car=&Player;
    Controller User,*Driver=&User;
    AActor Other,*FirstRoom=nullptr;
    ACameraActor Camera,*FirstEye=nullptr;
    Lamp Light,*StoryFill=nullptr;
    bool bStoryDriving=false,bFirstPaused=false,Walker=false;
    bool Blocked=false,Spawn=true;
    int32 Variant=PosadkaLineup::Torp,FirstCut=-1;
    double FirstClock=-1.;
    APosadkaMode()
    {
        User.Pawn=User.View=Car;
        Verse.Start(true,true,true);
    }
    bool CanPassKey() const {return IsValid(Driver) && IsValid(Car) && IsValid(Car->Pilot) &&
        User.Pawn==Car && User.View==Car;}
    APosadkaMode* GetWorld(){return this;}
    template<class T> T* SpawnActor(){return Spawn ? &Camera:nullptr;}
    bool SweepSingleByObjectType(FHitResult&,FVector A,FVector B,int,FCollisionObjectQueryParams,
                                 float R,const FCollisionQueryParams& Query) const
    {
        assert(Query.Ignored==Car && R>0 && A.X<B.X);
        return Blocked;
    }
    void StoryLight(bool On)
    {
        assert(On!=Light.Lit);
        StoryFill=&Light;
        Light.Lit=On;
    }
    bool StartVerse();
    bool UpdateVerse(float Dt);
    void StopVerse(bool bReturnToRoad=true);
};
#include "VerseStage.inl"

static void Run(int Hz,int W,int Hits,bool Truth)
{
    APosadkaMode M;
    M.User.Width=W;
    auto& R=M.Verse;
    auto& P=M.Player.Hero;
    R.Start(Truth,false,true);
    assert(M.StartVerse() && !M.StartVerse());
    const auto& Eye=M.Camera;
    assert(M.FirstEye==&Eye && !Eye.bConstrainAspectRatio && Eye.Wide && M.Light.Lit);
    int Spoken=0;
    const float Dt=1.f/Hz;
    for (int I=1;I<=8*Hz;++I)
    {
        const bool End=R.Advance(Dt,(Hits&R.Window())!=0);
        assert(End==(I==8*Hz) && M.UpdateVerse(Dt));
        assert(!M.Player.Tick && M.User.View==&Eye && M.User.Cuts==1 && M.FirstClock==R.T);
        const auto V=PosadkaStory::Frame(PosadkaStory::Shot::Driver,R.T/8.);
        assert(Eye.At.Near({425.-V.Y,275.+V.X,81.+V.Z}));
        assert(Eye.Direction.Near({V.Y-V.AimY,V.AimX-V.X,V.AimZ-V.Z}));
        assert(Eye.Fov==float(PosadkaFirst::Gate(W,1080).Fov(V.Fov)));
        assert(P.Steering==-.5f && P.Face==PosadkaVerse::Expression(R));
        if (P.Face.Jaw>.01f) Spoken|=R.T<2.1 ? 4:R.T<5.4 ? 1:2;
    }
    assert(R.Hits==Hits && Spoken==(Hits|4) && std::abs(P.Time-8.)<1e-5);
    R.Start(Truth,false,true);
    assert(M.UpdateVerse(0.f) && M.User.Cuts==2 && P.Face==PosadkaFace::Cue{});
    M.StopVerse();
    M.StopVerse();
    assert(!Eye.Alive && !M.FirstEye && M.FirstCut==-1 && !M.Light.Lit && !M.bFirstPaused);
    assert(M.Player.Tick && M.User.Cuts==3 && M.User.View==M.Car && M.FirstClock==-1.);
}

static void Interruptions()
{
    APosadkaMode A;
    A.Verse={};
    assert(!A.StartVerse());
    A.Verse.Start(true,false,true);
    A.Player.Hero.Tsarev=false;
    assert(!A.StartVerse());
    A.Player.Hero.Tsarev=true;
    A.Story.Lead=PosadkaStory::Hero::Utyug;
    assert(!A.StartVerse());
    A.Story.Lead=PosadkaStory::Hero::Tsarev;
    A.FirstEye=&A.Camera;
    A.FirstCut=4;
    assert(!A.StartVerse() && !A.UpdateVerse(.02f));
    A.StopVerse();
    assert(A.FirstEye==&A.Camera && A.Camera.Alive && A.FirstCut==4 && !A.Player.Hero.Calls);
    for(int Failure=0;Failure<4;++Failure)
    {
        APosadkaMode M;
        if(Failure==0) M.Spawn=false;
        if(Failure==1) M.Camera.Lens=false;
        if(Failure==2) M.User.Reject=true;
        if(Failure==3) M.Player.Visible=false;
        assert(!M.StartVerse() && M.Player.Tick && !M.FirstEye && !M.Light.Lit);
        M.StopVerse();
        assert(M.User.View==M.Car && !M.User.Cuts && !M.Player.Hero.Calls);
    }
    for(int Fault=0;Fault<5;++Fault)
    {
        APosadkaMode M;
        M.Player.Tick=false;
        assert(M.StartVerse());
        M.Verse.T=8.;
        if(Fault==0) M.User.View=&M.Other;
        if(Fault==1) M.User.Pawn=M.User.View=&M.Other;
        if(Fault==2) M.Player.Hero.Tsarev=false;
        if(Fault==3) M.Player.Mount.Alive=false;
        if(Fault==4) M.Camera.Lens=false;
        assert(!M.UpdateVerse(.01f));
        M.StopVerse();
        assert(!M.Player.Tick && !M.Camera.Alive && !M.Light.Lit);
        assert(M.User.View==(Fault<2 ? &M.Other:M.Car));
    }
    APosadkaMode Busy;
    Busy.StoryFill=&Busy.Light;
    Busy.Light.Lit=true;
    assert(!Busy.StartVerse());
    Busy.StopVerse();
    assert(Busy.Light.Lit && Busy.Player.Tick && Busy.User.View==Busy.Car);
    APosadkaMode Wall;
    assert(Wall.StartVerse());
    Wall.Blocked=true;
    assert(Wall.UpdateVerse(.01f));
    const auto Inside=Wall.Camera.At;
    assert(Wall.User.Cuts==2 && Inside.Near({425,295,194}));
    Wall.Blocked=false;
    assert(Wall.UpdateVerse(.01f) && Wall.Camera.At.Near(Inside) && Wall.User.Cuts==2);
    Wall.StopVerse(false);
    assert(!Wall.Camera.Alive && !Wall.Player.Tick && Wall.User.Cuts==2);
}

void RoadTalk()
{
    using namespace PosadkaFreight;
    Trip T;
    const PosadkaFace::Cue Rest;
    assert(PosadkaVerse::RoadSpeech(T)==Rest);
    for (int Hz:{30,60,120}) for (int Id:{1,2}) for (auto L:{Trip::Leg::Half,Trip::Leg::Pump})
    {
        T.Begin(Id);
        T.Next=L;
        int Spoken=0,Open=0;
        for (int I=0;I<=18*Hz;++I)
        {
            T.Talk=double(I)/Hz;
            const auto C=PosadkaVerse::RoadSpeech(T);
            assert(C.Glance==0.f && C.Pitch==0.f);
            if (std::string_view(T.Voice()).starts_with("Царёв"))
            {
                ++Spoken;
                if (C.Jaw>.03f) ++Open;
            }
            else assert(C.Jaw==0.f && C.Round==0.f);
            if (L==Trip::Leg::Pump && I==6*Hz) assert(C.Tension>.3f && C.Brow<0);
            T.Crate.Loose=true;
            assert(PosadkaVerse::RoadSpeech(T)==Rest);
            T.Crate.Loose=false;
        }
        assert(Spoken>4*Hz && Open>Hz && Open<Spoken);
        assert(PosadkaVerse::RoadSpeech(T)==Rest);
    }
}

int main()
{
    RoadTalk();
    Interruptions();
    for (int Hz:{30,60,120}) for (int W:{1920,3840}) for (int Hits:{0,1,2,3})
        for (bool Truth:{false,true}) Run(Hz,W,Hits,Truth);
    std::puts("VerseStage OK: 48 takes, both scripts, all cue combinations, rewind, camera obstruction and cleanup");
}
