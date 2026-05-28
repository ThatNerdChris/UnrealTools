#pragma once

#include "Units/RigUnit.h"
#include "CodexVehicleControlRigUnits.generated.h"

USTRUCT(meta=(DisplayName="Codex Vehicle Wheel Drive", Category="Codex|Vehicle", Keywords="Vehicle,Wheel,Drive,Steer,Car", NodeColor="0.85, 0.05, 0.55", Varying))
struct CODEXASSETAUTOMATION_API FRigUnit_CodexVehicleWheelDrive : public FRigUnitMutable
{
    GENERATED_BODY()

    FRigUnit_CodexVehicleWheelDrive();

    RIGVM_METHOD()
    virtual void Execute() override;

    UPROPERTY(meta=(Input))
    float DriveDistanceCm;

    UPROPERTY(meta=(Input))
    float SteerDegrees;

    UPROPERTY(meta=(Input))
    float WheelRadiusCm;

    UPROPERTY(meta=(Input, ExpandByDefault))
    FRigElementKey WheelFL;

    UPROPERTY(meta=(Input, ExpandByDefault))
    FRigElementKey WheelFR;

    UPROPERTY(meta=(Input, ExpandByDefault))
    FRigElementKey WheelRL;

    UPROPERTY(meta=(Input, ExpandByDefault))
    FRigElementKey WheelRR;

    UPROPERTY(meta=(Input))
    FTransform ReferenceWheelFL;

    UPROPERTY(meta=(Input))
    FTransform ReferenceWheelFR;

    UPROPERTY(meta=(Input))
    FTransform ReferenceWheelRL;

    UPROPERTY(meta=(Input))
    FTransform ReferenceWheelRR;

    UPROPERTY(meta=(Input, UIMin="0.0", UIMax="1.0"))
    float Weight;

    UPROPERTY(meta=(Input))
    bool bPropagateToChildren;

    UPROPERTY()
    FCachedRigElement CachedWheelFL;

    UPROPERTY()
    FCachedRigElement CachedWheelFR;

    UPROPERTY()
    FCachedRigElement CachedWheelRL;

    UPROPERTY()
    FCachedRigElement CachedWheelRR;
};
