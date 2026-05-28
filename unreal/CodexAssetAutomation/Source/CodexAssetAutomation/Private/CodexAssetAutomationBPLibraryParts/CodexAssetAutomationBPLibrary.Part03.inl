    {
        const UEdGraph* Graph = GraphPtr.Get();
        if (!Graph)
        {
            continue;
        }
        TSharedRef<FJsonObject> GraphObject = MakeShared<FJsonObject>();
        GraphObject->SetStringField(TEXT("kind"), Kind);
        GraphObject->SetStringField(TEXT("name"), Graph->GetName());
        GraphObject->SetStringField(TEXT("schema"), Graph->Schema ? Graph->Schema->GetClass()->GetName() : FString());
        GraphObject->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());
        OutGraphs.Add(ObjectValue(GraphObject));
    }
}

TArray<TSharedPtr<FJsonValue>> RigKeySampleArray(const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16)
{
    TArray<TSharedPtr<FJsonValue>> Values;
    const int32 Count = FMath::Min(Keys.Num(), MaxCount);
    Values.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        Values.Add(StringValue(Keys[Index].ToString()));
    }
    return Values;
}

TSharedRef<FJsonObject> RigKeySummaryObject(const TArray<FRigElementKey>& Keys, const int32 MaxSampleCount = 16)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("status"), TEXT("checked"));
    Object->SetNumberField(TEXT("count"), Keys.Num());
    Object->SetNumberField(TEXT("sample_limit"), MaxSampleCount);
    Object->SetArrayField(TEXT("sample"), RigKeySampleArray(Keys, MaxSampleCount));
    return Object;
}

TArray<TSharedPtr<FJsonValue>> RigControlDetailArray(URigHierarchy* Hierarchy, const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16)
{
    TArray<TSharedPtr<FJsonValue>> Values;
    if (!IsValid(Hierarchy))
    {
        return Values;
    }

    const int32 Count = FMath::Min(Keys.Num(), MaxCount);
    Values.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FRigElementKey& Key = Keys[Index];
        const FRigControlElement* ControlElement = Hierarchy->Find<FRigControlElement>(Key);

        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        Object->SetStringField(TEXT("key"), Key.ToString());
        Object->SetStringField(TEXT("name"), Key.Name.ToString());
        Object->SetStringField(TEXT("parent_key"), Hierarchy->GetFirstParent(Key).ToString());
        Object->SetBoolField(TEXT("found"), ControlElement != nullptr);

        if (ControlElement != nullptr)
        {
            const FRigControlSettings& Settings = ControlElement->Settings;
            Object->SetStringField(TEXT("animation_type"), EnumToString(Settings.AnimationType));
            Object->SetStringField(TEXT("control_type"), EnumToString(Settings.ControlType));
            Object->SetStringField(TEXT("display_name"), Settings.DisplayName.ToString());
            Object->SetStringField(TEXT("primary_axis"), EnumToString(Settings.PrimaryAxis));
            Object->SetBoolField(TEXT("shape_visible"), Settings.bShapeVisible);
            Object->SetStringField(TEXT("shape_visibility"), EnumToString(Settings.ShapeVisibility));
            Object->SetStringField(TEXT("shape_name"), Settings.ShapeName.ToString());
            Object->SetArrayField(TEXT("shape_color_rgba"), LinearColorArray(Settings.ShapeColor));
            Object->SetBoolField(TEXT("supports_shape"), Settings.SupportsShape());
            Object->SetBoolField(TEXT("is_visible"), Settings.IsVisible());
            Object->SetBoolField(TEXT("is_animatable"), Settings.IsAnimatable());
            Object->SetBoolField(TEXT("is_transient_control"), Settings.bIsTransientControl);
            Object->SetBoolField(TEXT("group_with_parent_control"), Settings.bGroupWithParentControl);
            Object->SetObjectField(TEXT("initial_global_offset"), TransformObject(Hierarchy->GetGlobalControlOffsetTransform(Key, true)));
            Object->SetObjectField(TEXT("current_global_offset"), TransformObject(Hierarchy->GetGlobalControlOffsetTransform(Key, false)));
            Object->SetObjectField(TEXT("initial_local_shape"), TransformObject(Hierarchy->GetLocalControlShapeTransformByIndex(Hierarchy->GetIndex(Key), true)));
            Object->SetObjectField(TEXT("current_local_shape"), TransformObject(Hierarchy->GetLocalControlShapeTransformByIndex(Hierarchy->GetIndex(Key), false)));
            Object->SetObjectField(TEXT("initial_global_shape"), TransformObject(Hierarchy->GetGlobalControlShapeTransform(Key, true)));
            Object->SetObjectField(TEXT("current_global_shape"), TransformObject(Hierarchy->GetGlobalControlShapeTransform(Key, false)));
        }

        Values.Add(ObjectValue(Object));
    }
    return Values;
}

