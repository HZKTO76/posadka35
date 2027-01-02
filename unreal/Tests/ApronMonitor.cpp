// №73. Метод StarletTake из PosadkaHero.cpp, с заменой объектов UE.
#include "PosadkaStarlet.h"
#include "PosadkaApronProps.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <string_view>

using FName=std::string_view;
#define TEXT(S) S
constexpr int INDEX_NONE=-1;

class USceneComponent
{
public:
    struct
    {
        FName Name{};
        void Add(FName V){Name=V;}
    } ComponentTags;
    std::vector<USceneComponent*> Children;
    bool Visible=false;
    bool ComponentHasTag(FName Name) const {return Name==ComponentTags.Name;}
    bool IsVisible() const {return Visible;}
    void SetVisibility(bool On){Visible=On;}
    const auto& GetAttachChildren() const {return Children;}
};
class UProceduralMeshComponent : public USceneComponent {};
static bool IsValid(USceneComponent* C){return C!=nullptr;}

namespace PosadkaStory
{
static int Calls=0;
static bool MissingMaterial=false;
static std::unique_ptr<UProceduralMeshComponent> Monitor;
UProceduralMeshComponent* MakeProp(USceneComponent* Parent,const Handset::Mesh& M,const Handset::Mesh* Extra)
{
    ++Calls;
    assert(!Extra && !M.Vertices.empty() && !M.Indices.empty());
    if (MissingMaterial) return nullptr;
    assert(!Monitor);
    Monitor=std::make_unique<UProceduralMeshComponent>();
    Parent->Children.push_back(Monitor.get());
    return Monitor.get();
}
}

struct UPosadkaHero
{
    struct State {bool bSeated=false,bApronMonitorTried=false;} Data;
    State* Pose=&Data;
    USceneComponent Root,Other;
    USceneComponent* Head=&Root;
    int TakeOutfit=0,Frames=0;
    bool Partner=false,Captain=false,Good=true;
    bool Ready() const {return Good;}
    bool HasRole(bool Utug) const {return !Captain && Utug==Partner;}
    template<typename... T> void UpdatePose(T...){++Frames;}
    void StarletTake(const PosadkaStarlet::Night& Shot);
};
#include "ApronMonitor.inl"

int main()
{
    namespace X=PosadkaStory;
    UPosadkaHero H;
    H.Head->Children={nullptr,&H.Other};
    H.Other.SetVisibility(true);
    PosadkaStarlet::Night N;
    N.Now=PosadkaStarlet::Step::Bed;
    N.Number=73;
    H.StarletTake(N); // Без активной постановки №73
    N.Apron.Now=PosadkaApron::Phase::Entry;
    H.Partner=true;H.StarletTake(N);H.Partner=false;
    H.Captain=true;H.StarletTake(N);H.Captain=false;
    for (int I=1;I<=93;++I)
        if (I!=73){N.Number=I;H.StarletTake(N);}
    N.Number=73;
    const auto Before=H.Frames;
    H.Data.bSeated=true;H.StarletTake(N);H.Data.bSeated=false;
    H.TakeOutfit=INDEX_NONE;H.StarletTake(N);H.TakeOutfit=0;
    H.Good=false;H.StarletTake(N);H.Good=true;
    assert(H.Frames==Before && !X::Calls && !X::Monitor);
    for (int I=0;I<120;++I) H.StarletTake(N);
    assert(X::Calls==1 && H.Frames==Before+120 && X::Monitor->IsVisible());
    assert(H.Head->Children.back()==X::Monitor.get());
    N.Now=PosadkaStarlet::Step::Closed;H.StarletTake(N);
    assert(!X::Monitor->IsVisible() && H.Frames==Before+120 && H.Other.IsVisible());
    N.Now=PosadkaStarlet::Step::Bed;H.StarletTake(N);
    assert(X::Monitor->IsVisible() && X::Calls==1);
    N.Number=74;H.StarletTake(N);
    assert(!X::Monitor->IsVisible() && H.Other.IsVisible());
    N.Number=73;
    X::MissingMaterial=true;
    UPosadkaHero Missing;
    for (int I=0;I<60;++I) Missing.StarletTake(N);
    assert(X::Calls==2 && Missing.Frames==60 && Missing.Head->Children.empty());
    std::puts("OK: apron monitor role, driver, 92 other numbers, exit, replay, missing material");
}
