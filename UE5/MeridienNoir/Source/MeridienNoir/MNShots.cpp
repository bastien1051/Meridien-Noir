#include "MeridienNoir.h"
#include "MNGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
	bool GMNShotsRequested = false;
}

void MNRequestShots()
{
	GMNShotsRequested = true;
	if (!GEngine)
	{
		return;
	}
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* World = Context.World();
		if (!World)
		{
			continue;
		}
		if (AMNGameMode* Mode = Cast<AMNGameMode>(World->GetAuthGameMode()))
		{
			Mode->BeginShots();
			return;
		}
	}
}

bool MNShotsWereRequested()
{
	return GMNShotsRequested;
}

void MNRunShots(UWorld* World)
{
	if (!World)
	{
		return;
	}
	if (AMNGameMode* Mode = Cast<AMNGameMode>(World->GetAuthGameMode()))
	{
		Mode->BeginShots();
	}
}
