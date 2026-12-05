#include "RevoDropPlane.h"
#include "../Character/RevoCharacter.h"

ARevoDropPlane::ARevoDropPlane() { PrimaryActorTick.bCanEverTick = true; bReplicates = true; bAlwaysRelevant = true; SetReplicateMovement(true); }
void ARevoDropPlane::InitializeFlightPath(FVector S, FVector E, float Spd) { SetActorLocation(S); FlightEnd = E; FlightDir = (E - S).GetSafeNormal(); SetActorRotation(FlightDir.Rotation()); FlightSpeed = Spd; bActive = true; }
void ARevoDropPlane::BoardCharacter(ARevoCharacter* C) {
    if (!HasAuthority() || !C) return;
    Passengers.AddUnique(C); C->SetActorHiddenInGame(true); C->SetActorEnableCollision(false);
    C->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
}
void ARevoDropPlane::EjectCharacter(ARevoCharacter* C) {
    if (!HasAuthority() || !C) return;
    Passengers.Remove(C); C->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    C->SetActorLocation(GetActorLocation() - FVector(0, 0, 250)); C->SetActorHiddenInGame(false); C->SetActorEnableCollision(true);
    C->CurrentStance = ERevoStance::Freefalling;
}
void ARevoDropPlane::Tick(float Dt) {
    Super::Tick(Dt); if (!HasAuthority() || !bActive) return;
    const FVector Next = GetActorLocation() + FlightDir * FlightSpeed * Dt; SetActorLocation(Next);
    if (FVector::Dist2D(Next, FlightEnd) < 2500.f) {
        auto Rem = Passengers; for (auto& W : Rem) if (auto* C = W.Get()) EjectCharacter(C);
        bActive = false; SetLifeSpan(5.f);
    }
}
