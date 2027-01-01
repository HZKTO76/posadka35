// Запекаем выгруженные секции в штатные статические меши. Модуль загружается только в редакторе.
#include "PosadkaBakeCommandlet.h"

#include "P35Mesh.h"
#include "../../Posadka35/PosadkaPanelData.h"
#include "../../Posadka35/PosadkaPanelSamples.h"
#include "P35StreetLamps.h"
#include "P35Porches.h"
#include "P35NorthRoad.h"
#include "P35NorthEnd.h"
#include "P35Fence.h"
#include "P35Pitch.h"
#include "P35Goal.h"
#include "P35Sever.h"
#include "P35Mir.h"
#include "P35SquareEdges.h"
#include "P35Kubena.h"
#include "P35StreamFit.h"
#include "P35Spruce.h"
#include "P35KharovskStation.h"
#include "P35Platform.h"
#include "P35Forecourt.h"
#include "P35ForecourtWest.h"
#include "P35TownDoor.h"
#include "P35Awning.h"
#include "P35SleeperEnds.h"
#include "P35RailSection.h"
#include "P35Catenary.h"
#include "P35StationTruss.h"
#include "P35SouthPosts.h"
#include "P35SouthTrack.h"
#include "P35KharovskLocomotive.h"
#include "P35Refine.h"
#include "P35Mounts.h"
#include "P35Coachwork.h"
#include "P35Lineup.h"
#include "../../Posadka35/PosadkaMatizParts.h"
#include "P35BayDetails.h"
#include "P35Steering.h"
#include "P35Handbrake.h"
#include "../../Posadka35/PosadkaBrakePose.h"
#include "P35SpotBody.h"
#include "P35SamaraWheel.h"
#include "P35WheelTrim.h"
#include "P35TyreFlex.h"
#include "P35RimBarrel.h"
#include "P35RimFittings.h"
#include "P35OrbitRim.h"
#include "P35Rotor.h"
#include "P35Caliper.h"
#include "Engine/StaticMeshSocket.h"
#include "P35FactoryRim.h"
#include "P35MatizWheel.h"
#include "P35NivaRim.h"
#include "P35NivaTyre.h"
#include "P35FactoryBrake.h"
#include "P35BrakeCasting.h"
#include "P35WheelCarrier.h"
#include "P35Arch.h"
#include "P35RoofRack.h"
#include "../../Posadka35/PosadkaFactoryWheel.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSourceData.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "StaticMeshAttributes.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PosadkaBake)
DEFINE_LOG_CATEGORY_STATIC(LogPosadkaBake, Log, All);

