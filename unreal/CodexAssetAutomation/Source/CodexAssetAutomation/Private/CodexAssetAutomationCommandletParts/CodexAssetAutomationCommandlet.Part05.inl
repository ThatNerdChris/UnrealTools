        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, WireColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.A.X, Triangle.A.Y, VertexColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.B.X, Triangle.B.Y, VertexColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.C.X, Triangle.C.Y, VertexColor, 1);
        DrawnEdgeCount += 3;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Sequence->GetPathName()) : AssetData.PackageName.ToString();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength()))).Replace(TEXT("."), TEXT("_"));
    const FString MeshName = SanitizeObservationFileName(SkeletalMesh->GetName());
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + MeshName + TEXT("_skinned_") + SafeTime + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    TArray<TSharedPtr<FJsonValue>> SectionMaterialObjects;
    for (const FSkinnedSectionMaterialStats& Stats : SectionMaterialStats)
    {
        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
        SectionObject->SetNumberField(TEXT("section_index"), Stats.SectionIndex);
        SectionObject->SetNumberField(TEXT("material_index"), Stats.MaterialIndex);
        SectionObject->SetStringField(TEXT("material_slot_name"), Stats.MaterialSlotName.IsNone() ? TEXT("<none>") : Stats.MaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("imported_material_slot_name"), Stats.ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : Stats.ImportedMaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("material"), Stats.MaterialPath);
        SectionObject->SetBoolField(TEXT("material_resolved"), !Stats.MaterialPath.IsEmpty());
        SectionObject->SetNumberField(TEXT("triangle_count"), Stats.TriangleCount);
        SectionObject->SetNumberField(TEXT("filled_triangle_count"), Stats.FilledTriangleCount);
        SectionObject->SetStringField(TEXT("color_rgba"), ObservationColorToRgbaString(Stats.Color));
        SectionMaterialObjects.Add(JsonObjectValue(SectionObject));
    }

    Image->SetStringField(TEXT("status"), InvalidInfluenceCount == 0 && InvalidIndexCount == 0 && InvalidLocalTransformCount == 0 && UnmappedBoneCount == 0 && UnknownMaterialTriangleCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);
    Image->SetNumberField(TEXT("time_seconds"), FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength())));
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("lod_vertex_count"), static_cast<double>(LODModel.NumVertices));
    Image->SetNumberField(TEXT("section_count"), LODModel.Sections.Num());
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("material_slot_count"), SkeletalMaterials.Num());
    Image->SetNumberField(TEXT("resolved_material_slot_count"), ResolvedMaterialIndices.Num());
    Image->SetNumberField(TEXT("unknown_material_triangle_count"), UnknownMaterialTriangleCount);
    Image->SetArrayField(TEXT("section_materials"), SectionMaterialObjects);
    Image->SetNumberField(TEXT("drawn_edge_count"), DrawnEdgeCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetNumberField(TEXT("invalid_influence_count"), InvalidInfluenceCount);
    Image->SetNumberField(TEXT("zero_weight_vertex_count"), ZeroWeightVertexCount);
    Image->SetNumberField(TEXT("min_weight_sum"), MinWeightSum == TNumericLimits<int32>::Max() ? 0 : MinWeightSum);
    Image->SetNumberField(TEXT("max_weight_sum"), MaxWeightSum);
    Image->SetNumberField(TEXT("mapped_bone_count"), MappedBoneCount);
    Image->SetNumberField(TEXT("unmapped_bone_count"), UnmappedBoneCount);
    Image->SetNumberField(TEXT("invalid_local_transform_count"), InvalidLocalTransformCount);
    Image->SetStringField(TEXT("render_style"), TEXT("filled_material_slot_cpu_skinned_projection_with_wire_overlay"));
    Image->SetStringField(TEXT("material_assignment_source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.MaterialIndex resolved through USkeletalMesh.GetMaterials"));
    Image->SetStringField(TEXT("shading_source"), TEXT("deterministic triangle normals from CPU-skinned LOD0 vertices with stable material-slot colors"));
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel LOD0 soft vertices, section material indices, and index buffer skinned with USkeletalMesh.GetRefBasesInvMatrix plus UAnimSequence.GetBoneTransform"));
    return Image;
}

