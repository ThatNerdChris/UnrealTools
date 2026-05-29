#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

void FillControlRigExpectedSetTransformGoldenPoseComparison(
    const FCodexControlRigExpectedSolve& Expected,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = true;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), TEXT("authored_set_transform_forward_solve_vs_expected_global_transform"));
    OutGoldenPose->SetStringField(TEXT("source"), TEXT("Codex-authored FRigUnit_SetTransform RigVM node compared to URigHierarchy global transform after BeginExecution"));
    OutGoldenPose->SetStringField(TEXT("solve_mode"), Expected.Mode);
    OutGoldenPose->SetStringField(TEXT("target_bone"), Expected.TargetBone.ToString());
    OutGoldenPose->SetArrayField(TEXT("translation_offset"), VectorArray(Expected.TranslationOffset));
    OutGoldenPose->SetObjectField(TEXT("expected_global"), TransformObject(Expected.ExpectedGlobalTransform));
    OutGoldenPose->SetBoolField(TEXT("propagate_to_children"), Expected.bPropagateToChildren);
    OutGoldenPose->SetStringField(TEXT("source_asset"), Expected.SourceAssetPath);
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!Expected.bValid)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), Expected.InvalidReason.IsEmpty() ? TEXT("Expected solve metadata is invalid") : Expected.InvalidReason);
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        return;
    }

    const FRigElementKey TargetKey(Expected.TargetBone, ERigElementType::Bone);
    if (!RuntimeHierarchy->Contains(TargetKey))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), FString::Printf(TEXT("Runtime hierarchy does not contain expected target bone: %s"), *Expected.TargetBone.ToString()));
        OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), 0);
        return;
    }

    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;

    const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(TargetKey);
    const double TranslationDelta = FVector::Dist(RuntimeTransform.GetLocation(), Expected.ExpectedGlobalTransform.GetLocation());
    const double RotationDelta = QuatAngularDistanceDegrees(RuntimeTransform.GetRotation(), Expected.ExpectedGlobalTransform.GetRotation());
    const double ScaleDelta = FVector::Dist(RuntimeTransform.GetScale3D(), Expected.ExpectedGlobalTransform.GetScale3D());
    bOutComparisonPassed = TranslationDelta <= TranslationToleranceCm
        && RotationDelta <= RotationToleranceDegrees
        && ScaleDelta <= ScaleTolerance;

    TArray<TSharedPtr<FJsonValue>> Samples;
    TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
    Sample->SetStringField(TEXT("bone"), Expected.TargetBone.ToString());
    Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
    Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
    Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
    Sample->SetBoolField(TEXT("matches"), bOutComparisonPassed);
    Sample->SetObjectField(TEXT("expected_global"), TransformObject(Expected.ExpectedGlobalTransform));
    Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
    Samples.Add(ObjectValue(Sample));

    TArray<TSharedPtr<FJsonValue>> Mismatches;
    if (!bOutComparisonPassed)
    {
        Mismatches.Add(ObjectValue(Sample));
    }

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), 1);
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), 1);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), 0);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), bOutComparisonPassed ? 0 : 1);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), TranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), RotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), ScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve pose matched the authored expected global transform within tolerance")
            : TEXT("Runtime forward-solve pose did not match the authored expected global transform within tolerance"));
}