FString SoftObjectPathString(const FSoftObjectPath& Path)
{
    return Path.IsNull() ? FString() : Path.ToString();
}

void AppendRigTransformSamples(
    URigHierarchy* Hierarchy,
    const TArray<FRigElementKey>& Keys,
    const FString& Phase,
    const FString& ElementSet,
    TArray<TSharedPtr<FJsonValue>>& OutSamples,
    int32& OutSampledTransformCount,
    int32& OutInvalidTransformCount,
    const int32 MaxSampleCount = 8)
{
    if (!IsValid(Hierarchy))
    {
        return;
    }

    const int32 Count = FMath::Min(Keys.Num(), MaxSampleCount);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FRigElementKey& Key = Keys[Index];
        const FTransform LocalTransform = Hierarchy->GetLocalTransform(Key);
        const FTransform GlobalTransform = Hierarchy->GetGlobalTransform(Key);
        const bool bLocalInvalid = LocalTransform.ContainsNaN() || !LocalTransform.IsValid();
        const bool bGlobalInvalid = GlobalTransform.ContainsNaN() || !GlobalTransform.IsValid();

        OutSampledTransformCount += 2;
        if (bLocalInvalid)
        {
            ++OutInvalidTransformCount;
        }
        if (bGlobalInvalid)
        {
            ++OutInvalidTransformCount;
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetStringField(TEXT("phase"), Phase);
        Sample->SetStringField(TEXT("element_set"), ElementSet);
        Sample->SetStringField(TEXT("key"), Key.ToString());
        Sample->SetObjectField(TEXT("local"), TransformObject(LocalTransform));
        Sample->SetObjectField(TEXT("global"), TransformObject(GlobalTransform));
        Sample->SetBoolField(TEXT("valid"), !bLocalInvalid && !bGlobalInvalid);
        OutSamples.Add(ObjectValue(Sample));
    }
}

TArray<FTransform> BuildReferenceSkeletonComponentTransformsForValidation(const FReferenceSkeleton& RefSkeleton)
{
    const TArray<FTransform>& LocalTransforms = RefSkeleton.GetRefBonePose();
    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(LocalTransforms.Num());
    for (int32 BoneIndex = 0; BoneIndex < LocalTransforms.Num(); ++BoneIndex)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalTransforms[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalTransforms[BoneIndex];
    }
    return ComponentTransforms;
}

double QuatAngularDistanceDegrees(const FQuat& A, const FQuat& B)
{
    const FQuat NormalizedA = A.GetNormalized();
    const FQuat NormalizedB = B.GetNormalized();
    const double Dot = FMath::Abs(
        static_cast<double>(NormalizedA.X) * static_cast<double>(NormalizedB.X)
        + static_cast<double>(NormalizedA.Y) * static_cast<double>(NormalizedB.Y)
        + static_cast<double>(NormalizedA.Z) * static_cast<double>(NormalizedB.Z)
        + static_cast<double>(NormalizedA.W) * static_cast<double>(NormalizedB.W));
    return FMath::RadiansToDegrees(2.0 * FMath::Acos(FMath::Clamp(Dot, 0.0, 1.0)));
}

bool IsFiniteValidTransform(const FTransform& Transform)
{
    return !Transform.ContainsNaN() && Transform.IsValid()
        && FMath::IsFinite(Transform.GetLocation().X)
        && FMath::IsFinite(Transform.GetLocation().Y)
        && FMath::IsFinite(Transform.GetLocation().Z)
        && FMath::IsFinite(Transform.GetScale3D().X)
        && FMath::IsFinite(Transform.GetScale3D().Y)
        && FMath::IsFinite(Transform.GetScale3D().Z);
}

bool IsPositiveScaleTransform(const FTransform& Transform)
{
    const FVector Scale = Transform.GetScale3D();
    return Scale.X > UE_KINDA_SMALL_NUMBER
        && Scale.Y > UE_KINDA_SMALL_NUMBER
        && Scale.Z > UE_KINDA_SMALL_NUMBER;
}