TSharedRef<FJsonObject> RenderAnimationPoseSkeletonProjection(
    UAnimSequence* Sequence,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Sequence) ? Sequence->GetPathName() : AssetData.GetObjectPathString();
    const FString SampleViewName = FString::Printf(TEXT("pose_%d_%s"), SampleIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_pose_skeleton_projection"), AssetPath, SampleViewName);
    if (!IsValid(Sequence))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence has no valid skeleton"));
        return Image;
    }

    const FReferenceSkeleton& RefSkeleton = Skeleton->GetReferenceSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    const TArray<FTransform>& ReferencePose = RefSkeleton.GetRefBonePose();
    if (BoneCount <= 0 || ReferencePose.Num() < BoneCount)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation skeleton reference pose is unavailable"));
        return Image;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);
    TArray<FTransform> LocalPose;
    LocalPose.SetNum(BoneCount);
    int32 InvalidLocalTransformCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        FTransform BoneTransform = ReferencePose[BoneIndex];
        Sequence->GetBoneTransform(BoneTransform, FSkeletonPoseBoneIndex(BoneIndex), FAnimExtractContext(ClampedTime), false);
        if (BoneTransform.ContainsNaN() || !BoneTransform.IsValid())
        {
            ++InvalidLocalTransformCount;
            BoneTransform = ReferencePose[BoneIndex];
        }
        LocalPose[BoneIndex] = BoneTransform;
    }

    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(BoneCount);
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalPose[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalPose[BoneIndex];
    }

    TArray<FVector2d> Projected;
    Projected.SetNum(BoneCount);
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FVector Location = ComponentTransforms[BoneIndex].GetLocation();
        const FVector3d Position(Location.X, Location.Y, Location.Z);
        const FVector2d Point(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected[BoneIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 38;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor BoneColor(38, 84, 151, 255);
    const FColor JointColor(186, 50, 54, 255);
    int32 DrawnBoneCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FIntPoint BonePoint = ProjectedPointToPixel(Projected[BoneIndex], Min, Max, Size, Margin);
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        if (ParentIndex >= 0 && Projected.IsValidIndex(ParentIndex))
        {
            DrawLine(Pixels, Size, Size, ProjectedPointToPixel(Projected[ParentIndex], Min, Max, Size, Margin), BonePoint, BoneColor, 2);
            ++DrawnBoneCount;
        }
        DrawPoint(Pixels, Size, Size, BonePoint.X, BonePoint.Y, JointColor, 2);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Sequence->GetPathName()) : AssetData.PackageName.ToString();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), ClampedTime).Replace(TEXT("."), TEXT("_"));
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_animation_pose_") + SafeTime + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidLocalTransformCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);
    Image->SetNumberField(TEXT("time_seconds"), ClampedTime);
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("bone_count"), BoneCount);
    Image->SetNumberField(TEXT("drawn_bone_count"), DrawnBoneCount);
    Image->SetNumberField(TEXT("invalid_local_transform_count"), InvalidLocalTransformCount);
    Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
    Image->SetStringField(TEXT("source"), TEXT("UAnimSequence.GetBoneTransform with FSkeletonPoseBoneIndex"));
    return Image;
}

void AppendAnimationPoseObservationImages(UAnimSequence* Sequence, const FAssetData& AssetData, const FString& OutputDir, IAssetRegistry& AssetRegistry, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    if (!IsValid(Sequence))
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_pose_skeleton_projection"), AssetData.GetObjectPathString(), TEXT("pose"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    TArray<double> SampleTimes;
    SampleTimes.Add(0.0);
    if (PlayLength > 0.0)
    {
        SampleTimes.Add(PlayLength * 0.5);
        SampleTimes.Add(PlayLength);
    }

    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };
    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) }
    };

    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        for (const FProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderAnimationPoseSkeletonProjection(Sequence, AssetData, OutputDir, SampleIndex, SampleTimes[SampleIndex], View.Name, View.U, View.V)));
        }
    }

    FString MeshResolution;
    USkeletalMesh* SkinnedMesh = ResolveSkeletalMeshForAnimationObservation(Sequence, AssetRegistry, MeshResolution);
    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        for (const FProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderAnimationSkinnedMeshProjection(Sequence, SkinnedMesh, AssetData, MeshResolution, OutputDir, SampleIndex, SampleTimes[SampleIndex], View.Name, View.U, View.V)));
        }
    }
}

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

