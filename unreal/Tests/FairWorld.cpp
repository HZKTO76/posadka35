// bash Tests/FairWorld.sh Saved/FairWorld
#include "PosadkaFair.h"
#include "PosadkaFairStall.h"
#include "PosadkaRiverProps.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <type_traits>

namespace FairTest=PosadkaFair;
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    static const FVector ZeroVector;
    FVector operator+(FVector B) const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B) const{return {X-B.X,Y-B.Y,Z-B.Z};}
    double Size() const{return std::hypot(X,Y,Z);}
    FVector Rotation() const{return *this;}
    static double DistSquared2D(FVector A,FVector B){const auto D=A-B;return D.X*D.X+D.Y*D.Y;}
};
const FVector FVector::ZeroVector{};
static FVector WorldPoint(FairTest::Mark M){return {M.X*100.,M.Y*100.,M.Z*100.};}
static bool Near(FVector A,FVector B){return (A-B).Size()<.0001;}
struct FRotator
{
    double Pitch=0.,Yaw=0.,Roll=0.;
    FVector RotateVector(FVector V) const
    {
        const double A=Yaw*std::acos(-1.)/180.,C=std::cos(A),S=std::sin(A);
        return {C*V.X-S*V.Y,S*V.X+C*V.Y,V.Z};
    }
};
struct FLinearColor{float R,G,B;};
enum class EComponentMobility{Movable};
enum class ELightUnits{Lumens};
enum class ECollisionEnabled{QueryOnly};
enum {AspectRatio_MaintainXFOV,ECR_Block};
template<class T> bool IsValid(const T* A){return A && A->Alive;}
struct AActor;
class USceneComponent
{
public:
    AActor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    FVector Location;
    FRotator Turn;
    bool Alive=true,Visible=true,Registered=false;
    void SetWorldLocation(FVector V){assert(!Parent);Location=V;}
    void RegisterComponent(){assert(!Registered && Owner);Registered=true;}
    void SetupAttachment(USceneComponent* P){assert(IsValid(P) && P->Registered && P->Owner==Owner);Parent=P;}
    void SetRelativeLocation(FVector V){assert(Parent && Alive);Location=V;}
    void SetRelativeLocationAndRotation(FVector V,FRotator A){SetRelativeLocation(V);Turn=A;}
    void SetVisibility(bool B){assert(Alive && Registered);Visible=B;}
};
class UProceduralMeshComponent:public USceneComponent{public: size_t Triangles=0;};
struct UBoxComponent:USceneComponent
{
    FVector Half;
    bool Blocking=false;
    void InitBoxExtent(FVector V){Half=V;}
    void SetCollisionEnabled(ECollisionEnabled M){assert(M==ECollisionEnabled::QueryOnly);}
    void SetCollisionResponseToAllChannels(int M){Blocking=M==ECR_Block;}
};
struct UPointLightComponent:USceneComponent
{
    bool Shadow=false;
    float Power=0.f;
    void SetMobility(EComponentMobility){}
    void SetSourceRadius(float V){assert(V>0.f);}
    void SetIntensityUnits(ELightUnits){}
    void SetAttenuationRadius(float V){assert(V>0.f);}
    void SetLightColor(FLinearColor){}
    void SetIntensity(float V){Power=V;}
    void SetCastShadows(bool On){Shadow=On;}
};
struct AActor
{
    bool Alive=true,Parked=false,bGrounded=true;
    int FailAt=-1;
    struct {double YawRate=0.;} Drive;
    FVector Speed,Up{0.,0.,1.};
    USceneComponent Base;
    UBoxComponent Box;
    std::deque<UPointLightComponent> Lamps;
    std::deque<UProceduralMeshComponent> Parts;
    bool IsParked() const{return Parked;}
    FVector GetVelocity() const{return Speed;}
    FVector GetActorUpVector() const{return Up;}
    FVector GetActorLocation() const{return Base.Location;}
    void SetRootComponent(USceneComponent* P){assert(P==&Base);}
    void Destroy()
    {
        assert(Alive); Alive=Base.Alive=Box.Alive=false;
        for (auto& P:Lamps) P.Alive=false;
        for (auto& P:Parts) P.Alive=false;
    }
};
template<class T> T* NewObject(AActor* A)
{
    assert(IsValid(A));
    T* P;
    if constexpr(std::is_same_v<T,USceneComponent>) P=&A->Base;
    else if constexpr(std::is_same_v<T,UBoxComponent>) P=&A->Box;
    else P=&A->Lamps.emplace_back();
    P->Owner=A;
    return P;
}
UProceduralMeshComponent* PosadkaStory::MakeProp(USceneComponent* Root,const Handset::Mesh& Model,
                                                 const Handset::Mesh* Moving)
{
    assert(!Moving && IsValid(Root) && !Model.Indices.empty() && Model.Indices.size()%3==0);
    auto* A=Root->Owner;
    if (int(A->Parts.size())==A->FailAt) return nullptr;
    auto& P=A->Parts.emplace_back();
    P.Owner=A;
    P.Triangles=Model.Indices.size()/3;
    P.SetupAttachment(Root);
    P.RegisterComponent();
    return &P;
}
struct ACameraActor:AActor
{
    bool bConstrainAspectRatio=false,Horizontal=false;
    float Ratio=0.f,Fov=0.f;
    FVector Axis;
    void SetAspectRatio(float R){Ratio=R;}
    void SetAspectRatioAxisConstraint(int V){Horizontal=V==AspectRatio_MaintainXFOV;}
    void SetFieldOfView(float V){Fov=V;}
    ACameraActor* GetCameraComponent(){return this;}
    void SetActorLocationAndRotation(FVector Eye,FVector Dir){Base.Location=Eye;Axis=Dir;}
};
struct Stage
{
    bool FailCamera=false,FailBooth=false;
    int FailAt=-1;
    std::deque<AActor> Grounds;
    std::deque<ACameraActor> Cameras;
    template<class T> T* SpawnActor()
    {
        if constexpr(std::is_same_v<T,ACameraActor>) return FailCamera ? nullptr:&Cameras.emplace_back();
        else
        {
            if (FailBooth) return nullptr;
            auto& G=Grounds.emplace_back();
            G.FailAt=FailAt;
            return &G;
        }
    }
};
struct Controller
{
    AActor *Pawn=nullptr,*View=nullptr;
    bool Alive=true,Refuse=false;
    int Cuts=0;
    Controller* PlayerCameraManager=this;
    AActor* GetPawn() const{return Pawn;}
    AActor* GetViewTarget() const{return View;}
    void SetViewTarget(AActor* A){assert(IsValid(A));if (!Refuse) View=A;}
    void SetGameCameraCutThisFrame(){++Cuts;}
};
struct Weak
{
    AActor* P=nullptr;
    bool IsValid() const{return ::IsValid(P);}
    AActor* Get() const{return P;}
    void operator=(AActor* A){P=A;}
    void Reset(){P=nullptr;}
};
struct APosadkaMode
{
    Controller User;
    Stage Scene;
    AActor Auto,Foot;
    Controller* Driver=&User;
    AActor *Car=&Auto,*Walker=nullptr,*FairGround=nullptr;
    ACameraActor* FairCamera=nullptr;
    UProceduralMeshComponent* FairBag=nullptr;
    Weak FairReturn;
    bool bChapters=true,bGarage=false,bMap=false,NoWorld=false;
    int FairCut=-1,Stops=0;
    struct {PosadkaChapters::Reading Book;} Chapters;
    FairTest::Trip Fair;
    APosadkaMode()
    {
        User.View=User.Pawn=Car;
        Auto.Base.Location={FairTest::Road::Lift.X*100.,FairTest::Road::Lift.Y*100.,132.};
        Chapters.Book.Page=31;Chapters.Book.Choice[26]=Chapters.Book.Choice[30]=1;
        Fair.Pilot=1;Fair.Cut(FairTest::Phase::Arrival);
    }
    void StopFairSound(){++Stops;}
    Stage* GetWorld(){return NoWorld ? nullptr:&Scene;}
    bool CanPassKey() const{return User.View==Car && User.Pawn==Car && Car->GetVelocity().Size()*.036<1.;}
    bool FairStopped() const;
    void CloseFairView();
    void ClearFairWorld();
    void UpdateFairWorld();
};

