// Tests/RiverShot.sh извлекает игровую логику. Вместо UE записываем
// команды компонентам и результат трассировки, не выводим изображение.
#include "PosadkaRiver.h"
#include "PosadkaSmoke.h"
#include "PosadkaEarlyChoice.h"
#include <cassert>
#include <cstdio>

namespace PosadkaRiver { enum class Cue { Weak,Cable,Start,Locker,Keys,Warning,Ambush,Tap }; }
struct FRotator { double Pitch{},Yaw{},Roll{}; };
struct FVector
{
    double X{},Y{},Z{};
    bool operator==(const FVector&) const=default;
    FVector operator-(FVector V) const {return {X-V.X,Y-V.Y,Z-V.Z};}
    double Size() const {return std::hypot(X,Y,Z);}
    FRotator Rotation() const {return {std::atan2(Z,std::hypot(X,Y)),std::atan2(Y,X),0.};}
    FVector TransformPositionNoScale(FVector P) const {return {X-P.Y,Y+P.X,Z+P.Z};}
};
struct FMinimalViewInfo
{
    FVector Location; FRotator Rotation;
    float FOV{},AspectRatio{}; bool bConstrainAspectRatio{};
};
struct Part
{
    FVector At; FRotator Rot; bool Visible=true;
    FVector GetActorTransform() const {return At;}
    void SetRelativeRotation(FRotator R) {Rot=R;}
    void SetRelativeLocation(FVector L) {At=L;}
    bool IsVisible() const {return Visible;}
    void SetVisibility(bool B,bool=true) {Visible=B;}
    void ShowForShot() {Visible=true;}
};
bool IsValid(const void* P) {return P!=nullptr;}
#define SCENE_QUERY_STAT(Name) 0
struct FQuat { enum {Identity}; };
enum {ECC_Camera};
struct FCollisionShape {static float MakeSphere(float R){return R;}};
struct FCollisionQueryParams
{
    const Part* Ignore=nullptr;
    FCollisionQueryParams(int,bool,const void*) {}
    void AddIgnoredActor(const Part* P){Ignore=P;}
};
struct APosadkaMode;
struct Stage
{
    APosadkaMode* Mode{};
    double Clock=.1;
    bool Blocked=false;
    double GetTimeSeconds() const {return Clock;}
    template<class T> T* GetAuthGameMode() {return Mode;}
    bool SweepTestByChannel(FVector,FVector,int,int,float Radius,FCollisionQueryParams Q)
    {
        assert(Radius==5.f && Q.Ignore);
        return Blocked;
    }
};
struct APosadkaWalker
{
    Stage* World; Part* Hero; bool bRiverBlocked=false;
    Stage* GetWorld() {return World;}
    bool RiverCamera(FMinimalViewInfo&);
    bool bYardBlocked=false;
    bool YardCamera(FMinimalViewInfo&);
    void Shoulder(FVector,double);
};
enum class EKeys {None,One,Two,Three,E,Enter,I,R,Tab,F6,PageDown,F,G,M,BackSpace};
using FKey=EKeys;
namespace PosadkaLineup {enum {Torp};}
struct Input
{
    FKey Key=FKey::None;
    bool Overturned=false;
    Input TyreState() const {return *this;}
    Input* GetPawn() {return this;}
    bool WasInputKeyJustPressed(FKey K) const {return Key==K;}
    bool IsInputKeyDown(FKey K) const {return Key==K;}
};
struct APosadkaMode
{
    Stage World{this};
    Stage* GetWorld() {return &World;}
    Part Bus,Store,Pier,Door,Bag,Plank,Lamps;
    Part *StrandedBus=&Bus,*RiverStore=&Store,*RiverPier=&Pier,*RiverLamps=&Lamps;
    Part *StoreDoor=&Door,*StoreBag=&Bag,*RiverPlank=&Plank;
    APosadkaWalker* Walker=nullptr;
    bool bChapters=true,bMap=false,bGarage=false;
    PosadkaRiver::Visit River;
    PosadkaSmoke::Yard AshYard;
    Part* YardFence=&Door;
    struct {PosadkaChapters::Reading Book;} Chapters;
    Input Keys,*Car=&Keys,*Driver=&Keys;
    int Variant=PosadkaLineup::Torp;
    struct {int Stars=0;} Pursuit;
    bool ChapterRole() const {return true;}
    bool CanPassKey() const {return true;}
    void StopRowSound() {}
    void RiverSound(PosadkaRiver::Cue) {}
    void SaveChapters() {assert(false);}
    bool TickRiver(float);
    void PoseRiver();
};
#include "RiverShot.inl"

