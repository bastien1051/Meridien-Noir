#include "MeridienNoir.h"
#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY(LogMeridien);

class FMeridienNoirModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		IConsoleManager::Get().RegisterConsoleCommand(
			TEXT("MN.TakeShots"),
			TEXT("Capture les 8 plans dans Saved/Screenshots."),
			FConsoleCommandDelegate::CreateStatic(&MNRequestShots),
			ECVF_Default);
	}

	virtual void ShutdownModule() override
	{
		IConsoleManager::Get().UnregisterConsoleObject(TEXT("MN.TakeShots"), false);
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMeridienNoirModule, MeridienNoir, "MeridienNoir");
