// Real FirstTake, Encore, Cafe, shared recording stage, camera tracks, QTE and deck.
// Doubles record calls to UE, actor/prop factories, wardrobe, RecordTake, lights and audio.
// No TickStory, GC, skinning, rendering, sound playback or Unreal runtime assumed.
#include "PosadkaFirstCamera.h"
#include "PosadkaBoxKey.h"
#include "PosadkaFirstPose.h"
#include "PosadkaFirstDeck.h"
#include "PosadkaFirstTake.h"
#include "PosadkaEncorePose.h"
#include "PosadkaCafePose.h"
#include "PosadkaCafeCounter.h"
#include <type_traits>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using PosadkaStory::Hero;
using PosadkaStory::Job;
using PosadkaStory::Handset::Mesh;
using FString=std::string;
using int32=std::int32_t;
#define UE_LOG(...) ((void)0)
enum class Fault { None,Room,Author,Friend,Outfit,Seated,Prop,Key,Camera,View };
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator+(FVector B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector Rotation() const {return *this;} // inspect the unnormalised aim vector
    double Size() const {return std::sqrt(X*X+Y*Y+Z*Z);}
};
struct FRotationMatrix
{
    FVector X,Y;
    static FRotationMatrix MakeFromXY(FVector A,FVector B) {return {A,B};}
    FRotationMatrix ToQuat() const {return *this;} // inspect the two local axes
};
struct FRotator {double Pitch,Yaw,Roll;};
template<class T> bool IsValid(T* P) {return P && P->Alive;}
struct Object {bool Alive=true;};
class USceneComponent:public Object
{
public:
    Fault Fail=Fault::None;
    USceneComponent* Root=nullptr;
    UProceduralMeshComponent* Prop=nullptr,*Key=nullptr;
    FVector At;
    bool Visible=false,Active=false;
    void SetWorldLocation(FVector P) {At=P;}
    void RegisterComponent() {assert(!Active); Active=true;}
    void SetupAttachment(USceneComponent* P) {Root=P;}
    void SetRelativeLocation(FVector P) {At=P;}
    FVector GetComponentLocation() const {return Root ? Root->At+At:At;}
    void SetVisibility(bool V,bool=false) {Visible=V;}
};
struct UPosadkaHero:USceneComponent
{
    int Slot=-1;
    bool Utug=false,Registered=false,Encore=false;
    double Yaw=0.;
    float Clock=-1,KeyHold=0;
    void ForRecording(bool U,int S) {assert(!Registered && Slot<0); Utug=U; Slot=S;}
    void SetRelativeLocationAndRotation(FVector P,FRotator R) {At=P; Yaw=R.Yaw;}
    void RegisterComponent() {assert(Root && Slot>=0 && !Registered); Registered=true;}
    bool HasRole(bool U) const {return Registered && U==Utug && Root->Fail!=(U ? Fault::Friend:Fault::Author);}
    // Refuse the outfit when the hero factory reports a missing costume or
    // a seated performer. Production ForEncore is outside this stage test.
    bool ForEncore()
    {
        assert(HasRole(Utug) && !Encore);
        Encore=Slot==PosadkaFirst::Costume(Utug) && !(!Utug && Root->Fail==Fault::Seated) &&
               !(Utug && Root->Fail==Fault::Outfit);
        return Encore;
    }
    void CafeTake(const PosadkaCafe::Take& Shot)
    {
        assert(Visible && Registered && Utug!=Shot.Author());
        Clock=float(Shot.T);
    }
    bool Solo=false;
    void RecordTake(float T,float Hold,bool Broken) {assert(Visible && Registered); Clock=T; KeyHold=Hold; Solo=Broken;}
};
class UProceduralMeshComponent:public USceneComponent
{
public:
    FRotationMatrix Basis;
    std::size_t Indices=0;
    double Yaw=0;
    void SetRelativeLocationAndRotation(FVector P,FRotator R) {At=P; Yaw=R.Yaw;}
    void SetRelativeLocationAndRotation(FVector P,FRotationMatrix B) {At=P; Basis=B;}
    Mesh Moving;
    int Updates=0;
    float Top() const
    {
        float Z=0;
        for (auto& V:Moving.Vertices) Z=std::max(Z,V.Position[2]);
        return Z;
    }
};
namespace PosadkaStory
{
UProceduralMeshComponent* MakeProp(USceneComponent* Root,const Mesh& Static,const Mesh* Moving)
{
    assert(Root && Root->Prop && !Static.Indices.empty() && Root->Key);
    if (!Moving && Root->Prop->Root)
    {
        if (Root->Fail==Fault::Key) return nullptr;
        Root->Key->SetupAttachment(Root);
        Root->Key->Indices=Static.Indices.size();
        return Root->Key;
    }
    if (Root->Fail==Fault::Prop) return nullptr;
    Root->Prop->SetupAttachment(Root);
    Root->Prop->Indices=Static.Indices.size();
    if (Moving) Root->Prop->Moving=*Moving;
    return Root->Prop;
}
void UploadProp(UProceduralMeshComponent* P,int Section,const Mesh& Model,bool Create)
{
    assert(IsValid(P) && Section==1 && !Create && Model.Indices==P->Moving.Indices);
    P->Moving=Model;
    ++P->Updates;
}
}
enum class EComponentMobility {Movable};
enum class ELightUnits {Lumens};
struct FLinearColor {float R,G,B;};
struct URectLightComponent:USceneComponent
{
    FVector Aim;
    FLinearColor Color{};
    float Power=0,Width=0,Height=0,Range=0;
    bool Shadows=false,Movable=false,Lumens=false;
    void SetMobility(EComponentMobility M) {Movable=M==EComponentMobility::Movable;}
    void SetRelativeLocationAndRotation(FVector P,FVector D) {At=P; Aim=P+D;}
    void SetIntensityUnits(ELightUnits U) {Lumens=U==ELightUnits::Lumens;}
    void SetIntensity(float Value) {Power=Value;}
    void SetLightColor(FLinearColor C) {Color=C;}
    void SetSourceWidth(float W) {Width=W;}
    void SetSourceHeight(float H) {Height=H;}
    void SetAttenuationRadius(float R) {Range=R;}
    void SetCastShadows(bool V) {Shadows=V;}
};
struct AActor:Object
{
    USceneComponent Root;
    UPosadkaHero Cast[2];
    int Count=0;
    URectLightComponent Lamps[std::size(PosadkaCafe::Light)];
    std::size_t LampCount=0;
    void SetRootComponent(USceneComponent* P) {assert(P==&Root);}
    FVector GetActorLocation() const {return Root.At;}
    USceneComponent* GetRootComponent() {return &Root;}
    void Destroy() {assert(Alive); Alive=false;}
};
template<class T> T* NewObject(AActor* Room)
{
    if constexpr (std::is_same_v<T,USceneComponent>) return &Room->Root;
    else if constexpr (std::is_same_v<T,URectLightComponent>)
    {
        assert(Room->LampCount<std::size(Room->Lamps));
        return &Room->Lamps[Room->LampCount++];
    }
    else {assert(Room->Count<2); return &Room->Cast[Room->Count++];}
}
enum AxisMode { AspectRatio_MaintainXFOV };
struct ACameraActor:AActor
{
    FVector At,Aim;
    struct
    {
        bool bOverride_DepthOfFieldFocalDistance=false,bOverride_DepthOfFieldFstop=false,bOverride_DepthOfFieldSensorWidth=false;
        float DepthOfFieldSensorWidth=0,DepthOfFieldFocalDistance=0,DepthOfFieldFstop=0;
    } PostProcessSettings;
    bool bConstrainAspectRatio=true,Axis=false;
    float Fov=0;
    ACameraActor* GetCameraComponent() {return this;}
    void SetAspectRatioAxisConstraint(AxisMode) {Axis=true;}
    void SetFieldOfView(float F) {Fov=F;}
    void SetActorLocationAndRotation(FVector P,FVector Direction) {At=P; Aim=Direction;}
};
struct Pawn:AActor
{
    bool Tick=true;
    bool IsActorTickEnabled() const {return Tick;}
    void SetActorTickEnabled(bool V) {assert(Tick!=V); Tick=V;}
};
struct Controller:Object
{
    Controller* PlayerCameraManager=this;
    AActor *View=nullptr,*Owned=nullptr;
    bool Reject=false;
    int Cuts=0,Screen=1920;
    void GetViewportSize(int32& W,int32& H) const {W=Screen; H=1080;}
    AActor* GetPawn() {return Owned;}
    AActor* GetViewTarget() {return View;}
    void SetViewTarget(AActor* A) {if (!Reject) View=A;}
    void SetGameCameraCutThisFrame() {++Cuts;}
};
struct APosadkaMode
{
    AActor Room,External;
    ACameraActor Device;
    UProceduralMeshComponent Prop,Key;
    Pawn Player,*Car=&Player;
    Controller User,*Driver=&User;
    int Lights=0,Audio=0,Stops=0;
    bool bGarage=false,bStoryDriving=false;
    explicit APosadkaMode(Fault F=Fault::None)
    {
        User.Owned=User.View=Car; User.Reject=F==Fault::View;
        Room.Root.Fail=F; Room.Root.Prop=&Prop; Room.Root.Key=&Key; Room.Root.At={387.,-565.,40.};
    }
    AActor* CreateBay(FString&)
    {
        if (Room.Root.Fail==Fault::Room) return nullptr;
        if (!Room.Alive)
        {
            // Fresh component storage on the next call, same mode and player.
            const auto Root=Room.Root;
            Room={}; Device={}; Key={}; Prop={}; Room.Root=Root; Room.Root.Active=false;
        }
        return &Room;
    }
    APosadkaMode* GetWorld() {return this;}
    template<class T> T* SpawnActor()
    {
        if constexpr (std::is_same_v<T,AActor>) {FString Dummy; return CreateBay(Dummy);}
        else return Room.Root.Fail==Fault::Camera ? nullptr:&Device;
    }
    PosadkaCafe::Take Cafe;
    struct Signal
    {
        bool Playing=false;
        int Calls=0;
        bool IsValid() const {return Playing;}
        Signal* operator->() {return this;}
        void Stop() {assert(Playing); Playing=false; ++Calls;}
    } ChapterSignal;
    void CafeSound() {assert(Cafe.Open); ChapterSignal.Playing=true;}
    bool StartCafe();
    bool UpdateCafe();
    void StopCafe();
    void TimeOfDay() {assert((Lights%2==0)==(Debut.Open() || Remix.Open() || Cafe.Open)); ++Lights;}
    void GarageAudio(int Event=0) {if (Event==-1) ++Stops; else {assert(!Event && (Debut.Open()!=Remix.Open())); ++Audio;}}
    PosadkaStory::FirstTake Debut;
    PosadkaStory::Encore Remix;
    AActor* FirstRoom=nullptr;
    ACameraActor* FirstEye=nullptr;
    UPosadkaHero *FirstAuthor=nullptr,*FirstFriend=nullptr;
    UProceduralMeshComponent *FirstDeck=nullptr,*SpareKey=nullptr;
    int FirstCut=-1;
    double FirstClock=-1.;
    bool bFirstPaused=false;
    bool StartRecording();
    bool UpdateRecording();
    bool OwnsStage() const;
    void StopRecording(bool bReturnToRoad=true);
    bool StartEncore();
    bool UpdateEncore();
    void StopEncore();
    bool StartFirstTake();
    bool UpdateFirstTake();
    void StopFirstTake();
};
#include "FirstStage.inl"

