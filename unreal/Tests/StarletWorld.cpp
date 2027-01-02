// bash Tests/StarletWorld.sh Saved/StarletWorld
// Вход, захват и возврат камеры, распределение ролей, видимость предметов,
// пауза и отказ создания. Реальные позы костей и сам кадр проверяются отдельно.
#include "PosadkaStarletStage.h"
#include "PosadkaDawnParcel.h"
#include "PosadkaStepsBalcony.h"
#include "PosadkaStarletRoom.h"
#include "PosadkaBronze.h"
#include "PosadkaHomeDesk.h"
#include "PosadkaSpotSet.h"
#include "PosadkaSpotStage.h"
#include "PosadkaSpareSet.h"
#include "PosadkaOpenAirSet.h"
#include "PosadkaEightSet.h"
#include "PosadkaBraceSet.h"
#include "PosadkaCourtesySet.h"
#include "PosadkaBusStopSet.h"
#include "EightReview.h"
#include "BraceReview.h"
#include "CourtesyReview.h"
#include "BusStopReview.h"
#include "PosadkaAdvanceSet.h"
#include "PosadkaStory.h"
#include "PosadkaBackwaterSet.h"
#include "PosadkaClashParts.h"
#include "PosadkaTermsStage.h"
#include "PosadkaTermsProps.h"
#include "PosadkaPlayout.h"
#include "PosadkaSummitScene.h"
#include "PosadkaDeskScene.h"
#include "PosadkaPardonScene.h"
#include "PosadkaLandingScene.h"
#include "PosadkaRotorScene.h"
#include "PosadkaRoccoScene.h"
#include "PosadkaRoofScene.h"
#include "PosadkaGraceScene.h"
#include "PosadkaPriceScene.h"
#include "PosadkaWharfScene.h"
#include "PosadkaGiftScene.h"
#include "PosadkaReelCraft.h"
#include "PosadkaHaltBody.h"
#include "PosadkaSpoolSet.h"
#include "PosadkaLotSet.h"
#include "PosadkaSilenceSet.h"
#include "PosadkaPierSet.h"
#include "PosadkaApronSet.h"
#include "PosadkaCargoSet.h"
#include "PosadkaRelaySet.h"
#include "PosadkaMidnightSet.h"
#include "PosadkaAirliftSet.h"
#include "PosadkaLeftSet.h"
#include "PosadkaMeetSet.h"
#include "PosadkaScoreSet.h"
#include "PosadkaHeirSet.h"
#include "PosadkaCinemaSet.h"
#include "PosadkaSoloSet.h"
#include "PosadkaTourSet.h"
#include "PosadkaSuiteSet.h"
#include "PosadkaFundSet.h"
#include "PosadkaStudioPhones.h"
#include "PosadkaWindowSet.h"
#include "PosadkaContractSet.h"
#include "PosadkaLatchSet.h"
#include "PosadkaWallSet.h"
#include "PosadkaWallProps.h"
#include "PosadkaLetterSet.h"
#include "PosadkaLetterProps.h"
#include "PosadkaDuetSet.h"
#include "PosadkaDuetProps.h"
#include "DuetReview.h"
#include "SpareReview.h"
#include "OpenAirReview.h"
#include "AdvanceReview.h"
#include "BackwaterReview.h"
#include "DeskReview.h"
#include "PardonReview.h"
#include "LandingReview.h"
#include "RotorReview.h"
#include "RoccoReview.h"
#include "RoofReview.h"
#include "GraceReview.h"
#include "PriceReview.h"
#include "WharfReview.h"
#include "GiftReview.h"
#include "ReelReview.h"
#include "HaltReview.h"
#include "SpoolReview.h"
#include "LotReview.h"
#include "SilenceReview.h"
#include "PierReview.h"
#include "ApronReview.h"
#include "CargoReview.h"
#include "RelayReview.h"
#include "MidnightReview.h"
#include "AirliftReview.h"
#include "LeftReview.h"
#include "MeetReview.h"
#include "ScoreReview.h"
#include "HeirReview.h"
#include "CinemaReview.h"
#include "SoloReview.h"
#include "TourReview.h"
#include "SuiteReview.h"
#include "FundReview.h"
#include "StudioReview.h"
#include "WindowReview.h"
#include "ContractReview.h"
#include "LatchReview.h"
#include "WallReview.h"
#include "LetterReview.h"
#include "PosadkaProofSet.h"
#include "PosadkaAppraisalSet.h"
#include "PosadkaProofProps.h"
#include "PosadkaAppraisalProps.h"
#include "PosadkaMarketSet.h"
#include "PosadkaMarketProps.h"
#include "PosadkaWarmStage.h"
#include "PosadkaWarmSet.h"
#include "PosadkaWarmProps.h"
#include "DelightsReview.h"
#include "CheckoutReview.h"
#include "HomeReview.h"
#include "ProofReview.h"
#include "AppraisalReview.h"
#include "MarketReview.h"
#include "PosadkaDelightsRoom.h"
#include "PosadkaDelightsProps.h"
#include "PosadkaDelightsDesk.h"
#include <string_view>
#include <cassert>
#include <cstdio>
#include <deque>
#include <type_traits>

