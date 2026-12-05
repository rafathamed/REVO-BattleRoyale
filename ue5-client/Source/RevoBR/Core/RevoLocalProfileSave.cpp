#include "RevoLocalProfileSave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"

const FString URevoLocalProfileSave::SaveSlotName = TEXT("RevoPlayerIdentity");

URevoLocalProfileSave* URevoLocalProfileSave::LoadOrCreateLocalIdentity() {
    if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0)) {
        if (auto* Loaded = Cast<URevoLocalProfileSave>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0))) {
            if (!Loaded->DeviceIdentityId.IsEmpty() && Loaded->DeviceSecret.Len() >= 32) return Loaded;
        }
    }
    auto* NewProfile = Cast<URevoLocalProfileSave>(UGameplayStatics::CreateSaveGameObject(URevoLocalProfileSave::StaticClass()));
    NewProfile->DeviceIdentityId = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
    NewProfile->DeviceSecret = FGuid::NewGuid().ToString(EGuidFormats::Digits) + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    NewProfile->SaveToDisk();
    return NewProfile;
}
void URevoLocalProfileSave::SaveToDisk() { UGameplayStatics::SaveGameToSlot(this, SaveSlotName, 0); }
