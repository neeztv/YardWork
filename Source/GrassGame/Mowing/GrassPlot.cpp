#include "GrassPlot.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AGrassPlot::AGrassPlot()
{
    PrimaryActorTick.bCanEverTick = false;

    PlotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PlotRoot"));
    SetRootComponent(PlotRoot);

    GrassInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(
        TEXT("GrassInstances"));

    GrassInstances->SetupAttachment(PlotRoot);
    GrassInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GrassInstances->SetGenerateOverlapEvents(false);
    GrassInstances->SetCanEverAffectNavigation(false);
    GrassInstances->SetCastShadow(false);
    GrassInstances->SetMobility(EComponentMobility::Movable);
}

void AGrassPlot::BeginPlay()
{
    Super::BeginPlay();

    if (!Grid.Initialize(FVector2D::ZeroVector, PlotSize, MeasurementCellSize))
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid mowing grid for plot %s"),
            *PlotId.ToString());
        return;
    }

    ApplyExclusions();
    InitializeMask();
    GenerateGrass();

    UE_LOG(LogTemp, Display,
        TEXT("GRASS_PLOT_READY: %s | instances=%d | cells=%d | mask=%d"),
        *PlotId.ToString(),
        GetGrassInstanceCount(),
        Grid.GetMowableCellCount(),
        MaskResolution);
}

void AGrassPlot::ApplyExclusions()
{
    for (const FVector& Exclusion : CircularExclusions)
    {
        const FVector2D Center(
            Exclusion.X + PlotSize.X * 0.5,
            Exclusion.Y + PlotSize.Y * 0.5);

        Grid.ExcludeCircle(Center, Exclusion.Z);
    }
}

void AGrassPlot::InitializeMask()
{
    if (!GrassMaterial || !BrushMaterial)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Plot %s is missing grass or brush material"),
            *PlotId.ToString());
        return;
    }

    MaskResolution = FMath::Clamp(MaskResolution, 256, 4096);

    MowingMask = UKismetRenderingLibrary::CreateRenderTarget2D(
        this,
        MaskResolution,
        MaskResolution,
        ETextureRenderTargetFormat::RTF_R8,
        FLinearColor::Black,
        false);

    if (!MowingMask)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot create mowing render target"));
        return;
    }

    UKismetRenderingLibrary::ClearRenderTarget2D(
        this, MowingMask, FLinearColor::Black);

    GrassMaterialInstance = UMaterialInstanceDynamic::Create(
        GrassMaterial, this);

    BrushMaterialInstance = UMaterialInstanceDynamic::Create(
        BrushMaterial, this);

    if (!GrassMaterialInstance || !BrushMaterialInstance)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot create dynamic grass materials"));
        return;
    }

    GrassMaterialInstance->SetTextureParameterValue(
        TEXT("MowingMask"), MowingMask);

    const FVector Center = GetActorLocation();

    GrassMaterialInstance->SetVectorParameterValue(
        TEXT("PlotOrigin"),
        FLinearColor(
            Center.X - PlotSize.X * 0.5,
            Center.Y - PlotSize.Y * 0.5,
            Center.Z,
            0.0f));

    GrassMaterialInstance->SetVectorParameterValue(
        TEXT("PlotSize"),
        FLinearColor(PlotSize.X, PlotSize.Y, 0.0f, 0.0f));

    const FVector AxisX = GetActorForwardVector();
    const FVector AxisY = GetActorRightVector();

    GrassMaterialInstance->SetVectorParameterValue(
        TEXT("PlotAxisX"),
        FLinearColor(AxisX.X, AxisX.Y, AxisX.Z, 0.0f));

    GrassMaterialInstance->SetVectorParameterValue(
        TEXT("PlotAxisY"),
        FLinearColor(AxisY.X, AxisY.Y, AxisY.Z, 0.0f));

    GrassInstances->SetMaterial(0, GrassMaterialInstance);
}

