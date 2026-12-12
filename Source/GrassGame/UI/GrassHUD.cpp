#include "GrassHUD.h"

#include "GrassCharacter.h"
#include "Mowing/GrassPlot.h"
#include "Mowing/GrassTrimmerComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

void AGrassHUD::BeginPlay()
{
    Super::BeginPlay();
    RefreshReferences();
}

void AGrassHUD::RefreshReferences()
{
    if (!CurrentCharacter.IsValid() && PlayerOwner)
    {
        CurrentCharacter = Cast<AGrassCharacter>(PlayerOwner->GetPawn());
    }

    if (!CurrentPlot.IsValid() && GetWorld())
    {
        for (TActorIterator<AGrassPlot> It(GetWorld()); It; ++It)
        {
            CurrentPlot = *It;
            break;
        }
    }
}

void AGrassHUD::DrawLabel(
    const FString& Text, float X, float Y, float Scale,
    const FLinearColor& Color)
{
    if (!Canvas || !GEngine)
    {
        return;
    }

    FCanvasTextItem Item(
        FVector2D(X, Y), FText::FromString(Text),
        GEngine->GetMediumFont(), Color);
    Item.Scale = FVector2D(Scale, Scale);
    Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.65f));
    Canvas->DrawItem(Item);
}

void AGrassHUD::DrawRightAlignedLabel(
    const FString& Text, float Right, float Y, float Scale,
    const FLinearColor& Color)
{
    if (!Canvas || !GEngine)
    {
        return;
    }

    float W = 0.f, H = 0.f;
    Canvas->StrLen(GEngine->GetMediumFont(), Text, W, H);
    DrawLabel(Text, Right - W * Scale, Y, Scale, Color);
}

void AGrassHUD::DrawProgressPanel(
    float ScreenWidth, float ScreenHeight, float Scale,
    float Completion, bool bComplete)
{
    const float W = 360.f * Scale;
    const float H = 92.f * Scale;
    const float X = 28.f * Scale;
    const float Y = 28.f * Scale;

    DrawRect(FLinearColor(0.02f, 0.06f, 0.03f, 0.72f), X, Y, W, H);
    DrawRect(FLinearColor(0.35f, 0.75f, 0.25f, 0.9f), X, Y, 4.f * Scale, H);

    DrawLabel(TEXT("OGRÓDEK — skoszono"),
        X + 18.f * Scale, Y + 10.f * Scale, Scale,
        FLinearColor(0.82f, 0.92f, 0.80f));

    DrawRightAlignedLabel(
        FString::Printf(TEXT("%.1f%%"), Completion),
        X + W - 18.f * Scale, Y + 10.f * Scale, Scale * 1.15f,
        bComplete ? FLinearColor(0.55f, 1.f, 0.45f) : FLinearColor::White);

    const float BarX = X + 18.f * Scale;
    const float BarY = Y + 50.f * Scale;
    const float BarW = W - 36.f * Scale;
    const float BarH = 14.f * Scale;

    DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), BarX, BarY, BarW, BarH);
    DrawRect(
        bComplete ? FLinearColor(0.45f, 0.95f, 0.35f, 1.f)
                  : FLinearColor(0.30f, 0.72f, 0.22f, 1.f),
        BarX, BarY, BarW * FMath::Clamp(Completion / 100.f, 0.f, 1.f), BarH);

    const float TargetX = BarX + BarW * 0.98f;
    DrawRect(FLinearColor(1.f, 0.85f, 0.3f, 1.f),
        TargetX, BarY - 4.f * Scale, 2.f * Scale, BarH + 8.f * Scale);

    DrawLabel(
        bComplete ? TEXT("Zlecenie wykonane!") : TEXT("Cel: 98%"),
        BarX, BarY + BarH + 4.f * Scale, Scale * 0.8f,
        bComplete ? FLinearColor(0.55f, 1.f, 0.45f)
                  : FLinearColor(1.f, 0.85f, 0.3f));
}

void AGrassHUD::DrawEquipmentPanel(
    float ScreenWidth, float ScreenHeight, float Scale,
    const UGrassTrimmerComponent* Trimmer)
{
    const float W = 330.f * Scale;
    const float H = 70.f * Scale;
    const float X = ScreenWidth - W - 28.f * Scale;
    const float Y = ScreenHeight - H - 28.f * Scale;

    DrawRect(FLinearColor(0.02f, 0.06f, 0.03f, 0.72f), X, Y, W, H);

    const bool bCutting = Trimmer && Trimmer->IsCutting();

    DrawLabel(TEXT("Podkaszarka"), X + 16.f * Scale, Y + 8.f * Scale, Scale,
        FLinearColor::White);

    DrawRightAlignedLabel(
        bCutting ? TEXT("PRACUJE") : TEXT("gotowa"),
        X + W - 16.f * Scale, Y + 8.f * Scale, Scale,
        bCutting ? FLinearColor(0.55f, 1.f, 0.45f)
                 : FLinearColor(0.7f, 0.7f, 0.7f));

    DrawLabel(TEXT("LPM / RT — kosz    Shift — sprint"),
        X + 16.f * Scale, Y + 38.f * Scale, Scale * 0.78f,
        FLinearColor(0.75f, 0.82f, 0.75f));
}

void AGrassHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!Canvas)
    {
        return;
    }

    const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    if (Now >= NextLookupTime)
    {
        RefreshReferences();
        NextLookupTime = Now + 1.f;
    }

    const float ScreenWidth = Canvas->ClipX;
    const float ScreenHeight = Canvas->ClipY;
    const float Scale = FMath::Clamp(ScreenHeight / 1080.f, 0.6f, 2.5f);

    const float Target = CurrentPlot.IsValid()
        ? CurrentPlot->GetCompletionPercent() : 0.f;
    const float Delta = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
    SmoothedCompletion = FMath::FInterpTo(SmoothedCompletion, Target, Delta, 8.f);
    if (FMath::Abs(SmoothedCompletion - Target) < 0.05f)
    {
        SmoothedCompletion = Target;
    }

    DrawProgressPanel(ScreenWidth, ScreenHeight, Scale, SmoothedCompletion,
        CurrentPlot.IsValid() && CurrentPlot->IsComplete());

    DrawEquipmentPanel(ScreenWidth, ScreenHeight, Scale,
        CurrentCharacter.IsValid() ? CurrentCharacter->GetTrimmer() : nullptr);
}
