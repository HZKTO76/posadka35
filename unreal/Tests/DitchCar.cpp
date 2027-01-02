// Из unreal/ — bash Tests/DitchCar.sh /tmp/ditch
// Подменены акторы, загрузка ресурсов и лучи к наклонной плоскости.
// Методы Mode и CivilCar извлечены из исходников игры.
#include "PosadkaDitch.h"
#include "PosadkaDitchPose.h"
#include "PosadkaShotRelease.h"
#include "PosadkaLineup.h"
#include "PosadkaTraffic.h"
#include "PosadkaCivilSuspension.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <numbers>
#include <string>

using int32=int;
using FName=const char*;
using FString=std::string;
constexpr int INDEX_NONE=-1, ECC_WorldStatic=1;
constexpr double UE_DOUBLE_PI=std::numbers::pi;
#define TEXT(x) x
#define SCENE_QUERY_STAT(x) 0

template<class T> using TSharedPtr=std::shared_ptr<T>;
template<class T> struct TArray:std::vector<T>
{
    bool IsValidIndex(int I) const {return I>=0 && std::size_t(I)<this->size();}
    void Reset(){this->clear();}
    void Add(T V){this->push_back(V);}
    int Num() const {return int(this->size());}
    template<class F> int IndexOfByPredicate(F Compare) const
    {
        auto It=std::find_if(this->begin(),this->end(),Compare);
        return It==this->end() ? INDEX_NONE:int(It-this->begin());
    }
    int IndexOfByKey(T V) const
    {
        auto It=std::find(this->begin(),this->end(),V);
        return It==this->end() ? INDEX_NONE:int(It-this->begin());
    }
};
struct FJsonObject;
struct FJsonValue
{
    TSharedPtr<FJsonObject> Body;
    bool TryGetObject(const TSharedPtr<FJsonObject>*& O) const { O=&Body;return bool(Body); }
};
struct FJsonObject
{
    TArray<TSharedPtr<FJsonValue>> Fleet;
    FString Key="klassik";
    bool TryGetArrayField(FString Name,const decltype(Fleet)*& P) const {P=&Fleet;return Name=="vehicles";}
    bool TryGetStringField(FString Name,FString& S) const {S=Key;return Name=="body";}
};
namespace FMath
{
    bool IsFinite(double V){return std::isfinite(V);}
    template<class T> T Abs(T V){return std::abs(V);}
    double Clamp(double X,double A,double B){return std::clamp(X,A,B);}
    double RadiansToDegrees(double A){return A*180/UE_DOUBLE_PI;}
    double Atan2(double Y,double X){return std::atan2(Y,X);}
    double Cos(double A){return std::cos(A);}
    double Sin(double A){return std::sin(A);}
    double Tan(double A){return std::tan(A);}
    double Exp(double A){return std::exp(A);}
}
struct FVector
{
    double X=0,Y=0,Z=0;
    static const FVector ZeroVector,UpVector,RightVector;
    FVector operator+(FVector A) const {return {X+A.X,Y+A.Y,Z+A.Z};}
    FVector operator-(FVector A) const {return {X-A.X,Y-A.Y,Z-A.Z};}
    FVector operator*(double S) const {return {X*S,Y*S,Z*S};}
    static double DotProduct(FVector A,FVector B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
    FVector Cross(FVector V) const {return {Y*V.Z-Z*V.Y,Z*V.X-X*V.Z,X*V.Y-Y*V.X};}
    static double DistSquared2D(FVector A,FVector B){return std::pow(A.X-B.X,2)+std::pow(A.Y-B.Y,2);}
    static double Dist(FVector A,FVector B){return std::sqrt(DotProduct(A-B,A-B));}
};
const FVector FVector::ZeroVector{}, FVector::UpVector{0,0,1},FVector::RightVector{0,1,0};
struct FQuat
{
    FVector V;
    double S=1;
    FQuat()=default;
    FQuat(FVector Axis,double Angle):V(Axis*std::sin(Angle/2)),S(std::cos(Angle/2)){}
    FQuat operator*(FQuat B) const
    {
        FQuat Q;
        Q.V=B.V*S+V*B.S+V.Cross(B.V);
        Q.S=S*B.S-FVector::DotProduct(V,B.V);
        return Q;
    }
    FVector RotateVector(FVector A) const {return A+V.Cross(A*S+V.Cross(A))*2;}
    bool Equals(FQuat Q,double Tolerance) const
    {
        return std::abs(S-Q.S)<Tolerance && FVector::Dist(V,Q.V)<Tolerance;
    }
    FVector GetUpVector() const {return RotateVector(FVector::UpVector);}
};
struct FRotator
{
    double P,Y,R;
    FQuat Quaternion() const
    {
        constexpr double K=UE_DOUBLE_PI/180.;
        return FQuat({0,0,1},Y*K)*FQuat({0,1,0},-P*K)*FQuat({1,0,0},-R*K);
    }
};

struct APosadkaCivilCar;
struct FCollisionQueryParams {int Stat;bool Complex;APosadkaCivilCar* Ignored;};
struct FCollisionObjectQueryParams {int Channel;};
struct FHitResult {FVector ImpactNormal{0.,0.,1.},ImpactPoint{};};
struct World
{
    double Now=0;
    bool Spawn=true,Build=true,Paint=true,Mount=true;
    int Supports=4,Rays=0,Spawns=0,Builds=0;
    std::unique_ptr<APosadkaCivilCar> Actor;
    double GetTimeSeconds() const {return Now;}
    template<class T> T* SpawnActor();
    World* GetFirstPlayerController(){return nullptr;}
    World* GetViewTarget(){return nullptr;}
    FVector GetActorLocation() const {return {};}
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        FCollisionObjectQueryParams Object,FCollisionQueryParams Params)
    {
        assert(Object.Channel==ECC_WorldStatic && Params.Complex && Params.Ignored==Actor.get());
        assert(A.X==B.X && A.Y==B.Y && A.Z>B.Z);
        Hit.ImpactPoint={A.X,A.Y,42.+.03*(A.X-4100.)-.02*(A.Y+69100.)};
        return (Rays++%4)<Supports;
    }
};
struct UMaterialInterface
{
    int Id=-1;
    float Emission=0;
    int Writes=0;
    void SetScalarParameterValue(FName Key,float E){assert(FString(Key)=="Emission");Emission=E;++Writes;}
};
struct UStaticMesh
{
    struct Material {UMaterialInterface* MaterialInterface;};
    TArray<Material> Slots;
    const auto& GetStaticMaterials() const {return Slots;}
};
struct Component
{
    bool Visible=true;
    UStaticMesh* Mesh=nullptr;
    TArray<UMaterialInterface*> Paint;
    FVector Offset{};
    FQuat Turn{};
    int Moves=0;
    void SetStaticMesh(UStaticMesh* M){Mesh=M;Paint.resize(M->Slots.Num());}
    UStaticMesh* GetStaticMesh() const {return Mesh;}
    int GetNumMaterials() const {return Paint.Num();}
    void SetMaterial(int I,UMaterialInterface* M){Paint.at(I)=M;}
    void SetBoundsScale(float Scale){assert(Scale==1.6f);}
    const auto& GetRelativeTransform() const {return *this;}
    FQuat GetRotation() const {return Turn;}
    void SetVisibility(bool V){Visible=V;}
    void SetIntensity(float Power){assert(Power==0);}
    void SetRelativeLocationAndRotation(FVector P,FQuat Q){Offset=P;Turn=Q;++Moves;}
};
namespace PosadkaCivil
{
UMaterialInterface* Lens(Component* Part,int Id)
{
    for (int I=0;I<Part->Paint.Num();++I)
        if (Part->Mesh->Slots[I].MaterialInterface->Id==Id) return Part->Paint[I];
    return nullptr;
}
}
struct APosadkaCivilCar
{
    World* Level=nullptr;
    double Birth=0;
    bool Alive=true,bPlaced=false,Collision=false,Hidden=true;
    UMaterialInterface Sources[19],Paints[19],*TailLens=nullptr,*HeadLens[2]{};
    UMaterialInterface &Tail=Paints[4],&Head=Paints[3];
    UStaticMesh Shell,Dense,Panels[14],*DriveMesh=&Dense,*TrafficMesh=&Shell;
    TArray<UMaterialInterface*> TrafficPaint;
    Component Driver,Lamps[2],Objects[5],Base,Parts[14],Discs[4];
    Component *BrakeLever=nullptr;
    Component *Motorist=&Driver,*Beams[2]{Lamps,Lamps+1},*Body=&Base,*Pieces[14]{};
    Component *Wheels[4]{Objects,Objects+1,Objects+2,Objects+3},*Brakes[4]{},*Steering=Objects+4;
    FVector Rest[4]{{127,-69,28},{127,69,28},{-115,-69,28},{-115,69,28}};
    FVector Where{},Shift[4]{},WorldVelocity{},SteeringPivot{};
    double Radius=28.5,WheelAngle[4]{},Pitch=0,Roll=0,Toe[4]{},RoadZ[4]{},AngularSpeed=0;
    bool ContactPatch[4]{},LostLight[2]{};
    int LensMask=-1;
    float BeamPower=-1;
    World* GetWorld(){return Level;}
    double GetGameTimeSinceCreation() const {return Level->Now-Birth;}
    FVector GetActorLocation() const {return Where;}
    void SetActorLocationAndRotation(FVector P,FQuat){Where=P;}
    void SetActorLocation(FVector P){Where=P;}
    void SetActorHiddenInGame(bool V){Hidden=V;}
    void SetActorEnableCollision(bool V){Collision=V;}
    bool Build(const TSharedPtr<FJsonObject>& Config)
    {
        ++Level->Builds;
        if (!Level->Build || Config->Key!="klassik") return false;
        // Реальная раскладка материалов klassik.p35 и панелей 0…14.
        for (int Id:{17,1,2,3,4,5,18})
        {
            Sources[Id].Id=Id;
            Shell.Slots.Add({&Sources[Id]});
            TrafficPaint.Add(&Paints[Id]);
        }
        Body->SetStaticMesh(&Shell);
        for (int Id:{17,1,2,4,5}) Dense.Slots.Add({&Sources[Id]});
        int K=0;
        for (auto Group:std::initializer_list<std::initializer_list<int>>{
            {17,1},{1,18},{1},{1},{1,3,5},{1,3,5},{1},{17,1},{17,1},
            {17,1,2},{17,1,2},{17,1,2},{17,1,2},{17,1,18}})
        {
            for (int Id:Group) Panels[K].Slots.Add({&Sources[Id]});
            Pieces[K]=&Parts[K];
            Parts[K].SetStaticMesh(&Panels[K]);
            Parts[K].SetVisibility(false);
            ++K;
        }
        if (!Level->Paint) Panels[10].Slots[1].MaterialInterface=&Sources[0];
        return true;
    }
    bool SetPanels(UStaticMesh* Model,const TArray<UMaterialInterface*>& Materials);
    bool MountBrakes()
    {
        for (int I=0;I<4;++I){assert(!Brakes[I]);Brakes[I]=Discs+I;}
        return Level->Mount;
    }
    void Destroy(){assert(Alive && Hidden && !Collision);Alive=false;}
    bool IsDamaged() const {return false;}
    void StepPanels(double){assert(false);}
    void Hide();
    void Lights(bool Night,bool Brake);
    void SetWheel(int32 I,const FVector& Hub,double Angle,double Spin);
    FVector VelocityAt(const FVector& P) const;
    bool Place(const PosadkaTraffic::Pose&,bool,float);
};
bool IsValid(const APosadkaCivilCar* A){return A && A->Alive;}
template<class T> T* World::SpawnActor()
{
    assert(!IsValid(Actor.get()));
    ++Spawns;
    if (!Spawn) return nullptr;
    Actor=std::make_unique<T>();
    Actor->Level=this;
    Actor->Birth=Now;
    return Actor.get();
}
struct Slot
{
    PosadkaTraffic::Pose Car;
    bool Active() const {return true;}
};
struct APosadkaMode
{
    World Level;
    World* GetWorld(){return &Level;}
    TSharedPtr<FJsonObject> Data=std::make_shared<FJsonObject>();
    TArray<APosadkaCivilCar*> Civilians,Patrols;
    struct {std::array<Slot,1> Slots;} Traffic;
    struct {std::array<Slot,1> Units;} Pursuit;
    PosadkaTraffic::Pose* TrafficCar(APosadkaCivilCar*);
    PosadkaTraffic::Pose* PatrolCar(APosadkaCivilCar*);
    APosadkaCivilCar* LostCar=nullptr;
    double LostRetryAt=0;
    PosadkaDitch::Search Ditch;
    struct {struct {int Page=5;} Book;} Chapters;
    bool PlaceLostCar(double X,double Y,double Yaw,float Dt);
    void ClearLostCar();
    APosadkaMode()
    {
        auto Value=std::make_shared<FJsonValue>();
        Value->Body=std::make_shared<FJsonObject>();
        Data->Fleet.resize(2);
        Data->Fleet[1]=Value;
    }
};
#include "DitchCar.inl"

