// Real UPosadkaHero methods and skin uploads. Only UE types, materials,
// mesh storage and the prepared asset cache are simulated. No rendering.
#include "PosadkaStationPose.h"
#include "PosadkaDelivery.h"
#include "PosadkaFirstPose.h"
#include "PosadkaCafePose.h"
#include "PosadkaGatePose.h"
#include "PosadkaSpotterPose.h"
#include "PosadkaRowPose.h"
#include "PosadkaTwoYearsPose.h"
#include "PosadkaTermsPose.h"
#include "PosadkaDitchPose.h"
#include "PosadkaDoorwayPose.h"
#include "PosadkaSillSeat.h"
#include "PosadkaShotRelease.h"
#include "PosadkaWardPose.h"
#include "PosadkaWestStage.h"
#include "PosadkaBulletinStage.h"
#include "PosadkaShiftStage.h"
#include "PosadkaBillStage.h"
#include "PosadkaStarletStage.h"
#include "PosadkaBridgeSoles.h"
#include "PosadkaRailGrip.h"
#include "PosadkaTransfer.h"
#include <optional>
#include "PosadkaLineup.h"
#include "PosadkaWardPush.h"
#include "../BusStopReview.h"
#include "PosadkaEncorePose.h"
#include "PosadkaFingers.h"
#include "PosadkaEncoreHead.h"
#include "PosadkaEncoreTrim.h"
#include "PosadkaPortrait.h"
#include "PosadkaScalp.h"
#include "PosadkaUtug.h"
#include "PosadkaWardrobe.h"
#include <string>
#include "PosadkaFooting.h"
#include "PosadkaPlant.h"
#include "PosadkaWaitingPose.h"
#include "PosadkaReunionLook.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>