namespace PosadkaBake
{
// Файл уже содержит сантиметры UE, правильный обход треугольников и линейный цвет.
// Индексы локальны для секции. Не объединяем вершины на границах материалов и швах UV.
static void AddSection(FMeshDescription& Description, FStaticMeshAttributes& Attributes,
                       const FSection& S, FName Slot)
{
    const FPolygonGroupID Group = Description.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
    auto Positions = Attributes.GetVertexPositions();
    auto Normals = Attributes.GetVertexInstanceNormals();
    auto UVs = Attributes.GetVertexInstanceUVs();
    auto Colors = Attributes.GetVertexInstanceColors();
    TArray<FVertexID> Vertices;
    Vertices.Reserve(static_cast<int32>(S.NumVertices));
    for (uint32 I = 0; I < S.NumVertices; ++I)
    {
        const FVertex V = S.Vertex(I);
        const FVertexID VertexID = Description.CreateVertex();
        Positions[VertexID] = FVector3f(V.Position[0], V.Position[1], V.Position[2]);
        Vertices.Add(VertexID);
    }
    for (uint32 I = 0; I < S.NumIndices; I += 3)
    {
        FVertexInstanceID Corners[3];
        for (uint32 J = 0; J < 3; ++J)
        {
            const uint32 Index = S.IndexAt(I + J);
            const FVertex V = S.Vertex(Index);
            const FVertexInstanceID Corner = Description.CreateVertexInstance(Vertices[Index]);
            Normals[Corner] = FVector3f(V.Normal[0], V.Normal[1], V.Normal[2]).GetSafeNormal();
            UVs.Set(Corner, 0, FVector2f(V.UV[0], V.UV[1]));
            Colors[Corner] = FVector4f(V.Color[0], V.Color[1], V.Color[2], V.Color[3]) / 255.f;
            Corners[J] = Corner;
        }
        Description.CreateTriangle(Group, MakeArrayView(Corners), nullptr);
    }
}

static bool SaveMesh(const FString& Name,int32 Model,const std::vector<FSection>& Sections,
                     TArray<uint8>* ReleaseAfterCopy=nullptr,
                     WheelTrim::RimHub::Mount Mount={},bool bStockWheel=false,
                     const FRefinedSection* BrakeLOD=nullptr,const Spruce::Tree* SpruceLODs=nullptr,
                     bool bLeverSplit=false)
{
    const FString Asset = TEXT("SM_") + Name;
    const FString PackageName = TEXT("/Game/Posadka/Meshes/") + Asset;
    if (Name.IsEmpty() || !FPackageName::IsValidLongPackageName(PackageName)) return false;

    // У цельных кузовов руль уже отделён. Во всех остальных секциях, включая
    // стекло и оптику, оставляем исходные имена слотов, но используем поле удара.
    const bool bFence=Name==TEXT("fence_15") || Name==TEXT("fence_34");
    if (bFence && (Sections.size()!=1 || Sections.front().Material!=79)) return false;
    const bool bPanel = Name.StartsWith(TEXT("panel_"));
    // Эти шины с клеймом отделены от штамповки. Просадку пятна контакта
    // передаёт FitTyre через Custom Primitive Data. Изгиб металла задан отдельно.
    const bool bPressedTyre = Name.StartsWith(TEXT("stock_m150_tyre_")) ||
        Name.StartsWith(TEXT("stock_steel_tyre_")) || Name.StartsWith(TEXT("stock_alloy_tyre_")) ||
        Name.StartsWith(TEXT("stock_niva_trail_tyre_")) ||
        Name.StartsWith(TEXT("stock_tico_tyre_")) || Name.StartsWith(TEXT("stock_lanos_tyre_")) ||
        Name.StartsWith(TEXT("stock_samara_tyre_")) || Name.StartsWith(TEXT("stock_vaz2112_tyre_"));
    const bool Deform = bPanel || Model!=0 || Name==TEXT("saray_base") || (Name.StartsWith(TEXT("mod_")) &&
        !Name.StartsWith(TEXT("mod_tyre_")) && !Name.StartsWith(TEXT("mod_rims_")) &&
        !Name.StartsWith(TEXT("mod_caliper_")) && !Name.StartsWith(TEXT("mod_disc_")));
    const std::string PartName=TCHAR_TO_UTF8(*Name);
    // Только у опознанного раздельного диска третья секция получает WPO.
    // Имя слота и исходный цвет MI_1 сохраняются. Подготовить до выбора
    // материалов, чтобы на незнакомой сетке оставить прежний путь целиком.
    FRefinedSection Fittings;
    const bool bMounted=!Deform && !bStockWheel && RimFittings::Mark(PartName,Sections,Fittings);
    TArray<UMaterialInterface*> Materials;
    int32 NumVertices = 0, NumCorners = 0;
    bool bOpaque = true;
    for (const FSection& S : Sections)
    {
        const bool bRubber=bPressedTyre || (bStockWheel && Materials.Num()==1);
        const FString Id = bRubber ? FString(TEXT("MI_StockTyre")) :
            (bStockWheel || (bMounted && Materials.Num()==2)) ? FString(TEXT("MI_StockWheel")) :
            // Только эти три модели кодируют ширину развёртки ветки в альфе.
            SpruceLODs && S.Material==61 ? FString(TEXT("MI_SpruceBark")) :
            Name==TEXT("kubena_73") && S.Material==167 ? FString(TEXT("MI_Kubena")) :
            bFence ? FString(TEXT("MI_Fence")) :
            // MI75 is also used by ordinary dirt roads. Limit stone to the two checked rail beds.
            S.Material==75 && ((Name==TEXT("city_39") && Materials.Num()==16) ||
                               (Name==TEXT("city_40") && Materials.Num()==5)) ? FString(TEXT("MI_Ballast")) :
            // Slot 18 is a separate UV layout for the platform, not the station steps in MI70.
            Name==TEXT("city_39") && Materials.Num()==18 && S.Material==70 ? FString(TEXT("MI_Platform")) :
            Name==TEXT("city_66") && S.Material==1 ? FString(TEXT("MI_Pitch")) :
            Name==TEXT("garage") ? FString::Printf(TEXT("MI_Garage_%u"),S.Material) :
            Deform ? FString::Printf(TEXT("MI_Crash_%u"),S.Material) : FString::Printf(TEXT("MI_%u"),S.Material);
        const FString Path = FString::Printf(TEXT("/Game/Posadka/Materials/%s.%s"), *Id,*Id);
        UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path);
        if (!Material)
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("Missing material %s"), *Path);
            return false;
        }
        Materials.Add(Material);
        bOpaque &= Material->GetBlendMode() == BLEND_Opaque;
        NumVertices += static_cast<int32>(S.NumVertices);
        NumCorners += static_cast<int32>(S.NumIndices);
    }

    // Повторная сборка сохраняет путь к ресурсу и полностью заменяет его старые секции.
    const bool bExisting = FPackageName::DoesPackageExist(PackageName);
    UPackage* Package = bExisting ? LoadPackage(nullptr, *PackageName, LOAD_None) : CreatePackage(*PackageName);
    if (!Package) return false;
    Package->FullyLoad();
    UStaticMesh* Mesh = bExisting ? FindObject<UStaticMesh>(Package, *Asset) :
        NewObject<UStaticMesh>(Package, FName(*Asset), RF_Public | RF_Standalone);
    if (!Mesh) return false;
    // Только съёмные детали. Нулевой меш — основа, четвёртый — моторный отсек.
    const bool bSkin=bPanel && !Name.EndsWith(TEXT("_0")) && !Name.EndsWith(TEXT("_4")) &&
        !Name.Contains(TEXT("_0_")) && Name!=TEXT("panel_saray_base");
    // В мастерской 2104 заменяет штатные панели отдельными мешами каталога.
    const bool bKit=Name.StartsWith(TEXT("mod_fbumper_")) || Name.StartsWith(TEXT("mod_rbumper_")) ||
        (Name.StartsWith(TEXT("mod_hood_")) && Name!=TEXT("mod_hood_6")) ||
        (Name.StartsWith(TEXT("mod_headlight_")) && (Name.EndsWith(TEXT("_a")) ||
         Name.EndsWith(TEXT("_b")) || Name.EndsWith(TEXT("_grille"))));
    if (bSkin || bKit)
    {
        std::vector<PosadkaSoft::Vec> Cloud;
        Cloud.reserve(NumVertices);
        for (const auto& Section:Sections)
            for (uint32 I=0;I<Section.NumVertices;++I)
            {
                const auto V=Section.Vertex(I);
                Cloud.push_back({-V.Position[1]*.01,V.Position[2]*.01,V.Position[0]*.01});
            }
        auto* Data=Cast<UPosadkaPanelData>(Mesh->GetAssetUserDataOfClass(UPosadkaPanelData::StaticClass()));
        if (!Data)
        {
            Data=NewObject<UPosadkaPanelData>(Mesh);
            Mesh->AddAssetUserData(Data);
        }
        Data->Samples.Reset();
        for (const auto V:PosadkaPanels::SampleSkin(Cloud))
            Data->Samples.Emplace(FMath::RoundToInt(V.X*1000.),FMath::RoundToInt(V.Y*1000.),FMath::RoundToInt(V.Z*1000.));
    }
    // На одной и той же лицевой части меняется разболтовка. Глубину
    // гнезда измеряем при импорте, она зависит от формы и диаметра диска.
    if (Name.StartsWith(TEXT("mod_rims_")))
    {
        const FName Key(TEXT("P35WheelMount"));
        auto* Hole=Mesh->FindSocket(Key);
        if (Mount.Split)
        {
            if (!Hole)
            {
                Hole=NewObject<UStaticMeshSocket>(Mesh);
                Hole->SocketName=Key;
                Mesh->AddSocket(Hole);
            }
            Hole->RelativeLocation=FVector(0,Mount.Offset,0);
        }
        else if (Hole) Mesh->RemoveSocket(Hole);
    }
    // Метка на самой основе исключает двойной ручник при повторной
    // подготовке поверх старой версии или при установке импортного кузова.
    if (Name==TEXT("panel_torp_0"))
    {
        const FName Key(TEXT("P35Handbrake"));
        auto* Pin=Mesh->FindSocket(Key);
        if (bLeverSplit)
        {
            if (!Pin)
            {
                Pin=NewObject<UStaticMeshSocket>(Mesh);
                Pin->SocketName=Key;
                Mesh->AddSocket(Pin);
            }
            constexpr auto P=PosadkaBrakePose::Pivot;
            Pin->RelativeLocation=FVector(P.X,P.Y,P.Z);
        }
        else if (Pin) Mesh->RemoveSocket(Pin);
    }
    if (BrakeLOD && (Sections.size()!=1 || Sections[0].Material!=1 || BrakeLOD->Indices.empty())) return false;
    if (SpruceLODs && (BrakeLOD || Sections.size()!=2 || Sections[0].Material!=61 ||
        Sections[1].Material!=62 || !Spruce::Species(TCHAR_TO_UTF8(*Name)))) return false;
    Mesh->SetNumSourceModels(SpruceLODs ? 3 : BrakeLOD ? 2 : 1);
    Mesh->GetStaticMaterials().Reset();
    Mesh->GetSectionInfoMap().Clear();
    Mesh->GetOriginalSectionInfoMap().Clear();
    const bool bCity = Name.StartsWith(TEXT("city_"));

    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register(false);
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    const StreetLamps::Layout StreetLayout(TCHAR_TO_UTF8(*Name), Sections);
    Description.ReserveNewVertices(NumVertices);
    Description.ReserveNewVertexInstances(NumCorners);
    Description.ReserveNewTriangles(NumCorners / 3);
    for (int32 I = 0; I < Materials.Num(); ++I)
    {
        const FSection& S = Sections[I];
        const FName Slot=bPressedTyre && Name.StartsWith(TEXT("stock_vaz2112_tyre_")) ?
            FName(TEXT("P35PressedR14")) : bStockWheel && I==1 ?
            FName(Name.StartsWith(TEXT("klassik_")) ? TEXT("P35StockTyre14") : TEXT("P35StockTyre17")) :
            Model && I==1 ? FName(UTF8_TO_TCHAR(PosadkaFleet::SplitName())) :
            FName(*FString::Printf(TEXT("MI_%u_%d"),S.Material,I));
        Mesh->GetStaticMaterials().Emplace(Materials[I], Slot, Slot, nullptr);
        FMeshSectionInfo Info(I);
        Info.bEnableCollision = bCity;
        Mesh->GetSectionInfoMap().Set(0, I, Info);
        Mesh->GetOriginalSectionInfoMap().Set(0, I, Info);
        std::vector<FVertex> StreetBuffer;
        std::vector<uint32_t> StreetIndices;
        FSection Prepared = StreetLayout.Prepare(TCHAR_TO_UTF8(*Name), S, StreetBuffer, StreetIndices);
        // The street pass splits 54 edges in MI66. Use its final corner order.
        Platform::Part DoorStorage;
        if (Name==TEXT("city_39") && !TownDoor::Prepare(PartName, Sections, static_cast<unsigned>(I), Prepared, DoorStorage))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: review door after street normal processing"),*Name);
            return false;
        }
        Platform::Part CanopyStorage;
        if (Name==TEXT("city_39") && !Awning::Prepare(PartName, Sections, static_cast<unsigned>(I), Prepared, CanopyStorage))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: review awning after entrance hardware"),*Name);
            return false;
        }
        FRefinedSection Flex;
        if (bPressedTyre || (bStockWheel && I==1))
        {
            if (!TyreFlex::Build(S,Name.EndsWith(TEXT("r")) ? 1 : -1,Flex))
            {
                UE_LOG(LogPosadkaBake,Error,TEXT("%s: unrecognised shoulder rings"),*Name);
                return false;
            }
            Prepared=Flex.View(S.Material);
        }
        else if (bMounted && I==2)
            Prepared=Fittings.View(S.Material);
        else if (RimBarrel::Close(PartName,bStockWheel && I==0 && Sections.size()==2,S,Flex))
            Prepared=Flex.View(S.Material);
        FRefinedSection Carrier;
        const bool bWhole=bStockWheel && I==0 && Sections.size()==2;
        if ((bWhole || (bMounted && I==2)) && WheelCarrier::Fit(PartName,bWhole,Prepared,Carrier))
            Prepared=Carrier.View(S.Material);
        // Учитываем дополнительные грани при выборе Nanite и проверке коллизии.
        NumCorners += static_cast<int32>(Prepared.NumIndices) - static_cast<int32>(S.NumIndices);
        AddSection(Description, Attributes, Prepared, Slot);
    }
    if (ReleaseAfterCopy) ReleaseAfterCopy->Empty();
    if (!Mesh->CreateMeshDescription(0, MoveTemp(Description))) return false;
    Mesh->CommitMeshDescription(0, UStaticMesh::FCommitMeshDescriptionParams());
    FMeshBuildSettings& Settings = Mesh->GetSourceModel(0).BuildSettings;
    Settings.bRecomputeNormals = false;
    Settings.bRecomputeTangents = true;
    Settings.bUseFullPrecisionUVs = true;
    Settings.bGenerateLightmapUVs = false;
    // Вырожденные треугольники отфильтрованы экспортёром до записи индексов.
    Settings.bRemoveDegenerates = false;
    if (BrakeLOD)
    {
        // Сохраняем один слот MI_1 для обоих вариантов. Автоупрощение
        // смешивает фрикционные накладки и рабочие поверхности ротора.
        FMeshDescription Distant;
        FStaticMeshAttributes FarAttributes(Distant);
        FarAttributes.Register(false);
        FarAttributes.GetVertexInstanceUVs().SetNumChannels(1);
        AddSection(Distant,FarAttributes,BrakeLOD->View(1),Mesh->GetStaticMaterials()[0].MaterialSlotName);
        FMeshSectionInfo Info(0);
        Info.bEnableCollision=false;
        Mesh->GetSectionInfoMap().Set(1,0,Info);
        Mesh->GetOriginalSectionInfoMap().Set(1,0,Info);
        if (!Mesh->CreateMeshDescription(1,MoveTemp(Distant))) return false;
        Mesh->CommitMeshDescription(1,UStaticMesh::FCommitMeshDescriptionParams());
        Mesh->GetSourceModel(1).BuildSettings=Settings;
        Mesh->GetSourceModel(1).ReductionSettings.BaseLODModel=1;
        Mesh->bAutoComputeLODScreenSize=false;
        Mesh->GetSourceModel(0).ScreenSize.Default=1.f;
        Mesh->GetSourceModel(1).ScreenSize.Default=.05f;
    }
    if (SpruceLODs)
    {
        // Автоупрощение рвёт маску хвои. Сохраняем обе исходные секции
        // и их порядок, загружаем стволы и сучья нужной детализации.
        Mesh->bAutoComputeLODScreenSize=false;
        Mesh->GetSourceModel(0).ScreenSize.Default=Spruce::Screen[0];
        for (int32 Lod=1;Lod<3;++Lod)
        {
            FMeshDescription TreeDescription;
            FStaticMeshAttributes TreeAttributes(TreeDescription);
            TreeAttributes.Register(false);
            TreeAttributes.GetVertexInstanceUVs().SetNumChannels(1);
            const auto Parts=(*SpruceLODs)[Lod].Parts();
            for (int32 Part=0;Part<2;++Part)
            {
                AddSection(TreeDescription,TreeAttributes,Parts[Part],Mesh->GetStaticMaterials()[Part].MaterialSlotName);
                FMeshSectionInfo TreeInfo(Part);
                TreeInfo.bEnableCollision=false;
                Mesh->GetSectionInfoMap().Set(Lod,Part,TreeInfo);
                Mesh->GetOriginalSectionInfoMap().Set(Lod,Part,TreeInfo);
            }
            if (!Mesh->CreateMeshDescription(Lod,MoveTemp(TreeDescription))) return false;
            Mesh->CommitMeshDescription(Lod,UStaticMesh::FCommitMeshDescriptionParams());
            auto& TreeModel=Mesh->GetSourceModel(Lod);
            TreeModel.BuildSettings=Settings;
            TreeModel.ReductionSettings.BaseLODModel=Lod;
            TreeModel.ScreenSize.Default=Spruce::Screen[Lod];
        }
    }
    Mesh->SetLightMapCoordinateIndex(0);
    // В Win64 при первом разрыве копируем треугольники боковины из
    // реального LOD0. Не сохраняем в RAM остальные меши ради этой операции.
    const bool bCuttable=bPressedTyre || bStockWheel || Name.StartsWith(TEXT("mod_tyre_")) ||
        Name.StartsWith(TEXT("saray_wheel_"));
    if (bCuttable) Mesh->bAllowCPUAccess=true;

    // UE 5.6 использует резервный меш Nanite для коллизий. Не упрощаем эту сетку.
    FMeshNaniteSettings& Nanite = Mesh->NaniteSettings;
    Nanite.bEnabled = !Deform && !bCuttable && bOpaque && NumCorners >= 3 * 50000 && Materials.Num() <= 64;
    if (bFence)
    {
        // На шаге 1,25 мм пропадают шайбы и торцы стали толщиной 0,7 мм.
        if (!Nanite.bEnabled) return false;
        Nanite.PositionPrecision=7;
    }
    // Кч4-276. На более грубой сетке теряются тонкие фаски и крепления.
    // Шаг 2^-5 см проверен на всей плитке и её границах в CityPrecision.
    if (Nanite.bEnabled && Name==TEXT("city_18")) Nanite.PositionPrecision=5;
    // После профилирования пути и крыльца бережём швы перрона
    // и переходы рельса. Проверки всей плитки и соседей в StationPrecision.
    if (Nanite.bEnabled && Name==TEXT("city_39")) Nanite.PositionPrecision=5;
    Nanite.GenerateFallback = ENaniteGenerateFallback::Enabled;
    Nanite.FallbackTarget = ENaniteFallbackTarget::PercentTriangles;
    Nanite.FallbackPercentTriangles = 1.f;
    Nanite.FallbackRelativeError = 0.f;
    Mesh->CreateBodySetup();
    UBodySetup* Body = Mesh->GetBodySetup();
    if (!Body) return false;
    if (Name.StartsWith(TEXT("nature_")) && Sections.size()>1)
    {
        // Хвоя и ветки — в отдельной секции. Простая капсула повторяет
        // опору ствола из world.js, без треугольных коллизий каждой кроны.
        Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        FKSphylElem Trunk;
        Trunk.Center=FVector(0,0,350);
        Trunk.Radius=22.f;
        Trunk.Length=656.f;
        Body->AggGeom.SphylElems.Reset();
        Body->AggGeom.SphylElems.Add(Trunk);
    }
    else Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
    Body->InvalidatePhysicsData();

    // OutErrors делает Build синхронным. Не сохраняем ресурс до окончания сборки.
    TArray<FText> Errors;
    Mesh->Build(false, &Errors);
    for (const FText& Message : Errors)
        UE_LOG(LogPosadkaBake, Error, TEXT("%s: %s"), *Asset, *Message.ToString());
    if (!Errors.IsEmpty() || Mesh->GetNumLODs() == 0 || Mesh->GetNumTriangles(0) <= 0) return false;
    if (SpruceLODs)
    {
        for (int32 Lod=0;Lod<3;++Lod)
            if (Mesh->GetNumLODs()!=3 || Mesh->GetNumTriangles(Lod)!=(*SpruceLODs)[Lod].Triangles())
            {
                UE_LOG(LogPosadkaBake,Error,TEXT("%s: missing or reduced spruce LOD%d"),*Name,Lod);
                return false;
            }
    }
    if (BrakeLOD && (Mesh->GetNumLODs()!=2 ||
        Mesh->GetNumTriangles(1)!=static_cast<int32>(BrakeLOD->Indices.size()/3)))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: incomplete factory brake LOD"),*Name);
        return false;
    }
    if ((bCity || bPanel || BrakeLOD || bFence || Name==TEXT("kubena_73") || Name==TEXT("torp_handbrake")) && Mesh->GetNumTriangles(0) != NumCorners / 3)
    {
        UE_LOG(LogPosadkaBake, Error, TEXT("%s: lost triangles: %d of %d"),
               *Name, Mesh->GetNumTriangles(0), NumCorners / 3);
        return false;
    }
    if (Model)
    {
        const auto& Slots=Mesh->GetStaticMaterials();
        if (Mesh->GetNumTriangles(0)!=NumCorners/3 || !Slots.IsValidIndex(1) ||
            Slots[1].MaterialSlotName!=FName(UTF8_TO_TCHAR(PosadkaFleet::SplitName())))
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("%s: stale mesh or missing steering split"),*Name);
            return false;
        }
    }

    if (!bExisting) FAssetRegistryModule::AssetCreated(Mesh);
    Package->MarkPackageDirty();
    const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, Mesh, *Filename, Args);
}

