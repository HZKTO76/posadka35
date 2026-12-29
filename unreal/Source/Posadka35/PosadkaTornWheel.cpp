// На разрыве один раз копируем локальный LOD0. Вращение, просадка, сход
// борта и удары по диску дальше работают через тот же компонент колеса и CPD.
#include "PosadkaCar.h"
#include "PosadkaTyreHeel.h"
#include "PosadkaCasingMesh.h"
#include "PosadkaTyreSeat.h"
#include "PosadkaFactoryWheel.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "Math/RotationMatrix.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"

namespace PosadkaTyres::Cut
{
namespace
{
enum class Layer : uint8 { Rigid, Rubber, Stamped, Ink };

Layer Identify(const UStaticMeshComponent& Part,int32 Slot)
{
    auto* MI=Part.GetMaterial(Slot);
    if (!MI || !MI->GetMaterial()) return Layer::Rigid;
    const FName Name=MI->GetMaterial()->GetFName();
    static const FName Tyre(TEXT("M_Tyre")),Stock(TEXT("M_StockTyre")),Print(TEXT("M_TyrePrint"));
    if (Name==Stock) return Layer::Stamped;
    if (Name==Tyre) return Layer::Rubber;
    if (Name==Print) return Layer::Ink;
    return Layer::Rigid;
}

bool HasTyre(const UStaticMeshComponent& Part)
{
    if (!Part.IsVisible() || !Part.GetStaticMesh() || !Part.GetStaticMesh()->bAllowCPUAccess) return false;
    for (int32 I=0;I<Part.GetNumMaterials();++I)
    {
        const auto Type=Identify(Part,I);
        if (Type==Layer::Rubber || Type==Layer::Stamped) return true;
    }
    return false;
}

bool ReadSection(const FStaticMeshLODResources& LOD,const FStaticMeshSection& S,Mesh& Out,std::size_t Reserve)
{
    const auto& Positions=LOD.VertexBuffers.PositionVertexBuffer;
    const auto& Surface=LOD.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Colours=LOD.VertexBuffers.ColorVertexBuffer;
    const auto Ids=LOD.IndexBuffer.GetArrayView();
    if (!S.NumTriangles || S.NumTriangles>200000 || S.MaxVertexIndex<S.MinVertexIndex ||
        S.MaxVertexIndex>=Positions.GetNumVertices() || S.MaxVertexIndex>=Surface.GetNumVertices() ||
        Surface.GetNumTexCoords()==0 || S.FirstIndex+3ull*S.NumTriangles>uint64(Ids.Num())) return false;
    const uint32 Count=S.MaxVertexIndex-S.MinVertexIndex+1;
    if (Count>200000 || (Colours.GetNumVertices() && S.MaxVertexIndex>=Colours.GetNumVertices())) return false;
    Out.Nodes.reserve(Count+Reserve);
    Out.Indices.reserve(3*S.NumTriangles);
    for (uint32 I=S.MinVertexIndex;I<=S.MaxVertexIndex;++I)
    {
        const auto P=Positions.VertexPosition(I);
        const auto N=Surface.VertexTangentZ(I);
        const auto T=Surface.VertexTangentX(I);
        const auto B=Surface.VertexTangentY(I);
        const auto UV=Surface.GetVertexUV(I,0);
        const FColor C=Colours.GetNumVertices() ? Colours.VertexColor(I) : FColor::White;
        Vertex V;
        V.P={P.X,P.Y,P.Z}; V.N={N.X,N.Y,N.Z}; V.T={T.X,T.Y,T.Z};
        V.Sign=V.N.Cross(V.T).Dot({B.X,B.Y,B.Z})<0. ? -1. : 1.;
        V.U=UV.X;V.V=UV.Y;
        V.Color={C.R,C.G,C.B,C.A};
        Out.Nodes.push_back(V);
    }
    for (uint32 J=0;J<3*S.NumTriangles;++J)
    {
        const uint32 Index=Ids[S.FirstIndex+J];
        if (Index<S.MinVertexIndex || Index>S.MaxVertexIndex) return false;
        Out.Indices.push_back(Index-S.MinVertexIndex);
    }
    return true;
}

void Convert(const Mesh& In,FProcMeshSection& Section)
{
    // Не переносим вершины, оставшиеся внутри прорези после клиппинга.
    TArray<int32> Remap;
    Remap.Init(INDEX_NONE,int32(In.Nodes.size()));
    Section.ProcVertexBuffer.Reserve(int32(In.Nodes.size()));
    Section.ProcIndexBuffer.Reserve(int32(In.Indices.size()));
    for (uint32 I:In.Indices)
    {
        auto& Index=Remap[I];
        if (Index==INDEX_NONE)
        {
            Index=Section.ProcVertexBuffer.Num();
            const auto& V=In.Nodes[I];
            auto& Dest=Section.ProcVertexBuffer.AddDefaulted_GetRef();
            Dest.Position=FVector(V.P.X,V.P.Y,V.P.Z);
            Dest.Normal=FVector(V.N.X,V.N.Y,V.N.Z);
            Dest.Tangent=FProcMeshTangent(FVector(V.T.X,V.T.Y,V.T.Z),V.Sign<0.);
            Dest.UV0=FVector2D(V.U,V.V);
            Dest.Color=FColor(V.Color[0],V.Color[1],V.Color[2],V.Color[3]);
            Section.SectionLocalBox+=Dest.Position;
        }
        Section.ProcIndexBuffer.Add(uint32(Index));
    }
    Section.bEnableCollision=false;
}

UProceduralMeshComponent* Build(AActor* Owner,UStaticMeshComponent& Source,const FStaticMeshLODResources& LOD,
                                double Side,double Flange,const Casing& Cord,TArray<int32>& Slots,
                                TArray<int32>& Rubber,bool bBare,bool bTrail,bool bSupportHeel,bool& bHeel)
{
    if (!LOD.Sections.Num() || LOD.Sections.Num()>4) return nullptr;
    TArray<FProcMeshSection> Sections;
    bool bCut=false;
    for (const auto& S:LOD.Sections)
    {
        const auto Type=Identify(Source,S.MaterialIndex);
        Mesh Shape;
        const auto Extra=!bBare && Type!=Layer::Rigid ? CasingReserve(Cord) : 0;
        if (!ReadSection(LOD,S,Shape,Extra)) return nullptr;
        if (Type!=Layer::Rigid)
        {
            Rubber.Add(Sections.Num());
            const bool Changed=bBare || OpenCasing(Shape,Side,Flange,Cord,
                Type==Layer::Stamped,Type==Layer::Ink,bTrail,bSupportHeel);
            if (Type!=Layer::Ink && !Changed) return nullptr;
            if (!bBare && bSupportHeel && Type==Layer::Stamped)
                bHeel=SupportHeel(Shape,Side,Flange);
            bCut|=Changed && Type!=Layer::Ink;
        }
        Convert(Shape,Sections.AddDefaulted_GetRef());
    }
    if (!bCut) return nullptr;
    auto* Torn=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
    Torn->SetupAttachment(Source.GetAttachParent());
    Torn->SetRelativeTransform(Source.GetRelativeTransform());
    Torn->SetMobility(EComponentMobility::Movable);
    Torn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Torn->SetCanEverAffectNavigation(false);
    Torn->SetGenerateOverlapEvents(false);
    Torn->SetCastShadow(Source.CastShadow);
    Torn->SetBoundsScale(1.5f);
    for (int32 K=0;K<Sections.Num();++K)
    {
        Slots.Add(LOD.Sections[K].MaterialIndex);
        Torn->SetMaterial(K,Source.GetMaterial(Slots[K]));
        if (bBare && Rubber.Contains(K)) Sections[K].bSectionVisible=false;
        Torn->SetProcMeshSection(K,Sections[K]);
    }
    Torn->RegisterComponent();
    return Torn;
}
}
}

