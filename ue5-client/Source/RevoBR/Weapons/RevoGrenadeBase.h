#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RevoGrenadeBase.generated.h"

class UProjectileMovementComponent; class USphereComponent;
UENUM(BlueprintType) enum class ERevoGrenadeType : uint8 { Frag, Smoke, Flashbang };

UCLASS()
class REVOBR_API ARevoGrenadeBase : public AActor {
    GENERATED_BODY()
public:
    ARevoGrenadeBase();
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) USphereComponent* CollisionSphere;
    UPROPERTY(VisibleAnywhere) UProjectileMovementComponent* ProjectileMove;
    UPROPERTY(EditDefaultsOnly) ERevoGrenadeType GrenadeType = ERevoGrenadeType::Frag;
    UPROPERTY(EditDefaultsOnly) float FuseSeconds = 4.0f;
    UPROPERTY(EditDefaultsOnly) float BlastRadiusCm = 700.0f;
    UPROPERTY(EditDefaultsOnly) float MaxDamage = 135.0f;
protected:
    void Detonate();
    UFUNCTION(NetMulticast, Reliable) void MulticastPlayDetonationFX(FVector_NetQuantize Loc, ERevoGrenadeType Type);
private:
    FTimerHandle FuseTimer;
};
