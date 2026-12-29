// Читаем каталог один раз при загрузке мира. Значения поз оставлены в исходных осях мастерской.
#include "PosadkaMode.h"
#include "PosadkaWheelMount.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

namespace
{
using FWorkshopObject = TSharedPtr<FJsonObject>;
using FWorkshopArray = TArray<TSharedPtr<FJsonValue>>;

std::string Field(const FWorkshopObject& Object, const TCHAR* Key)
{
    FString Value;
    Object->TryGetStringField(Key, Value);
    return TCHAR_TO_UTF8(*Value);
}
PosadkaStyle::Build ReadBuild(const FWorkshopObject& Object, const TCHAR* Key)
{
    PosadkaStyle::Build Parts;
    const FWorkshopObject* Values;
    if (Object->TryGetObjectField(Key, Values))
        for (const auto& Pair : (*Values)->Values) Parts[TCHAR_TO_UTF8(*Pair.Key)] = int(Pair.Value->AsNumber());
    return Parts;
}
bool ReadPose(const FWorkshopObject& Data, PosadkaOrbit::View& Pose)
{
    const auto& T = Data->GetArrayField(TEXT("t"));
    if (T.Num() != 3) return false;
    Pose = {Data->GetNumberField(TEXT("yaw")), Data->GetNumberField(TEXT("pitch")),
        Data->GetNumberField(TEXT("dist")), {T[0]->AsNumber(),T[1]->AsNumber(),T[2]->AsNumber()},
        Data->GetNumberField(TEXT("duration"))};
    return Pose.Dist>0;
}
}

bool APosadkaMode::LoadCatalog()
{
    const auto& Config = Data->GetArrayField(TEXT("vehicles"))[0]->AsObject();
    const FWorkshopObject* Custom;
    if (!Config->TryGetObjectField(TEXT("custom"), Custom)) return false;
    Style.Base = Field(*Custom, TEXT("base"));
    const auto& Wheels = Config->GetArrayField(TEXT("wheels"));
    if (Wheels.Num()!=4) return false;
    for (int32 K=0; K<2; ++K)
    {
        const auto& P = Wheels[2*K+1]->AsObject()->GetArrayField(TEXT("position"));
        if (P.Num()!=3) return false;
        Style.WheelCenters[K]={P[0]->AsNumber(),P[1]->AsNumber(),P[2]->AsNumber()};
    }
    Style.Preset = ReadBuild(Config->GetArrayField(TEXT("tuning"))[0]->AsObject(), TEXT("parts"));
    Style.Preset.erase("kit");
    for (const TCHAR* Key : {TEXT("track"), TEXT("hubOffsets")})
    {
        for (const auto& Entry : (*Custom)->GetArrayField(Key))
        {
            const auto& Rule = Entry->AsObject();
            int32 Axle = -1;
            Rule->TryGetNumberField(TEXT("axle"), Axle);
            Style.Offsets.push_back({ReadBuild(Rule, TEXT("when")), Axle, Rule->GetNumberField(TEXT("offset"))});
        }
    }
    for (const TCHAR* Key : {TEXT("menu"), TEXT("slots"), TEXT("wheelMenu")})
    {
        for (const auto& Entry : (*Custom)->GetArrayField(Key))
        {
            const auto& Item = Entry->AsObject();
            auto& Slot = Style.Slots.emplace_back();
            Slot.Id = Field(Item, TEXT("id"));
            Slot.Name = Field(Item, TEXT("name"));
            const FWorkshopArray* Axles;
            if (Item->TryGetArrayField(TEXT("axles"), Axles))
                for (const auto& Plan : *Axles)
                    if (!ReadPose(Plan->AsObject(),Slot.Axles.emplace_back())) return false;
            for (const auto& Value : Item->GetArrayField(TEXT("options")))
            {
                const auto& O = Value->AsObject();
                auto& C = Slot.Options.emplace_back();
                C.Name = Field(O, TEXT("name"));
                C.Brand = Field(O, TEXT("brand"));
                C.Description = Field(O, TEXT("description"));
                C.Color = Field(O, TEXT("color"));
                C.Atlas = Field(O, TEXT("atlas"));
                O->TryGetNumberField(TEXT("panels"), C.Panels);
                C.Thumb = Field(O, TEXT("thumb"));
                C.Mesh = Field(O, TEXT("mesh"));
                C.Price = O->GetIntegerField(TEXT("price"));
                O->TryGetNumberField(TEXT("logo"), C.Logo);
                C.Kit = ReadBuild(O, TEXT("parts"));
                C.FixedToHub = O->HasField(TEXT("hubs"));
                const FWorkshopArray* A;
                if (O->TryGetArrayField(TEXT("pin"), A))
                {
                    if (A->Num()!=3) return false;
                    C.Pin={(*A)[0]->AsNumber(),(*A)[1]->AsNumber(),(*A)[2]->AsNumber()};
                }
                if (O->TryGetArrayField(TEXT("bySize"), A))
                {
                    for (const auto& Diameter : *A)
                    {
                        auto& Corners = C.BySize.emplace_back();
                        for (const auto& Part : Diameter->AsArray())
                            Corners.emplace_back(TCHAR_TO_UTF8(*Part->AsString()));
                    }
                }
                if (O->TryGetArrayField(TEXT("fits"), A))
                    for (const auto& Rule : *A)
                        C.Fits.push_back({ReadBuild(Rule->AsObject(), TEXT("when")), Field(Rule->AsObject(), TEXT("mesh"))});
                if (O->TryGetArrayField(TEXT("finish"), A))
                    for (const auto& V : *A) C.Finish.push_back(V->AsNumber());
                if (!ReadPose(O->GetObjectField(TEXT("view")),C.Pose)) return false;
            }
        }
    }
    for (const auto& Value : (*Custom)->GetArrayField(TEXT("stickers")))
    {
        const auto& S = Value->AsObject();
        Stickers.Stamps.push_back({Field(S,TEXT("id")),Field(S,TEXT("name")),Field(S,TEXT("group")),
            S->GetBoolField(TEXT("lettering")),S->GetNumberField(TEXT("width")),S->GetNumberField(TEXT("height"))});
    }
    TArray<uint8> Letters;
    const FString FontPath=FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/fonts.p35font");
    return FFileHelper::LoadFileToArray(Letters,*FontPath) && Ink.Type.Load(Letters.GetData(),Letters.Num()) &&
           Stickers.Init() && Style.Init();
}

