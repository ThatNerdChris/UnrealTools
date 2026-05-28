#include "CodexVehicleShowcaseDriveComponent.h"

#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ControlRigComponent.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogCodexVehicleShowcaseDrive, Log, All);

UCodexVehicleShowcaseDriveComponent::UCodexVehicleShowcaseDriveComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UCodexVehicleShowcaseDriveComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetDriveState();

    if (UAudioComponent* EngineLoop = FindAudioComponent(EngineLoopAudioComponentName))
    {
        if (!EngineLoop->IsPlaying())
        {
            EngineLoop->Play();
        }
    }
}

void UCodexVehicleShowcaseDriveComponent::ResetDriveState()
{
    AActor* Owner = GetOwner();
    PreviousLocation = Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
    PreviousRotation = Owner ? Owner->GetActorRotation() : FRotator::ZeroRotator;
    AccumulatedDriveDistanceCm = 0.0f;
    CurrentSteerDegrees = 0.0f;
    CurrentSignedSpeedCmPerSecond = 0.0f;
    PreviewTimeSeconds = 0.0f;
    bHasPreviousTransform = Owner != nullptr;
}

void UCodexVehicleShowcaseDriveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    AActor* Owner = GetOwner();
    if (!Owner || DeltaTime <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    if (!bHasPreviousTransform)
    {
        ResetDriveState();
        return;
    }

    const FVector CurrentLocation = Owner->GetActorLocation();
    const FRotator CurrentRotation = Owner->GetActorRotation();
    const FVector DeltaLocation = CurrentLocation - PreviousLocation;
    const float SignedDeltaCm = FVector::DotProduct(DeltaLocation, CurrentRotation.Vector());
    const float YawDeltaDegrees = FRotator::NormalizeAxis(CurrentRotation.Yaw - PreviousRotation.Yaw);
    const bool bObservedMotion = FMath::Abs(SignedDeltaCm) > 0.01f || FMath::Abs(YawDeltaDegrees) > 0.01f;

    if (bObservedMotion)
    {
        AccumulatedDriveDistanceCm += SignedDeltaCm;
        CurrentSignedSpeedCmPerSecond = SignedDeltaCm / DeltaTime;
        CurrentSteerDegrees = FMath::Clamp(YawDeltaDegrees / DeltaTime, -PreviewSteerAmplitudeDegrees, PreviewSteerAmplitudeDegrees);
    }
    else if (bAutoPreviewMotionWhenStationary)
    {
        PreviewTimeSeconds += DeltaTime;
        const float PreviewDelta = PreviewDriveSpeedCmPerSecond * DeltaTime;
        AccumulatedDriveDistanceCm += PreviewDelta;
        CurrentSignedSpeedCmPerSecond = PreviewDriveSpeedCmPerSecond;
        CurrentSteerDegrees = FMath::Sin(PreviewTimeSeconds * 1.35f) * PreviewSteerAmplitudeDegrees;
    }
    else
    {
        CurrentSignedSpeedCmPerSecond = 0.0f;
        CurrentSteerDegrees = 0.0f;
    }

    EnsureControlRigMapped();
    ApplyControlRigState(DeltaTime);
    UpdateAudioCues(DeltaTime, SignedDeltaCm, YawDeltaDegrees);

    PreviousLocation = CurrentLocation;
    PreviousRotation = CurrentRotation;
}

UControlRigComponent* UCodexVehicleShowcaseDriveComponent::FindControlRigComponent() const
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return nullptr;
    }

    TArray<UControlRigComponent*> Components;
    Owner->GetComponents(Components);
    UControlRigComponent* FirstValidComponent = nullptr;
    for (UControlRigComponent* Component : Components)
    {
        if (!IsValid(Component))
        {
            continue;
        }

        if (!FirstValidComponent)
        {
            FirstValidComponent = Component;
        }

        if (ControlRigComponentName.IsNone() || Component->GetFName() == ControlRigComponentName)
        {
            return Component;
        }
    }

    if (!ControlRigComponentName.IsNone() && !bWarnedControlRigComponentFallback)
    {
        UE_LOG(
            LogCodexVehicleShowcaseDrive,
            Warning,
            TEXT("Actor %s has no ControlRigComponent named %s; %s"),
            *Owner->GetName(),
            *ControlRigComponentName.ToString(),
            FirstValidComponent ? TEXT("using the first valid ControlRigComponent fallback") : TEXT("no valid ControlRigComponent is available"));
        bWarnedControlRigComponentFallback = true;
    }
    return FirstValidComponent;
}

