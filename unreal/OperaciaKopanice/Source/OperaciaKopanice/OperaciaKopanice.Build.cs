using UnrealBuildTool;

public class OperaciaKopanice : ModuleRules
{
	public OperaciaKopanice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.Add("AnimationCore");

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject", "RenderCore",
			"Engine",
			"InputCore",
			"AIModule",
			"GameplayTasks",
			"NavigationSystem",
			"Landscape",
			"PhysicsCore",
			"PCG",
			"ProceduralMeshComponent"
		});
	}
}