void FillControlRigVehicleWheelGoldenPoseComparison(
    const FCodexControlRigVehicleWheelSolve& VehicleSolve,
    UControlRig* RigInstance,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = true;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), VehicleSolve.bDynamicControls
        ? TEXT("dynamic_vehicle_drive_and_steer_control_samples_vs_expected_wheel_transforms")
        : TEXT("authored_vehicle_wheel_spin_steer_forward_solve_vs_expected_global_transforms"));
    OutGoldenPose->SetStringField(TEXT("source"), VehicleSolve.bDynamicControls
        ? TEXT("Codex-authored FRigUnit_CodexVehicleWheelDrive fed by DriveDistanceCm and SteerDegrees controls; each test frame is evaluated through UControlRig and compared to expected wheel transforms")
        : TEXT("Codex-authored FRigUnit_SetTransform nodes for four wheel bones compared to URigHierarchy global transforms after BeginExecution"));
    OutGoldenPose->SetStringField(TEXT("solve_mode"), TEXT("vehicle_wheel_spin_steer"));
    OutGoldenPose->SetNumberField(TEXT("wheel_radius_cm"), VehicleSolve.WheelRadiusCm);
    OutGoldenPose->SetNumberField(TEXT("drive_distance_cm"), VehicleSolve.DriveDistanceCm);
    OutGoldenPose->SetNumberField(TEXT("steer_degrees"), VehicleSolve.SteerDegrees);
    OutGoldenPose->SetNumberField(TEXT("spin_degrees"), VehicleSolve.SpinDegrees);
    OutGoldenPose->SetBoolField(TEXT("dynamic_controls"), VehicleSolve.bDynamicControls);
    OutGoldenPose->SetStringField(TEXT("drive_control_name"), VehicleSolve.DriveControlName.ToString());
    OutGoldenPose->SetStringField(TEXT("steer_control_name"), VehicleSolve.SteerControlName.ToString());
    OutGoldenPose->SetStringField(TEXT("source_asset"), VehicleSolve.SourceAssetPath);
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!VehicleSolve.bValid)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), VehicleSolve.InvalidReason.IsEmpty() ? TEXT("Vehicle wheel solve metadata is invalid") : VehicleSolve.InvalidReason);
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        return;
    }

    if (VehicleSolve.bDynamicControls)
    {
        if (!IsValid(RigInstance))
        {
            OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
            OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig instance was unavailable for dynamic vehicle control samples"));
            return;
        }

        const FRigElementKey DriveControlKey(VehicleSolve.DriveControlName, ERigElementType::Control);
        const FRigElementKey SteerControlKey(VehicleSolve.SteerControlName, ERigElementType::Control);
        const bool bDriveControlFound = RuntimeHierarchy->Contains(DriveControlKey);
        const bool bSteerControlFound = RuntimeHierarchy->Contains(SteerControlKey);
        OutGoldenPose->SetBoolField(TEXT("drive_control_found"), bDriveControlFound);
        OutGoldenPose->SetBoolField(TEXT("steer_control_found"), bSteerControlFound);
        if (!bDriveControlFound || !bSteerControlFound)
        {
            OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
            OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Dynamic vehicle controls were not present in the runtime hierarchy"));
            return;
        }

        TArray<FCodexControlRigVehicleControlSample> ControlSamples;
        ControlSamples.Add({TEXT("forward_left"), VehicleSolve.DriveDistanceCm, VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("reverse_left"), -VehicleSolve.DriveDistanceCm, VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("forward_right"), VehicleSolve.DriveDistanceCm, -VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("reverse_right"), -VehicleSolve.DriveDistanceCm, -VehicleSolve.SteerDegrees});

        int32 ComparedBoneCount = 0;
        int32 MissingExpectedBoneCount = 0;
        int32 MismatchedBoneCount = 0;
        int32 EvaluatedSampleCount = 0;
        double MaxTranslationDelta = 0.0;
        double MaxRotationDelta = 0.0;
        double MaxScaleDelta = 0.0;
        TArray<TSharedPtr<FJsonValue>> Samples;
        TArray<TSharedPtr<FJsonValue>> Mismatches;

        for (const FCodexControlRigVehicleControlSample& ControlSample : ControlSamples)
        {
            RigInstance->SetControlValue<float>(VehicleSolve.DriveControlName, static_cast<float>(ControlSample.DriveDistanceCm), false, FRigControlModifiedContext(), false, false);
            RigInstance->SetControlValue<float>(VehicleSolve.SteerControlName, static_cast<float>(ControlSample.SteerDegrees), false, FRigControlModifiedContext(), false, false);
            RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
            RigInstance->Evaluate_AnyThread();
            ++EvaluatedSampleCount;

            for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
            {
                const FRigElementKey WheelKey(Wheel.Bone, ERigElementType::Bone);
                if (!RuntimeHierarchy->Contains(WheelKey))
                {
                    ++MissingExpectedBoneCount;
                    TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
                    Mismatch->SetStringField(TEXT("frame"), ControlSample.Label);
                    Mismatch->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
                    Mismatch->SetStringField(TEXT("axle"), Wheel.Axle);
                    Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime hierarchy does not contain expected wheel bone"));
                    Mismatches.Add(ObjectValue(Mismatch));
                    continue;
                }

                const bool bFrontAxle = Wheel.Axle.Equals(TEXT("front"), ESearchCase::IgnoreCase);
                const FTransform ExpectedGlobalTransform = BuildVehicleWheelExpectedTransformForValidation(
                    Wheel.ReferenceGlobalTransform,
                    bFrontAxle,
                    VehicleSolve.WheelRadiusCm,
                    ControlSample.DriveDistanceCm,
                    ControlSample.SteerDegrees);
                const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(WheelKey);

                double TranslationDelta = 0.0;
                double RotationDeltaDegrees = 0.0;
                double ScaleDelta = 0.0;
                bool bMatches = false;
                CompareTransforms(
                    ExpectedGlobalTransform,
                    RuntimeTransform,
                    TranslationDelta,
                    RotationDeltaDegrees,
                    ScaleDelta,
                    bMatches);

                ++ComparedBoneCount;
                MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
                MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDeltaDegrees);
                MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);
                if (!bMatches)
                {
                    ++MismatchedBoneCount;
                }

                TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
                Sample->SetStringField(TEXT("frame"), ControlSample.Label);
                Sample->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
                Sample->SetStringField(TEXT("axle"), Wheel.Axle);
                Sample->SetNumberField(TEXT("drive_distance_cm"), ControlSample.DriveDistanceCm);
                Sample->SetNumberField(TEXT("steer_degrees"), ControlSample.SteerDegrees);
                Sample->SetNumberField(TEXT("spin_degrees"), FMath::RadiansToDegrees(ControlSample.DriveDistanceCm / VehicleSolve.WheelRadiusCm));
                Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
                Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDeltaDegrees);
                Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
                Sample->SetBoolField(TEXT("matches"), bMatches);
                Sample->SetObjectField(TEXT("reference_global"), TransformObject(Wheel.ReferenceGlobalTransform));
                Sample->SetObjectField(TEXT("expected_global"), TransformObject(ExpectedGlobalTransform));
                Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
                Samples.Add(ObjectValue(Sample));

                if (!bMatches)
                {
                    Mismatches.Add(ObjectValue(Sample));
                }
            }
        }

        bOutComparisonPassed = EvaluatedSampleCount == ControlSamples.Num()
            && ComparedBoneCount == ControlSamples.Num() * VehicleSolve.Wheels.Num()
            && MissingExpectedBoneCount == 0
            && MismatchedBoneCount == 0;

        OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
        OutGoldenPose->SetNumberField(TEXT("test_frame_count"), ControlSamples.Num());
        OutGoldenPose->SetNumberField(TEXT("evaluated_test_frame_count"), EvaluatedSampleCount);
        OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), ControlSamples.Num() * VehicleSolve.Wheels.Num());
        OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
        OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
        OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
        OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
        OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
        OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
        OutGoldenPose->SetStringField(
            TEXT("reason"),
            bOutComparisonPassed
                ? TEXT("Dynamic vehicle controls matched expected forward, reverse, left, and right wheel spin/steer poses within tolerance")
                : TEXT("Dynamic vehicle controls did not match expected forward, reverse, left, and right wheel spin/steer poses within tolerance"));
        return;
    }

    int32 ComparedBoneCount = 0;
    int32 MissingExpectedBoneCount = 0;
    int32 MismatchedBoneCount = 0;
    double MaxTranslationDelta = 0.0;
    double MaxRotationDelta = 0.0;
    double MaxScaleDelta = 0.0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    TArray<TSharedPtr<FJsonValue>> Mismatches;

    for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
    {
        const FRigElementKey WheelKey(Wheel.Bone, ERigElementType::Bone);
        if (!RuntimeHierarchy->Contains(WheelKey))
        {
            ++MissingExpectedBoneCount;
            TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
            Mismatch->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
            Mismatch->SetStringField(TEXT("axle"), Wheel.Axle);
            Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime hierarchy does not contain expected wheel bone"));
            Mismatches.Add(ObjectValue(Mismatch));
            continue;
        }

        ++ComparedBoneCount;
        const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(WheelKey);
        double TranslationDelta = 0.0;
        double RotationDeltaDegrees = 0.0;
        double ScaleDelta = 0.0;
        bool bMatches = false;
        CompareTransforms(
            Wheel.ExpectedGlobalTransform,
            RuntimeTransform,
            TranslationDelta,
            RotationDeltaDegrees,
            ScaleDelta,
            bMatches);

        MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
        MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDeltaDegrees);
        MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);
        if (!bMatches)
        {
            ++MismatchedBoneCount;
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
        Sample->SetStringField(TEXT("axle"), Wheel.Axle);
        Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
        Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDeltaDegrees);
        Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
        Sample->SetBoolField(TEXT("matches"), bMatches);
        Sample->SetObjectField(TEXT("expected_global"), TransformObject(Wheel.ExpectedGlobalTransform));
        Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
        Samples.Add(ObjectValue(Sample));

        if (!bMatches)
        {
            Mismatches.Add(ObjectValue(Sample));
        }
    }

    bOutComparisonPassed = ComparedBoneCount == VehicleSolve.Wheels.Num()
        && MissingExpectedBoneCount == 0
        && MismatchedBoneCount == 0;

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), VehicleSolve.Wheels.Num());
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve wheel pose matched the authored spin and steering test frame within tolerance")
            : TEXT("Runtime forward-solve wheel pose did not match the authored spin and steering test frame within tolerance"));
}

