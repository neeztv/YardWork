#include "Mowing/MowingGrid.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FGrassGridInitializationTest,
    "GrassGame.Mowing.Initialization",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrassGridInitializationTest::RunTest(const FString& Parameters)
{
    FMowingGrid Grid;

    TestFalse(TEXT("Empty grid is not initialized"), Grid.IsInitialized());
    TestFalse(TEXT("Empty grid is not complete"), Grid.IsComplete());

    TestFalse(TEXT("Zero cell size rejected"),
        Grid.Initialize(FVector2D::ZeroVector, FVector2D(100, 100), 0.0));

    TestFalse(TEXT("Negative size rejected"),
        Grid.Initialize(FVector2D::ZeroVector, FVector2D(-100, 100), 5.0));

    TestFalse(TEXT("Excessive allocation rejected"),
        Grid.Initialize(FVector2D::ZeroVector, FVector2D(100000, 100000), 1.0));

    TestTrue(TEXT("Garden initializes"),
        Grid.Initialize(FVector2D(-1000, -1000), FVector2D(2000, 2000), 5.0));

    TestEqual(TEXT("Grid width"), Grid.GetResolution().X, 400);
    TestEqual(TEXT("Grid height"), Grid.GetResolution().Y, 400);
    TestEqual(TEXT("Initial mowable cells"), Grid.GetMowableCellCount(), 160000);
    TestEqual(TEXT("Initial cut count"), Grid.GetCutCellCount(), 0);
    TestEqual(TEXT("Initial percentage"), Grid.GetCompletionPercent(), 0.0);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FGrassGridContinuousSweepTest,
    "GrassGame.Mowing.ContinuousSweep",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrassGridContinuousSweepTest::RunTest(const FString& Parameters)
{
    FMowingGrid SingleSweep;
    FMowingGrid MultipleSweeps;

    SingleSweep.Initialize(FVector2D::ZeroVector, FVector2D(2000, 2000), 5.0);
    MultipleSweeps.Initialize(FVector2D::ZeroVector, FVector2D(2000, 2000), 5.0);

    const FVector2D Start(100, 500);
    const FVector2D End(1900, 500);

    const int32 FirstCut = SingleSweep.CutSweptCircle(Start, End, 25.0);

    TestTrue(TEXT("Sweep cuts grass"), FirstCut > 0);
    TestTrue(TEXT("Start is cut"), SingleSweep.IsCutAt(Start));
    TestTrue(TEXT("Middle is cut"), SingleSweep.IsCutAt(FVector2D(1000, 500)));
    TestTrue(TEXT("End is cut"), SingleSweep.IsCutAt(End));

    TestFalse(TEXT("Grass outside blade stays untouched"),
        SingleSweep.IsCutAt(FVector2D(1000, 550)));

    TestEqual(TEXT("Repeated sweep does not count twice"),
        SingleSweep.CutSweptCircle(Start, End, 25.0), 0);

    TestEqual(TEXT("Reverse sweep does not count twice"),
        SingleSweep.CutSweptCircle(End, Start, 25.0), 0);

    for (int32 Step = 0; Step < 180; ++Step)
    {
        const FVector2D A(100 + Step * 10, 500);
        const FVector2D B(110 + Step * 10, 500);
        MultipleSweeps.CutSweptCircle(A, B, 25.0);
    }

    TestEqual(TEXT("Frame subdivision preserves cut count"),
        SingleSweep.GetCutCellCount(), MultipleSweeps.GetCutCellCount());

    TestTrue(TEXT("Frame subdivision preserves exact mask"),
        SingleSweep.GetCutMask() == MultipleSweeps.GetCutMask());

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FGrassGridObstacleTest,
    "GrassGame.Mowing.Obstacles",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrassGridObstacleTest::RunTest(const FString& Parameters)
{
    FMowingGrid Grid;
    Grid.Initialize(FVector2D::ZeroVector, FVector2D(100, 100), 5.0);

    const FVector2D Center(50, 50);
    const int32 Excluded = Grid.ExcludeCircle(Center, 15.0);

    TestTrue(TEXT("Obstacle excludes cells"), Excluded > 0);
    TestEqual(TEXT("Mowable area accounts for obstacle"),
        Grid.GetMowableCellCount(), 400 - Excluded);

    TestEqual(TEXT("Duplicate obstacle is ignored"),
        Grid.ExcludeCircle(Center, 15.0), 0);

    TestFalse(TEXT("Obstacle is not mowable"), Grid.IsMowableAt(Center));

    Grid.CutSweptCircle(Center, Center, 200.0);

    TestFalse(TEXT("Obstacle cannot be cut"), Grid.IsCutAt(Center));
    TestEqual(TEXT("All reachable grass cut"),
        Grid.GetCutCellCount(), Grid.GetMowableCellCount());

    TestEqual(TEXT("Completion excludes obstacle"),
        Grid.GetCompletionPercent(), 100.0);

    Grid.Reset();

    TestEqual(TEXT("Reset clears cut count"), Grid.GetCutCellCount(), 0);
    TestEqual(TEXT("Reset preserves obstacles"),
        Grid.GetMowableCellCount(), 400 - Excluded);

    TestFalse(TEXT("Obstacle remains after reset"), Grid.IsMowableAt(Center));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FGrassGridCompletionTest,
    "GrassGame.Mowing.CompletionThreshold",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrassGridCompletionTest::RunTest(const FString& Parameters)
{
    FMowingGrid Grid;
    Grid.Initialize(FVector2D::ZeroVector, FVector2D(100, 100), 10.0);

    for (int32 Index = 0; Index < 97; ++Index)
    {
        const FVector2D Center(
            (Index % 10) * 10.0 + 5.0,
            (Index / 10) * 10.0 + 5.0);

        Grid.CutSweptCircle(Center, Center, 1.0);
    }

    TestEqual(TEXT("Exactly 97 percent"),
        Grid.GetCompletionPercent(), 97.0);
    TestFalse(TEXT("97 percent is insufficient"), Grid.IsComplete());

    const FVector2D Next(75, 95);
    Grid.CutSweptCircle(Next, Next, 1.0);

    TestEqual(TEXT("Exactly 98 percent"),
        Grid.GetCompletionPercent(), 98.0);
    TestTrue(TEXT("98 percent completes job"), Grid.IsComplete());

    TestFalse(TEXT("100 percent requirement not yet met"),
        Grid.IsComplete(100.0));

    Grid.CutSweptCircle(FVector2D(50, 50), FVector2D(50, 50), 100.0);

    TestEqual(TEXT("Completion capped at 100 percent"),
        Grid.GetCompletionPercent(), 100.0);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FGrassGridBoundsTest,
    "GrassGame.Mowing.Bounds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrassGridBoundsTest::RunTest(const FString& Parameters)
{
    FMowingGrid Grid;
    Grid.Initialize(FVector2D(-100, -100), FVector2D(200, 200), 5.0);

    TestEqual(TEXT("Outside sweep ignored"),
        Grid.CutSweptCircle(FVector2D(500, 500), FVector2D(800, 800), 10.0), 0);

    TestEqual(TEXT("Negative radius ignored"),
        Grid.CutSweptCircle(FVector2D::ZeroVector, FVector2D::ZeroVector, -1.0), 0);

    TestEqual(TEXT("Zero radius ignored"),
        Grid.CutSweptCircle(FVector2D::ZeroVector, FVector2D::ZeroVector, 0.0), 0);

    TestTrue(TEXT("Crossing boundary cuts inside garden"),
        Grid.CutSweptCircle(FVector2D(-500, 0), FVector2D(500, 0), 10.0) > 0);

    TestTrue(TEXT("Center along sweep is cut"),
        Grid.IsCutAt(FVector2D::ZeroVector));

    TestFalse(TEXT("Outside query never returns cut"),
        Grid.IsCutAt(FVector2D(100, 0)));

    TestFalse(TEXT("Outside query is not mowable"),
        Grid.IsMowableAt(FVector2D(-101, 0)));

    TestTrue(TEXT("Minimum boundary is included"),
        Grid.IsMowableAt(FVector2D(-100, -100)));

    TestTrue(TEXT("Cut count stays in bounds"),
        Grid.GetCutCellCount() <= Grid.GetMowableCellCount());

    return true;
}

#endif
