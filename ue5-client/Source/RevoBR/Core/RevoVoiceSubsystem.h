#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RevoVoiceSubsystem.generated.h"

UENUM(BlueprintType)
enum class ERevoVoiceChannel : uint8 { GlobalLobby, Room, Team, Proximity, PrivateDirect };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRevoSpeakerChanged, const FString&, PlayerId, bool, bIsSpeaking);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRevoVoiceStateChanged, const FString&, ActiveChannelId);

UCLASS()
class REVOBR_API URevoVoiceSubsystem : public UGameInstanceSubsystem {
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) void RequestMicrophonePermissionAndAutoConnect(const FString& LiveKitUrl, const FString& AccessToken, const FString& ChannelId);
    UFUNCTION(BlueprintCallable) void SwitchVoiceChannel(ERevoVoiceChannel ChannelType, const FString& NewChannelId, const FString& NewAccessToken);
    UFUNCTION(BlueprintCallable) void SetMicrophoneEnabled(bool bEnabled);
    UFUNCTION(BlueprintCallable) void SetPlayerMuted(const FString& TargetPlayerId, bool bMuted);
    UFUNCTION(BlueprintCallable) void SetPlayerVolume(const FString& TargetPlayerId, float Volume01);
    UFUNCTION(BlueprintCallable) void UpdateSpatialProximityAudio(const FVector& ListenerLocation, const TMap<FString, FVector>& RemoteLocations, float MaxDistCm = 2500.0f);

    UPROPERTY(BlueprintAssignable) FOnRevoSpeakerChanged OnSpeakerActivityChanged;
    UPROPERTY(BlueprintAssignable) FOnRevoVoiceStateChanged OnVoiceChannelConnected;
    UPROPERTY(BlueprintReadOnly) bool bAutoConnectGlobalVoice = true;
    UPROPERTY(BlueprintReadOnly) bool bIsMicEnabled = true;
    UPROPERTY(BlueprintReadOnly) ERevoVoiceChannel CurrentChannelType = ERevoVoiceChannel::GlobalLobby;
    UPROPERTY(BlueprintReadOnly) FString CurrentChannelId;

private:
    FString CachedUrl;
    TSet<FString> MutedPlayers;
    TMap<FString, float> Volumes;
    void ConnectWebRTCInternal(const FString& Url, const FString& Token, const FString& ChannelId);
};
