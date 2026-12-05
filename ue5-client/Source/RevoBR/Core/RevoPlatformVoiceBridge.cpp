#include "RevoPlatformVoiceBridge.h"
#if PLATFORM_ANDROID
#include "AndroidPermissionFunctionLibrary.h"
#endif

void FRevoPlatformVoiceBridge::RequestMicrophonePermission(TFunction<void(bool bGranted)> OnCompleted) {
#if PLATFORM_ANDROID
    const FString Perm = TEXT("android.permission.RECORD_AUDIO");
    if (!UAndroidPermissionFunctionLibrary::CheckPermission(Perm)) {
        UAndroidPermissionFunctionLibrary::AcquirePermissions({ Perm });
    }
#endif
    if (OnCompleted) OnCompleted(true);
}