namespace Story=PosadkaStarlet;
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    FVector operator+(FVector R) const{return {X+R.X,Y+R.Y,Z+R.Z};}
    FVector operator-(FVector R) const{return {X-R.X,Y-R.Y,Z-R.Z};}
    double SizeSquared() const{return X*X+Y*Y+Z*Z;}
    FVector GetSafeNormal() const
    {
        const double D=std::sqrt(SizeSquared());
        return D>1.e-8 ? FVector{X/D,Y/D,Z/D}:FVector{};
    }
    FVector Rotation() const{return *this;}
};
static FVector At(Story::Point P){return {P.X,P.Y,P.Z};}
static bool Near(FVector A,FVector B){return (A-B).SizeSquared()<1.e-9;}
struct FRotator{double Pitch=0.,Yaw=0.,Roll=0.;};
struct FTransform
{
    FRotator Rotation;FVector Location;
    FVector TransformPosition(FVector P) const
    {
        assert(!Rotation.Pitch && !Rotation.Roll);
        const double A=Rotation.Yaw*std::numbers::pi/180.;
        return Location+FVector{P.X*std::cos(A)-P.Y*std::sin(A),P.Y*std::cos(A)+P.X*std::sin(A),P.Z};
    }
};
struct FLinearColor{float R=0.f,G=0.f,B=0.f;};
enum class EComponentMobility{Movable};
enum class ELightUnits{Lumens};
enum {AspectRatio_MaintainXFOV};
template<class T> bool IsValid(const T* A){return A && A->Alive;}
template<class T> struct TArray:std::vector<T>
{
    int Num() const{return int(this->size());}
    void Add(T Item){this->push_back(Item);}
    void Reset(){this->clear();}
};
struct AActor;
class USceneComponent
{
public:
    bool Alive=true,Registered=false,Visible=false;
    AActor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    AActor* GetOwner() const{return Owner;}
    bool IsRegistered() const{return Registered;}
    FVector Location;
    FRotator Rotation;
    void RegisterComponent(){assert(Alive && !Registered && IsValid(Owner));Registered=true;}
    void SetupAttachment(USceneComponent* P)
    {
        assert(IsValid(P) && P->Registered && !Registered && Owner==P->Owner);
        Parent=P;
    }
    FVector GetRelativeLocation() const {return Location;}
    void SetWorldLocation(FVector P){assert(!Parent);Location=P;}
    void SetWorldLocationAndRotation(FVector P,FRotator R){SetWorldLocation(P);Rotation=R;}
    void SetRelativeLocation(FVector P){assert(Parent && Alive);Location=P;}
    FVector Scale{1.,1.,1.};
    void SetRelativeScale3D(FVector V){assert(Parent && Alive && V.X>0. && V.Y>0. && V.Z>0.);Scale=V;}
    int Placements=0;
    void SetRelativeLocationAndRotation(FVector P,FRotator R){SetRelativeLocation(P);Rotation=R;++Placements;}
    bool IsVisible() const {return Visible;}
    void SetVisibility(bool Show,bool=false){assert(Registered && Alive);Visible=Show;}
};
// Сохраняем полный путь и число загрузок. В кадре допустимы только перемещения.
struct FString
{
    std::string Value;
    FString(const char* Text):Value(Text){}
    const char* operator*() const{return Value.c_str();}
    static FString Printf(const char* Format,const char* A,const char* B)
    {
        char Buffer[256];
        const int Size=std::snprintf(Buffer,sizeof(Buffer),Format,A,B);
        assert(Size>0 && size_t(Size)<sizeof(Buffer));
        return Buffer;
    }
};
struct UStaticMesh{std::string Path;bool Alive=true;};
static std::deque<UStaticMesh> Loaded;
static int Missing=-1;
struct UMaterialInterface {std::string Path;bool Alive=true;};
static UMaterialInterface GlassAsset;
static bool MissingGlass=false;
template<class T> T* LoadObject(std::nullptr_t,const char* Path)
{
    static_assert(std::is_same_v<T,UStaticMesh>);
    if (int(Loaded.size())==Missing) return nullptr;
    return &Loaded.emplace_back(UStaticMesh{Path});
}
template<> UMaterialInterface* LoadObject<UMaterialInterface>(std::nullptr_t,const char* Path)
{
    if (MissingGlass) return nullptr;
    GlassAsset.Path=Path;
    return &GlassAsset;
}
enum class ECollisionEnabled{NoCollision};
class UStaticMeshComponent: public USceneComponent
{
public:
    UStaticMesh* Model=nullptr;
    bool Moving=false,Solid=true,Overlap=true,Nav=true;
    void SetStaticMesh(UStaticMesh* Asset){assert(IsValid(Asset));Model=Asset;Visible=true;}
    UStaticMesh* GetStaticMesh() const{return Model;}
    void SetMobility(EComponentMobility){Moving=true;}
    void SetCollisionEnabled(ECollisionEnabled){Solid=false;}
    void SetGenerateOverlapEvents(bool Enable){Overlap=Enable;}
    void SetCanEverAffectNavigation(bool Enable){Nav=Enable;}
};
class UProceduralMeshComponent: public USceneComponent
{
public:
    size_t Triangles=0;
    int GetNumSections() const{return Triangles ? 1:0;}
    UMaterialInterface* Surface=nullptr;
    void SetMaterial(int Index,UMaterialInterface* M)
    {
        assert(Index==0 && IsValid(M) && Registered && !Surface);
        Surface=M;
    }
};
class UPointLightComponent: public USceneComponent
{
public:
    UPointLightComponent(){Visible=true;}
    float Power=0.f,Range=0.f;
    bool Shadows=false;
    FLinearColor Color;
    void SetMobility(EComponentMobility){}
    void SetSourceRadius(float R){assert(R>0.f);}
    void SetIntensityUnits(ELightUnits){}
    void SetAttenuationRadius(float R){Range=R;}
    void SetLightColor(FLinearColor C){Color=C;}
    void SetCastShadows(bool On){Shadows=On;}
    void SetIntensity(float P){assert(P>=0.f && Registered && Alive);Power=P;}
};
class UPosadkaHero: public USceneComponent
{
public:
    bool Utug=false,Captain=false;
    void ForCaptain(){assert(Parent && !Registered);Captain=true;}
    bool HasCaptain() const{return Captain && Registered && Alive;}
    void SetWorldLocationAndRotation(FVector P,FRotator R){assert(Registered);Location=P;Rotation=R;}
    double Stamp=-1.;
    static inline int Wardrobe=0;
    static int SelectedOutfit(bool Friend){assert(Friend);return Wardrobe;}
    int Outfit=0;
    void ForRecording(bool Partner,int Index)
    {
        assert(Parent && !Registered && (Index==0 || (Partner && Index==Wardrobe)));
        Utug=Partner;
        Outfit=Index;
    }
    bool HasRole(bool Partner) const{return Alive && Registered && Utug==Partner;}
    void StarletTake(const Story::Night& N){assert(Alive && Visible && N.Active());Stamp=N.Clock;}
};
struct AActor
{
    bool Alive=true,Ticking=true,Parked=false;
    int Attempts=0,FailAt=-1;
    USceneComponent Home;
    std::deque<UStaticMeshComponent> Cars;
    std::deque<UProceduralMeshComponent> Meshes;
    std::deque<UPointLightComponent> Lamps;
    std::deque<UPosadkaHero> Cast;
    USceneComponent* GetRootComponent(){return &Home;}
    void SetRootComponent(USceneComponent* P){assert(P==&Home);}
    FVector GetActorLocation() const{return Home.Location;}
    FTransform GetActorTransform() const{return {Home.Rotation,Home.Location};}
    bool IsActorTickEnabled() const{return Ticking;}
    void SetActorTickEnabled(bool V){assert(Alive);Ticking=V;}
    bool Overturned=false;
    const AActor& TyreState() const{return *this;}
    bool IsParked() const{return Parked;}
    void Destroy()
    {
        assert(Alive);
        Alive=Home.Alive=false;
        for (auto& P:Cars) P.Alive=false;
        for (auto& P:Meshes) P.Alive=false;
        for (auto& P:Lamps) P.Alive=false;
        for (auto& P:Cast) P.Alive=false;
    }
};
template<class T> T* NewObject(AActor* A)
{
    assert(IsValid(A));
    T* P;
    if constexpr(std::is_same_v<T,USceneComponent>) P=&A->Home;
    else if constexpr(std::is_same_v<T,UPosadkaHero>) P=&A->Cast.emplace_back();
    else if constexpr(std::is_same_v<T,UStaticMeshComponent>) P=&A->Cars.emplace_back();
    else P=&A->Lamps.emplace_back();
    P->Owner=A;
    return P;
}
UProceduralMeshComponent* PosadkaStory::MakeProp(USceneComponent* Root,const Handset::Mesh& Model,
                                                 const Handset::Mesh* Moving)
{
    assert(!Moving && IsValid(Root) && !Model.Indices.empty() && Model.Indices.size()%3==0);
    auto* A=Root->Owner;
    if (A->Attempts++==A->FailAt) return nullptr;
    auto& M=A->Meshes.emplace_back();
    M.Owner=A;
    M.Triangles=Model.Indices.size()/3;
    M.SetupAttachment(Root);
    M.RegisterComponent();
    return &M;
}
struct Lens
{
    bool Alive=true,Registered=true;
    bool IsRegistered() const{return Registered;}
    bool bConstrainAspectRatio=false,Horizontal=false;
    float Ratio=0.f,Fov=0.f,FieldOfView=0.f;
    void SetAspectRatio(float R){Ratio=R;}
    void SetAspectRatioAxisConstraint(int Constraint){Horizontal=Constraint==AspectRatio_MaintainXFOV;}
    void SetFieldOfView(float F){assert(F>=10.f && F<110.f);FieldOfView=Fov=F;}
};
struct ACameraActor : AActor
{
    Lens Camera;
    bool MissingLens=false;
    FVector Axis;
    FVector GetActorForwardVector() const{return Axis.GetSafeNormal();}
    Lens* GetCameraComponent(){assert(Alive);return MissingLens ? nullptr:&Camera;}
    void SetActorLocationAndRotation(FVector Eye,FVector Aim){Home.Location=Eye;Axis=Aim;}
};
// Только жизненный цикл актёра. Геометрию и мимику проверяет WarmKasper.cpp.
struct APosadkaKasper : AActor
{
    bool Ready=true,bMelange=false,Finished=false;
    static int StaticClass(){return 37;}
    void FinishSpawning(const FTransform& Place)
    {
        assert(bMelange && !Finished);
        Finished=true;
        Home.Location=Place.Location;
        Home.Rotation=Place.Rotation;
    }
    int Calls=0;
    PosadkaWarm::Take Last;
    bool WarmTake(const PosadkaWarm::Take& V)
    {
        assert(Alive && V.Active() && Finished && bMelange);
        if (!Ready) return false;
        Last=V;
        ++Calls;
        SetActorTickEnabled(false);
        return true;
    }
};
struct World
{
    bool FailRoom=false,FailEye=false,MissingLens=false;
    int FailAt=-1;
    std::deque<AActor> Rooms;
    std::deque<ACameraActor> Cameras;
    std::deque<APosadkaKasper> Guests;
    bool FailGuest=false,FailRig=false;
    template<class T> T* SpawnActorDeferred(int Type,const FTransform&)
    {
        static_assert(std::is_same_v<T,APosadkaKasper>);
        if (FailGuest) return nullptr;
        auto& A=Guests.emplace_back();
        assert(Type==APosadkaKasper::StaticClass());
        A.Ready=!FailRig;
        return &A;
    }
    template<class T> T* SpawnActor()
    {
        if constexpr(std::is_same_v<T,ACameraActor>)
        {
            if (FailEye) return nullptr;
            auto& Eye=Cameras.emplace_back();
            Eye.MissingLens=MissingLens;
            return &Eye;
        }
        else
        {
            if (FailRoom) return nullptr;
            auto& A=Rooms.emplace_back();
            A.FailAt=FailAt;
            return &A;
        }
    }
};
struct Pedestrian : AActor
{
    FVector Velocity;
    bool Hero=true,Ground=true;
    bool HasHero() const{return Hero;}
    FVector GetVelocity() const{return Velocity;}
    Pedestrian* GetCharacterMovement(){return this;}
    bool IsMovingOnGround() const{return Ground;}
};
struct Controller
{
    AActor *Pawn=nullptr,*View=nullptr;
    bool Alive=true,Refuse=false;
    int Cuts=0;
    Controller* PlayerCameraManager=this;
    AActor* GetPawn() const{return Pawn;}
    AActor* GetViewTarget() const{return View;}
    void SetViewTarget(AActor* A){assert(Alive && IsValid(A));if (!Refuse) View=A;}
    void SetGameCameraCutThisFrame(){++Cuts;}
};
struct ReturnActor
{
    AActor* P=nullptr;
    bool IsValid() const{return ::IsValid(P);}
    AActor* Get() const{return P;}
    void operator=(AActor* A){P=A;}
};
struct APosadkaMode
{
    World Stage;
    struct { PosadkaStory::Hero Lead=PosadkaStory::Hero::Tsarev; } Story;
    AActor Parked,Other;
    Pedestrian Foot;
    Controller User;
    AActor* Car=&Parked;
    Controller* Driver=&User;
    Pedestrian* Walker=&Foot;
    bool bChapters=true,bMap=false,bGarage=false,Suitable=true;
    struct {int Stars=0;} Pursuit;
    Story::Night Motel;
    AActor* StarletRoom=nullptr;
    ACameraActor* StarletEye=nullptr;
    ReturnActor StarletReturn,StarletCar;
    UPosadkaHero *StarletPatient=nullptr,*StarletFriend=nullptr;
    TArray<UProceduralMeshComponent*> StarletParts;
    TArray<UPointLightComponent*> StarletLights;
    bool bStarletPaused=false;
    UPosadkaHero* TermsCaptain=nullptr;
    TArray<UProceduralMeshComponent*> TermsProps;
    PosadkaPlayout::Tail VoiceTail;
    int SummitStops=0;
    void StopSummitSound(){++SummitStops;VoiceTail={};}
    bool StartTermsWorld();
    bool UpdateTermsWorld();
    void ReleaseTerms();
    bool bClashStream=false;
    int StarletCut=-1;
    explicit APosadkaMode(bool OnFoot=true)
    {
        LocalCars(0);
        if (!OnFoot) Walker=nullptr;
        Parked.Parked=OnFoot;
        User.Pawn=User.View=OnFoot ? Walker:Car;
    }
    TArray<UStaticMeshComponent*> SpotCars;
    // Минимальный мир с разными точками крепления привезённых колёс.
    struct Entry
    {
        std::vector<Entry> Items;
        bool Imported=false;
        double Value=0.;
        const Entry* operator->() const {return this;}
        const Entry* AsObject() const {return this;}
        bool HasField(std::string_view Field) const {assert(Field=="localOverride");return Imported;}
        FString GetStringField(std::string_view Field) const {assert(Field=="model");return "local_wheel";}
        double AsNumber() const {return Value;}
        const auto& GetArrayField(std::string_view Field) const
        {
            assert(Field=="vehicles" || Field=="wheels" || Field=="position");
            return Items;
        }
    } Data;
    void LocalCars(int Mask)
    {
        Data.Items.resize(4);
        for (int Id=1;Id<=3;++Id)
        {
            auto& Row=Data.Items[Id];
            Row.Imported=(Mask&(Id==3 ? 1:2))!=0;
            Row.Items.resize(4);
            for (int Corner=0;Corner<4;++Corner)
            {
                auto& XYZ=Row.Items[Corner].Items;
                XYZ.resize(3);
                XYZ[0].Value=Corner<2 ? 121.:-118.;
                XYZ[1].Value=Corner%2 ? 71.:-71.;
                XYZ[2].Value=30.+Corner*.2;
            }
        }
    }
    bool bSpotLocal[2]={};
    // №93. Положение без нагрузки читаем при загрузке, включая локальный комплект.
    FVector SummitMounts[9]{};
    bool SpotLocal(int Id,int Piece,std::string& Key,FVector& Offset) const;
    bool PlaceSpotCars(USceneComponent* Root);
    bool UpdateSpotCars();
    APosadkaKasper* WarmGuest=nullptr;
    int WarmStops=0;
    int EightStops=0;
    int BraceStops=0;
    int CourtesyStops=0;
    int BusStopStops=0;
    int AdvanceStops=0;
    int BackwaterStops=0;
    int DeskStops=0;
    int PardonStops=0;
    int LandingStops=0;
    int RotorStops=0;
    int RoccoStops=0;
    int RoofStops=0;
    int GraceStops=0;
    int PriceStops=0;
    int WharfStops=0;
    int GiftStops=0;
    int ReelStops=0;
    int HaltStops=0;
    int SpoolStops=0;
    int LotStops=0;
    int SilenceStops=0;
    int PierStops=0;
    int ApronStops=0;
    int CargoStops=0;
    int RelayStops=0;
    int MidnightStops=0;
    int AirliftStops=0;
    int LeftStops=0;
    int MeetStops=0;
    int ScoreStops=0;
    int HeirStops=0;
    int CinemaStops=0;
    int SoloStops=0;
    int TourStops=0;
    int SuiteStops=0;
    int FundStops=0;
    int StudioStops=0;
    int WindowStops=0;
    int ContractStops=0;
    void StopEightSound(){++EightStops;}
    void StopBraceSound(){++BraceStops;}
    void StopCourtesySound(){++CourtesyStops;}
    void StopBusStopSound(){++BusStopStops;}
    void StopAdvanceSound(){++AdvanceStops;}
    void StopBackwaterSound(){++BackwaterStops;}
    // У фургона своя площадка на дороге. Запоминаем обе принудительные
    // загрузки, скрытие старого трафика и момент его восстановления.
    struct Traffic
    {
        bool Alive=true;
        int Hidden=0;
        void Hide(){assert(Alive);++Hidden;}
    };
    Traffic CarA,CarB;
    TArray<Traffic*> Civilians,Patrols;
    struct Mixer
    {
        bool Alive=true;
        int Muted=0;
        void Silence(){assert(Alive);++Muted;}
    } Audio;
    Mixer* PassAudio=&Audio;
    struct StreamError {bool Failed=false;bool IsEmpty() const{return !Failed;}} Error;
    TArray<FVector> Regions;
    int FailStream=-1,Refresh=0;
    void Stream(FVector Origin,bool Force)
    {
        assert(Force);
        Regions.Add(Origin);
        Error.Failed=Regions.Num()==FailStream;
    }
    void UpdateTraffic(float Dt,bool Active)
    {
        assert(!Dt && !Active && Error.IsEmpty());
        ++Refresh;
    }
    bool StartClashWorld();
    bool UpdateClashWorld();
    void ReleaseClash(bool bResume);
    int BendStops=0;
    void StopBendSound(){++BendStops;}
    void StopDeskSound(){++DeskStops;}
    void StopPardonSound(){++PardonStops;}
    void StopLandingSound(){++LandingStops;}
    void StopRotorSound(){++RotorStops;}
    void StopRoccoSound(){++RoccoStops;}
    void StopRoofSound(){++RoofStops;}
    void StopGraceSound(){++GraceStops;}
    void StopPriceSound(){++PriceStops;}
    void StopWharfSound(){++WharfStops;}
    void StopGiftSound(){++GiftStops;}
    void StopReelSound(){++ReelStops;}
    void StopHaltSound(){++HaltStops;}
    void StopSpoolSound(){++SpoolStops;}
    void StopLotSound(){++LotStops;}
    void StopSilenceSound(){++SilenceStops;}
    void StopPierSound(){++PierStops;}
    void StopApronSound(){++ApronStops;}
    void StopCargoSound(){++CargoStops;}
    void StopRelaySound(){++RelayStops;}
    void StopMidnightSound(){++MidnightStops;}
    void StopAirliftSound(){++AirliftStops;}
    void StopLeftSound(){++LeftStops;}
    void StopMeetSound(){++MeetStops;}
    void StopScoreSound(){++ScoreStops;}
    void StopHeirSound(){++HeirStops;}
    void StopCinemaSound(){++CinemaStops;}
    void StopSoloSound(){++SoloStops;}
    void StopTourSound(){++TourStops;}
    void StopSuiteSound(){++SuiteStops;}
    void StopFundSound(){++FundStops;}
    void StopStudioSound(){++StudioStops;}
    void StopWindowSound(){++WindowStops;}
    void StopContractSound(){++ContractStops;}
    int ConcertStops=0;
    void StopOpenAirSound(){++ConcertStops;}
    int SpareStops=0;
    int LatchStops=0;
    int WallStops=0;
    void StopSpareSound(){++SpareStops;}
    void StopLatchSound(){++LatchStops;}
    void StopWallSound(){++WallStops;}
    int LetterStops=0;
    void StopLetterSound(){++LetterStops;}
    int DuetStops=0;
    void StopDuetSound(){++DuetStops;}
    int ProofStops=0;
    int AppraisalStops=0;
    void StopProofSound(){++ProofStops;}
    void StopAppraisalSound(){++AppraisalStops;}
    int MarketStops=0;
    void StopMarketSound(){++MarketStops;}
    void StopWarmSound(){++WarmStops;}
    int SpotStops=0;
    void StopSpotSound(){++SpotStops;}
    int HomeStops=0;
    void StopHomeSound(){++HomeStops;}
    int CheckoutStops=0;
    void StopCheckoutSound(){++CheckoutStops;}
    int DelightsStops=0;
    void StopDelightsSound(){++DelightsStops;}
    int StepsStops=0;
    void StopStepsSound(){++StepsStops;}
    int DawnStops=0;
    void StopDawnSound(){++DawnStops;}
    bool CanPassKey() const{return Suitable;}
    World* GetWorld(){return &Stage;}
    void StopStarletSound(){}
    bool CanEnterStarlet() const;
    bool StartStarlet();
    bool StudioSetReady() const;
    bool AdvanceSetReady() const;
    bool CourtesySetReady() const;
    bool SuiteSetReady() const;
    bool LotSetReady() const;
    bool UpdateStarlet();
    void StopStarlet(bool bResume=true);
};
#define TEXT(X) (X)
#define TCHAR_TO_UTF8(X) (X)
#define UTF8_TO_TCHAR(X) (X)
#include "StarletWorld.inl"
#undef TCHAR_TO_UTF8
#undef UTF8_TO_TCHAR
#undef TEXT

