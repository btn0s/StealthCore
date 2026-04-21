#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DemoStealthGameMode.generated.h"

/**
 * Demo GameMode that wires the demo character and debug HUD.
 * In a real project, use your own GameMode and point it at your character; just set HUDClass to AStealthHUD.
 */
UCLASS()
class STEALTHCORE_API ADemoStealthGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADemoStealthGameMode();
};