void FillControlRigNoOpGoldenPoseComparison(
    USkeletalMesh* PreviewMesh,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = false;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), TEXT("no_op_forward_solve_vs_preview_mesh_reference_pose"));
    OutGoldenPose->SetStringField(TEXT("source"), TEXT("USkeletalMesh.GetRefSkeleton component-space ref pose compared to URigHierarchy global transforms after BeginExecution"));
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!IsValid(PreviewMesh))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("not_available"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Control Rig has no resolved preview skeletal mesh, so no reference-pose golden frame is available"));
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        bOutComparisonAvailable = true;
        return;
    }

    const FReferenceSkeleton& RefSkeleton = PreviewMesh->GetRefSkeleton();
    const int32 RefBoneCount = RefSkeleton.GetNum();
    const TArray<FTransform> ExpectedComponentTransforms = BuildReferenceSkeletonComponentTransformsForValidation(RefSkeleton);
    if (RefBoneCount <= 0 || ExpectedComponentTransforms.Num() < RefBoneCount)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Preview skeletal mesh reference pose is empty"));
        bOutComparisonAvailable = true;
        return;
    }

    TMap<FName, FTransform> ExpectedByBoneName;
    ExpectedByBoneName.Reserve(RefBoneCount);
    for (int32 BoneIndex = 0; BoneIndex < RefBoneCount; ++BoneIndex)
    {
        ExpectedByBoneName.Add(RefSkeleton.GetBoneName(BoneIndex), ExpectedComponentTransforms[BoneIndex]);
    }

    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;

    const TArray<FRigElementKey> RuntimeBoneKeys = RuntimeHierarchy->GetBoneKeys(true);
    int32 ComparedBoneCount = 0;
    int32 MissingExpectedBoneCount = 0;
    int32 MismatchedBoneCount = 0;
    double MaxTranslationDelta = 0.0;
    double MaxRotationDelta = 0.0;
    double MaxScaleDelta = 0.0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    TArray<TSharedPtr<FJsonValue>> Mismatches;

    for (const FRigElementKey& RuntimeBoneKey : RuntimeBoneKeys)
    {
        const FTransform* ExpectedTransform = ExpectedByBoneName.Find(RuntimeBoneKey.Name);
        if (!ExpectedTransform)
        {
            ++MissingExpectedBoneCount;
            if (Mismatches.Num() < 16)
            {
                TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
                Mismatch->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
                Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime bone was not found in the preview skeletal mesh reference skeleton"));
                Mismatches.Add(ObjectValue(Mismatch));
            }
            continue;
        }

        ++ComparedBoneCount;
        const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(RuntimeBoneKey);
        const double TranslationDelta = FVector::Dist(RuntimeTransform.GetLocation(), ExpectedTransform->GetLocation());
        const double RotationDelta = QuatAngularDistanceDegrees(RuntimeTransform.GetRotation(), ExpectedTransform->GetRotation());
        const double ScaleDelta = FVector::Dist(RuntimeTransform.GetScale3D(), ExpectedTransform->GetScale3D());
        MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
        MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDelta);
        MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);

        const bool bMatches = TranslationDelta <= TranslationToleranceCm
            && RotationDelta <= RotationToleranceDegrees
            && ScaleDelta <= ScaleTolerance;
        if (!bMatches)
        {
            ++MismatchedBoneCount;
        }

        if (Samples.Num() < 16)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
            Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
            Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
            Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
            Sample->SetBoolField(TEXT("matches"), bMatches);
            Samples.Add(ObjectValue(Sample));
        }

        if (!bMatches && Mismatches.Num() < 16)
        {
            TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
            Mismatch->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
            Mismatch->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
            Mismatch->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
            Mismatch->SetNumberField(TEXT("scale_delta"), ScaleDelta);
            Mismatch->SetObjectField(TEXT("expected_global"), TransformObject(*ExpectedTransform));
            Mismatch->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
            Mismatches.Add(ObjectValue(Mismatch));
        }
    }

    bOutComparisonAvailable = true;
    bOutComparisonPassed = ComparedBoneCount > 0 && MissingExpectedBoneCount == 0 && MismatchedBoneCount == 0;

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetStringField(TEXT("preview_mesh"), PreviewMesh->GetPathName());
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), RefBoneCount);
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeBoneKeys.Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve pose matched the no-op preview reference pose within tolerance")
            : TEXT("Runtime forward-solve pose did not match the no-op preview reference pose within tolerance"));
}