#define TEXT(x) x
#define UE_LOG(...)
#define UE_ARRAY_COUNT(x) std::size(x)
using int32=int32_t;
using TCHAR=char;
constexpr int INDEX_NONE=-1;
namespace FMemory {constexpr auto Memcpy=std::memcpy;constexpr auto Memcmp=std::memcmp;}
namespace FMath
{
float Fmod(float A,float B){return std::fmod(A,B);}
float Max(float A,float B){return std::max(A,B);}
float Abs(float A){return std::abs(A);}
float Clamp(float A,float B,float C){return std::clamp(A,B,C);}
}
template<class T> struct TSharedPtr:std::shared_ptr<T>
{
    bool IsValid()const{return bool(*this);}
    void Reset(){this->reset();}
};
template<class T> TSharedPtr<T> MakeShared(){return {std::make_shared<T>()};}
template<class T> bool IsValid(T* P){return P!=nullptr;}
template<class T> struct TArray:std::vector<T>
{
    void Reserve(int N){this->reserve(N);}
    void SetNum(int N){this->resize(N);}
    void SetNumUninitialized(int N){SetNum(N);}
    void Append(const T* P,int N){this->assign(P,P+N);}
    template<class... A>void Emplace(A... V){this->push_back({V...});}
};
struct FString
{
    static FString Printf(const char*,const char*,const char*,const char*){return {};}
    const char* operator*()const{return "";}
};
struct UMaterialInterface{};
template<class T> T* LoadObject(void*,const char*){static T Mat;return &Mat;}
struct FVector{double X,Y,Z;bool operator==(const FVector&)const=default;};
FVector operator+(FVector A,FVector B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
FVector operator-(FVector A,FVector B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
struct APosadkaCar
{
    int Variant=0;
    mutable float Lever=0.f;
    void SetLeverAngle(float Angle) const {Lever=Angle;}
    int VersionIndex() const { return Variant; }
};
#include "Ground.inl"
template<class T> const T* Cast(const FloorProbe* Query) { return Query->Vehicle; }
struct FVector2D{float X,Y;};
struct FColor{uint8_t R,G,B,A;};
struct FProcMeshTangent{FVector V;bool Sign;};
struct FRotationMatrix
{
    FVector X,Z;
    static FRotationMatrix MakeFromXZ(FVector A,FVector B){return {A,B};}
    FRotationMatrix ToQuat()const{return *this;}
};
class UProceduralMeshComponent
{
public:
    struct Section{TArray<FVector> P;int Updates=0;UMaterialInterface* Material=nullptr;bool Visible=true;};
    Section Parts[6];
    int Count=0;
    FVector Forward{},Up{},Origin{};
    void SetVisibility(bool Show){assert(Show);}
    bool IsRegistered()const{return true;}
    int GetNumSections()const{return Count;}
    void SetRelativeLocationAndRotation(FVector P,FRotationMatrix R){Forward=R.X;Up=R.Z;Origin=P;}
    void SetMaterial(int I,UMaterialInterface* M){Parts[I].Material=M;}
    UMaterialInterface* GetMaterial(int I)const{return Parts[I].Material;}
    bool IsMeshSectionVisible(int I) const
    {
        assert(I>=0 && I<Count && !Parts[I].P.empty());
        return Parts[I].Visible;
    }
    void SetMeshSectionVisible(int I,bool Show)
    {
        assert(IsMeshSectionVisible(I)!=Show);
        Parts[I].Visible=Show;
    }
    void ClearAllMeshSections(){*this={};}
    void CreateMeshSection(int I,const TArray<FVector>& P,const TArray<int32>& Idx,const TArray<FVector>& N,
        const TArray<FVector2D>& UV,const TArray<FColor>& Tint,const TArray<FProcMeshTangent>& T,bool)
    {
        assert(Parts[I].Material && Parts[I].P.empty() && !Idx.empty());
        assert(P.size()==N.size() && P.size()==UV.size() && P.size()==Tint.size() && P.size()==T.size());
        Count=std::max(Count,I+1);
        Parts[I].P=P;
    }
    void UpdateMeshSection(int I,const TArray<FVector>& P,const TArray<FVector>&,
        const TArray<FVector2D>&,const TArray<FColor>&,const TArray<FProcMeshTangent>&)
    {
        assert(!P.empty() && P.size()==Parts[I].P.size());
        Parts[I].P=P;
        ++Parts[I].Updates;
    }
};
#include "Streams.inl"
namespace PosadkaStory
{
// У аксессуаров моделируем только наличие компонентов и обновление секции.
UProceduralMeshComponent* MakeProp(void*,const Handset::Mesh& Item,const Handset::Mesh* Trim)
{
    static UProceduralMeshComponent Objects[2];
    assert(!Item.Vertices.empty() && (!Trim || !Trim->Vertices.empty()));
    return &Objects[Trim!=nullptr];
}
void UploadProp(UProceduralMeshComponent* Object,int Part,const Handset::Mesh& Trim,bool Create)
{
    assert(Object && Part==1 && !Create && !Trim.Vertices.empty());
}
}
std::vector<uint8_t> Read(const char* Name);
struct FHeroData
{
    PosadkaGait::Library Clips;
    TSharedPtr<const PosadkaRig::Model> Actors[2];
    int Chosen[2]{};
    auto Avatar(bool U)const{return Actors[U];}
    // This harness supplies the two protagonists only. Never substitute a hero for the captain.
    static TSharedPtr<const PosadkaRig::Model> Captain(){std::abort();}
    static inline const char* Wardrobe=nullptr;
    static UMaterialInterface* Outfit(bool Utug,int Slot,TSharedPtr<const PosadkaRig::Section>& Piece)
    {
        if (!Wardrobe) return nullptr;
        const auto Path=std::string(Wardrobe)+"/runtime/wardrobe/"+(Utug ? "utug_":"hero_")+std::to_string(Slot)+".wear";
        const auto Bytes=Read(Path.c_str());
        auto Body=std::make_shared<PosadkaRig::Section>();
        assert(PosadkaWardrobe::Read(*Body,Utug,Slot,Bytes.data(),Bytes.size()));
        Piece={Body};
        return LoadObject<UMaterialInterface>(nullptr,Path.c_str());
    }
};
struct FPosadkaHeroPose;
struct UPosadkaHero
{
    UProceduralMeshComponent Main,Top,*Skin=&Main,*Head=&Top,*EncoreCape=nullptr;
    UProceduralMeshComponent *CaptainHat=nullptr,*CaptainJacket=nullptr;
    UProceduralMeshComponent* EncoreBand=nullptr;
    bool bPartner=false,bPassenger=false,bCaptain=false,bMedic=false;
    bool HasCaptain()const;
    FTransform Transform;
    FloorProbe Probe;
    bool Visible=true;
    const FloorProbe* GetWorld()const{return &Probe;}
    const FloorProbe* GetOwner()const{return &Probe;}
    bool IsVisible()const{return Visible;}
    const FTransform& GetComponentTransform()const{return Transform;}
    FVector GetComponentLocation()const{return Transform.Location;}
    PosadkaLocomotion::Root FootOrigin()const;
    PosadkaLocomotion::Floor GroundAt(float,float)const;
    float DoorMotion(float,const FVector&,bool,float,const FVector&,const PosadkaSill::Frame&);
    void Advance(float,float,bool,const FVector&,float,float,bool);
    void ShowForShot();
    void SetVisibility(bool V,bool){Visible=V;}
    void PerformMoment(int,bool,float,const PosadkaReunion::Moment*);
    void LookAtPartner(float,float,float);
    int TakeOutfit=INDEX_NONE;
    TSharedPtr<FPosadkaHeroPose> Pose;
    bool Ready()const;
    bool HasRole(bool)const;
    bool RebuildAvatar(bool);
    bool Photograph(bool,const PosadkaPassenger::Frame&,float,const PosadkaFace::Cue* =nullptr);
    void ForRecording(bool,int32);
    bool ForEncore();
#ifdef P35_BEFORE_MOMENT
    void RecordTake(float,float);
#else
    void RecordTake(float,float,bool);
#endif
    void RowTake(const PosadkaRow::Take&);
    void SpotterTake(const PosadkaSpotter::Cue&);
    void GateTake(const PosadkaGate::Take&);
    void Drive(float,float,const PosadkaFace::Cue* =nullptr,const PosadkaTransfer::Frame* =nullptr);
    void UpdatePose(float Vertical,float Steer,bool bCreate,const PosadkaSpotter::Cue* Guide=nullptr,
                    const PosadkaRow::Take* Row=nullptr,const PosadkaWard::Rescue* Ward=nullptr,
                    const PosadkaWest::Escape* West=nullptr,
                    const PosadkaStarlet::Night* Motel=nullptr,
                    const PosadkaBulletin::Take* News=nullptr,const PosadkaShift::Take* Service=nullptr,
                    const PosadkaBill::Take* Clinic=nullptr);
};
#include "Hero.inl"
#include "Walking.inl"
#include "DoorMotion.inl"
#include "Release.inl"

std::vector<uint8_t> Read(const char* Name)
{
    std::ifstream F(Name,std::ios::binary);
    assert(F);
    return {std::istreambuf_iterator<char>(F),{}};
}
// The base portrait smiles. Check lip corners relative to the central
// seam in model space (mm), independent of the looking-up head pose.
void BusStopActor(const TSharedPtr<FHeroData>& Data)
{
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(true));
    const auto Rise=[](const auto& V,size_t I){return 1000.f*(V.at(I).P.Y-V.at(1621).P.Y);};
    const auto& Bind=S.Avatar->Parts[PosadkaRig::Face].Rest;
    const auto Neutral=S.Expression.Rest;
    const auto& Live=S.Expression.Rest;
    const auto Play=[&](double Seconds)
    {
        const auto Shot=BusStopReview::At(3,Seconds);
        Actor.UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,&Shot);
    };
    Play(24.45);
    assert(S.Previous.Smile>.3f);
    for (size_t I:{1470,10670})
    {
        assert(Rise(Bind,I)>5 && Rise(Neutral,I)<=0 && Rise(Neutral,I)>-1 && Rise(Live,I)>1);
        std::fprintf(stderr,"bus Utug corner=%zu bind_mm=%.3f neutral_mm=%.3f smile_mm=%.3f\n",
                     I,Rise(Bind,I),Rise(Neutral,I),Rise(Live,I));
    }
    Play(27.);
    assert(!S.Previous.Smile && !S.Previous.Tension && !S.Previous.Jaw);
    assert(Live.size()==Neutral.size() && !std::memcmp(Live.data(),Neutral.data(),Live.size()*sizeof(Live[0])));
}

