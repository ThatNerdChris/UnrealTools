#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

TArray<FTransform> BuildAnimationMeshComponentTransforms(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    int32& OutMappedBoneCount,
    int32& OutUnmappedBoneCount,
    int32& OutInvalidLocalTransformCount)
{
    OutMappedBoneCount = 0;
    OutUnmappedBoneCount = 0;
    OutInvalidLocalTransformCount = 0;

    TArray<FTransform> ComponentTransforms;
    if (!IsValid(Sequence) || !IsValid(SkeletalMesh))
    {
        return ComponentTransforms;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        return ComponentTransforms;
    }

    const FReferenceSkeleton& MeshRefSkeleton = SkeletalMesh->GetRefSkeleton();
    const FReferenceSkeleton& SkeletonRefSkeleton = Skeleton->GetReferenceSkeleton();
    const int32 BoneCount = MeshRefSkeleton.GetNum();
    const TArray<FTransform>& MeshReferencePose = MeshRefSkeleton.GetRefBonePose();
    const TArray<FTransform>& SkeletonReferencePose = SkeletonRefSkeleton.GetRefBonePose();
    if (BoneCount <= 0 || MeshReferencePose.Num() < BoneCount)
    {
        return ComponentTransforms;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);

    TArray<FTransform> LocalPose;
    LocalPose.SetNum(BoneCount);
    for (int32 MeshBoneIndex = 0; MeshBoneIndex < BoneCount; ++MeshBoneIndex)
    {
        FTransform BoneTransform = MeshReferencePose[MeshBoneIndex];
        int32 SkeletonBoneIndex = Skeleton->GetSkeletonBoneIndexFromMeshBoneIndex(SkeletalMesh, MeshBoneIndex);
        if (SkeletonBoneIndex == INDEX_NONE)
        {
            SkeletonBoneIndex = SkeletonRefSkeleton.FindBoneIndex(MeshRefSkeleton.GetBoneName(MeshBoneIndex));
        }

        if (SkeletonBoneIndex != INDEX_NONE && SkeletonReferencePose.IsValidIndex(SkeletonBoneIndex))
        {
            BoneTransform = SkeletonReferencePose[SkeletonBoneIndex];
            Sequence->GetBoneTransform(BoneTransform, FSkeletonPoseBoneIndex(SkeletonBoneIndex), FAnimExtractContext(ClampedTime), false);
            ++OutMappedBoneCount;
        }
        else
        {
            ++OutUnmappedBoneCount;
        }

        if (BoneTransform.ContainsNaN() || !BoneTransform.IsValid())
        {
            ++OutInvalidLocalTransformCount;
            BoneTransform = MeshReferencePose[MeshBoneIndex];
        }
        LocalPose[MeshBoneIndex] = BoneTransform;
    }

    ComponentTransforms.SetNum(BoneCount);
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const int32 ParentIndex = MeshRefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalPose[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalPose[BoneIndex];
    }
    return ComponentTransforms;
}

USkeletalMesh* ResolveSkeletalMeshForAnimationObservation(UAnimSequence* Sequence, IAssetRegistry& AssetRegistry, FString& OutResolution)
{
    OutResolution.Empty();
    if (!IsValid(Sequence))
    {
        OutResolution = TEXT("animation sequence is invalid");
        return nullptr;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        OutResolution = TEXT("animation sequence has no valid skeleton");
        return nullptr;
    }

    if (USkeletalMesh* RetargetMesh = Sequence->GetRetargetSourceAsset().LoadSynchronous())
    {
        if (RetargetMesh->GetSkeleton() == Skeleton || Skeleton->IsCompatibleForEditor(RetargetMesh->GetSkeleton()))
        {
            OutResolution = TEXT("UAnimSequence.GetRetargetSourceAsset");
            return RetargetMesh;
        }
    }

    if (USkeletalMesh* AssetPreviewMesh = Skeleton->GetAssetPreviewMesh(Sequence))
    {
        OutResolution = TEXT("USkeleton.GetAssetPreviewMesh");
        return AssetPreviewMesh;
    }

    if (USkeletalMesh* PreviewMesh = Skeleton->GetPreviewMesh(true))
    {
        OutResolution = TEXT("USkeleton.GetPreviewMesh");
        return PreviewMesh;
    }

    if (USkeletalMesh* CompatibleMesh = Skeleton->FindCompatibleMesh())
    {
        OutResolution = TEXT("USkeleton.FindCompatibleMesh");
        return CompatibleMesh;
    }

    TArray<FAssetData> SkeletalMeshAssets;
    AssetRegistry.GetAssetsByClass(USkeletalMesh::StaticClass()->GetClassPathName(), SkeletalMeshAssets, true);
    for (const FAssetData& CandidateData : SkeletalMeshAssets)
    {
        UObject* CandidateObject = CandidateData.GetAsset();
        USkeletalMesh* CandidateMesh = Cast<USkeletalMesh>(CandidateObject);
        if (IsValid(CandidateMesh) && (CandidateMesh->GetSkeleton() == Skeleton || Skeleton->IsCompatibleForEditor(CandidateMesh->GetSkeleton())))
        {
            OutResolution = FString::Printf(TEXT("asset registry compatible skeletal mesh: %s"), *CandidateMesh->GetPathName());
            return CandidateMesh;
        }
    }

    OutResolution = TEXT("no compatible skeletal mesh found via retarget source, preview mesh, compatible mesh, or asset registry scan");
    return nullptr;
}

