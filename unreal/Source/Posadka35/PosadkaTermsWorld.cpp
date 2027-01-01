// Отбойник остаётся на месте с первого плана побега. Капитан появляется
// на склейке у машины ДПС. Оба друга продолжают с последнего шага из фургона.
#include "PosadkaMode.h"
#include "PosadkaHero.h"
#include "PosadkaTermsStage.h"
#include "PosadkaTermsProps.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartTermsWorld()
{
    if (!Motel.Terms.Active() || !IsValid(StarletRoom) || !IsValid(TermsCaptain) ||
        !TermsCaptain->HasCaptain() || TermsProps.Num()!=1) return false;
    auto* Root=StarletRoom->GetRootComponent();
    if (!IsValid(Root)) return false;
    TermsCaptain->SetVisibility(true,true);
    TermsProps.Add(PosadkaStory::MakeProp(Root,PosadkaTerms::Props::Pistol(),nullptr));
    return UpdateClashWorld();
}

bool APosadkaMode::UpdateTermsWorld()
{
    const auto& Q=Motel.Terms;
    if (!IsValid(TermsCaptain) || !TermsCaptain->IsRegistered() || !TermsCaptain->HasCaptain() ||
        TermsProps.Num()!=2 || !IsValid(TermsProps[1]) || !TermsProps[1]->IsRegistered()) return false;
    const auto G=PosadkaTerms::Grip(Q);
    TermsProps[1]->SetRelativeLocationAndRotation(FVector(G.X,G.Y,G.Z),FRotator(PosadkaTerms::Tilt(Q),G.Yaw,0.));
    TermsProps[1]->SetVisibility(Q.Clock>=4.74);
    for (int I=0;I<3;++I)
    {
        auto* Actor=I==2 ? TermsCaptain:I==1 ? StarletFriend:StarletPatient;
        const auto P=PosadkaTerms::Where(Q,I);
        const auto At=StarletRoom->GetActorTransform().TransformPosition(FVector(P.X,P.Y,P.Z));
        Actor->SetWorldLocationAndRotation(At,FRotator(0.,PosadkaClash::Road::Yaw+P.Yaw,0.));
        Actor->StarletTake(Motel);
    }
    return true;
}

void APosadkaMode::ReleaseTerms()
{
    TermsProps.Reset();
    TermsCaptain=nullptr;
    VoiceTail={};
}