USkeletalMeshComponent* UCodexVehicleShowcaseDriveComponent::FindSkeletalMeshComponent() const
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return nullptr;
    }

    TArray<USkeletalMeshComponent*> Components;
    Owner->GetComponents(Components);
    USkeletalMeshComponent* FirstValidComponent = nullptr;
    for (USkeletalMeshComponent* Component : Components)
    {
        if (!IsValid(Component))
        {
            continue;
        }

        if (!FirstValidComponent)
        {
            FirstValidComponent = Component;
        }

        if (SkeletalMeshComponentName.IsNone() || Component->GetFName() == SkeletalMeshComponentName)
        {
            return Component;
        }
    }

    if (!SkeletalMeshComponentName.IsNone() && !bWarnedSkeletalMeshComponentFallback)
    {
        UE_LOG(
            LogCodexVehicleShowcaseDrive,
            Warning,
            TEXT("Actor %s has no SkeletalMeshComponent named %s; %s"),
            *Owner->GetName(),
            *SkeletalMeshComponentName.ToString(),
            FirstValidComponent ? TEXT("using the first valid SkeletalMeshComponent fallback") : TEXT("no valid SkeletalMeshComponent is available"));
        bWarnedSkeletalMeshComponentFallback = true;
    }
    return FirstValidComponent;
}

UAudioComponent* UCodexVehicleShowcaseDriveComponent::FindAudioComponent(FName ComponentName) const
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return nullptr;
    }

    TArray<UAudioComponent*> Components;
    Owner->GetComponents(Components);
    for (UAudioComponent* Component : Components)
    {
        if (IsValid(Component) && Component->GetFName() == ComponentName)
        {
            return Component;
        }
    }
    return nullptr;
}

void UCodexVehicleShowcaseDriveComponent::EnsureControlRigMapped()
{
    if (bMappedRigToMesh)
    {
        return;
    }

    UControlRigComponent* RigComponent = FindControlRigComponent();
    USkeletalMeshComponent* MeshComponent = FindSkeletalMeshComponent();
    if (!IsValid(RigComponent) || !IsValid(MeshComponent))
    {
        return;
    }

    RigComponent->Initialize();
    RigComponent->ClearMappedElements();
    RigComponent->AddMappedCompleteSkeletalMesh(MeshComponent, EControlRigComponentMapDirection::Output);
    bMappedRigToMesh = true;
}

void UCodexVehicleShowcaseDriveComponent::ApplyControlRigState(float DeltaTime)
{
    UControlRigComponent* RigComponent = FindControlRigComponent();
    if (!IsValid(RigComponent))
    {
        return;
    }

    RigComponent->SetControlFloat(DriveDistanceControlName, AccumulatedDriveDistanceCm);
    RigComponent->SetControlFloat(SteerControlName, CurrentSteerDegrees);
    RigComponent->Update(DeltaTime);
}

void UCodexVehicleShowcaseDriveComponent::UpdateAudioCues(float DeltaTime, float SignedDeltaCm, float YawDeltaDegrees)
{
    const float SpeedMagnitude = FMath::Abs(CurrentSignedSpeedCmPerSecond);
    if (UAudioComponent* EngineLoop = FindAudioComponent(EngineLoopAudioComponentName))
    {
        if (!EngineLoop->IsPlaying())
        {
            EngineLoop->Play();
        }
        EngineLoop->SetPitchMultiplier(FMath::Clamp(0.82f + SpeedMagnitude / 620.0f, 0.82f, 1.45f));
        EngineLoop->SetVolumeMultiplier(FMath::Clamp(0.32f + SpeedMagnitude / 800.0f, 0.32f, 0.82f));
    }

    if (SignedDeltaCm > 8.0f && SpeedMagnitude > 85.0f)
    {
        if (UAudioComponent* Acceleration = FindAudioComponent(AccelerationAudioComponentName))
        {
            if (!Acceleration->IsPlaying())
            {
                Acceleration->Play();
            }
        }
    }
    if (SignedDeltaCm < -6.0f || CurrentSignedSpeedCmPerSecond < -40.0f)
    {
        if (UAudioComponent* Brake = FindAudioComponent(BrakeAudioComponentName))
        {
            if (!Brake->IsPlaying())
            {
                Brake->Play();
            }
        }
    }
    if (FMath::Abs(CurrentSteerDegrees) > FMath::Max(10.0f, PreviewSteerAmplitudeDegrees * 0.65f) || FMath::Abs(YawDeltaDegrees / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER)) > 16.0f)
    {
        if (UAudioComponent* HardTurn = FindAudioComponent(HardTurnAudioComponentName))
        {
            if (!HardTurn->IsPlaying())
            {
                HardTurn->Play();
            }
        }
    }
}