// №37. Припаркованная Читырка снята в комнате Starlet. Актёр вне
// машины. Проверяем, что до компонента доходят пальцы с поправкой
// на обод, затем исходные руки у киоска без остаточного хвата.
void WatchRim(const TSharedPtr<FHeroData>& Data,int Slot)
{
    using namespace PosadkaRig;
    using PosadkaWarm::Phase;
    UPosadkaHero Actor;
    Actor.ForRecording(true,Slot);
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(true) && S.Outfit==Slot && bool(S.Garment)==(Slot!=0));
    const auto& Part=S.Garment ? *S.Garment:S.Avatar->Parts[Body];
    const auto& Hull=Actor.Main.Parts[Body];
    const auto Vector=[](Vec P){return FVector{P.X,P.Y,P.Z};};
    for (int Hz:{30,60,120})
    {
        PosadkaStarlet::Night Shot;
        Shot.Number=37;Shot.Now=PosadkaStarlet::Step::Bed;
        auto& V=Shot.Warm;
        V.Draft=3;V.Cut(Phase::Watch);
        const int Last=46*Hz/10;
        for (int I=0;I<=Last;++I)
        {
            if (I) V.Advance(1./Hz,0,false);
            if (I && I!=3*Hz/2 && I!=5*Hz/2 && I<Last-1) continue;
            Shot.T=V.T;Shot.Clock=V.Clock;
            assert(V.Now==(I==Last ? Phase::Wait:Phase::Watch));
            Actor.UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,&Shot);
            assert(!S.bSeated && !S.bRim && Hull.P.size()==Part.Rest.size());
            float Bones[27*12]{};
            PosadkaWarm::Pose(V,true,Data->Clips,*S.Avatar,Bones);
            std::optional<PosadkaSteeringGrip::Grip> Rim;
            if (I<Last) Rim.emplace(Bones,0.f);
            int Changed[2]{};
            Skin(Part,Bones,0,[&](size_t J,Vec P,Vec N,Vec T)
            {
                const auto& Vertex0=Part.Rest[J];
                const auto Raw=P;
                if (Rim) Rim->Apply(Vertex0,P,&N,&T);
                if ((P+Raw*(-1)).Size2()>1.e-6f) ++Changed[Vertex0.P.X<0];
                assert(Hull.P[J]==Vector(P) && S.Dynamic[0].N[J]==Vector(N));
                assert(S.Dynamic[0].Tangents[J].V==Vector(T));
            });
            for (int Count:Changed) assert(Rim ? Count>100:Count==0);
        }
    }
}

// Вершины из UpdatePose и Streams должны дойти до секции на компоненте.
// При перемотке к началу и выходе из дубля общая модель остаётся исходной.
void BridgeActor(const TSharedPtr<FHeroData>& Data,bool U)
{
    using PosadkaSummit::Phase;
    const auto& Source=*Data->Actors[U];
    const auto Before=Source.Parts[PosadkaRig::Body].Rest;
    auto Reference=Source;
    for (int Slot=0;Slot<(FHeroData::Wardrobe ? PosadkaWardrobe::Count:1);++Slot)
    {
        UPosadkaHero Actor;
        Actor.TakeOutfit=Slot;
        Actor.Pose=MakeShared<FPosadkaHeroPose>();
        auto& S=*Actor.Pose;
        S.Data=Data;
        assert(Actor.RebuildAvatar(U) && S.Outfit==Slot);
        const auto& Part=S.Garment ? *S.Garment:Source.Parts[PosadkaRig::Body];
        const auto Original=Part.Rest;
        PosadkaStarlet::Night Shot;
        Shot.Number=93;
        auto& V=Shot.Summit;
        V.Pick=2;V.WaveEnding=5;V.Pass=true;V.Rhythm=true;
        const auto Play=[&](Phase PhaseAt,double T,float Mix)
        {
            V.Now=PhaseAt;V.T=T;V.Clock=31.72+T;
            Actor.UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,&Shot);
            assert(std::abs(S.Shoes.Applied-Mix)<1.e-6f);
            const auto& Positions=Actor.Main.Parts[0].P;
            assert(Positions.size()==Original.size());
            float B[27*12]{};
            PosadkaBridgeSoles::BindSoles(Reference.Parts[PosadkaRig::Body],Source.Parts[PosadkaRig::Body],Mix);
            PosadkaSummit::Pose(V,U,Data->Clips,Reference,B);
            auto Mesh=Part;
            if (Mix>0) PosadkaBridgeSoles::BindSoles(Mesh,Part,Mix);
            const PosadkaRailGrip::Contact Rail(V,U,B);
            int Changed=0,Gripped=0;
            for (size_t I=0;I<Mesh.Rest.size();++I)
            {
                const auto& J=Mesh.Rest[I];
                if (J.P.Y>.08f && (J.P.Y<.6f || J.P.Y>.8f)) continue;
                auto Expected=PosadkaRig::Bone(B,J).Point(J.P).UE(100);
                const auto OriginalP=Expected;
                Rail.Apply(J,Expected);
                Gripped+=(OriginalP+Expected*(-1)).Size2()>.01f;
                const auto P=Positions[I];
                assert(std::abs(P.X-Expected.X)+std::abs(P.Y-Expected.Y)+std::abs(P.Z-Expected.Z)<.001);
                Changed+=std::memcmp(&Original[I],&J,sizeof(J))!=0;
            }
            assert((Changed>0)==(Mix>0.f));
            if (Rail.Active && Rail.Air>-.56 && Rail.Air<-.255) assert(Gripped>1000);
            if (!Rail.Active) assert(!Gripped);
            assert(!std::memcmp(Original.data(),Part.Rest.data(),Original.size()*sizeof(Original[0])));
            return Positions;
        };
        const auto First=Play(Phase::Wave,0.,0.f);
        const auto Join=Play(Phase::Wave,.36,.5f);
        const auto Step=Play(Phase::Wave,2.05,1.f);
        assert(S.Shoes.Actor.Parts[PosadkaRig::Hair].Rest.empty());
        Play(Phase::Wave,3.02,1.f);
        const double Jump=U ? 5.11:4.34;
        Play(Phase::Wave,Jump-.69,1.f);
        const auto Palm=Play(Phase::Wave,Jump-.40,1.f);
        Play(Phase::Wave,Jump-.12,1.f);
        Play(Phase::Wave,Jump+.07,1.f);
        assert(Play(Phase::Wave,Jump-.40,1.f)==Palm);
        assert(Play(Phase::Wave,2.05,1.f)==Step && Play(Phase::Wave,.36,.5f)==Join);
        assert(Play(Phase::Wave,0.,0.f)==First);
        V.Pick=1;V.WaveEnding=4;
        Play(Phase::Wave,8.6,1.f);
        assert(!S.Shoes.Actor.Parts[PosadkaRig::Hair].Rest.empty());
        Play(Phase::Wave,0.,0.f);
        V.Split=true;V.Pick=2;
        Play(Phase::Apart,1.8,1.f);
        Play(Phase::Apart,8.7,1.f);
        assert(S.Shoes.Actor.Parts[PosadkaRig::Hair].Rest.empty()==U);
        V.Split=false;V.DealMade=true;
        Play(Phase::Stairs,2.,0.f);
        assert(S.Shoes.Actor.Parts[PosadkaRig::Body].Rest.empty() && S.Shoes.Costume.Rest.empty());
        assert(!std::memcmp(Before.data(),Source.Parts[PosadkaRig::Body].Rest.data(),Before.size()*sizeof(Before[0])));
    }
}

