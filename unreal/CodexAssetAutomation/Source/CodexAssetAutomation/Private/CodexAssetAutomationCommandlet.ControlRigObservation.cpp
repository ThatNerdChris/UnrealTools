#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

void AppendUniqueRigKeys(TArray<FRigElementKey>& Keys, const TArray<FRigElementKey>& Incoming)
{
    for (const FRigElementKey& Key : Incoming)
    {
        if (Key.IsValid())
        {
            Keys.AddUnique(Key);
        }
    }
}

FColor RigElementColor(const FRigElementKey& Key)
{
    switch (Key.Type)
    {
    case ERigElementType::Bone:
        return FColor(38, 84, 151, 255);
    case ERigElementType::Control:
        return FColor(187, 76, 42, 255);
    case ERigElementType::Null:
        return FColor(41, 130, 96, 255);
    default:
        return FColor(76, 76, 76, 255);
    }
}

TSharedRef<FJsonObject> RenderControlRigHierarchyProjection(
    UObject* Asset,
    const FAssetData& AssetData,
    URigHierarchy* Hierarchy,
    const FString& OutputDir,
    const FString& Kind,
    const FString& ViewName,
    const FString& Source,
    const bool bInitialTransforms,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(Kind, AssetPath, ViewName);
    Image->SetStringField(TEXT("source"), Source);
    Image->SetBoolField(TEXT("initial_transforms"), bInitialTransforms);
    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!IsValid(Hierarchy))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig hierarchy was unavailable"));
        return Image;
    }

    const TArray<FRigElementKey> BoneKeys = Hierarchy->GetBoneKeys(true);
    const TArray<FRigElementKey> ControlKeys = Hierarchy->GetControlKeys(true);
    const TArray<FRigElementKey> NullKeys = Hierarchy->GetNullKeys(true);
    const TArray<FRigElementKey> RootKeys = Hierarchy->GetRootElementKeys();

    TArray<FRigElementKey> DrawableKeys;
    AppendUniqueRigKeys(DrawableKeys, BoneKeys);
    AppendUniqueRigKeys(DrawableKeys, ControlKeys);
    AppendUniqueRigKeys(DrawableKeys, NullKeys);
    AppendUniqueRigKeys(DrawableKeys, RootKeys);
    if (DrawableKeys.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig hierarchy contained no drawable bones, controls, nulls, or roots"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TMap<FRigElementKey, FVector2d> Projected;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    int32 InvalidTransformCount = 0;
    for (const FRigElementKey& Key : DrawableKeys)
    {
        FTransform Transform = Hierarchy->GetGlobalTransform(Key, bInitialTransforms);
        if (Transform.ContainsNaN() || !Transform.IsValid())
        {
            ++InvalidTransformCount;
            Transform = FTransform::Identity;
        }
        const FVector Location = Transform.GetLocation();
        const FVector2d Point = ProjectObservationPoint(FVector3d(Location.X, Location.Y, Location.Z), U, V);
        Projected.Add(Key, Point);
        ExpandProjectionBounds(Point, Min, Max);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor ParentLineColor(42, 90, 145, 255);
    const FColor NonBoneParentLineColor(126, 126, 118, 255);
    int32 DrawnParentLineCount = 0;
    int32 RootCount = 0;
    for (const FRigElementKey& Key : DrawableKeys)
    {
        const FVector2d* ProjectedPoint = Projected.Find(Key);
        if (ProjectedPoint == nullptr)
        {
            continue;
        }

        const FRigElementKey ParentKey = Hierarchy->GetFirstParent(Key);
        const FVector2d* ParentPoint = ParentKey.IsValid() ? Projected.Find(ParentKey) : nullptr;
        if (ParentPoint != nullptr)
        {
            DrawLine(
                Pixels,
                Size,
                Size,
                ProjectedPointToPixel(*ParentPoint, Min, Max, Size, Margin),
                ProjectedPointToPixel(*ProjectedPoint, Min, Max, Size, Margin),
                Key.Type == ERigElementType::Bone ? ParentLineColor : NonBoneParentLineColor,
                Key.Type == ERigElementType::Bone ? 2 : 1
            );
            ++DrawnParentLineCount;
        }
        else
        {
            ++RootCount;
        }
    }

    for (const FRigElementKey& Key : DrawableKeys)
    {
        const FVector2d* Point = Projected.Find(Key);
        if (Point == nullptr)
        {
            continue;
        }
        const int32 Radius = Key.Type == ERigElementType::Control ? 3 : 2;
        const FIntPoint Pixel = ProjectedPointToPixel(*Point, Min, Max, Size, Margin);
        DrawPoint(Pixels, Size, Size, Pixel.X, Pixel.Y, RigElementColor(Key), Radius);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidTransformCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("hierarchy_total_count"), Hierarchy->Num());
    Image->SetNumberField(TEXT("drawable_key_count"), DrawableKeys.Num());
    Image->SetNumberField(TEXT("bone_count"), BoneKeys.Num());
    Image->SetNumberField(TEXT("control_count"), ControlKeys.Num());
    Image->SetNumberField(TEXT("null_count"), NullKeys.Num());
    Image->SetNumberField(TEXT("root_count"), RootKeys.Num());
    Image->SetNumberField(TEXT("drawn_root_or_unresolved_parent_count"), RootCount);
    Image->SetNumberField(TEXT("drawn_parent_line_count"), DrawnParentLineCount);
    Image->SetNumberField(TEXT("invalid_transform_count"), InvalidTransformCount);
    return Image;
}

void AppendControlRigFailureImage(UObject* Asset, const FAssetData& AssetData, const FString& Kind, const FString& ViewName, const FString& Reason, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    TSharedRef<FJsonObject> Image = BuildImageRecord(Kind, IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString(), ViewName);
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), Reason);
    VisualImages.Add(JsonObjectValue(Image));
}

void AppendControlRigObservationImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(Asset);
    if (!IsValid(ControlRigBlueprint))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_hierarchy_projection"), TEXT("blueprint_initial_front"), TEXT("Asset is not a UControlRigBlueprint"), VisualImages);
        return;
    }

    URigHierarchy* BlueprintHierarchy = ControlRigBlueprint->GetHierarchy();
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        BlueprintHierarchy,
        OutputDir,
        TEXT("control_rig_hierarchy_projection"),
        TEXT("blueprint_initial_front"),
        TEXT("UControlRigBlueprint.GetHierarchy initial global transforms"),
        true,
        FVector3d(0.0, 1.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        BlueprintHierarchy,
        OutputDir,
        TEXT("control_rig_hierarchy_projection"),
        TEXT("blueprint_initial_side"),
        TEXT("UControlRigBlueprint.GetHierarchy initial global transforms"),
        true,
        FVector3d(1.0, 0.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));

    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!Blueprint || Blueprint->GeneratedClass == nullptr)
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated Control Rig class is missing"), VisualImages);
        return;
    }
    if (!Blueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass()) || Blueprint->GeneratedClass->HasAnyClassFlags(CLASS_Abstract))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated class is not an instantiable UControlRig subclass"), VisualImages);
        return;
    }

    UControlRig* RigInstance = NewObject<UControlRig>(GetTransientPackage(), Blueprint->GeneratedClass);
    if (!IsValid(RigInstance))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated Control Rig instance could not be created"), VisualImages);
        return;
    }

    RigInstance->Initialize(true);
    if (USkeletalMesh* PreviewMesh = ControlRigBlueprint->GetPreviewMesh())
    {
        RigInstance->SetBoneInitialTransformsFromSkeletalMesh(PreviewMesh);
    }
    RigInstance->RequestInit();
    if (!RigInstance->CanExecute())
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Runtime Control Rig reported CanExecute=false after initialization"), VisualImages);
        return;
    }

    RigInstance->SetEventQueue({FRigUnit_PrepareForExecution::EventName});
    RigInstance->Evaluate_AnyThread();
    RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
    RigInstance->Evaluate_AnyThread();

    URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy();
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        RuntimeHierarchy,
        OutputDir,
        TEXT("control_rig_runtime_pose_projection"),
        TEXT("runtime_forward_solve_front"),
        TEXT("Generated UControlRig initialized, RequestInit called, PrepareForExecution and BeginExecution event queues evaluated, then URigHierarchy current global transforms sampled"),
        false,
        FVector3d(0.0, 1.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        RuntimeHierarchy,
        OutputDir,
        TEXT("control_rig_runtime_pose_projection"),
        TEXT("runtime_forward_solve_side"),
        TEXT("Generated UControlRig initialized, RequestInit called, PrepareForExecution and BeginExecution event queues evaluated, then URigHierarchy current global transforms sampled"),
        false,
        FVector3d(1.0, 0.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
}

} // namespace CodexAssetAutomation::CommandletPrivate
