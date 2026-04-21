#include "Demo/DemoStealthGameMode.h"
#include "Demo/DemoStealthCharacter.h"
#include "StealthHUD.h"

ADemoStealthGameMode::ADemoStealthGameMode()
{
	DefaultPawnClass = ADemoStealthCharacter::StaticClass();
	HUDClass         = AStealthHUD::StaticClass();
}