#ifndef P35_BEFORE_MOMENT
// «На спор». Меняем версию одной реплики на той же секунде, затем
// перематываем. Сравниваем буферы самого компонента, включая сменную одежду.
void EncoreActor(const TSharedPtr<FHeroData>& Data,bool U,int Slot)
{
    using namespace PosadkaRig;
    UPosadkaHero Actor;
    Actor.ForRecording(U,Slot);
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(U) && S.Outfit==Slot);
    Actor.RecordTake(.5f,0.f,true);
    assert(S.bRecording && !S.bSolo && !S.bEncore);
    assert(Actor.ForEncore() && S.bEncore);
    assert(bool(Actor.EncoreBand)==U && bool(Actor.EncoreCape)==U);
    const auto& Part=S.Garment ? *S.Garment:S.Avatar->Parts[Body];
    int Count=0;
    using Snapshot=std::array<TArray<FVector>,5>;
    const auto Play=[&](float T,bool Solo)
    {
        Actor.RecordTake(T,0.f,Solo);
        ++Count;
        assert(Actor.HasRole(U) && S.bSolo==Solo && S.Seconds==T);
        assert(S.Previous==PosadkaFace::Recording(U,true,T,0.f,Solo));
        float B[27*12]{};
        const float Blink=PosadkaEncore::Pose(U,T,Data->Clips,*S.Avatar,B,Solo);
        assert(S.Closed==S.Previous.Lids(Blink));
        const auto& Main=Actor.Main.Parts;
        const auto& Top=Actor.Top.Parts;
        const PosadkaEncore::Fingers Digits(U,T,B);
        const auto Match=[&](const Section& Mesh,const auto& Points)
        {
            assert(Mesh.Rest.size()==Points.size() && !Points.empty());
            int Moved=0;
            Skin(Mesh,B,0,[&](size_t I,Vec P,Vec N,Vec Tangent)
            {
                if (&Mesh==&Part)
                {
                    const auto Before=P;
                    Digits.Apply(Mesh.Rest[I],P,&N,&Tangent);
                    Moved+=(P+Before*(-1.f)).Size2()>1.e-6f;
                    const FVector Normal{N.X,N.Y,N.Z},Along{Tangent.X,Tangent.Y,Tangent.Z};
                    assert(S.Dynamic[0].N[I]==Normal && S.Dynamic[0].Tangents[I].V==Along);
                }
                const FVector Expected{P.X,P.Y,P.Z};
                assert(Points[I]==Expected);
            });
            if (&Mesh==&Part) assert(Digits.Active ? Moved>100:Moved==0);
            else assert(Moved==0);
        };
        Match(Part,Main[Body].P);
        Match(S.Avatar->Parts[Eyes],Top[Eyes-Lashes].P);
        return Snapshot{Main[Body].P,Main[Face].P,Top[Eyes-Lashes].P,
                        Top[S.Layers-Lashes].P,Top[Teeth-Lashes].P};
    };
    std::array<double,5> Peak{};
    for (int Hz:{30,60,120})
    {
        for (double Time:{4.56,5.75,7.30,10.05,13.95,14.0,14.41,14.59,15.07,15.22,15.55,15.87,16.0})
        {
            const float T=float(std::round(Time*Hz)/Hz);
            const auto Both=Play(T,false),Solo=Play(T,true);
            assert(Play(T,false)==Both);
            if (T<=14.f || T==16.f) assert(Both==Solo);
            if (T>15.f && T<15.5f)
            {
                for (int I:{0,1,2,3}) assert(Both[I]!=Solo[I]);
                if (U) assert(Both[4]==Solo[4] && S.Previous.Jaw==0);
            }
            for (int I=0;I<5;++I)
            {
                assert(Both[I].size()==Solo[I].size());
                for (size_t K=0;K<Both[I].size();++K)
                {
                    const auto D=Both[I][K]-Solo[I][K];
                    Peak[I]=std::max(Peak[I],D.X*D.X+D.Y*D.Y+D.Z*D.Z);
                }
            }
        }
    }
    assert((Peak[4]>0)==!U);
    std::fprintf(stderr,"encore,%d,%d,%d,%zu,%.4f,%.4f,%.4f,%.4f,%.4f\n",
        U,Slot,Count,Part.Rest.size(),10*std::sqrt(Peak[0]),10*std::sqrt(Peak[1]),
        10*std::sqrt(Peak[2]),10*std::sqrt(Peak[3]),10*std::sqrt(Peak[4]));
}
#endif

