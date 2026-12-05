#include "RevoVehicleBase.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "../Character/RevoCharacter.h"

ARevoVehicleBase::ARevoVehicleBase() { PrimaryActorTick.bCanEverTick = true; bReplicates = true; SetReplicateMovement(true); }
void ARevoVehicleBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const {
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ARevoVehicleBase, Health); DOREPLIFETIME(ARevoVehicleBase, Fuel);
    DOREPLIFETIME(ARevoVehicleBase, bIsDestroyed); DOREPLIFETIME(ARevoVehicleBase, SeatOccupants);
}
void ARevoVehicleBase::Tick(float Dt) {
    Super::Tick(Dt); if (HasAuthority() && !bIsDestroyed && SeatOccupants.Num() > 0 && GetVelocity().Size() > 50.f) Fuel = FMath::Max(0.f, Fuel - Dt * 0.45f);
}
bool ARevoVehicleBase::ServerEnterVehicle(ARevoCharacter* C) {
    if (!HasAuthority() || !C || bIsDestroyed || SeatOccupants.Num() >= MaxSeats) return false;
    SeatOccupants.Add(C); C->SetActorEnableCollision(false); C->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    if (SeatOccupants.Num() == 1 && C->GetController()) C->GetController()->Possess(this);
    return true;
}
void ARevoVehicleBase::ServerExitVehicle(ARevoCharacter* C) {
    if (!HasAuthority() || !C) return;
    const int32 Idx = SeatOccupants.IndexOfByKey(C); if (Idx == INDEX_NONE) return;
    SeatOccupants.RemoveAt(Idx); C->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    C->SetActorLocation(GetActorLocation() + GetActorRightVector() * 220.f + FVector(0,0,50)); C->SetActorEnableCollision(true);
    if (Idx == 0 && GetController()) GetController()->Possess(C);
}
float ARevoVehicleBase::TakeDamage(float Dmg, FDamageEvent const&, AController* Inst, AActor*) {
    if (!HasAuthority() || bIsDestroyed) return 0.f;
    if ((Health = FMath::Max(0.f, Health - Dmg)) <= 0.f) {
        bIsDestroyed = true;
        UGameplayStatics::ApplyRadialDamage(GetWorld(), 160.f, GetActorLocation(), 650.f, UDamageType::StaticClass(), {}, this, Inst);
        MulticastExplodeVehicle();
    }
    return Dmg;
}
void ARevoVehicleBase::MulticastExplodeVehicle_Implementation() {}