struct FMaterialObservationNode
{
    const UMaterialExpression* Expression = nullptr;
    int32 Index = INDEX_NONE;
    FVector2D EditorPosition = FVector2D::ZeroVector;
    FIntPoint Pixel = FIntPoint::ZeroValue;
    FColor Color = FColor::White;
};

struct FMaterialObservationEdge
{
    int32 FromIndex = INDEX_NONE;
    int32 ToIndex = INDEX_NONE;
    FString RootInputName;
};

FColor MaterialExpressionClassColor(const UMaterialExpression* Expression)
{
    if (!Expression || !Expression->GetClass())
    {
        return FColor(130, 130, 124, 255);
    }

    const FString ClassName = Expression->GetClass()->GetName();
    if (ClassName.Contains(TEXT("Texture")))
    {
        return FColor(47, 111, 165, 255);
    }
    if (ClassName.Contains(TEXT("Vector")))
    {
        return FColor(190, 103, 48, 255);
    }
    if (ClassName.Contains(TEXT("Scalar")) || ClassName.Contains(TEXT("Constant")))
    {
        return FColor(123, 91, 154, 255);
    }
    if (ClassName.Contains(TEXT("Multiply")) || ClassName.Contains(TEXT("Add")) || ClassName.Contains(TEXT("Subtract")) || ClassName.Contains(TEXT("Divide")))
    {
        return FColor(62, 139, 95, 255);
    }
    if (ClassName.Contains(TEXT("Parameter")))
    {
        return FColor(38, 144, 126, 255);
    }
    return StableObservationColor(ClassName);
}

const FExpressionInput* TryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container)
{
    if (!StructProperty || !StructProperty->Struct || Container == nullptr)
    {
        return nullptr;
    }
    const FString StructName = StructProperty->Struct->GetName();
    if (StructProperty->Struct->FindPropertyByName(TEXT("Expression")) == nullptr
        || (StructName != TEXT("ExpressionInput") && !StructName.EndsWith(TEXT("MaterialInput"))))
    {
        return nullptr;
    }
    return StructProperty->ContainerPtrToValuePtr<FExpressionInput>(Container);
}

void AppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FMaterialObservationEdge>& OutEdges)
{
    if (Container == nullptr || Struct == nullptr || OwnerIndex == INDEX_NONE)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(Struct, EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = TryGetExpressionInputProperty(StructProperty, Container);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = OwnerIndex;
        OutEdges.Add(Edge);
    }
}

void AppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FMaterialObservationEdge>& OutEdges)
{
    if (!EditorOnlyData)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(EditorOnlyData->GetClass(), EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = TryGetExpressionInputProperty(StructProperty, EditorOnlyData);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = INDEX_NONE;
        Edge.RootInputName = PropertyIt->GetName();
        OutEdges.Add(Edge);
    }
}

TSharedRef<FJsonObject> RenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("material_graph_summary"), AssetPath, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterial.GetExpressions plus UMaterialEditorOnlyData root expression inputs"));

    if (!IsValid(MaterialInterface))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const UMaterial* BaseMaterial = MaterialInterface->GetMaterial();
    if (!BaseMaterial)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material interface did not resolve a base UMaterial"));
        return Image;
    }