#include "Driver.inl"
#ifndef P35_BEFORE_MOMENT
#include "RimDrive.inl"
#endif
#include "SeatExchange.inl"
void Check(const TSharedPtr<FHeroData>&,bool);
void Dialogue(const TSharedPtr<FHeroData>&);
void GateActor(const TSharedPtr<FHeroData>&,bool);
void SpotterActor(const TSharedPtr<FHeroData>&,bool);
int main(int argc,char** argv)
{
    assert(argc==4 || argc==5);
    if (argc==5) FHeroData::Wardrobe=argv[4];
    auto Data=MakeShared<FHeroData>();
    const auto G=Read(argv[3]);
    assert(Data->Clips.Load(G.data(),G.size()));
    for (bool U:{false,true})
    {
        const auto R=Read(argv[1+U]);
        auto M=std::make_shared<PosadkaRig::Model>();
        assert(M->Load(R.data(),R.size()) && PosadkaUtug::IsWitness(*M)==U);
        if (!U) assert(PosadkaPortrait::Fit(*M) && PosadkaScalp::Fit(*M));
        assert(PosadkaOral::Fit(*M,U));
        Data->Actors[U]={M};
    }
    if (const char* Mode=std::getenv("P35_RELEASE_MESH"))
    {
        if (std::strcmp(Mode,"rhythm")==0) Release(Data,true,30,1.48f,4,true);
        else Release(Data,false,30,1.90f,-1,true);
        return 0;
    }
    if (std::getenv("P35_RELEASE_CSV"))
    {
        for (int Hz:{30,60,120})
        {
            for (float T:{.89f,1.90f,2.08f,2.80f,3.34f,4.f}) Release(Data,false,Hz,T,-1);
            Release(Data,false,Hz,2.80f,-1,false,true,false);
            for (bool U:{false,true})
            {
                Release(Data,U,Hz,1.48f,4);
                for (int Beat:{0,1,2,3,5}) Release(Data,U,Hz,1.25f,Beat);
                for (int Beat=0;Beat<=5;++Beat) Release(Data,U,Hz,4.25f,Beat,false,false);
                for (int Beat:{2,4,5}) Release(Data,U,Hz,1.48f,Beat,false,true,true,true);
                Release(Data,U,Hz,4.88f,1);
            }
        }
        return 0;
    }
#if !defined(P35_BEFORE_RELEASE) && !defined(P35_BEFORE_MOMENT)
    for (int Slot=0;Slot<(FHeroData::Wardrobe ? PosadkaWardrobe::Count:1);++Slot) WatchRim(Data,Slot);
    if (std::getenv("P35_WATCH_ONLY")) return 0;
    for (int Hz:{30,60,120}) for (bool U:{false,true}) Reveal(Data,U,Hz);
#endif
    std::puts("actor,face_vertices,brow_vertices,teeth_vertices,face_updates,brow_updates,teeth_updates");
    for (bool U:{false,true}) Check(Data,U);
    for (bool U:{false,true}) for (int Hz:{30,60,120})
        for (double Steer:{0.,-.74,-.62,-.47,-.36,-.15,.15,.36,.47,.62,.74}) AtDoor(Data,U,Hz,Steer);
    for (bool U:{false,true}) for (int Hz:{30,60,120}) Walking(Data,U,Hz);
    for (bool U:{false,true}) for (int Hz:{30,60,120}) for (int Beat:{2,4}) MomentFeet(Data,U,Hz,Beat);
#if !defined(P35_BEFORE_RELEASE) && !defined(P35_BEFORE_MOMENT) && !defined(P35_CURB_BASELINE)
    for (bool U:{false,true}) for (int Hz:{30,60,120}) for (bool Other:{false,true})
        RevealCurb(Data,U,Hz,Other);
#endif
    Dialogue(Data);
    for (bool U:{false,true}) SeatExchange(Data,U);
    for (bool U:{false,true}) AtWheel(Data,U);
    BusStopActor(Data);
#ifndef P35_BEFORE_MOMENT
    for (bool U:{false,true}) RimDrive(Data,U);
    for (bool U:{false,true}) for (int Slot=0;Slot<(FHeroData::Wardrobe ? PosadkaWardrobe::Count:1);++Slot)
        EncoreActor(Data,U,Slot);
#endif
    for (bool U:{false,true}) BridgeActor(Data,U);
    for (bool U:{false,true}) GateActor(Data,U);
    for (bool U:{false,true}) SpotterActor(Data,U);
}
// Share one cached actor between a driver and a passenger. The former may
// turn or speak while the latter holds the same shot, and vice versa.
void Check(const TSharedPtr<FHeroData>& Data,bool U)
{
    const auto& Bind=Data->Actors[U]->Parts[PosadkaRig::Face];
    const auto Raw=Bind.Rest;
    auto Neutral=Bind;
    PosadkaFace::Patch Patch;
    Patch.Prepare(Neutral,U);
    Patch.Apply(Neutral,0,0);
    auto Same=[](const auto& A,const auto& B)
    {
        return A.size()==B.size() && !std::memcmp(A.data(),B.data(),A.size()*sizeof(A[0]));
    };
    const auto Rest=PosadkaPassenger::At(U,0,0,0,0);
    const PosadkaFace::Cue Speak{.75f,.1f,.8f,.3f,.85f,.45f,.09f,-.03f};
    UPosadkaHero Driver,Passenger;
    for (auto* A:{&Driver,&Passenger})
    {
        A->Pose=MakeShared<FPosadkaHeroPose>();
        A->bPassenger=A==&Passenger;
        auto& S=*A->Pose;
        S.Data=Data;
        S.bSeated=true;
        S.LastSteer=0;
        S.Grip=Rest;
        assert(A->RebuildAvatar(U));
        assert(Same(S.Expression.Rest,Neutral.Rest));
        assert(!S.BrowHair.Rest.empty() && S.Expression.Rest.data()!=Bind.Rest.data());
    }
    assert(Driver.Pose->Expression.Rest.data()!=Passenger.Pose->Expression.Rest.data());
    auto& D=Driver.Main.Parts[1];
    auto& P=Passenger.Main.Parts[1];
    auto& H=Driver.Top.Parts;
    auto& B=H[Driver.Pose->Layers-PosadkaRig::Lashes];
    auto& PB=Passenger.Top.Parts[Passenger.Pose->Layers-PosadkaRig::Lashes];
    const auto D0=D.P,P0=P.P,B0=B.P,T0=H[3].P,L0=H[0].P,E0=H[1].P;
    assert(!B0.empty() && B0==PB.P && !T0.empty() && !L0.empty());
    Driver.Drive(0,0);
    assert(D.Updates==0 && H[3].Updates==0 && B.Updates==0);
    Driver.Drive(0,0,&Speak);
    assert(D.P!=D0 && B.P!=B0 && H[3].P!=T0 && H[0].P!=L0 && H[1].P!=E0);
    assert(P.P==P0 && PB.P==B0 && Same(Passenger.Pose->Expression.Rest,Neutral.Rest));
    Driver.Drive(0,0,&Speak);
    assert(D.Updates==1 && B.Updates==1 && H[3].Updates==1);
    Driver.Drive(0,0);
    assert(D.P==D0 && B.P==B0 && H[3].P==T0 && H[0].P==L0 && H[1].P==E0);
    assert(Same(Driver.Pose->Expression.Rest,Neutral.Rest));
    Driver.Drive(U ? 1.27f:2.89f,0);
    assert(Driver.Pose->Closed>.99f && H[0].P!=L0 && D.P!=D0);
    Driver.Drive(.2f,0);
    assert(H[0].P==L0 && D.P==D0 && H[2].Updates==0 && Driver.Main.Parts[0].Updates==0);
    assert(Passenger.Photograph(U,Rest,0,&Speak));
    assert(P.P!=P0 && PB.P!=B0 && Passenger.Top.Parts[3].P!=T0 && D.P==D0);
    assert(Passenger.Photograph(U,Rest,0));
    assert(P.P==P0 && PB.P==B0 && Passenger.Top.Parts[3].P==T0);

    assert(Passenger.Main.Parts[0].Updates==0);
    const auto Raising=PosadkaPassenger::At(U,1.f,-12.f,-3.f,.75f);
    const auto Watch=PosadkaFace::FramingPhoto(Raising,{});
    auto Relax=Watch;
    Relax.Downturn=0;
    assert(Passenger.Photograph(U,Raising,.75f,&Relax));
    const auto Before=Passenger.Pose->Expression.Rest;
    const auto Still=Passenger.Main.Parts[0].P;
    assert(Passenger.Photograph(U,Raising,.75f,&Watch));
    assert(Passenger.Main.Parts[0].P==Still);
    float Drop=0;
    for (size_t K=0;K<Before.size();++K)
    {
        const auto& V=Before[K].P;
        const auto& After=Passenger.Pose->Expression.Rest[K].P;
        assert(After.X==V.X && After.Z==V.Z);
        // Асимметрия в центре дуги lip_seal меняет знак на первых
        // 4,24 мм слева. Там допускаем подъём в пределах 1 мкм.
        if (After.Y>V.Y)
            assert(U && V.X<0 && V.X>-.0043f && After.Y-V.Y<=1.e-6f);
        Drop=std::max(Drop,1000.f*(V.Y-After.Y));
    }
    assert(U ? Drop>1.f && Drop<4.5f:Drop==0);
    std::printf("aim utug=%d corner_max_mm=%.4f\n",int(U),Drop);
    assert(Passenger.Photograph(U,Rest,0));
    assert(Same(Passenger.Pose->Expression.Rest,Neutral.Rest));
    assert(P.P==P0 && PB.P==B0);
    const auto Forward=Passenger.Top.Forward;
    assert(Passenger.Photograph(U,PosadkaPassenger::At(U,0,0,0,0,1),0));
    assert(Passenger.Top.Forward!=Forward && P.P!=P0);
    assert(Passenger.Photograph(U,PosadkaPassenger::ShowPrint(U,0),0));
    assert(PB.P!=B0 && Passenger.Pose->bWasClose);
    // На том же кадре выключаем только дожим. Расхождение должно
    // остаться в кисти. Часы поездки отличаются от времени вставки.
    auto Grip=PosadkaPassenger::ShowPrint(U,.85f);
    auto& Stream=Passenger.Pose->Dynamic[0];
    assert(Passenger.Photograph(U,Grip,34.f));
    const auto Fingers=Passenger.Main.Parts[0].P,Normals=Stream.N,Portrait=P.P;
    const auto Along=Stream.Tangents;
    Grip.Middle=Grip.Ring=0;
    assert(Passenger.Photograph(U,Grip,34.f));
    assert(P.P==Portrait && PB.P!=B0);
    int Count=0,Rotated=0;
    for (size_t K=0;K<Fingers.size();++K)
    {
        if (Fingers[K]==Passenger.Main.Parts[0].P[K]) continue;
        const auto& V=Passenger.Pose->Avatar->Parts[PosadkaRig::Body].Rest[K];
        assert(V.P.X<-.095f && V.P.Y<.719f);
        ++Count;
        if (Normals[K]!=Stream.N[K] && Along[K].V!=Stream.Tangents[K].V) ++Rotated;
    }
    assert(Count>150 && Rotated>150);
    assert(Passenger.Photograph(U,PosadkaPassenger::ShowPrint(U,.85f),34.f));
    assert(Passenger.Main.Parts[0].P==Fingers && Normals==Stream.N && P.P==Portrait);
    // Перевод взгляда после вставки. При неизменной реплике пряди
    // должны следовать за кожей до полного отпускания бровей.
    PosadkaStory::Campaign Square;
    Square.Place=PosadkaStory::Stop::Square;
    Square.Mode=PosadkaStory::Phase::Scene;
    Square.Caught=true;
    Square.Lead=Square.StationDriver=U ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
    PosadkaStory::PhoneTake Take;
    Take.Tick(Square,0,0,0);
    Take.Turn=1;
    const auto CloseBrows=PB.P;
    // Фиксируем позу, меняем только слог. Телефон, глаза и брови
    // остаются на месте при движении губ и нижних зубов.
    const auto Eyes=Passenger.Top.Parts[1].P;
    const auto Teeth=Passenger.Top.Parts[3].P;
    const auto Insert=PosadkaPassenger::ShowPrint(U,.85f);
    bool Spoken=false;
    for (int Tick=1;Tick<57 && !Spoken;++Tick)
    {
        Square.Time=Tick/30.;
        const auto Mouth=PosadkaFace::Story(Square,Square.Partner(),PosadkaStory::CurrentLine(Square),Square.Time,false);
        if (Mouth.Jaw<=.28f) continue;
        assert(Passenger.Photograph(U,Insert,34.f,&Mouth));
        assert(P.P!=Portrait && Passenger.Top.Parts[3].P!=Teeth);
        assert(Passenger.Top.Parts[1].P==Eyes && PB.P==CloseBrows && Passenger.Main.Parts[0].P==Fingers);
        Spoken=true;
    }
    assert(Spoken);
    assert(Passenger.Photograph(U,Insert,34.f));
    assert(Teeth==Passenger.Top.Parts[3].P && P.P==Portrait);
    const auto AtBeat=[&](double T)
    {
        Square.Time=PosadkaPassenger::InsertEnd+(U ? .045:0.)+T;
        const auto F=PosadkaPassenger::Compose(Square,Take);
        assert(Passenger.Photograph(U,F,.3f));
    };
    AtBeat(.107);
    assert(Passenger.Pose->Closed>.99f && PB.P!=CloseBrows && PB.P!=B0);
    const auto Partial=PB.P;
    AtBeat(.16);
    assert(PB.P!=Partial && PB.P!=B0);
    AtBeat(.27);
    assert(Passenger.Pose->Closed<.01f && PB.P==B0);
    AtBeat(.107);
    assert(PB.P==Partial);

    assert(Passenger.Photograph(U,Rest,0));
    assert(P.P==P0 && PB.P==B0 && !Passenger.Pose->bWasClose);
    assert(Same(Raw,Bind.Rest));
    std::printf("%s,%zu,%zu,%zu,%d,%d,%d\n",U?"Utug":"Tsarev",D0.size(),B0.size(),T0.size(),
                D.Updates,B.Updates,H[3].Updates);
    // Change driver mid-line, then reload the same actor without reusing
    // the other model's brow slot (Tsarev wears glasses while driving).
    Driver.Drive(0,0,&Speak);
    assert(Driver.RebuildAvatar(!U) && Driver.Pose->Line==PosadkaFace::Cue{});
    assert(Driver.RebuildAvatar(U) && D.P==D0 && B.P==B0 && H[3].P==T0);
    assert(Same(Raw,Bind.Rest));
}

