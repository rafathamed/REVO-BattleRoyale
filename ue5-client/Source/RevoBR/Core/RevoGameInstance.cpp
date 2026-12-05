#include "RevoGameInstance.h"
#include "RevoLocalProfileSave.h"
#include "RevoVoiceSubsystem.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "WebSocketsModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/GameUserSettings.h"

void URevoGameInstance::Init() {
    Super::Init();
    FModuleManager::Get().LoadModuleChecked<FWebSocketsModule>(TEXT("WebSockets"));
    ApplyGraphicsAndFPS(GetCurrentPlatform() == ERevoPlatform::Windows ? ERevoGraphicsPreset::High : ERevoGraphicsPreset::Medium,
                        GetCurrentPlatform() == ERevoPlatform::Windows ? 120 : 60);
    AutoBootAndConnectDirect();
}

void URevoGameInstance::Shutdown() {
    if (RealtimeSocket.IsValid() && RealtimeSocket->IsConnected()) RealtimeSocket->Close();
    Super::Shutdown();
}

ERevoPlatform URevoGameInstance::GetCurrentPlatform() const {
#if PLATFORM_ANDROID
    return ERevoPlatform::Android;
#elif PLATFORM_IOS
    return ERevoPlatform::iOS;
#else
    return ERevoPlatform::Windows;
#endif
}

FString URevoGameInstance::PlatformToApiString(ERevoPlatform P) const {
    return P == ERevoPlatform::Android ? TEXT("ANDROID") : P == ERevoPlatform::iOS ? TEXT("IOS") : TEXT("WINDOWS");
}

void URevoGameInstance::AutoBootAndConnectDirect() {
    LocalProfile = URevoLocalProfileSave::LoadOrCreateLocalIdentity();
    auto Req = FHttpModule::Get().CreateRequest();
    Req->SetURL(PublicServerUrl + TEXT("/api/identity/auto-connect"));
    Req->SetVerb(TEXT("POST"));
    Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Req->SetContentAsString(FString::Printf(TEXT("{\"deviceIdentityId\":\"%s\",\"deviceSecret\":\"%s\",\"platform\":\"%s\"}"),
        *LocalProfile->DeviceIdentityId, *LocalProfile->DeviceSecret, *PlatformToApiString(GetCurrentPlatform())));

    Req->OnProcessRequestComplete().BindLambda([this](FHttpRequestPtr, FHttpResponsePtr Resp, bool bOk) {
        if (!bOk || !Resp.IsValid() || Resp->GetResponseCode() >= 300) { ScheduleAutoReconnect(); return; }
        TSharedPtr<FJsonObject> Json;
        if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Resp->GetContentAsString()), Json) && Json.IsValid()) {
            AuthToken = Json->GetStringField(TEXT("token"));
            auto PObj = Json->GetObjectField(TEXT("player"));
            LocalPlayerId = PObj->GetStringField(TEXT("id"));
            LocalUsername = PObj->GetStringField(TEXT("username"));
            LocalProfile->CachedPlayerId = LocalPlayerId;
            LocalProfile->CachedPublicId = PObj->GetStringField(TEXT("public_id"));
            LocalProfile->CachedUsername = LocalUsername;
            LocalProfile->SaveToDisk();
            ConnectRealtimeGateway();
        }
    });
    Req->ProcessRequest();
}

void URevoGameInstance::ConnectRealtimeGateway() {
    const FString WsBase = PublicServerUrl.Replace(TEXT("https://"), TEXT("wss://")).Replace(TEXT("http://"), TEXT("ws://"));
    RealtimeSocket = FWebSocketsModule::Get().CreateWebSocket(FString::Printf(TEXT("%s/socket.io/?EIO=4&transport=websocket&token=%s"), *WsBase, *AuthToken));
    RealtimeSocket->OnConnected().AddLambda([this]() { RealtimeSocket->Send(FString::Printf(TEXT("40{\"token\":\"%s\"}"), *AuthToken)); });
    RealtimeSocket->OnClosed().AddLambda([this](int32, const FString&, bool bClean) { if (!bClean) ScheduleAutoReconnect(); });
    RealtimeSocket->OnMessage().AddLambda([this](const FString& Msg) {
        if (Msg == TEXT("2")) { RealtimeSocket->Send(TEXT("3")); return; }
        HandleRealtimeMessage(Msg);
    });
    RealtimeSocket->Connect();
}

