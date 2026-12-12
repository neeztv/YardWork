#include "GrassGameMode.h"
#include "GrassCharacter.h"

AGrassGameMode::AGrassGameMode()
{
    DefaultPawnClass = AGrassCharacter::StaticClass();
}