// Play the same exchange through the actual two seated components. Switch
// leads in the middle of a vowel. Compare local positions and normals at
// every common sample, independently of the driver's accumulating eye clock.
void Dialogue(const TSharedPtr<FHeroData>& Data)
{
    using namespace PosadkaRig;
    constexpr size_t Rim[]={1470,10670,1621,2254,1591,2255,10946,10865};
    std::vector<Vec> Baseline;
    for (int Hz:{30,60,120})
    {
        UPosadkaHero Driver,Passenger;
        for (auto* Actor:{&Driver,&Passenger})
        {
            Actor->Pose=MakeShared<FPosadkaHeroPose>();
            Actor->bPassenger=Actor==&Passenger;
            auto& S=*Actor->Pose;
            S.Data=Data;
            S.bSeated=true;
            S.LastSteer=0;
            S.Grip=PosadkaPassenger::At(Actor==&Passenger,0,0,0,0);
            assert(Actor->RebuildAvatar(Actor==&Passenger));
        }
        size_t Index=0;
        int Articulated=0,Switches=0;
        for (int Frame=0;Frame<=Hz*2;++Frame)
        {
            const float T=float(Frame)/Hz;
            const bool Partner=T>=.5f && T<1.5f;
            if (!Driver.HasRole(Partner))
            {
                assert(Driver.RebuildAvatar(Partner) && Driver.Pose->Line==PosadkaFace::Cue{});
                ++Switches;
            }
            PosadkaFace::Cue Line,Reply;
            PosadkaFace::Say(Line,"А у киоска номер Х 713.",T,1.8f);
            Line.Tension=PosadkaFace::Beat(T,.22f,.45f,.81f,1.5f)*.67f;
            Reply.Smile=PosadkaFace::Beat(T,.32f,.7f,1.14f,1.62f)*.58f;
            const auto& Spoken=Partner ? Reply:Line;
            const auto& Heard=Partner ? Line:Reply;
            Driver.Drive(Frame ? 1.f/Hz:0.f,0,&Spoken);
            assert(Passenger.Photograph(!Partner,PosadkaPassenger::At(!Partner,0,0,0,0),T,&Heard));
            Articulated+=Line.Jaw>.1f;
            if (Frame%(Hz/30)) continue;
            for (const auto* Actor:{&Driver,&Passenger})
            {
                const auto& S=*Actor->Pose;
                const auto& F=S.Expression.Rest;
                assert(S.Previous==(Actor==&Driver ? Spoken:Heard));
                for (auto K:Rim)
                    for (Vec V:{F[K].P,F[K].N})
                    {
                        if (Hz==30) Baseline.push_back(V);
                        assert((V+Baseline.at(Index)*(-1)).Size2()<1.e-10f);
                        ++Index;
                    }
                if (!Frame || Frame==Hz*2)
                {
                    auto Neutral=S.Avatar->Parts[Face];
                    PosadkaFace::Patch Expected;
                    Expected.Prepare(Neutral,Actor->bPartner);
                    Expected.Apply(Neutral,0,0);
                    assert(!std::memcmp(F.data(),Neutral.Rest.data(),F.size()*sizeof(Vertex)));
                }
            }
        }
        assert(!Driver.Probe.Calls && !Passenger.Probe.Calls);
        assert(Index==Baseline.size() && Switches==2 && Articulated>Hz/2);
        std::fprintf(stderr,"seated hz=%d ticks=%d open=%d switches=%d compared_vectors=%zu\n",
            Hz,2*Hz+1,Articulated,Switches,Index);
    }
}

