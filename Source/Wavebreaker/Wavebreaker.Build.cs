// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Wavebreaker : ModuleRules
{
	public Wavebreaker(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "HeadMountedDisplay", "EnhancedInput", "AIModule", "UMG", "GameplayTasks", "NavigationSystem" });
    }
}
