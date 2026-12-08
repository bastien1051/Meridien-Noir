#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMeridien, Log, All);

class UWorld;
void MNRequestShots();
void MNRunShots(UWorld* World);
bool MNShotsWereRequested();
