// Real UPosadkaHero methods and skin uploads. Only UE types, materials,
// mesh storage and the prepared asset cache are simulated. No rendering.
#include "PosadkaPhoneClose.h"
#include "PosadkaDelivery.h"
#include "PosadkaFirstPose.h"
#include "PosadkaEncorePose.h"
#include "PosadkaEncoreHead.h"
#include "PosadkaEncoreTrim.h"
#include "PosadkaPortrait.h"
#include "PosadkaScalp.h"
#include "PosadkaUtug.h"
#include "PosadkaFooting.h"
#include "PosadkaWaitingPose.h"
#include "PosadkaReunionLook.h"
#include <cassert>
#include <cstdio>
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
    struct Section{TArray<FVector> P;int Updates=0;UMaterialInterface* Material=nullptr;};
    Section Parts[6];
    int Count=0;
    FVector Forward{};
    int GetNumSections()const{return Count;}
    void SetRelativeLocationAndRotation(FVector,FRotationMatrix R){Forward=R.X;}
    void SetMaterial(int I,UMaterialInterface* M){Parts[I].Material=M;}
    UMaterialInterface* GetMaterial(int I)const{return Parts[I].Material;}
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
void UploadProp(UProceduralMeshComponent*,int,const Handset::Mesh&,bool){std::abort();}
}
struct FHeroData
{
    PosadkaGait::Library Clips;
    TSharedPtr<const PosadkaRig::Model> Actors[2];
    int Chosen[2]{};
    auto Avatar(bool U)const{return Actors[U];}
    static UMaterialInterface* Outfit(bool,int,TSharedPtr<const PosadkaRig::Section>&){std::abort();}
};
struct FPosadkaHeroPose;
struct UPosadkaHero
{
    UProceduralMeshComponent Main,Top,*Skin=&Main,*Head=&Top,*EncoreCape=nullptr;
    bool bPartner=false,bPassenger=false;
    int TakeOutfit=INDEX_NONE;
    TSharedPtr<FPosadkaHeroPose> Pose;
    bool Ready()const;
    bool HasRole(bool)const;
    bool RebuildAvatar(bool);
    bool Photograph(bool,const PosadkaPassenger::Frame&,float,const PosadkaFace::Cue* =nullptr);
    void Drive(float,float,const PosadkaFace::Cue* =nullptr);
    void UpdatePose(float,float,bool);
};
#include "Hero.inl"

std::vector<uint8_t> Read(const char* Name)
{
    std::ifstream F(Name,std::ios::binary);
    assert(F);
    return {std::istreambuf_iterator<char>(F),{}};
}
void Check(const TSharedPtr<FHeroData>&,bool);
void Dialogue(const TSharedPtr<FHeroData>&);
int main(int argc,char** argv)
{
    assert(argc==4);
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
    std::puts("actor,face_vertices,brow_vertices,teeth_vertices,face_updates,brow_updates,teeth_updates");
    for (bool U:{false,true}) Check(Data,U);
    Dialogue(Data);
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
    const auto Forward=Passenger.Top.Forward;
    assert(Passenger.Photograph(U,PosadkaPassenger::At(U,0,0,0,0,1),0));
    assert(Passenger.Top.Forward!=Forward && P.P!=P0);
    assert(Passenger.Photograph(U,PosadkaPassenger::ShowPrint(U,0),0));
    assert(PB.P!=B0 && Passenger.Pose->bWasClose);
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
        assert(Index==Baseline.size() && Switches==2 && Articulated>Hz/2);
        std::fprintf(stderr,"seated hz=%d ticks=%d open=%d switches=%d compared_vectors=%zu\n",
            Hz,2*Hz+1,Articulated,Switches,Index);
    }
}
