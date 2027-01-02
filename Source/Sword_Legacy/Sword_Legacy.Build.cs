// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Sword_Legacy : ModuleRules
{
	public Sword_Legacy(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"AnimGraphRuntime",
			"GameplayAbilities",
			"GameplayTasks",
			"Niagara",
			"UMG",
			"AIModule",
			"MotionWarping",
			"GameplayCameras",
			"LevelSequence",
			"MovieScene",
			"NavigationSystem",
			"CommonUI",
			"DeveloperSettings",
			"CommonInput",
			"CoreUObject",
			"PropertyPath",
			"AudioMixer",
			"PreLoadScreen",
			"RenderCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Uncomment if you are using Slate UI
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