void CompareTransforms(
    const FTransform& Expected,
    const FTransform& Actual,
    double& OutTranslationDelta,
    double& OutRotationDeltaDegrees,
    double& OutScaleDelta,
    bool& bOutMatches)
{
    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;
    OutTranslationDelta = FVector::Dist(Expected.GetLocation(), Actual.GetLocation());
    OutRotationDeltaDegrees = QuatAngularDistanceDegrees(Expected.GetRotation(), Actual.GetRotation());
    OutScaleDelta = FVector::Dist(Expected.GetScale3D(), Actual.GetScale3D());
    bOutMatches = OutTranslationDelta <= TranslationToleranceCm
        && OutRotationDeltaDegrees <= RotationToleranceDegrees
        && OutScaleDelta <= ScaleTolerance;
}

FTransform BuildVehicleWheelExpectedTransformForValidation(
    const FTransform& ReferenceGlobalTransform,
    const bool bFrontAxle,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees)
{
    FTransform ExpectedGlobalTransform = ReferenceGlobalTransform;
    const double SpinDegrees = FMath::RadiansToDegrees(DriveDistanceCm / WheelRadiusCm);
    const FQuat SpinRotation(FVector::YAxisVector, FMath::DegreesToRadians(SpinDegrees));
    const FQuat SteerRotation = bFrontAxle
        ? FQuat(FVector::UpVector, FMath::DegreesToRadians(SteerDegrees))
        : FQuat::Identity;
    ExpectedGlobalTransform.SetRotation((SteerRotation * SpinRotation * ReferenceGlobalTransform.GetRotation()).GetNormalized());
    ExpectedGlobalTransform.NormalizeRotation();
    return ExpectedGlobalTransform;
}

struct FCodexControlRigExpectedSolve
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    FString Mode;
    FName TargetBone;
    FVector TranslationOffset = FVector::ZeroVector;
    FTransform ExpectedGlobalTransform = FTransform::Identity;
    bool bPropagateToChildren = true;
    FString SourceAssetPath;
};

struct FCodexControlRigVehicleWheelSample
{
    FName Bone;
    FString Axle;
    FTransform ReferenceGlobalTransform = FTransform::Identity;
    FTransform ExpectedGlobalTransform = FTransform::Identity;
};

struct FCodexControlRigVehicleWheelSolve
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    double WheelRadiusCm = 0.0;
    double DriveDistanceCm = 0.0;
    double SteerDegrees = 0.0;
    double SpinDegrees = 0.0;
    bool bDynamicControls = false;
    FName DriveControlName;
    FName SteerControlName;
    TArray<FCodexControlRigVehicleWheelSample> Wheels;
    FString SourceAssetPath;
};

struct FCodexControlRigVehicleControlSample
{
    FString Label;
    double DriveDistanceCm = 0.0;
    double SteerDegrees = 0.0;
};

struct FCodexControlRigControlFixture
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    FString Fixture;
    FName ControlName;
    FName TargetBone;
    FString ControlType;
    bool bShapeVisible = false;
    FString ShapeName;
    FString ShapeColor;
    FTransform ShapeTransform = FTransform::Identity;
    bool bShapeTransformPresent = false;
    FString SourceAssetPath;
};

bool ControlRigBlueprintHasShapeNameStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FString& ShapeName,
    FString& OutReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (ShapeName.IsEmpty())
    {
        OutReason = TEXT("Shape name is empty");
        return false;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSoftObjectPtr<UControlRigShapeLibrary>> ShapeLibraries = ControlRigBlueprint->GetShapeLibraries();
    int32 LoadedLibraryCount = 0;
    for (TSoftObjectPtr<UControlRigShapeLibrary>& ShapeLibraryPtr : ShapeLibraries)
    {
        UControlRigShapeLibrary* ShapeLibrary = ShapeLibraryPtr.IsValid() ? ShapeLibraryPtr.Get() : ShapeLibraryPtr.LoadSynchronous();
        if (IsValid(ShapeLibrary))
        {
            ++LoadedLibraryCount;
        }
    }

    TMap<FString, FString> LibraryNameMap;
    if (UControlRigShapeLibrary::GetShapeByName(FName(*ShapeName), ShapeLibraries, LibraryNameMap, false) == nullptr)
    {
        OutReason = FString::Printf(TEXT("Shape '%s' was not found in %d loaded Control Rig shape libraries"), *ShapeName, LoadedLibraryCount);
        return false;
    }
    OutReason = FString::Printf(TEXT("Shape '%s' resolved in loaded Control Rig shape libraries"), *ShapeName);
    return true;
#else
    OutReason = TEXT("Shape-library lookup requires editor-only data");
    return false;
#endif
}

FString GetAssetMetadataValue(const UObject* Asset, const TCHAR* Key)
{
#if WITH_METADATA
    if (IsValid(Asset))
    {
        if (UPackage* Package = Asset->GetOutermost())
        {
            if (const FString* Value = Package->GetMetaData().FindValue(Asset, Key))
            {
                return *Value;
            }
        }
    }
#endif
    return FString();
}