static void Stop(APosadkaMode& S,bool Enabled=true,bool Encore=false)
{
    // TickStory calls Stop even on partial creation. Capture the owned actors
    // before cleanup, without simulating GC of their components.
    auto* Room=S.FirstRoom;
    auto* Eye=S.FirstEye;
    for (int I=0;I<2;++I) {if (Encore) S.StopEncore(); else S.StopFirstTake();}
    assert(!IsValid(Room) && !IsValid(Eye));
    assert(!S.FirstAuthor && !S.FirstFriend && !S.FirstRoom && !S.FirstDeck && !S.SpareKey && !S.FirstEye);
    assert(S.FirstClock==-1. && S.FirstCut==-1 && !S.bFirstPaused && !S.Debut.Open() && !S.Remix.Open() && S.Player.Tick==Enabled);
}
static void Failures()
{
    APosadkaMode A;
    assert(!A.StartFirstTake());
    A.Debut.Start(Hero::Tsarev,false);
    A.Car=nullptr; assert(!A.StartFirstTake()); A.Car=&A.Player;
    A.Driver=nullptr; assert(!A.StartFirstTake()); A.Driver=&A.User;
    A.bGarage=true; assert(!A.StartFirstTake()); A.bGarage=false;
    A.bStoryDriving=true; assert(!A.StartFirstTake()); A.bStoryDriving=false;
    A.User.Owned=&A.External; assert(!A.StartFirstTake()); A.User.Owned=A.Car;
    A.User.View=&A.External; assert(!A.StartFirstTake() && !A.FirstRoom);
    for (auto F:{Fault::Room,Fault::Author,Fault::Friend,Fault::Prop,Fault::Key,Fault::Camera,Fault::View})
    {
        APosadkaMode S(F);
        S.Debut.Start(Hero::Tsarev,false);
        assert(!S.StartFirstTake());
        Stop(S);
        assert(!S.Lights && !S.Audio && !S.Stops && S.User.View==S.Car && !S.User.Cuts);
    }
    for (bool External:{false,true})
    {
        APosadkaMode S;
        S.Player.Tick=false;
        S.Debut.Start(Hero::Utyug,false);
        assert(S.StartFirstTake() && !S.StartFirstTake());
        if (External)
        {
            S.User.View=&S.External;
            assert(!S.UpdateFirstTake());
        }
        else assert(!S.Debut.Advance(.02,false,true,false)); // Backspace
        Stop(S,false);
        assert(S.User.View==(External ? &S.External:S.Car) && S.User.Cuts==(External ? 1:2));
        assert(S.Audio==1 && S.Lights==2 && S.Stops==1);
    }
}
static void Frame(const APosadkaMode& S)
{
    const bool Encore=S.Remix.Open();
    assert(Encore!=S.Debut.Open());
    const double T=Encore ? S.Remix.Time:S.Debut.Time;
    assert(!S.Player.Tick && S.User.View==&S.Device && S.FirstClock==T && S.Lights%2==1);
    const auto O=PosadkaFirst::Origin;
    const FVector Here{O.X,O.Y,O.Z};
    for (bool U:{false,true})
    {
        const auto& H=S.Room.Cast[U];
        const auto P=PosadkaFirst::Stage(U);
        assert(H.Solo==(Encore && S.Remix.Mix==PosadkaStory::Job::Broken));
        assert(H.Root==&S.Room.Root && H.Clock==float(T) && H.KeyHold==(Encore ? 0.f:S.Debut.KeyHold()) && H.Encore==Encore && H.Utug==U && H.Slot==(U ? 1:2));
        assert(H.Yaw==P.Yaw && (H.At-Here-FVector(P.X,P.Y,P.Z)).Size()<1e-6);
    }
    if (Encore) assert(!S.SpareKey && !S.Key.Root && !S.Key.Visible);
    else
    {
        const auto K=PosadkaFirst::Key(float(T),S.Debut.KeyHold());
        auto V=[](PosadkaRig::Vec P){return FVector(P.X,P.Y,P.Z);};
        assert(S.SpareKey==&S.Key && S.Key.Root==&S.Room.Root && S.Key.Visible && !S.Key.Updates);
        assert((S.Key.At-Here-V(K.At)).Size()<1e-5);
        assert((S.Key.Basis.X-V(K.X)).Size()<1e-5 && (S.Key.Basis.Y-V(K.Y)).Size()<1e-5);
    }
    const auto Shot=Encore ? PosadkaEncore::Camera(T):PosadkaFirst::Camera(T,S.Debut.KeyWait());
    const auto& Eye=S.Device;
    const auto& Lens=Eye.PostProcessSettings;
    assert(Shot.Cut==S.FirstCut && Eye.Axis && !Eye.bConstrainAspectRatio);
    const double W=S.User.Screen;
    const auto Gate=PosadkaFirst::Gate(W,1080);
    // After cropping the side bars the projected size must match the authored shot.
    constexpr double Half=std::numbers::pi/360.;
    assert((Gate.Side>0)==(W==3840) && (W!=1920 || Eye.Fov==float(Shot.Fov)));
    assert(std::abs(W/std::tan(Eye.Fov*Half)-(W-2.*Gate.Side)/std::tan(Shot.Fov*Half))<.002);
    assert(Lens.bOverride_DepthOfFieldFocalDistance && Lens.bOverride_DepthOfFieldFstop &&
           Lens.bOverride_DepthOfFieldSensorWidth && Lens.DepthOfFieldSensorWidth==36);
    assert(Lens.DepthOfFieldFstop==((Shot.Cut==3 || Shot.Cut==6) ? 6.3f:3.6f) && Lens.DepthOfFieldFocalDistance==float(Eye.Aim.Size()));
    auto World=[&](PosadkaFirst::Point P){return S.Room.Root.At+Here+FVector(P.X,P.Y,P.Z);};
    assert((Eye.At-World(Shot.Eye)).Size()<1e-6 && (Eye.At+Eye.Aim-World(Shot.Target)).Size()<1e-6);
    assert(S.Prop.Visible && std::abs(S.Prop.Top()-PosadkaStory::FirstDeck::KeyZ(T+(Encore ? 6.:0.)))<.0001);
}
static void Run(Hero Lead,int Hz,int Screen)
{
    APosadkaMode S;
    S.User.Screen=Screen;
    auto& D=S.Debut;
    D.Start(Lead,false);
    assert(S.StartFirstTake());
    Frame(S);
    const auto Initial=S.Prop.Moving.Vertices;
    const double Dt=1./Hz;
    int Calls=1;
    auto Step=[&]()
    {
        const int Updates=S.Prop.Updates;
        const bool Moving=D.Time>=5.4 || S.FirstClock>=5.4;
        assert(S.UpdateFirstTake());
        assert(S.Prop.Updates==Updates+int(Moving));
        ++Calls;
        Frame(S);
    };
    while (D.Time<6.6) {assert(D.Advance(Dt,false,false,false)); Step();}
    assert(D.Late() && S.FirstCut==4 && S.User.Cuts==5 && !S.Stops);
    assert(D.Advance(Dt,false,false,true)); // R after REC latched and reels started
    Step();
    assert(!D.Late() && D.Time==0. && D.Lead==Lead && S.Stops==1 && S.FirstCut==0);
    const auto& V=S.Prop.Moving.Vertices;
    assert(V.size()==Initial.size() && std::memcmp(V.data(),Initial.data(),V.size()*sizeof(V[0]))==0);
    const int Before=S.User.Cuts-1;
    assert(Before==5);
    int Held=0;
    FVector At,Start;
    while (D.Advance(Dt,D.Window() || (Screen==3840 && D.Time>=9.),false,false))
    {
        Step();
        if (D.WaitingKey())
        {
            if (!Held) {At=S.Key.At; Start=S.Device.At;}
            assert(S.FirstCut==6 && (At-S.Key.At).Size()<1.);
            if (Held>Hz/2) assert((S.Key.At.Y-At.Y)*(Lead==Hero::Tsarev ? -1:1)>.1);
            if (++Held==Hz) assert((Start-S.Device.At).Size()>1.);
        }
        assert(S.User.Cuts-Before==1+S.FirstCut && D.Lead==Lead);
    }
    assert(Screen==3840 ? Held>=Hz && D.Hesitated():!Held && !D.Hesitated());
    assert(S.FirstCut==7 && S.User.Cuts-Before==8 && S.Audio==Calls && S.Room.Count==2);
    Stop(S);
    assert(D.Good() && S.User.View==S.Car && S.User.Cuts==Before+9 && S.Stops==2 && S.Lights==2);
    std::printf("%s,%d,%d,%d,%d,%d,%d\n",Lead==Hero::Tsarev ? "Tsarev":"Utyug",Hz,Screen,Calls,S.Prop.Updates,S.User.Cuts-Before-1,S.Stops);
}
#include "Encore.inl"

