#include "MowingGrid.h"

bool FMowingGrid::Initialize(
    const FVector2D& InOrigin,
    const FVector2D& InSize,
    double InCellSize)
{
    constexpr int32 MaxCells = 16000000;

    if (InOrigin.ContainsNaN() || InSize.ContainsNaN() ||
        !FMath::IsFinite(InCellSize) || InCellSize <= 0.0 ||
        InSize.X <= 0.0 || InSize.Y <= 0.0)
    {
        return false;
    }

    const double Width = InSize.X / InCellSize;
    const double Height = InSize.Y / InCellSize;

    if (!FMath::IsFinite(Width) || !FMath::IsFinite(Height) ||
        Width > MaxCells || Height > MaxCells)
    {
        return false;
    }

    const int32 Columns = FMath::CeilToInt(Width);
    const int32 Rows = FMath::CeilToInt(Height);
    const int64 Total = static_cast<int64>(Columns) * Rows;

    if (Total <= 0 || Total > MaxCells)
    {
        return false;
    }

    Origin = InOrigin;
    Size = InSize;
    CellSize = InCellSize;
    Resolution = FIntPoint(Columns, Rows);

    CutMask.Init(false, static_cast<int32>(Total));
    ExcludedMask.Init(false, static_cast<int32>(Total));

    CutCells = 0;
    MowableCells = static_cast<int32>(Total);
    return true;
}

void FMowingGrid::Reset()
{
    CutMask.Init(false, CutMask.Num());
    CutCells = 0;
}

int32 FMowingGrid::GetIndex(const FVector2D& Position) const
{
    if (!IsInitialized() || Position.ContainsNaN())
    {
        return INDEX_NONE;
    }

    const FVector2D Local = Position - Origin;
    if (Local.X < 0.0 || Local.Y < 0.0 ||
        Local.X >= Size.X || Local.Y >= Size.Y)
    {
        return INDEX_NONE;
    }

    const int32 X = FMath::Min(
        FMath::FloorToInt(Local.X / CellSize), Resolution.X - 1);
    const int32 Y = FMath::Min(
        FMath::FloorToInt(Local.Y / CellSize), Resolution.Y - 1);

    return Y * Resolution.X + X;
}

bool FMowingGrid::IsCutAt(const FVector2D& Position) const
{
    const int32 Index = GetIndex(Position);
    return Index != INDEX_NONE && CutMask[Index];
}

bool FMowingGrid::IsMowableAt(const FVector2D& Position) const
{
    const int32 Index = GetIndex(Position);
    return Index != INDEX_NONE && !ExcludedMask[Index];
}

double FMowingGrid::GetCompletionPercent() const
{
    if (MowableCells <= 0)
    {
        return 0.0;
    }

    return 100.0 * static_cast<double>(CutCells) / MowableCells;
}

int32 FMowingGrid::CutSweptCircle(
    const FVector2D& Start,
    const FVector2D& End,
    double Radius)
{
    return ApplySweep(Start, End, Radius, false);
}

int32 FMowingGrid::ExcludeCircle(
    const FVector2D& Center,
    double Radius)
{
    return ApplySweep(Center, Center, Radius, true);
}

int32 FMowingGrid::ApplySweep(
    const FVector2D& Start,
    const FVector2D& End,
    double Radius,
    bool bExclude)
{
    if (!IsInitialized() || Start.ContainsNaN() || End.ContainsNaN() ||
        !FMath::IsFinite(Radius) || Radius <= 0.0)
    {
        return 0;
    }

    const FVector2D A = Start - Origin;
    const FVector2D B = End - Origin;
    const FVector2D Segment = B - A;
    const double LengthSquared = Segment.SizeSquared();
    const double RadiusSquared = Radius * Radius;

    if (!FMath::IsFinite(LengthSquared) || !FMath::IsFinite(RadiusSquared))
    {
        return 0;
    }

    const double Left = FMath::Min(A.X, B.X) - Radius;
    const double Right = FMath::Max(A.X, B.X) + Radius;
    const double Bottom = FMath::Min(A.Y, B.Y) - Radius;
    const double Top = FMath::Max(A.Y, B.Y) + Radius;

    if (Right < 0.0 || Top < 0.0 || Left >= Size.X || Bottom >= Size.Y)
    {
        return 0;
    }

    const auto ToCell = [this](double Coordinate, int32 Count)
    {
        const double Clamped = FMath::Clamp(
            Coordinate / CellSize, 0.0, static_cast<double>(Count - 1));
        return FMath::FloorToInt(Clamped);
    };

    const int32 MinX = ToCell(Left, Resolution.X);
    const int32 MaxX = ToCell(Right, Resolution.X);
    const int32 MinY = ToCell(Bottom, Resolution.Y);
    const int32 MaxY = ToCell(Top, Resolution.Y);

    const double InverseLengthSquared =
        LengthSquared > 0.0 ? 1.0 / LengthSquared : 0.0;

    int32 Changed = 0;

    for (int32 Y = MinY; Y <= MaxY; ++Y)
    {
        const double CenterY = 0.5 * (
            Y * CellSize + FMath::Min((Y + 1) * CellSize, Size.Y));

        const int32 RowOffset = Y * Resolution.X;

        for (int32 X = MinX; X <= MaxX; ++X)
        {
            const int32 Index = RowOffset + X;

            if (ExcludedMask[Index] || (!bExclude && CutMask[Index]))
            {
                continue;
            }

            const double CenterX = 0.5 * (
                X * CellSize + FMath::Min((X + 1) * CellSize, Size.X));

            const FVector2D Point(CenterX, CenterY);
            const double T = FMath::Clamp(
                FVector2D::DotProduct(Point - A, Segment) * InverseLengthSquared,
                0.0, 1.0);

            const FVector2D NearestPoint = A + Segment * T;

            if ((Point - NearestPoint).SizeSquared() > RadiusSquared)
            {
                continue;
            }

            if (bExclude)
            {
                ExcludedMask[Index] = true;
                --MowableCells;

                if (CutMask[Index])
                {
                    CutMask[Index] = false;
                    --CutCells;
                }
            }
            else
            {
                CutMask[Index] = true;
                ++CutCells;
            }

            ++Changed;
        }
    }

    return Changed;
}