bool APosadkaCar::SyncTornWheel(int32 Corner,bool bRefit,bool bSeparate)
{
    const auto& Cord=Drive.Tyres.Carcass[Corner];
    auto& State=TornState[Corner];
    auto*& Torn=TornWheel[Corner];
    auto* Previous=State.Source.Get();
    const double Flange=Drive.Tyres.Flange(Corner);
    const bool Bare=Drive.Tyres.Bare(Corner);
    const bool Needed=bSeparate && Cord.Tear>0. && Flange>0.;
    if (!Needed && !Previous && !Torn) return false;
    const bool Same=Needed && Previous && Previous->IsVisible() &&
        Previous->GetStaticMesh()==State.Asset.Get() && State.Angle==Cord.Angle &&
        State.Amount==Cord.Tear && State.SecondAngle==Cord.SecondAngle &&
        State.SecondAmount==Cord.SecondTear && State.Flange==Flange && (State.bBare==Bare || (Bare && Torn));
    // Резина и печать исчезают вместе. Ступица, фурнитура и все
    // сектора деформированного диска остаются в исходной системе колеса.
    if (Same && Bare && !State.bBare && Torn)
    {
        for (int32 K:State.Rubber) Torn->SetMeshSectionVisible(K,false);
        State.bBare=true;
    }
    if (Same && !bRefit) return false;
    UStaticMeshComponent* Source=nullptr;
    if (Needed)
        for (auto* Child:Wheels[Corner]->GetAttachChildren())
        {
            auto* Part=Cast<UStaticMeshComponent>(Child);
            if (Part && PosadkaTyres::Cut::HasTyre(*Part)) { Source=Part;break; }
        }
    if (Same && Source==Previous)
    {
        // Ошибка геометрии этого комплекта уже известна. Не повторяем
        // дорогую попытку при каждой примерке высоты подвески.
        if (!Torn) return false;
        Torn->SetRelativeTransform(Source->GetRelativeTransform());
        for (int32 K=0;K<State.Slots.Num();++K)
        {
            auto* Material=Source->GetMaterial(State.Slots[K]);
            if (Torn->GetMaterial(K)!=Material) Torn->SetMaterial(K,Material);
        }
        return false;
    }
    // Скрываем только отрисовку. Флаг видимости самого источника нужен
    // FitTyre для определения размера и примерки другого диска в гараже.
    if (Previous && Torn) Previous->SetHiddenInGame(false);
    if (Torn) Torn->DestroyComponent();
    Torn=nullptr;
    State={};
    if (!Source) return false;
    // Во время загрузки ассета LOD может ещё отсутствовать. Тот же
    // источник сможем прочитать на следующем шаге без смены комплекта.
    const auto* Data=Source->GetStaticMesh()->GetRenderData();
    if (!Data || !Data->LODResources.Num() || !Data->LODResources[0].GetNumVertices()) return false;
    State.Source=Source;
    State.Asset=Source->GetStaticMesh();
    State.Angle=Cord.Angle;
    State.Amount=Cord.Tear;
    State.SecondAngle=Cord.SecondAngle;
    State.SecondAmount=Cord.SecondTear;
    State.Flange=Flange;
    State.bBare=Bare;
    bool bTrail=false;
    if (Variant==PosadkaNiva::Model)
    {
        const auto Key=PosadkaNiva::TrailTyre(Corner);
        const FString Expected=FString(TEXT("SM_"))+UTF8_TO_TCHAR(Key.c_str());
        bTrail=Source->GetStaticMesh()->GetFName()==FName(*Expected);
    }
    const auto MakeSurface=[&](const PosadkaTyres::Casing& Cuts)
    {
        return PosadkaTyres::Cut::Build(this,*Source,Data->LODResources[0],Corner%2 ? 1. : -1.,
            Flange,Cuts,State.Slots,State.Rubber,Bare,bTrail,Variant==PosadkaLineup::Torp || bTrail,State.bHeel);
    };
    Torn=MakeSurface(Cord);
    if (!Bare && Cord.SecondTear>0.)
    {
        if (Torn)
        {
            // Только на новом компоненте. Исходник не получает параметров
            // второго разрыва, поэтому ремонт не оставляет складку на нём.
            Torn->SetCustomPrimitiveDataFloat(28,float(Cord.SecondTear));
            Torn->SetCustomPrimitiveDataFloat(29,float(Cord.SecondAngle));
        }
        else
        {
            // При отказе деления второй фаски сохраняем первую прорезь.
            // Собираем вместе с печатью из чистого LOD, без повторов на кадрах.
            auto First=Cord;
            First.SecondTear=0.;
            State.Slots.Reset();
            State.Rubber.Reset();
            State.bHeel=false;
            Torn=MakeSurface(First);
        }
    }
    if (!Torn) return false;
    for (int32 K:State.Rubber)
        if (PosadkaTyres::Cut::Identify(*Source,State.Slots[K])==PosadkaTyres::Cut::Layer::Stamped)
            State.bStamped=true;
    // CPD 25 описывает сетку, а не багажник. Передняя и задняя оси могут
    // иметь разные комплекты. При смене ассета создаётся новый компонент.
    if (State.bStamped && bTrail) Torn->SetCustomPrimitiveDataFloat(25,1.f);
    // Фактически сформированная опора пятки. Без неё сохраняется
    // постепенная смена оси при позднем сходе борта.
    if (State.bStamped && State.bHeel) Torn->SetCustomPrimitiveDataFloat(26,1.f);
    Source->SetHiddenInGame(true);
    return true;
}