#include "FairWorld.inl"

static void Verify(APosadkaMode& M)
{
    using namespace PosadkaFair;
    M.UpdateFairWorld();
    auto* G=M.FairGround;
    assert(IsValid(G) && G->Parts.size()==2 && G->Base.Registered && G->Box.Registered && G->Box.Blocking);
    assert(G->Lamps.size()==2 && Near(G->Base.Location,WorldPoint(Counter)));
    for (const auto& L:G->Lamps) assert(L.Registered && L.Alive && L.Power>0.f);
    assert(G->Lamps[0].Shadow && !G->Lamps[1].Shadow);
    assert(Near(G->Box.Half,{97.,153.,133.}) && G->Box.Turn.Yaw==Yaw);
    assert(G->Parts.front().Turn.Yaw==Yaw && M.FairBag==&G->Parts.back());
    assert(M.FairBag->Turn.Yaw==Yaw && Near(M.FairBag->Location+G->Base.Location,WorldPoint(Bag)));
    assert(M.FairBag->Visible==(!M.Fair.Away() || M.Fair.Route==1));
    if (M.Fair.Local())
    {
        auto* E=M.FairCamera;
        assert(IsValid(E) && M.User.View==E && M.User.Pawn==M.Car && M.FairStopped());
        assert(E->Horizontal && E->bConstrainAspectRatio && E->Ratio==2.39f);
        const int Cut=Shot(M.Fair);
        const auto Eye=WorldPoint(Cut ? Close:Wide);
        assert(M.FairCut==Cut && Near(E->Base.Location,Eye));
        assert(Near(E->Axis,WorldPoint(Cut ? Grip:Aim)-Eye) && E->Fov==(Cut ? 38.f:96.f));
    }
    else assert(!M.FairCamera && M.FairCut==-1 && M.User.View==M.Car && !M.FairReturn.Get());
}

