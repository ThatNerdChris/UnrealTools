    int32 MaxInfluenceCount = 0;
    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (const FSoftSkinVertex& Vertex : Section.SoftVertices)
        {
            ++VertexCount;
            int32 VertexInfluenceCount = 0;
            for (int32 InfluenceIndex = 0; InfluenceIndex < MAX_TOTAL_INFLUENCES; ++InfluenceIndex)
            {
                if (static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]) > 0)
                {
                    ++VertexInfluenceCount;
                }
            }
            InfluenceCounts[FMath::Clamp(VertexInfluenceCount, 0, MAX_TOTAL_INFLUENCES)]++;
            MaxInfluenceCount = FMath::Max(MaxInfluenceCount, VertexInfluenceCount);
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        return Image;
    }

    constexpr int32 Width = 640;
    constexpr int32 Height = 360;
    constexpr int32 MarginLeft = 52;
    constexpr int32 MarginRight = 22;
    constexpr int32 MarginTop = 26;
    constexpr int32 MarginBottom = 42;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor AxisColor(72, 72, 72, 255);
    const FColor BarColor(41, 112, 102, 255);
    const FColor ZeroBarColor(180, 52, 45, 255);
    DrawLine(Pixels, Width, Height, FIntPoint(MarginLeft, Height - MarginBottom), FIntPoint(Width - MarginRight, Height - MarginBottom), AxisColor, 1);
    DrawLine(Pixels, Width, Height, FIntPoint(MarginLeft, MarginTop), FIntPoint(MarginLeft, Height - MarginBottom), AxisColor, 1);

    int32 MaxBucketCount = 1;
    for (const int32 Count : InfluenceCounts)
    {
        MaxBucketCount = FMath::Max(MaxBucketCount, Count);
    }
    const int32 BucketCount = InfluenceCounts.Num();
    const int32 PlotWidth = Width - MarginLeft - MarginRight;
    const int32 PlotHeight = Height - MarginTop - MarginBottom;
    const double BucketWidth = static_cast<double>(PlotWidth) / static_cast<double>(BucketCount);
    for (int32 BucketIndex = 0; BucketIndex < BucketCount; ++BucketIndex)
    {
        const int32 Count = InfluenceCounts[BucketIndex];
        const double Ratio = static_cast<double>(Count) / static_cast<double>(MaxBucketCount);
        const int32 BarHeight = FMath::RoundToInt(Ratio * static_cast<double>(PlotHeight));
        const int32 X0 = MarginLeft + FMath::RoundToInt(BucketIndex * BucketWidth) + 2;
        const int32 X1 = MarginLeft + FMath::RoundToInt((BucketIndex + 1) * BucketWidth) - 3;
        const int32 Y0 = Height - MarginBottom - BarHeight;
        const int32 Y1 = Height - MarginBottom - 1;
        DrawFilledRect(Pixels, Width, Height, FIntPoint(X0, Y0), FIntPoint(X1, Y1), BucketIndex == 0 ? ZeroBarColor : BarColor);
    }

    TArray<TSharedPtr<FJsonValue>> Histogram;
    for (int32 BucketIndex = 0; BucketIndex < InfluenceCounts.Num(); ++BucketIndex)
    {
        TSharedRef<FJsonObject> Bucket = MakeShared<FJsonObject>();
        Bucket->SetNumberField(TEXT("influence_count"), BucketIndex);
        Bucket->SetNumberField(TEXT("vertex_count"), InfluenceCounts[BucketIndex]);
        Histogram.Add(JsonObjectValue(Bucket));
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skin_weight_influence_histogram")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("max_influence_count"), MaxInfluenceCount);
    Image->SetNumberField(TEXT("max_supported_influences"), MAX_TOTAL_INFLUENCES);
    Image->SetArrayField(TEXT("histogram"), Histogram);
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceWeights"));
    return Image;
}

struct FSkeletalSkinWeightBoneStats
{
    int32 BoneIndex = INDEX_NONE;
    FName BoneName = NAME_None;
    int32 WeightedVertexCount = 0;
    int64 TotalWeight = 0;
    int32 MaxWeight = 0;
};

FColor SkinWeightHeatColor(const double Weight)
{
    const double T = FMath::Clamp(Weight, 0.0, 1.0);
    const auto LerpColor = [](const FColor& A, const FColor& B, const double Alpha) -> FColor
    {
        return FColor(
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.R), static_cast<double>(B.R), Alpha)), 0, 255)),
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.G), static_cast<double>(B.G), Alpha)), 0, 255)),
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.B), static_cast<double>(B.B), Alpha)), 0, 255)),
            255);
    };

    if (T <= 0.0)
    {
        return FColor(214, 216, 210, 255);
    }
    if (T < 0.33)
    {
        return LerpColor(FColor(36, 58, 128, 255), FColor(43, 148, 129, 255), T / 0.33);
    }
    if (T < 0.66)
    {
        return LerpColor(FColor(43, 148, 129, 255), FColor(239, 194, 67, 255), (T - 0.33) / 0.33);
    }
    return LerpColor(FColor(239, 194, 67, 255), FColor(196, 55, 47, 255), (T - 0.66) / 0.34);
}

