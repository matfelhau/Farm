using UnrealBuildTool;

public class Gaarden : ModuleRules
{
	public Gaarden(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ApplicationCore", "ImageCore", "RenderCore", "RHI" });
	}
}