using Story::Step;
static void Open(APosadkaMode& M,int Page,bool Carry)
{
    auto& N=M.Motel;
    N={};
    N.Number=Page;
    N.Voice=N.Carry=Carry;
    N.Hurt=true;
    N.Cut(Page==23 ? Step::Desk:Step::Bag);
}
static unsigned long long Verify(APosadkaMode& M)
{
    auto& N=M.Motel;
    const auto View=Story::Camera(N);
    assert(M.StarletCut==View.Cut && M.StarletEye==M.User.View && !M.Car->Ticking);
    assert(M.StarletParts.Num()==Story::PartCount(N) && M.StarletLights.size()==Story::Lights(N).size());
    const auto* LensData=M.StarletEye->GetCameraComponent();
    assert(LensData->Horizontal && LensData->bConstrainAspectRatio && LensData->Ratio==2.39f);
    assert(LensData->Fov==float(View.Fov));
    assert(Near(M.StarletEye->GetActorLocation(),M.StarletRoom->GetActorLocation()+At(View.Eye)));
    assert(Near(M.StarletEye->Axis,At(View.Target)-At(View.Eye)));
    for (int I=0;I<M.StarletParts.Num();++I)
    {
        const auto* Part=M.StarletParts[I];
        assert(Part->Triangles && Part->Visible==Story::Visible(N,I));
        if (Part->Visible)
        {
            const auto P=Story::Position(N,I);
            assert(Near(Part->Location,At(P.P)) && Part->Rotation.Yaw==P.Yaw && Part->Rotation.Pitch==P.Pitch);
        }
    }
    if (N.Number==23 || N.Number==24) assert(M.StarletParts[Story::OpenCase]->Visible!=M.StarletParts[Story::ClosedCase]->Visible || N.Lobby());
    for (int I=0;I<M.StarletLights.Num();++I)
    {
        const auto* L=M.StarletLights[I];
        const auto Spec=Story::Lights(N)[I];
        assert(L->Visible==(Spec.Lobby==N.Lobby()) && Near(L->Location,At(Story::LightPosition(N,I))));
        assert(L->Color.R==Spec.R && L->Color.G==Spec.G && L->Color.B==Spec.B);
        assert(L->Range==Spec.Range && L->Shadows==Story::Shadows(N,I));
        if (L->Visible) assert(L->Power==Story::Output(N,I));
    }
    if (N.Number!=93 && N.Number!=91 && N.Number!=90 && N.Number!=89 && N.Number!=88 && N.Number!=87 && N.Number!=86 && N.Number!=85 && N.Number!=84 && N.Number!=83 && N.Number!=82 && N.Number!=80 && N.Number!=79 && N.Number!=78 && N.Number!=77 && N.Number!=76 && N.Number!=75 && N.Number!=74 && N.Number!=73 && N.Number!=72 && N.Number!=71 && N.Number!=70 && N.Number!=69 && N.Number!=68 && N.Number!=67 && N.Number!=66 && N.Number!=65 && N.Number!=64 && N.Number!=63 && N.Number!=62 && N.Number!=60 && N.Number!=59 && N.Number!=57 && N.Number!=56 && N.Number!=55 && N.Number!=54 && N.Number!=52 && N.Number!=51 && N.Number!=50 && N.Number!=49 && N.Number!=48 && N.Number!=45 && N.Number!=44 && N.Number!=43 && N.Number!=42 && N.Number!=41 && N.Number!=40 && N.Number!=39 && N.Number!=38 && N.Number!=37 && N.Number!=36 && N.Number!=29 && N.Number!=30 && N.Number!=33 && N.Number!=34) assert(M.StarletParts[Story::Torch]->Visible==N.Lobby());
    if (N.Lobby() && N.Number!=30 && N.Number!=60) assert((M.StarletLights[7]->Power>0.)==(N.Now==Step::Wire && N.Held>0.));
    const auto Check=[&](const UPosadkaHero* Actor,bool Role,Story::Mark P,bool Visible)
    {
        assert(Actor->HasRole(Role) && Actor->Visible==Visible);
        assert(Near(Actor->Location,{P.X,P.Y,P.Z}) && Actor->Rotation.Yaw==P.Yaw);
        if (Visible) assert(Actor->Stamp==N.Clock);
    };
    Check(M.StarletPatient,false,Story::Writer(N),Story::ShowWriter(N));
    Check(M.StarletFriend,true,Story::Partner(N),Story::ShowPartner(N));
    if (N.Number==93) return 1; // SummitWorld проверяет смену планов без привязки к номерам.
    if (N.Number==91) {assert(View.Cut>=970 && View.Cut<=997);return 1ull<<(View.Cut-970);}
    if (N.Number==90) {assert(View.Cut>=940 && View.Cut<=966);return 1ull<<(View.Cut-940);}
    if (N.Number==89) {assert(View.Cut>=910 && View.Cut<=969);return 1ull<<(View.Cut-910);}
    if (N.Number==88) {assert(View.Cut>=880 && View.Cut<=900);return 1ull<<(View.Cut-880);}
    if (N.Number==87) {assert(View.Cut>=851 && View.Cut<=868);return 1ull<<(View.Cut-851);}
    if (N.Number==86) {assert(View.Cut>=831 && View.Cut<=849);return 1ull<<(View.Cut-831);}
    if (N.Number==85) {assert(View.Cut>=811 && View.Cut<=830);return 1ull<<(View.Cut-811);}
    if (N.Number==84) {assert(View.Cut>=791 && View.Cut<=810);return 1ull<<(View.Cut-791);}
    if (N.Number==83) {assert(View.Cut>=771 && View.Cut<=787);return 1ull<<(View.Cut-771);}
    if (N.Number==82) {assert(View.Cut>=751 && View.Cut<=765);return 1ull<<(View.Cut-751);}
    if (N.Number==80) {assert(View.Cut>=731 && View.Cut<=747);return 1ull<<(View.Cut-731);}
    if (N.Number==79)
    {
        const auto& V=N.Halt;
        const bool After=V.Now==PosadkaHalt::Phase::After;
        const double T=V.T+1.e-6;
        assert((View.Cut==1794)==(After && V.Part()==0 && T>=1.));
        if (After && V.Part()==1) assert(View.Cut==727);
        if (View.Cut==1794)
        {
            assert(V.Pick>=1 && V.Pick<=3 && V.Audible());
            assert(V.Say().Actor==(V.Pick==3 ? PosadkaHalt::Voice::Utug:PosadkaHalt::Voice::Tsarev));
            return 1ull<<19;
        }
        if (View.Cut>=1791 && View.Cut<=1793)
        {
            assert(N.Halt.Pick==1);
            if (View.Cut==1791) assert(N.Halt.Now==PosadkaHalt::Phase::Source && N.Halt.T>=7.76);
            if (View.Cut==1793) assert(N.Halt.Now==PosadkaHalt::Phase::Listen);
            return 1ull<<(16+View.Cut-1791);
        }
        assert(View.Cut>=715 && View.Cut<=730);
        return 1ull<<(View.Cut-715);
    }
    if (N.Number==78) {assert(View.Cut>=699 && View.Cut<=714);return 1ull<<(View.Cut-699);}
    if (N.Number==77) {assert(View.Cut>=679 && View.Cut<=698);return 1ull<<(View.Cut-679);}
    if (N.Number==76) {assert(View.Cut>=662 && View.Cut<=678);return 1ull<<(View.Cut-662);}
    if (N.Number==75) {assert(View.Cut>=648 && View.Cut<=661);return 1ull<<(View.Cut-648);}
    if (N.Number==74) {assert(View.Cut>=632 && View.Cut<=647);return 1ull<<(View.Cut-632);}
    if (N.Number==73) {assert(View.Cut>=616 && View.Cut<=631);return 1ull<<(View.Cut-616);}
    if (N.Number==72) {assert(View.Cut>=600 && View.Cut<=615);return 1ull<<(View.Cut-600);}
    if (N.Number==71) {assert(View.Cut>=584 && View.Cut<=599);return 1ull<<(View.Cut-584);}
    if (N.Number==70) {assert(View.Cut>=568 && View.Cut<=583);return 1ull<<(View.Cut-568);}
    if (N.Number==69) {assert(View.Cut>=549 && View.Cut<=567);return 1ull<<(View.Cut-549);}
    if (N.Number==68) {assert(View.Cut>=528 && View.Cut<=548);return 1ull<<(View.Cut-528);}
    if (N.Number==57) {assert(View.Cut>=352 && View.Cut<=360);return 1ull<<(View.Cut-352);}
    if (N.Number==67) {assert(View.Cut>=506 && View.Cut<=527);return 1ull<<(View.Cut-506);}
    if (N.Number==66) {assert(View.Cut>=480 && View.Cut<=505);return 1ull<<(View.Cut-480);}
    if (N.Number==65) {assert(View.Cut>=463 && View.Cut<=479);return 1ull<<(View.Cut-463);}
    if (N.Number==64) {assert(View.Cut>=442 && View.Cut<=462);return 1ull<<(View.Cut-442);}
    if (N.Number==63) {assert(View.Cut>=421 && View.Cut<=441);return 1ull<<(View.Cut-421);}
    if (N.Number==62) {assert(View.Cut>=401 && View.Cut<=418);return 1ull<<(View.Cut-401);}
    if (N.Number==60) {assert(View.Cut>=381 && View.Cut<=395);return 1ull<<(View.Cut-381);}
    if (N.Number==59) {assert(View.Cut>=361 && View.Cut<=371);return 1ull<<(View.Cut-361);}
    if (N.Number==56) {assert(View.Cut>=340 && View.Cut<=351);return 1ull<<(View.Cut-340);}
    if (N.Number==55) {assert(View.Cut>=329 && View.Cut<=339);return 1ull<<(View.Cut-329);}
    if (N.Number==54) {assert(View.Cut>=318 && View.Cut<=328);return 1ull<<(View.Cut-318);}
    if (N.Number==52) {assert(View.Cut>=304 && View.Cut<=317);return 1ull<<(View.Cut-304);}
    if (N.Number==51) {assert(View.Cut>=288 && View.Cut<=303);return 1ull<<(View.Cut-288);}
    if (N.Number==50) {assert(View.Cut>=272 && View.Cut<=287);return 1ull<<(View.Cut-272);}
    if (N.Number==49) {assert(View.Cut>=256 && View.Cut<=271);return 1ull<<(View.Cut-256);}
    if (N.Number==48) {assert(View.Cut>=240 && View.Cut<=251);return 1ull<<(View.Cut-240);}
    if (N.Number==45) {assert(View.Cut>=224 && View.Cut<=238);return 1ull<<(View.Cut-224);}
    if (N.Number==44) {assert(View.Cut>=214 && View.Cut<=222);return 1ull<<(View.Cut-214);}
    if (N.Number==43) {assert(View.Cut>=204 && View.Cut<=214);return 1ull<<(View.Cut-204);}
    if (N.Number==42) {assert(View.Cut>=193 && View.Cut<=203);return 1ull<<(View.Cut-193);}
    if (N.Number==41) {assert(View.Cut>=181 && View.Cut<=192);return 1ull<<(View.Cut-181);}
    if (N.Number==40) {assert(View.Cut>=163 && View.Cut<=180);return 1ull<<(View.Cut-163);}
    if (N.Number==39) {assert(View.Cut>=144 && View.Cut<=162);return 1ull<<(View.Cut-144);}
    if (N.Number==38) {assert(View.Cut>=124 && View.Cut<=143);return 1ull<<(View.Cut-124);}
    if (N.Number==37) {assert(View.Cut>=111 && View.Cut<=(N.Warm.Filming() ? 137:123));return 1ull<<(View.Cut-111);}
    if (N.Number==36) {assert(View.Cut>=100 && View.Cut<=111);return 1ull<<(View.Cut-100);}
    if (N.Number==34) {assert(View.Cut>=80 && View.Cut<=92);return 1ull<<(View.Cut-80);}
    if (N.Number==33) {assert(View.Cut>=71 && View.Cut<=79);return 1ull<<(View.Cut-71);}
    assert(View.Cut>=0 && View.Cut<64);
    return 1ull<<View.Cut;
}
static void Restored(APosadkaMode& M,bool Ticking)
{
    assert(!M.Motel.Active() && !M.StarletRoom && !M.StarletEye && !M.StarletPatient && !M.StarletFriend);
    assert(!M.bStarletPaused && !M.StarletReturn.IsValid() && !M.StarletCar.IsValid() && M.StarletCut==-1 && M.Car->Ticking==Ticking);
    assert(!M.StarletLights.Num() && !M.StarletParts.Num() && !M.SpotCars.Num());
    assert(!M.WarmGuest);
    for (const auto& Guest:M.Stage.Guests) assert(!Guest.Alive);
    for (const auto& Room:M.Stage.Rooms) assert(!Room.Alive);
    for (const auto& Eye:M.Stage.Cameras) assert(!Eye.Alive);
    const int Cuts=M.User.Cuts;
    M.StopStarlet();
    assert(Cuts==M.User.Cuts);
}

