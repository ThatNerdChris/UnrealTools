#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

bool TryReadVector3Field(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, FVector& OutValue, FString& OutFailureReason)
{
    OutValue = FVector::ZeroVector;
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values))
    {
        OutFailureReason = FString::Printf(TEXT("%s must be an array of three numbers"), FieldName);
        return false;
    }
    if (Values == nullptr || Values->Num() != 3)
    {
        OutFailureReason = FString::Printf(TEXT("%s must be an array of three numbers"), FieldName);
        return false;
    }

    double Components[3] = {0.0, 0.0, 0.0};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        if (!(*Values)[Index].IsValid() || !(*Values)[Index]->TryGetNumber(Components[Index]))
        {
            OutFailureReason = FString::Printf(TEXT("%s[%d] must be a number"), FieldName, Index);
            return false;
        }
    }

    OutValue = FVector(Components[0], Components[1], Components[2]);
    return true;
}

bool IsFiniteVector3(const FVector& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsPositiveFiniteScale3D(const FVector& Value)
{
    return IsFiniteVector3(Value)
        && Value.X > UE_KINDA_SMALL_NUMBER
        && Value.Y > UE_KINDA_SMALL_NUMBER
        && Value.Z > UE_KINDA_SMALL_NUMBER;
}

bool TryGetReferenceSkeletonComponentTransform(const FReferenceSkeleton& RefSkeleton, const FName BoneName, FTransform& OutTransform)
{
    const int32 BoneIndex = RefSkeleton.FindBoneIndex(BoneName);
    if (BoneIndex == INDEX_NONE)
    {
        return false;
    }

    const TArray<FTransform>& LocalTransforms = RefSkeleton.GetRefBonePose();
    if (!LocalTransforms.IsValidIndex(BoneIndex))
    {
        return false;
    }

    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(LocalTransforms.Num());
    for (int32 Index = 0; Index < LocalTransforms.Num(); ++Index)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(Index);
        ComponentTransforms[Index] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalTransforms[Index] * ComponentTransforms[ParentIndex]
            : LocalTransforms[Index];
    }

    OutTransform = ComponentTransforms[BoneIndex];
    return true;
}

FString ExportTransformText(const FTransform& Transform)
{
    FString Output;
    TBaseStructure<FTransform>::Get()->ExportText(Output, &Transform, nullptr, nullptr, PPF_None, nullptr);
    return Output;
}

void SetControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key, const FString& Value)
{
#if WITH_METADATA
    if (IsValid(ControlRigBlueprint))
    {
        if (UPackage* Package = ControlRigBlueprint->GetOutermost())
        {
            Package->GetMetaData().SetValue(ControlRigBlueprint, Key, *Value);
        }
    }
#endif
}

void RemoveControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key)
{
#if WITH_METADATA
    if (IsValid(ControlRigBlueprint))
    {
        if (UPackage* Package = ControlRigBlueprint->GetOutermost())
        {
            Package->GetMetaData().RemoveValue(ControlRigBlueprint, Key);
        }
    }
#endif
}

void ClearCodexControlRigSolveMetadata(UControlRigBlueprint* ControlRigBlueprint)
{
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTranslationOffset"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigExpectedGlobalTransform"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigPropagateToChildren"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSourceAsset"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelRadiusCm"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveDistanceCm"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerDegrees"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSpinDegrees"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelCount"));
    for (int32 Index = 0; Index < 8; ++Index)
    {
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index));
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index));
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index));
    }
}

void ClearCodexControlRigControlMetadata(UControlRigBlueprint* ControlRigBlueprint)
{
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlFixture"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlName"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlTargetBone"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlType"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeVisible"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeName"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeColor"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeTransform"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlSourceAsset"));
}

bool ResolveControlRigShapeDefinitionStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ShapeName,
    const FControlRigShapeDefinition*& OutShapeDefinition,
    FString& OutFailureReason)
{
    OutShapeDefinition = nullptr;
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable for shape-library lookup");
        return false;
    }
    if (ShapeName.IsNone())
    {
        OutFailureReason = TEXT("Control Rig control shape name is empty");
        return false;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSoftObjectPtr<UControlRigShapeLibrary>> ShapeLibraries = ControlRigBlueprint->GetShapeLibraries();
    TArray<FString> AvailableShapes;
    int32 LoadedLibraryCount = 0;
    for (TSoftObjectPtr<UControlRigShapeLibrary>& ShapeLibraryPtr : ShapeLibraries)
    {
        UControlRigShapeLibrary* ShapeLibrary = ShapeLibraryPtr.IsValid() ? ShapeLibraryPtr.Get() : ShapeLibraryPtr.LoadSynchronous();
        if (!IsValid(ShapeLibrary))
        {
            continue;
        }

        ++LoadedLibraryCount;
        const FString LibraryName = ShapeLibrary->GetName();
        AvailableShapes.Add(ShapeLibrary->DefaultShape.ShapeName.ToString());
        AvailableShapes.Add(FString::Printf(TEXT("%s.%s"), *LibraryName, *ShapeLibrary->DefaultShape.ShapeName.ToString()));
        for (const FControlRigShapeDefinition& Shape : ShapeLibrary->Shapes)
        {
            AvailableShapes.Add(Shape.ShapeName.ToString());
            AvailableShapes.Add(FString::Printf(TEXT("%s.%s"), *LibraryName, *Shape.ShapeName.ToString()));
        }
    }

    TMap<FString, FString> LibraryNameMap;
    OutShapeDefinition = UControlRigShapeLibrary::GetShapeByName(ShapeName, ShapeLibraries, LibraryNameMap, false);
    if (OutShapeDefinition == nullptr)
    {
        AvailableShapes.Sort();
        OutFailureReason = FString::Printf(
            TEXT("Control Rig shape '%s' was not found in %d loaded shape libraries. Available shapes: %s"),
            *ShapeName.ToString(),
            LoadedLibraryCount,
            AvailableShapes.Num() > 0 ? *FString::Join(AvailableShapes, TEXT(", ")) : TEXT("<none>"));
        return false;
    }
    return true;
#else
    OutFailureReason = TEXT("Control Rig shape-library lookup requires editor-only data");
    return false;
#endif
}