static void Run(int Hz)
{
    using namespace PosadkaRiver;
    APosadkaMode M;
    Part Hero;
    APosadkaWalker W{&M.World,&Hero};
    auto& V=M.River;
    auto& B=M.Chapters.Book;
    B.Page=15; V.Ready=V.Stopped=true;
    const auto Step=[&](FKey K)
    {
        M.Keys.Key=K;
        assert(M.TickRiver(1.f/Hz));
        M.PoseRiver();
    };
    Step(FKey::E); assert(M.Lamps.Visible);
    M.World.Clock=.5; M.PoseRiver(); assert(!M.Lamps.Visible);
    M.World.Clock=.1;
    V.T=1.8; Step(FKey::E); V.T=1.2; Step(FKey::None);
    assert(V.Moving && !M.Lamps.Visible);
    V.T=2.4; Step(FKey::None); assert(V.Now==Beat::Review && !M.Lamps.Visible);
    Step(FKey::R); assert(!V.Moving && M.Lamps.Visible);

    M.Walker=&W; V.EndM=5.; V.NearDoor=V.AtRamp=true;
    M.Store.At={123.,-205.,80.}; M.Pier.At={523.,-205.,80.};
    B.Choice[15]=1;
    FMinimalViewInfo View;
    for (int PageNo:{16,17})
    {
        B.Page=PageNo;
        const bool Locker=PageNo==16;
        V.Start(Beat::Street); Step(FKey::E);
        assert(!M.Lamps.Visible);
        M.World.Blocked=true;
        assert(!W.RiverCamera(View) && W.bRiverBlocked && Hero.Visible);
        M.World.Blocked=false;
        Step(FKey::None);
        assert(!W.RiverCamera(View)); // Не дёргать камеру между двумя планами.
        Step(FKey::R);
        assert(W.RiverCamera(View) && !W.bRiverBlocked && !Hero.Visible);
        int Kicks=0;
        for (int I=1;I<=(Locker ? 44:36)*Hz/10;++I)
        {
            const bool Hit=Locker ? I==3*Hz || I==33*Hz/10:I==19*Hz/10;
            Step(Hit ? FKey::E:FKey::None);
            assert(W.RiverCamera(View) && !Hero.Visible);
            const auto F=V.Frame();
            const auto Root=Locker ? M.Store.At:M.Pier.At;
            const auto Aim=Root.TransformPositionNoScale({F.A,F.B,F.C});
            assert(View.Location==Root.TransformPositionNoScale({F.X,F.Y,F.Z}));
            const auto Angle=(Aim-View.Location).Rotation();
            assert(View.Rotation.Yaw==Angle.Yaw && View.Rotation.Pitch==Angle.Pitch);
            assert(View.FOV==F.Fov && View.bConstrainAspectRatio && View.AspectRatio==2.39f);
            assert(M.Door.Rot.Yaw==-98.*V.Door(PageNo) && M.Bag.Visible==V.HasBag(PageNo));
            assert(M.Bag.At==FVector(44.*V.LiftBag(),0.,V.BagHeight()));
            if (Locker && (I==3*Hz+Hz/15 || I==33*Hz/10+Hz/15) && M.Door.Rot.Yaw> -97.) ++Kicks;
            if (!Locker)
            {
                assert(M.Plank.Rot.Pitch==V.Tilt());
                assert(View.Location.Z==Root.Z+(151.-M.Plank.Rot.Pitch*.19));
            }
        }
        if (Locker) assert(Kicks==2 && V.Count==2 && !M.Bag.Visible);
        else assert(V.Moving && M.Plank.Rot.Pitch==0.);
        Step(FKey::R);
        assert(!V.T && !V.Count && !V.Moving && W.RiverCamera(View));
        if (Locker) assert(!M.Door.Rot.Yaw && M.Bag.Visible && M.Bag.At==FVector{});
        else
        {
            V.T=2.; Step(FKey::None); assert(M.Plank.Rot.Pitch>10.);
            Step(FKey::R); assert(W.RiverCamera(View));
            assert(!M.Plank.Rot.Pitch && View.Location.Z==M.Pier.At.Z+151.);
        }
        V.T=(Locker ? 4.85:3.8)-.5/Hz; Step(FKey::None);
        assert(V.Now==Beat::Review && !W.RiverCamera(View));
        if (!Locker) assert(M.Plank.Rot.Pitch==22.);
        W.Shoulder({100.,0.,0.},.4); assert(!Hero.Visible);
        W.Shoulder({100.,0.,0.},1.); assert(Hero.Visible);
    }
    auto& Yard=M.AshYard;
    using Gate=PosadkaSmoke::Step;
    Yard.AtGate=Yard.Ready=true;
    Yard.Start(Gate::Listen);
    M.World.Blocked=true;
    assert(!W.YardCamera(View) && W.bYardBlocked);
    M.World.Blocked=false;
    Yard.T=.55;
    assert(!W.YardCamera(View));
    Yard.Start(Gate::Hold);
    Yard.T=.2;
    Yard.Start(Gate::Miss);
    assert(!W.YardCamera(View));
    Yard.Start(Gate::Listen);
    assert(W.YardCamera(View) && !W.bYardBlocked && View.FOV==44.f);
    Yard.T=.55;
    Yard.Start(Gate::Hold);
    for (int I=0;I<Hz;++I)
    {
        Yard.T=double(I)/Hz;
        const auto Shot=Yard.Frame();
        assert(W.YardCamera(View) && View.Location==M.Door.At.TransformPositionNoScale({Shot.X,Shot.Y,Shot.Z}));
    }
    Yard.Start(Gate::Swing);
    assert(W.YardCamera(View) && View.FOV==73.f && Yard.Roll()==-26.);
    Yard.Start(Gate::Lead);
    assert(!W.YardCamera(View));
    std::printf("%d Hz: hazards, obstruction, two knocks, bag, ramp, gate, camera, R and review OK\n",Hz);
}
int main(){for (int Hz:{30,60,120}) Run(Hz);}
