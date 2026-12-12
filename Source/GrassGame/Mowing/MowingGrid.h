#pragma once

#include "CoreMinimal.h"

class GRASSGAME_API FMowingGrid
{
public:
    bool Initialize(
        const FVector2D& InOrigin,
        const FVector2D& InSize,
        double InCellSize = 5.0);

    void Reset();

    int32 CutSweptCircle(
        const FVector2D& Start,
        const FVector2D& End,
        double Radius);

    int32 ExcludeCircle(
        const FVector2D& Center,
        double Radius);

    bool IsCutAt(const FVector2D& Position) const;
    bool IsMowableAt(const FVector2D& Position) const;

    double GetCompletionPercent() const;

    bool IsComplete(double Threshold = 98.0) const
    {
        return MowableCells > 0 && GetCompletionPercent() >= Threshold;
    }

    int32 GetCutCellCount() const
    {
        return CutCells;
    }

    int32 GetMowableCellCount() const
    {
        return MowableCells;
    }

    FIntPoint GetResolution() const
    {
        return Resolution;
    }

    double GetCellSize() const
    {
        return CellSize;
    }

    FVector2D GetOrigin() const
    {
        return Origin;
    }

    FVector2D GetSize() const
    {
        return Size;
    }

    bool IsInitialized() const
    {
        return Resolution.X > 0 && Resolution.Y > 0;
    }

    const TBitArray<>& GetCutMask() const
    {
        return CutMask;
    }

    const TBitArray<>& GetExcludedMask() const
    {
        return ExcludedMask;
    }

private:
    FVector2D Origin = FVector2D::ZeroVector;
    FVector2D Size = FVector2D::ZeroVector;
    FIntPoint Resolution = FIntPoint::ZeroValue;
    double CellSize = 5.0;

    TBitArray<> CutMask;
    TBitArray<> ExcludedMask;

    int32 CutCells = 0;
    int32 MowableCells = 0;

    int32 GetIndex(const FVector2D& Position) const;

    int32 ApplySweep(
        const FVector2D& Start,
        const FVector2D& End,
        double Radius,
        bool bExclude);
};
