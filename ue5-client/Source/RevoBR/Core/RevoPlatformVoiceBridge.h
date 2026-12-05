#pragma once
#include "CoreMinimal.h"
class REVOBR_API FRevoPlatformVoiceBridge {
public:
    static void RequestMicrophonePermission(TFunction<void(bool bGranted)> OnCompleted);
};
