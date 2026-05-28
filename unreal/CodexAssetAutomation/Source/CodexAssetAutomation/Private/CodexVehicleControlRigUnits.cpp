#include "CodexVehicleControlRigUnits.h"

#include "Math/ControlRigMathLibrary.h"
#include "Rigs/RigHierarchy.h"

FRigUnit_CodexVehicleWheelDrive::FRigUnit_CodexVehicleWheelDrive()
    : DriveDistanceCm(0.0f)
    , SteerDegrees(0.0f)
    , WheelRadiusCm(34.0f)
    , WheelFL(TEXT("Wheel_FL"), ERigElementType::Bone)
    , WheelFR(TEXT("Wheel_FR"), ERigElementType::Bone)
    , WheelRL(TEXT("Wheel_RL"), ERigElementType::Bone)
    , WheelRR(TEXT("Wheel_RR"), ERigElementType::Bone)
    , ReferenceWheelFL(FTransform::Identity)
    , ReferenceWheelFR(FTransform::Identity)
    , ReferenceWheelRL(FTransform::Identity)
    , ReferenceWheelRR(FTransform::Identity)
    , Weight(1.0f)
    , bPropagateToChildren(true)
    , CachedWheelFL()
    , CachedWheelFR()
    , CachedWheelRL()
    , CachedWheelRR()
{
}

namespace
{
FTransform CodexVehicleWheelTargetTransform(
    const FTransform& ReferenceTransform,
    const bool bFrontAxle,
    const double SpinDegrees,
    const double SteerDegrees)
{
    FTransform Target = ReferenceTransform;
    const FQuat SpinRotation(FVector::YAxisVector, FMath::DegreesToRadians(SpinDegrees));
    const FQuat SteerRotation = bFrontAxle
        ? FQuat(FVector::UpVector, FMath::DegreesToRadians(SteerDegrees))
        : FQuat::Identity;
    Target.SetRotation((SteerRotation * SpinRotation * ReferenceTransform.GetRotation()).GetNormalized());
    Target.NormalizeRotation();
    return Target;
}

void ApplyCodexVehicleWheelTransform(
    FControlRigExecuteContext& ExecuteContext,
    URigHierarchy* Hierarchy,
    const FRigElementKey& WheelKey,
    FCachedRigElement& CachedWheel,
    const FTransform& ReferenceTransform,
    const bool bFrontAxle,
    const double SpinDegrees,
    const double SteerDegrees,
    const float Weight,
    const bool bPropagateToChildren)
{
    if (!CachedWheel.UpdateCache(WheelKey, Hierarchy))
    {
        UE_CONTROLRIG_RIGUNIT_REPORT_WARNING(TEXT("Vehicle wheel item '%s' is not valid."), *WheelKey.ToString());
        return;
    }

    FTransform TargetTransform = CodexVehicleWheelTargetTransform(ReferenceTransform, bFrontAxle, SpinDegrees, SteerDegrees);
    if (Weight < 1.0f - SMALL_NUMBER)
    {
        TargetTransform = FControlRigMathLibrary::LerpTransform(
            Hierarchy->GetGlobalTransformByIndex(CachedWheel, false),
            TargetTransform,
            Weight);
    }
    Hierarchy->SetGlobalTransformByIndex(CachedWheel, TargetTransform, false, bPropagateToChildren);
}
}

FRigUnit_CodexVehicleWheelDrive_Execute()
{
    DECLARE_SCOPE_HIERARCHICAL_COUNTER_RIGUNIT()

    if (Weight < SMALL_NUMBER)
    {
        return;
    }
    if (WheelRadiusCm <= SMALL_NUMBER)
    {
        UE_CONTROLRIG_RIGUNIT_REPORT_WARNING(TEXT("Vehicle wheel radius must be positive."));
        return;
    }

    URigHierarchy* Hierarchy = ExecuteContext.Hierarchy;
    if (!Hierarchy)
    {
        return;
    }

    const float ClampedWeight = FMath::Clamp(Weight, 0.0f, 1.0f);
    const double SpinDegrees = FMath::RadiansToDegrees(static_cast<double>(DriveDistanceCm) / static_cast<double>(WheelRadiusCm));
    const double ClampedSteerDegrees = FMath::Clamp(static_cast<double>(SteerDegrees), -75.0, 75.0);

    ApplyCodexVehicleWheelTransform(ExecuteContext, Hierarchy, WheelFL, CachedWheelFL, ReferenceWheelFL, true, SpinDegrees, ClampedSteerDegrees, ClampedWeight, bPropagateToChildren);
    ApplyCodexVehicleWheelTransform(ExecuteContext, Hierarchy, WheelFR, CachedWheelFR, ReferenceWheelFR, true, SpinDegrees, ClampedSteerDegrees, ClampedWeight, bPropagateToChildren);
    ApplyCodexVehicleWheelTransform(ExecuteContext, Hierarchy, WheelRL, CachedWheelRL, ReferenceWheelRL, false, SpinDegrees, 0.0, ClampedWeight, bPropagateToChildren);
    ApplyCodexVehicleWheelTransform(ExecuteContext, Hierarchy, WheelRR, CachedWheelRR, ReferenceWheelRR, false, SpinDegrees, 0.0, ClampedWeight, bPropagateToChildren);
}
