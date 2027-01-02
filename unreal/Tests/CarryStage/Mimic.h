// Tiny game-thread stand for the kros rehearsal. All UE services are simulated.
// Actual project headers implement rig loading, grafting, skinning and posing.
#pragma once
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "PosadkaGait.h"
#include "PosadkaKasperBlink.h"
#include "PosadkaKasperSeat.h"
#include "PosadkaKasperTongue.h"
#include "PosadkaOral.h"
#include "PosadkaUtug.h"
#include "PosadkaCarryStep.h"
#include "PosadkaCarryCamera.h"

#define UCLASS(...)
#define UPROPERTY(...)
#define GENERATED_BODY() using Super=AActor;
#define POSADKA35_API
#define TEXT(s) s
#define UTF8_TO_TCHAR(s) s
#define UE_LOG(...)
#define UE_ARRAY_COUNT(a) std::size(a)
#define SCENE_QUERY_STAT(n) 0
using TCHAR=char;
using uint8=uint8_t;
using int32=int32_t;
namespace FMemory { constexpr auto Memcpy=std::memcpy; constexpr auto Memcmp=std::memcmp; }
namespace FMath { template<class T>T Min(T a,T b){return std::min(a,b);} double Abs(double x){return std::abs(x);} }
template<class T>struct TArray : std::vector<T>
{
    int Num() const{return int(this->size());} T* GetData(){return this->data();}
    void SetNum(int n){this->resize(n);} void SetNumUninitialized(int n){this->resize(n);}
    void Reserve(int n){this->reserve(n);} void Append(const T* p,int n){this->assign(p,p+n);}
    template<class... A>void Emplace(A... args){this->push_back({args...});}
};
template<class T>struct TObjectPtr
{
    T* p=nullptr; TObjectPtr()=default; TObjectPtr(T* a):p(a){}
    T* Get()const{return p;} bool IsValid()const{return p;} operator T*()const{return p;}
    T* operator->()const{return p;}
};
template<class T>using TWeakObjectPtr=TObjectPtr<T>;
template<class T>struct TSharedPtr:std::shared_ptr<T>
{
    bool IsValid()const{return this->get();} void Reset(){this->reset();}
};
template<class T>TSharedPtr<T> MakeShared(){return {std::make_shared<T>()};}
struct FString:std::string
{
    using std::string::string; const char* operator*()const{return c_str();}
    FString operator/(const char* leaf)const
    {
        FString path;
        if(*this=="PosadkaStory/Voices")path="PosadkaStory/Voices/";
        path+=leaf;
        return path;
    }
    template<class... T>static FString Printf(const char* f,T... args)
    {char s[256];std::snprintf(s,sizeof s,f,args...);return s;}
};
struct FPaths {static FString ProjectContentDir(){return {};}};
namespace fs=std::filesystem;
fs::path carry,content;
enum class Fault
{
    None, Seated, Tsarev, Material, NoRoad, Kerb, Gap, Tilt,
    FirstSpot, Obstruction, Arc, Sight, ViewTarget, ShortTake, CorruptTake
};
Fault fail=Fault::None;
int loads=0;
struct IFileManager
{
    static IFileManager& Get(){static IFileManager m;return m;}
    int64_t FileSize(const char* leaf)const
    {
        const auto path=content/leaf;
        if(!fs::is_regular_file(path))return -1;
        const int64_t size=fs::file_size(path);
        return fail==Fault::ShortTake && path.filename()=="m60_knock.pcm"?size-2:size;
    }
};
struct FFileHelper
{
    static bool LoadFileToArray(TArray<uint8>& bytes,const char* leaf)
    {
        std::string file=leaf;
        if(file.starts_with("PosadkaStory/Voices/"))
        {
            std::ifstream in(content/file,std::ios::binary|std::ios::ate);
            if(!in)return false;
            bytes.resize(in.tellg());in.seekg(0);
            if(!in.read((char*)bytes.data(),bytes.size()))return false;
            if(fail==Fault::CorruptTake && file.ends_with("/m60_knock.pcm"))bytes[0]^=1;
            return true;
        }
        if(file=="kasper_carry.pose"&&fail==Fault::Seated)file="kasper_seated.pose";
        if(file=="utug.rig"&&fail==Fault::Tsarev)file="hero.rig";
        fs::path folder=carry/"Data/runtime";
        if(file=="hero.rig")folder="Content/PosadkaData/runtime";
        if(file=="kasper_melange.rig")folder=carry/"Game/runtime";
        std::ifstream in(folder/file,std::ios::binary|std::ios::ate);
        assert(in);bytes.resize(in.tellg());in.seekg(0);++loads;
        return bool(in.read((char*)bytes.data(),bytes.size()));
    }
};
struct UMaterialInterface{};
template<class T>T* LoadObject(void*,const char* name)
{
    static T value;
    return fail==Fault::Material&&std::strstr(name,"Melange")?nullptr:&value;
}

