#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../Core/RevoTypes.h"
#include "RevoBaseWidgets.generated.h"

class UEditableTextBox; class UButton; class UComboBoxString; class UCheckBox; class UProgressBar; class UTextBlock;

UCLASS()
class REVOBR_API URevoOnlinePlayersWidget : public UUserWidget {
    GENERATED_BODY()
protected:
    virtual void NativeConstruct() override;
    UPROPERTY(meta=(BindWidgetOptional)) UEditableTextBox* SearchBox;
    UPROPERTY(meta=(BindWidgetOptional)) UButton* BtnRefresh;
    UFUNCTION(BlueprintImplementableEvent) void BP_RenderOnlinePlayersList(const TArray<FRevoOnlinePlayerInfo>& Players);
private:
    UFUNCTION() void HandleUpdated(const TArray<FRevoOnlinePlayerInfo>& Players);
    UFUNCTION() void HandleSearch();
};

UCLASS()
class REVOBR_API URevoCreateRoomWidget : public UUserWidget {
    GENERATED_BODY()
protected:
    virtual void NativeConstruct() override;
    UPROPERTY(meta=(BindWidgetOptional)) UEditableTextBox* InputRoomName;
    UPROPERTY(meta=(BindWidgetOptional)) UEditableTextBox* InputPassword;
    UPROPERTY(meta=(BindWidgetOptional)) UComboBoxString* ComboMode;
    UPROPERTY(meta=(BindWidgetOptional)) UComboBoxString* ComboMap;
    UPROPERTY(meta=(BindWidgetOptional)) UCheckBox* CheckPrivate;
    UPROPERTY(meta=(BindWidgetOptional)) UCheckBox* CheckFillBots;
    UPROPERTY(meta=(BindWidgetOptional)) UButton* BtnCreateRoom;
private:
    UFUNCTION() void OnCreateClicked();
};

UCLASS()
class REVOBR_API URevoBattleHUDWidget : public UUserWidget {
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) void UpdateVitals(float Health01, int32 AliveCount, int32 Kills);
protected:
    UPROPERTY(meta=(BindWidgetOptional)) UProgressBar* BarHealth;
    UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* TxtAliveCount;
    UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* TxtKills;
};
