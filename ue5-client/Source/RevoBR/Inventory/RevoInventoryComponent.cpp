#include "RevoInventoryComponent.h"
#include "Net/UnrealNetwork.h"

URevoInventoryComponent::URevoInventoryComponent() { SetIsReplicatedByDefault(true); }
void URevoInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const {
    Super::GetLifetimeReplicatedProps(Out); DOREPLIFETIME(URevoInventoryComponent, Items); DOREPLIFETIME(URevoInventoryComponent, BackpackLevel);
}
float URevoInventoryComponent::GetMaxCapacity() const { return BackpackLevel == 3 ? 400.f : BackpackLevel == 2 ? 300.f : BackpackLevel == 1 ? 220.f : 150.f; }
float URevoInventoryComponent::GetCurrentWeight() const { float T = 0; for (const auto& I : Items) T += I.WeightPerUnit * I.Quantity; return T; }
bool URevoInventoryComponent::ServerTryAddItem(const FRevoInventoryItem& NewItem) {
    if (!GetOwner() || !GetOwner()->HasAuthority()) return false;
    if (NewItem.Type == ERevoItemType::Backpack) { if (NewItem.TierLevel > BackpackLevel) { BackpackLevel = FMath::Clamp(NewItem.TierLevel, 1, 3); return true; } return false; }
    if (GetCurrentWeight() + NewItem.WeightPerUnit * NewItem.Quantity > GetMaxCapacity()) return false;
    for (auto& E : Items) { if (E.ItemId == NewItem.ItemId) { E.Quantity += NewItem.Quantity; return true; } }
    Items.Add(NewItem); return true;
}
bool URevoInventoryComponent::ServerConsumeItem(FName Id, int32 Amt) {
    if (!GetOwner() || !GetOwner()->HasAuthority() || Amt <= 0) return false;
    for (int32 i = 0; i < Items.Num(); ++i) {
        if (Items[i].ItemId == Id && Items[i].Quantity >= Amt) { Items[i].Quantity -= Amt; if (Items[i].Quantity == 0) Items.RemoveAt(i); return true; }
    }
    return false;
}
