#include "RevoSafeZone.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "../Character/RevoCharacter.h"

ARevoSafeZone::ARevoSafeZone() {
    PrimaryActorTick.bCanEverTick = true; bReplicates = true; bAlwaysRelevant = true;
    Phases = { {90,70,65000,1.5f}, {75,65,36000,3.f}, {60,55,18000,5.5f}, {45,45,8500,9.f}, {35,35,3000,14.f}, {25,30,0,22.f} };
}
void ARevoSafeZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const {
    Super::GetLifetimeReplicatedProps(Out);
    DOREPLIFETIME(ARevoSafeZone, CurrentCenter); DOREPLIFETIME(ARevoSafeZone, CurrentRadiusCm);
    DOREPLIFETIME(ARevoSafeZone, NextSafeCenter); DOREPLIFETIME(ARevoSafeZone, NextSafeRadiusCm);
    DOREPLIFETIME(ARevoSafeZone, CurrentPhaseIndex); DOREPLIFETIME(ARevoSafeZone, PhaseTimeRemaining);
}
void ARevoSafeZone::BeginPlay() { Super::BeginPlay(); if (HasAuthority()) GetWorldTimerManager().SetTimer(DamageTickHandle, this, &ARevoSafeZone::ApplyZoneDamage, 1.0f, true); }
void ARevoSafeZone::StartZoneCycle(FVector Center, float InitR) { if (!HasAuthority()) return; CurrentCenter = Center; CurrentRadiusCm = InitR; CurrentPhaseIndex = -1; BeginNextPhase(); }
void ARevoSafeZone::BeginNextPhase() {
    if (!Phases.IsValidIndex(++CurrentPhaseIndex)) return;
    NextSafeRadiusCm = Phases[CurrentPhaseIndex].TargetRadiusCm;
    const float MaxOff = FMath::Max(0.f, CurrentRadiusCm - NextSafeRadiusCm), Ang = FMath::FRandRange(0.f, 2*PI), Dist = FMath::FRandRange(0.f, MaxOff*0.75f);
    NextSafeCenter = CurrentCenter + FVector(FMath::Cos(Ang)*Dist, FMath::Sin(Ang)*Dist, 0);
    bIsShrinking = false; PhaseTimeRemaining = Phases[CurrentPhaseIndex].WaitTimeSeconds;
}
void ARevoSafeZone::Tick(float Dt) {
    Super::Tick(Dt); if (!HasAuthority() || !Phases.IsValidIndex(CurrentPhaseIndex)) return;
    PhaseTimeRemaining = FMath::Max(0.f, PhaseTimeRemaining - Dt);
    if (!bIsShrinking && PhaseTimeRemaining <= 0.f) {
        bIsShrinking = true; ShrinkStartCenter = CurrentCenter; ShrinkStartRadius = CurrentRadiusCm; ShrinkElapsed = 0; PhaseTimeRemaining = Phases[CurrentPhaseIndex].ShrinkTimeSeconds;
    } else if (bIsShrinking) {
        ShrinkElapsed += Dt;
        const float A = FMath::Clamp(ShrinkElapsed / FMath::Max(1.f, Phases[CurrentPhaseIndex].ShrinkTimeSeconds), 0.f, 1.f);
        CurrentCenter = FMath::Lerp(ShrinkStartCenter, NextSafeCenter, A); CurrentRadiusCm = FMath::Lerp(ShrinkStartRadius, NextSafeRadiusCm, A);
        if (A >= 1.f) BeginNextPhase();
    }
}
void ARevoSafeZone::ApplyZoneDamage() {
    if (!Phases.IsValidIndex(CurrentPhaseIndex)) return;
    TArray<AActor*> Chars; UGameplayStatics::GetAllActorsOfClass(GetWorld(), ARevoCharacter::StaticClass(), Chars);
    for (AActor* A : Chars) {
        auto* C = Cast<ARevoCharacter>(A);
        if (C && C->CurrentStance != ERevoStance::Dead && FVector::Dist2D(C->GetActorLocation(), CurrentCenter) > CurrentRadiusCm)
            UGameplayStatics::ApplyDamage(C, Phases[CurrentPhaseIndex].DamagePerSecond, nullptr, this, UDamageType::StaticClass());
    }
}
