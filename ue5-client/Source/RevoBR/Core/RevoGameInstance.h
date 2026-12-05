#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "IWebSocket.h"
#include "RevoTypes.h"
#include "RevoGameInstance.generated.h"

UENUM(BlueprintType)
enum class ERevoGraphicsPreset : uint8 { Low, Medium, High, Ultra };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOnlinePlayersLoaded, const TArray<FRevoOnlinePlayerInfo>&, Players);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRoomInviteReceived, const FString&, RoomId, const FString&, RoomName, const FString&, InviterName);

UCLASS(Config=Game)
class REVOBR_API URevoGameInstance : public UGameInstance {
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;

    UFUNCTION(BlueprintPure) ERevoPlatform GetCurrentPlatform() const;
    UFUNCTION(BlueprintCallable) void AutoBootAndConnectDirect();
    UFUNCTION(BlueprintCallable) void FetchOnlinePlayers(int32 Page = 1, const FString& SearchQuery = TEXT(""), const FString& CountryCode = TEXT(""));
    UFUNCTION(BlueprintCallable) void CreateRoom(const FString& RoomName, const FString& Mode, const FString& MapId, bool bIsPrivate, const FString& Password, bool bFillBots);
    UFUNCTION(BlueprintCallable) void InvitePlayerToRoom(const FString& RoomId, const FString& TargetPlayerId);
    UFUNCTION(BlueprintCallable) void StartRoomMatch(const FString& RoomId);
    UFUNCTION(BlueprintCallable) void ApplyGraphicsAndFPS(ERevoGraphicsPreset Preset, int32 TargetFPS);
    UFUNCTION(BlueprintCallable) void TravelToDedicatedServer(const FString& ServerIp, int32 Port, const FString& MatchId, const FString& MapId);

    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite) FString PublicServerUrl = TEXT("https://api.revo-game.example.com");
    UPROPERTY(BlueprintAssignable) FOnOnlinePlayersLoaded OnOnlinePlayersLoaded;
    UPROPERTY(BlueprintAssignable) FOnRoomInviteReceived OnRoomInviteReceived;
    UPROPERTY(BlueprintReadOnly) TArray<FRevoOnlinePlayerInfo> LiveOnlinePlayers;
    UPROPERTY(BlueprintReadOnly) FString AuthToken;
    UPROPERTY(BlueprintReadOnly) FString LocalPlayerId;
    UPROPERTY(BlueprintReadOnly) FString LocalUsername;

private:
    UPROPERTY() class URevoLocalProfileSave* LocalProfile = nullptr;
    TSharedPtr<IWebSocket> RealtimeSocket;
    FTimerHandle ReconnectTimerHandle;
    void ConnectRealtimeGateway();
    void HandleRealtimeMessage(const FString& RawMessage);
    void ScheduleAutoReconnect();
    FString PlatformToApiString(ERevoPlatform Platform) const;
};