// Exercise the real cafe stage at the boundary where TickCafe hands over a take.
// Lamp and component ownership is checked through their room, without emulating GC.
static void CafeFrame(const APosadkaMode& S)
{
    const auto& Take=S.Cafe;
    const auto& Root=S.Room.Root;
    const auto& Eye=S.Device;
    const auto Shot=PosadkaCafe::Camera(Take);
    assert(S.FirstRoom==&S.Room && S.FirstEye==&Eye && S.User.View==&Eye);
    assert(Root.Active && Root.At.X==0 && Root.At.Y==0 && Root.At.Z==-18000.);
    assert(!S.Player.Tick && S.FirstClock==Take.T && S.Lights%2==1 && S.ChapterSignal.Playing);
    assert(S.FirstFriend==&S.Room.Cast[0] && S.FirstAuthor==&S.Room.Cast[1]);
    assert(S.Room.Count==2 && S.FirstCut==Shot.Cut);
    for (bool Friend:{false,true})
    {
        const auto& H=Friend ? *S.FirstFriend:*S.FirstAuthor;
        const auto P=PosadkaCafe::Actor;
        assert(H.Root==&Root && H.Registered && H.Utug==Friend && H.Slot==PosadkaFirst::Costume(Friend));
        assert(H.Visible==(Friend!=Take.Author()) && (!H.Visible || H.Clock==float(Take.T)));
        assert(H.Yaw==P.Yaw && (H.At-FVector(P.X,P.Y,P.Z)).Size()<1e-6);
    }
    assert(S.FirstDeck==&S.Prop && S.SpareKey==&S.Key);
    assert(S.Prop.Root==&Root && S.Prop.Visible && !S.Prop.Updates && S.Prop.At.Size()==0.);
    assert(S.Key.Root==&Root && !S.Key.Updates);
    assert(S.Key.Visible==(!Take.Author() || Take.Return || Take.Actual()==1));
    if (Take.Return || Take.Pick==1)
    {
        const auto K=PosadkaCafe::KeyAt(Take);
        assert(S.Key.Yaw==90. && (S.Key.At-FVector(K.X,K.Y,K.Z)).Size()<1e-6);
    }
    else assert(S.Key.At.Size()==0. && S.Key.Yaw==0.);
    const auto& Lens=Eye.PostProcessSettings;
    assert(Eye.Axis && !Eye.bConstrainAspectRatio && Eye.Fov==float(PosadkaFirst::Gate(S.User.Screen,1080).Fov(Shot.Fov)));
    assert(Lens.bOverride_DepthOfFieldSensorWidth && Lens.DepthOfFieldSensorWidth==36);
    assert(Lens.bOverride_DepthOfFieldFstop && Lens.DepthOfFieldFstop==((Shot.Cut==2 || Shot.Cut==4) ? 6.3f:3.6f));
    assert(Lens.bOverride_DepthOfFieldFocalDistance && Lens.DepthOfFieldFocalDistance==float(Eye.Aim.Size()));
    auto World=[&](PosadkaFirst::Point P){return Root.At+FVector(P.X,P.Y,P.Z);};
    assert((Eye.At-World(Shot.Eye)).Size()<1e-6 && (Eye.At+Eye.Aim-World(Shot.Target)).Size()<1e-6);
}
static void StopCafeStage(APosadkaMode& S,bool Enabled=true)
{
    auto* Room=S.FirstRoom;
    auto* Eye=S.FirstEye;
    const bool Lit=S.FirstCut>=0;
    const int Stops=S.ChapterSignal.Calls;
    S.StopCafe();
    S.StopCafe();
    assert(!IsValid(Room) && !IsValid(Eye) && !S.Cafe.Open && !S.FirstRoom && !S.FirstEye);
    assert(!S.FirstAuthor && !S.FirstFriend && !S.FirstDeck && !S.SpareKey);
    assert(!S.bFirstPaused && S.Player.Tick==Enabled && S.FirstCut==-1 && S.FirstClock==-1.);
    assert(!S.ChapterSignal.Playing && S.ChapterSignal.Calls==Stops+int(Lit));
}
static void CafeFailures()
{
    {
        APosadkaMode S;
        S.Cafe={true,false,false,false,1};
        assert(S.StartCafe() && S.OwnsStage());
        S.StopRecording(false);
        assert(!S.OwnsStage());
        assert(!S.FirstRoom && !S.FirstEye && !S.bFirstPaused);
        assert(S.Lights==1 && !S.Stops && !S.Player.Tick);
    }
    APosadkaMode A;
    A.Cafe={true,false,false,false,2};
    A.Car=nullptr; assert(!A.StartCafe()); A.Car=&A.Player;
    A.Driver=nullptr; assert(!A.StartCafe()); A.Driver=&A.User;
    A.User.Owned=&A.External; assert(!A.StartCafe()); A.User.Owned=A.Car;
    A.User.View=&A.External; assert(!A.StartCafe() && !A.FirstRoom);
    for (auto F:{Fault::Room,Fault::Author,Fault::Friend,Fault::Prop,Fault::Key,Fault::Camera,Fault::View})
    {
        APosadkaMode S(F);
        S.Cafe={true,false,false,false,1};
        assert(!S.StartCafe());
        StopCafeStage(S);
        assert(!S.Lights && !S.Audio && !S.Stops && S.User.View==S.Car && !S.User.Cuts);
        S.Room.Root.Fail=Fault::None;
        S.User.Reject=false;
        S.Cafe={true,false,false,false,3};
        assert(S.StartCafe());
        CafeFrame(S);
        StopCafeStage(S);
    }
    for (auto F:{Fault::View,Fault::Author,Fault::Friend,Fault::Prop,Fault::Key})
    {
        APosadkaMode S;
        S.Player.Tick=false;
        S.Cafe={true,true,true,false,2};
        assert(S.StartCafe());
        CafeFrame(S);
        if (F==Fault::View) S.User.View=&S.External;
        if (F==Fault::Author) S.FirstAuthor->Alive=false;
        if (F==Fault::Friend) S.FirstFriend->Alive=false;
        if (F==Fault::Prop) S.FirstDeck->Alive=false;
        if (F==Fault::Key) S.SpareKey->Alive=false;
        assert(!S.UpdateCafe());
        StopCafeStage(S,false);
        assert(S.User.View==(F==Fault::View ? &S.External:S.Car) && S.User.Cuts==(F==Fault::View ? 1:2));
        assert(!S.Audio && S.Lights==2 && S.Stops==1);
    }
}
static void RunCafe(int Pick,bool Return,int Hz,int Width)
{
    APosadkaMode S;
    S.User.Screen=Width;
    auto& Take=S.Cafe;
    Take={true,Return,Width==3840,false,Pick};
    assert(S.StartCafe() && !S.StartCafe());
    CafeFrame(S);
    static const auto Backdrop=PosadkaCafe::Backdrop().Indices.size();
    static const auto Key=PosadkaFirst::BoxKey::Build().Indices.size();
    static const auto Recorder=PosadkaCafe::Recorder().Indices.size();
    assert(Key!=Recorder && S.Prop.Indices==Backdrop && S.Key.Indices==(Return || Pick==1 ? Key:Recorder));
    assert(S.Room.LampCount==std::size(PosadkaCafe::Light));
    for (std::size_t I=0;I<S.Room.LampCount;++I)
    {
        const auto& L=S.Room.Lamps[I];
        const auto& P=PosadkaCafe::Light[I];
        assert(L.Active && L.Root==&S.Room.Root && L.Movable && L.Lumens && L.Shadows==P.Shadow);
        assert((L.At-FVector(P.X,P.Y,P.Z)).Size()<1e-6 && (L.Aim-FVector(P.AimX,P.AimY,P.AimZ)).Size()<1e-6);
        assert(L.Power==P.Lumens && L.Width==P.Width && L.Height==P.Height && L.Range==P.Range);
        assert(L.Color.R==P.R && L.Color.G==P.G && L.Color.B==P.B);
    }
    const double Dt=1./Hz;
    while (Take.T<8.)
    {
        assert(!Take.Advance(Dt,Take.Window()) && S.UpdateCafe());
        CafeFrame(S);
    }
    assert(Take.Hit && S.FirstCut==5 && S.User.Cuts==6);
    const int Before=S.User.Cuts;
    Take.T=0.; Take.Hit=false; // R in TickCafe
    assert(S.UpdateCafe() && S.User.Cuts==Before+1 && S.FirstCut==0);
    CafeFrame(S);
    while (!Take.Advance(Dt,Width==3840 && Take.Window()))
    {
        assert(S.UpdateCafe() && S.User.Cuts==Before+1+S.FirstCut);
        CafeFrame(S);
    }
    assert(Take.Hit==(Width==3840) && S.FirstCut==5 && S.User.Cuts==Before+6);
    StopCafeStage(S);
    assert(S.User.View==S.Car && S.User.Cuts==Before+7 && S.Lights==2 && S.Stops==1);
}

int main()
{
    Failures();
    EncoreFailures();
    CafeFailures();
    for (int Pick:{1,2,3}) for (bool Return:{false,true}) for (int Hz:{30,60,120})
        for (int W:{1920,3840}) RunCafe(Pick,Return,Hz,W);
    std::fprintf(stderr,"Cafe stage OK, 36 runs with rewind, 7 creation failures and 5 interruptions\n");
    std::puts("lead,hz,width,frames_including_retry,section1_updates,cuts_complete_pass,audio_stops");
    for (Hero H:{Hero::Tsarev,Hero::Utyug}) for (int Hz:{30,60,120}) for (int W:{1920,3840}) Run(H,Hz,W);
    for (Job Result:{Job::Kept,Job::Broken}) for (int Hz:{30,60,120})
        for (int W:{1920,3840}) RunEncore(Result,Hz,W);
}
