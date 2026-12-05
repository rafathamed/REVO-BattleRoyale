#include "RevoCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/DamageEvents.h"
#include "../Core/RevoGameMode.h"

ARevoCharacter::ARevoCharacter() {
    PrimaryActorTick.bCanEverTick = true; bReplicates = true; SetReplicateMovement(true);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->MaxWalkSpeed = 420.0f;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 260.0f; CameraBoom->SocketOffset = FVector(0, 55, 65);
    CameraBoom->bUsePawnControlRotation = true;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

void ARevoCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARevoCharacter, Health); DOREPLIFETIME(ARevoCharacter, MaxHealth);
    DOREPLIFETIME(ARevoCharacter, ArmorLevel); DOREPLIFETIME(ARevoCharacter, ArmorDurability);
    DOREPLIFETIME(ARevoCharacter, HelmetLevel); DOREPLIFETIME(ARevoCharacter, HelmetDurability);
    DOREPLIFETIME(ARevoCharacter, CurrentStance); DOREPLIFETIME(ARevoCharacter, EquippedWeapon);
}

void ARevoCharacter::Tick(float Dt) {
    Super::Tick(Dt);
    if (HasAuthority()) {
        ServerAntiCheatMovementCheck(Dt);
        if (CurrentStance == ERevoStance::Parachuting && GetCharacterMovement()->IsMovingOnGround()) ServerSetStance(ERevoStance::Standing);
    }
}

void ARevoCharacter::MoveInput(float F, float R) {
    if (!Controller || CurrentStance == ERevoStance::Dead) return;
    const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), F);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), R);
}
void ARevoCharacter::LookInput(float Y, float P, bool bGyro) {
    const float S = bGyro ? GyroSensitivity : 1.0f;
    AddControllerYawInput(Y * S); AddControllerPitchInput(P * S);
}
void ARevoCharacter::SetSprinting(bool bE) { bIsSprinting = bE; ServerSetSprinting(bE); }
void ARevoCharacter::ServerSetSprinting_Implementation(bool bE) { bIsSprinting = bE && CurrentStance == ERevoStance::Standing; UpdateSpeed(); }
void ARevoCharacter::ToggleCrouchStance() { ServerSetStance(CurrentStance == ERevoStance::Crouching ? ERevoStance::Standing : ERevoStance::Crouching); }
void ARevoCharacter::ToggleProneStance() { ServerSetStance(CurrentStance == ERevoStance::Prone ? ERevoStance::Standing : ERevoStance::Prone); }
void ARevoCharacter::DeployParachute() { if (CurrentStance == ERevoStance::Freefalling) ServerSetStance(ERevoStance::Parachuting); }
void ARevoCharacter::TogglePerspectiveTPP_FPP() {
    bIsFirstPerson = !bIsFirstPerson;
    CameraBoom->TargetArmLength = bIsFirstPerson ? 0.0f : 260.0f;
    CameraBoom->SocketOffset = bIsFirstPerson ? FVector(12, 0, 68) : FVector(0, 55, 65);
}

void ARevoCharacter::TryVaultOrClimb() {
    const FVector S = GetActorLocation() + FVector(0, 0, 40), E = S + GetActorForwardVector() * 110.0f;
    FHitResult Wall, Ledge; FCollisionQueryParams Q; Q.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Wall, S, E, ECC_Visibility, Q)) {
        const FVector TopS = Wall.ImpactPoint + GetActorForwardVector() * 45.0f + FVector(0, 0, 160);
        if (GetWorld()->LineTraceSingleByChannel(Ledge, TopS, TopS - FVector(0, 0, 190), ECC_Visibility, Q)) ServerPerformVault(Ledge.ImpactPoint + FVector(0, 0, 92));
    }
}
void ARevoCharacter::ServerPerformVault_Implementation(FVector_NetQuantize Target) {
    if (FVector::Dist(GetActorLocation(), Target) <= 260.0f) SetActorLocation(Target, true);
}
void ARevoCharacter::ServerSetStance_Implementation(ERevoStance S) { CurrentStance = S; OnRep_Stance(); }
void ARevoCharacter::OnRep_Stance() {
    UpdateSpeed();
    if (CurrentStance == ERevoStance::Standing) { GetCapsuleComponent()->SetCapsuleHalfHeight(88); GetCharacterMovement()->GravityScale = 1.0f; }
    else if (CurrentStance == ERevoStance::Crouching) GetCapsuleComponent()->SetCapsuleHalfHeight(58);
    else if (CurrentStance == ERevoStance::Prone || CurrentStance == ERevoStance::KnockedDown) GetCapsuleComponent()->SetCapsuleHalfHeight(34);
    else if (CurrentStance == ERevoStance::Parachuting) GetCharacterMovement()->GravityScale = 0.14f;
}
void ARevoCharacter::UpdateSpeed() {
    auto* M = GetCharacterMovement(); if (!M) return;
    M->MaxWalkSpeed = CurrentStance == ERevoStance::Standing ? (bIsSprinting ? 620 : 420)
                    : CurrentStance == ERevoStance::Crouching ? 260
                    : CurrentStance == ERevoStance::Prone ? 125
                    : CurrentStance == ERevoStance::KnockedDown ? 85 : CurrentStance == ERevoStance::Dead ? 0 : 420;
}

