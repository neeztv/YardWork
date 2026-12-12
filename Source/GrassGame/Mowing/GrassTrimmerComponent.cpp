#include "GrassTrimmerComponent.h"

#include "GrassPlot.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

UGrassTrimmerComponent::UGrassTrimmerComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

    if (Cylinder.Succeeded())
    {
        CylinderMesh = Cylinder.Object;
    }
}

void UGrassTrimmerComponent::BeginPlay()
{
    Super::BeginPlay();

    BuildToolMesh();
    RefreshPlots();
    SetComponentTickEnabled(false);
}

UStaticMeshComponent* UGrassTrimmerComponent::CreateToolPart(
    FName ComponentName,
    const FVector& Location,
    const FRotator& Rotation,
    const FVector& Scale)
{
    AActor* Owner = GetOwner();

    if (!Owner || !ToolRoot || !CylinderMesh)
    {
        return nullptr;
    }

    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(
        Owner, ComponentName);

    Owner->AddInstanceComponent(Part);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetupAttachment(ToolRoot);
    Part->SetStaticMesh(CylinderMesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeRotation(Rotation);
    Part->SetRelativeScale3D(Scale);
    Part->RegisterComponent();

    return Part;
}

void UGrassTrimmerComponent::BuildToolMesh()
{
    AActor* Owner = GetOwner();

    if (!Owner || !Owner->GetRootComponent() || !CylinderMesh)
    {
        return;
    }

    ToolRoot = NewObject<USceneComponent>(Owner, TEXT("TrimmerRoot"));
    Owner->AddInstanceComponent(ToolRoot);
    ToolRoot->SetMobility(EComponentMobility::Movable);
    ToolRoot->SetupAttachment(Owner->GetRootComponent());
    ToolRoot->RegisterComponent();

    const FVector ShaftDirection = HeadOffset - HandleOffset;
    const FVector ShaftCenter = (HeadOffset + HandleOffset) * 0.5;
    const FRotator ShaftRotation =
        FRotationMatrix::MakeFromZ(ShaftDirection).Rotator();

    Shaft = CreateToolPart(
        TEXT("TrimmerShaft"),
        ShaftCenter,
        ShaftRotation,
        FVector(0.026, 0.026, ShaftDirection.Size() / 100.0));

    CuttingHead = CreateToolPart(
        TEXT("TrimmerCuttingHead"),
        HeadOffset,
        FRotator::ZeroRotator,
        FVector(CuttingRadius * 0.02, CuttingRadius * 0.02, 0.035));

    Handle = CreateToolPart(
        TEXT("TrimmerHandle"),
        HandleOffset,
        FRotator(0.0, 0.0, 90.0),
        FVector(0.036, 0.036, 0.25));

    MotorHousing = CreateToolPart(
        TEXT("TrimmerMotor"),
        HandleOffset - ShaftDirection.GetSafeNormal() * 13.0,
        ShaftRotation,
        FVector(0.12, 0.12, 0.24));

    ToolRoot->SetVisibility(bEquipped, true);
}

void UGrassTrimmerComponent::RefreshPlots()
{
    Plots.Reset();

    if (!GetWorld())
    {
        return;
    }

    for (TActorIterator<AGrassPlot> It(GetWorld()); It; ++It)
    {
        if (IsValid(*It))
        {
            Plots.Add(*It);
        }
    }
}

void UGrassTrimmerComponent::StartCutting()
{
    if (!bEquipped || bRunning)
    {
        return;
    }

    if (Plots.IsEmpty())
    {
        RefreshPlots();
    }

    bRunning = true;
    bHasPreviousLocation = false;
    SetComponentTickEnabled(true);
}

void UGrassTrimmerComponent::StopCutting()
{
    bRunning = false;
    bHasPreviousLocation = false;
    SetComponentTickEnabled(false);
}

void UGrassTrimmerComponent::SetEquipped(bool bNewEquipped)
{
    if (!bNewEquipped)
    {
        StopCutting();
    }

    bEquipped = bNewEquipped;

    if (ToolRoot)
    {
        ToolRoot->SetVisibility(bEquipped, true);
    }
}

FVector UGrassTrimmerComponent::GetBladeLocation() const
{
    if (CuttingHead)
    {
        return CuttingHead->GetComponentLocation();
    }

    const AActor* Owner = GetOwner();
    return Owner
        ? Owner->GetActorTransform().TransformPosition(HeadOffset)
        : FVector::ZeroVector;
}

AGrassPlot* UGrassTrimmerComponent::GetActivePlot() const
{
    return ActivePlot.Get();
}

bool UGrassTrimmerComponent::FindGroundContact(
    const FVector& BladeLocation,
    FVector& OutContact) const
{
    const AActor* Owner = GetOwner();
    UWorld* World = GetWorld();

    if (!Owner || !World)
    {
        return false;
    }

    if (const ACharacter* Character = Cast<ACharacter>(Owner))
    {
        if (!Character->GetCharacterMovement()->IsMovingOnGround())
        {
            return false;
        }
    }

    FCollisionQueryParams Query(
        SCENE_QUERY_STAT(GrassTrimmerGround), false, Owner);

    FHitResult Hit;

    const FVector Start = BladeLocation + FVector::UpVector * 8.0;
    const FVector End = BladeLocation -
        FVector::UpVector * MaximumGroundClearance;

    if (!World->LineTraceSingleByChannel(
        Hit, Start, End, ECC_Visibility, Query))
    {
        return false;
    }

    if (Hit.ImpactNormal.Z < 0.65)
    {
        return false;
    }

    const FVector HandleLocation =
        Owner->GetActorTransform().TransformPosition(HandleOffset);

    FHitResult Obstruction;

    if (World->LineTraceSingleByChannel(
        Obstruction, HandleLocation, BladeLocation, ECC_Visibility, Query))
    {
        return false;
    }

    OutContact = Hit.ImpactPoint;
    return true;
}

void UGrassTrimmerComponent::UpdateCutting(const FVector& Contact)
{
    const bool bContinuous = bHasPreviousLocation &&
        FVector::DistSquared(PreviousBladeLocation, Contact) <=
        FMath::Square(MaximumContinuousDistance);

    const FVector Start = bContinuous
        ? PreviousBladeLocation
        : Contact;

    if (bContinuous && FVector::DistSquared(Start, Contact) < 0.0625)
    {
        return;
    }

    int32 TotalChanged = 0;
    ActivePlot.Reset();

    for (AGrassPlot* Plot : Plots)
    {
        if (!IsValid(Plot))
        {
            continue;
        }

        const int32 Changed = Plot->CutGrass(
            Start, Contact, CuttingRadius);

        if (Changed > 0 || Plot->ContainsWorldPoint(Contact))
        {
            ActivePlot = Plot;
        }

        TotalChanged += Changed;
    }

    if (TotalChanged > 0)
    {
        OnGrassCut.Broadcast(TotalChanged, Contact);
    }

    PreviousBladeLocation = Contact;
    bHasPreviousLocation = true;
}

void UGrassTrimmerComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!IsCutting())
    {
        return;
    }

    if (CuttingHead)
    {
        CuttingHead->AddLocalRotation(
            FRotator(0.0, DeltaTime * 1800.0, 0.0));
    }

    FVector Contact;

    if (!FindGroundContact(GetBladeLocation(), Contact))
    {
        bHasPreviousLocation = false;
        ActivePlot.Reset();
        return;
    }

    UpdateCutting(Contact);
}