void URevoGameInstance::HandleRealtimeMessage(const FString& RawMessage) {
    if (!RawMessage.StartsWith(TEXT("42"))) return;
    TArray<TSharedPtr<FJsonValue>> Arr;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(RawMessage.RightChop(2)), Arr) || Arr.Num() < 2) return;
    const FString Event = Arr[0]->AsString();
    const auto Data = Arr[1]->AsObject();
    if (!Data.IsValid()) return;

    auto ParsePlayer = [](const TSharedPtr<FJsonObject>& Obj) {
        FRevoOnlinePlayerInfo Info;
        Info.PlayerId = Obj->GetStringField(TEXT("playerId"));
        Info.PublicId = Obj->GetStringField(TEXT("publicId"));
        Info.Username = Obj->GetStringField(TEXT("username"));
        Info.Level = Obj->GetIntegerField(TEXT("level"));
        Info.Status = Obj->GetStringField(TEXT("status"));
        const FString Plat = Obj->GetStringField(TEXT("platform"));
        Info.Platform = Plat == TEXT("ANDROID") ? ERevoPlatform::Android : Plat == TEXT("IOS") ? ERevoPlatform::iOS : ERevoPlatform::Windows;
        return Info;
    };

    if (Event == TEXT("revo:bootstrap")) {
        LiveOnlinePlayers.Empty();
        const TArray<TSharedPtr<FJsonValue>>* ListPtr = nullptr;
        if (Data->TryGetArrayField(TEXT("onlinePlayers"), ListPtr)) {
            for (const auto& V : *ListPtr) LiveOnlinePlayers.Add(ParsePlayer(V->AsObject()));
        }
        OnOnlinePlayersLoaded.Broadcast(LiveOnlinePlayers);
        const TSharedPtr<FJsonObject>* VoiceObj = nullptr;
        if (Data->TryGetObjectField(TEXT("voice"), VoiceObj) && VoiceObj->IsValid()) {
            if (auto* Voice = GetSubsystem<URevoVoiceSubsystem>()) {
                Voice->RequestMicrophonePermissionAndAutoConnect((*VoiceObj)->GetStringField(TEXT("url")), (*VoiceObj)->GetStringField(TEXT("token")), (*VoiceObj)->GetStringField(TEXT("channelId")));
            }
        }
    } else if (Event == TEXT("presence:player_joined")) {
        FRevoOnlinePlayerInfo Info = ParsePlayer(Data);
        LiveOnlinePlayers.RemoveAll([&](const FRevoOnlinePlayerInfo& P) { return P.PlayerId == Info.PlayerId; });
        LiveOnlinePlayers.Add(Info);
        OnOnlinePlayersLoaded.Broadcast(LiveOnlinePlayers);
    } else if (Event == TEXT("presence:player_left")) {
        const FString LeftId = Data->GetStringField(TEXT("playerId"));
        LiveOnlinePlayers.RemoveAll([&](const FRevoOnlinePlayerInfo& P) { return P.PlayerId == LeftId; });
        OnOnlinePlayersLoaded.Broadcast(LiveOnlinePlayers);
    } else if (Event == TEXT("room:invite_received")) {
        OnRoomInviteReceived.Broadcast(Data->GetStringField(TEXT("roomId")), Data->GetStringField(TEXT("name")), Data->GetObjectField(TEXT("inviter"))->GetStringField(TEXT("username")));
    } else if (Event == TEXT("match:allocated")) {
        TravelToDedicatedServer(Data->GetStringField(TEXT("ip")), Data->GetIntegerField(TEXT("port")), Data->GetStringField(TEXT("matchId")), Data->GetStringField(TEXT("mapId")));
    }
}

