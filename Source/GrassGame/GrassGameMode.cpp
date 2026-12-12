#include "GrassGameMode.h"
#include "GrassCharacter.h"
#include "UI/GrassHUD.h"

AGrassGameMode::AGrassGameMode()
{
    DefaultPawnClass = AGrassCharacter::StaticClass();
    HUDClass = AGrassHUD::StaticClass();
}