// The cast goes through the same component calls as GateStage. A missing
// wardrobe directory exercises the default-body fallback in RebuildAvatar.
void GateActor(const TSharedPtr<FHeroData>& Data,bool Utug)
{
    using namespace PosadkaRig;
    const auto& Avatar=*Data->Actors[Utug];
    const auto Cached=Avatar.Parts[Face].Rest;
    const auto Slot=PosadkaFirst::Costume(Utug);
    UPosadkaHero Actor;
    const PosadkaGate::Take Touch{true,false,false,true,4.65};
    Actor.GateTake(Touch);
    assert(!Actor.Pose);
    Actor.ForRecording(Utug,Slot);
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Utug) && S.Outfit==(FHeroData::Wardrobe ? Slot:0));
    assert(bool(S.Garment)==bool(FHeroData::Wardrobe));
    Actor.ForRecording(!Utug,0);
    assert(Actor.HasRole(Utug) && Actor.TakeOutfit==Slot);
    auto& BodyMesh=Actor.Main.Parts[Body];
    auto& FaceMesh=Actor.Main.Parts[Face];
    const auto& TeethMesh=Actor.Top.Parts[Teeth-Lashes];
    const auto& BrowMesh=Actor.Top.Parts[S.Layers-Lashes];
    const auto& EyesMesh=Actor.Top.Parts[Eyes-Lashes];
    const auto Original=BodyMesh.P;
    const auto OriginalTeeth=TeethMesh.P;
    const auto& Garment=S.Garment ? *S.Garment:Avatar.Parts[Body];
    // A closed take, a seated player and an ordinary pedestrian are ignored.
    Actor.GateTake({});
    S.bSeated=true;
    Actor.GateTake(Touch);
    S.bSeated=false;
    Actor.TakeOutfit=INDEX_NONE;
    Actor.GateTake(Touch);
    Actor.TakeOutfit=Slot;
    assert(BodyMesh.Updates==0 && !S.Meeting.Open && !S.bRecording);
    int Samples=0,Spoken=0;
    const auto Frame=[&](PosadkaGate::Take Shot)
    {
        const auto Expected=PosadkaGate::Face(Shot,Utug);
        float Bones[27*12]{};
        const auto Blink=PosadkaGate::Pose(Shot,Utug,Data->Clips,Avatar,Bones);
        Actor.GateTake(Shot);
        ++Samples;
        assert(Actor.HasRole(Utug) && S.bRecording && S.Meeting.Open &&
            S.Seconds==float(Shot.T) && S.Meeting.T==Shot.T && S.Meeting.Hit==Shot.Hit &&
            S.Meeting.Lie==Shot.Lie && S.Meeting.Late==Shot.Late);
        assert(S.Previous==Expected && S.Closed==Expected.Lids(Blink));
        assert(BodyMesh.Updates==Samples && FaceMesh.Updates==Samples);
        assert(BodyMesh.P.size()==Garment.Rest.size() && BodyMesh.P!=Original);
        const auto Vector=[](Vec V){return FVector{V.X,V.Y,V.Z};};
        // Check uploaded positions and the rigid head transform, not just
        // the component's copy of the clock and face cue.
        int Curled=0;
        Skin(Garment,Bones,0,[&](size_t I,Vec P,Vec N,Vec Tangent)
        {
            const auto Raw=P;
            PosadkaGate::Grip(Shot,Utug,Bones,Garment.Rest[I],P,&N,&Tangent);
            if ((Raw+P*(-1)).Size2()>.01f) ++Curled;
            assert(BodyMesh.P[I]==Vector(P));
        });
        if (Shot.T==Touch.T && Shot.Hit) assert(Curled>100);
        if (Shot.T<2.79 || Shot.T>5.92 || (!Utug && !Shot.Hit)) assert(Curled==0);
        Skin(Avatar.Parts[Eyes],Bones,0,[&](size_t I,Vec P,Vec,Vec){assert(EyesMesh.P[I]==Vector(P));});
        assert(Actor.Top.Forward==Vector(PosadkaFirst::Get(Bones,4).Rotate({0,0,1}).UE()));
        if (Expected.Jaw>.25f)
        {
            assert(TeethMesh.P!=OriginalTeeth);
            ++Spoken;
        }
    };
    for (double T:{0.,.62,.90,1.1,1.4,2.20,2.58,3.47}) Frame({true,false,false,false,T});
    const auto Waiting=BodyMesh.P;
    Frame({true,false,false,true,3.47});
    assert(Waiting==BodyMesh.P);
    Frame(Touch);
    const auto Bump=BodyMesh.P,Reaction=FaceMesh.P;
    Frame({true,false,false,false,Touch.T});
    assert(BodyMesh.P!=Bump && FaceMesh.P!=Reaction);
    for (double T:{5.0,5.15,5.3,5.45,5.6,6.0,7.4,8.4,9.6,10.})
        Frame({true,true,true,false,T});
    Frame(Touch);
    assert(BodyMesh.P==Bump && FaceMesh.P==Reaction);
    Actor.GateTake({});
    assert(BodyMesh.Updates==Samples && S.Meeting.T==Touch.T);
    assert(Spoken && BrowMesh.Updates && EyesMesh.Updates && TeethMesh.Updates);
    assert(!std::memcmp(Cached.data(),Avatar.Parts[Face].Rest.data(),Cached.size()*sizeof(Vertex)));
    std::fprintf(stderr,"gate actor=%s slot=%d vertices=%zu samples=%d speech=%d eyebrows=%d eyes=%d teeth=%d\n",
        Utug ? "Utug":"Tsarev",S.Outfit,BodyMesh.P.size(),Samples,Spoken,BrowMesh.Updates,EyesMesh.Updates,TeethMesh.Updates);
}

