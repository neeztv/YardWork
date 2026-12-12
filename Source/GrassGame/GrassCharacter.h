#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GrassCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class GRASSGAME_API AGrassCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AGrassCharacter();

    virtual void PawnClientRestart() override;
    virtual void UnPossessed() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UFUNCTION(BlueprintPure, Category = "Equipment")
    class UGrassTrimmerComponent* GetTrimmer() const
    {
        return Trimmer;
    }

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<class UGrassTrimmerComponent> Trimmer;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> CutAction;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float CuttingWalkSpeed = 175.0f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    float MouseSensitivity = 0.35f;

    UPROPERTY(EditAnywhere, Category = "Camera")
    bool bInvertMouseY = false;

    bool bSprintRequested = false;

    void StartCutting();
    void StopCutting();
    void RefreshMovementSpeed();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float WalkSpeed = 320.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float SprintSpeed = 560.0f;

private:
    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InputMapping;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> GamepadLookAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> JumpAction;

    void CreateInputMapping();
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void GamepadLook(const FInputActionValue& Value);
    void StartSprint();
    void StopSprint();
};
