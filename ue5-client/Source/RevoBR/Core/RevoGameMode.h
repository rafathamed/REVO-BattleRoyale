#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "RevoTypes.h"
#include "RevoGameMode.generated.h"

UCLASS()
class REVOBR_API ARevoGameMode : public AGameMode {
    GENERATED_BODY()
public:
    ARevoGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    UFUNCTION(BlueprintCallable) void NotifyPlayerEliminated(AController* Victim, AController* Killer);
protected:
    UPROPERTY(EditDefaultsOnly) float WaitingDurationSeconds = 25.0f;
    UPROPERTY(EditDefaultsOnly) int32 TargetMatchPlayers = 40;
    UPROPERTY(BlueprintReadOnly) ERevoMatchPhase CurrentPhase = ERevoMatchPhase::WaitingArea;
    bool bFillWithBots = true;
    ERevoGameMode ActiveMode = ERevoGameMode::Solo;
    FString MatchId;
    void StartPlanePhase();
    void SpawnAIBotsIfNeeded();
    void CheckWinCondition();
    void SubmitMatchResultsToBackend(AController* WinnerController);
private:
    FTimerHandle PhaseTimerHandle;
    TArray<AController*> AliveControllers;
};