TSharedRef<FJsonObject> RenderAnimationSkinnedMeshProjection(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& MeshResolution,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Sequence) ? Sequence->GetPathName() : AssetData.GetObjectPathString();
    const FString SampleViewName = FString::Printf(TEXT("skinned_%d_%s"), SampleIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_skinned_mesh_projection"), AssetPath, SampleViewName);
    Image->SetStringField(TEXT("mesh_resolution"), MeshResolution);
    if (IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("skeletal_mesh"), SkeletalMesh->GetPathName());
    }

    if (!IsValid(Sequence))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        return Image;
    }
    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), MeshResolution.IsEmpty() ? TEXT("No compatible skeletal mesh was available for skinned animation projection") : MeshResolution);
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return Image;
    }

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    if (LODModel.NumVertices <= 0 || LODModel.Sections.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no imported vertices or sections"));
        return Image;
    }

    int32 MappedBoneCount = 0;
    int32 UnmappedBoneCount = 0;
    int32 InvalidLocalTransformCount = 0;
    const TArray<FTransform> ComponentTransforms = BuildAnimationMeshComponentTransforms(Sequence, SkeletalMesh, TimeSeconds, MappedBoneCount, UnmappedBoneCount, InvalidLocalTransformCount);
    const TArray<FMatrix44f>& RefBasesInvMatrix = SkeletalMesh->GetRefBasesInvMatrix();
    if (ComponentTransforms.Num() <= 0 || RefBasesInvMatrix.Num() < ComponentTransforms.Num())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Could not build animation component transforms or skeletal ref-bases inverse matrices"));
        return Image;
    }

    TArray<FMatrix44f> ReferenceToLocal;
    ReferenceToLocal.SetNum(ComponentTransforms.Num());
    for (int32 BoneIndex = 0; BoneIndex < ComponentTransforms.Num(); ++BoneIndex)
    {
        ReferenceToLocal[BoneIndex] = RefBasesInvMatrix[BoneIndex] * FMatrix44f(ComponentTransforms[BoneIndex].ToMatrixWithScale());
    }

    TArray<FVector3f> SkinnedPositions;
    TArray<bool> HasSkinnedPosition;
    SkinnedPositions.SetNum(static_cast<int32>(LODModel.NumVertices));
    HasSkinnedPosition.Init(false, static_cast<int32>(LODModel.NumVertices));

    int32 VertexCount = 0;
    int32 ZeroWeightVertexCount = 0;
    int32 InvalidInfluenceCount = 0;
    int32 MinWeightSum = TNumericLimits<int32>::Max();
    int32 MaxWeightSum = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (int32 SectionVertexIndex = 0; SectionVertexIndex < Section.SoftVertices.Num(); ++SectionVertexIndex)
        {
            const FSoftSkinVertex& Vertex = Section.SoftVertices[SectionVertexIndex];
            const int32 GlobalVertexIndex = static_cast<int32>(Section.BaseVertexIndex) + SectionVertexIndex;
            if (!SkinnedPositions.IsValidIndex(GlobalVertexIndex))
            {
                ++InvalidInfluenceCount;
                continue;
            }

            FVector3f SkinnedPosition = FVector3f::ZeroVector;
            int32 WeightSum = 0;
            int32 ValidInfluenceCount = 0;
            const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
            for (int32 InfluenceIndex = 0; InfluenceIndex < MaxInfluenceCount; ++InfluenceIndex)
            {
                const int32 Weight = static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]);
                if (Weight <= 0)
                {
                    continue;
                }

                const int32 SectionBoneIndex = static_cast<int32>(Vertex.InfluenceBones[InfluenceIndex]);
                if (!Section.BoneMap.IsValidIndex(SectionBoneIndex))
                {
                    ++InvalidInfluenceCount;
                    continue;
                }

                const int32 MeshBoneIndex = static_cast<int32>(Section.BoneMap[SectionBoneIndex]);
                if (!ReferenceToLocal.IsValidIndex(MeshBoneIndex))
                {
                    ++InvalidInfluenceCount;
                    continue;
                }

                const float NormalizedWeight = static_cast<float>(Weight) / 65535.0f;
                SkinnedPosition += ReferenceToLocal[MeshBoneIndex].TransformPosition(Vertex.Position) * NormalizedWeight;
                WeightSum += Weight;
                ++ValidInfluenceCount;
            }

            if (ValidInfluenceCount <= 0 || WeightSum <= 0)
            {
                SkinnedPosition = Vertex.Position;
                ++ZeroWeightVertexCount;
            }

            MinWeightSum = FMath::Min(MinWeightSum, WeightSum);
            MaxWeightSum = FMath::Max(MaxWeightSum, WeightSum);
            SkinnedPositions[GlobalVertexIndex] = SkinnedPosition;
            HasSkinnedPosition[GlobalVertexIndex] = true;
            ++VertexCount;
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to skin"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(SkinnedPositions.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (int32 VertexIndex = 0; VertexIndex < SkinnedPositions.Num(); ++VertexIndex)
    {
        if (!HasSkinnedPosition[VertexIndex])
        {
            continue;
        }

        const FVector3f& Position = SkinnedPositions[VertexIndex];
        const FVector3d PositionD(Position.X, Position.Y, Position.Z);
        const FVector2d Point(FVector3d::DotProduct(PositionD, U), FVector3d::DotProduct(PositionD, V));
        Projected[VertexIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor WireColor(32, 87, 143, 255);
    const FColor VertexColor(185, 54, 49, 255);
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();
    const FVector3d LightDir = (U * -0.25 + V * 0.45 + W * 0.85).GetSafeNormal();
    const TArray<FSkeletalMaterial>& SkeletalMaterials = SkeletalMesh->GetMaterials();
    struct FSkinnedSectionMaterialStats
    {
        int32 SectionIndex = INDEX_NONE;
        int32 MaterialIndex = INDEX_NONE;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        FString MaterialPath;
        FColor Color = FColor::White;
        int32 TriangleCount = 0;
        int32 FilledTriangleCount = 0;
    };
    struct FSkinnedProjectedTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        double Depth = 0.0;
        FColor FillColor = FColor::White;
        int32 SectionIndex = INDEX_NONE;
    };
    TArray<FSkinnedSectionMaterialStats> SectionMaterialStats;
    SectionMaterialStats.SetNum(LODModel.Sections.Num());
    TSet<int32> ResolvedMaterialIndices;
    TArray<FSkinnedProjectedTriangle> TrianglesToDraw;
    TrianglesToDraw.Reserve(LODModel.IndexBuffer.Num() / 3);
    int32 TriangleCount = 0;
    int32 DrawnEdgeCount = 0;
    int32 FilledTriangleCount = 0;
    int32 InvalidIndexCount = 0;
    int32 UnknownMaterialTriangleCount = 0;
    for (int32 SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
    {
        const FSkelMeshSection& Section = LODModel.Sections[SectionIndex];
        FSkinnedSectionMaterialStats& MaterialStats = SectionMaterialStats[SectionIndex];
        MaterialStats.SectionIndex = SectionIndex;
        MaterialStats.MaterialIndex = Section.MaterialIndex;
        MaterialStats.TriangleCount = static_cast<int32>(Section.NumTriangles);
        if (SkeletalMaterials.IsValidIndex(Section.MaterialIndex))
        {
            const FSkeletalMaterial& SkeletalMaterial = SkeletalMaterials[Section.MaterialIndex];
            MaterialStats.MaterialSlotName = SkeletalMaterial.MaterialSlotName;
            MaterialStats.ImportedMaterialSlotName = SkeletalMaterial.ImportedMaterialSlotName;
            if (UMaterialInterface* MaterialInterface = SkeletalMaterial.MaterialInterface.Get())
            {
                MaterialStats.MaterialPath = MaterialInterface->GetPathName();
                ResolvedMaterialIndices.Add(Section.MaterialIndex);
            }
        }
        if (MaterialStats.MaterialPath.IsEmpty())
        {
            UnknownMaterialTriangleCount += static_cast<int32>(Section.NumTriangles);
        }

        const FString MaterialColorKey = FString::Printf(
            TEXT("%s|section=%d|material_index=%d|slot=%s|imported_slot=%s|material=%s"),
            *SkeletalMesh->GetPathName(),
            SectionIndex,
            Section.MaterialIndex,
            *MaterialStats.MaterialSlotName.ToString(),
            *MaterialStats.ImportedMaterialSlotName.ToString(),
            *MaterialStats.MaterialPath);
        MaterialStats.Color = StableObservationColor(MaterialColorKey);
        const FColor SectionBaseColor = MaterialStats.Color;
        for (uint32 TriangleIndex = 0; TriangleIndex < Section.NumTriangles; ++TriangleIndex)
        {
            const int32 IndexBase = static_cast<int32>(Section.BaseIndex + TriangleIndex * 3);
            if (!LODModel.IndexBuffer.IsValidIndex(IndexBase + 2))
            {
                ++InvalidIndexCount;
                continue;
            }

            auto ResolveSectionIndex = [&HasSkinnedPosition, &Section](const uint32 RawIndex) -> int32
            {
                const int32 RawAsGlobal = static_cast<int32>(RawIndex);
                if (HasSkinnedPosition.IsValidIndex(RawAsGlobal) && HasSkinnedPosition[RawAsGlobal])
                {
                    return RawAsGlobal;
                }

                const int32 SectionRelative = static_cast<int32>(Section.BaseVertexIndex + RawIndex);
                if (HasSkinnedPosition.IsValidIndex(SectionRelative) && HasSkinnedPosition[SectionRelative])
                {
                    return SectionRelative;
                }
                return INDEX_NONE;
            };

            const int32 AIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase]);
            const int32 BIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 1]);
            const int32 CIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 2]);
            if (AIndex == INDEX_NONE || BIndex == INDEX_NONE || CIndex == INDEX_NONE)
            {
                ++InvalidIndexCount;
                continue;
            }

            const FIntPoint A = ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin);
            const FIntPoint B = ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin);
            const FIntPoint C = ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin);
            const FVector3d A3(SkinnedPositions[AIndex].X, SkinnedPositions[AIndex].Y, SkinnedPositions[AIndex].Z);
            const FVector3d B3(SkinnedPositions[BIndex].X, SkinnedPositions[BIndex].Y, SkinnedPositions[BIndex].Z);
            const FVector3d C3(SkinnedPositions[CIndex].X, SkinnedPositions[CIndex].Y, SkinnedPositions[CIndex].Z);
            const FVector3d Normal = FVector3d::CrossProduct(B3 - A3, C3 - A3).GetSafeNormal();
            const double Lighting = FMath::Clamp(0.36 + 0.58 * FMath::Abs(FVector3d::DotProduct(Normal, LightDir)), 0.28, 1.0);
            const FColor FillColor(
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.R) * Lighting), 48, 232)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.G) * Lighting), 48, 232)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.B) * Lighting), 48, 232)),
                255);
            TrianglesToDraw.Add({ A, B, C, FVector3d::DotProduct((A3 + B3 + C3) / 3.0, W), FillColor, SectionIndex });
            ++TriangleCount;
        }
    }

    TrianglesToDraw.Sort([](const FSkinnedProjectedTriangle& Left, const FSkinnedProjectedTriangle& Right)
    {
        return Left.Depth < Right.Depth;
    });

    for (const FSkinnedProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, Triangle.FillColor);
        if (SectionMaterialStats.IsValidIndex(Triangle.SectionIndex))
        {
            ++SectionMaterialStats[Triangle.SectionIndex].FilledTriangleCount;
        }
        ++FilledTriangleCount;
    }

    for (const FSkinnedProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, WireColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, WireColor, 1);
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

} // namespace CodexAssetAutomation::CommandletPrivate
