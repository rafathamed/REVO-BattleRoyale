#include "RevoPlayerState.h"
#include "Net/UnrealNetwork.h"

void ARevoPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARevoPlayerState, BackendPlayerId); DOREPLIFETIME(ARevoPlayerState, PlatformName);
    DOREPLIFETIME(ARevoPlayerState, TeamId); DOREPLIFETIME(ARevoPlayerState, Kills);
    DOREPLIFETIME(ARevoPlayerState, DamageDealt); DOREPLIFETIME(ARevoPlayerState, Placement);
    DOREPLIFETIME(ARevoPlayerState, bIsAIBot);
}