TArray<FSkeletalSkinWeightBoneStats> BuildSkeletalSkinWeightBoneStats(USkeletalMesh* SkeletalMesh)
{
    TArray<FSkeletalSkinWeightBoneStats> RankedStats;
    if (!IsValid(SkeletalMesh))
    {
        return RankedStats;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        return RankedStats;
    }

    const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    if (BoneCount <= 0)
    {
        return RankedStats;
    }

    TArray<int32> WeightedVertexCounts;
    TArray<int64> TotalWeights;
    TArray<int32> MaxWeights;
    WeightedVertexCounts.Init(0, BoneCount);
    TotalWeights.Init(0, BoneCount);
    MaxWeights.Init(0, BoneCount);

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
        for (const FSoftSkinVertex& Vertex : Section.SoftVertices)
        {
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
                    continue;
                }

                const int32 MeshBoneIndex = static_cast<int32>(Section.BoneMap[SectionBoneIndex]);
                if (!WeightedVertexCounts.IsValidIndex(MeshBoneIndex))
                {
                    continue;
                }

                ++WeightedVertexCounts[MeshBoneIndex];
                TotalWeights[MeshBoneIndex] += Weight;
                MaxWeights[MeshBoneIndex] = FMath::Max(MaxWeights[MeshBoneIndex], Weight);
            }
        }
    }

    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        if (TotalWeights[BoneIndex] <= 0)
        {
            continue;
        }

        FSkeletalSkinWeightBoneStats Stats;
        Stats.BoneIndex = BoneIndex;
        Stats.BoneName = RefSkeleton.GetBoneName(BoneIndex);
        Stats.WeightedVertexCount = WeightedVertexCounts[BoneIndex];
        Stats.TotalWeight = TotalWeights[BoneIndex];
        Stats.MaxWeight = MaxWeights[BoneIndex];
        RankedStats.Add(Stats);
    }

    RankedStats.Sort([](const FSkeletalSkinWeightBoneStats& Left, const FSkeletalSkinWeightBoneStats& Right)
    {
        if (Left.TotalWeight == Right.TotalWeight)
        {
            return Left.BoneIndex < Right.BoneIndex;
        }
        return Left.TotalWeight > Right.TotalWeight;
    });
    return RankedStats;
}