// Плоскость дороги для уже прорезанной шины. Выполняем после установки
// итоговой позы и масштаба. Подшаги шасси этот замер не используют.
void APosadkaCar::SetTornContact(int32 I,bool bOnRoad)
{
    auto* Part=TornWheel[I];
    if (!Part) return;
    auto& State=TornState[I];
    const auto& Tyre=Drive.Tyres;
    const float Drop=PosadkaTyres::MaterialDrop(Tyre,I);
    const bool Ready=bOnRoad && !bParked && bInitialized && State.bStamped && !State.bBare &&
        !Tyre.Overturned && Tyre.Angle==0. && !Tyre.Bare(I);
    const bool Landing=!ContactPatch[I];
    float Rebound=0.f;
    if (Ready && Landing && SupportDrop[I]<0. && State.bHeel && Tyre.Carcass[I].Tear>0. && FreeTime[I]>0.)
    {
        // Луч шага шасси не нашёл покрытия либо дал пригодную плоскость.
        // Стена и попадание изнутри препятствия не подтверждают просвет.
        double Space=MissedFloor[I] ? Drop : 0.;
        if (RimFloor[I].Z>.60)
        {
            const auto& Hub=Part->GetComponentTransform();
            const auto Normal=Hub.GetRotation().UnrotateVector(RimFloor[I])*Hub.GetScale3D();
            const auto Vertical=Hub.GetRotation().UnrotateVector(FVector::UpVector);
            Space=PosadkaTyres::FreeClearance(Drop,Normal.X,Normal.Y,Normal.Z,Vertical.X,Vertical.Z,
                RimFloor[I].PlaneDot(Hub.GetLocation()));
        }
        Rebound=PosadkaTyres::ReboundFraction(Drop,FreeTime[I],Tyre.Air[I],Space);
    }
    // CPD0 задаёт исходную складку под нагрузкой. На отрыве убираем
    // её постепенно, не перенося рёбра складки вдоль протектора.
    Part->SetCustomPrimitiveDataFloat(27,Rebound);
    const auto Clear=[&]()
    {
        if (!State.bProjected) return;
        // Нулевая сила отключает плоскость. В том числе при выходе пешком.
        Part->SetCustomPrimitiveDataFloat(24,0.f);
        State.bProjected=false;
    };
    if (!Ready || RimFloor[I].Z<=.60)
        return Clear();

    // Drive.Support измеряет нагрузку в начале шага. При посадке шина
    // может достать дорогу до следующего шага. Подтверждаем это отдельно
    // в конечной позе, без изменения сил, звука, контакта шипов и ремонта.
    if (Landing ? !(SupportDrop[I]<0. && State.bHeel && Tyre.Carcass[I].Tear>0.)
                : SupportDrop[I]<0.)
        return Clear();

    const double Late=PosadkaDrive::Smooth(.98,1.,Tyre.Bead[I].Loss())*
                      PosadkaDrive::Smooth(.01,.05,Tyre.Belt[I].Wear);
    // Усиленная сетка пятки позволяет расплющить плечо, пока борт
    // удерживается ободом. Оставляем запас на изгиб у канавки до схода.
    // Вмятина смещает только короткую дугу полки. Сама по себе она
    // не снимает нагрузку со всей шины до полного схода борта.
    const double Air=Tyre.Air[I];
    const double Early=State.bHeel && Tyre.Carcass[I].Tear>0.
        ? .975*(1.-Air*Air*Air) : 0.;
    const double Weight=std::max(Late,Early);
    if (!(Weight>0.)) return Clear();
    const FTransform& Pose=Part->GetComponentTransform();
    const FVector Centre=Pose.GetLocation();
    // В полёте оцениваем касание по предыдущей плоскости до нового
    // луча. Окончательный вес считаем по свежей точке и нормали.
    const FVector Up=Landing ? Pose.GetRotation().UnrotateVector(FVector::UpVector) : FVector(0.,0.,1.);
    const auto Touch=[&](const FVector& Local,double Distance)
    {
        return PosadkaTyres::LandingWeight(Weight,Drop,
            Local.X,Local.Y,Local.Z,Up.X,Up.Z,Distance);
    };
    if (Landing && !(Touch(Pose.GetRotation().UnrotateVector(RimFloor[I])*Pose.GetScale3D(),
                           RimFloor[I].PlaneDot(Centre))>0.))
        return Clear();
    FHitResult Hit;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaTornContact),true,this);
    if (!GetWorld()->LineTraceSingleByObjectType(Hit,Centre+FVector(0.,0.,10.),Centre-FVector(0.,0.,45.),
        FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Hit.bStartPenetrating ||
        Hit.ImpactNormal.Z<=.60 || FMath::Abs(RimFloor[I].PlaneDot(Hit.ImpactPoint))>.3 ||
        FVector::DotProduct(RimFloor[I],Hit.ImpactNormal)<.995)
        return Clear();

    // Для каждой вершины P в см сетки расстояние в мире равно D + N·P.
    // Ширина и радиус масштабируются независимо. Обратное преобразование
    // вектора делит на масштаб и здесь дало бы неверный наклон.
    const FVector N=Pose.GetRotation().UnrotateVector(Hit.ImpactNormal)*Pose.GetScale3D();
    const double D=FVector::DotProduct(Centre-Hit.ImpactPoint,Hit.ImpactNormal);
    if (!(D>10. && D<40. && N.X*N.X+N.Z*N.Z>.25)) return Clear();
    const double Projection=Landing ? Touch(N,D) : Weight;
    if (!(Projection>0.)) return Clear();
    Part->SetCustomPrimitiveDataFloat(20,float(N.X));
    Part->SetCustomPrimitiveDataFloat(21,float(N.Y));
    Part->SetCustomPrimitiveDataFloat(22,float(N.Z));
    Part->SetCustomPrimitiveDataFloat(23,float(D));
    Part->SetCustomPrimitiveDataFloat(24,float(Projection));
    State.bProjected=true;
}