FString TruncatedRigVMDefaultValue(const FString& Value)
{
    constexpr int32 MaxDefaultValueChars = 512;
    if (Value.Len() <= MaxDefaultValueChars)
    {
        return Value;
    }
    return Value.Left(MaxDefaultValueChars) + TEXT("...");
}

TArray<TSharedPtr<FJsonValue>> RigVMPinPathArray(const TArray<URigVMPin*>& Pins, const int32 MaxItems)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    const int32 Count = FMath::Min(Pins.Num(), MaxItems);
    Output.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const URigVMPin* Pin = Pins[Index];
        if (IsValid(Pin))
        {
            Output.Add(StringValue(Pin->GetPinPath(true)));
        }
    }
    return Output;
}

TSharedRef<FJsonObject> RigVMPinObject(const URigVMPin* Pin)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    if (!IsValid(Pin))
    {
        Object->SetStringField(TEXT("status"), TEXT("invalid"));
        return Object;
    }

    const TArray<URigVMPin*> LinkedSourcePins = Pin->GetLinkedSourcePins(false);
    const TArray<URigVMPin*> LinkedTargetPins = Pin->GetLinkedTargetPins(false);
    const FString DefaultValue = Pin->GetDefaultValue();

    Object->SetStringField(TEXT("status"), TEXT("checked"));
    Object->SetStringField(TEXT("name"), Pin->GetName());
    Object->SetStringField(TEXT("path"), Pin->GetPinPath(true));
    Object->SetStringField(TEXT("segment_path"), Pin->GetSegmentPath(true));
    Object->SetStringField(TEXT("display_name"), Pin->GetDisplayName().ToString());
    Object->SetStringField(TEXT("direction"), EnumToString(Pin->GetDirection()));
    Object->SetStringField(TEXT("cpp_type"), Pin->GetCPPType());
    Object->SetStringField(TEXT("default_value"), TruncatedRigVMDefaultValue(DefaultValue));
    Object->SetBoolField(TEXT("has_default_value"), !DefaultValue.IsEmpty());
    Object->SetNumberField(TEXT("linked_source_count"), LinkedSourcePins.Num());
    Object->SetNumberField(TEXT("linked_target_count"), LinkedTargetPins.Num());
    Object->SetArrayField(TEXT("linked_sources"), RigVMPinPathArray(LinkedSourcePins, 8));
    Object->SetArrayField(TEXT("linked_targets"), RigVMPinPathArray(LinkedTargetPins, 8));
    return Object;
}