void Failure()
{
    APosadkaMode Mode;
    auto& W=Mode.Level;
    const auto Try=[&]{return Mode.PlaceLostCar(41.,-691.,-1.87,.01f);};
    Mode.ClearLostCar();
    assert(!Mode.PlaceLostCar(0.,0.,NAN,0.f));
    auto& Key=Mode.Data->Fleet[1]->Body->Key;
    Key="dps";
    assert(!Try() && !W.Spawns);
    Key="klassik";
    W.Now=1.;
    W.Spawn=false;
    assert(!Try() && !Mode.LostCar);
    W.Spawn=true;
    assert(!Try() && W.Spawns==1);
    W.Now=2.;
    W.Build=false;
    assert(!Try() && !Mode.LostCar && !W.Actor->Alive && W.Rays==0);
    W.Build=true;
    W.Supports=2;
    W.Now=3.;
    assert(!Try() && W.Spawns==3 && W.Rays==4);
    assert(Mode.LostCar->Hidden && !Mode.LostCar->Collision);
    W.Supports=4;
    W.Now=3.2;
    assert(!Try() && W.Rays==4);
    W.Now=3.25;
    assert(Try() && W.Spawns==3 && W.Rays==8);
    assert(!Mode.LostCar->Hidden && Mode.LostCar->Collision);
    Mode.ClearLostCar();
    assert(!Mode.LostCar && !W.Actor->Alive);
    W.Supports=0;
    assert(!Try());
    Mode.ClearLostCar();
    assert(!Mode.LostCar && !W.Actor->Alive && Mode.LostRetryAt==0.);
    W.Supports=4;
    assert(Try());
    Mode.LostCar->Alive=false; // Мир уже уничтожил машину.
    Mode.ClearLostCar();
    assert(!Mode.LostCar);
    W.Paint=false;
    assert(!Try() && !Mode.LostCar && !W.Actor->Alive);
    W.Paint=true;
    W.Mount=false;
    W.Now+=1.;
    assert(!Try() && !Mode.LostCar && !W.Actor->Alive);
    W.Mount=true;
    W.Now+=1.;
    assert(Try());
    Mode.ClearLostCar();
}