TSharedRef<FJsonObject> RenderSkeletalSkinWeightProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FSkeletalSkinWeightBoneStats& BoneStats,
    const int32 RankIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    const FString BoneNameText = BoneStats.BoneName.IsNone() ? FString::Printf(TEXT("bone_%d"), BoneStats.BoneIndex) : BoneStats.BoneName.ToString();
    const FString FullViewName = FString::Printf(TEXT("rank_%02d_%s_%s"), RankIndex + 1, *SanitizeObservationFileName(BoneNameText), *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_projection"), AssetPath, FullViewName);
    Image->SetStringField(TEXT("render_style"), TEXT("filled_lod0_skin_weight_heatmap_projection_with_wire_overlay"));
    Image->SetNumberField(TEXT("bone_index"), BoneStats.BoneIndex);
    Image->SetStringField(TEXT("bone_name"), BoneNameText);
    Image->SetNumberField(TEXT("selected_bone_rank"), RankIndex + 1);
    Image->SetNumberField(TEXT("selected_bone_weighted_vertex_count"), BoneStats.WeightedVertexCount);
    Image->SetNumberField(TEXT("selected_bone_total_weight"), static_cast<double>(BoneStats.TotalWeight));
    Image->SetNumberField(TEXT("selected_bone_max_weight"), BoneStats.MaxWeight);
    Image->SetNumberField(TEXT("selected_bone_max_weight_normalized"), static_cast<double>(BoneStats.MaxWeight) / 65535.0);

    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh could not be loaded"));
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

    TArray<FVector3f> Positions;
    TArray<bool> HasPosition;
    TArray<double> TargetWeights;
    Positions.SetNum(static_cast<int32>(LODModel.NumVertices));
    HasPosition.Init(false, static_cast<int32>(LODModel.NumVertices));
    TargetWeights.Init(0.0, static_cast<int32>(LODModel.NumVertices));

    int32 VertexCount = 0;
    int32 InfluencedVertexCount = 0;
    int32 InvalidInfluenceCount = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
        for (int32 SectionVertexIndex = 0; SectionVertexIndex < Section.SoftVertices.Num(); ++SectionVertexIndex)
        {
            const FSoftSkinVertex& Vertex = Section.SoftVertices[SectionVertexIndex];
            const int32 GlobalVertexIndex = static_cast<int32>(Section.BaseVertexIndex) + SectionVertexIndex;
            if (!Positions.IsValidIndex(GlobalVertexIndex))
            {
                ++InvalidInfluenceCount;
                continue;
            }

            Positions[GlobalVertexIndex] = Vertex.Position;
            HasPosition[GlobalVertexIndex] = true;
            ++VertexCount;

            int32 TargetWeight = 0;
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
                if (MeshBoneIndex == BoneStats.BoneIndex)
                {
                    TargetWeight += Weight;
                }
            }

            if (TargetWeight > 0)
            {
                ++InfluencedVertexCount;
                TargetWeights[GlobalVertexIndex] = FMath::Clamp(static_cast<double>(TargetWeight) / 65535.0, 0.0, 1.0);
            }
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        return Image;
    }
    if (InfluencedVertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Selected bone has no weighted LOD0 vertices"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(Positions.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (int32 VertexIndex = 0; VertexIndex < Positions.Num(); ++VertexIndex)
    {
        if (!HasPosition[VertexIndex])
        {
            continue;
        }

        const FVector3f& Position = Positions[VertexIndex];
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

    struct FWeightProjectedTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        double Depth = 0.0;
        double Weight = 0.0;
    };

    TArray<FWeightProjectedTriangle> TrianglesToDraw;
    TrianglesToDraw.Reserve(LODModel.IndexBuffer.Num() / 3);
    int32 TriangleCount = 0;
    int32 InfluencedTriangleCount = 0;
    int32 InvalidIndexCount = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (uint32 TriangleIndex = 0; TriangleIndex < Section.NumTriangles; ++TriangleIndex)
        {
            const int32 IndexBase = static_cast<int32>(Section.BaseIndex + TriangleIndex * 3);
            if (!LODModel.IndexBuffer.IsValidIndex(IndexBase + 2))
            {
                ++InvalidIndexCount;
                continue;
            }

            auto ResolveSectionIndex = [&HasPosition, &Section](const uint32 RawIndex) -> int32
            {
                const int32 RawAsGlobal = static_cast<int32>(RawIndex);
                if (HasPosition.IsValidIndex(RawAsGlobal) && HasPosition[RawAsGlobal])
                {
                    return RawAsGlobal;
                }

                const int32 SectionRelative = static_cast<int32>(Section.BaseVertexIndex + RawIndex);
                if (HasPosition.IsValidIndex(SectionRelative) && HasPosition[SectionRelative])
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

            const double TriangleWeight = (TargetWeights[AIndex] + TargetWeights[BIndex] + TargetWeights[CIndex]) / 3.0;
            if (TriangleWeight > 0.0)
            {
                ++InfluencedTriangleCount;
            }

            const FVector3d A3(Positions[AIndex].X, Positions[AIndex].Y, Positions[AIndex].Z);
            const FVector3d B3(Positions[BIndex].X, Positions[BIndex].Y, Positions[BIndex].Z);
            const FVector3d C3(Positions[CIndex].X, Positions[CIndex].Y, Positions[CIndex].Z);
            TrianglesToDraw.Add({
                ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin),
                ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin),
                ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin),
                FVector3d::DotProduct((A3 + B3 + C3) / 3.0, W),
                TriangleWeight
            });
            ++TriangleCount;
        }
    }

    TrianglesToDraw.Sort([](const FWeightProjectedTriangle& Left, const FWeightProjectedTriangle& Right)
    {
        return Left.Depth < Right.Depth;
    });

    int32 FilledTriangleCount = 0;
    int32 DrawnEdgeCount = 0;
    const FColor EdgeColor(68, 73, 70, 255);
    for (const FWeightProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, SkinWeightHeatColor(Triangle.Weight));
        ++FilledTriangleCount;
    }
    for (const FWeightProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawnEdgeCount += 3;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skin_weight_projection_") + FullViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("influenced_vertex_count"), InfluencedVertexCount);
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("influenced_triangle_count"), InfluencedTriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("drawn_edge_count"), DrawnEdgeCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetNumberField(TEXT("invalid_influence_count"), InvalidInfluenceCount);
    Image->SetStringField(TEXT("projection_axis"), ViewName);
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceBones/InfluenceWeights projected as per-bone LOD0 weight-paint heatmaps"));
    return Image;
}

void AppendSkeletalSkinWeightProjectionImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const TArray<FSkeletalSkinWeightBoneStats> RankedBones = BuildSkeletalSkinWeightBoneStats(SkeletalMesh);
    if (RankedBones.Num() <= 0)
    {
        const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_projection"), AssetPath, TEXT("top_weighted_bones"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No weighted bones were available for skin-weight projection"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    struct FWeightProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FWeightProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) }
    };
    const int32 BoneLimit = FMath::Min(4, RankedBones.Num());
    for (int32 BoneRank = 0; BoneRank < BoneLimit; ++BoneRank)
    {
        for (const FWeightProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderSkeletalSkinWeightProjection(SkeletalMesh, AssetData, OutputDir, RankedBones[BoneRank], BoneRank, View.Name, View.U, View.V)));
        }
    }
}

void AppendSkeletalMeshObservationImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    AppendSkeletalReferenceSkeletonImages(SkeletalMesh, AssetData, OutputDir, VisualImages);
    VisualImages.Add(JsonObjectValue(RenderSkeletalSkinWeightHistogram(SkeletalMesh, AssetData, OutputDir)));
    AppendSkeletalSkinWeightProjectionImages(SkeletalMesh, AssetData, OutputDir, VisualImages);
}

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
