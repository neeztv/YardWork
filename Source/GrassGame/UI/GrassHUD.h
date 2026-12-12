#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GrassHUD.generated.h"

class AGrassPlot;
class AGrassCharacter;
class UGrassTrimmerComponent;

UCLASS()
class GRASSGAME_API AGrassHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

protected:
    virtual void BeginPlay() override;

private:
    TWeakObjectPtr<AGrassPlot> CurrentPlot;
    TWeakObjectPtr<AGrassCharacter> CurrentCharacter;

    float SmoothedCompletion = 0.0f;
    float NextLookupTime = 0.0f;

    void RefreshReferences();

    void DrawProgressPanel(
        float ScreenWidth,
        float ScreenHeight,
        float Scale,
        float Completion,
        bool bComplete);

    void DrawEquipmentPanel(
        float ScreenWidth,
        float ScreenHeight,
        float Scale,
        const UGrassTrimmerComponent* Trimmer);

    void DrawLabel(
        const FString& Text,
        float X,
        float Y,
        float Scale,
        const FLinearColor& Color);

    void DrawRightAlignedLabel(
        const FString& Text,
        float Right,
        float Y,
        float Scale,
        const FLinearColor& Color);
};