void AGrassPlot::GenerateGrass()
{
    GrassInstances->ClearInstances();

    if (!GrassMesh || !Grid.IsInitialized())
    {
        UE_LOG(LogTemp, Error,
            TEXT("Cannot generate vegetation: missing mesh or grid"));
        return;
    }

    GrassInstances->SetStaticMesh(GrassMesh);

    if (GrassMaterialInstance)
    {
        GrassInstances->SetMaterial(0, GrassMaterialInstance);
    }

    const int32 CullStart = FMath::Max(0, StartCullDistance);
    GrassInstances->SetCullDistances(
        CullStart, FMath::Max(CullStart + 1, EndCullDistance));

    const double Spacing = FMath::Max(2.0, static_cast<double>(ClusterSpacing));
    const int32 CountX = FMath::CeilToInt(PlotSize.X / Spacing);
    const int32 CountY = FMath::CeilToInt(PlotSize.Y / Spacing);
    const int64 Total = static_cast<int64>(CountX) * CountY;

    if (Total <= 0 || Total > 2000000)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Grass instance count outside supported limits: %lld"),
            Total);
        return;
    }

    FRandomStream Random(GrassSeed);
    TArray<FTransform> Transforms;
    Transforms.Reserve(static_cast<int32>(Total));

    for (int32 Y = 0; Y < CountY; ++Y)
    {
        for (int32 X = 0; X < CountX; ++X)
        {
            const double GridX = (X + Random.FRandRange(0.08f, 0.92f))
                * PlotSize.X / CountX;
            const double GridY = (Y + Random.FRandRange(0.08f, 0.92f))
                * PlotSize.Y / CountY;

            if (!Grid.IsMowableAt(FVector2D(GridX, GridY)))
            {
                continue;
            }

            const FVector Position(
                GridX - PlotSize.X * 0.5,
                GridY - PlotSize.Y * 0.5,
                0.0);

            const float Width = Random.FRandRange(0.82f, 1.18f);
            const float Height = Random.FRandRange(0.78f, 1.28f);
            const FRotator Rotation(
                0.0f, Random.FRandRange(0.0f, 360.0f), 0.0f);

            Transforms.Emplace(
                Rotation.Quaternion(),
                Position,
                FVector(Width, Width, Height));
        }
    }

    GrassInstances->AddInstances(Transforms, false, false, false);
}

FVector2D AGrassPlot::WorldToPlot(FVector WorldPosition) const
{
    const FVector Local =
        GetActorTransform().InverseTransformPosition(WorldPosition);

    return FVector2D(
        Local.X + PlotSize.X * 0.5,
        Local.Y + PlotSize.Y * 0.5);
}

FVector2D AGrassPlot::PlotToUV(const FVector2D& LocalPosition) const
{
    return FVector2D(
        LocalPosition.X / PlotSize.X,
        LocalPosition.Y / PlotSize.Y);
}

bool AGrassPlot::ContainsWorldPoint(FVector WorldPosition) const
{
    const FVector2D Local = WorldToPlot(WorldPosition);

    return Local.X >= 0.0 && Local.Y >= 0.0
        && Local.X < PlotSize.X && Local.Y < PlotSize.Y;
}

int32 AGrassPlot::CutGrass(
    FVector PreviousBladeLocation,
    FVector CurrentBladeLocation,
    float BladeRadius)
{
    if (!Grid.IsInitialized() || BladeRadius <= 0.0f ||
        !FMath::IsFinite(BladeRadius) ||
        PreviousBladeLocation.ContainsNaN() ||
        CurrentBladeLocation.ContainsNaN())
    {
        return 0;
    }

    const FVector2D Start = WorldToPlot(PreviousBladeLocation);
    const FVector2D End = WorldToPlot(CurrentBladeLocation);

    if (FMath::Max(Start.X, End.X) + BladeRadius < 0.0 ||
        FMath::Max(Start.Y, End.Y) + BladeRadius < 0.0 ||
        FMath::Min(Start.X, End.X) - BladeRadius >= PlotSize.X ||
        FMath::Min(Start.Y, End.Y) - BladeRadius >= PlotSize.Y)
    {
        return 0;
    }

    const int32 Changed = Grid.CutSweptCircle(Start, End, BladeRadius);

    DrawMowingStroke(Start, End, BladeRadius);

    if (Changed > 0)
    {
        OnCompletionChanged.Broadcast(GetCompletionPercent());

        if (!bCompleted && IsComplete())
        {
            bCompleted = true;
            OnPlotCompleted.Broadcast();

            UE_LOG(LogTemp, Display,
                TEXT("GRASS_PLOT_COMPLETED: %s | %.2f%%"),
                *PlotId.ToString(), GetCompletionPercent());
        }
    }

    return Changed;
}

