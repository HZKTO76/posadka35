// У локального импорта нет разъёмных тормозов. Показываем его с исходной
// посадкой, собственными колёсами и неподвижным рулём как в дорожной версии.
#include "PosadkaMode.h"
#include "PosadkaCabin.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

bool APosadkaMode::SpotLocal(int Id,int Piece,std::string& Key,FVector& Position) const
{
    // Индексы, число колёс и координаты уже проверены при загрузке мира.
    const auto& Spec=Data->GetArrayField(TEXT("vehicles"))[Id]->AsObject();
    if (!Spec->HasField(TEXT("localOverride"))) return false;
    if (Piece==0) Key=std::string("drive_")+PosadkaFleet::Cabin(Id).Id;
    else if (Piece<5)
    {
        const auto& Wheel=Spec->GetArrayField(TEXT("wheels"))[Piece-1]->AsObject();
        const auto& At=Wheel->GetArrayField(TEXT("position"));
        Key=TCHAR_TO_UTF8(*Wheel->GetStringField(TEXT("model")));
        Position=FVector(At[0]->AsNumber(),At[1]->AsNumber(),At[2]->AsNumber());
    }
    else if (Piece==5)
    {
        const auto& Base=PosadkaFleet::Cabin(0).Pivot;
        const auto& Site=PosadkaFleet::Cabin(Id).Pivot;
        Position=FVector(Site.X-Base.X,Site.Y-Base.Y,Site.Z-Base.Z);
        Key="saray_steering";
    }
    return true;
}
