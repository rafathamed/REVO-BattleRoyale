#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RevoSafeZone.generated.h"

USTRUCT(BlueprintType)
struct FRevoZonePhase {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) float WaitTimeSeconds = 90.0f;
    UPROPERTY(EditAnywhere) float ShrinkTimeSeconds = 70.0f;
    UPROPERTY(EditAnywhere) float TargetRadiusCm = 50000.0f;
    UPROPERTY(EditAnywhere) float DamagePerSecond = 2.0f;
};

UCLASS()
class REVOBR_API ARevoSafeZone : public AActor {
    GENERATED_BODY()
public:
    ARevoSafeZone();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UFUNCTION(BlueprintCallable) void StartZoneCycle(FVector MapCenter, float InitialRadiusCm);

    UPROPERTY(Replicated, BlueprintReadOnly) FVector CurrentCenter = FVector::ZeroVector;
    UPROPERTY(Replicated, BlueprintReadOnly) float CurrentRadiusCm = 110000.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) FVector NextSafeCenter = FVector::ZeroVector;
    UPROPERTY(Replicated, BlueprintReadOnly) float NextSafeRadiusCm = 65000.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 CurrentPhaseIndex = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) float PhaseTimeRemaining = 0.0f;
    UPROPERTY(EditDefaultsOnly) TArray<FRevoZonePhase> Phases;
private:
    bool bIsShrinking = false; FVector ShrinkStartCenter; float ShrinkStartRadius = 0; float ShrinkElapsed = 0;
    FTimerHandle DamageTickHandle;
    void BeginNextPhase(); void ApplyZoneDamage();
};