URigVMUnitNode* FindUnitNodeByScriptStruct(URigVMGraph* Model, UScriptStruct* ScriptStruct)
{
    if (!IsValid(Model) || ScriptStruct == nullptr)
    {
        return nullptr;
    }

    for (URigVMNode* Node : Model->GetNodes())
    {
        URigVMUnitNode* UnitNode = Cast<URigVMUnitNode>(Node);
        if (IsValid(UnitNode) && UnitNode->GetScriptStruct() == ScriptStruct)
        {
            return UnitNode;
        }
    }
    return nullptr;
}

const URigVMPin* FindLastExecutePinInChain(const URigVMPin* StartPin)
{
    const URigVMPin* LastPin = StartPin;
    TSet<const URigVMPin*> VisitedPins;
    while (LastPin && !VisitedPins.Contains(LastPin))
    {
        VisitedPins.Add(LastPin);
        const TArray<URigVMPin*> TargetPins = LastPin->GetLinkedTargetPins();
        if (TargetPins.IsEmpty())
        {
            break;
        }
        LastPin = TargetPins[0];
    }
    return LastPin;
}

bool SetRigVMPinDefault(URigVMController* Controller, const FString& PinPath, const FString& DefaultValue, FString& OutFailureReason)
{
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("RigVM controller is unavailable");
        return false;
    }
    if (!Controller->SetPinDefaultValue(PinPath, DefaultValue, true, true, false, false, true))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to set RigVM pin default: %s = %s"), *PinPath, *DefaultValue);
        return false;
    }
    return true;
}

bool AuthorControlRigExpectedSetTransformSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName TargetBone,
    const FVector TranslationOffset,
    const FTransform& ExpectedGlobalTransform,
    const bool bPropagateToChildren,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (TargetBone.IsNone())
    {
        OutFailureReason = TEXT("Control Rig solve target bone is empty");
        return false;
    }

    FRigVMClient* RigVMClient = Cast<URigVMBlueprint>(ControlRigBlueprint)->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        OutFailureReason = TEXT("Control Rig RigVM client is unavailable");
        return false;
    }

    URigVMGraph* Model = RigVMClient->GetDefaultModel();
    if (!IsValid(Model))
    {
        Model = RigVMClient->AddModel(TEXT("RigGraph"), true);
    }
    if (!IsValid(Model))
    {
        OutFailureReason = TEXT("Control Rig default RigVM model is unavailable");
        return false;
    }

    URigVMController* Controller = RigVMClient->GetOrCreateController(Model);
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig RigVM controller is unavailable");
        return false;
    }

    URigVMUnitNode* BeginNode = FindUnitNodeByScriptStruct(Model, FRigUnit_BeginExecution::StaticStruct());
    if (!IsValid(BeginNode))
    {
        BeginNode = Controller->AddUnitNode(FRigUnit_BeginExecution::StaticStruct(), FRigUnit::GetMethodName(), FVector2D::ZeroVector, FString(), true, false);
    }
    if (!IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig BeginExecution node");
        return false;
    }

    URigVMUnitNode* SetTransformNode = Controller->AddUnitNode(
        FRigUnit_SetTransform::StaticStruct(),
        FRigUnit::GetMethodName(),
        FVector2D(420.0f, 0.0f),
        TEXT("CodexExpectedSetTransform"),
        true,
        false);
    if (!IsValid(SetTransformNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig SetTransform node");
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* SetExecutePin = SetTransformNode->FindExecutePin();
    if (!LastExecutePin || !SetExecutePin)
    {
        OutFailureReason = TEXT("Control Rig execute pins were unavailable for authored solve graph");
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), SetExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link Control Rig solve graph from %s to %s"), *LastExecutePin->GetPinPath(), *SetExecutePin->GetPinPath());
        return false;
    }

    const FString NodeName = SetTransformNode->GetName();
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Name"), *NodeName), TargetBone.ToString(), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Type"), *NodeName), TEXT("Bone"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Space"), *NodeName), TEXT("GlobalSpace"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bInitial"), *NodeName), TEXT("False"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Value"), *NodeName), ExportTransformText(ExpectedGlobalTransform), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *NodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *NodeName), bPropagateToChildren ? TEXT("True") : TEXT("False"), OutFailureReason))
    {
        return false;
    }

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"), TEXT("expected_set_transform"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"), TargetBone.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTranslationOffset"), TranslationOffset.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigExpectedGlobalTransform"), ExportTransformText(ExpectedGlobalTransform));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigPropagateToChildren"), bPropagateToChildren ? TEXT("true") : TEXT("false"));
    return true;
}