// Вызывается только из -PosadkaSmoke. Различаем обычный прокол, удар с
// разрывом и ремонт на настоящих материалах, собранных командлетом.
bool APosadkaCar::TestTornWheel(int32 Corner,bool bExpectTrail)
{
    using PosadkaDamage::Wheelhouse;
    auto& Tyres=Drive.Tyres;
    const auto Before=Tyres;
    Tyres.Restore();
    FitTyre(Corner);
    const double Flange=Tyres.Flange(Corner);
    bool Passed=Flange>0. && Tyres.Pierce(Corner);
    FitTyre(Corner,false);
    const double Site=Corner%2 ? 0. : 3.133;
    // Сначала частичный разрыв. Проверяем пересборку уже видимой
    // прорези при следующем ударе, включая переход через ±π.
    Passed=Passed && !TornWheel[Corner] &&
        Tyres.Carcass[Corner].Rupture(PosadkaTyres::Failure::Sidewall,1.,Site);
    FitTyre(Corner,false);
    const auto Heel=[](const UPrimitiveComponent* Wheel)
    {
        const auto& Data=Wheel->GetCustomPrimitiveData().Data;
        return Data.IsValidIndex(26) ? Data[26] : 0.f;
    };
    const auto* Partial=TornWheel[Corner];
    Passed=Passed && Partial && TornState[Corner].Amount==.60 && TornState[Corner].Angle==Site &&
        Heel(Partial)==(TornState[Corner].bHeel ? 1.f : 0.f) &&
        Tyres.Strike(Corner,PosadkaTyres::Failure::Sidewall,
        12.,Wheelhouse::MassAt(Drive,Corner),Wheelhouse::Section(Drive,Corner),Corner%2 ? Site : Site-PosadkaTyres::CordImpact::Turn);
    FitTyre(Corner,false);
    auto* Surface=TornWheel[Corner];
    auto* Source=TornState[Corner].Source.Get();
    Passed=Passed && Surface!=Partial && TornState[Corner].Amount>.60 && TornState[Corner].Angle==Site &&
        Source && Source->bHiddenInGame && Surface && Surface->IsRegistered() &&
        Surface->GetAttachParent()==Wheels[Corner] && Surface->GetNumSections()==TornState[Corner].Slots.Num();
    if (Passed)
    {
        const auto& CPD=Surface->GetCustomPrimitiveData().Data;
        bool bExpectHeel=bExpectTrail;
        if (Variant==PosadkaLineup::Torp)
        {
            const auto Key=PosadkaFactory::PressedTyre(Variant,Corner);
            const FString StockName=FString(TEXT("SM_"))+UTF8_TO_TCHAR(Key.c_str());
            bExpectHeel=Source->GetStaticMesh()->GetFName()==FName(*StockName);
        }
        const float TrailValue=CPD.IsValidIndex(25) ? CPD[25] : 0.f;
        Passed=Heel(Surface)==(TornState[Corner].bHeel ? 1.f : 0.f) &&
            CPD.IsValidIndex(2) && CPD[1]==float(TornState[Corner].Amount) && CPD[2]==float(Site) &&
            TrailValue==(bExpectTrail ? 1.f : 0.f) && (!bExpectHeel || (TornState[Corner].bStamped && TornState[Corner].bHeel));
    }
    // Независимый удар с противоположной стороны и повторный Fit.
    if (Passed)
    {
        const auto* Single=Surface;
        Passed=Tyres.Strike(Corner,PosadkaTyres::Failure::Sidewall,
            12.,Wheelhouse::MassAt(Drive,Corner),Wheelhouse::Section(Drive,Corner),
            Site+.5*PosadkaTyres::CordImpact::Turn);
        FitTyre(Corner,false);
        Surface=TornWheel[Corner];
        Passed=Passed && Surface && Surface!=Single && Surface->IsRegistered() && Source->bHiddenInGame;
        if (Passed)
        {
            const auto& Data=Surface->GetCustomPrimitiveData().Data;
            const auto& Cut=Tyres.Carcass[Corner];
            Passed=Data.IsValidIndex(29) && Data[28]==float(Cut.SecondTear) &&
                Data[29]==float(Cut.SecondAngle) && Data[1]==float(Cut.Tear) && Data[2]==float(Site) &&
                Cut.SecondTear>0. && Cut.Angle==Site;
        }
    }
    int Lip=0,Threads=0;
    if (Passed)
    {
        for (int32 K=0;K<Surface->GetNumSections();++K)
        {
            const auto* Section=Surface->GetProcMeshSection(K);
            if (!Section || Section->bEnableCollision ||
                Surface->GetMaterial(K)!=Source->GetMaterial(TornState[Corner].Slots[K]))
            {
                Passed=false;
                break;
            }
            for (const auto& V:Section->ProcVertexBuffer)
            {
                const int Bit=V.Position.X*std::cos(Site)+V.Position.Z*std::sin(Site)>0. ? 1 : 2;
                if (V.Color.A==251) Lip|=Bit;
                if (V.Color.A==250) Threads|=Bit;
            }
        }
        FitTyre(Corner);
        Passed=Passed && Lip==3 && Threads==3 && Surface==TornWheel[Corner] && Tyres.Flange(Corner)==Flange;
        // Давим на передний край шины после смены сетки. Скрытый
        // источник и оба разрыва должны получить один и тот же вектор.
        auto& Gap=Arches.Wheel[Corner].Gap;
        const auto OriginalGap=Gap;
        Gap={20.,0.,0.};
        const auto CheckArch=[&](bool Loaded)
        {
            const auto& A=Source->GetCustomPrimitiveData().Data;
            const auto& B=Surface->GetCustomPrimitiveData().Data;
            return A.IsValidIndex(31) && B.IsValidIndex(31) && A[30]==B[30] && A[31]==B[31] &&
                ((A[30]!=0.f || A[31]!=0.f)==Loaded);
        };
        SetArchContact(Corner,Travel[Corner],false);
        Passed=Passed && CheckArch(true);
        Tyres.Air[Corner]=0.;
        Tyres.Belt[Corner].Wear=1.;
        Tyres.Belt[Corner].Damage.fill(1.f);
        FitTyre(Corner,false);
        SetArchContact(Corner,Travel[Corner],false);
        Gap=OriginalGap;
        Passed=Passed && TornWheel[Corner]==Surface && CheckArch(false);
        const auto& Layers=TornState[Corner].Rubber;
        Passed=Passed && TornWheel[Corner]==Surface && Layers.Num()>0;
        for (int32 K=0;Passed && K<Surface->GetNumSections();++K)
            Passed=Surface->IsMeshSectionVisible(K)!=Layers.Contains(K);
        // Нужны загруженный материал и реальные секции без физической
        // коллизии. Включаем это в один прогон на штатном универсале.
        if (!Variant && Corner==1 && GetNetMode()!=NM_DedicatedServer)
        {
            const auto Origin=GetActorLocation()*.01;
            Tread.Release({Origin.X,Origin.Y,Origin.Z},{12.,0.,0.},0.,1.,.175,1);
            DrawTread();
            Passed=Passed && ShredMeshes.Num()==int32(PosadkaTyres::Shreds::Cloud::Batch);
            for (auto* Piece:ShredMeshes)
            {
                const auto* Section=Piece->GetProcMeshSection(0);
                Passed=Passed && Piece->IsRegistered() && Piece->GetMaterial(0) && Section &&
                    !Section->bEnableCollision && Section->ProcIndexBuffer.Num()>0;
            }
            ClearTread();
            Passed=Passed && ShredMeshes.IsEmpty() && Tread.Parts.empty();
        }
    }
    Tyres.Restore();
    FitTyre(Corner);
    Passed=Passed && !TornWheel[Corner] && !Source->bHiddenInGame && Source->IsVisible() &&
        !TornState[Corner].bHeel && Heel(Source)==0.f;
    Tyres=Before;
    FitTyre(Corner);
    return Passed;
}