static void MotelRecovery()
{
    for (int Page:{23,24}) for (bool Foot:{false,true}) for (int Fault=0;Fault<9;++Fault)
    {
        APosadkaMode M(Foot);
        Open(M,Page,Foot);
        M.Stage.MissingLens=Fault==0;
        if (!Fault) assert(!M.StartStarlet() && M.User.View==M.User.Pawn && M.Car->Ticking);
        else
        {
            assert(M.StartStarlet() && !M.Car->Ticking);
            if (Fault==1) M.StarletEye->MissingLens=true;
            if (Fault==2) M.StarletEye->Camera.Alive=false;
            if (Fault==3) M.StarletEye->Camera.Registered=false;
            if (Fault==4) M.StarletRoom->Home.Registered=false;
            if (Fault==5) M.StarletParts[Story::Reception]->Registered=false;
            if (Fault==6) M.StarletLights[0]->Registered=false;
            if (Fault==7) M.StarletPatient->Registered=false;
            if (Fault==8) M.StarletFriend->Registered=false;
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.User.View==M.User.Pawn);
        Restored(M,true);
        M.Stage.MissingLens=false;
        Open(M,Page,Foot);
        assert(M.StartStarlet());
        Verify(M);
        M.StopStarlet();
        Restored(M,true);
    }
    // R в начале №23 перемещает камеру к стойке в пределах того же плана.
    APosadkaMode M;
    Open(M,23,true);
    assert(M.StartStarlet());
    const auto Start=M.StarletEye->GetActorLocation();
    const int Cuts=M.User.Cuts;
    for (int I=0;I<30;++I) {M.Motel.Advance(.1,{});assert(M.UpdateStarlet());}
    assert(!Near(Start,M.StarletEye->GetActorLocation()) && M.User.Cuts==Cuts);
    Open(M,23,true);
    assert(M.UpdateStarlet() && Near(Start,M.StarletEye->GetActorLocation()) && M.User.Cuts==Cuts+1);
    assert(M.UpdateStarlet() && M.User.Cuts==Cuts+1);
    M.StopStarlet();
    Restored(M,true);
    std::fprintf(stderr,"StarletWorld: 36 component failures with re-entry, one camera cut on desk retry OK\n");
}