bool AddControlRigSetTransformNode(
    UControlRigBlueprint* ControlRigBlueprint,
    URigVMGraph* Model,
    URigVMController* Controller,
    URigVMUnitNode* BeginNode,
    const FName TargetBone,
    const FTransform& ExpectedGlobalTransform,
    const FString& NodeNameHint,
    const FVector2D NodePosition,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint) || !IsValid(Model) || !IsValid(Controller) || !IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Control Rig graph context is unavailable for SetTransform authoring");
        return false;
    }
    if (TargetBone.IsNone())
    {
        OutFailureReason = TEXT("Control Rig SetTransform target bone is empty");
        return false;
    }

    URigVMUnitNode* SetTransformNode = Controller->AddUnitNode(
        FRigUnit_SetTransform::StaticStruct(),
        FRigUnit::GetMethodName(),
        NodePosition,
        NodeNameHint,
        true,
        false);
    if (!IsValid(SetTransformNode))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add Control Rig SetTransform node '%s'"), *NodeNameHint);
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* SetExecutePin = SetTransformNode->FindExecutePin();
    if (!LastExecutePin || !SetExecutePin)
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig execute pins were unavailable for SetTransform node '%s'"), *NodeNameHint);
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), SetExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link Control Rig graph from %s to %s"), *LastExecutePin->GetPinPath(), *SetExecutePin->GetPinPath());
        return false;
    }

    const FString NodeName = SetTransformNode->GetName();
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Name"), *NodeName), TargetBone.ToString(), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Type"), *NodeName), TEXT("Bone"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Space"), *NodeName), TEXT("GlobalSpace"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bInitial"), *NodeName), TEXT("False"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Value"), *NodeName), ExportTransformText(ExpectedGlobalTransform), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *NodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *NodeName), TEXT("True"), OutFailureReason))
    {
        return false;
    }

    return true;
}

FTransform BuildVehicleWheelExpectedTransform(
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

bool AddControlRigVehicleFloatControl(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ControlName,
    const FString& DisplayName,
    const float DefaultValue,
    const FLinearColor& ShapeColor,
    const FTransform& ShapeTransform,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable for vehicle control authoring");
        return false;
    }

    URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy();
    URigHierarchyController* HierarchyController = ControlRigBlueprint->GetHierarchyController();
    if (!IsValid(Hierarchy) || !IsValid(HierarchyController))
    {
        OutFailureReason = TEXT("Control Rig hierarchy or hierarchy controller was unavailable for vehicle control authoring");
        return false;
    }

    const FRigElementKey ControlKey(ControlName, ERigElementType::Control);
    if (Hierarchy->Contains(ControlKey))
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle Control Rig control '%s' already exists"), *ControlName.ToString());
        return false;
    }

    FRigControlSettings Settings;
    Settings.AnimationType = ERigControlAnimationType::AnimationControl;
    Settings.ControlType = ERigControlType::Float;
    Settings.DisplayName = FName(*DisplayName);
    Settings.PrimaryAxis = ERigControlAxis::X;
    Settings.bShapeVisible = true;
    Settings.ShapeVisibility = ERigControlVisibility::BasedOnSelection;
    Settings.ShapeName = FName(TEXT("Default"));
    Settings.ShapeColor = ShapeColor;

    const FRigControlValue ControlValue = FRigControlValue::Make<float>(DefaultValue);
    const FRigElementKey AddedControlKey = HierarchyController->AddControl(
        ControlName,
        FRigElementKey(),
        Settings,
        ControlValue,
        FTransform::Identity,
        ShapeTransform,
        false,
        false);
    if (!AddedControlKey.IsValid() || Hierarchy->Find<FRigControlElement>(AddedControlKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add vehicle Control Rig float control '%s'"), *ControlName.ToString());
        return false;
    }

    Hierarchy->SetControlValue(AddedControlKey, ControlValue, ERigControlValueType::Initial, false, false);
    Hierarchy->SetControlValue(AddedControlKey, ControlValue, ERigControlValueType::Current, false, false);
    Hierarchy->SetControlShapeTransform(AddedControlKey, ShapeTransform, true, false);
    Hierarchy->SetControlShapeTransform(AddedControlKey, ShapeTransform, false, false);
    return true;
}

bool AddVehicleControlGetterNode(
    URigVMController* Controller,
    const FName ControlName,
    const FVector2D NodePosition,
    URigVMUnitNode*& OutNode,
    FString& OutFailureReason)
{
    OutNode = nullptr;
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("RigVM controller is unavailable for vehicle control getter authoring");
        return false;
    }

    OutNode = Controller->AddUnitNode(
        FRigUnit_GetControlFloat::StaticStruct(),
        FRigUnit::GetMethodName(),
        NodePosition,
        FString::Printf(TEXT("Get_%s"), *ControlName.ToString()),
        true,
        false);
    if (!IsValid(OutNode))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add GetControlFloat node for vehicle control '%s'"), *ControlName.ToString());
        return false;
    }

    const FString NodeName = OutNode->GetName();
    return SetRigVMPinDefault(
        Controller,
        FString::Printf(TEXT("%s.Control"), *NodeName),
        ControlName.ToString(),
        OutFailureReason);
}

bool AuthorControlRigVehicleWheelSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (RefSkeleton.GetNum() <= 0)
    {
        OutFailureReason = TEXT("Vehicle wheel solve requires a non-empty source skeleton");
        return false;
    }
    if (!FMath::IsFinite(WheelRadiusCm) || WheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle wheel radius must be finite and positive: %.6f"), WheelRadiusCm);
        return false;
    }
    if (!FMath::IsFinite(DriveDistanceCm) || FMath::Abs(DriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle drive distance must be finite and non-zero: %.6f"), DriveDistanceCm);
        return false;
    }
    if (!FMath::IsFinite(SteerDegrees) || FMath::Abs(SteerDegrees) > 75.0)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle steer degrees must be finite and within +/-75 degrees: %.6f"), SteerDegrees);
        return false;
    }

    FRigVMClient* RigVMClient = Cast<URigVMBlueprint>(ControlRigBlueprint)->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        OutFailureReason = TEXT("Control Rig RigVM client is unavailable");
        return false;
    }

    URigVMGraph* Model = RigVMClient->GetDefaultModel();
    if (!IsValid(Model))
    {
        Model = RigVMClient->AddModel(TEXT("RigGraph"), true);
    }
    if (!IsValid(Model))
    {
        OutFailureReason = TEXT("Control Rig default RigVM model is unavailable");
        return false;
    }

    URigVMController* Controller = RigVMClient->GetOrCreateController(Model);
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig RigVM controller is unavailable");
        return false;
    }

    URigVMUnitNode* BeginNode = FindUnitNodeByScriptStruct(Model, FRigUnit_BeginExecution::StaticStruct());
    if (!IsValid(BeginNode))
    {
        BeginNode = Controller->AddUnitNode(FRigUnit_BeginExecution::StaticStruct(), FRigUnit::GetMethodName(), FVector2D::ZeroVector, FString(), true, false);
    }
    if (!IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig BeginExecution node");
        return false;
    }

    const FName DriveControlName(TEXT("DriveDistanceCm"));
    const FName SteerControlName(TEXT("SteerDegrees"));
    if (!AddControlRigVehicleFloatControl(
        ControlRigBlueprint,
        DriveControlName,
        TEXT("Drive Distance Cm"),
        static_cast<float>(DriveDistanceCm),
        FLinearColor(0.95f, 0.05f, 0.75f, 1.0f),
        FTransform(FRotator::ZeroRotator, FVector(-110.0, -120.0, 85.0), FVector(1.25, 1.25, 1.25)),
        OutFailureReason))
    {
        return false;
    }
    if (!AddControlRigVehicleFloatControl(
        ControlRigBlueprint,
        SteerControlName,
        TEXT("Steer Degrees"),
        static_cast<float>(SteerDegrees),
        FLinearColor(0.20f, 0.95f, 1.0f, 1.0f),
        FTransform(FRotator::ZeroRotator, FVector(110.0, -120.0, 85.0), FVector(1.25, 1.25, 1.25)),
        OutFailureReason))
    {
        return false;
    }

    URigVMUnitNode* DriveGetterNode = nullptr;
    if (!AddVehicleControlGetterNode(Controller, DriveControlName, FVector2D(260.0f, -160.0f), DriveGetterNode, OutFailureReason))
    {
        return false;
    }
    URigVMUnitNode* SteerGetterNode = nullptr;
    if (!AddVehicleControlGetterNode(Controller, SteerControlName, FVector2D(260.0f, 30.0f), SteerGetterNode, OutFailureReason))
    {
        return false;
    }

    URigVMUnitNode* WheelDriveNode = Controller->AddUnitNode(
        FRigUnit_CodexVehicleWheelDrive::StaticStruct(),
        FRigUnit::GetMethodName(),
        FVector2D(600.0f, -80.0f),
        TEXT("CodexVehicleWheelDrive"),
        true,
        false);
    if (!IsValid(WheelDriveNode))
    {
        OutFailureReason = TEXT("Failed to add Codex vehicle wheel drive RigVM node");
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* WheelDriveExecutePin = WheelDriveNode->FindExecutePin();
    if (!LastExecutePin || !WheelDriveExecutePin)
    {
        OutFailureReason = TEXT("Control Rig execute pins were unavailable for dynamic vehicle wheel drive graph");
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), WheelDriveExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link dynamic vehicle wheel drive graph from %s to %s"), *LastExecutePin->GetPinPath(), *WheelDriveExecutePin->GetPinPath());
        return false;
    }

    const FString DriveGetterNodeName = DriveGetterNode->GetName();
    const FString SteerGetterNodeName = SteerGetterNode->GetName();
    const FString WheelDriveNodeName = WheelDriveNode->GetName();
    if (!Controller->AddLink(
        FString::Printf(TEXT("%s.FloatValue"), *DriveGetterNodeName),
        FString::Printf(TEXT("%s.DriveDistanceCm"), *WheelDriveNodeName),
        true,
        false))
    {
        OutFailureReason = TEXT("Failed to link DriveDistanceCm control to the vehicle wheel drive node");
        return false;
    }
    if (!Controller->AddLink(
        FString::Printf(TEXT("%s.FloatValue"), *SteerGetterNodeName),
        FString::Printf(TEXT("%s.SteerDegrees"), *WheelDriveNodeName),
        true,
        false))
    {
        OutFailureReason = TEXT("Failed to link SteerDegrees control to the vehicle wheel drive node");
        return false;
    }

    struct FVehicleWheelSolveTarget
    {
        FName Bone;
        bool bFrontAxle;
    };

    const FVehicleWheelSolveTarget WheelTargets[] = {
        {FName(TEXT("Wheel_FL")), true},
        {FName(TEXT("Wheel_FR")), true},
        {FName(TEXT("Wheel_RL")), false},
        {FName(TEXT("Wheel_RR")), false},
    };

    const double SpinDegrees = FMath::RadiansToDegrees(DriveDistanceCm / WheelRadiusCm);
    TArray<FString> WheelNames;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(WheelTargets); ++Index)
    {
        const FVehicleWheelSolveTarget& Target = WheelTargets[Index];
        FTransform ReferenceGlobalTransform = FTransform::Identity;
        if (!TryGetReferenceSkeletonComponentTransform(RefSkeleton, Target.Bone, ReferenceGlobalTransform))
        {
            OutFailureReason = FString::Printf(TEXT("Vehicle wheel solve target bone '%s' was not found in the source skeleton"), *Target.Bone.ToString());
            return false;
        }

        const FTransform ExpectedGlobalTransform = BuildVehicleWheelExpectedTransform(
            ReferenceGlobalTransform,
            Target.bFrontAxle,
            WheelRadiusCm,
            DriveDistanceCm,
            SteerDegrees);
        const FString PinPrefix = Index == 0
            ? TEXT("WheelFL")
            : (Index == 1
                ? TEXT("WheelFR")
                : (Index == 2 ? TEXT("WheelRL") : TEXT("WheelRR")));
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.%s.Name"), *WheelDriveNodeName, *PinPrefix), Target.Bone.ToString(), OutFailureReason))
        {
            return false;
        }
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.%s.Type"), *WheelDriveNodeName, *PinPrefix), TEXT("Bone"), OutFailureReason))
        {
            return false;
        }
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Reference%s"), *WheelDriveNodeName, *PinPrefix), ExportTransformText(ReferenceGlobalTransform), OutFailureReason))
        {
            return false;
        }

        WheelNames.Add(Target.Bone.ToString());
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index), Target.Bone.ToString());
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index), Target.bFrontAxle ? TEXT("front") : TEXT("rear"));
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform"), Index), ExportTransformText(ReferenceGlobalTransform));
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index), ExportTransformText(ExpectedGlobalTransform));
    }

    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.WheelRadiusCm"), *WheelDriveNodeName), FString::Printf(TEXT("%.6f"), WheelRadiusCm), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *WheelDriveNodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *WheelDriveNodeName), TEXT("True"), OutFailureReason))
    {
        return false;
    }

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"), TEXT("vehicle_wheel_spin_steer"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelRadiusCm"), FString::Printf(TEXT("%.6f"), WheelRadiusCm));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveDistanceCm"), FString::Printf(TEXT("%.6f"), DriveDistanceCm));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerDegrees"), FString::Printf(TEXT("%.6f"), SteerDegrees));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSpinDegrees"), FString::Printf(TEXT("%.6f"), SpinDegrees));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelCount"), FString::FromInt(WheelNames.Num()));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDynamicControls"), TEXT("true"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveControlName"), DriveControlName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerControlName"), SteerControlName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"), FString::Join(WheelNames, TEXT(";")));
    return true;
}