static void Run(int Hz,int Route,int Pilot)
{
    using namespace PosadkaFair;
    APosadkaMode M;
    auto& V=M.Fair;
    V.Pilot=Pilot;
    V.Cut(Phase::Out);
    Verify(M);
    V.Cut(Phase::Arrival);
    int Frames=0;
    auto Tick=[&](bool Press)
    {
        assert(++Frames<Hz*10);
        V.Advance(1./Hz,Press);Verify(M);
    };
    while (V.Now==Phase::Arrival) Tick(false);
    assert(V.Now==Phase::Decide && V.Choose(M.Chapters.Book,std::min(Route,3)));
    Verify(M);
    if (Route>=3)
    {
        assert(V.Now==Phase::Split && M.FairCut==1);
        assert(V.Choose(M.Chapters.Book,Route-2));
        Verify(M);
    }
    assert(V.Now==Phase::Call && V.Route==Route);
    while (V.Now==Phase::Call) Tick(false);
    assert(V.Now==Phase::Miss);
    Tick(true);
    while (V.T<V.Cue()) Tick(false);
    Tick(true);
    assert(V.Now==Phase::Loaded && V.Choice()==std::min(3,Route));
    while (V.Now==Phase::Loaded) Tick(false);
    assert(V.Now==Phase::Run && M.Scene.Grounds.size()==1 && M.Scene.Cameras.size()==1);
    auto* G=M.FairGround;
    std::printf("%d,%d,%d,%d,%d,%d,%zu,%zu\n",Hz,Pilot,Route,Frames,M.User.Cuts,
                int(M.FairBag->Visible),G->Parts.front().Triangles,G->Parts.back().Triangles);
    M.Chapters.Book.Page=32;M.UpdateFairWorld();
    assert(!G->Alive && !M.FairGround && !M.FairBag && M.Stops);
    M.ClearFairWorld();
}

