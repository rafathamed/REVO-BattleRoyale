#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RevoPlayerState.generated.h"

UCLASS()
class REVOBR_API ARevoPlayerState : public APlayerState {
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated, BlueprintReadOnly) FString BackendPlayerId;
    UPROPERTY(Replicated, BlueprintReadOnly) FString PlatformName = TEXT("WINDOWS");
    UPROPERTY(Replicated, BlueprintReadOnly) int32 TeamId = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 Kills = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 DamageDealt = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) int32 Placement = 0;
    UPROPERTY(Replicated, BlueprintReadOnly) bool bIsAIBot = false;
    UPROPERTY(BlueprintReadOnly) float JoinTimestamp = 0.0f;
};
