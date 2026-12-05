#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RevoDropPlane.generated.h"

class ARevoCharacter;
UCLASS()
class REVOBR_API ARevoDropPlane : public AActor {
    GENERATED_BODY()
public:
    ARevoDropPlane();
    virtual void Tick(float DeltaTime) override;
    void InitializeFlightPath(FVector StartPoint, FVector EndPoint, float Speed = 4800.0f);
    void BoardCharacter(ARevoCharacter* Character);
    UFUNCTION(BlueprintCallable) void EjectCharacter(ARevoCharacter* Character);
private:
    FVector FlightEnd, FlightDir; float FlightSpeed = 4800.0f; bool bActive = false;
    TArray<TWeakObjectPtr<ARevoCharacter>> Passengers;
};
