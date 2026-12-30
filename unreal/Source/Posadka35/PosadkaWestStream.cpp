// №22. Штатный дорожный тик на время поездки уступает управление главе.
#include "PosadkaMode.h"
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaPassAudio.h"

void APosadkaMode::WestStream(bool Run)
{
    if (Run && IsValid(WestVan))
    {
        if (!bWestStream)
        {
            bWestStream=true;
            // Слоты потока, часы и повреждения сохраняются. Hide также
            // снимает коллизию и выключает фары оставшихся у ЦРБ машин.
            if (IsValid(PassAudio)) PassAudio->Silence();
            for (auto* Civil:Civilians) if (IsValid(Civil)) Civil->Hide();
            for (auto* Unit:Patrols) if (IsValid(Unit)) Unit->Hide();
        }
        Stream(WestVan->GetActorLocation(),false);
        return;
    }
    if (!bWestStream) return;
    bWestStream=false;
    if (!IsValid(Walker) && !IsValid(Car)) return;
    // Сперва вернуть улицу и опору, затем расставлять прежние экипажи.
    Stream(IsValid(Walker) ? Walker->GetActorLocation() : Car->GetActorLocation(),true);
    if (Error.IsEmpty() && IsValid(Car) && (!Walker || IsValid(Walker)))
        UpdateTraffic(0.f,false);
}
