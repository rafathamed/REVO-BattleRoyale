#include "RevoGameMode.h"
#include "RevoPlayerState.h"
#include "../AI/RevoAIController.h"
#include "../Character/RevoCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/GameStateBase.h"

ARevoGameMode::ARevoGameMode() { bUseSeamlessTravel = true; PlayerStateClass = ARevoPlayerState::StaticClass(); }

void ARevoGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) {
    Super::InitGame(MapName, Options, ErrorMessage);
    MatchId = UGameplayStatics::ParseOption(Options, TEXT("MatchId"));
    bFillWithBots = UGameplayStatics::GetIntOption(Options, TEXT("FillBots"), 1) == 1;
    TargetMatchPlayers = UGameplayStatics::GetIntOption(Options, TEXT("MaxPlayers"), 40);
    GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ARevoGameMode::StartPlanePhase, WaitingDurationSeconds, false);
}

void ARevoGameMode::PostLogin(APlayerController* NewPlayer) {
    Super::PostLogin(NewPlayer);
    if (NewPlayer) AliveControllers.AddUnique(NewPlayer);
}

void ARevoGameMode::StartPlanePhase() {
    if (CurrentPhase != ERevoMatchPhase::WaitingArea) return;
    CurrentPhase = ERevoMatchPhase::PlaneDrop;
    if (bFillWithBots) SpawnAIBotsIfNeeded();
    CurrentPhase = ERevoMatchPhase::CombatActive;
}

void ARevoGameMode::SpawnAIBotsIfNeeded() {
    const int32 Bots = FMath::Max(0, TargetMatchPlayers - AliveControllers.Num());
    for (int32 i = 0; i < Bots; ++i) {
        FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        const FVector Loc(FMath::FRandRange(-40000.0f, 40000.0f), FMath::FRandRange(-40000.0f, 40000.0f), 400.0f);
        auto* BotCtrl = GetWorld()->SpawnActor<ARevoAIController>(ARevoAIController::StaticClass(), Loc, FRotator::ZeroRotator, P);
        auto* BotChar = GetWorld()->SpawnActor<ARevoCharacter>(DefaultPawnClass ? DefaultPawnClass.Get() : ARevoCharacter::StaticClass(), Loc, FRotator::ZeroRotator, P);
        if (BotCtrl && BotChar) {
            BotCtrl->Possess(BotChar);
            if (auto* PS = BotCtrl->GetPlayerState<ARevoPlayerState>()) { PS->bIsAIBot = true; PS->SetPlayerName(FString::Printf(TEXT("[AI] REVO_Bot_%02d"), i + 1)); }
            AliveControllers.AddUnique(BotCtrl);
        }
    }
}

void ARevoGameMode::NotifyPlayerEliminated(AController* Victim, AController* Killer) {
    if (Victim) { if (auto* VPS = Victim->GetPlayerState<ARevoPlayerState>()) VPS->Placement = AliveControllers.Num(); }
    if (Killer && Killer != Victim) { if (auto* KPS = Killer->GetPlayerState<ARevoPlayerState>()) KPS->Kills++; }
    AliveControllers.Remove(Victim);
    CheckWinCondition();
}

void ARevoGameMode::CheckWinCondition() {
    if (CurrentPhase == ERevoMatchPhase::CombatActive && AliveControllers.Num() <= 1) {
        CurrentPhase = ERevoMatchPhase::MatchEnded;
        SubmitMatchResultsToBackend(AliveControllers.Num() == 1 ? AliveControllers[0] : nullptr);
    }
}

void ARevoGameMode::SubmitMatchResultsToBackend(AController* Winner) {
    if (Winner) { if (auto* PS = Winner->GetPlayerState<ARevoPlayerState>()) PS->Placement = 1; }
    const FString Url = FPlatformMisc::GetEnvironmentVariable(TEXT("REVO_BACKEND_URL"));
    const FString Secret = FPlatformMisc::GetEnvironmentVariable(TEXT("DEDICATED_SERVER_SECRET"));
    if (Url.IsEmpty() || Secret.IsEmpty()) return;

    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("matchId"), MatchId);
    Root->SetStringField(TEXT("mapId"), TEXT("REVO_ISLAND"));
    Root->SetStringField(TEXT("mode"), TEXT("SOLO"));
    Root->SetStringField(TEXT("serverRegion"), TEXT("global"));
    Root->SetStringField(TEXT("startedAt"), FDateTime::UtcNow().ToIso8601());
    Root->SetStringField(TEXT("endedAt"), FDateTime::UtcNow().ToIso8601());

    TArray<TSharedPtr<FJsonValue>> Arr;
    if (GameState) {
        for (APlayerState* BasePS : GameState->PlayerArray) {
            auto* PS = Cast<ARevoPlayerState>(BasePS);
            if (!PS || PS->bIsAIBot || PS->BackendPlayerId.IsEmpty()) continue;
            TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
            O->SetStringField(TEXT("playerId"), PS->BackendPlayerId);
            O->SetStringField(TEXT("platform"), PS->PlatformName);
            O->SetNumberField(TEXT("placement"), FMath::Max(1, PS->Placement));
            O->SetNumberField(TEXT("kills"), PS->Kills);
            O->SetNumberField(TEXT("damage"), PS->DamageDealt);
            O->SetNumberField(TEXT("playtimeSeconds"), 600);
            Arr.Add(MakeShared<FJsonValueObject>(O));
        }
    }
    Root->SetArrayField(TEXT("participants"), Arr);
    FString Body;
    FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Body));
    auto Req = FHttpModule::Get().CreateRequest();
    Req->SetURL(Url + TEXT("/api/progression/internal/match-results"));
    Req->SetVerb(TEXT("POST")); Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Req->SetHeader(TEXT("x-revo-server-secret"), Secret); Req->SetContentAsString(Body);
    Req->ProcessRequest();
}
