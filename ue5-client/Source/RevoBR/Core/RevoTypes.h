#pragma once
#include "CoreMinimal.h"
#include "RevoTypes.generated.h"

UENUM(BlueprintType)
enum class ERevoPlatform : uint8 { Android, iOS, Windows };

UENUM(BlueprintType)
enum class ERevoGameMode : uint8 { Solo, Duo, Squad, Custom, Training };

UENUM(BlueprintType)
enum class ERevoMatchPhase : uint8 { WaitingArea, PlaneDrop, CombatActive, MatchEnded };

USTRUCT(BlueprintType)
struct FRevoOnlinePlayerInfo {
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString PlayerId;
    UPROPERTY(BlueprintReadOnly) FString PublicId;
    UPROPERTY(BlueprintReadOnly) FString Username;
    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) ERevoPlatform Platform = ERevoPlatform::Windows;
    UPROPERTY(BlueprintReadOnly) FString Status;
    UPROPERTY(BlueprintReadOnly) FString RoomId;
    UPROPERTY(BlueprintReadOnly) bool bIsSpeaking = false;
};
