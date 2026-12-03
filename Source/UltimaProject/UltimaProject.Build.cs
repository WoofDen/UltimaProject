// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class UltimaProject : ModuleRules
	{
		public UltimaProject(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

			// Must match the engine's Iris setup, otherwise FFastArraySerializer dirty tracking doesn't reach Iris
			SetupIrisSupport(Target);

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core", 
				"CoreUObject", 
				"Engine", 
				"InputCore", 
				"PhysicsCore", 
				"Landscape",
				"AIModule",
				"NavigationSystem",
				"GameplayAbilities", 
				"GameplayTags", 
				"GameplayTasks",
				"NetCore",
				"SlateCore",
				"Slate"
			});

			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"EnhancedInput"
			});

			// Uncomment if you are using Slate UI
			// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

			// Uncomment if you are using online features
			// PrivateDependencyModuleNames.Add("OnlineSubsystem");

			// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
		}
	}
}