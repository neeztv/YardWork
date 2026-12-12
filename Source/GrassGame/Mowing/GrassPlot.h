#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MowingGrid.h"
#include "GrassPlot.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UTextureRenderTarget2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FGrassCompletionChanged,
    float,
    CompletionPercent);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FGrassPlotCompleted);

UCLASS(BlueprintType)
class GRASSGAME_API AGrassPlot : public AActor
{
    GENERATED_BODY()

public:
    AGrassPlot();

    UFUNCTION(BlueprintCallable, Category = "Mowing")
    int32 CutGrass(
        FVector PreviousBladeLocation,
        FVector CurrentBladeLocation,
        float BladeRadius);

    UFUNCTION(BlueprintCallable, Category = "Mowing")
    void ResetGrass();

    UFUNCTION(BlueprintPure, Category = "Mowing")
    float GetCompletionPercent() const;

    UFUNCTION(BlueprintPure, Category = "Mowing")
    bool IsComplete() const;

    UFUNCTION(BlueprintPure, Category = "Mowing")
    bool ContainsWorldPoint(FVector WorldPosition) const;

    UFUNCTION(BlueprintPure, Category = "Mowing")
    UTextureRenderTarget2D* GetMowingMask() const
    {
        return MowingMask;
    }

    UFUNCTION(BlueprintPure, Category = "Mowing")
    FVector2D GetPlotSize() const
    {
        return PlotSize;
    }

    UFUNCTION(BlueprintPure, Category = "Mowing")
    int32 GetGrassInstanceCount() const;

    const FMowingGrid& GetMowingGrid() const
    {
        return Grid;
    }

    UPROPERTY(BlueprintAssignable, Category = "Mowing")
    FGrassCompletionChanged OnCompletionChanged;

    UPROPERTY(BlueprintAssignable, Category = "Mowing")
    FGrassPlotCompleted OnPlotCompleted;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> PlotRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> GrassInstances;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plot")
    FName PlotId = TEXT("Garden");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plot")
    FVector2D PlotSize = FVector2D(2000.0, 2000.0);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plot",
        meta = (ClampMin = "1.0", ClampMax = "25.0"))
    float MeasurementCellSize = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plot",
        meta = (ClampMin = "1.0", ClampMax = "100.0"))
    float CompletionThreshold = 98.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    TObjectPtr<UStaticMesh> GrassMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    TObjectPtr<UMaterialInterface> GrassMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    TObjectPtr<UMaterialInterface> BrushMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass",
        meta = (ClampMin = "256", ClampMax = "4096"))
    int32 MaskResolution = 2048;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass",
        meta = (ClampMin = "2.0", ClampMax = "50.0"))
    float ClusterSpacing = 9.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    int32 GrassSeed = 73129;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    int32 StartCullDistance = 2200;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
    int32 EndCullDistance = 3400;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plot")
    TArray<FVector> CircularExclusions;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextureRenderTarget2D> MowingMask;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> GrassMaterialInstance;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BrushMaterialInstance;

    FMowingGrid Grid;

    bool bCompleted = false;

    void InitializeMask();
    void GenerateGrass();
    void ApplyExclusions();

    void DrawMowingStroke(
        const FVector2D& LocalStart,
        const FVector2D& LocalEnd,
        double Radius);

    FVector2D WorldToPlot(FVector WorldPosition) const;
    FVector2D PlotToUV(const FVector2D& LocalPosition) const;
};