#if WITH_EDITORONLY_DATA
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = BaseMaterial->GetExpressions();
    constexpr int32 Width = 1024;
    constexpr int32 Height = 768;
    constexpr int32 Margin = 54;
    constexpr int32 RootLaneX = Width - 66;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    TArray<FMaterialObservationNode> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    double MinX = TNumericLimits<double>::Max();
    double MinY = TNumericLimits<double>::Max();
    double MaxX = TNumericLimits<double>::Lowest();
    double MaxY = TNumericLimits<double>::Lowest();
    int32 NodeIndex = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }

        FMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = MaterialExpressionClassColor(Expression);
        Nodes.Add(Node);
        NodeIndices.Add(Expression, NodeIndex);
        MinX = FMath::Min(MinX, static_cast<double>(Expression->MaterialExpressionEditorX));
        MinY = FMath::Min(MinY, static_cast<double>(Expression->MaterialExpressionEditorY));
        MaxX = FMath::Max(MaxX, static_cast<double>(Expression->MaterialExpressionEditorX));
        MaxY = FMath::Max(MaxY, static_cast<double>(Expression->MaterialExpressionEditorY));
        ++NodeIndex;
        if (Nodes.Num() >= 500)
        {
            break;
        }
    }

    const bool bUseEditorPositions = Nodes.Num() > 0 && !FMath::IsNearlyEqual(MinX, MaxX, 1.0) && !FMath::IsNearlyEqual(MinY, MaxY, 1.0);
    const int32 GraphRight = Width - 150;
    const int32 GraphBottom = Height - Margin;
    const int32 AvailableWidth = GraphRight - Margin;
    const int32 AvailableHeight = GraphBottom - Margin;
    const int32 GridColumns = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<double>(FMath::Max(1, Nodes.Num())))));
    for (FMaterialObservationNode& Node : Nodes)
    {
        if (bUseEditorPositions)
        {
            const double XRatio = (Node.EditorPosition.X - MinX) / FMath::Max(1.0, MaxX - MinX);
            const double YRatio = (Node.EditorPosition.Y - MinY) / FMath::Max(1.0, MaxY - MinY);
            Node.Pixel = FIntPoint(
                Margin + FMath::RoundToInt(XRatio * AvailableWidth),
                Margin + FMath::RoundToInt(YRatio * AvailableHeight));
        }
        else
        {
            const int32 Row = Node.Index / GridColumns;
            const int32 Column = Node.Index % GridColumns;
            const int32 GridRows = FMath::Max(1, FMath::CeilToInt(static_cast<double>(Nodes.Num()) / static_cast<double>(GridColumns)));
            Node.Pixel = FIntPoint(
                Margin + FMath::RoundToInt((static_cast<double>(Column) + 0.5) * AvailableWidth / static_cast<double>(GridColumns)),
                Margin + FMath::RoundToInt((static_cast<double>(Row) + 0.5) * AvailableHeight / static_cast<double>(GridRows)));
        }
    }

    TArray<FMaterialObservationEdge> Edges;
    for (const FMaterialObservationNode& Node : Nodes)
    {
        AppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }
    AppendMaterialRootInputEdges(BaseMaterial->GetEditorOnlyData(), NodeIndices, Edges);

    TMap<FString, int32> RootInputRows;
    for (const FMaterialObservationEdge& Edge : Edges)
    {
        if (Edge.ToIndex != INDEX_NONE || Edge.RootInputName.IsEmpty())
        {
            continue;
        }
        if (!RootInputRows.Contains(Edge.RootInputName))
        {
            RootInputRows.Add(Edge.RootInputName, RootInputRows.Num());
        }
    }

    const FColor EdgeColor(116, 120, 122, 255);
    const FColor RootEdgeColor(31, 100, 162, 255);
    const FColor NodeBorderColor(36, 38, 40, 255);
    const FColor RootColor(35, 94, 150, 255);
    for (const FMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex))
        {
            continue;
        }
        const FIntPoint From = Nodes[Edge.FromIndex].Pixel;
        if (Nodes.IsValidIndex(Edge.ToIndex))
        {
            DrawLine(Pixels, Width, Height, From, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
        }
        else
        {
            const int32* Row = RootInputRows.Find(Edge.RootInputName);
            const int32 RootCount = FMath::Max(1, RootInputRows.Num());
            const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(Row ? *Row : 0) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
            DrawLine(Pixels, Width, Height, From, FIntPoint(RootLaneX, RootY), RootEdgeColor, 2);
        }
    }

    for (const TPair<FString, int32>& RootInput : RootInputRows)
    {
        const int32 RootCount = FMath::Max(1, RootInputRows.Num());
        const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(RootInput.Value) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
        const FIntPoint RootMin(RootLaneX - 16, RootY - 16);
        const FIntPoint RootMax(RootLaneX + 16, RootY + 16);
        DrawFilledRect(Pixels, Width, Height, RootMin, RootMax, RootColor);
        DrawRectOutline(Pixels, Width, Height, RootMin, RootMax, NodeBorderColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        DrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        DrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        DrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(MaterialInterface->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Base material has no editor expression nodes; rendered empty-graph marker from the real UMaterial"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    Image->SetNumberField(TEXT("node_count"), Nodes.Num());
    Image->SetNumberField(TEXT("edge_count"), Edges.Num());
    Image->SetNumberField(TEXT("root_input_count"), RootInputRows.Num());
    Image->SetBoolField(TEXT("used_editor_positions"), bUseEditorPositions);
    Image->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    return Image;
#else
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available for material graph observation"));
    return Image;
#endif
}

TSharedRef<FJsonObject> RenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("material_instance_parameter_summary"), AssetPath, TEXT("overrides"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterialInstance scalar/vector/texture parameter override arrays"));

    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    if (!MaterialInstance)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset is not a UMaterialInstance"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const int32 ScalarCount = MaterialInstance->ScalarParameterValues.Num();
    const int32 VectorCount = MaterialInstance->VectorParameterValues.Num();
    const int32 TextureCount = MaterialInstance->TextureParameterValues.Num();
    const int32 RowCount = FMath::Max(1, ScalarCount + VectorCount + TextureCount);
    constexpr int32 Width = 1024;
    const int32 Height = FMath::Clamp(96 + RowCount * 42, 220, 900);
    constexpr int32 MarginX = 44;
    constexpr int32 TopY = 48;
    constexpr int32 RowHeight = 36;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor BorderColor(50, 54, 56, 255);
    const FColor ScalarColor(123, 91, 154, 255);
    const FColor VectorBorderColor(190, 103, 48, 255);
    const FColor TextureColor(47, 111, 165, 255);
    int32 RowIndex = 0;
    for (const FScalarParameterValue& Parameter : MaterialInstance->ScalarParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 6), FIntPoint(Width - MarginX, Y + 24), BorderColor, 1);
        const double Normalized = FMath::Clamp(static_cast<double>(Parameter.ParameterValue), 0.0, 1.0);
        const int32 FillRight = MarginX + FMath::RoundToInt(Normalized * static_cast<double>(Width - MarginX * 2));
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 1, Y + 7), FIntPoint(FillRight, Y + 23), ScalarColor);
        ++RowIndex;
    }

    for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FLinearColor& Value = Parameter.ParameterValue;
        const FColor SwatchColor = Value.ToFColor(true);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), SwatchColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), VectorBorderColor, 2);
        const int32 AlphaFill = FMath::RoundToInt(FMath::Clamp(static_cast<double>(Value.A), 0.0, 1.0) * static_cast<double>(Width - MarginX * 2 - 120));
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(MarginX + 120 + AlphaFill, Y + 22), VectorBorderColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(Width - MarginX, Y + 22), BorderColor, 1);
        ++RowIndex;
    }

    for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FString TexturePath = IsValid(Parameter.ParameterValue) ? Parameter.ParameterValue->GetPathName() : FString();
        const FColor TextureHashColor = TexturePath.IsEmpty() ? FColor(128, 128, 122, 255) : StableObservationColor(TexturePath);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), TextureColor);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 8, Y + 7), FIntPoint(MarginX + 88, Y + 23), TextureHashColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), BorderColor, 1);
        ++RowIndex;
    }

    if (ScalarCount + VectorCount + TextureCount == 0)
    {
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 70, Height / 2), FIntPoint(Width / 2 + 70, Height / 2), FColor(160, 91, 64, 255), 4);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(MaterialInstance->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_instance_parameters")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), RowIndex > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (RowIndex == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Material instance has no scalar, vector, or texture parameter overrides"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("parent"), MaterialInstance->Parent ? MaterialInstance->Parent->GetPathName() : FString());
    Image->SetNumberField(TEXT("scalar_override_count"), ScalarCount);
    Image->SetNumberField(TEXT("vector_override_count"), VectorCount);
    Image->SetNumberField(TEXT("texture_override_count"), TextureCount);
    Image->SetNumberField(TEXT("drawn_row_count"), RowIndex);
    return Image;
}

void AppendMaterialObservationImages(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderMaterialGraphSummary(MaterialInterface, AssetData, OutputDir)));
    if (Cast<UMaterialInstance>(MaterialInterface))
    {
        VisualImages.Add(JsonObjectValue(RenderMaterialInstanceParameterSummary(MaterialInterface, AssetData, OutputDir)));
    }
}

void AppendNiagaraObservationImages(UNiagaraSystem* NiagaraSystem, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const FString AssetPath = IsValid(NiagaraSystem) ? NiagaraSystem->GetPathName() : AssetData.GetObjectPathString();
    const FString ReportText = UCodexAssetAutomationBPLibrary::RenderNiagaraObservationImagesJson(NiagaraSystem, OutputDir);
    const TSharedPtr<FJsonObject> Report = ParseJsonObjectString(ReportText);
    const TArray<TSharedPtr<FJsonValue>>* Images = nullptr;
    if (Report.IsValid() && Report->TryGetArrayField(TEXT("visual_images"), Images) && Images != nullptr)