static unsigned long long Run(int Hz,int Page,bool Foot)
{
    APosadkaMode M(Foot);
    const bool Ticking=M.Car->Ticking=Foot;
    assert(!M.StartStarlet() && M.CanEnterStarlet());
    Open(M,Page,Foot);
    assert(M.StartStarlet() && !M.StartStarlet());
    auto& N=M.Motel;
    int Frames=0;
    unsigned long long Seen=Verify(M);
    while (!N.Ready() && Frames<Hz*18)
    {
        Story::Command Keys;
        if (N.Now==Step::Desk) Keys.Pick=2;
        if (N.InWindow()){Keys.Held=true;Keys.Act=N.Held==0.;}
        if (N.Now==Step::Bag || N.Now==Step::Key || N.Now==Step::Study) Keys.Act=true;
        if (N.Now==Step::Search) Keys.Pick=N.Seen==0 ? 1:2;
        if (N.Now==Step::Decide)
        {
            if (Foot && !N.SameMark()) Keys.Act=true;
            else Keys.Pick=Foot ? 3:1;
        }
        if (N.Now==Step::Compare)
        {
            if (N.SameMark()) Keys.Act=true;
            else if (N.Compared==1) Keys.Shift=1;
        }
        const int Last=M.StarletCut,Cuts=M.User.Cuts;
        N.Advance(1./Hz,Keys);
        assert(M.UpdateStarlet());
        Seen|=Verify(M);
        assert(M.User.Cuts==Cuts+int(Last!=M.StarletCut));
        ++Frames;
    }
    assert(N.Ready() && (Page==23 ? N.Helped:N.Seen==3));
    std::printf("%d,%d,%d,%d,%d,%04llx\n",Hz,Page,Foot,Frames,M.User.Cuts,Seen);
    // Повтор до подтверждения использует прежние объекты, затем полный выход.
    Open(M,Page,Foot);
    assert(M.UpdateStarlet() && M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1);
    Verify(M);
    M.StopStarlet();
    assert(M.User.View==M.User.Pawn);
    Restored(M,Ticking);
    return Seen;
}

