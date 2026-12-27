// F8 переключает только Super Resolution. У всех поставщиков общий запасной режим TSR.
#include "PosadkaUpscale.h"

#include "HAL/IConsoleManager.h"
#include "UObject/Class.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

namespace PosadkaSR
{
constexpr const TCHAR* DLSS = TEXT("r.NGX.DLSS.Enable");
constexpr const TCHAR* FSR = TEXT("r.FidelityFX.FSR.Enabled");
constexpr const TCHAR* FSR3 = TEXT("r.FidelityFX.FSR3.Enabled");
constexpr const TCHAR* XeSS = TEXT("r.XeSS.Enabled");
constexpr const TCHAR* Percentage = TEXT("r.ScreenPercentage");
constexpr const TCHAR* Switches[] = {DLSS, FSR, FSR3, XeSS};

IConsoleVariable* Find(const TCHAR* Name)
{
    IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
    // Значение из ini само по себе не доказывает наличие зарегистрированного плагина.
    if (!V || V->TestFlags(ECVF_CreatedFromIni) || V->TestFlags(ECVF_Unregistered)) return nullptr;
    return V;
}

bool Set(const TCHAR* Name, int32 Value)
{
    IConsoleVariable* V = Find(Name);
    if (!V) return false;
    if (V->GetInt() == Value) return true;
    if (V->TestFlags(ECVF_ReadOnly) || (V->GetFlags() & ECVF_SetByMask) >= ECVF_SetByConsole) return false;
    V->SetWithCurrentPriority(Value, NAME_None);
    return V->GetInt() == Value;
}

bool SetPercentage(float Value)
{
    IConsoleVariable* V = Find(Percentage);
    if (!V) return false;
    if (FMath::IsNearlyEqual(V->GetFloat(), Value, 0.01f)) return true;
    if (V->TestFlags(ECVF_ReadOnly) || (V->GetFlags() & ECVF_SetByMask) >= ECVF_SetByConsole) return false;
    V->SetWithCurrentPriority(Value, NAME_None);
    return FMath::IsNearlyEqual(V->GetFloat(), Value, 0.01f);
}

bool Exclusive(const TCHAR* Selected)
{
    for (const TCHAR* Name : Switches)
    {
        IConsoleVariable* V = Find(Name);
        if ((V && V->GetInt() != 0) != (Name == Selected)) return false;
    }
    return true;
}

bool RestoreTSR(float OriginalPercentage)
{
    for (const TCHAR* Name : Switches)
    {
        if (Find(Name)) Set(Name, 0);
    }
    IConsoleManager::Get().CallAllConsoleVariableSinks();
    if (!Exclusive(nullptr)) return false;
    const bool bAA = Set(TEXT("r.AntiAliasingMethod"), 4);
    const bool bTemporal = Set(TEXT("r.TemporalAA.Upsampling"), 1);
    const bool bUpscaler = Set(TEXT("r.TemporalAA.Upscaler"), 1);
    const bool bSize = SetPercentage(OriginalPercentage);
    IConsoleManager::Get().CallAllConsoleVariableSinks();
    return bAA && bTemporal && bUpscaler && bSize && Exclusive(nullptr);
}

bool SupportsDLSS()
{
    IConsoleVariable* NGX = Find(TEXT("r.NGX.Enable"));
    IConsoleVariable* RR = Find(TEXT("r.NGX.DLSS.DenoiserMode"));
    if (!Find(DLSS) || !NGX || !NGX->GetInt() || (RR && RR->GetInt())) return false;

    // Официальный UDLSSLibrary::IsDLSSSupported(). Не линкуемся с DLSSBlueprint,
    // проверяем сигнатуру загруженной версии перед вызовом через отражение UE.
    UClass* Library = FindObject<UClass>(nullptr, TEXT("/Script/DLSSBlueprint.DLSSLibrary"));
    if (!Library) return false;
    UFunction* Query = Library->FindFunctionByName(TEXT("IsDLSSSupported"));
    if (!Query || !Query->HasAllFunctionFlags(FUNC_Static | FUNC_Native) || Query->NumParms != 1 ||
        Query->ParmsSize != sizeof(bool) || !CastField<FBoolProperty>(Query->GetReturnProperty())) return false;
    bool bSupported = false;
    Library->GetDefaultObject()->ProcessEvent(Query, &bSupported);
    return bSupported;
}

const TCHAR* Available(int32 Index)
{
    if (Index == 1) return SupportsDLSS() ? DLSS : nullptr;
    if (Index == 2)
    {
        if (Find(FSR) && Find(TEXT("r.FidelityFX.FSR.QualityMode"))) return FSR;
        if (Find(FSR3) && Find(TEXT("r.FidelityFX.FSR3.QualityMode"))) return FSR3;
    }
    if (Index == 3)
    {
        IConsoleVariable* Supported = Find(TEXT("r.XeSS.Supported"));
        if (Find(XeSS) && Find(TEXT("r.XeSS.Quality")) && Supported && Supported->GetInt() == 1) return XeSS;
    }
    return nullptr;
}

bool Request(const TCHAR* Name)
{
    if (!Exclusive(nullptr)) return false;
    // Для DLSS в UE 5.6 режим качества задаёт доля внутреннего разрешения.
    // FSR и XeSS имеют разные номера пресетов для того же масштаба 1,5.
    if (Name == FSR && !Set(TEXT("r.FidelityFX.FSR.QualityMode"), 1)) return false;
    if (Name == FSR3 && !Set(TEXT("r.FidelityFX.FSR3.QualityMode"), 1)) return false;
    if (Name == XeSS && !Set(TEXT("r.XeSS.Quality"), 4)) return false;
    IConsoleManager::Get().CallAllConsoleVariableSinks();
    float Scale = 100.0f / 1.5f;
    if (Name == XeSS)
    {
        if (IConsoleVariable* Optimal = Find(TEXT("r.XeSS.OptimalScreenPercentage")))
        {
            const float Value = Optimal->GetFloat();
            if (Value >= 30.0f && Value <= 100.0f) Scale = Value;
        }
    }
    if (!SetPercentage(Scale) || !Exclusive(nullptr) || !Set(Name, 1)) return false;
    IConsoleManager::Get().CallAllConsoleVariableSinks();
    return Exclusive(Name);
}
}

