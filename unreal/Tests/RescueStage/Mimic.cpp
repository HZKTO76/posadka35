// Real ShowRescue / StopRescue, P35H skinning and desk motion. The UE actors,
// loader, section upload and player are simulated. No TickStory or rendering.
#include "PosadkaRescuePose.h"
#include "PosadkaKasperTongue.h"
#include "PosadkaRescueSet.h"
#include "PosadkaSoundDesk.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>

#define TEXT(x) x
#define UE_LOG(...)
#define UE_ARRAY_COUNT(x) std::size(x)
using int32=int32_t;
using uint8=uint8_t;
using TCHAR=char;
using PosadkaStory::Handset::Mesh;
namespace FMemory {using std::memcpy; constexpr auto Memcpy=memcpy;}
namespace FMath
{
double Max(double A,double B){return std::max(A,B);}
double Tan(double X){return std::tan(X);}
double Atan(double X){return std::atan(X);}
double RadiansToDegrees(double X){return X*180/std::numbers::pi;}
double DegreesToRadians(double X){return X*std::numbers::pi/180;}
}
template<class T> struct TArray:std::vector<T>
{
    void Reserve(int N){this->reserve(N);}
    void SetNum(int N){this->resize(N);}
    void SetNumUninitialized(int N){SetNum(N);}
    void Append(const T* P,int N){this->assign(P,P+N);}
    template<class... A>void Emplace(A... V){this->push_back({V...});}
    T* GetData(){return this->data();}
    int Num() const{return int(this->size());}
};
template<class T> struct TSharedPtr:std::shared_ptr<T>{void Reset(){this->reset();}};
template<class T> TSharedPtr<T> MakeShared(){return {std::make_shared<T>()};}
template<class T> bool IsValid(T* P){return P && P->Alive;}
template<class T> struct TWeakObjectPtr
{
    T* Ptr=nullptr;
    void operator=(T* V){Ptr=V;}
    T* Get() const{return Ptr;}
    T* operator->() const{return Ptr;}
    bool IsValid() const{return ::IsValid(Ptr);}
};
enum class Fault{None,Room,Rig,Material,Desk,Camera};
Fault Fail{};
const char* Rig;
int Reads=0;
struct FString:std::string
{
    using std::string::string;
    const char* operator*()const{return c_str();}
    FString operator/(const char* Leaf)const{return Leaf;}
    static FString Printf(const char* F,const char* A,const char* B,const char* C)
    {char Path[128];std::snprintf(Path,sizeof(Path),F,A,B,C);return Path;}
};
namespace FPaths {FString ProjectContentDir(){return {};}}
namespace FFileHelper
{
bool LoadFileToArray(TArray<uint8>& Data,const char* Name)
{
    assert(std::string(Name)=="PosadkaData/runtime/kasper_melange.rig");
    ++Reads;
    if (Fail==Fault::Rig) return false;
    std::ifstream Input(Rig,std::ios::binary|std::ios::ate);
    assert(Input); Data.resize(Input.tellg());Input.seekg(0);
    return bool(Input.read(reinterpret_cast<char*>(Data.data()),Data.size()));
}
}
struct UMaterialInterface{};
template<class T> T* LoadObject(void*,const char* Name)
{
    static T Mat;
    return Fail==Fault::Material && std::strstr(Name,"Melange") ? nullptr:&Mat;
}
struct FVector
{
    double X{},Y{},Z{};
    FVector operator+(FVector B) const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B) const{return {X-B.X,Y-B.Y,Z-B.Z};}
    double Size() const{return std::hypot(X,Y,Z);}
    FVector Rotation() const{return *this;}
};
struct FRotationMatrix
{
    static FRotationMatrix MakeFromXZ(FVector X,FVector Z)
    {assert(std::abs(X.Size()-1)<.001 && std::abs(Z.Size()-1)<.001);return {};}
    int ToQuat()const{return 0;}
};
enum EComponentMobility{Movable};
enum ECollisionEnabled{NoCollision};
struct FVector2D{float X,Y;};
struct FColor{uint8 R,G,B,A;};
struct FProcMeshTangent{FVector V;bool Sign;};
class USceneComponent{};
class UProceduralMeshComponent:public USceneComponent
{
public:
    bool Alive=true,Visible=false;
    int Creates=0,Updates=0;
    FVector At;
    Mesh Lever;
    void SetupAttachment(USceneComponent*){}
    void SetMobility(EComponentMobility){}
    void SetCollisionEnabled(ECollisionEnabled){}
    void SetGenerateOverlapEvents(bool){}
    void SetCanEverAffectNavigation(bool){}
    void SetVisibility(bool V){Visible=V;}
    void RegisterComponent(){}
    void SetMaterial(int,UMaterialInterface*){}
    void SetRelativeLocation(FVector P){At=P;}
    void SetRelativeLocationAndRotation(FVector P,int){At=P;}
    template<class... T>void CreateMeshSection(int,const TArray<FVector>& P,const T&...)
    {assert(!P.empty());++Creates;}
    template<class... T>void UpdateMeshSection(int,const TArray<FVector>& P,const T&...)
    {assert(Creates && !P.empty() && std::isfinite(P.front().Size()));++Updates;}
};
UProceduralMeshComponent Desk,Wings;
namespace PosadkaStory
{
UProceduralMeshComponent* MakeProp(USceneComponent*,const Mesh& Body,const Mesh* Lever)
{
    assert(!Body.Indices.empty());
    if (!Lever) return &Wings;
    Desk.Lever=*Lever;
    return Fail==Fault::Desk ? nullptr:&Desk;
}
void UploadProp(UProceduralMeshComponent* Target,int Section,const Mesh& Lever,bool Create)
{
    assert(Target==&Desk && !Create && Section==1 && Desk.Lever.Indices==Lever.Indices);
    Desk.Lever=Lever;
    ++Desk.Updates;
}
}
struct AActor
{
    bool Alive=true;
    USceneComponent Root;
    UProceduralMeshComponent Cast[2];
    int Count=0;
    USceneComponent* GetRootComponent(){return &Root;}
    AActor* GetWorld(){return this;}
    template<class T>T* SpawnActor();
    FVector GetActorLocation() const{return {54,-8,25};}
    void Destroy(){assert(Alive);Alive=false;}
};
template<class T>T* NewObject(AActor* Room){assert(Room->Count<2);return &Room->Cast[Room->Count++];}
enum AxisMode{AspectRatio_MaintainXFOV};
struct ACameraActor:AActor
{
    FVector At;
    bool bConstrainAspectRatio=true;
    float Fov=0;
    struct
    {
        bool bOverride_DepthOfFieldFocalDistance{},bOverride_DepthOfFieldFstop{},bOverride_DepthOfFieldSensorWidth{};
        float DepthOfFieldSensorWidth{},DepthOfFieldFocalDistance{},DepthOfFieldFstop{};
    } PostProcessSettings;
    ACameraActor* GetCameraComponent(){return this;}
    void SetAspectRatioAxisConstraint(AxisMode){}
    void SetFieldOfView(float V){Fov=V;}
    void SetActorLocationAndRotation(FVector P,FVector){At=P;}
} Device;
template<class T>T* AActor::SpawnActor(){return Fail==Fault::Camera ? nullptr:&Device;}
struct Controller
{
    bool Alive=true;
    int Cuts=0;
    bool Reject=false;
    Controller* PlayerCameraManager=this;
    AActor* View=nullptr;
    AActor* GetViewTarget(){return View;}
    void SetViewTarget(AActor* To){assert(IsValid(To));if(!Reject) View=To;}
    void GetViewportSize(int& W,int& H){W=1920;H=1080;}
    void SetGameCameraCutThisFrame(){++Cuts;}
};
struct FPosadkaRescueStage;
struct APosadkaMode
{
    PosadkaStory::Campaign Story;
    PosadkaStory::Rescue::Signal MixerSignal;
    TSharedPtr<FPosadkaRescueStage> RescueStage;
    AActor Room,*RescueRoom=nullptr;
    ACameraActor Regular,*StoryCamera=&Regular;
    Controller Player,*Driver=&Player;
    int Starts=0;
    APosadkaMode(){Player.View=StoryCamera;}
    AActor* CreateRescueRoom()
    {
        ++Starts;
        Room={};Device={};Desk={};Wings={};
        return Fail==Fault::Room ? nullptr:&Room;
    }
    void StoryLight(bool On){assert(!On);}
    bool LostRescueView() const;
    bool ShowRescue();
    void StopRescue();
};
#include "Stage.inl"

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    Rig=argv[1];
    using namespace PosadkaStory;
    APosadkaMode M;
    auto& C=M.Story;
    auto Start=[&](bool Van)
    {
        C={}; C.Place=Stop::Square; C.Mode=Phase::Choice;
        C.Receipt=C.Together=true;
        if (Van) C.Keys=Job::Broken;
        else C.Mix=Job::Broken;
        assert(C.Advance(.01,{.Pick=2}) && C.WitnessStopsLive());
    };
    auto Show=[&](double T,bool Call=false)
    {
        C.Time=T;
        M.MixerSignal.Tick(C,Call);
        return M.ShowRescue();
    };
    Start(true);
    for (double T:{8.,12.,14.,16.}) assert(!Show(T));
    assert(Reads==0 && M.Starts==0);
    Start(false);
    const auto Save=C.Encode();
    for (auto F:{Fault::Room,Fault::Rig,Fault::Material,Fault::Desk,Fault::Camera})
    {
        Fail=F;
        const int Before=M.Starts;
        for (double T:{8.,12.,13.5,15.9,16.}) assert(!Show(T));
        assert(M.Starts==Before+1 && !M.RescueRoom && !M.RescueStage && M.Player.View==M.StoryCamera);
        assert((F==Fault::Room || !M.Room.Alive) && C.Encode()==Save);
    }
    Fail=Fault::None;
    std::puts("signalled,reads,cuts,body_updates,hair_sections,beard_updates,desk_updates");
    for (bool Call:{false,true})
    {
        assert(C.Decode(Save.data(),Save.size()) && !C.Advance(.01,{.Press=true}));
        const int Before=Reads,Initial=M.Player.Cuts;
        assert(!Show(7.99) && Reads==Before);
        assert(!Show(8.) && !Show(9.,Call) && IsValid(M.RescueRoom) && M.Player.View==M.StoryCamera);
        assert(Desk.Visible && Wings.Visible && M.MixerSignal.Called==Call);
        const auto& Body=M.Room.Cast[0]; const auto& Hair=M.Room.Cast[1];
        assert(Body.Creates==5 && Hair.Creates==2 && Hair.Updates==0);
        assert((Desk.At-StagePoint(Rescue::Fader)).Size()<.001);
        const float StartX=Desk.Lever.Vertices.front().Position[0];
        int Frames=0;
        for (double T:{12.,12.76,13.4,13.9,14.05,15.99})
        {
            assert(Show(T) && M.Player.View==&Device && !M.LostRescueView());
            const auto Lens=Rescue::Camera(T,Call);
            assert(M.Player.Cuts==Initial+Lens.Cut+1 && std::abs(Device.Fov-Lens.Fov)<.001);
            assert((Device.At-M.Room.GetActorLocation()-StagePoint(Lens.Eye)).Size()<.001);
            assert(Device.PostProcessSettings.DepthOfFieldFocalDistance>10 && !Device.bConstrainAspectRatio);
            assert(Body.Updates==5*++Frames && Hair.Updates<=Frames && Hair.At.Size()>1);
            const auto& Lever=Desk.Lever.Vertices.front();
            assert(std::abs(Lever.Position[0]-StartX+6*Rescue::Slide(T))<.001);
        }
        assert(Hair.Updates>=3);
        assert(!Show(16.) && M.Player.View==M.StoryCamera && !Device.Alive && !M.Room.Alive);
        assert(!M.RescueStage && !M.MixerSignal.Called && M.Player.Cuts==Initial+4);
        assert(Reads==Before+1 && C.Encode()==Save && Desk.Updates==2);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",int(Call),Reads-Before,M.Player.Cuts-Initial,
                    Body.Updates,Hair.Creates,Hair.Updates,Desk.Updates);
    }
    assert(Show(13.));
    AActor External;
    M.Player.View=&External;
    assert(M.LostRescueView());
    M.StopRescue();
    assert(!M.LostRescueView() && M.Player.View==&External && !Device.Alive && !M.Room.Alive);
    M.Player.View=M.StoryCamera; M.Player.Reject=true;
    assert(!Show(12.) && M.Player.View==M.StoryCamera);
    M.StopRescue();
    M.StopRescue();
    assert(!M.RescueStage && !M.RescueRoom && !M.MixerSignal.Called && C.Encode()==Save);
}
