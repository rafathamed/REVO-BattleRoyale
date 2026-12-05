#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "RevoAIController.generated.h"

UCLASS()
class REVOBR_API ARevoAIController : public AAIController {
    GENERATED_BODY()
public:
    ARevoAIController();
    virtual void Tick(float DeltaTime) override;
    UPROPERTY(BlueprintReadOnly) bool bIsAIBot = true;
private:
    float Timer = 0.0f;
    void RunDecision();
};