float ARevoCharacter::TakeDamage(float Dmg, FDamageEvent const& Ev, AController* Inst, AActor* Causer) {
    if (!HasAuthority() || CurrentStance == ERevoStance::Dead) return 0.0f;
    bool bHead = Ev.IsOfType(FPointDamageEvent::ClassID) && static_cast<const FPointDamageEvent*>(&Ev)->HitInfo.BoneName == FName("head");
    auto Red = [](int32 L) { return L == 3 ? 0.55f : L == 2 ? 0.40f : L == 1 ? 0.30f : 0.0f; };
    float FinalDmg = Dmg;
    if (bHead && HelmetLevel > 0 && HelmetDurability > 0) { HelmetDurability = FMath::Max(0.f, HelmetDurability - Dmg); FinalDmg *= (1.f - Red(HelmetLevel)); if (HelmetDurability <= 0) HelmetLevel = 0; }
    else if (!bHead && ArmorLevel > 0 && ArmorDurability > 0) { ArmorDurability = FMath::Max(0.f, ArmorDurability - Dmg); FinalDmg *= (1.f - Red(ArmorLevel)); if (ArmorDurability <= 0) ArmorLevel = 0; }
    Health = FMath::Clamp(Health - FinalDmg, 0.0f, MaxHealth);
    if (Health <= 0.0f) {
        ServerSetStance(ERevoStance::Dead);
        if (auto* GM = GetWorld()->GetAuthGameMode<ARevoGameMode>()) GM->NotifyPlayerEliminated(GetController(), Inst);
    }
    return FinalDmg;
}

void ARevoCharacter::StartHealing(float Amt, float Dur) { ServerStartHealing(Amt, Dur); }
void ARevoCharacter::ServerStartHealing_Implementation(float Amt, float Dur) {
    GetWorldTimerManager().SetTimer(ActionTimer, [this, Amt]() { if (CurrentStance != ERevoStance::Dead) Health = FMath::Clamp(Health + Amt, 0.f, MaxHealth); }, FMath::Clamp(Dur, 1.f, 10.f), false);
}
void ARevoCharacter::StartReviveTeammate(ARevoCharacter* D) { ServerReviveTeammate(D); }
void ARevoCharacter::ServerReviveTeammate_Implementation(ARevoCharacter* D) {
    if (!D || D->CurrentStance != ERevoStance::KnockedDown || FVector::Dist(GetActorLocation(), D->GetActorLocation()) > 220.f) return;
    GetWorldTimerManager().SetTimer(ActionTimer, [D]() { if (IsValid(D) && D->CurrentStance == ERevoStance::KnockedDown) { D->Health = 35.f; D->ServerSetStance(ERevoStance::Standing); } }, 6.f, false);
}
void ARevoCharacter::ServerAntiCheatMovementCheck(float Dt) {
    if (Dt <= KINDA_SMALL_NUMBER || LastValidLoc.IsZero()) { LastValidLoc = GetActorLocation(); return; }
    const float MaxSpd = (CurrentStance == ERevoStance::Freefalling || CurrentStance == ERevoStance::Parachuting) ? 1600.f : 780.f;
    if (FVector::Dist2D(GetActorLocation(), LastValidLoc) > MaxSpd * Dt + 60.f) {
        if (++SpeedStrikes >= 5) { SetActorLocation(LastValidLoc); SpeedStrikes = 0; return; }
    } else SpeedStrikes = FMath::Max(0, SpeedStrikes - 1);
    LastValidLoc = GetActorLocation();
}
