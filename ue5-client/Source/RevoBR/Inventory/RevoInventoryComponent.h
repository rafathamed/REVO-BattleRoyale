#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RevoInventoryComponent.generated.h"

UENUM(BlueprintType)
enum class ERevoItemType : uint8 { AssaultRifle, SMG, SniperRifle, Shotgun, Pistol, Melee, Grenade, Ammo, MedItem, ScopeAttachment, MuzzleAttachment, GripAttachment, MagAttachment, StockAttachment, ArmorVest, Helmet, Backpack };

USTRUCT(BlueprintType)
struct FRevoInventoryItem {
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemId;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) ERevoItemType Type = ERevoItemType::Ammo;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Quantity = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float WeightPerUnit = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 TierLevel = 1;
};

UCLASS(ClassGroup=(REVO), meta=(BlueprintSpawnableComponent))
class REVOBR_API URevoInventoryComponent : public UActorComponent {
    GENERATED_BODY()
public:
    URevoInventoryComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UFUNCTION(BlueprintCallable) bool ServerTryAddItem(const FRevoInventoryItem& NewItem);
    UFUNCTION(BlueprintCallable) bool ServerConsumeItem(FName ItemId, int32 Amount);
    UFUNCTION(BlueprintPure) float GetCurrentWeight() const;
    UFUNCTION(BlueprintPure) float GetMaxCapacity() const;
    UPROPERTY(Replicated, BlueprintReadOnly) TArray<FRevoInventoryItem> Items;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 BackpackLevel = 0;
};
