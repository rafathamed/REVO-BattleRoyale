#pragma once
#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "RevoVehicleBase.generated.h"

class ARevoCharacter;
UENUM(BlueprintType) enum class ERevoVehicleType : uint8 { SUV, UtilityTruck, Motorcycle, MilitaryArmored };

UCLASS()
class REVOBR_API ARevoVehicleBase : public AWheeledVehiclePawn {
    GENERATED_BODY()
public:
    ARevoVehicleBase();
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual float TakeDamage(float Dmg, struct FDamageEvent const& Ev, AController* Inst, AActor* Causer) override;
    UFUNCTION(BlueprintCallable) bool ServerEnterVehicle(ARevoCharacter* C);
    UFUNCTION(BlueprintCallable) void ServerExitVehicle(ARevoCharacter* C);
    UPROPERTY(EditDefaultsOnly) ERevoVehicleType VehicleType = ERevoVehicleType::SUV;
    UPROPERTY(EditDefaultsOnly) int32 MaxSeats = 4;
    UPROPERTY(Replicated, BlueprintReadOnly) float Health = 1200.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) float Fuel = 100.0f;
    UPROPERTY(Replicated, BlueprintReadOnly) bool bIsDestroyed = false;
    UPROPERTY(Replicated, BlueprintReadOnly) TArray<ARevoCharacter*> SeatOccupants;
protected:
    UFUNCTION(NetMulticast, Reliable) void MulticastExplodeVehicle();
};