static bool ReadMesh(const FString& File,TArray<uint8>& Bytes,std::vector<FSection>& Sections)
{
    if (!FFileHelper::LoadFileToArray(Bytes, *File)) return false;
    if (const char* Error = Parse({Bytes.GetData(), static_cast<size_t>(Bytes.Num())}, Sections))
    {
        UE_LOG(LogPosadkaBake, Error, TEXT("%s: %s, section %d"), *File, UTF8_TO_TCHAR(Error), int32(Sections.size()));
        return false;
    }
    return true;
}

// Локальные модели из Blender уже содержат авторские пропорции и оптику.
static bool CustomBody(const FString& File,const FString& Id)
{
    return FPaths::FileExists(FPaths::GetPath(FPaths::GetPath(File)) / (Id+TEXT("_source.json")));
}

// «Клин» и «Торпеда» проходят через BakePanel, 2108 и 21099 через BakeVersions.
// Сменные модули строятся только после штамповки штатной панели.
static bool BakeSamaraKits(int Id,int Panel,const std::vector<FSection>& Original,
                           const std::vector<FRefinedSection>& Source)
{
    const auto* Slot=PosadkaSamara::ForPanel(Id,Panel);
    if (!Slot || !PosadkaLineup::SamaraKit(Id)) return true;
    for (int Style=1;Style<Slot->Count;++Style)
    {
        auto Storage=Source;
        auto Parts=Original;
        if (Parts.size()!=Storage.size()) return false;
        for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
        if (!SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
        const auto Name=PosadkaSamara::Asset(Id,Panel,Style);
        if (!SaveMesh(UTF8_TO_TCHAR(Name.c_str()),0,Parts)) return false;
    }
    return true;
}

// Каждый вариант строится из неизменённого результата общей обработки.
// При копировании буферов заново привязываем представления секций.
static bool BakeVersions(int Model,int Panel,const std::vector<FSection>& Original,
                         const std::vector<FRefinedSection>& Source)
{
    for (int Id=PosadkaLineup::Original;Id<PosadkaLineup::Count;++Id)
    {
        const auto& Entry=PosadkaLineup::Cars[Id];
        if (Entry.Source!=Model || (Panel<0 && Id!=18 && Id!=19)) continue;
        auto Storage=Source;
        auto Parts=Original;
        if (Parts.size()!=Storage.size()) return false;
        for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
        // Неподвижная пятка входит в поле двери. Оба штока и отражатель
        // используют обычный MI_1 и вращаются вместе как одна жёсткая деталь.
        FRefinedSection Head;
        const bool SplitMirror=Id==PosadkaNiva::Model && (Panel==10 || Panel==11);
        if (!Lineup::Build(Id,Panel,Parts,Storage,0,SplitMirror ? &Head : nullptr)) return false;
        if (SplitMirror)
        {
            const auto Name=PosadkaNiva::Mirror(Panel-10);
            if (Head.Indices.empty() || !SaveMesh(UTF8_TO_TCHAR(Name.c_str()),0,{Head.View(1)})) return false;
        }
        const FString Key(UTF8_TO_TCHAR(Entry.Spec.Type));
        const FString Asset=Panel<0 ? TEXT("drive_")+Key : TEXT("panel_")+Key+TEXT("_")+FString::FromInt(Panel);
        if (!SaveMesh(Asset,Panel<=0 ? Entry.Base : 0,Parts)) return false;
        if (!BakeSamaraKits(Id,Panel,Parts,Storage)) return false;
        const bool Niva=Id==PosadkaNiva::Model && PosadkaNiva::TrailPanel(Panel);
        if (Niva || (Id==PosadkaLineup::Matiz && PosadkaMatiz::ForPanel(Panel)))
        {
            const int Variants=Niva ? 2 : PosadkaMatiz::Variants(Panel);
            for (int Style=1; Style<Variants; ++Style)
            {
                if (!Niva && !PosadkaMatiz::Effective(Panel,Style)) continue;
                // Начинаем с той же исходной панели. Варианты не накапливаются.
                Storage=Source;
                Parts=Original;
                for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
                if (!Lineup::Build(Id,Panel,Parts,Storage,Style,SplitMirror ? &Head : nullptr)) return false;
                const auto Name=Niva ? PosadkaNiva::Asset(Panel,true) : PosadkaMatiz::Asset(Panel,Style);
                if (!SaveMesh(UTF8_TO_TCHAR(Name.c_str()),Panel==0 ? Entry.Base : 0,Parts)) return false;
            }
        }
    }
    return true;
}

static bool Bake(const FString& File,int32& SplitCount)
{
    const FString Name = FPaths::GetBaseFilename(File);
    TArray<uint8> Bytes;
    std::vector<FSection> Sections;
    if (!ReadMesh(File,Bytes,Sections)) return false;
    const int SpruceKind=Spruce::Species(TCHAR_TO_UTF8(*Name));
    if (SpruceKind)
    {
        Spruce::Tree Levels;
        if (!Spruce::Build(SpruceKind,Sections,Levels))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: review spruce stem and branch layout"),*Name);
            return false;
        }
        return SaveMesh(Name,0,Levels[0].Parts(),&Bytes,{},false,nullptr,&Levels);
    }
    // Проверяем привязанную пару до построения коллизии и фонарей.
    // В 96-й плитке сначала применяется прежняя проверка у узла 205.
    Porches::Storage StreetStorage;
    NorthRoad::Storage BendStorage;
    NorthEnd::Storage EndStorage;
    const std::string TileName=TCHAR_TO_UTF8(*Name);
    KharovskStation::Storage StationStorage;
    SleeperEnds::Storage SleeperStorage;
    RailSection::Storage RailStorage;
    Platform::Storage DeckStorage;
    Platform::Part EntryStorage;
    ForecourtWest::Storage WestStorage;
    const auto StationPair=KharovskStation::Partner(TileName);
    KharovskLocomotive::Storage LocomotiveStorage;
    const auto LocomotivePair=KharovskLocomotive::Partner(TileName);
    SouthTrack::Storage SouthStorage;
    const auto SouthPair=SouthTrack::Partner(TileName);
    const auto Partner=!SouthPair.empty() ? SouthPair : !LocomotivePair.empty() ? LocomotivePair :
        (StationPair.empty() ? Porches::Partner(TileName) : StationPair);
    if (!Partner.empty())
    {
        const FString Other=FPaths::GetPath(File) /
            (FString(UTF8_TO_TCHAR(Partner.data())) + TEXT(".p35"));
        TArray<uint8> OtherBytes;
        if (!FFileHelper::LoadFileToArray(OtherBytes,*Other))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: missing city/detail partner %s"),*Name,*Other);
            return false;
        }
        const std::span<const uint8_t> MainData{Bytes.GetData(),static_cast<size_t>(Bytes.Num())};
        const std::span<const uint8_t> PairData{OtherBytes.GetData(),static_cast<size_t>(OtherBytes.Num())};
        bool Prepared;
        if (!SouthPair.empty())
            Prepared=SouthTrack::Prepare(TileName,MainData,PairData,Sections,SouthStorage);
        else if (!LocomotivePair.empty())
            Prepared=KharovskLocomotive::Prepare(TileName,MainData,PairData,Sections,LocomotiveStorage);
        else if (!StationPair.empty())
            Prepared=KharovskStation::Prepare(TileName,MainData,PairData,Sections,StationStorage);
        else if (TileName=="city_96" || TileName=="detail_96")
            Prepared=NorthRoad::Prepare(TileName,MainData,PairData,Sections,BendStorage);
        else if (TileName=="city_95")
            Prepared=NorthEnd::Prepare(TileName,MainData,PairData,Sections,EndStorage);
        else
            Prepared=Porches::Prepare(TileName,MainData,PairData,Sections,StreetStorage);
        if (Prepared && TileName=="detail_39")
            Prepared=SleeperEnds::Prepare(TileName,Sections,SleeperStorage);
        if (Prepared && !StationPair.empty())
            Prepared=RailSection::Prepare(TileName,PairData,Sections,RailStorage);
        if (Prepared && TileName=="city_39")
            Prepared=Platform::Prepare(TileName,Sections,DeckStorage);
        // Both stair and handrails use the same city_39 landing. Read the partner
        // while OtherBytes is alive. EntryStorage owns the modified section.
        if (Prepared && !StationPair.empty())
            Prepared=Forecourt::Prepare(TileName,TileName=="city_39" ? MainData : PairData,Sections,EntryStorage);
        if (Prepared && TileName=="city_39")
            Prepared=ForecourtWest::Prepare(TileName,Sections,WestStorage);
        if (!Prepared)
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: review city/detail pair before baking"),*Name);
            return false;
        }
    }
    Catenary::Storage WireStorage;
    if (TileName=="detail_39" && !Catenary::Prepare(TileName,Sections,WireStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review overhead anchors on the station portals"),*Name);
        return false;
    }
    // The truss reuses the beam slots and the MI71 buffer owning the overhead wire.
    if (TileName=="detail_39" && !StationTruss::Prepare(TileName,Sections,WireStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review the five station crossbeams"),*Name);
        return false;
    }
    Mir::Storage MirStorage;
    if (TileName=="detail_18" && !Mir::Prepare(TileName,Sections,MirStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review the entrance sign at Mir"),*Name);
        return false;
    }
    StreamFit::Storage StreamStorage;
    if (StreamFit::Find(TileName) && !StreamFit::Prepare(TileName,Sections,StreamStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review stream geometry before baking"),*Name);
        return false;
    }
    SouthPosts::Storage PostStorage;
    if (TileName=="detail_40" && !SouthPosts::Prepare(TileName,Sections,PostStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review southern portal feet and ground"),*Name);
        return false;
    }
    if (TileName=="detail_73")
    {
        Kubena::Storage Water;
        if (!Kubena::Split(TileName,Sections,Water) || !SaveMesh(TEXT("kubena_73"),0,{Water.View()}))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("detail_73: review the Kubena water plane"));
            return false;
        }
    }
    Pitch::Storage FieldStorage;
    Goal::Storage GoalStorage;
    const std::span<const uint8_t> FieldInput(Bytes.GetData(),static_cast<size_t>(Bytes.Num()));
    if ((TileName=="city_66" && !Pitch::Prepare(TileName,FieldInput,Sections,FieldStorage)) ||
        (Goal::Selected(TileName) && !Goal::Prepare(TileName,FieldInput,Sections,GoalStorage)))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review pitch or goal source geometry"),*Name);
        return false;
    }
    Sever::Storage SignStorage;
    if (TileName=="detail_14" && !Sever::Prepare(TileName,FieldInput,Sections,SignStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review the sports centre sign and its supports"),*Name);
        return false;
    }
    SquareEdges::Storage EdgeStorage;
    if (TileName=="city_15" && !SquareEdges::Prepare(TileName,FieldInput,Sections,EdgeStorage))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("%s: review square paving edges and terrain profiles"),*Name);
        return false;
    }
    if (Fence::Count(TileName))
    {
        // Ограды загружаются вместе с участком. Не включаем Nanite для стекла
        // и штакетника с маской, не оставляем старый лист под новым профилем.
        Fence::Storage Profile;
        const std::span<const uint8_t> Input(Bytes.GetData(),static_cast<size_t>(Bytes.Num()));
        const FString Key=Name==TEXT("detail_15") ? TEXT("fence_15") : TEXT("fence_34");
        if (!Fence::Split(TileName,Input,Sections,Profile) || !SaveMesh(Key,0,{Profile.View()}))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: review MI79 panel layout and fence material"),*Name);
            return false;
        }
    }
    const int32 Model=PosadkaFleet::SplitIndex(TCHAR_TO_UTF8(*Name));
    const FSection OriginalMetal=Model && Sections.size()>1 ? Sections[1]:FSection{};
    std::vector<std::uint8_t> Trimmed;
    if (Model)
    {
        TArray<uint8> WheelBytes;
        std::vector<FSection> Reference;
        const FString WheelPath=FPaths::GetPath(File) / TEXT("saray_steering.p35");
        if (!FFileHelper::LoadFileToArray(WheelBytes,*WheelPath) ||
            Parse({WheelBytes.GetData(),static_cast<size_t>(WheelBytes.Num())},Reference) ||
            !SplitSteering(Model,Sections,Reference,Trimmed))
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("%s: steering geometry differs from saray_steering.p35"),*Name);
            return false;
        }
    }

    std::vector<FRefinedSection> Shaped;
    if (Name==TEXT("saray_steering"))
    {
        FRefinedSection Wheel,Pointer;
        if (!SamaraWheel::Build(Wheel) || !SamaraCabin::Pointer(Pointer) ||
            !SaveMesh(TEXT("samara_steering"),0,{Wheel.View(1)}) ||
            !SaveMesh(TEXT("samara_pointer"),0,{Pointer.View(1)})) return false;
    }
    if (Name==TEXT("garage") && !DressBay(Sections,Shaped)) return false;
    if (Name==TEXT("klassik_wheel_fl") || Name==TEXT("klassik_wheel_fr"))
    {
        const auto SaveWheel=[&](const std::string& Id,const auto& Pieces)
            {return SaveMesh(UTF8_TO_TCHAR(Id.c_str()),0,Pieces);};
        if (!MatizRim::Bake(TCHAR_TO_UTF8(*Name),Sections,SaveWheel) ||
            !MatizRim::BakeTyres(TCHAR_TO_UTF8(*Name),Sections,SaveWheel)) return false;
    }
    FRefinedSection Trim,Dome;
    WheelTrim::RimHub::Mount Mount;
    const std::string WheelName=TCHAR_TO_UTF8(*Name);
    // Диск, суппорт и покрышка находятся в разных P35M. Их буфер
    // хранится вплоть до копирования вершин в FMeshDescription.
    const bool ValidWheel=WheelName.starts_with("mod_rims_") ?
        WheelTrim::RimHub::Prepare(WheelName,Sections,Trim,&Mount) :
        WheelName.starts_with("mod_disc_") ? Rotor::Prepare(WheelName,Sections,Trim) :
        WheelName.starts_with("mod_caliper_") ? Caliper::Prepare(WheelName,Sections,Trim) :
        WheelTrim::Bake(WheelName,Sections,Trim);
    if (!ValidWheel || !OrbitRim::Prepare(WheelName,Sections,Dome))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("Invalid wheel profile %s"),*Name);
        return false;
    }
    if (WheelName.starts_with("mod_tyre_") && Sections.size()==2)
    {
        if (!TyreFlex::SupportTyrePrint(Trim,Sections[1]))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("Invalid printed sidewall %s"),*Name);
            return false;
        }
        Sections[0]=Trim.View(Sections[0].Material);
    }
    // Пять кузовов используют одно и то же литьё. Не дублируем
    // разборные колёса по машинам и осям при запекании.
    if (Name==TEXT("granit_wheel_fl") || Name==TEXT("granit_wheel_fr") ||
        Name==TEXT("klassik_wheel_fl") || Name==TEXT("klassik_wheel_fr"))
    {
        const bool Steel=Name.StartsWith(TEXT("klassik"));
        const int Corner=Name.EndsWith(TEXT("_fr")) ? 1 : 0;
        for (int D=0; D<4; ++D)
        {
            std::vector<FRefinedSection> Storage;
            std::vector<FSection> Rim,Tyre;
            if (Trim.Vertices.empty() || !FactoryRim::Split(Sections[0],D,Steel,Storage,Rim,Tyre)) return false;
            const auto Id=PosadkaFactory::Part(Steel,Corner,D);
            if (!SaveMesh(UTF8_TO_TCHAR(Id.c_str()),0,Rim)) return false;
            if (D==PosadkaFactory::Diameter(Steel))
            {
                const auto Rubber=PosadkaFactory::Part(Steel,Corner);
                if (Tyre.empty() || !SaveMesh(UTF8_TO_TCHAR(Rubber.c_str()),0,Tyre)) return false;
                if (Steel)
                {
                    std::vector<FRefinedSection> Blocks;
                    std::vector<FSection> Offroad;
                    const auto TrailId=PosadkaNiva::TrailTyre(Corner);
                    if (!NivaTyre::Build(Corner,Tyre[0],Blocks,Offroad) ||
                        !SaveMesh(UTF8_TO_TCHAR(TrailId.c_str()),0,Offroad)) return false;
                }
            }
            if (Steel)
            {
                std::vector<FRefinedSection> Pressed;
                std::vector<FSection> Disc;
                const auto RimId=PosadkaNiva::Rim(Corner,D);
                if (!NivaRim::Build(Corner,D,Pressed,Disc) ||
                    !SaveMesh(UTF8_TO_TCHAR(RimId.c_str()),0,Disc)) return false;
                const auto TicoId=PosadkaFactory::Daewoo(true,Corner,D);
                const auto LanosId=PosadkaFactory::Daewoo(false,Corner,D);
                const auto SamaraId=PosadkaFactory::Samara(Corner,D);
                if (D==PosadkaFactory::Diameter(true))
                {
                    const auto TwelveId=PosadkaFactory::TwelveRim(Corner);
                    if (!MatizRim::BuildTwelve(Corner,Pressed,Disc) ||
                        !SaveMesh(UTF8_TO_TCHAR(TwelveId.c_str()),0,Disc)) return false;
                }
                if (!MatizRim::Build<PosadkaLineup::Tico>(Corner,D,Pressed,Disc) ||
                    !SaveMesh(UTF8_TO_TCHAR(TicoId.c_str()),0,Disc) ||
                    !MatizRim::Build<PosadkaLineup::Lanos>(Corner,D,Pressed,Disc) ||
                    !SaveMesh(UTF8_TO_TCHAR(LanosId.c_str()),0,Disc) ||
                    !MatizRim::Build<PosadkaLineup::SamaraBase>(Corner,D,Pressed,Disc) ||
                    !SaveMesh(UTF8_TO_TCHAR(SamaraId.c_str()),0,Disc)) return false;
            }
        }
    }
    const bool Restyle=Model ? !CustomBody(File,Name) : Coachwork::WorkshopModule(TCHAR_TO_UTF8(*Name));
    if (Restyle && SpotBody::Supported(Model))
    {
        std::vector<FSection> SpotSections;
        std::vector<FRefinedSection> SpotStorage;
        if (!SpotBody::Build(Model,Sections,OriginalMetal,SpotSections,SpotStorage) ||
            !SaveMesh(TEXT("spot_")+Name,Model,SpotSections))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("%s: cannot bake independent brake mounts for the show"),*Name);
            return false;
        }
    }
    std::vector<std::vector<FVertex>> Fitted;
    if (Restyle) Coachwork::SeatRails(Model,Sections,Fitted);
    FRefinedSection Arches;
    if (Model && Restyle && !Arch::Fit(Model,Sections,Arches)) return false;
    FRefinedSection Rack;
    if ((Name==TEXT("saray") || Name==TEXT("saray_base") || Name==TEXT("saray_tuned")) &&
        !RoofRack::Fit(Sections,Rack)) return false;
    // Для потока оставляем экономичную сетку. Оба варианта строим из
    // одинаковых исходных сечений, не деформируя их повторно.
    auto Detailed=Model ? Sections : std::vector<FSection>{};
    if (Restyle && (!RefineBody(Sections,Shaped,Model ? Refinement::LimitCM : 6.) ||
                    !Coachwork::Dress(Model,TCHAR_TO_UTF8(*Name),Sections,Shaped) ||
                    !Coachwork::ShapeBody(Model,Shaped) || !Coachwork::Finish(Model,Sections,Shaped)))
    {
        UE_LOG(LogPosadkaBake,Error,TEXT("Cannot form vehicle mesh %s"),*Name);
        return false;
    }
    if (Restyle) Coachwork::MarkGlass(Sections,Shaped);
    // До подъёма к штатному фартуку сохраняем исходную посадку для
    // низких бамперов, использующих ту же деталь из каталога.
    if (!Model && PosadkaEstate::SharedSplitter(WheelName))
    {
        const auto Low=PosadkaEstate::SplitterMesh(WheelName,1);
        if (!SaveMesh(UTF8_TO_TCHAR(Low.c_str()),0,Sections)) return false;
    }
    if (Restyle && !Lineup::Build(Model,Model ? -1 : Lineup::WorkshopPanel(TCHAR_TO_UTF8(*Name)),Sections,Shaped)) return false;
    if (!BakeMounts(TCHAR_TO_UTF8(*Name),Sections,[&](bool Second,const auto& Half)
    {
        return SaveMesh(Name+(Second ? TEXT("_b"):TEXT("_a")),0,Half);
    })) return false;
    if (!BakeHeadlights(TCHAR_TO_UTF8(*Name),Sections,[&](int Part,const auto& Pieces)
    {
        const TCHAR* const Suffix[]={TEXT("_a"),TEXT("_b"),TEXT("_grille")};
        return SaveMesh(Name+Suffix[Part],0,Pieces);
    })) return false;
    // Только цельные заводские колёса после WheelTrim::Bake. У отдельного
    // диска и у стороннего импорта остаётся их собственный материал.
    const bool bStockWheel = !Trim.Vertices.empty() && WheelName.find("_wheel_")!=std::string::npos &&
        Sections.size()==1 && Sections.front().Material==1;
    if (!Model && bStockWheel)
    {
        FRefinedSection Wheel[2];
        if (TyreFlex::StockWheelSections(Sections.front(),WheelName.starts_with("klassik_"),Wheel))
            return SaveMesh(Name,0,{Wheel[0].View(1),Wheel[1].View(1)},&Bytes,Mount,true);
        UE_LOG(LogPosadkaBake,Warning,TEXT("%s: unsupported tyre profile, retaining rigid stock wheel"),*Name);
    }
    if (!Model) return SaveMesh(Name,0,Sections,&Bytes,Mount,bStockWheel);
    if (!SaveMesh(Name,Model,Sections)) return false;
    if (!RefineBody(Detailed,Shaped,Restyle ? 6. : Refinement::LimitCM,Arch::Detail(Restyle ? Model : 0)) ||
        (Restyle && (!Coachwork::Dress(Model,TCHAR_TO_UTF8(*Name),Detailed,Shaped) ||
                     !Coachwork::ShapeBody(Model,Shaped) || !Coachwork::Finish(Model,Detailed,Shaped))))
    {
        UE_LOG(LogPosadkaBake, Error, TEXT("%s: invalid body subdivision"),*Name);
        return false;
    }
    if (Restyle) Coachwork::MarkGlass(Detailed,Shaped);
    if (Restyle && !BakeVersions(Model,-1,Detailed,Shaped)) return false;
    if (Restyle && !Lineup::Build(Model,-1,Detailed,Shaped)) return false;
    if (!SaveMesh(TEXT("drive_")+Name,Model,Detailed,&Bytes)) return false;
    ++SplitCount;
    return true;
}

