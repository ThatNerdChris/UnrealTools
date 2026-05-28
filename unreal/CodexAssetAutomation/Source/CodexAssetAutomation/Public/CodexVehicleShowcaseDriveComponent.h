#pragma once

#include "Components/ActorComponent.h"
#include "CodexVehicleShowcaseDriveComponent.generated.h"

class UAudioComponent;
class UControlRigComponent;
class USkeletalMeshComponent;

UCLASS(ClassGroup = (Codex), meta = (BlueprintSpawnableComponent))
class CODEXASSETAUTOMATION_API UCodexVehicleShowcaseDriveComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCodexVehicleShowcaseDriveComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName SkeletalMeshComponentName = TEXT("CarMesh");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName ControlRigComponentName = TEXT("VehicleControlRig");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName EngineLoopAudioComponentName = TEXT("EngineLoopAudio");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName AccelerationAudioComponentName = TEXT("AccelerationAudio");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName BrakeAudioComponentName = TEXT("BrakeAudio");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName HardTurnAudioComponentName = TEXT("HardTurnAudio");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName DriveDistanceControlName = TEXT("DriveDistanceCm");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    FName SteerControlName = TEXT("SteerDegrees");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle", meta = (ClampMin = "1.0"))
    float WheelRadiusCm = 34.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle")
    bool bAutoPreviewMotionWhenStationary = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle", meta = (ClampMin = "0.0"))
    float PreviewDriveSpeedCmPerSecond = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex Vehicle", meta = (ClampMin = "0.0", ClampMax = "55.0"))
    float PreviewSteerAmplitudeDegrees = 26.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Codex Vehicle")
    float AccumulatedDriveDistanceCm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Codex Vehicle")
    float CurrentSteerDegrees = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Codex Vehicle")
    float CurrentSignedSpeedCmPerSecond = 0.0f;

    UFUNCTION(BlueprintCallable, Category = "Codex Vehicle")
    void ResetDriveState();

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    FVector PreviousLocation = FVector::ZeroVector;
    FRotator PreviousRotation = FRotator::ZeroRotator;
    float PreviewTimeSeconds = 0.0f;
    bool bHasPreviousTransform = false;
    bool bMappedRigToMesh = false;
    mutable bool bWarnedControlRigComponentFallback = false;
    mutable bool bWarnedSkeletalMeshComponentFallback = false;

    UControlRigComponent* FindControlRigComponent() const;
    USkeletalMeshComponent* FindSkeletalMeshComponent() const;
    UAudioComponent* FindAudioComponent(FName ComponentName) const;
    void EnsureControlRigMapped();
    void ApplyControlRigState(float DeltaTime);
    void UpdateAudioCues(float DeltaTime, float SignedDeltaCm, float YawDeltaDegrees);
};
