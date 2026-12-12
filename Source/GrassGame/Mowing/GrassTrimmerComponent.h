#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GrassTrimmerComponent.generated.h"

class AGrassPlot;
class USceneComponent;
class UStaticMeshComponent;
class UStaticMesh;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FTrimmerGrassCut,
    int32, NewCells,
    FVector, CutLocation);

UCLASS(ClassGroup = (GrassGame), meta = (BlueprintSpawnableComponent))
class GRASSGAME_API UGrassTrimmerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UGrassTrimmerComponent();

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category = "Trimmer")
    void StartCutting();

    UFUNCTION(BlueprintCallable, Category = "Trimmer")
    void StopCutting();

    UFUNCTION(BlueprintCallable, Category = "Trimmer")
    void SetEquipped(bool bNewEquipped);

    UFUNCTION(BlueprintPure, Category = "Trimmer")
    bool IsCutting() const
    {
        return bRunning && bEquipped;
    }

    UFUNCTION(BlueprintPure, Category = "Trimmer")
    bool IsEquipped() const
    {
        return bEquipped;
    }

    UFUNCTION(BlueprintPure, Category = "Trimmer")
    FVector GetBladeLocation() const;

    UFUNCTION(BlueprintPure, Category = "Trimmer")
    float GetCuttingRadius() const
    {
        return CuttingRadius;
    }

    UFUNCTION(BlueprintPure, Category = "Trimmer")
    AGrassPlot* GetActivePlot() const;

    UPROPERTY(BlueprintAssignable, Category = "Trimmer")
    FTrimmerGrassCut OnGrassCut;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer",
        meta = (ClampMin = "5.0", ClampMax = "60.0"))
    float CuttingRadius = 12.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer")
    FVector HeadOffset = FVector(82.0, 34.0, -84.0);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer")
    FVector HandleOffset = FVector(15.0, 29.0, 18.0);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer",
        meta = (ClampMin = "1.0", ClampMax = "50.0"))
    float MaximumGroundClearance = 15.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer")
    float MaximumContinuousDistance = 150.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trimmer")
    TObjectPtr<UStaticMesh> CylinderMesh;

private:
    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> ToolRoot;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Shaft;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> CuttingHead;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Handle;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> MotorHousing;

    UPROPERTY(Transient)
    TArray<TObjectPtr<AGrassPlot>> Plots;

    TWeakObjectPtr<AGrassPlot> ActivePlot;

    FVector PreviousBladeLocation = FVector::ZeroVector;

    bool bRunning = false;
    bool bEquipped = true;
    bool bHasPreviousLocation = false;

    void BuildToolMesh();
    void RefreshPlots();

    UStaticMeshComponent* CreateToolPart(
        FName ComponentName,
        const FVector& Location,
        const FRotator& Rotation,
        const FVector& Scale);

    bool FindGroundContact(
        const FVector& BladeLocation,
        FVector& OutContact) const;

    void UpdateCutting(const FVector& Contact);
};
