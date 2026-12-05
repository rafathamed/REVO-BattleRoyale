#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RevoLocalProfileSave.generated.h"

UCLASS()
class REVOBR_API URevoLocalProfileSave : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY(VisibleAnywhere) FString DeviceIdentityId;
    UPROPERTY(VisibleAnywhere) FString DeviceSecret;
    UPROPERTY(VisibleAnywhere) FString CachedPlayerId;
    UPROPERTY(VisibleAnywhere) FString CachedPublicId;
    UPROPERTY(VisibleAnywhere) FString CachedUsername;
    UPROPERTY(VisibleAnywhere) bool bAutoJoinGlobalVoice = true;
    static const FString SaveSlotName;
    static URevoLocalProfileSave* LoadOrCreateLocalIdentity();
    void SaveToDisk();
};
