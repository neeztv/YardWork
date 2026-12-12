#include "GrassCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Mowing/GrassTrimmerComponent.h"

AGrassCharacter::AGrassCharacter()
{
    GetCapsuleComponent()->InitCapsuleSize(38.0f, 90.0f);

    Trimmer = CreateDefaultSubobject<UGrassTrimmerComponent>(TEXT("Trimmer"));

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> CharacterMesh(
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));

    static ConstructorHelpers::FClassFinder<UAnimInstance> CharacterAnimation(
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));

    if (CharacterMesh.Succeeded())
    {
        GetMesh()->SetSkeletalMesh(CharacterMesh.Object);
        GetMesh()->SetCastShadow(true);
    }

    if (CharacterAnimation.Succeeded())
    {
        GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
        GetMesh()->SetAnimInstanceClass(CharacterAnimation.Class);
    }

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxAcceleration = 1500.0f;
    Movement->BrakingDecelerationWalking = 1800.0f;
    Movement->GroundFriction = 8.0f;
    Movement->JumpZVelocity = 420.0f;
    Movement->AirControl = 0.25f;

    GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 360.0f;
    CameraBoom->TargetOffset = FVector(0.0f, 0.0f, 62.0f);
    CameraBoom->SocketOffset = FVector(0.0f, 38.0f, 0.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize = 12.0f;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 14.0f;
    CameraBoom->CameraLagMaxDistance = 30.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 85.0f;
}

void AGrassCharacter::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

    if (Controller && IsLocallyControlled())
    {
        FRotator InitialView = Controller->GetControlRotation();
        InitialView.Pitch = -18.0f;
        Controller->SetControlRotation(InitialView);
    }
}

void AGrassCharacter::CreateInputMapping()
{
    if (InputMapping)
    {
        return;
    }

    InputMapping = NewObject<UInputMappingContext>(this);

    auto MakeAction = [this](EInputActionValueType Type)
    {
        UInputAction* Action = NewObject<UInputAction>(this);
        Action->ValueType = Type;
        return Action;
    };

    MoveAction = MakeAction(EInputActionValueType::Axis2D);
    LookAction = MakeAction(EInputActionValueType::Axis2D);
    GamepadLookAction = MakeAction(EInputActionValueType::Axis2D);
    SprintAction = MakeAction(EInputActionValueType::Boolean);
    JumpAction = MakeAction(EInputActionValueType::Boolean);
    CutAction = MakeAction(EInputActionValueType::Boolean);

    InputMapping->MapKey(CutAction, EKeys::LeftMouseButton);
    InputMapping->MapKey(CutAction, EKeys::Gamepad_RightTrigger);

    MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;

    auto MapMovement = [this](FKey Key, bool bVertical, bool bNegative)
    {
        FEnhancedActionKeyMapping& Mapping = InputMapping->MapKey(MoveAction, Key);

        if (bNegative)
        {
            Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));
        }

        if (bVertical)
        {
            UInputModifierSwizzleAxis* Swizzle =
                NewObject<UInputModifierSwizzleAxis>(InputMapping);
            Swizzle->Order = EInputAxisSwizzle::YXZ;
            Mapping.Modifiers.Add(Swizzle);
        }
    };

    MapMovement(EKeys::W, true, false);
    MapMovement(EKeys::S, true, true);
    MapMovement(EKeys::A, false, true);
    MapMovement(EKeys::D, false, false);

    auto MapStick = [this](UInputAction* Action, FKey Key)
    {
        FEnhancedActionKeyMapping& Mapping = InputMapping->MapKey(Action, Key);
        UInputModifierDeadZone* DeadZone =
            NewObject<UInputModifierDeadZone>(InputMapping);
        DeadZone->LowerThreshold = 0.16f;
        DeadZone->UpperThreshold = 0.98f;
        Mapping.Modifiers.Add(DeadZone);
    };

    MapStick(MoveAction, EKeys::Gamepad_Left2D);
    MapStick(GamepadLookAction, EKeys::Gamepad_Right2D);

    InputMapping->MapKey(LookAction, EKeys::Mouse2D);
    InputMapping->MapKey(SprintAction, EKeys::LeftShift);
    InputMapping->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
    InputMapping->MapKey(JumpAction, EKeys::SpaceBar);
    InputMapping->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
}

void AGrassCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();
    CreateInputMapping();

    APlayerController* PC = Cast<APlayerController>(Controller);
    if (!PC || !PC->GetLocalPlayer())
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* Subsystem =
        ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
            PC->GetLocalPlayer());

    if (Subsystem)
    {
        Subsystem->RemoveMappingContext(InputMapping);
        Subsystem->AddMappingContext(InputMapping, 0);
    }

    StopSprint();
}

void AGrassCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    CreateInputMapping();

    UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!ensureMsgf(Input, TEXT("GrassCharacter requires EnhancedInputComponent")))
    {
        return;
    }

    Input->BindAction(MoveAction, ETriggerEvent::Triggered,
        this, &AGrassCharacter::Move);
    Input->BindAction(LookAction, ETriggerEvent::Triggered,
        this, &AGrassCharacter::Look);
    Input->BindAction(GamepadLookAction, ETriggerEvent::Triggered,
        this, &AGrassCharacter::GamepadLook);
    Input->BindAction(SprintAction, ETriggerEvent::Started,
        this, &AGrassCharacter::StartSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Completed,
        this, &AGrassCharacter::StopSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Canceled,
        this, &AGrassCharacter::StopSprint);
    Input->BindAction(JumpAction, ETriggerEvent::Started,
        this, &ACharacter::Jump);
    Input->BindAction(JumpAction, ETriggerEvent::Completed,
        this, &ACharacter::StopJumping);
    Input->BindAction(JumpAction, ETriggerEvent::Canceled,
        this, &ACharacter::StopJumping);

    Input->BindAction(CutAction, ETriggerEvent::Started,
        this, &AGrassCharacter::StartCutting);
    Input->BindAction(CutAction, ETriggerEvent::Completed,
        this, &AGrassCharacter::StopCutting);
    Input->BindAction(CutAction, ETriggerEvent::Canceled,
        this, &AGrassCharacter::StopCutting);
}

void AGrassCharacter::UnPossessed()
{
    StopCutting();
    StopSprint();

    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
        {
            if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
                ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
            {
                if (InputMapping)
                {
                    Subsystem->RemoveMappingContext(InputMapping);
                }
            }
        }
    }

    Super::UnPossessed();
}

void AGrassCharacter::StartCutting()
{
    if (!Trimmer || !Trimmer->IsEquipped())
    {
        return;
    }

    Trimmer->StartCutting();
    RefreshMovementSpeed();
}

void AGrassCharacter::StopCutting()
{
    if (Trimmer)
    {
        Trimmer->StopCutting();
    }

    RefreshMovementSpeed();
}

void AGrassCharacter::RefreshMovementSpeed()
{
    GetCharacterMovement()->MaxWalkSpeed =
        Trimmer && Trimmer->IsCutting()
            ? CuttingWalkSpeed
            : (bSprintRequested ? SprintSpeed : WalkSpeed);
}

void AGrassCharacter::Move(const FInputActionValue& Value)
{
    if (!Controller)
    {
        return;
    }

    FVector2D Axis = Value.Get<FVector2D>();
    if (Axis.SizeSquared() > 1.0)
    {
        Axis.Normalize();
    }

    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    const FRotationMatrix Rotation(YawRotation);

    AddMovementInput(Rotation.GetUnitAxis(EAxis::X), Axis.Y);
    AddMovementInput(Rotation.GetUnitAxis(EAxis::Y), Axis.X);
}

void AGrassCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X * MouseSensitivity);
    AddControllerPitchInput(Axis.Y * MouseSensitivity * (bInvertMouseY ? -1.0f : 1.0f));
}

void AGrassCharacter::GamepadLook(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    const float DeltaSeconds = GetWorld()->GetDeltaSeconds();

    AddControllerYawInput(Axis.X * 150.0f * DeltaSeconds);
    AddControllerPitchInput(Axis.Y * 110.0f * DeltaSeconds);
}

void AGrassCharacter::StartSprint()
{
    bSprintRequested = true;
    RefreshMovementSpeed();
}

void AGrassCharacter::StopSprint()
{
    bSprintRequested = false;
    RefreshMovementSpeed();
}