static void Failures(bool Dawn=false,bool Steps=false,bool Delights=false,bool Checkout=false,bool Home=false)
{
    for (int Fail=0;Fail<15;++Fail)
    {
        APosadkaMode M(!Dawn && !Checkout && !Home);
        if (Home) M.Motel=HomeReview::Start();
        else if (Checkout) M.Motel=CheckoutReview::Start();
        else if (Delights) M.Motel=DelightsReview::Start(1);
        else if (Steps) M.Motel=StepsReview::Start();
        else if (Dawn) M.Motel=DawnReview::Start(3);
        else Open(M,24,true);
        if (Fail==0) M.Stage.FailRoom=true;
        if (Fail==1) M.Stage.FailEye=true;
        if (Fail==2) M.Stage.FailAt=Steps || Home ? 1:Dawn ? Story::Reception:Story::Bird;
        if (Fail==3) M.User.Refuse=true;
        if (Fail<4) assert(!M.StartStarlet());
        else
        {
            assert(M.StartStarlet());
            if (Fail==4) M.StarletPatient->Utug=true;
            if (Fail==5) M.StarletFriend->Utug=false;
            if (Fail==6) M.StarletLights[1]->Alive=false;
            if (Fail==7) M.StarletParts[Steps || Delights || Home ? 0:Story::Memo]->Alive=false;
            if (Fail==8) M.User.View=&M.Other;
            if (Fail==9) M.User.View=M.User.Pawn=&M.Other;
            if (Fail==10) M.StarletEye->Destroy();
            if (Fail==11) M.StarletRoom->Destroy();
            if (Fail==12) M.StarletParts.pop_back();
            if (Fail==13) M.User.Pawn=&M.Other;
            if (Fail==14) {M.Other.Ticking=false;M.Car=&M.Other;}
            assert(!M.UpdateStarlet());
        }
        M.StopStarlet();
        assert(M.DawnStops==int(Dawn) && M.StepsStops==int(Steps) && M.DelightsStops==int(Delights));
        assert(M.CheckoutStops==int(Checkout) && M.HomeStops==int(Home));
        assert(M.User.View==((Fail==8 || Fail==9) ? &M.Other:M.User.Pawn));
        if (Fail==14) {assert(!M.Other.Ticking && M.Parked.Ticking);M.Car=&M.Parked;}
        Restored(M,true);
    }
}
#include "DawnWorld.inl"
#include "StepsWorld.inl"
#include "DelightsWorld.inl"
#include "CheckoutWorld.inl"
#include "HomeWorld.inl"
#include "SpotWorld.inl"
#include "WarmWorld.inl"
#include "MarketWorld.inl"
#include "DuetWorld.inl"
#include "SpareWorld.inl"
#include "OpenAirWorld.inl"
#include "EightWorld.inl"
#include "BraceWorld.inl"
#include "CourtesyWorld.inl"
#include "BusStopWorld.inl"
#include "AdvanceWorld.inl"
#include "BackwaterWorld.inl"
#include "ClashWorld.inl"
#include "SummitWorld.inl"
#include "TermsWorld.inl"
#include "DeskWorld.inl"
#include "PardonWorld.inl"
#include "LandingWorld.inl"
#include "RotorWorld.inl"
#include "RoccoWorld.inl"
#include "RoofWorld.inl"
#include "GraceWorld.inl"
#include "PriceWorld.inl"
#include "WharfWorld.inl"
#include "GiftWorld.inl"
#include "ReelWorld.inl"
#include "HaltWorld.inl"
#include "SpoolWorld.inl"
#include "LotWorld.inl"
#include "SilenceWorld.inl"
#include "PierWorld.inl"
#include "ApronWorld.inl"
#include "CargoWorld.inl"
#include "RelayWorld.inl"
#include "MidnightWorld.inl"
#include "AirliftWorld.inl"
#include "LeftWorld.inl"
#include "MeetWorld.inl"
#include "ScoreWorld.inl"
#include "HeirWorld.inl"
#include "CinemaWorld.inl"
#include "SoloWorld.inl"
#include "TourWorld.inl"
#include "SuiteWorld.inl"
#include "FundWorld.inl"
#include "StudioWorld.inl"
#include "WindowWorld.inl"
#include "ContractWorld.inl"
#include "LatchWorld.inl"
#include "WallWorld.inl"
#include "LetterWorld.inl"
#include "ProofWorld.inl"
#include "AppraisalWorld.inl"

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--dawn") return DawnCases();
    if (argc==2 && std::string_view(argv[1])=="--steps") return StepsCases();
    if (argc==2 && std::string_view(argv[1])=="--delights") return DelightsCases();
    if (argc==2 && std::string_view(argv[1])=="--checkout") return CheckoutCases();
    if (argc==2 && std::string_view(argv[1])=="--eight") return EightCases();
    if (argc==2 && std::string_view(argv[1])=="--brace") return BraceCases();
    if (argc==2 && std::string_view(argv[1])=="--courtesy") return CourtesyCases();
    if (argc==2 && std::string_view(argv[1])=="--busstop") return BusStopCases();
    if (argc==2 && std::string_view(argv[1])=="--advance") return AdvanceCases();
    if (argc==2 && std::string_view(argv[1])=="--backwater") return BackwaterCases();
    if (argc==2 && std::string_view(argv[1])=="--summit") return SummitCases();
    if (argc==2 && std::string_view(argv[1])=="--terms") return TermsCases();
    if (argc==2 && std::string_view(argv[1])=="--clash") return ClashCases();
    if (argc==2 && std::string_view(argv[1])=="--desk") return DeskCases();
    if (argc==2 && std::string_view(argv[1])=="--pardon") return PardonCases();
    if (argc==2 && std::string_view(argv[1])=="--landing") return LandingCases();
    if (argc==2 && std::string_view(argv[1])=="--rotor") return RotorCases();
    if (argc==2 && std::string_view(argv[1])=="--rocco") return RoccoCases();
    if (argc==2 && std::string_view(argv[1])=="--roof") return RoofCases();
    if (argc==2 && std::string_view(argv[1])=="--grace") return GraceCases();
    if (argc==2 && std::string_view(argv[1])=="--price") return PriceCases();
    if (argc==2 && std::string_view(argv[1])=="--wharf") return WharfCases();
    if (argc==2 && std::string_view(argv[1])=="--gift") return GiftCases();
    if (argc==2 && std::string_view(argv[1])=="--reel") return ReelCases();
    if (argc==2 && std::string_view(argv[1])=="--halt") return HaltCases();
    if (argc==2 && std::string_view(argv[1])=="--spool") return SpoolCases();
    if (argc==2 && std::string_view(argv[1])=="--lot") return LotCases();
    if (argc==2 && std::string_view(argv[1])=="--silence") return SilenceCases();
    if (argc==2 && std::string_view(argv[1])=="--pier") return PierCases();
    if (argc==2 && std::string_view(argv[1])=="--apron") return ApronCases();
    if (argc==2 && std::string_view(argv[1])=="--cargo") return CargoCases();
    if (argc==2 && std::string_view(argv[1])=="--relay") return RelayCases();
    if (argc==2 && std::string_view(argv[1])=="--midnight") return MidnightCases();
    if (argc==2 && std::string_view(argv[1])=="--airlift") return AirliftCases();
    if (argc==2 && std::string_view(argv[1])=="--left") return LeftCases();
    if (argc==2 && std::string_view(argv[1])=="--meet") return MeetCases();
    if (argc==2 && std::string_view(argv[1])=="--score") return ScoreCases();
    if (argc==2 && std::string_view(argv[1])=="--heir") return HeirCases();
    if (argc==2 && std::string_view(argv[1])=="--cinema") return CinemaCases();
    if (argc==2 && std::string_view(argv[1])=="--solo") return SoloCases();
    if (argc==2 && std::string_view(argv[1])=="--tour") return TourCases();
    if (argc==2 && std::string_view(argv[1])=="--suite") return SuiteCases();
    if (argc==2 && std::string_view(argv[1])=="--fund") return FundCases();
    if (argc==2 && std::string_view(argv[1])=="--studio") return StudioCases();
    if (argc==2 && std::string_view(argv[1])=="--window") return WindowCases();
    if (argc==2 && std::string_view(argv[1])=="--contract") return ContractCases();
    if (argc==2 && std::string_view(argv[1])=="--openair") return OpenAirCases();
    if (argc==2 && std::string_view(argv[1])=="--spare") return SpareCases();
    if (argc==2 && std::string_view(argv[1])=="--latch") return LatchCases();
    if (argc==2 && std::string_view(argv[1])=="--wall") return WallCases();
    if (argc==2 && std::string_view(argv[1])=="--letter") return LetterCases();
    if (argc==2 && std::string_view(argv[1])=="--duet") return DuetCases();
    if (argc==2 && std::string_view(argv[1])=="--proof") return ProofCases();
    if (argc==2 && std::string_view(argv[1])=="--appraisal") return AppraisalCases();
    if (argc==2 && std::string_view(argv[1])=="--market") return MarketCases();
    if (argc==2 && std::string_view(argv[1])=="--warm") return WarmCases();
    if (argc==2 && std::string_view(argv[1])=="--spot") return SpotCases();
    if (argc==2 && std::string_view(argv[1])=="--home") return HomeCases();
    if (argc!=1) return 2;
    APosadkaMode M;
    assert(M.CanEnterStarlet());
    for (auto* Flag:{&M.bMap,&M.bGarage}){*Flag=true;assert(!M.CanEnterStarlet());*Flag=false;}
    for (auto* Flag:{&M.bChapters,&M.Foot.Hero,&M.Foot.Ground,&M.Parked.Parked,&M.User.Alive})
    {
        *Flag=false;assert(!M.CanEnterStarlet());*Flag=true;
    }
    M.Pursuit.Stars=1;assert(!M.CanEnterStarlet());M.Pursuit.Stars=0;
    M.Parked.Overturned=true;assert(!M.CanEnterStarlet());M.Parked.Overturned=false;
    M.Foot.Velocity.X=10.;assert(!M.CanEnterStarlet());
    M.Foot.Velocity.X=9.99;assert(M.CanEnterStarlet());
    M.User.View=&M.Other;assert(!M.CanEnterStarlet());
    M.Walker=nullptr;M.Suitable=false;assert(!M.CanEnterStarlet());
    Failures();
    MotelRecovery();
    {
        APosadkaMode Leaving;
        Open(Leaving,23,true);
        assert(Leaving.StartStarlet());
        const int Before=Leaving.User.Cuts;
        Leaving.StopStarlet(false);
        assert(Before==Leaving.User.Cuts);
        Restored(Leaving,false);
    }
    std::puts("hz,page,foot,frames,cuts,shot_mask_hex");
    for (int Hz:{30,60,120})
    {
        unsigned long long Seen=0;
        for (int Page:{23,24}) for (bool Foot:{false,true}) Seen|=Run(Hz,Page,Foot);
        assert(Seen==0xfffffu);
    }
}
