// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SteamConnect : ModuleRules
{
	public SteamConnect(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"InputCore", 
			"EnhancedInput",
            "OnlineSubsystem",
			"OnlineSubsystemSteam",
			"Networking",
			"Sockets",
			"HTTP",				// Http 서버 통신의 경우
			"Json",				// 웹 서버의 경우 Json
			"JsonUtilities",	// 웹 서버의 경우 Json 
			"UMG",
			"Slate",
			"SlateCore",
        });

        PrivateDependencyModuleNames.AddRange(new string[] 
		{ 
			"Slate", 
			"SlateCore", 
		});

    }
}
