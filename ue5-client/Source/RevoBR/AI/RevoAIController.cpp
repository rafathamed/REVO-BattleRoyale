#include "RevoAIController.h"
#include "Kismet/GameplayStatics.h"
#include "../Character/RevoCharacter.h"
#include "../Match/RevoSafeZone.h"
#include "../Weapons/RevoWeaponBase.h"

ARevoAIController::ARevoAIController() { PrimaryActorTick.bCanEverTick = true; bWantsPlayerState = true; }
void ARevoAIController::Tick(float Dt) { Super::Tick(Dt); if ((Timer += Dt) >= 0.45f) { Timer = 0.f; RunDecision(); } }
void ARevoAIController::RunDecision() {
    auto* Self = Cast<ARevoCharacter>(GetPawn());
    if (!Self || Self->CurrentStance == ERevoStance::Dead) return;
    TArray<AActor*> All; UGameplayStatics::GetAllActorsOfClass(GetWorld(), ARevoCharacter::StaticClass(), All);
    ARevoCharacter* Best = nullptr; float BestD = 4500.f;
    for (AActor* A : All) {
        auto* O = Cast<ARevoCharacter>(A);
        if (O && O != Self && O->CurrentStance != ERevoStance::Dead) {
            const float D = FVector::Dist(Self->GetActorLocation(), O->GetActorLocation());
            if (D < BestD && LineOfSightTo(O)) { BestD = D; Best = O; }
        }
    }
    if (Best) {
        SetFocus(Best);
        if (Self->EquippedWeapon) Self->EquippedWeapon->RequestFire(Self->GetActorLocation() + FVector(0,0,50), (Best->GetActorLocation() - Self->GetActorLocation()).GetSafeNormal());
        return;
    }
    ClearFocus(EAIFocusPriority::Gameplay);
    if (auto* Z = Cast<ARevoSafeZone>(UGameplayStatics::GetActorOfClass(GetWorld(), ARevoSafeZone::StaticClass()))) {
        if (FVector::Dist2D(Self->GetActorLocation(), Z->NextSafeCenter) > Z->NextSafeRadiusCm * 0.8f) MoveToLocation(Z->NextSafeCenter, 300.f);
    }
}