// Руль уже вырезан при экспорте панелей. Метку отделения даём только
// неподвижной части кузова моделей 1…6, без повторного SplitSteering.
static bool BakePanel(const FString& File,int32 Model,int32 SplitModel,bool Imported=false,int32 Part=-1,
                      bool DonorOnly=false)
{
    TArray<uint8> Bytes;
    std::vector<FSection> Sections;
    if (!ReadMesh(File,Bytes,Sections)) return false;
    if (SplitModel && (Sections.size()<2 || Sections[1].Material!=1)) return false;
    FRefinedSection Chassis;
    if (SplitModel && !Imported)
    {
        std::array<FRefinedSection,4> Brakes;
        if (!FactoryBrake::Split(Model,Sections,Chassis,Brakes)) return false;
        for (int K=0;K<4;++K)
        {
            const auto Id=PosadkaFactory::Brake(PosadkaFleet::Cabin(Model).Id,K);
            FRefinedSection Close,Distant;
            if (!BrakeCasting::Machine(Brakes[K],K%2 ? 1 : -1,Close,Distant))
            {
                UE_LOG(LogPosadkaBake,Error,TEXT("%s: unmatched factory brake"),UTF8_TO_TCHAR(Id.c_str()));
                return false;
            }
            if (!SaveMesh(UTF8_TO_TCHAR(Id.c_str()),0,{Close.View(1)},nullptr,{},false,&Distant)) return false;
        }
    }
    std::vector<std::vector<FVertex>> Fitted;
    if (!Imported) Coachwork::SeatRails(Model,Sections,Fitted);
    FRefinedSection Arches;
    if (!Imported && Model && !Arch::Fit(Model,Sections,Arches)) return false;
    FRefinedSection Rack;
    const auto Name=FPaths::GetBaseFilename(File);
    if ((Name==TEXT("saray_0") || Name==TEXT("saray_base")) && !RoofRack::Fit(Sections,Rack)) return false;
    std::vector<FRefinedSection> Refined;
    if (!RefineBody(Sections,Refined,Imported ? Refinement::LimitCM : 6.,Arch::Detail(Imported ? 0 : Model))) return false;
    if (!Imported && (!Coachwork::Dress(Model,TCHAR_TO_UTF8(*Name),Sections,Refined) ||
                      !Coachwork::ShapeBody(Model,Refined) || !Coachwork::Finish(Model,Sections,Refined))) return false;
    if (!Imported) Coachwork::MarkGlass(Sections,Refined);
    if (Part>=0 && !Imported && !BakeVersions(Model,Part,Sections,Refined)) return false;
    if (DonorOnly) return true;
    if (!Imported && !Lineup::Build(Model,Part>=0 ? Part : Lineup::WorkshopPanel(TCHAR_TO_UTF8(*Name)),Sections,Refined)) return false;
    if (!Imported && !BakeSamaraKits(Model,Part,Sections,Refined)) return false;
    // Только после сборки производных кузовов, в том числе Lanos.
    // Рычаг получает MI_1 без деформации кузова и без собственной коллизии.
    FRefinedSection Console,Lever;
    const bool bLever=!Imported && Model==PosadkaLineup::Torp && Part==0 && Name==TEXT("torp_0");
    if (bLever)
    {
        if (!Handbrake::Split(Sections,Console,Lever) ||
            !SaveMesh(TEXT("torp_handbrake"),0,{Lever.View(Sections[1].Material)}))
        {
            UE_LOG(LogPosadkaBake,Error,TEXT("Unexpected torp_0 handbrake geometry"));
            return false;
        }
    }
    return SaveMesh(TEXT("panel_")+FPaths::GetBaseFilename(File),SplitModel,Sections,&Bytes,{},false,nullptr,nullptr,bLever);
}
}