struct FVector
{
    double X{},Y{},Z{};
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double v)const{return {X*v,Y*v,Z*v};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    static FVector Cross(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    FVector GetSafeNormal2D()const{return *this;} int Rotation()const{return 0;}
};
struct FQuat
{
    FVector x{1,0,0},y{0,1,0},z{0,0,1};
    FVector apply(FVector v)const{return x*v.X+y*v.Y+z*v.Z;}
    static const FQuat Identity;
};
const FQuat FQuat::Identity{};
struct FRotationMatrix
{
    FQuat r;
    static FRotationMatrix MakeFromXZ(FVector x,FVector z){return {{x,FVector::Cross(z,x),z}};}
    static FRotationMatrix MakeFromZX(FVector z,FVector x){return MakeFromXZ(x,z);}
    FQuat ToQuat()const{return r;}
};
struct FTransform
{
    FQuat rot;FVector pos;
    FVector TransformPosition(FVector p)const{return rot.apply(p)+pos;}
};
struct FVector2D{float X,Y;};
struct FColor{uint8 r,g,b,a;};
struct FProcMeshTangent{FVector t;bool sign;};
enum ECollisionEnabled{NoCollision,ECC_WorldStatic,ECC_Pawn,AspectRatio_MaintainXFOV};
namespace EEndPlayReason {enum Type{Destroyed,Quit};}
struct FCollisionShape
{
    static int MakeSphere(float){return 0;}
    static FVector MakeBox(FVector b){return b;}
};
struct FCollisionQueryParams{int id;bool complex;void* ignore;};
struct FCollisionObjectQueryParams{int channel;};
struct FHitResult{FVector ImpactNormal{0,0,1},ImpactPoint{};bool bStartPenetrating=false;};
struct UWorld
{
    int floor=0,feet=0,sweep=0;
    std::shared_ptr<void> spawned;
    template<class T>T* SpawnActor()
    {
        auto actor=std::make_shared<T>();spawned=actor;return actor.get();
    }
    bool LineTraceSingleByObjectType(FHitResult& hit,FVector a,FVector b,FCollisionObjectQueryParams,FCollisionQueryParams)
    {
        hit.ImpactPoint=(a+b)*.5;
        if(a.Z-b.Z>100){++floor;return fail!=Fault::NoRoad;}
        ++feet;
        if(fail==Fault::Kerb&&a.Y<0)hit.ImpactPoint.Z+=2;
        if(fail==Fault::Gap&&a.Y>0)return false;
        if(fail==Fault::Tilt&&a.Y>0)hit.ImpactNormal={0.,.14,.98};
        if(fail==Fault::FirstSpot&&a.X<700)hit.ImpactPoint.Z-=2;
        return true;
    }
    FVector box{};
    bool OverlapBlockingTestByChannel(FVector p,FQuat,int,FVector half,FCollisionQueryParams)
    {
        box=half;
        assert(p.Y==0&&p.Z-half.Z>=0&&p.Z-half.Z<8&&p.Z+half.Z>175);
        return fail==Fault::Obstruction;
    }
    bool SweepTestByChannel(FVector a,FVector b,FQuat,int,int,FCollisionQueryParams)
    {
        ++sweep;
        const auto d=a-b;
        if(FVector::DotProduct(d,d)<200.*200.)return fail==Fault::Arc&&a.Z>175.;
        return fail==Fault::Sight&&a.Z>100.;
    }
};
UWorld world;
struct USceneComponent
{
    virtual ~USceneComponent()=default;
    USceneComponent* parent=nullptr;FTransform rel{};
    void SetupAttachment(USceneComponent* p){parent=p;}
    void SetRelativeLocationAndRotation(FVector p,FQuat q){rel={q,p};}
    void SetRelativeLocationAndRotation(FVector p,int){rel.pos=p;}
    FVector worldPoint(FVector p)const
    {
        const auto here=rel.TransformPosition(p);
        return parent?parent->worldPoint(here):here;
    }
};
class UCameraComponent:public USceneComponent
{
public:
    bool bConstrainAspectRatio=false;
    void SetAspectRatio(float){}void SetAspectRatioAxisConstraint(int){}void SetFieldOfView(float){}
};
class UProceduralMeshComponent:public USceneComponent
{
public:
    std::array<TArray<FVector>,6> vertices;
    int created=0,bodyUpdates=0;
    void SetCollisionEnabled(int){}void SetCanEverAffectNavigation(bool){}
    void SetGenerateOverlapEvents(bool){}void SetCastShadow(bool){}void SetMaterial(int,UMaterialInterface*){}
    int GetNumSections()const{return created;}
    void UpdateMeshSection(int i,const TArray<FVector>& p,const TArray<FVector>& n,const TArray<FVector2D>&,
        const TArray<FColor>&,const TArray<FProcMeshTangent>& t)
    {
        assert(i<4&&vertices[i].size()==p.size()&&n.size()==p.size()&&t.size()==p.size());
        vertices[i]=p;bodyUpdates+=i==0;
    }
    void CreateMeshSection(int i,const TArray<FVector>& p,const TArray<int32>& idx,const TArray<FVector>& n,
        const TArray<FVector2D>& uv,const TArray<FColor>& cols,const TArray<FProcMeshTangent>& t,bool col)
    {
        assert(i<6&&vertices[i].empty()&&idx.size()&&p.size()&&p.size()==n.size()&&!col);
        assert(n.size()==uv.size()&&n.size()==cols.size()&&t.size()==p.size());
        vertices[i]=p;++created;
    }
};
class APlayerController;
class AActor
{
public:
    std::vector<std::unique_ptr<USceneComponent>> components;
    bool hidden=false,tick=true;
    virtual ~AActor()=default;
    void Destroy(){EndPlay(EEndPlayReason::Destroyed);}
    template<class T>T* CreateDefaultSubobject(const char*)
    {auto* p=new T();components.emplace_back(p);return p;}
    USceneComponent* GetRootComponent()const{return components[0].get();}
    void SetRootComponent(USceneComponent*){}
    bool SetActorTransform(FTransform){return true;} void SetActorHiddenInGame(bool b){hidden=b;}
    FVector GetActorLocation()const{return {};} FVector GetActorForwardVector()const{return {1,0,0};}
    UWorld* GetWorld()const{return &world;}
    bool IsActorTickEnabled()const{return tick;}void SetActorTickEnabled(bool b){tick=b;}
    virtual void EndViewTarget(APlayerController*){}virtual void EndPlay(EEndPlayReason::Type){}
};
class APosadkaCar:public AActor{};
class AHUD{public:bool bShowHUD=true;};
class APlayerController
{
public:
    AActor* target=nullptr;AActor* pawn=nullptr;AHUD hud;
    AActor* GetPawn()const{return pawn;} AActor* GetViewTarget()const{return target;}
    AHUD* GetHUD(){return &hud;}
    void SetViewTarget(AActor* next){if(fail==Fault::ViewTarget)return;auto* old=target;target=next;if(old)old->EndViewTarget(this);}
};
