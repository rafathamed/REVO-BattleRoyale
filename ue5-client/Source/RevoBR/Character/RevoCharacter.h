#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RevoCharacter.generated.h"

class USpringArmComponent; class UCameraComponent; class ARevoWeaponBase;

UENUM(BlueprintType)
enum class ERevoStance : uint8 { Standing, Crouching, Prone, Freefalling, Parachuting, KnockedDown, Dead };

UCLASS()
class REVOBR_API ARevoCharacter : public ACharacter {
    GENERATED_BODY()
public:
    ARevoCharacter();
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable) void MoveInput(float ForwardAxis, float RightAxis);
    UFUNCTION(BlueprintCallable) void LookInput(float YawDelta, float PitchDelta, bool bFromGyroscope = false);
    UFUNCTION(BlueprintCallable) void SetSprinting(bool bEnable);
    UFUNCTION(BlueprintCallable) void ToggleCrouchStance();
    UFUNCTION(BlueprintCallable) void ToggleProneStance();
    UFUNCTION(BlueprintCallable) void TryVaultOrClimb();
    UFUNCTION(BlueprintCallable) void DeployParachute();
    UFUNCTION(BlueprintCallable) void TogglePerspectiveTPP_FPP();
    UFUNCTION(BlueprintCallable) void StartHealing(float HealAmount, float Duration);
    UFUNCTION(BlueprintCallable) void StartReviveTeammate(ARevoCharacter* Downed);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) USpringArmComponent* CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) UCameraComponent* FollowCamera;
    UPROPERTY(Replicated, BlueprintReadOnly) float Health = 100.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) float MaxHealth = 100.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 ArmorLevel = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) float ArmorDurability = 0.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 HelmetLevel = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) float HelmetDurability = 0.0f;
    UPROPERTY(ReplicatedUsing=OnRep_Stance, BlueprintReadOnly) ERevoStance CurrentStance = ERevoStance::Standing;
    UPROPERTY(Replicated, BlueprintReadOnly) ARevoWeaponBase* EquippedWeapon = nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float GyroSensitivity = 1.0f;

protected:
    bool bIsFirstPerson = false; bool bIsSprinting = false;
    UFUNCTION() void OnRep_Stance();
    UFUNCTION(Server, Reliable) void ServerSetStance(ERevoStance NewStance);
    UFUNCTION(Server, Reliable) void ServerSetSprinting(bool bEnable);
    UFUNCTION(Server, Reliable) void ServerPerformVault(FVector_NetQuantize TargetLoc);
    UFUNCTION(Server, Reliable) void ServerStartHealing(float HealAmount, float Duration);
    UFUNCTION(Server, Reliable) void ServerReviveTeammate(ARevoCharacter* Downed);
    void UpdateSpeed();
    void ServerAntiCheatMovementCheck(float DeltaTime);
private:
    FTimerHandle ActionTimer;
    FVector LastValidLoc = FVector::ZeroVector;
    int32 SpeedStrikes = 0;
};