FName ChooseControlRigFixtureTargetBone(const FReferenceSkeleton& RefSkeleton, const FString& RequestedTargetBone)
{
    if (!RequestedTargetBone.IsEmpty())
    {
        const FName RequestedName(*RequestedTargetBone);
        return RefSkeleton.FindBoneIndex(RequestedName) != INDEX_NONE ? RequestedName : NAME_None;
    }

    static const FName PreferredHandLeft(TEXT("HandLeft"));
    if (RefSkeleton.FindBoneIndex(PreferredHandLeft) != INDEX_NONE)
    {
        return PreferredHandLeft;
    }

    if (RefSkeleton.GetNum() > 1)
    {
        return RefSkeleton.GetBoneName(RefSkeleton.GetNum() - 1);
    }

    return RefSkeleton.GetNum() == 1 ? RefSkeleton.GetBoneName(0) : NAME_None;
}

FString SanitizeControlRigElementNameToken(const FString& Value)
{
    FString Output = Value.ToLower();
    for (TCHAR& Character : Output)
    {
        if (!FChar::IsAlnum(Character))
        {
            Character = TEXT('_');
        }
    }
    return Output;
}

bool AuthorControlRigSourceFkControlFixture(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const FString& RequestedTargetBone,
    const FString& RequestedShapeName,
    const FTransform& ShapeTransform,
    const FString& SourceAssetPath,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (RefSkeleton.GetNum() <= 0)
    {
        OutFailureReason = TEXT("Control Rig custom control fixture requires a non-empty source skeleton");
        return false;
    }

    URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy();
    URigHierarchyController* Controller = ControlRigBlueprint->GetHierarchyController();
    if (!IsValid(Hierarchy) || !IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig hierarchy or hierarchy controller was unavailable");
        return false;
    }
    if (ShapeTransform.ContainsNaN() || !ShapeTransform.IsValid() || !IsPositiveFiniteScale3D(ShapeTransform.GetScale3D()))
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig control shape transform is invalid: %s"), *ExportTransformText(ShapeTransform));
        return false;
    }

    const FName TargetBone = ChooseControlRigFixtureTargetBone(RefSkeleton, RequestedTargetBone);
    if (TargetBone.IsNone())
    {
        OutFailureReason = RequestedTargetBone.IsEmpty()
            ? TEXT("Control Rig custom control fixture could not choose a target bone")
            : FString::Printf(TEXT("Control Rig custom control target bone '%s' was not found in the source skeleton"), *RequestedTargetBone);
        return false;
    }

    const FRigElementKey TargetBoneKey(TargetBone, ERigElementType::Bone);
    if (Hierarchy->Find<FRigBoneElement>(TargetBoneKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig hierarchy does not contain target bone '%s' after source import"), *TargetBone.ToString());
        return false;
    }

    const FString ControlNameToken = SanitizeControlRigElementNameToken(TargetBone.ToString());
    const FName ControlName(*FString::Printf(TEXT("codex_%s_control"), *ControlNameToken));
    const FRigElementKey ParentKey = Hierarchy->GetFirstParent(TargetBoneKey);
    const FName ShapeName(*RequestedShapeName);
    const FControlRigShapeDefinition* ShapeDefinition = nullptr;
    if (!ResolveControlRigShapeDefinitionStrict(ControlRigBlueprint, ShapeName, ShapeDefinition, OutFailureReason))
    {
        return false;
    }

    FRigControlSettings Settings;
    Settings.AnimationType = ERigControlAnimationType::AnimationControl;
    Settings.ControlType = ERigControlType::EulerTransform;
    Settings.DisplayName = FName(*FString::Printf(TEXT("Codex_%s_FK"), *TargetBone.ToString()));
    Settings.bShapeVisible = true;
    Settings.ShapeVisibility = ERigControlVisibility::BasedOnSelection;
    Settings.ShapeName = ShapeName;
    Settings.ShapeColor = FLinearColor(0.05f, 0.42f, 1.0f, 1.0f);

    const FRigElementKey ControlKey = Controller->AddControl(
        ControlName,
        ParentKey,
        Settings,
        FRigControlValue::Make(FEulerTransform(FTransform::Identity)),
        FTransform::Identity,
        ShapeTransform,
        false,
        false);
    if (!ControlKey.IsValid() || Hierarchy->Find<FRigControlElement>(ControlKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add Control Rig FK control for bone '%s'"), *TargetBone.ToString());
        return false;
    }

    Hierarchy->SetControlShapeTransform(ControlKey, ShapeTransform, true, false);
    Hierarchy->SetControlShapeTransform(ControlKey, ShapeTransform, false, false);

    FTransform OffsetTransform = FTransform::Identity;
    if (ParentKey.IsValid())
    {
        const FTransform BoneGlobalTransform = Hierarchy->GetGlobalTransform(TargetBoneKey, true);
        const FTransform ParentGlobalTransform = Hierarchy->GetGlobalTransform(ParentKey, true);
        OffsetTransform = BoneGlobalTransform.GetRelativeTransform(ParentGlobalTransform);
    }
    else
    {
        OffsetTransform = Hierarchy->GetLocalTransform(TargetBoneKey, true);
    }
    OffsetTransform.NormalizeRotation();
    Hierarchy->SetControlOffsetTransform(ControlKey, OffsetTransform, true, false, false, false);
    Hierarchy->SetControlOffsetTransform(ControlKey, OffsetTransform, false, false, false, false);

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlFixture"), TEXT("source_fk_control"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlName"), ControlKey.Name.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlTargetBone"), TargetBone.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlType"), TEXT("EulerTransform"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeVisible"), TEXT("true"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeName"), Settings.ShapeName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeColor"), Settings.ShapeColor.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeTransform"), ExportTransformText(ShapeTransform));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlSourceAsset"), SourceAssetPath);
    return true;
}

