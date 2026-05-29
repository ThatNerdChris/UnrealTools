#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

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

} // namespace CodexAssetAutomation::BPLibraryPrivate
