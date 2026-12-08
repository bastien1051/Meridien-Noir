using UnrealBuildTool;
using System.Collections.Generic;

public class MeridienNoirEditorTarget : TargetRules
{
	public MeridienNoirEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MeridienNoir");
	}
}