UControlRigBlueprint* AuthorControlRigBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
    bool bModular = false;
    Operation->TryGetBoolField(TEXT("modular"), bModular);
    bool bIncludeControls = false;
    Operation->TryGetBoolField(TEXT("include_controls"), bIncludeControls);
    FString RequestedControlTargetBone;
    Operation->TryGetStringField(TEXT("control_target_bone"), RequestedControlTargetBone);
    RequestedControlTargetBone.TrimStartAndEndInline();
    const bool bHasControlShapeOptions = Operation->HasField(TEXT("control_shape_name"))
        || Operation->HasField(TEXT("control_shape_translation"))
        || Operation->HasField(TEXT("control_shape_rotation"))
        || Operation->HasField(TEXT("control_shape_scale"));
    FString RequestedControlShapeName(TEXT("Default"));
    FVector ControlShapeTranslation = FVector::ZeroVector;
    FVector ControlShapeRotationEuler = FVector::ZeroVector;
    FVector ControlShapeScale = FVector::OneVector;
    if (bHasControlShapeOptions && !bIncludeControls)
    {
        OutFailureReason = TEXT("Control Rig control_shape_* fields require include_controls=true");
        return nullptr;
    }
    if (bIncludeControls)
    {
        Operation->TryGetStringField(TEXT("control_shape_name"), RequestedControlShapeName);
        RequestedControlShapeName.TrimStartAndEndInline();
        if (RequestedControlShapeName.IsEmpty())
        {
            OutFailureReason = TEXT("control_shape_name must not be empty when include_controls=true");
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_translation"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_translation"), ControlShapeTranslation, OutFailureReason))
        {
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_rotation"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_rotation"), ControlShapeRotationEuler, OutFailureReason))
        {
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_scale"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_scale"), ControlShapeScale, OutFailureReason))
        {
            return nullptr;
        }
        if (!IsFiniteVector3(ControlShapeTranslation) || !IsFiniteVector3(ControlShapeRotationEuler) || !IsPositiveFiniteScale3D(ControlShapeScale))
        {
            OutFailureReason = FString::Printf(
                TEXT("Control Rig control shape transform components must be finite and scale must be positive. translation=%s rotation=%s scale=%s"),
                *ControlShapeTranslation.ToString(),
                *ControlShapeRotationEuler.ToString(),
                *ControlShapeScale.ToString());
            return nullptr;
        }
    }
    FString SolveMode;
    Operation->TryGetStringField(TEXT("solve_mode"), SolveMode);
    SolveMode.TrimStartAndEndInline();
    const bool bHasSolveMode = !SolveMode.IsEmpty();
    FVector TranslationOffset = FVector::ZeroVector;
    double VehicleWheelRadiusCm = 34.0;
    double VehicleDriveDistanceCm = 150.0;
    double VehicleSteerDegrees = 28.0;
    bool bPropagateToChildren = true;
    Operation->TryGetBoolField(TEXT("propagate_to_children"), bPropagateToChildren);
    FString RequestedTargetBone;
    Operation->TryGetStringField(TEXT("target_bone"), RequestedTargetBone);
    RequestedTargetBone.TrimStartAndEndInline();
    if (bHasSolveMode)
    {
        if (bModular)
        {
            OutFailureReason = TEXT("Authored solve fixtures are supported only for non-modular Control Rig Blueprints");
            return nullptr;
        }
        if (!SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported Control Rig solve_mode '%s'. Supported modes are root-translation, bone-translation, and vehicle-wheel-spin-steer."), *SolveMode);
            return nullptr;
        }
        if (SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase)
            || SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase))
        {
            if (!TryReadVector3Field(Operation, TEXT("translation_offset"), TranslationOffset, OutFailureReason))
            {
                return nullptr;
            }
            if (SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase) && RequestedTargetBone.IsEmpty())
            {
                OutFailureReason = TEXT("target_bone is required for Control Rig solve_mode bone-translation");
                return nullptr;
            }
        }
        else
        {
            Operation->TryGetNumberField(TEXT("vehicle_wheel_radius"), VehicleWheelRadiusCm);
            Operation->TryGetNumberField(TEXT("vehicle_drive_distance"), VehicleDriveDistanceCm);
            Operation->TryGetNumberField(TEXT("vehicle_steer_degrees"), VehicleSteerDegrees);
            if (!FMath::IsFinite(VehicleWheelRadiusCm) || VehicleWheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_wheel_radius must be finite and positive: %.6f"), VehicleWheelRadiusCm);
                return nullptr;
            }
            if (!FMath::IsFinite(VehicleDriveDistanceCm) || FMath::Abs(VehicleDriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_drive_distance must be finite and non-zero: %.6f"), VehicleDriveDistanceCm);
                return nullptr;
            }
            if (!FMath::IsFinite(VehicleSteerDegrees) || FMath::Abs(VehicleSteerDegrees) > 75.0)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_steer_degrees must be finite and within +/-75 degrees: %.6f"), VehicleSteerDegrees);
                return nullptr;
            }
        }
    }
    if (bIncludeControls && bModular)
    {
        OutFailureReason = TEXT("Authored custom control fixtures are currently supported only for non-modular Control Rig Blueprints");
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UControlRigBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!MoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
        {
            return nullptr;
        }
        ExistingObject = nullptr;
    }

    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(ExistingObject);
    const bool bCreated = ControlRigBlueprint == nullptr;
    if (ControlRigBlueprint == nullptr)
    {
        UControlRigBlueprintFactory* ControlRigFactory = NewObject<UControlRigBlueprintFactory>();
        ControlRigFactory->ParentClass = bModular ? UModularRig::StaticClass() : UControlRig::StaticClass();
        ControlRigBlueprint = Cast<UControlRigBlueprint>(ControlRigFactory->FactoryCreateNew(
            UControlRigBlueprint::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Control Rig Blueprint: %s"), *AssetPath);
        return nullptr;
    }
    if (!bHasSolveMode && (bCreated || bReplaceExisting))
    {
        ClearCodexControlRigSolveMetadata(ControlRigBlueprint);
    }
    if (!bIncludeControls && (bCreated || bReplaceExisting))
    {
        ClearCodexControlRigControlMetadata(ControlRigBlueprint);
    }

    FString SourceAssetPath;
    Operation->TryGetStringField(TEXT("source_asset"), SourceAssetPath);
    if (bHasSolveMode && SourceAssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("source_asset is required for authored Control Rig solve fixtures");
        return nullptr;
    }
    if (bIncludeControls && SourceAssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("source_asset is required for authored Control Rig custom control fixtures");
        return nullptr;
    }
    if (!SourceAssetPath.IsEmpty())
    {
        FAssetData SourceAssetData;
        UObject* SourceAsset = LoadAssetFromPath(AssetRegistry, SourceAssetPath, SourceAssetData);
        USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(SourceAsset);
        USkeleton* Skeleton = SkeletalMesh ? SkeletalMesh->GetSkeleton() : Cast<USkeleton>(SourceAsset);
        if (!IsValid(Skeleton))
        {
            OutFailureReason = FString::Printf(TEXT("Control Rig source must be a skeletal mesh or skeleton: %s"), *SourceAssetPath);
            return nullptr;
        }

        if (URigHierarchyController* Controller = ControlRigBlueprint->GetHierarchyController())
        {
            if (SkeletalMesh)
            {
                Controller->ImportBonesFromSkeletalMesh(SkeletalMesh, NAME_None, true, true, false, false);
                Controller->ImportCurvesFromSkeletalMesh(SkeletalMesh, NAME_None, false, false);
            }
            else
            {
                Controller->ImportBones(Skeleton, NAME_None, true, true, false, false);
                Controller->ImportCurves(Skeleton, NAME_None, false, false);
            }
        }
        else
        {
            OutFailureReason = TEXT("Control Rig hierarchy controller was unavailable");
            return nullptr;
        }

        ControlRigBlueprint->GetSourceHierarchyImport() = Skeleton;
        ControlRigBlueprint->GetSourceCurveImport() = Skeleton;
        if (SkeletalMesh)
        {
            ControlRigBlueprint->SetPreviewMesh(SkeletalMesh);
        }
        ControlRigBlueprint->PropagateHierarchyFromBPToInstances();

        if (bIncludeControls)
        {
            const FReferenceSkeleton& RefSkeleton = SkeletalMesh ? SkeletalMesh->GetRefSkeleton() : Skeleton->GetReferenceSkeleton();
            FTransform ControlShapeTransform(
                FRotator(ControlShapeRotationEuler.X, ControlShapeRotationEuler.Y, ControlShapeRotationEuler.Z),
                ControlShapeTranslation,
                ControlShapeScale);
            ControlShapeTransform.NormalizeRotation();
            if (!AuthorControlRigSourceFkControlFixture(
                ControlRigBlueprint,
                RefSkeleton,
                RequestedControlTargetBone,
                RequestedControlShapeName,
                ControlShapeTransform,
                SourceAssetPath,
                OutFailureReason))
            {
                return nullptr;
            }
        }

        if (bHasSolveMode)
        {
            const FReferenceSkeleton& RefSkeleton = SkeletalMesh ? SkeletalMesh->GetRefSkeleton() : Skeleton->GetReferenceSkeleton();
            if (RefSkeleton.GetNum() <= 0)
            {
                OutFailureReason = FString::Printf(TEXT("Control Rig source has an empty reference skeleton: %s"), *SourceAssetPath);
                return nullptr;
            }

            if (SolveMode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase)
                || SolveMode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase))
            {
                if (!AuthorControlRigVehicleWheelSolve(
                    ControlRigBlueprint,
                    RefSkeleton,
                    VehicleWheelRadiusCm,
                    VehicleDriveDistanceCm,
                    VehicleSteerDegrees,
                    OutFailureReason))
                {
                    return nullptr;
                }
            }
            else
            {
                FName TargetBone = NAME_None;
                if (SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase))
                {
                    TargetBone = RefSkeleton.GetBoneName(0);
                }
                else
                {
                    TargetBone = FName(*RequestedTargetBone);
                }

                FTransform ReferenceGlobalTransform = FTransform::Identity;
                if (!TryGetReferenceSkeletonComponentTransform(RefSkeleton, TargetBone, ReferenceGlobalTransform))
                {
                    OutFailureReason = FString::Printf(TEXT("Control Rig solve target bone '%s' was not found in source skeleton %s"), *TargetBone.ToString(), *SourceAssetPath);
                    return nullptr;
                }

                FTransform ExpectedGlobalTransform = ReferenceGlobalTransform;
                ExpectedGlobalTransform.SetLocation(ReferenceGlobalTransform.GetLocation() + TranslationOffset);
                if (!AuthorControlRigExpectedSetTransformSolve(
                    ControlRigBlueprint,
                    TargetBone,
                    TranslationOffset,
                    ExpectedGlobalTransform,
                    bPropagateToChildren,
                    OutFailureReason))
                {
                    return nullptr;
                }
            }
            SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSourceAsset"), SourceAssetPath);
        }
    }

    if (!bModular)
    {
        ControlRigBlueprint->RecompileVM();
    }
    FKismetEditorUtilities::CompileBlueprint(ControlRigBlueprint);
    ControlRigBlueprint->PostEditChange();
    ControlRigBlueprint->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(ControlRigBlueprint);
    }
    return ControlRigBlueprint;
}

} // namespace CodexAssetAutomation::CommandletPrivate