TSharedRef<FJsonObject> ControlRigRigVMGraphReport(UControlRigBlueprint* ControlRigBlueprint)
{
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("source"), TEXT("URigVMBlueprint::GetRigVMClient, FRigVMClient::GetAllModels, URigVMGraph::GetNodes, and URigVMPin link/default APIs"));

    if (!IsValid(ControlRigBlueprint))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("Asset is not a UControlRigBlueprint"));
        return Report;
    }

    URigVMBlueprint* RigVMBlueprint = Cast<URigVMBlueprint>(ControlRigBlueprint);
    if (!IsValid(RigVMBlueprint))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("Control Rig Blueprint is not a URigVMBlueprint"));
        return Report;
    }

    FRigVMClient* RigVMClient = RigVMBlueprint->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("RigVM client is unavailable"));
        return Report;
    }

    const URigVMGraph* DefaultModel = RigVMClient->GetDefaultModel();
    const TArray<URigVMGraph*> Models = RigVMClient->GetAllModels(false, true);
    TArray<TSharedPtr<FJsonValue>> ModelObjects;
    ModelObjects.Reserve(Models.Num());

    int32 TotalNodeCount = 0;
    int32 TotalUnitNodeCount = 0;
    bool bContainsBeginExecutionUnit = false;
    bool bContainsSetTransformUnit = false;
    bool bContainsGetControlFloatUnit = false;
    bool bContainsCodexVehicleWheelDriveUnit = false;

    for (const URigVMGraph* Model : Models)
    {
        if (!IsValid(Model))
        {
            continue;
        }

        TSharedRef<FJsonObject> ModelObject = MakeShared<FJsonObject>();
        const TArray<URigVMNode*>& Nodes = Model->GetNodes();
        TArray<TSharedPtr<FJsonValue>> NodeObjects;
        const int32 MaxNodesToSample = 64;
        NodeObjects.Reserve(FMath::Min(Nodes.Num(), MaxNodesToSample));

        int32 ModelUnitNodeCount = 0;
        int32 ModelSetTransformNodeCount = 0;
        int32 ModelBeginExecutionNodeCount = 0;
        int32 ModelGetControlFloatNodeCount = 0;
        int32 ModelCodexVehicleWheelDriveNodeCount = 0;

        for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
        {
            const URigVMNode* Node = Nodes[NodeIndex];
            if (!IsValid(Node))
            {
                continue;
            }

            ++TotalNodeCount;

            const URigVMUnitNode* UnitNode = Cast<URigVMUnitNode>(Node);
            UScriptStruct* ScriptStruct = UnitNode ? UnitNode->GetScriptStruct() : nullptr;
            const bool bIsUnitNode = UnitNode != nullptr;
            const bool bIsBeginExecution = ScriptStruct == FRigUnit_BeginExecution::StaticStruct();
            const bool bIsSetTransform = ScriptStruct == FRigUnit_SetTransform::StaticStruct();
            const bool bIsGetControlFloat = ScriptStruct == FRigUnit_GetControlFloat::StaticStruct();
            const bool bIsCodexVehicleWheelDrive = ScriptStruct == FRigUnit_CodexVehicleWheelDrive::StaticStruct();
            if (bIsUnitNode)
            {
                ++TotalUnitNodeCount;
                ++ModelUnitNodeCount;
            }
            if (bIsBeginExecution)
            {
                bContainsBeginExecutionUnit = true;
                ++ModelBeginExecutionNodeCount;
            }
            if (bIsSetTransform)
            {
                bContainsSetTransformUnit = true;
                ++ModelSetTransformNodeCount;
            }
            if (bIsGetControlFloat)
            {
                bContainsGetControlFloatUnit = true;
                ++ModelGetControlFloatNodeCount;
            }
            if (bIsCodexVehicleWheelDrive)
            {
                bContainsCodexVehicleWheelDriveUnit = true;
                ++ModelCodexVehicleWheelDriveNodeCount;
            }

            if (NodeObjects.Num() >= MaxNodesToSample)
            {
                continue;
            }

            TSharedRef<FJsonObject> NodeObject = MakeShared<FJsonObject>();
            NodeObject->SetStringField(TEXT("name"), Node->GetName());
            NodeObject->SetStringField(TEXT("path"), Node->GetNodePath(true));
            NodeObject->SetStringField(TEXT("class"), Node->GetClass() ? Node->GetClass()->GetName() : FString());
            NodeObject->SetStringField(TEXT("title"), Node->GetNodeTitle());
            const FVector2D NodePosition = Node->GetPosition();
            TSharedRef<FJsonObject> PositionObject = MakeShared<FJsonObject>();
            PositionObject->SetNumberField(TEXT("x"), NodePosition.X);
            PositionObject->SetNumberField(TEXT("y"), NodePosition.Y);
            NodeObject->SetObjectField(TEXT("position"), PositionObject);
            NodeObject->SetBoolField(TEXT("is_unit_node"), bIsUnitNode);
            NodeObject->SetBoolField(TEXT("is_begin_execution_unit"), bIsBeginExecution);
            NodeObject->SetBoolField(TEXT("is_set_transform_unit"), bIsSetTransform);
            NodeObject->SetBoolField(TEXT("is_get_control_float_unit"), bIsGetControlFloat);
            NodeObject->SetBoolField(TEXT("is_codex_vehicle_wheel_drive_unit"), bIsCodexVehicleWheelDrive);
            NodeObject->SetStringField(TEXT("script_struct"), ScriptStruct ? ScriptStruct->GetPathName() : FString());
            NodeObject->SetStringField(TEXT("method"), UnitNode ? UnitNode->GetMethodName().ToString() : FString());
            NodeObject->SetStringField(TEXT("event_name"), UnitNode ? UnitNode->GetEventName().ToString() : FString());

            const TArray<URigVMPin*> Pins = Node->GetAllPinsRecursively();
            TArray<TSharedPtr<FJsonValue>> PinObjects;
            const int32 MaxPinsToSample = 96;
            PinObjects.Reserve(FMath::Min(Pins.Num(), MaxPinsToSample));
            int32 PinsWithDefaults = 0;
            int32 PinsWithLinks = 0;
            for (int32 PinIndex = 0; PinIndex < Pins.Num(); ++PinIndex)
            {
                const URigVMPin* Pin = Pins[PinIndex];
                if (!IsValid(Pin))
                {
                    continue;
                }
                if (!Pin->GetDefaultValue().IsEmpty())
                {
                    ++PinsWithDefaults;
                }
                if (Pin->GetLinkedSourcePins(false).Num() > 0 || Pin->GetLinkedTargetPins(false).Num() > 0)
                {
                    ++PinsWithLinks;
                }
                if (PinObjects.Num() < MaxPinsToSample)
                {
                    PinObjects.Add(ObjectValue(RigVMPinObject(Pin)));
                }
            }
            NodeObject->SetNumberField(TEXT("pin_count"), Pins.Num());
            NodeObject->SetNumberField(TEXT("pins_with_default_count"), PinsWithDefaults);
            NodeObject->SetNumberField(TEXT("pins_with_link_count"), PinsWithLinks);
            NodeObject->SetNumberField(TEXT("pin_sample_limit"), MaxPinsToSample);
            NodeObject->SetArrayField(TEXT("pins"), PinObjects);
            NodeObjects.Add(ObjectValue(NodeObject));
        }

        ModelObject->SetStringField(TEXT("name"), Model->GetName());
        ModelObject->SetStringField(TEXT("path"), Model->GetNodePath());
        ModelObject->SetBoolField(TEXT("is_default_model"), Model == DefaultModel);
        ModelObject->SetNumberField(TEXT("node_count"), Nodes.Num());
        ModelObject->SetNumberField(TEXT("unit_node_count"), ModelUnitNodeCount);
        ModelObject->SetNumberField(TEXT("begin_execution_node_count"), ModelBeginExecutionNodeCount);
        ModelObject->SetNumberField(TEXT("set_transform_node_count"), ModelSetTransformNodeCount);
        ModelObject->SetNumberField(TEXT("get_control_float_node_count"), ModelGetControlFloatNodeCount);
        ModelObject->SetNumberField(TEXT("codex_vehicle_wheel_drive_node_count"), ModelCodexVehicleWheelDriveNodeCount);
        ModelObject->SetNumberField(TEXT("node_sample_limit"), MaxNodesToSample);
        ModelObject->SetArrayField(TEXT("nodes"), NodeObjects);
        ModelObjects.Add(ObjectValue(ModelObject));
    }

    Report->SetStringField(TEXT("status"), Models.Num() > 0 ? TEXT("checked") : TEXT("failed"));
    if (Models.Num() <= 0)
    {
        Report->SetStringField(TEXT("reason"), TEXT("RigVM client returned no models"));
    }
    Report->SetNumberField(TEXT("model_count"), Models.Num());
    Report->SetStringField(TEXT("default_model"), IsValid(DefaultModel) ? DefaultModel->GetName() : FString());
    Report->SetNumberField(TEXT("node_count"), TotalNodeCount);
    Report->SetNumberField(TEXT("unit_node_count"), TotalUnitNodeCount);
    Report->SetBoolField(TEXT("contains_begin_execution_unit"), bContainsBeginExecutionUnit);
    Report->SetBoolField(TEXT("contains_set_transform_unit"), bContainsSetTransformUnit);
    Report->SetBoolField(TEXT("contains_get_control_float_unit"), bContainsGetControlFloatUnit);
    Report->SetBoolField(TEXT("contains_codex_vehicle_wheel_drive_unit"), bContainsCodexVehicleWheelDriveUnit);
    Report->SetArrayField(TEXT("models"), ModelObjects);
    Report->SetStringField(TEXT("coverage_note"), TEXT("Persistent RigVM model inventory including unit node structs, selected pin defaults, and direct pin links. Runtime solve behavior is covered separately by pose_tests."));
    return Report;
}

} // namespace CodexAssetAutomation::BPLibraryPrivate
