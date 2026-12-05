#include "RevoVoiceSubsystem.h"
#include "RevoPlatformVoiceBridge.h"

void URevoVoiceSubsystem::RequestMicrophonePermissionAndAutoConnect(const FString& LiveKitUrl, const FString& AccessToken, const FString& ChannelId) {
    CachedUrl = LiveKitUrl;
    FRevoPlatformVoiceBridge::RequestMicrophonePermission([this, LiveKitUrl, AccessToken, ChannelId](bool bGranted) {
        if (bGranted && bAutoConnectGlobalVoice) {
            CurrentChannelType = ERevoVoiceChannel::GlobalLobby;
            ConnectWebRTCInternal(LiveKitUrl, AccessToken, ChannelId);
        }
    });
}
void URevoVoiceSubsystem::SwitchVoiceChannel(ERevoVoiceChannel ChannelType, const FString& NewChannelId, const FString& NewAccessToken) {
    CurrentChannelType = ChannelType;
    ConnectWebRTCInternal(CachedUrl, NewAccessToken, NewChannelId);
}
void URevoVoiceSubsystem::ConnectWebRTCInternal(const FString& Url, const FString& Token, const FString& ChannelId) {
    CurrentChannelId = ChannelId;
    UE_LOG(LogTemp, Log, TEXT("[REVO Voice] Connected %s -> %s"), *Url, *ChannelId);
    OnVoiceChannelConnected.Broadcast(ChannelId);
}
void URevoVoiceSubsystem::SetMicrophoneEnabled(bool bEnabled) { bIsMicEnabled = bEnabled; }
void URevoVoiceSubsystem::SetPlayerMuted(const FString& Id, bool bMuted) { if (bMuted) MutedPlayers.Add(Id); else MutedPlayers.Remove(Id); }
void URevoVoiceSubsystem::SetPlayerVolume(const FString& Id, float V) { Volumes.Add(Id, FMath::Clamp(V, 0.0f, 1.5f)); }
void URevoVoiceSubsystem::UpdateSpatialProximityAudio(const FVector& ListenerLoc, const TMap<FString, FVector>& RemoteLocs, float MaxDistCm) {
    if (CurrentChannelType != ERevoVoiceChannel::Proximity) return;
    for (const auto& Pair : RemoteLocs) {
        if (MutedPlayers.Contains(Pair.Key)) continue;
        const float Atten = FMath::Clamp(1.0f - (FVector::Dist(ListenerLoc, Pair.Value) / MaxDistCm), 0.0f, 1.0f);
        const float Gain = Volumes.Contains(Pair.Key) ? Volumes[Pair.Key] : 1.0f;
        (void)(Atten * Gain);
    }
}