void Run(int Hz)
{
    APosadkaMode Mode;
    auto& W=Mode.Level;
    auto& D=Mode.Ditch;
    D.Pull=true;
    int Lit=0,Edges=0;
    double Angle=0.,PeakY=0.;
    bool Previous=true; // До первого кадра реле уже замкнуто 58 мс.
    const float Dt=1.f/Hz;
    for (int I=0;I<8*Hz;++I)
    {
        W.Now=double(I)/Hz;
        // Первый дубль игрок передержал E, второй отпустил на 2 с.
        if (I==4*Hz){assert(D.Retry && !D.Freed);D.Cancel();D.Pull=true;}
        const bool Done=D.Step(1./Hz,I<6*Hz);
        assert(Done==((I+1)%(4*Hz)==0));
        assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt));
        const auto* A=Mode.LostCar;
        assert(A && A->Collision && !A->Hidden && !A->Motorist->Visible);
        assert(A->Where.X==4100. && A->Where.Y==-69100. && std::abs(A->Where.Z-42.)<1.);
        assert(std::abs(A->Pitch)>.001 && std::abs(A->Roll)>.001);
        for (bool Contact:A->ContactPatch) assert(Contact);
        assert(A->WheelAngle[0]<-.35 && A->WheelAngle[1]<-.30 && !A->WheelAngle[2] && !A->WheelAngle[3]);
        assert(!A->Lamps[0].Visible && !A->Lamps[1].Visible && !A->Head.Emission);
        assert(A->Body->Mesh==A->DriveMesh && A->Body->Paint[3]==&A->Tail);
        assert(A->TailLens==&A->Tail && A->HeadLens[0]==&A->Head && A->HeadLens[1]==&A->Head);
        for (auto* Brake:A->Brakes) assert(Brake && Brake->Moves==1);
        for (const auto* Part:A->Pieces)
        {
            assert(Part->Visible);
            for (int J=0;J<Part->Paint.Num();++J)
                assert(Part->Paint[J]==&A->Paints[Part->Mesh->Slots[J].MaterialInterface->Id]);
            if (Part!=A->Pieces[10]) assert(!Part->Moves);
        }
        auto* Door=A->Pieces[10];
        const FVector Pivot(85,80,0),Handle(-11,82.53,82.1);
        assert(FVector::Dist(Pivot,Door->Offset+Door->Turn.RotateVector(Pivot))<1.e-5);
        const auto Point=Door->Offset+Door->Turn.RotateVector(Handle);
        const double Degrees=-2.*std::asin(Door->Turn.V.Z)*180./UE_DOUBLE_PI;
        const double T=double(I+1)/Hz-4.;
        assert(Degrees>=Angle && Degrees<=13.001 && Point.Y<105.);
        if (T<=2.55) assert(Degrees==0. && !Door->Moves);
        if (std::abs(T-2.85)<1.e-6) assert(std::abs(Degrees-6.5)<.001);
        if (T>=3.15) assert(std::abs(Degrees-13.)<.001);
        Angle=Degrees;
        PeakY=std::max(PeakY,Point.Y);
        const bool On=A->Tail.Emission==285.f;
        // Сверяем с реле Beacon при 48 кГц, в том числе возобновление посредине цикла.
        assert(On==((I*(48000/Hz)+58*48)%(800*48)<369*48));
        Lit+=On;
        Edges+=On!=Previous;
        Previous=On;
    }
    assert(W.Spawns==1 && W.Builds==1 && W.Rays==4 && Edges==20);
    auto* Lost=Mode.LostCar;
    assert(Lost->Tail.Writes<=22 && D.Freed && !D.Pull);
    const auto* Door=Lost->Pieces[10];
    const int Moves=Door->Moves;
    Mode.Chapters.Book.Page=6;
    D={};
    assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt) && Door->Moves==Moves);
    Mode.Chapters.Book.Page=5;
    assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt) && Door->Moves==Moves+1);
    assert(Door->Turn.Equals({},1.e-7) && FVector::Dist(Door->Offset,{})<1.e-7);
    D.Freed=true; // Загрузка после успешного рывка.
    assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt) && Door->Moves==Moves+2);
    assert(std::abs(2.*std::asin(Door->Turn.V.Z)*180./UE_DOUBLE_PI+13.)<.001);
    // Ветка APosadkaCar после попадания в Civil вне слотов потока и экипажей.
    assert(!Mode.TrafficCar(Lost));
    const auto Speed=Lost->VelocityAt(Lost->Where+FVector(210,75,80));
    assert(FVector::DotProduct(Speed,Speed)==0.);
    PosadkaDrive::State Player;
    Player.Vx=12.;
    Player.Impact(-1,0,2,0,Speed.X*.01,Speed.Y*.01);
    assert(std::abs(Player.Vx+1.44)<1.e-6);
    assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt) && Mode.LostCar==Lost && W.Rays==4);
    Mode.ClearLostCar();
    Mode.ClearLostCar();
    assert(!Mode.LostCar && !Lost->Collision && Lost->Hidden && !Lost->Alive);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%d\n",Hz,8*Hz,Lit,Edges,W.Spawns,W.Builds,W.Rays,Player.Vx,Angle,PeakY,Moves);
}
static void CancelPull(int Hz,double T)
{
    APosadkaMode Mode;
    Mode.Chapters.Book.Page=5;
    auto& D=Mode.Ditch;
    D.Pull=D.Hit=true;
    D.T=T;
    const float Dt=1.f/Hz;
    const auto Yaw=[&]()
    {
        assert(Mode.PlaceLostCar(41.,-691.,-1.87,Dt));
        const auto* Door=Mode.LostCar->Pieces[10];
        const FVector Pivot(85,80,0);
        assert(FVector::Dist(Pivot,Door->Offset+Door->Turn.RotateVector(Pivot))<1.e-5);
        return 2.*std::asin(Door->Turn.V.Z);
    };
    const double At=Yaw();
    assert(At<0.);
    double Last=At;
    for (int Frame=1;Frame<=Hz/2;++Frame)
    {
        D.Cancel();
        const double Y=Yaw();
        // Same 390 ms blend as PosadkaActing::Release::Arms.
        const double Age=std::min(1.,Frame/(Hz*.39));
        const double Expected=At*(1.-Age*Age*(3.-2.*Age));
        assert(Y>=Last && std::abs(Expected-Y)<1.e-6);
        Last=Y;
    }
    assert(Last==0.);
    Mode.ClearLostCar();
}

int main()
{
    for (int Hz:{30,60,120}) for (double T:{2.6,2.85,3.2,3.95}) CancelPull(Hz,T);
    Failure();
    std::puts("hz,frames,lit,edges,spawns,builds,traces,rebound_mps,opening_deg,handle_y_cm,door_updates");
    for (int Hz:{30,60,120}) Run(Hz);
}