// Запрашиваем сменные детали заранее, пока игрок осматривает машину.
// При выходе снимаем удержание библиотеки, установленные меши остаются на машине.
void APosadkaMode::WarmCatalog()
{
    TSet<FSoftObjectPath> Models;
    auto Collect = [&Models](const std::string& Name)
    {
        if (Name.empty()) return;
        const FString Id(UTF8_TO_TCHAR(Name.c_str()));
        Models.Emplace(FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"), *Id, *Id));
    };
    for (const auto& Slot : Style.Slots)
    {
        for (const auto& Part : Slot.Options)
        {
            Collect(Part.Mesh);
            for (const auto* Texture : {&Part.Atlas,&Part.Thumb})
            {
                if (Texture->empty()) continue;
                const FString Id(UTF8_TO_TCHAR(Texture->c_str()));
                Models.Emplace(FString::Printf(TEXT("/Game/Posadka/Textures/%s.%s"),*Id,*Id));
            }
            for (const auto& Fit : Part.Fits) Collect(Fit.Mesh);
            for (const auto& Diameter : Part.BySize)
                for (const auto& Wheel : Diameter) Collect(Wheel);
        }
    }
    for (const auto Kind:PosadkaWheelMount::Kinds)
        for (const auto Cap:PosadkaWheelMount::Covers) Collect(PosadkaWheelMount::Asset(Kind,Cap));
    for (const bool Steel:{false,true})
        for (int Side=0; Side<2; ++Side)
            for (int Size=-1; Size<4; ++Size) Collect(PosadkaFactory::Part(Steel,Side,Size));
    // Автомобиль можно сменить в открытом боксе без повторной прогрузки.
    for (int Side=0;Side<2;++Side)
    {
        Collect(PosadkaNiva::TrailTyre(Side));
        Collect(PosadkaNiva::Mirror(Side));
        Collect(PosadkaFactory::TwelveRim(Side));
        for (int Id:{PosadkaLineup::Tico,PosadkaLineup::Lanos,PosadkaLineup::SamaraBase,PosadkaLineup::Twelve})
            Collect(PosadkaFactory::PressedTyre(Id,Side));
        for (int D=0;D<4;++D)
        {
            Collect(PosadkaNiva::Rim(Side,D));
            Collect(PosadkaFactory::Samara(Side,D));
            for (bool Tico:{true,false}) Collect(PosadkaFactory::Daewoo(Tico,Side,D));
        }
    }
    for (int K=0;K<15;++K)
        if (PosadkaNiva::TrailPanel(K)) Collect(PosadkaNiva::Asset(K,true));
    const auto& Cars=Data->GetArrayField(TEXT("vehicles"));
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const bool FactoryShell=Id>=PosadkaLineup::Original || !Cars[Id]->AsObject()->HasField(TEXT("localOverride"));
        if (!PosadkaLineup::SamaraKit(Id,FactoryShell)) continue;
        for (int K=1;K<PosadkaMatiz::PanelCount;++K)
            if (const auto* Slot=PosadkaSamara::ForPanel(Id,K))
                for (int N=1;N<Slot->Count;++N) Collect(PosadkaSamara::Asset(Id,K,N));
    }
    for (int K=0;K<PosadkaMatiz::PanelCount;++K)
        for (int N=1;N<PosadkaMatiz::Variants(K);++N)
            if (PosadkaMatiz::Effective(K,N)) Collect(PosadkaMatiz::Asset(K,N));
    for (int Side=0; Side<2; ++Side)
        for (int Size=-1; Size<4; ++Size) Collect(PosadkaFactory::Compact(Side,Size));
    for (int32 I=0; I<PosadkaPerf::EngineParts::Count; ++I)
        for (int32 L=0; L<=3; ++L)
            Collect(PosadkaPerf::EngineParts::Model(I,L));
    Models.Emplace(FString(TEXT("/Game/Posadka/Textures/t_brands.t_brands")));
    Models.Emplace(FString(TEXT("/Game/Posadka/Textures/t_rimcards.t_rimcards")));
    Models.Emplace(FString(TEXT("/Game/Posadka/Textures/t_rimmarks.t_rimmarks")));
    Models.Emplace(FString(TEXT("/Game/Posadka/Textures/t_stamps.t_stamps")));
    CatalogLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(Models.Array(), FStreamableDelegate());
}