static void RecoverView()
{
    for (double T:{0.,1.5})
    {
        APosadkaMode M;
        M.Fair.T=T; // Общий план и крупный план сумки при подъезде.
        Verify(M);
        auto* G=M.FairGround;
        auto* E=M.FairCamera;
        E->Destroy();
        M.User.View=M.Car;
        assert(M.FairStopped());
        Verify(M);
        assert(M.FairCamera!=E && M.User.Cuts==2 && M.FairGround==G);
        Verify(M);
        assert(M.User.Cuts==2 && M.Scene.Cameras.size()==2);

        // После сборки мусора ссылка UPROPERTY уже обнулена. Даже при
        // отказе SpawnActor не должно остаться данных от прежнего плана.
        M.FairCamera->Destroy();
        M.FairCamera=nullptr;
        M.User.View=M.Car;
        M.Scene.FailCamera=true;
        M.UpdateFairWorld();
        assert(!M.FairCamera && M.FairCut==-1 && !M.FairReturn.Get() && M.User.View==M.Car);
        M.Scene.FailCamera=false;
        Verify(M);
        assert(M.User.Cuts==3 && M.FairGround==G);

        // На месте потерянного прилавка нельзя продолжать снимать пустую дорогу.
        E=M.FairCamera;
        G->Destroy();
        M.Scene.FailBooth=true;
        M.UpdateFairWorld();
        assert(!M.FairGround && !M.FairBag && !M.FairCamera && !E->Alive);
        assert(M.FairCut==-1 && !M.FairReturn.Get() && M.User.View==M.Car && M.User.Cuts==4);
        M.Scene.FailBooth=false;
        Verify(M);
        assert(M.FairGround!=G && M.User.Cuts==5);
    }
}

static void Faults()
{
    APosadkaMode M;
    auto& S=M.Scene;
    M.NoWorld=true;M.UpdateFairWorld();assert(!M.FairGround);M.NoWorld=false;
    S.FailBooth=true;M.UpdateFairWorld();assert(!M.FairGround);S.FailBooth=false;
    for (int I:{0,1})
    {
        S.FailAt=I;M.UpdateFairWorld();
        assert(!M.FairGround && !M.FairBag && !S.Grounds.back().Alive && !M.FairCamera);
    }
    S.FailAt=-1;
    const auto Lift=M.Auto.Base.Location;
    M.Auto.Base.Location=WorldPoint(FairTest::Counter);
    M.UpdateFairWorld();assert(!M.FairGround);
    M.Auto.Base.Location.X+=30100.;M.UpdateFairWorld();assert(!M.FairGround);
    M.Auto.Base.Location=Lift;
    M.Foot.Base.Location=WorldPoint(FairTest::Counter);M.Walker=&M.Foot;
    M.UpdateFairWorld();assert(!M.FairGround && !M.FairStopped());M.Walker=nullptr;
    S.FailCamera=true;M.UpdateFairWorld();
    assert(M.FairGround && !M.FairCamera && M.User.View==M.Car);
    S.FailCamera=false;M.User.Refuse=true;M.UpdateFairWorld();
    assert(!M.FairCamera && !S.Cameras.back().Alive && M.User.View==M.Car);
    M.User.Refuse=false;
    auto Lost=[&]()
    {
        auto* E=M.FairCamera;assert(IsValid(E));
        M.UpdateFairWorld();
        assert(!M.FairCamera && !E->Alive && M.User.View==M.Car && !M.FairReturn.Get());
    };
    Verify(M);M.bMap=true;Lost();M.bMap=false;
    Verify(M);M.bGarage=true;Lost();M.bGarage=false;
    Verify(M);M.Auto.Speed.X=28.;Lost();M.Auto.Speed.X=0.;
    Verify(M);M.Auto.Drive.YawRate=.15;Lost();M.Auto.Drive.YawRate=0.;
    Verify(M);M.Auto.Up.Z=.84;Lost();M.Auto.Up.Z=1.;
    Verify(M);M.Auto.bGrounded=false;Lost();M.Auto.bGrounded=true;
    Verify(M);M.User.View=&M.Foot;M.UpdateFairWorld();
    assert(!M.FairCamera && M.User.View==&M.Foot);
    M.User.View=M.Car;
    Verify(M);M.bChapters=false;Lost();
    assert(!M.FairGround && !M.FairBag && M.Stops);
}

int main()
{
    Faults();
    RecoverView();
    std::puts("hz,pilot,route,frames,cuts,bag_visible,stall_triangles,cash_triangles");
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (int Route:{1,2,3,4}) Run(Hz,Route,Pilot);
}