bool ImportTransformText(const FString& Text, FTransform& OutTransform)
{
    OutTransform = FTransform::Identity;
    if (Text.IsEmpty())
    {
        return false;
    }
    return TBaseStructure<FTransform>::Get()->ImportText(
        *Text,
        &OutTransform,
        nullptr,
        PPF_None,
        nullptr,
        TBaseStructure<FTransform>::Get()->GetName(),
        true) != nullptr;
}

FCodexControlRigExpectedSolve ReadControlRigExpectedSolveMetadata(const UObject* Asset)
{
    FCodexControlRigExpectedSolve Expected;
    Expected.Mode = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSolveMode"));
    if (Expected.Mode.IsEmpty())
    {
        return Expected;
    }

    Expected.bPresent = true;
    if (Expected.Mode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase)
        || Expected.Mode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase))
    {
        Expected.bPresent = false;
        return Expected;
    }
    if (!Expected.Mode.Equals(TEXT("expected_set_transform"), ESearchCase::IgnoreCase))
    {
        Expected.InvalidReason = FString::Printf(TEXT("Unsupported CodexControlRigSolveMode metadata: %s"), *Expected.Mode);
        return Expected;
    }

    const FString TargetBone = GetAssetMetadataValue(Asset, TEXT("CodexControlRigTargetBone"));
    if (TargetBone.IsEmpty())
    {
        Expected.InvalidReason = TEXT("CodexControlRigTargetBone metadata is missing");
        return Expected;
    }
    Expected.TargetBone = FName(*TargetBone);

    const FString TranslationOffsetText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigTranslationOffset"));
    if (!Expected.TranslationOffset.InitFromString(TranslationOffsetText))
    {
        Expected.InvalidReason = FString::Printf(TEXT("CodexControlRigTranslationOffset metadata could not be parsed: %s"), *TranslationOffsetText);
        return Expected;
    }

    const FString ExpectedTransformText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigExpectedGlobalTransform"));
    if (!ImportTransformText(ExpectedTransformText, Expected.ExpectedGlobalTransform))
    {
        Expected.InvalidReason = FString::Printf(TEXT("CodexControlRigExpectedGlobalTransform metadata could not be parsed: %s"), *ExpectedTransformText);
        return Expected;
    }

    const FString PropagateText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigPropagateToChildren"));
    Expected.bPropagateToChildren = !PropagateText.Equals(TEXT("false"), ESearchCase::IgnoreCase);
    Expected.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSourceAsset"));
    Expected.bValid = true;
    return Expected;
}

bool TryParseMetadataDouble(const FString& Text, double& OutValue)
{
    OutValue = 0.0;
    if (Text.IsEmpty())
    {
        return false;
    }
    OutValue = FCString::Atod(*Text);
    return FMath::IsFinite(OutValue);
}

