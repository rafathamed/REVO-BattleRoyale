#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RevoWeaponBase.generated.h"

UCLASS()
class REVOBR_API ARevoWeaponBase : public AActor {
    GENERATED_BODY()
public:
    ARevoWeaponBase();
    UFUNCTION(BlueprintCallable) void RequestFire(FVector MuzzleLocation, FVector AimDirection);
protected:
    UPROPERTY(EditDefaultsOnly) float BaseDamage = 41.0f;
    UPROPERTY(EditDefaultsOnly) float FireRateInterval = 0.095f;
    UPROPERTY(EditDefaultsOnly) float MaxRangeCm = 45000.0f;
    UPROPERTY(Replicated) int32 CurrentAmmo = 30;
    float LastServerFireTime = 0.0f;
    UFUNCTION(Server, Reliable, WithValidation) void ServerFire(FVector_NetQuantize MuzzleLoc, FVector_NetQuantizeNormal AimDir);
    UFUNCTION(NetMulticast, Unreliable) void MulticastPlayFireFX(FVector_NetQuantize HitPoint, bool bHitSurface);
};
