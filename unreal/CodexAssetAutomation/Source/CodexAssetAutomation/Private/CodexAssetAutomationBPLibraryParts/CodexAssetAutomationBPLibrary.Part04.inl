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

void AddControlRigBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!IsValid(Blueprint))
    {
        SetUnknownField(Object, TEXT("graph"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("rigvm_graph"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("compile_status"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("pose_tests"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        return;
    }

    TArray<TSharedPtr<FJsonValue>> Graphs;
#if WITH_EDITORONLY_DATA
    AppendBlueprintGraphs(Blueprint->UbergraphPages, TEXT("ubergraph"), Graphs);
    AppendBlueprintGraphs(Blueprint->FunctionGraphs, TEXT("function"), Graphs);
    AppendBlueprintGraphs(Blueprint->DelegateSignatureGraphs, TEXT("delegate_signature"), Graphs);
    AppendBlueprintGraphs(Blueprint->MacroGraphs, TEXT("macro"), Graphs);
    AppendBlueprintGraphs(Blueprint->EventGraphs, TEXT("event"), Graphs);
#endif

    TSharedRef<FJsonObject> Graph = MakeShared<FJsonObject>();
    Graph->SetStringField(TEXT("status"), TEXT("checked"));
    Graph->SetStringField(TEXT("source"), TEXT("UBlueprint editor graph arrays"));
    Graph->SetNumberField(TEXT("graph_count"), Graphs.Num());
    Graph->SetArrayField(TEXT("graphs"), Graphs);
    Graph->SetStringField(TEXT("coverage_note"), TEXT("Blueprint graph inventory; deeper RigVM node traversal is a separate runtime extractor."));
    Object->SetObjectField(TEXT("graph"), Graph);

    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(Asset);
    Object->SetObjectField(TEXT("rigvm_graph"), ControlRigRigVMGraphReport(ControlRigBlueprint));

    TSharedRef<FJsonObject> HierarchyObject = MakeShared<FJsonObject>();
    if (!IsValid(ControlRigBlueprint))
    {
        HierarchyObject->SetStringField(TEXT("status"), TEXT("failed"));
        HierarchyObject->SetStringField(TEXT("reason"), TEXT("Asset is not a UControlRigBlueprint"));
    }
    else if (URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy())
    {
        const TArray<FRigElementKey> BoneKeys = Hierarchy->GetBoneKeys(true);
        const TArray<FRigElementKey> NullKeys = Hierarchy->GetNullKeys(true);
        const TArray<FRigElementKey> ControlKeys = Hierarchy->GetControlKeys(true);
        const TArray<FRigElementKey> CurveKeys = Hierarchy->GetCurveKeys();
        const TArray<FRigElementKey> ReferenceKeys = Hierarchy->GetReferenceKeys(true);
        const TArray<FRigElementKey> ConnectorKeys = Hierarchy->GetConnectorKeys(true);
        const TArray<FRigElementKey> SocketKeys = Hierarchy->GetSocketKeys(true);
        const TArray<FRigElementKey> RootKeys = Hierarchy->GetRootElementKeys();

        const TSoftObjectPtr<UObject>& SourceHierarchyImport = ControlRigBlueprint->GetSourceHierarchyImport();
        const TSoftObjectPtr<UObject>& SourceCurveImport = ControlRigBlueprint->GetSourceCurveImport();
        const TSoftObjectPtr<USkeletalMesh>& PreviewSkeletalMesh = ControlRigBlueprint->GetPreviewSkeletalMesh();
        UObject* ResolvedSourceHierarchy = SourceHierarchyImport.Get();
        UObject* ResolvedSourceCurve = SourceCurveImport.Get();
        USkeletalMesh* ResolvedPreviewMesh = ControlRigBlueprint->GetPreviewMesh();

        HierarchyObject->SetStringField(TEXT("status"), TEXT("checked"));
        HierarchyObject->SetStringField(TEXT("source"), TEXT("UControlRigBlueprint::GetHierarchy and URigHierarchy typed key APIs"));
        HierarchyObject->SetNumberField(TEXT("total_count"), Hierarchy->Num());
        HierarchyObject->SetObjectField(TEXT("bones"), RigKeySummaryObject(BoneKeys));
        HierarchyObject->SetObjectField(TEXT("nulls"), RigKeySummaryObject(NullKeys));
        TSharedRef<FJsonObject> ControlsObject = RigKeySummaryObject(ControlKeys);
        ControlsObject->SetArrayField(TEXT("details"), RigControlDetailArray(Hierarchy, ControlKeys));
        HierarchyObject->SetObjectField(TEXT("controls"), ControlsObject);
        HierarchyObject->SetObjectField(TEXT("curves"), RigKeySummaryObject(CurveKeys));
        HierarchyObject->SetObjectField(TEXT("references"), RigKeySummaryObject(ReferenceKeys));
        HierarchyObject->SetObjectField(TEXT("connectors"), RigKeySummaryObject(ConnectorKeys));
        HierarchyObject->SetObjectField(TEXT("sockets"), RigKeySummaryObject(SocketKeys));
        HierarchyObject->SetObjectField(TEXT("roots"), RigKeySummaryObject(RootKeys));
        HierarchyObject->SetStringField(TEXT("source_hierarchy_import"), SoftObjectPathString(SourceHierarchyImport.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("source_curve_import"), SoftObjectPathString(SourceCurveImport.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("preview_skeletal_mesh"), SoftObjectPathString(PreviewSkeletalMesh.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("resolved_source_hierarchy_import"), IsValid(ResolvedSourceHierarchy) ? ResolvedSourceHierarchy->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("resolved_source_curve_import"), IsValid(ResolvedSourceCurve) ? ResolvedSourceCurve->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("resolved_preview_mesh"), IsValid(ResolvedPreviewMesh) ? ResolvedPreviewMesh->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("coverage_note"), TEXT("Persistent hierarchy inventory from the loaded Control Rig Blueprint; runtime initialization and event evaluation are covered by pose_tests."));
    }
    else
    {
        HierarchyObject->SetStringField(TEXT("status"), TEXT("failed"));
        HierarchyObject->SetStringField(TEXT("reason"), TEXT("UControlRigBlueprint::GetHierarchy returned null"));
    }
    Object->SetObjectField(TEXT("hierarchy"), HierarchyObject);

    const bool bHasGeneratedClass = Blueprint->GeneratedClass != nullptr;
    const bool bGeneratedClassIsModularRig = bHasGeneratedClass && Blueprint->GeneratedClass->IsChildOf(UModularRig::StaticClass());
    const FString BlueprintStatus = BlueprintStatusToString(static_cast<EBlueprintStatus>(Blueprint->Status.GetValue()));
    Object->SetStringField(TEXT("parent_class"), IsValid(Blueprint->ParentClass) ? Blueprint->ParentClass->GetPathName() : FString());
    Object->SetBoolField(TEXT("generated_class_is_modular_rig"), bGeneratedClassIsModularRig);
    Object->SetStringField(TEXT("compile_status"), (bHasGeneratedClass && Blueprint->Status.GetValue() != BS_Error) ? TEXT("passed") : TEXT("failed"));
    Object->SetStringField(TEXT("blueprint_status"), BlueprintStatus);
    Object->SetStringField(TEXT("generated_class"), bHasGeneratedClass ? Blueprint->GeneratedClass->GetPathName() : FString());

    bool bInstantiated = false;
    bool bGeneratedClassAbstract = false;
    bool bGeneratedClassIsControlRig = false;
    bool bInitialized = false;
    bool bRequestedInit = false;
    bool bAppliedPreviewInitialTransforms = false;
    bool bRuntimeHierarchyReturned = false;
    bool bCanExecuteBeforeEvaluation = false;
    bool bConstructionEventEvaluated = false;
    bool bForwardSolveEvaluated = false;
    int32 RuntimeHierarchyCount = 0;
    int32 RuntimeBoneCount = 0;
    int32 RuntimeControlCount = 0;
    int32 RuntimeNullCount = 0;
    int32 RuntimeRootCount = 0;
    int32 SampledTransformCount = 0;
    int32 InvalidTransformCount = 0;
    FString InstanceClass;
    TArray<TSharedPtr<FJsonValue>> RuntimeTransformSamples;
    TArray<FString> FailureReasons;
    TSharedRef<FJsonObject> GoldenPose = MakeShared<FJsonObject>();
    GoldenPose->SetStringField(TEXT("status"), TEXT("not_available"));
    GoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime forward-solve pose was not reached"));
    bool bGoldenPoseComparisonAvailable = false;
    bool bGoldenPoseComparisonPassed = false;
    const FCodexControlRigExpectedSolve ExpectedSolve = ReadControlRigExpectedSolveMetadata(Asset);
    const FCodexControlRigVehicleWheelSolve VehicleSolve = ReadControlRigVehicleWheelSolveMetadata(Asset);
    const FCodexControlRigControlFixture ControlFixture = ReadControlRigControlFixtureMetadata(Asset);
    bool bControlFixtureControlFound = false;
    bool bControlFixtureTargetBoneFound = false;
    bool bControlFixtureShapeResolved = false;
    FString ControlFixtureShapeResolveStatus;
    FString ControlFixtureRuntimeControlType;
    FString ControlFixtureRuntimeShapeName;
    bool bControlFixtureRuntimeShapeVisible = false;
    bool bControlFixtureRuntimeShapeNameMatches = false;
    bool bControlFixtureRuntimeInitialLocalShapeValid = false;
    bool bControlFixtureRuntimeCurrentLocalShapeValid = false;
    bool bControlFixtureRuntimeInitialLocalShapeMatches = false;
    bool bControlFixtureRuntimeCurrentLocalShapeMatches = false;
    FTransform ControlFixtureRuntimeInitialLocalShape = FTransform::Identity;
    FTransform ControlFixtureRuntimeCurrentLocalShape = FTransform::Identity;
    double ControlFixtureInitialShapeTranslationDelta = 0.0;
    double ControlFixtureInitialShapeRotationDeltaDegrees = 0.0;
    double ControlFixtureInitialShapeScaleDelta = 0.0;
    double ControlFixtureCurrentShapeTranslationDelta = 0.0;
    double ControlFixtureCurrentShapeRotationDeltaDegrees = 0.0;
    double ControlFixtureCurrentShapeScaleDelta = 0.0;
    if (ControlFixture.bPresent && ControlFixture.bValid)
    {
        bControlFixtureShapeResolved = ControlRigBlueprintHasShapeNameStrict(ControlRigBlueprint, ControlFixture.ShapeName, ControlFixtureShapeResolveStatus);
    }
    if (bHasGeneratedClass)
    {
        bGeneratedClassAbstract = Blueprint->GeneratedClass->HasAnyClassFlags(CLASS_Abstract);
        bGeneratedClassIsControlRig = Blueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass());
        if (!bGeneratedClassAbstract && bGeneratedClassIsControlRig)
        {
            UControlRig* RigInstance = NewObject<UControlRig>(GetTransientPackage(), Blueprint->GeneratedClass);
            bInstantiated = IsValid(RigInstance);
            if (RigInstance)
            {
                InstanceClass = RigInstance->GetClass()->GetName();

                RigInstance->Initialize(true);
                bInitialized = true;

                if (IsValid(ControlRigBlueprint))
                {
                    if (USkeletalMesh* ResolvedPreviewMesh = ControlRigBlueprint->GetPreviewMesh())
                    {
                        RigInstance->SetBoneInitialTransformsFromSkeletalMesh(ResolvedPreviewMesh);
                        bAppliedPreviewInitialTransforms = true;
                    }
                }

                RigInstance->RequestInit();
                bRequestedInit = true;

                if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                {
                    bRuntimeHierarchyReturned = true;
                    RuntimeHierarchyCount = RuntimeHierarchy->Num();
                    const TArray<FRigElementKey> RuntimeBoneKeys = RuntimeHierarchy->GetBoneKeys(true);
                    const TArray<FRigElementKey> RuntimeControlKeys = RuntimeHierarchy->GetControlKeys(true);
                    const TArray<FRigElementKey> RuntimeNullKeys = RuntimeHierarchy->GetNullKeys(true);
                    const TArray<FRigElementKey> RuntimeRootKeys = RuntimeHierarchy->GetRootElementKeys();
                    RuntimeBoneCount = RuntimeBoneKeys.Num();
                    RuntimeControlCount = RuntimeControlKeys.Num();
                    RuntimeNullCount = RuntimeNullKeys.Num();
                    RuntimeRootCount = RuntimeRootKeys.Num();

                    if (ControlFixture.bPresent && ControlFixture.bValid)
                    {
                        const FRigElementKey ExpectedControlKey(ControlFixture.ControlName, ERigElementType::Control);
                        const FRigElementKey ExpectedBoneKey(ControlFixture.TargetBone, ERigElementType::Bone);
                        if (const FRigControlElement* RuntimeControl = RuntimeHierarchy->Find<FRigControlElement>(ExpectedControlKey))
                        {
                            bControlFixtureControlFound = true;
                            ControlFixtureRuntimeControlType = EnumToString(RuntimeControl->Settings.ControlType);
                            ControlFixtureRuntimeShapeName = RuntimeControl->Settings.ShapeName.ToString();
                            bControlFixtureRuntimeShapeVisible = RuntimeControl->Settings.bShapeVisible;
                            bControlFixtureRuntimeShapeNameMatches = ControlFixtureRuntimeShapeName.Equals(ControlFixture.ShapeName, ESearchCase::CaseSensitive);

                            const int32 RuntimeControlIndex = RuntimeHierarchy->GetIndex(ExpectedControlKey);
                            ControlFixtureRuntimeInitialLocalShape = RuntimeHierarchy->GetLocalControlShapeTransformByIndex(RuntimeControlIndex, true);
                            ControlFixtureRuntimeCurrentLocalShape = RuntimeHierarchy->GetLocalControlShapeTransformByIndex(RuntimeControlIndex, false);
                            ControlFixtureRuntimeInitialLocalShape.NormalizeRotation();
                            ControlFixtureRuntimeCurrentLocalShape.NormalizeRotation();
                            bControlFixtureRuntimeInitialLocalShapeValid = IsFiniteValidTransform(ControlFixtureRuntimeInitialLocalShape);
                            bControlFixtureRuntimeCurrentLocalShapeValid = IsFiniteValidTransform(ControlFixtureRuntimeCurrentLocalShape);
                            if (ControlFixture.bShapeTransformPresent && bControlFixtureRuntimeInitialLocalShapeValid)
                            {
                                CompareTransforms(
                                    ControlFixture.ShapeTransform,
                                    ControlFixtureRuntimeInitialLocalShape,
                                    ControlFixtureInitialShapeTranslationDelta,
                                    ControlFixtureInitialShapeRotationDeltaDegrees,
                                    ControlFixtureInitialShapeScaleDelta,
                                    bControlFixtureRuntimeInitialLocalShapeMatches);
                            }
                            if (ControlFixture.bShapeTransformPresent && bControlFixtureRuntimeCurrentLocalShapeValid)
                            {
                                CompareTransforms(
                                    ControlFixture.ShapeTransform,
                                    ControlFixtureRuntimeCurrentLocalShape,
                                    ControlFixtureCurrentShapeTranslationDelta,
                                    ControlFixtureCurrentShapeRotationDeltaDegrees,
                                    ControlFixtureCurrentShapeScaleDelta,
                                    bControlFixtureRuntimeCurrentLocalShapeMatches);
                            }
                        }
                        bControlFixtureTargetBoneFound = RuntimeHierarchy->Find<FRigBoneElement>(ExpectedBoneKey) != nullptr;
                    }

                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeBoneKeys, TEXT("after_initialize"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeControlKeys, TEXT("after_initialize"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeNullKeys, TEXT("after_initialize"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                }

                bCanExecuteBeforeEvaluation = RigInstance->CanExecute();
                if (bCanExecuteBeforeEvaluation)
                {
                    RigInstance->SetEventQueue({FRigUnit_PrepareForExecution::EventName});
                    RigInstance->Evaluate_AnyThread();
                    bConstructionEventEvaluated = true;

                    if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                    {
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetBoneKeys(true), TEXT("after_construction_event"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetControlKeys(true), TEXT("after_construction_event"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetNullKeys(true), TEXT("after_construction_event"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    }

                    RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
                    RigInstance->Evaluate_AnyThread();
                    bForwardSolveEvaluated = true;

                    if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                    {
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetBoneKeys(true), TEXT("after_forward_solve_event"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetControlKeys(true), TEXT("after_forward_solve_event"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetNullKeys(true), TEXT("after_forward_solve_event"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);

                        if (VehicleSolve.bPresent)
                        {
                            FillControlRigVehicleWheelGoldenPoseComparison(
                                VehicleSolve,
                                RigInstance,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                        else if (ExpectedSolve.bPresent)
                        {
                            FillControlRigExpectedSetTransformGoldenPoseComparison(
                                ExpectedSolve,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                        else
                        {
                            USkeletalMesh* GoldenPreviewMesh = IsValid(ControlRigBlueprint) ? ControlRigBlueprint->GetPreviewMesh() : nullptr;
                            FillControlRigNoOpGoldenPoseComparison(
                                GoldenPreviewMesh,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                    }
                }
            }
        }
    }

    if (!bHasGeneratedClass)
    {
        FailureReasons.Add(TEXT("Generated Control Rig class is missing"));
    }
    if (bGeneratedClassAbstract)
    {
        FailureReasons.Add(TEXT("Generated Control Rig class is abstract"));
    }
    if (bHasGeneratedClass && !bGeneratedClassIsControlRig)
    {
        FailureReasons.Add(TEXT("Generated class is not a UControlRig subclass"));
    }
    if (!bInstantiated)
    {
        FailureReasons.Add(TEXT("Generated Control Rig instance could not be created"));
    }
    if (!bInitialized)
    {
        FailureReasons.Add(TEXT("UControlRig::Initialize was not executed"));
    }
    if (!bRequestedInit)
    {
        FailureReasons.Add(TEXT("UControlRig::RequestInit was not executed"));
    }
    if (!bRuntimeHierarchyReturned)
    {
        FailureReasons.Add(TEXT("Runtime UControlRig::GetHierarchy returned null"));
    }
    if (!bCanExecuteBeforeEvaluation)
    {
        FailureReasons.Add(TEXT("Runtime Control Rig reported CanExecute=false after initialization"));
    }
    if (!bConstructionEventEvaluated)
    {
        FailureReasons.Add(TEXT("PrepareForExecution event was not evaluated"));
    }
    if (!bForwardSolveEvaluated)
    {
        FailureReasons.Add(TEXT("BeginExecution forward-solve event was not evaluated"));
    }
    if (SampledTransformCount <= 0)
    {
        FailureReasons.Add(TEXT("No runtime hierarchy transforms were sampled"));
    }
    if (InvalidTransformCount > 0)
    {
        FailureReasons.Add(FString::Printf(TEXT("%d sampled runtime hierarchy transforms were invalid"), InvalidTransformCount));
    }
    if (bGoldenPoseComparisonAvailable && !bGoldenPoseComparisonPassed)
    {
        FailureReasons.Add(VehicleSolve.bPresent
            ? (VehicleSolve.bDynamicControls
                ? TEXT("Runtime dynamic vehicle drive/steer samples did not match the authored wheel spin/steer poses")
                : TEXT("Runtime forward-solve pose did not match the authored vehicle wheel spin/steer pose"))
            : (ExpectedSolve.bPresent
                ? TEXT("Runtime forward-solve pose did not match the authored expected Control Rig pose")
                : TEXT("Runtime forward-solve pose did not match the no-op preview reference pose")));
    }
    if (VehicleSolve.bPresent && !VehicleSolve.bValid)
    {
        FailureReasons.Add(FString::Printf(TEXT("Vehicle wheel solve metadata is invalid: %s"), *VehicleSolve.InvalidReason));
    }
    if (ControlFixture.bPresent && !ControlFixture.bValid)
    {
        FailureReasons.Add(FString::Printf(TEXT("Control fixture metadata is invalid: %s"), *ControlFixture.InvalidReason));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureControlFound)
    {
        FailureReasons.Add(FString::Printf(TEXT("Runtime hierarchy did not contain expected authored control '%s'"), *ControlFixture.ControlName.ToString()));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureTargetBoneFound)
    {
        FailureReasons.Add(FString::Printf(TEXT("Runtime hierarchy did not contain expected authored-control target bone '%s'"), *ControlFixture.TargetBone.ToString()));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !ControlFixture.bShapeVisible)
    {
        FailureReasons.Add(TEXT("Control fixture metadata did not require a visible control shape"));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureShapeResolved)
    {
        FailureReasons.Add(FString::Printf(TEXT("Control fixture shape could not be resolved strictly from shape libraries: %s"), *ControlFixtureShapeResolveStatus));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && bControlFixtureControlFound)
    {
        if (!bControlFixtureRuntimeShapeVisible)
        {
            FailureReasons.Add(FString::Printf(TEXT("Runtime authored control '%s' did not retain visible shape settings"), *ControlFixture.ControlName.ToString()));
        }
        if (!bControlFixtureRuntimeShapeNameMatches)
        {
            FailureReasons.Add(FString::Printf(
                TEXT("Runtime authored control '%s' shape name mismatch: expected '%s', actual '%s'"),
                *ControlFixture.ControlName.ToString(),
                *ControlFixture.ShapeName,
                *ControlFixtureRuntimeShapeName));
        }
        if (!bControlFixtureRuntimeInitialLocalShapeValid || !bControlFixtureRuntimeCurrentLocalShapeValid)
        {
            FailureReasons.Add(FString::Printf(TEXT("Runtime authored control '%s' has invalid local shape transform data"), *ControlFixture.ControlName.ToString()));
        }
        if (!bControlFixtureRuntimeInitialLocalShapeMatches || !bControlFixtureRuntimeCurrentLocalShapeMatches)
        {
            FailureReasons.Add(FString::Printf(
                TEXT("Runtime authored control '%s' local shape transform mismatch: initial delta cm/deg/scale %.6f/%.6f/%.6f current %.6f/%.6f/%.6f"),
                *ControlFixture.ControlName.ToString(),
                ControlFixtureInitialShapeTranslationDelta,
                ControlFixtureInitialShapeRotationDeltaDegrees,
                ControlFixtureInitialShapeScaleDelta,
                ControlFixtureCurrentShapeTranslationDelta,
                ControlFixtureCurrentShapeRotationDeltaDegrees,
                ControlFixtureCurrentShapeScaleDelta));
        }
    }

    const bool bRuntimePoseChecked = FailureReasons.Num() == 0;

    TSharedRef<FJsonObject> PoseTests = MakeShared<FJsonObject>();
    PoseTests->SetStringField(TEXT("status"), bRuntimePoseChecked ? TEXT("checked") : TEXT("failed"));
    PoseTests->SetStringField(TEXT("method"), TEXT("generated_control_rig_runtime_initialize_evaluate_transform_sampling"));
    PoseTests->SetStringField(TEXT("source"), TEXT("UControlRig::Initialize, RequestInit, SetEventQueue, Evaluate_AnyThread, and URigHierarchy transform APIs"));
    PoseTests->SetBoolField(TEXT("generated_class_present"), bHasGeneratedClass);
    PoseTests->SetBoolField(TEXT("generated_class_abstract"), bGeneratedClassAbstract);
    PoseTests->SetBoolField(TEXT("generated_class_is_control_rig"), bGeneratedClassIsControlRig);
    PoseTests->SetBoolField(TEXT("generated_class_is_modular_rig"), bGeneratedClassIsModularRig);
    PoseTests->SetBoolField(TEXT("instance_created"), bInstantiated);
    PoseTests->SetStringField(TEXT("instance_class"), InstanceClass);
    PoseTests->SetBoolField(TEXT("initialized"), bInitialized);
    PoseTests->SetBoolField(TEXT("request_init_called"), bRequestedInit);
    PoseTests->SetBoolField(TEXT("preview_mesh_initial_transforms_applied"), bAppliedPreviewInitialTransforms);
    PoseTests->SetBoolField(TEXT("runtime_hierarchy_returned"), bRuntimeHierarchyReturned);
    PoseTests->SetBoolField(TEXT("can_execute_before_evaluation"), bCanExecuteBeforeEvaluation);
    PoseTests->SetBoolField(TEXT("construction_event_evaluated"), bConstructionEventEvaluated);
    PoseTests->SetBoolField(TEXT("forward_solve_event_evaluated"), bForwardSolveEvaluated);
    PoseTests->SetNumberField(TEXT("runtime_hierarchy_total_count"), RuntimeHierarchyCount);
    PoseTests->SetNumberField(TEXT("runtime_bone_count"), RuntimeBoneCount);
    PoseTests->SetNumberField(TEXT("runtime_control_count"), RuntimeControlCount);
    PoseTests->SetNumberField(TEXT("runtime_null_count"), RuntimeNullCount);
    PoseTests->SetNumberField(TEXT("runtime_root_count"), RuntimeRootCount);
    PoseTests->SetNumberField(TEXT("sampled_transform_count"), SampledTransformCount);
    PoseTests->SetNumberField(TEXT("invalid_transform_count"), InvalidTransformCount);
    PoseTests->SetArrayField(TEXT("transform_samples"), RuntimeTransformSamples);

    TSharedRef<FJsonObject> ExpectedSolveObject = MakeShared<FJsonObject>();
    ExpectedSolveObject->SetBoolField(TEXT("present"), ExpectedSolve.bPresent);
    ExpectedSolveObject->SetBoolField(TEXT("valid"), ExpectedSolve.bValid);
    ExpectedSolveObject->SetStringField(TEXT("mode"), ExpectedSolve.Mode);
    ExpectedSolveObject->SetStringField(TEXT("target_bone"), ExpectedSolve.TargetBone.ToString());
    ExpectedSolveObject->SetArrayField(TEXT("translation_offset"), VectorArray(ExpectedSolve.TranslationOffset));
    ExpectedSolveObject->SetObjectField(TEXT("expected_global_transform"), TransformObject(ExpectedSolve.ExpectedGlobalTransform));
    ExpectedSolveObject->SetBoolField(TEXT("propagate_to_children"), ExpectedSolve.bPropagateToChildren);
    ExpectedSolveObject->SetStringField(TEXT("source_asset"), ExpectedSolve.SourceAssetPath);
    ExpectedSolveObject->SetStringField(TEXT("invalid_reason"), ExpectedSolve.InvalidReason);
    PoseTests->SetObjectField(TEXT("expected_solve"), ExpectedSolveObject);

    TSharedRef<FJsonObject> VehicleSolveObject = MakeShared<FJsonObject>();
    VehicleSolveObject->SetBoolField(TEXT("present"), VehicleSolve.bPresent);
    VehicleSolveObject->SetBoolField(TEXT("valid"), VehicleSolve.bValid);
    VehicleSolveObject->SetNumberField(TEXT("wheel_radius_cm"), VehicleSolve.WheelRadiusCm);
    VehicleSolveObject->SetNumberField(TEXT("drive_distance_cm"), VehicleSolve.DriveDistanceCm);
    VehicleSolveObject->SetNumberField(TEXT("steer_degrees"), VehicleSolve.SteerDegrees);
    VehicleSolveObject->SetNumberField(TEXT("spin_degrees"), VehicleSolve.SpinDegrees);
    VehicleSolveObject->SetBoolField(TEXT("dynamic_controls"), VehicleSolve.bDynamicControls);
    VehicleSolveObject->SetStringField(TEXT("drive_control_name"), VehicleSolve.DriveControlName.ToString());
    VehicleSolveObject->SetStringField(TEXT("steer_control_name"), VehicleSolve.SteerControlName.ToString());
    VehicleSolveObject->SetStringField(TEXT("source_asset"), VehicleSolve.SourceAssetPath);
    VehicleSolveObject->SetStringField(TEXT("invalid_reason"), VehicleSolve.InvalidReason);
    TArray<TSharedPtr<FJsonValue>> VehicleWheelObjects;
    for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
    {
        TSharedRef<FJsonObject> WheelObject = MakeShared<FJsonObject>();
        WheelObject->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
        WheelObject->SetStringField(TEXT("axle"), Wheel.Axle);
        WheelObject->SetObjectField(TEXT("reference_global_transform"), TransformObject(Wheel.ReferenceGlobalTransform));
        WheelObject->SetObjectField(TEXT("expected_global_transform"), TransformObject(Wheel.ExpectedGlobalTransform));
        VehicleWheelObjects.Add(ObjectValue(WheelObject));
    }
    VehicleSolveObject->SetNumberField(TEXT("wheel_count"), VehicleSolve.Wheels.Num());
    VehicleSolveObject->SetArrayField(TEXT("wheels"), VehicleWheelObjects);
    PoseTests->SetObjectField(TEXT("vehicle_wheel_solve"), VehicleSolveObject);

    TSharedRef<FJsonObject> ControlFixtureObject = MakeShared<FJsonObject>();
    ControlFixtureObject->SetBoolField(TEXT("present"), ControlFixture.bPresent);
    ControlFixtureObject->SetBoolField(TEXT("valid"), ControlFixture.bValid);
    ControlFixtureObject->SetStringField(TEXT("fixture"), ControlFixture.Fixture);
    ControlFixtureObject->SetStringField(TEXT("control_name"), ControlFixture.ControlName.ToString());
    ControlFixtureObject->SetStringField(TEXT("target_bone"), ControlFixture.TargetBone.ToString());
    ControlFixtureObject->SetStringField(TEXT("control_type"), ControlFixture.ControlType);
    ControlFixtureObject->SetBoolField(TEXT("shape_visible"), ControlFixture.bShapeVisible);
    ControlFixtureObject->SetStringField(TEXT("shape_name"), ControlFixture.ShapeName);
    ControlFixtureObject->SetStringField(TEXT("shape_color"), ControlFixture.ShapeColor);
    ControlFixtureObject->SetBoolField(TEXT("shape_transform_present"), ControlFixture.bShapeTransformPresent);
    ControlFixtureObject->SetObjectField(TEXT("shape_transform"), TransformObject(ControlFixture.ShapeTransform));
    ControlFixtureObject->SetBoolField(TEXT("shape_resolved"), bControlFixtureShapeResolved);
    ControlFixtureObject->SetStringField(TEXT("shape_resolve_status"), ControlFixtureShapeResolveStatus);
    ControlFixtureObject->SetStringField(TEXT("source_asset"), ControlFixture.SourceAssetPath);
    ControlFixtureObject->SetStringField(TEXT("invalid_reason"), ControlFixture.InvalidReason);
    ControlFixtureObject->SetBoolField(TEXT("runtime_control_found"), bControlFixtureControlFound);
    ControlFixtureObject->SetBoolField(TEXT("runtime_target_bone_found"), bControlFixtureTargetBoneFound);
    ControlFixtureObject->SetStringField(TEXT("runtime_control_type"), ControlFixtureRuntimeControlType);
    ControlFixtureObject->SetBoolField(TEXT("runtime_shape_visible"), bControlFixtureRuntimeShapeVisible);
    ControlFixtureObject->SetStringField(TEXT("runtime_shape_name"), ControlFixtureRuntimeShapeName);
    ControlFixtureObject->SetBoolField(TEXT("runtime_shape_name_matches"), bControlFixtureRuntimeShapeNameMatches);
    ControlFixtureObject->SetBoolField(TEXT("runtime_initial_local_shape_valid"), bControlFixtureRuntimeInitialLocalShapeValid);
    ControlFixtureObject->SetObjectField(TEXT("runtime_initial_local_shape"), TransformObject(ControlFixtureRuntimeInitialLocalShape));
    ControlFixtureObject->SetBoolField(TEXT("runtime_initial_local_shape_matches"), bControlFixtureRuntimeInitialLocalShapeMatches);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_translation_delta_cm"), ControlFixtureInitialShapeTranslationDelta);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_rotation_delta_degrees"), ControlFixtureInitialShapeRotationDeltaDegrees);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_scale_delta"), ControlFixtureInitialShapeScaleDelta);
    ControlFixtureObject->SetBoolField(TEXT("runtime_current_local_shape_valid"), bControlFixtureRuntimeCurrentLocalShapeValid);
    ControlFixtureObject->SetObjectField(TEXT("runtime_current_local_shape"), TransformObject(ControlFixtureRuntimeCurrentLocalShape));
    ControlFixtureObject->SetBoolField(TEXT("runtime_current_local_shape_matches"), bControlFixtureRuntimeCurrentLocalShapeMatches);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_translation_delta_cm"), ControlFixtureCurrentShapeTranslationDelta);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_rotation_delta_degrees"), ControlFixtureCurrentShapeRotationDeltaDegrees);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_scale_delta"), ControlFixtureCurrentShapeScaleDelta);
    PoseTests->SetObjectField(TEXT("control_fixture"), ControlFixtureObject);

    PoseTests->SetObjectField(TEXT("golden_pose"), GoldenPose);
    PoseTests->SetArrayField(TEXT("failure_reasons"), StringArray(FailureReasons));
    PoseTests->SetStringField(TEXT("coverage_note"), VehicleSolve.bPresent
        ? (VehicleSolve.bDynamicControls
            ? TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, sets dynamic DriveDistanceCm and SteerDegrees controls through forward, reverse, left, and right samples, and compares every wheel against metadata-backed expected transforms.")
            : TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and compares authored wheel spin/steer SetTransform nodes against metadata-backed expected wheel transforms."))
        : (ExpectedSolve.bPresent
            ? TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and compares the authored SetTransform solve against metadata-backed expected global transform evidence.")
            : TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and when a preview skeletal mesh exists compares the no-op forward-solve pose against the preview reference pose as a golden frame.")));
    Object->SetObjectField(TEXT("pose_tests"), PoseTests);
}

void AddRapidIterationFloatParameters(
    UNiagaraScript* Script,
    const FString& ScriptRole,
    const FString& NameToken,
    TArray<TSharedPtr<FJsonValue>>& OutParameters,
    double& OutTotal,
    int32& OutCount)
{
    if (!IsValid(Script))
    {
        return;
    }

    for (const FNiagaraVariableWithOffset& Parameter : Script->RapidIterationParameters.ReadParameterVariables())
    {
        const FString ParameterName = Parameter.GetName().ToString();
        if (!ParameterName.Contains(NameToken, ESearchCase::IgnoreCase) || Parameter.GetSizeInBytes() != sizeof(float))
        {
            continue;
        }

        const uint8* Data = Script->RapidIterationParameters.GetParameterData(Parameter);
        if (!Data)
        {
            continue;
        }

        float Value = 0.0f;
        FMemory::Memcpy(&Value, Data, sizeof(float));
        if (!FMath::IsFinite(Value))
        {
            continue;
        }

        TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
        ParameterObject->SetStringField(TEXT("script_role"), ScriptRole);
        ParameterObject->SetStringField(TEXT("script_name"), Script->GetName());
        ParameterObject->SetStringField(TEXT("parameter"), ParameterName);
        ParameterObject->SetNumberField(TEXT("value"), Value);
        OutParameters.Add(ObjectValue(ParameterObject));
        OutTotal += Value;
        ++OutCount;
    }
}

void AddNiagaraSystemQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset);
    if (!IsValid(NiagaraSystem))
    {
        SetUnknownField(Object, TEXT("emitters"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("spawn_rate"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("cpu_gpu_mode"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("materials"), TEXT("Asset is not a Niagara System"));
        return;
    }

    const TArray<FNiagaraEmitterHandle>& EmitterHandles = NiagaraSystem->GetEmitterHandles();
    TArray<TSharedPtr<FJsonValue>> HandleObjects;
    TArray<TSharedPtr<FJsonValue>> CpuGpuModes;
    TArray<TSharedPtr<FJsonValue>> MaterialObjects;
    TSet<FString> UniqueMaterialPaths;
    TArray<TSharedPtr<FJsonValue>> SpawnRateParameters;
    double AggregateSpawnRate = 0.0;
    int32 SpawnRateParameterCount = 0;
    bool bHasRapidIterationSpawnRate = false;
    bool bHasStatelessSpawnRate = false;
    int32 FailedEmitterDataCount = 0;
    int32 RendererCount = 0;
    int32 InnerNiagaraEmitterCount = 0;
    int32 InnerStatelessEmitterCount = 0;
    int32 InnerRendererCount = 0;
    TArray<TSharedPtr<FJsonValue>> InnerNiagaraSamples;

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(NiagaraSystem, InnerObjects, true);
    for (UObject* InnerObject : InnerObjects)
    {
        if (!IsValid(InnerObject))
        {
            continue;
        }

        const bool bIsEmitter = InnerObject->IsA<UNiagaraEmitter>();
        const bool bIsStatelessEmitter = InnerObject->IsA<UNiagaraStatelessEmitter>();
        const bool bIsRenderer = InnerObject->IsA<UNiagaraRendererProperties>();
        if (bIsEmitter)
        {
            ++InnerNiagaraEmitterCount;
        }
        if (bIsStatelessEmitter)
        {
            ++InnerStatelessEmitterCount;
        }
        if (bIsRenderer)
        {
            ++InnerRendererCount;
        }

        if ((bIsEmitter || bIsStatelessEmitter || bIsRenderer) && InnerNiagaraSamples.Num() < 32)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("name"), InnerObject->GetName());
            Sample->SetStringField(TEXT("class"), InnerObject->GetClass() ? InnerObject->GetClass()->GetName() : FString());
            Sample->SetStringField(TEXT("path"), InnerObject->GetPathName());
            Sample->SetNumberField(TEXT("object_flags"), static_cast<double>(InnerObject->GetFlags()));
            InnerNiagaraSamples.Add(ObjectValue(Sample));
        }
    }
    const int32 InnerEmitterLikeCount = InnerNiagaraEmitterCount + InnerStatelessEmitterCount;
    const bool bZeroHandleInnerEmitterMismatch = EmitterHandles.Num() == 0 && InnerEmitterLikeCount > 0;

    TSharedRef<FJsonObject> InnerNiagara = MakeShared<FJsonObject>();
    InnerNiagara->SetStringField(TEXT("status"), TEXT("checked"));
    InnerNiagara->SetStringField(TEXT("source"), TEXT("GetObjectsWithOuter(NiagaraSystem, recursive=true)"));
    InnerNiagara->SetNumberField(TEXT("object_count"), InnerObjects.Num());
    InnerNiagara->SetNumberField(TEXT("niagara_emitter_count"), InnerNiagaraEmitterCount);
    InnerNiagara->SetNumberField(TEXT("stateless_emitter_count"), InnerStatelessEmitterCount);
    InnerNiagara->SetNumberField(TEXT("renderer_count"), InnerRendererCount);
    InnerNiagara->SetArrayField(TEXT("samples"), InnerNiagaraSamples);
    Object->SetObjectField(TEXT("inner_niagara_objects"), InnerNiagara);

    for (const FNiagaraEmitterHandle& Handle : EmitterHandles)
    {
        TSharedRef<FJsonObject> HandleObject = MakeShared<FJsonObject>();
        HandleObject->SetStringField(TEXT("name"), Handle.GetName().ToString());
        HandleObject->SetStringField(TEXT("id"), Handle.GetId().ToString(EGuidFormats::DigitsWithHyphens));
        HandleObject->SetBoolField(TEXT("enabled"), Handle.GetIsEnabled());
        HandleObject->SetStringField(TEXT("mode"), EnumToString(Handle.GetEmitterMode()));
        HandleObject->SetStringField(TEXT("unique_instance_name"), Handle.GetUniqueInstanceName());