void AGrassPlot::DrawMowingStroke(
    const FVector2D& LocalStart,
    const FVector2D& LocalEnd,
    double Radius)
{
    if (!MowingMask || !BrushMaterialInstance)
    {
        return;
    }

    const FVector2D Resolution(MaskResolution, MaskResolution);
    const FVector2D StartUV = PlotToUV(LocalStart);
    const FVector2D EndUV = PlotToUV(LocalEnd);

    const FVector2D RadiusUV(
        Radius / PlotSize.X,
        Radius / PlotSize.Y);

    const FVector2D Padding(2.0 / MaskResolution, 2.0 / MaskResolution);

    const FVector2D MinUV(
        FMath::Clamp(FMath::Min(StartUV.X, EndUV.X) -
            RadiusUV.X - Padding.X, 0.0, 1.0),
        FMath::Clamp(FMath::Min(StartUV.Y, EndUV.Y) -
            RadiusUV.Y - Padding.Y, 0.0, 1.0));

    const FVector2D MaxUV(
        FMath::Clamp(FMath::Max(StartUV.X, EndUV.X) +
            RadiusUV.X + Padding.X, 0.0, 1.0),
        FMath::Clamp(FMath::Max(StartUV.Y, EndUV.Y) +
            RadiusUV.Y + Padding.Y, 0.0, 1.0));

    const FVector2D Extent = MaxUV - MinUV;

    if (Extent.X <= 0.0 || Extent.Y <= 0.0)
    {
        return;
    }

    BrushMaterialInstance->SetVectorParameterValue(
        TEXT("StrokeStart"),
        FLinearColor(LocalStart.X, LocalStart.Y, 0.0f, 0.0f));

    BrushMaterialInstance->SetVectorParameterValue(
        TEXT("StrokeEnd"),
        FLinearColor(LocalEnd.X, LocalEnd.Y, 0.0f, 0.0f));

    BrushMaterialInstance->SetVectorParameterValue(
        TEXT("PlotSize"),
        FLinearColor(PlotSize.X, PlotSize.Y, 0.0f, 0.0f));

    BrushMaterialInstance->SetScalarParameterValue(
        TEXT("BladeRadius"), static_cast<float>(Radius));

    UCanvas* Canvas = nullptr;
    FVector2D CanvasSize;
    FDrawToRenderTargetContext Context;

    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(
        this, MowingMask, Canvas, CanvasSize, Context);

    if (Canvas)
    {
        Canvas->K2_DrawMaterial(
            BrushMaterialInstance,
            MinUV * Resolution,
            Extent * Resolution,
            MinUV,
            Extent,
            0.0f,
            FVector2D::ZeroVector);
    }

    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
}

void AGrassPlot::ResetGrass()
{
    Grid.Reset();
    bCompleted = false;

    if (MowingMask)
    {
        UKismetRenderingLibrary::ClearRenderTarget2D(
            this, MowingMask, FLinearColor::Black);
    }

    OnCompletionChanged.Broadcast(0.0f);
}

float AGrassPlot::GetCompletionPercent() const
{
    return static_cast<float>(Grid.GetCompletionPercent());
}

bool AGrassPlot::IsComplete() const
{
    return Grid.IsComplete(CompletionThreshold);
}

int32 AGrassPlot::GetGrassInstanceCount() const
{
    return GrassInstances ? GrassInstances->GetInstanceCount() : 0;
}