// Drive the real component with a cue supplied by the run. Check every
// uploaded vertex even after 10.38 s, when the other take bends Utug's fingers.
void SpotterActor(const TSharedPtr<FHeroData>& Data,bool Utug)
{
    using namespace PosadkaRig;
    using PosadkaSpotter::Sign;
    PosadkaSpotter::Cue Cue;
    const auto Slot=PosadkaFirst::Costume(Utug);
    UPosadkaHero Actor;
    Actor.SpotterTake(Cue);
    assert(!Actor.Pose);
    Actor.ForRecording(Utug,Slot);
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    auto& S=*Actor.Pose;
    S.Data=Data;
    assert(Actor.RebuildAvatar(Utug) && S.Outfit==(FHeroData::Wardrobe ? Slot:0));
    const auto& Avatar=*S.Avatar;
    const auto& BodyPart=S.Garment ? *S.Garment:Avatar.Parts[Body];
    const auto& BodyMesh=Actor.Main.Parts[Body];
    const auto& EyesMesh=Actor.Top.Parts[Eyes-Lashes];
    const auto Original=BodyMesh.P;
    Actor.TakeOutfit=INDEX_NONE;
    Actor.SpotterTake(Cue);
    Actor.TakeOutfit=Slot;
    S.bSeated=true;
    Actor.SpotterTake(Cue);
    S.bSeated=false;
    const auto Clock=S.Seconds;
    assert(BodyMesh.Updates==0);
    int Samples=0;
    const auto Send=[&]()
    {
        Actor.SpotterTake(Cue);
        ++Samples;
        assert(Actor.HasRole(Utug) && !S.bRecording && S.Seconds==Clock);
        const auto Mood=PosadkaSpotter::Face(Cue,Utug);
        float Bones[27*12]{};
        const auto Blink=PosadkaSpotter::Pose(Cue,Utug,Data->Clips,Avatar,Bones);
        assert(S.Previous==Mood && S.Closed==Mood.Lids(Blink));
        assert(BodyMesh.Updates==Samples && Actor.Main.Parts[Face].Updates==Samples);
        const auto Vector=[](Vec V){return FVector{V.X,V.Y,V.Z};};
        Skin(BodyPart,Bones,0,[&](size_t I,Vec P,Vec,Vec){assert(BodyMesh.P[I]==Vector(P));});
        Skin(Avatar.Parts[Eyes],Bones,0,[&](size_t I,Vec P,Vec,Vec){assert(EyesMesh.P[I]==Vector(P));});
        assert(Actor.Top.Forward==Vector(PosadkaFirst::Get(Bones,4).Rotate({0,0,1}).UE()));
    };
    Send();
    const auto Easy=BodyMesh.P;
    for (auto Next:{Sign::Left,Sign::Right,Sign::Brake,Sign::Stuck,Sign::Clear,Sign::Easy})
        for (double Dt:{.05,.15,1.95})
        {
            Cue.Advance(Next,Dt);
            Send();
        }
    assert(Cue.T>12 && EyesMesh.Updates>0 && Easy!=Original);
    Cue={};
    Send();
    assert(BodyMesh.P==Easy);
    // Switch to the same actor's concert. Check the upload of the gripping
    // fingers against the exported mesh, including a rewind after refusal.
    int Frames=0;
    for (const PosadkaRow::Take& Shot: {PosadkaRow::Take{1,false,false,false,1.55},
         {1,false,true,false,7.27},{1,false,true,false,8.90},{3,false,true,false,8.90},
         {1,true,false,false,8.90},{1,false,false,true,0.}})
    {
        Actor.RowTake(Shot);
        ++Frames;
        assert(Actor.HasRole(Utug) && !S.bRecording && S.Seconds==Clock);
        const auto Expression=PosadkaRow::Face(Shot,Utug);
        float Bones[27*12]{};
        const auto Blink=PosadkaRow::Pose(Shot,Utug,Data->Clips,Avatar,Bones);
        assert(S.Previous==Expression && S.Closed==Expression.Lids(Blink));
        assert(BodyMesh.Updates==Samples+Frames && Actor.Main.Parts[Face].Updates==Samples+Frames);
        const auto Vector=[](Vec V){return FVector{V.X,V.Y,V.Z};};
        int Curled=0;
        Skin(BodyPart,Bones,0,[&](size_t I,Vec P,Vec N,Vec Tangent)
        {
            const Vec Raw=P;
            PosadkaRow::Grip(Shot,Utug,Bones,BodyPart.Rest[I],P,&N,&Tangent);
            if ((Raw+P*(-1)).Size2()>.01f) ++Curled;
            assert(BodyMesh.P[I]==Vector(P));
        });
        if (Shot.T==7.27) assert(Curled>100);
        Skin(Avatar.Parts[Eyes],Bones,0,[&](size_t I,Vec P,Vec,Vec){assert(EyesMesh.P[I]==Vector(P));});
    }
    std::fprintf(stderr,"front actor=%s slot=%d vertices=%zu samples=%d\n",
        Utug ? "Utug":"Tsarev",S.Outfit,BodyMesh.P.size(),Frames);
    // Directing neither enables recording nor changes the persistent idle
    // clock. The next undirected tick must restore the original pose.
    Actor.UpdatePose(0,2.f,false);
    assert(BodyMesh.P==Original);
    Actor.GateTake({true,false,false,true,4.65});
    const int Before=BodyMesh.Updates;
    Actor.SpotterTake(Cue);
    Actor.RowTake({});
    assert(BodyMesh.Updates==Before && S.Meeting.Open);
    std::fprintf(stderr,"spotter actor=%s slot=%d vertices=%zu samples=%d\n",
        Utug ? "Utug":"Tsarev",S.Outfit,BodyMesh.P.size(),Samples);
}
