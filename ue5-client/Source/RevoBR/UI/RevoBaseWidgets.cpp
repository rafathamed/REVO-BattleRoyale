#include "RevoBaseWidgets.h"
#include "../Core/RevoGameInstance.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/ComboBoxString.h"
#include "Components/CheckBox.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void URevoOnlinePlayersWidget::NativeConstruct() {
    Super::NativeConstruct();
    if (auto* GI = GetGameInstance<URevoGameInstance>()) {
        GI->OnOnlinePlayersLoaded.AddDynamic(this, &URevoOnlinePlayersWidget::HandleUpdated);
        BP_RenderOnlinePlayersList(GI->LiveOnlinePlayers);
    }
    if (BtnRefresh) BtnRefresh->OnClicked.AddDynamic(this, &URevoOnlinePlayersWidget::HandleSearch);
}
void URevoOnlinePlayersWidget::HandleUpdated(const TArray<FRevoOnlinePlayerInfo>& P) { BP_RenderOnlinePlayersList(P); }
void URevoOnlinePlayersWidget::HandleSearch() {
    if (auto* GI = GetGameInstance<URevoGameInstance>()) GI->FetchOnlinePlayers(1, SearchBox ? SearchBox->GetText().ToString() : TEXT(""));
}

void URevoCreateRoomWidget::NativeConstruct() {
    Super::NativeConstruct();
    if (BtnCreateRoom) BtnCreateRoom->OnClicked.AddDynamic(this, &URevoCreateRoomWidget::OnCreateClicked);
}
void URevoCreateRoomWidget::OnCreateClicked() {
    if (auto* GI = GetGameInstance<URevoGameInstance>()) {
        GI->CreateRoom(InputRoomName ? InputRoomName->GetText().ToString() : TEXT("REVO Room"),
                       ComboMode ? ComboMode->GetSelectedOption() : TEXT("SOLO"),
                       ComboMap ? ComboMap->GetSelectedOption() : TEXT("REVO_ISLAND"),
                       CheckPrivate ? CheckPrivate->IsChecked() : false,
                       InputPassword ? InputPassword->GetText().ToString() : TEXT(""),
                       CheckFillBots ? CheckFillBots->IsChecked() : true);
    }
}

void URevoBattleHUDWidget::UpdateVitals(float Health01, int32 Alive, int32 Kills) {
    if (BarHealth) BarHealth->SetPercent(FMath::Clamp(Health01, 0.f, 1.f));
    if (TxtAliveCount) TxtAliveCount->SetText(FText::AsNumber(Alive));
    if (TxtKills) TxtKills->SetText(FText::AsNumber(Kills));
}