// Обрывки получают импульс на физическом шаге. Поза камеры и частота
// обновления мешей не участвуют в расчёте отскока.
void APosadkaCar::StepTread(const FVector& Position,uint32 Lost)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    using PosadkaDamage::Point;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaTread),true,this);
    const FCollisionObjectQueryParams Statics(ECC_WorldStatic);
    const auto Surface=[&](Point A,Point B,Point& P,Point& N)
    {
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByObjectType(Hit,FVector(A.X,A.Y,A.Z)*100.,
            FVector(B.X,B.Y,B.Z)*100.,Statics,Params)) return false;
        const auto At=Hit.ImpactPoint*.01;
        P={At.X,At.Y,At.Z};
        N={Hit.ImpactNormal.X,Hit.ImpactNormal.Y,Hit.ImpactNormal.Z};
        if (N.Dot(B-A)>0.) N=N*(-1.);
        return N.Dot(N)>.5;
    };
    Tread.Step(PosadkaDrive::StepTime,Surface);
    for (int32 I=0;I<4;++I)
    {
        if (!(Lost&(1u<<I))) continue;
        const FVector Offset=RoadRotation().RotateVector(WheelBase(I)+Shift[I]);
        const Point Patch{(Position.X+Offset.X)*.01,(Position.Y+Offset.Y)*.01,RoadZ[I]*.01};
        const double Heading=Drive.Yaw+Toe[I]+(I<2 ? Drive.WheelAngle(Arches.Wheel[I].Side) : 0.);
        const auto First=Tread.Parts.size();
        Tread.Release(Patch,{Drive.Vx,Drive.Vy,0.},Heading,I%2 ? 1. : -1.,
                      .02*Arches.Wheel[I].Width,unsigned(I));
        for (auto K=First;K<Tread.Parts.size();++K) Tread.Parts[K].Place(Surface,Patch);
    }
}

