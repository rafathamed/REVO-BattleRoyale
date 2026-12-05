#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../Inventory/RevoInventoryComponent.h"
#include "RevoLootSpawner.generated.h"

USTRUCT(BlueprintType) struct FRevoLootEntry { GENERATED_BODY() UPROPERTY(EditAnywhere) FRevoInventoryItem Item; UPROPERTY(EditAnywhere) float Weight = 1.0f; };

UCLASS()
class REVOBR_API ARevoLootSpawner : public AActor {
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    UPROPERTY(EditAnywhere) TArray<FRevoLootEntry> LootPool;
    UPROPERTY(EditAnywhere) float SpawnProbability = 0.78f;
    UPROPERTY(EditAnywhere) TSubclassOf<AActor> PickupActorClass;
};