FCodexControlRigVehicleWheelSolve ReadControlRigVehicleWheelSolveMetadata(const UObject* Asset)
{
    FCodexControlRigVehicleWheelSolve Solve;
    const FString Mode = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSolveMode"));
    if (!Mode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase)
        && !Mode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase))
    {
        return Solve;
    }

    Solve.bPresent = true;
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleWheelRadiusCm")), Solve.WheelRadiusCm)
        || Solve.WheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleWheelRadiusCm metadata is missing, invalid, or non-positive");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDriveDistanceCm")), Solve.DriveDistanceCm)
        || FMath::Abs(Solve.DriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleDriveDistanceCm metadata is missing, invalid, or zero");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSteerDegrees")), Solve.SteerDegrees)
        || FMath::Abs(Solve.SteerDegrees) > 75.0)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleSteerDegrees metadata is missing, invalid, or outside +/-75 degrees");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSpinDegrees")), Solve.SpinDegrees))
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleSpinDegrees metadata is missing or invalid");
        return Solve;
    }
    Solve.bDynamicControls = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDynamicControls")).Equals(TEXT("true"), ESearchCase::IgnoreCase);
    if (Solve.bDynamicControls)
    {
        const FString DriveControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDriveControlName"));
        if (DriveControlName.IsEmpty())
        {
            Solve.InvalidReason = TEXT("CodexControlRigVehicleDriveControlName metadata is missing for dynamic vehicle solve");
            return Solve;
        }
        Solve.DriveControlName = FName(*DriveControlName);

        const FString SteerControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSteerControlName"));
        if (SteerControlName.IsEmpty())
        {
            Solve.InvalidReason = TEXT("CodexControlRigVehicleSteerControlName metadata is missing for dynamic vehicle solve");
            return Solve;
        }
        Solve.SteerControlName = FName(*SteerControlName);
    }

    const FString WheelCountText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleWheelCount"));
    const int32 WheelCount = FCString::Atoi(*WheelCountText);
    if (WheelCount <= 0 || WheelCount > 8)
    {
        Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheelCount metadata is invalid: %s"), *WheelCountText);
        return Solve;
    }

    for (int32 Index = 0; Index < WheelCount; ++Index)
    {
        FCodexControlRigVehicleWheelSample Sample;
        const FString BoneName = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index));
        if (BoneName.IsEmpty())
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone metadata is missing"), Index);
            return Solve;
        }
        Sample.Bone = FName(*BoneName);
        Sample.Axle = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index));
        if (!Sample.Axle.Equals(TEXT("front"), ESearchCase::IgnoreCase)
            && !Sample.Axle.Equals(TEXT("rear"), ESearchCase::IgnoreCase))
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle metadata must be front or rear"), Index);
            return Solve;
        }
        const FString ReferenceTransformText = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform"), Index));
        if (!ReferenceTransformText.IsEmpty())
        {
            if (!ImportTransformText(ReferenceTransformText, Sample.ReferenceGlobalTransform))
            {
                Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform metadata could not be parsed: %s"), Index, *ReferenceTransformText);
                return Solve;
            }
            Sample.ReferenceGlobalTransform.NormalizeRotation();
        }
        else if (Solve.bDynamicControls)
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform metadata is missing for dynamic vehicle solve"), Index);
            return Solve;
        }
        const FString ExpectedTransformText = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index));
        if (!ImportTransformText(ExpectedTransformText, Sample.ExpectedGlobalTransform))
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform metadata could not be parsed: %s"), Index, *ExpectedTransformText);
            return Solve;
        }
        Sample.ExpectedGlobalTransform.NormalizeRotation();
        if (ReferenceTransformText.IsEmpty())
        {
            Sample.ReferenceGlobalTransform = Sample.ExpectedGlobalTransform;
        }
        Solve.Wheels.Add(Sample);
    }

    Solve.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSourceAsset"));
    Solve.bValid = true;
    return Solve;
}

FCodexControlRigControlFixture ReadControlRigControlFixtureMetadata(const UObject* Asset)
{
    FCodexControlRigControlFixture Fixture;
    Fixture.Fixture = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlFixture"));
    if (Fixture.Fixture.IsEmpty())
    {
        return Fixture;
    }

    Fixture.bPresent = true;
    if (!Fixture.Fixture.Equals(TEXT("source_fk_control"), ESearchCase::IgnoreCase))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("Unsupported CodexControlRigControlFixture metadata: %s"), *Fixture.Fixture);
        return Fixture;
    }

    const FString ControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlName"));
    if (ControlName.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlName metadata is missing");
        return Fixture;
    }
    Fixture.ControlName = FName(*ControlName);

    const FString TargetBone = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlTargetBone"));
    if (TargetBone.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlTargetBone metadata is missing");
        return Fixture;
    }
    Fixture.TargetBone = FName(*TargetBone);

    Fixture.ControlType = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlType"));
    if (Fixture.ControlType.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlType metadata is missing");
        return Fixture;
    }

    Fixture.bShapeVisible = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeVisible")).Equals(TEXT("true"), ESearchCase::IgnoreCase);
    Fixture.ShapeName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeName"));
    Fixture.ShapeColor = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeColor"));
    if (Fixture.ShapeName.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlShapeName metadata is missing");
        return Fixture;
    }
    if (Fixture.ShapeColor.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlShapeColor metadata is missing");
        return Fixture;
    }

    const FString ShapeTransformText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeTransform"));
    if (!ImportTransformText(ShapeTransformText, Fixture.ShapeTransform))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("CodexControlRigControlShapeTransform metadata could not be parsed: %s"), *ShapeTransformText);
        return Fixture;
    }
    Fixture.ShapeTransform.NormalizeRotation();
    Fixture.bShapeTransformPresent = true;
    if (!IsFiniteValidTransform(Fixture.ShapeTransform) || !IsPositiveScaleTransform(Fixture.ShapeTransform))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("CodexControlRigControlShapeTransform metadata is not finite, valid, positive-scale transform: %s"), *ShapeTransformText);
        return Fixture;
    }

    Fixture.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlSourceAsset"));
    Fixture.bValid = true;
    return Fixture;
}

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