void APosadkaCar::DrawTread()
{
    if (Tread.Parts.empty()) return;
    const int32 Count=int32(Tread.Parts.size());
    if (ShredMeshes.Num()<Count)
    {
        auto* Rubber=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Posadka/Materials/MI_StockTyre.MI_StockTyre"));
        if (!Rubber) return;
        while (ShredMeshes.Num()<Count)
        {
            const auto& S=Tread.Parts[ShredMeshes.Num()];
            auto* Piece=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
            Piece->SetupAttachment(GetRootComponent());
            Piece->SetAbsolute(true,true,true);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetGenerateOverlapEvents(false);
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetMaterial(0,Rubber);
            FProcMeshSection Section;
            PosadkaTyres::Cut::Convert(PosadkaTyres::Shreds::Strip(S),Section);
            Piece->SetProcMeshSection(0,Section);
            Piece->RegisterComponent();
            ShredMeshes.Add(Piece);
        }
    }
    bool Nearby=false;
    for (int32 I=0;I<Count;++I)
    {
        const auto& S=Tread.Parts[I];
        const FVector At=FVector(S.Centre.X,S.Centre.Y,S.Centre.Z)*100.;
        Nearby|=FVector::DistSquared(At,GetActorLocation())<8000.*8000.;
        const auto Rotation=FRotationMatrix::MakeFromXY(FVector(S.X.X,S.X.Y,S.X.Z),FVector(S.Y.X,S.Y.Y,S.Y.Z));
        ShredMeshes[I]->SetWorldLocationAndRotation(At,Rotation.ToQuat());
    }
    if (!Nearby) ClearTread();
}

void APosadkaCar::ClearTread()
{
    for (auto* Piece:ShredMeshes) if (Piece) Piece->DestroyComponent();
    ShredMeshes.Reset();
    Tread.Parts.clear();
}