void URevoGameInstance::FetchOnlinePlayers(int32 Page, const FString& SearchQuery, const FString& CountryCode) {
    auto Req = FHttpModule::Get().CreateRequest();
    Req->SetURL(FString::Printf(TEXT("%s/api/online-players?page=%d&limit=30&search=%s&country=%s"), *PublicServerUrl, Page, *SearchQuery, *CountryCode));
    Req->SetVerb(TEXT("GET"));
    if (!AuthToken.IsEmpty()) Req->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + AuthToken);
    Req->OnProcessRequestComplete().BindLambda([this](FHttpRequestPtr, FHttpResponsePtr Resp, bool bOk) {
        if (!bOk || !Resp.IsValid() || Resp->GetResponseCode() != 200) return;
        TSharedPtr<FJsonObject> Root;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Resp->GetContentAsString()), Root)) return;
        const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
        if (Root->TryGetArrayField(TEXT("items"), Items)) {
            LiveOnlinePlayers.Empty();
            for (const auto& V : *Items) {
                auto O = V->AsObject();
                FRevoOnlinePlayerInfo Info;
                Info.PlayerId = O->GetStringField(TEXT("playerId")); Info.PublicId = O->GetStringField(TEXT("publicId"));
                Info.Username = O->GetStringField(TEXT("username")); Info.Level = O->GetIntegerField(TEXT("level"));
                Info.Status = O->GetStringField(TEXT("status"));
                LiveOnlinePlayers.Add(Info);
            }
            OnOnlinePlayersLoaded.Broadcast(LiveOnlinePlayers);
        }
    });
    Req->ProcessRequest();
}

void URevoGameInstance::CreateRoom(const FString& Name, const FString& Mode, const FString& MapId, bool bPrivate, const FString& Pass, bool bBots) {
    if (RealtimeSocket.IsValid() && RealtimeSocket->IsConnected()) {
        RealtimeSocket->Send(FString::Printf(TEXT("42[\"room:create\",{\"name\":\"%s\",\"mode\":\"%s\",\"mapId\":\"%s\",\"isPrivate\":%s,\"password\":\"%s\",\"fillWithBots\":%s}]"),
            *Name, *Mode, *MapId, bPrivate ? TEXT("true") : TEXT("false"), *Pass, bBots ? TEXT("true") : TEXT("false")));
    }
}
void URevoGameInstance::InvitePlayerToRoom(const FString& RoomId, const FString& TargetId) {
    if (RealtimeSocket.IsValid() && RealtimeSocket->IsConnected())
        RealtimeSocket->Send(FString::Printf(TEXT("42[\"room:invite\",{\"roomId\":\"%s\",\"targetPlayerId\":\"%s\"}]"), *RoomId, *TargetId));
}
void URevoGameInstance::StartRoomMatch(const FString& RoomId) {
    if (RealtimeSocket.IsValid() && RealtimeSocket->IsConnected())
        RealtimeSocket->Send(FString::Printf(TEXT("42[\"room:start_match\",{\"roomId\":\"%s\"}]"), *RoomId));
}
void URevoGameInstance::ApplyGraphicsAndFPS(ERevoGraphicsPreset Preset, int32 TargetFPS) {
    if (auto* S = GEngine ? GEngine->GetGameUserSettings() : nullptr) {
        const int32 Q = static_cast<int32>(Preset);
        S->SetOverallScalabilityLevel(Q); S->SetShadowQuality(Q); S->SetTextureQuality(Q); S->SetVisualEffectQuality(Q);
        S->SetFrameRateLimit(static_cast<float>(FMath::Clamp(TargetFPS, 30, 120)));
        S->ApplySettings(false);
    }
}
void URevoGameInstance::TravelToDedicatedServer(const FString& Ip, int32 Port, const FString& MatchId, const FString& MapId) {
    if (auto* PC = GetFirstLocalPlayerController()) {
        PC->ClientTravel(FString::Printf(TEXT("%s:%d?MatchId=%s?MapId=%s?PlayerId=%s?Platform=%s"),
            *Ip, Port, *MatchId, *MapId, *LocalPlayerId, *PlatformToApiString(GetCurrentPlatform())), ETravelType::TRAVEL_Absolute);
    }
}
void URevoGameInstance::ScheduleAutoReconnect() {
    if (auto* W = GetWorld()) W->GetTimerManager().SetTimer(ReconnectTimerHandle, this, &URevoGameInstance::AutoBootAndConnectDirect, 4.0f, false);
}