void FPosadkaUpscale::Init()
{
    if (!bInitialized)
    {
        if (IConsoleVariable* V = PosadkaSR::Find(PosadkaSR::Percentage))
            OriginalPercentage = V->GetFloat();
        bInitialized = true;
    }
    Cursor = 0;
    Message = PosadkaSR::RestoreTSR(OriginalPercentage) ? TEXT("TSR") : TEXT("Не удалось восстановить TSR");
}

void FPosadkaUpscale::Cycle()
{
    if (!bInitialized) Init();
    const int32 Previous = Cursor;
    if (!PosadkaSR::RestoreTSR(OriginalPercentage))
    {
        Message = TEXT("Переключение заблокировано настройками рендера");
        return;
    }

    // При отказе оставляем курсор у проблемного режима, чтобы F8 позволяла перейти дальше.
    for (++Cursor; Cursor <= 3; ++Cursor)
    {
        const TCHAR* Name = PosadkaSR::Available(Cursor);
        if (!Name) continue;
        if (!PosadkaSR::Request(Name))
        {
            Message = PosadkaSR::RestoreTSR(OriginalPercentage)
                ? TEXT("TSR (плагин отклонил режим)") : TEXT("Ошибка возврата к TSR");
            return;
        }
        if (Cursor == 1) Message = TEXT("Запрошен NVIDIA DLSS SR");
        if (Cursor == 2) Message = TEXT("Запрошен AMD FSR");
        if (Cursor == 3) Message = TEXT("Запрошен Intel XeSS SR");
        return;
    }
    Cursor = 0;
    Message = Previous ? TEXT("TSR") : TEXT("TSR (нет доступных плагинов)");
}

FString FPosadkaUpscale::Status() const
{
    return bInitialized ? Message : FString(TEXT("TSR"));
}