UPosadkaBakeCommandlet::UPosadkaBakeCommandlet(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    IsClient = IsServer = false;
    IsEditor = LogToConsole = true;
}

int32 UPosadkaBakeCommandlet::Main(const FString& Params)
{
    const FString Source = FPaths::ProjectContentDir() / TEXT("PosadkaData/meshes");
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files, *(Source / TEXT("*.p35")), true, false);
    if (Files.IsEmpty())
    {
        UE_LOG(LogPosadkaBake, Error, TEXT("No .p35 meshes in %s"), *Source);
        return 1;
    }
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir() / TEXT("Posadka/Meshes")), true);
    // 16 небольших узлов вместо повторного запекания спиц для каждой машины.
    for (const auto Kind:PosadkaWheelMount::Kinds)
    for (const auto Cap:PosadkaWheelMount::Covers)
    {
        PosadkaBake::FRefinedSection Fasteners;
        PosadkaBake::WheelTrim::RimHub::Build({Fasteners,1},0.,Kind,Cap);
        const auto Id=PosadkaWheelMount::Asset(Kind,Cap);
        if (!PosadkaBake::SaveMesh(UTF8_TO_TCHAR(Id.c_str()),0,{Fasteners.View(1)}))
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("Cannot bake wheel mount %s"),UTF8_TO_TCHAR(Id.c_str()));
            return 1;
        }
    }
    Files.Sort();
    int32 SplitCount=0;
    for (int32 I = 0; I < Files.Num(); ++I)
    {
        if (!PosadkaBake::Bake(Source / Files[I],SplitCount))
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("Cannot bake %s"), *Files[I]);
            return 1;
        }
        // Исходная геометрия крупного города не должна одновременно оставаться в памяти.
        if ((I + 1) % 8 == 0)
        {
            UE_LOG(LogPosadkaBake, Display, TEXT("%d/%d"), I + 1, Files.Num());
            CollectGarbage(RF_NoFlags);
        }
    }
    if (SplitCount!=6)
    {
        UE_LOG(LogPosadkaBake, Error, TEXT("Expected six stock bodies, found %d"),SplitCount);
        return 1;
    }
    UE_LOG(LogPosadkaBake, Display, TEXT("POSADKA_STEERING_OK bodies=%d"),SplitCount);
    UE_LOG(LogPosadkaBake, Display, TEXT("POSADKA_REFINED_OK bodies=%d"),SplitCount);
    // Отдельная библиотека. В world.json имя меша «Сарая» — saray, код машины — sarai.
    const FString Panels = FPaths::ProjectContentDir() / TEXT("PosadkaData/panels");
    int32 PanelCount=0;
    for (int32 Model=0; Model<7; ++Model)
    {
        const FString Body=Model ? FString(UTF8_TO_TCHAR(PosadkaFleet::Cabin(Model).Id)) : FString(TEXT("saray"));
        for (int32 Part=0; Part<15; ++Part)
        {
            const FString File=Panels / FString::Printf(TEXT("%s_%d.p35"),*Body,Part);
            const bool Imported=PosadkaBake::CustomBody(File,Body);
            // 2170 и 2114 из GLB не имеют заводских швов, на которые
            // опираются 2110, 2111, 2112, 2115, 21099 и Lanos.
            if (Imported && (Model==PosadkaLineup::Priora || Model==PosadkaLineup::Torp))
            {
                const FString Donor=FPaths::GetPath(Panels) / TEXT("donors") / FPaths::GetCleanFilename(File);
                if (!PosadkaBake::BakePanel(Donor,Model,Part==0 ? Model : 0,false,Part,true))
                {
                    UE_LOG(LogPosadkaBake, Error, TEXT("Invalid donor %s. Re-import with sketch_vehicle.py --copy-data."),*Donor);
                    return 1;
                }
            }
            if (!PosadkaBake::BakePanel(File,Model,Part==0 ? Model : 0,Imported,Part))
            {
                UE_LOG(LogPosadkaBake, Error, TEXT("Cannot bake body panel %s"),*File);
                return 1;
            }
            ++PanelCount;
        }
        CollectGarbage(RF_NoFlags);
    }
    // Сменные модули гаража собраны из saray_base, штатной оптики и капота.
    // У накладных капотов свои отбортовки, поэтому есть два варианта крыльев.
    const TCHAR* WorkshopParts[] = {TEXT("base"),TEXT("hood"),TEXT("lampL"),TEXT("lampR"),TEXT("grille"),
                                    TEXT("wingL"),TEXT("wingR"),TEXT("sideL"),TEXT("sideR"),
                                    TEXT("doorFL"),TEXT("doorFR"),TEXT("doorRL"),TEXT("doorRR"),TEXT("boot")};
    for (const TCHAR* Variant : WorkshopParts)
    {
        const FString File=Panels / FString::Printf(TEXT("saray_%s.p35"),Variant);
        if (!PosadkaBake::BakePanel(File,0,0))
        {
            UE_LOG(LogPosadkaBake, Error, TEXT("Cannot bake workshop panel %s"),*File);
            return 1;
        }
        ++PanelCount;
    }
    CollectGarbage(RF_NoFlags);
    UE_LOG(LogPosadkaBake, Display, TEXT("POSADKA_PANELS_OK meshes=%d"), PanelCount);
    UE_LOG(LogPosadkaBake, Display, TEXT("POSADKA_MESHES_OK %d"), Files.Num());
    return 0;
}
