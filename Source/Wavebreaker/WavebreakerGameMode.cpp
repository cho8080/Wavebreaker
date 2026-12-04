// Copyright Epic Games, Inc. All Rights Reserved.

#include "WavebreakerGameMode.h"
#include "WavebreakerCharacter.h"
#include "UObject/ConstructorHelpers.h"

AWavebreakerGameMode::AWavebreakerGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
