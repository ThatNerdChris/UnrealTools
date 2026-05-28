        FString MaterialPath;
        FColor Color = FColor::White;
        int32 TriangleCount = 0;
    };

    TMap<FVertexID, FVector2d> Projected;
    TMap<FVertexID, double> DepthByVertex;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());

    for (const FVertexID VertexID : MeshDescription.Vertices().GetElementIDs())
    {
        const FVector3f Position3f = MeshDescription.GetVertexPosition(VertexID);
        const FVector3d Position(Position3f.X, Position3f.Y, Position3f.Z);
        const FVector2d ProjectedPoint(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected.Add(VertexID, ProjectedPoint);
        DepthByVertex.Add(VertexID, FVector3d::DotProduct(Position, W));
        Min.X = FMath::Min(Min.X, ProjectedPoint.X);
        Min.Y = FMath::Min(Min.Y, ProjectedPoint.Y);
        Max.X = FMath::Max(Max.X, ProjectedPoint.X);
        Max.Y = FMath::Max(Max.Y, ProjectedPoint.Y);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    FStaticMeshConstAttributes Attributes(MeshDescription);
    const TPolygonGroupAttributesConstRef<FName> PolygonGroupMaterialSlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
    const TArray<FStaticMaterial>& StaticMaterials = StaticMesh->GetStaticMaterials();

    TArray<FProjectedMaterialTriangle> TrianglesToDraw;
    TArray<FMaterialSlotProjectionStats> SlotStats;
    TMap<FString, int32> SlotStatsByKey;
    int32 TriangleCount = 0;
    int32 FilledTriangleCount = 0;
    int32 UnknownSlotTriangleCount = 0;

    auto ResolveStats = [&](const FName SlotName, const int32 MaterialIndex) -> FMaterialSlotProjectionStats&
    {
        FString MaterialPath;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        if (StaticMaterials.IsValidIndex(MaterialIndex))
        {
            const FStaticMaterial& StaticMaterial = StaticMaterials[MaterialIndex];
            MaterialSlotName = StaticMaterial.MaterialSlotName;
            ImportedMaterialSlotName = StaticMaterial.ImportedMaterialSlotName;
            if (UMaterialInterface* MaterialInterface = StaticMaterial.MaterialInterface.Get())
            {
                MaterialPath = MaterialInterface->GetPathName();
            }
        }

        const FString SlotKey = FString::Printf(
            TEXT("%s|%d|%s|%s|%s"),
            *SlotName.ToString(),
            MaterialIndex,
            *MaterialSlotName.ToString(),
            *ImportedMaterialSlotName.ToString(),
            *MaterialPath);

        if (const int32* ExistingIndex = SlotStatsByKey.Find(SlotKey))
        {
            return SlotStats[*ExistingIndex];
        }

        const int32 NewIndex = SlotStats.AddDefaulted();
        SlotStatsByKey.Add(SlotKey, NewIndex);
        FMaterialSlotProjectionStats& Stats = SlotStats[NewIndex];
        Stats.SlotName = SlotName;
        Stats.MaterialIndex = MaterialIndex;
        Stats.MaterialSlotName = MaterialSlotName;
        Stats.ImportedMaterialSlotName = ImportedMaterialSlotName;
        Stats.MaterialPath = MaterialPath;
        Stats.Color = StableObservationColor(MaterialPath.IsEmpty() ? SlotKey : MaterialPath);
        return Stats;
    };

    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }

        const FVertexID VertexA = MeshDescription.GetVertexInstanceVertex(VertexInstances[0]);
        const FVertexID VertexB = MeshDescription.GetVertexInstanceVertex(VertexInstances[1]);
        const FVertexID VertexC = MeshDescription.GetVertexInstanceVertex(VertexInstances[2]);
        const FVector2d* AProjected = Projected.Find(VertexA);
        const FVector2d* BProjected = Projected.Find(VertexB);
        const FVector2d* CProjected = Projected.Find(VertexC);
        const double* DepthA = DepthByVertex.Find(VertexA);
        const double* DepthB = DepthByVertex.Find(VertexB);
        const double* DepthC = DepthByVertex.Find(VertexC);
        if (AProjected == nullptr || BProjected == nullptr || CProjected == nullptr || DepthA == nullptr || DepthB == nullptr || DepthC == nullptr)
        {
            continue;
        }

        const FPolygonGroupID PolygonGroupID = MeshDescription.GetTrianglePolygonGroup(TriangleID);
        const FName SlotName = PolygonGroupID != INDEX_NONE ? PolygonGroupMaterialSlotNames[PolygonGroupID] : NAME_None;
        int32 MaterialIndex = SlotName.IsNone() ? INDEX_NONE : StaticMesh->GetMaterialIndexFromImportedMaterialSlotName(SlotName);
        if (MaterialIndex == INDEX_NONE && !SlotName.IsNone())
        {
            MaterialIndex = StaticMesh->GetMaterialIndex(SlotName);
        }

        FMaterialSlotProjectionStats& Stats = ResolveStats(SlotName, MaterialIndex);
        ++Stats.TriangleCount;
        ++TriangleCount;
        if (MaterialIndex == INDEX_NONE || SlotName.IsNone())
        {
            ++UnknownSlotTriangleCount;
        }

        FProjectedMaterialTriangle ProjectedTriangle;
        ProjectedTriangle.A = ProjectedPointToPixel(*AProjected, Min, Max, Size, Margin);
        ProjectedTriangle.B = ProjectedPointToPixel(*BProjected, Min, Max, Size, Margin);
        ProjectedTriangle.C = ProjectedPointToPixel(*CProjected, Min, Max, Size, Margin);
        ProjectedTriangle.FillColor = Stats.Color;
        ProjectedTriangle.Depth = (*DepthA + *DepthB + *DepthC) / 3.0;
        TrianglesToDraw.Add(ProjectedTriangle);
    }

    TrianglesToDraw.Sort([](const FProjectedMaterialTriangle& A, const FProjectedMaterialTriangle& B)
    {
        return A.Depth < B.Depth;
    });

    const FColor EdgeColor(32, 32, 32, 180);
    for (const FProjectedMaterialTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, Triangle.FillColor);
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, EdgeColor, 1);
        ++FilledTriangleCount;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_slots_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    SlotStats.Sort([](const FMaterialSlotProjectionStats& A, const FMaterialSlotProjectionStats& B)
    {
        if (A.MaterialIndex != B.MaterialIndex)
        {
            return A.MaterialIndex < B.MaterialIndex;
        }
        return A.SlotName.LexicalLess(B.SlotName);
    });

    TArray<TSharedPtr<FJsonValue>> SlotObjects;
    for (const FMaterialSlotProjectionStats& Stats : SlotStats)
    {
        TSharedRef<FJsonObject> SlotObject = MakeShared<FJsonObject>();
        SlotObject->SetStringField(TEXT("polygon_group_slot_name"), Stats.SlotName.IsNone() ? TEXT("<none>") : Stats.SlotName.ToString());
        SlotObject->SetNumberField(TEXT("material_index"), Stats.MaterialIndex);
        SlotObject->SetStringField(TEXT("material_slot_name"), Stats.MaterialSlotName.IsNone() ? TEXT("<none>") : Stats.MaterialSlotName.ToString());
        SlotObject->SetStringField(TEXT("imported_material_slot_name"), Stats.ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : Stats.ImportedMaterialSlotName.ToString());
        SlotObject->SetStringField(TEXT("material"), Stats.MaterialPath);
        SlotObject->SetNumberField(TEXT("triangle_count"), Stats.TriangleCount);
        SlotObject->SetStringField(TEXT("color_rgba"), ObservationColorToRgbaString(Stats.Color));
        SlotObjects.Add(JsonObjectValue(SlotObject));
    }

    Image->SetStringField(TEXT("status"), UnknownSlotTriangleCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("render_style"), TEXT("filled_lod0_material_slot_projection_with_wire_overlay"));
    Image->SetStringField(TEXT("source"), TEXT("FMeshDescription triangle polygon groups, FStaticMeshConstAttributes.GetPolygonGroupMaterialSlotNames, and UStaticMesh.GetStaticMaterials"));
    Image->SetStringField(TEXT("coverage_note"), TEXT("Maps persisted LOD0 triangles to resolved static mesh material slots. This is an assignment/coverage projection, not a lit shader render."));
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("material_slot_count"), SlotStats.Num());
    Image->SetNumberField(TEXT("unknown_slot_triangle_count"), UnknownSlotTriangleCount);
    Image->SetArrayField(TEXT("material_slots"), SlotObjects);
    return Image;
}

void AppendStaticMeshMaterialSlotImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_material_slot_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0_three_quarter"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    VisualImages.Add(JsonObjectValue(RenderStaticMeshMaterialSlotProjection(
        StaticMesh,
        AssetData,
        *MeshDescription,
        OutputDir,
        TEXT("lod0_three_quarter"),
        FVector3d(1.0, -1.0, 0.0),
        FVector3d(0.35, 0.35, 0.87))));
}

TSharedRef<FJsonObject> RenderStaticMeshUvImage(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const int32 ChannelIndex,
    const FString& OutputDir,
    const FString& ViewName)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_uv"), AssetPath, ViewName);
    FStaticMeshConstAttributes Attributes(MeshDescription);
    const auto UVs = Attributes.GetVertexInstanceUVs();
    if (ChannelIndex < 0 || ChannelIndex >= UVs.GetNumChannels())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("UV channel %d is unavailable"), ChannelIndex));
        return Image;
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor BorderColor(80, 80, 80, 255);
    const FIntPoint BottomLeft(Margin, Size - Margin - 1);
    const FIntPoint BottomRight(Size - Margin - 1, Size - Margin - 1);
    const FIntPoint TopLeft(Margin, Margin);
    const FIntPoint TopRight(Size - Margin - 1, Margin);
    DrawLine(Pixels, Size, Size, BottomLeft, BottomRight, BorderColor, 1);
    DrawLine(Pixels, Size, Size, BottomRight, TopRight, BorderColor, 1);
    DrawLine(Pixels, Size, Size, TopRight, TopLeft, BorderColor, 1);
    DrawLine(Pixels, Size, Size, TopLeft, BottomLeft, BorderColor, 1);

    auto UvToPixel = [](const FVector2f& Uv)
    {
        constexpr int32 LocalSize = 512;
        constexpr int32 LocalMargin = 34;
        const float U = FMath::Clamp(Uv.X, 0.0f, 1.0f);
        const float V = FMath::Clamp(Uv.Y, 0.0f, 1.0f);
        const float Usable = static_cast<float>(LocalSize - LocalMargin * 2 - 1);
        return FIntPoint(
            LocalMargin + FMath::RoundToInt(U * Usable),
            LocalSize - LocalMargin - 1 - FMath::RoundToInt(V * Usable)
        );
    };

    const FColor UvColor(150, 35, 40, 255);
    int32 TriangleCount = 0;
    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }
        const FIntPoint A = UvToPixel(UVs.Get(VertexInstances[0], ChannelIndex));
        const FIntPoint B = UvToPixel(UVs.Get(VertexInstances[1], ChannelIndex));
        const FIntPoint C = UvToPixel(UVs.Get(VertexInstances[2], ChannelIndex));
        DrawLine(Pixels, Size, Size, A, B, UvColor, 1);
        DrawLine(Pixels, Size, Size, B, C, UvColor, 1);
        DrawLine(Pixels, Size, Size, C, A, UvColor, 1);
        ++TriangleCount;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("uv_channel"), ChannelIndex);
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    return Image;
}

void AppendStaticMeshUvImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        return;
    }

    FStaticMeshConstAttributes Attributes(*MeshDescription);
    const auto UVs = Attributes.GetVertexInstanceUVs();
    if (UVs.GetNumChannels() <= 0)
    {
        return;
    }

    TArray<int32> Channels;
    Channels.Add(0);
    const int32 LightmapChannel = StaticMesh->GetLightMapCoordinateIndex();
    if (LightmapChannel > 0 && LightmapChannel < UVs.GetNumChannels())
    {
        Channels.AddUnique(LightmapChannel);
    }

    for (const int32 Channel : Channels)
    {
        const FString ViewName = Channel == LightmapChannel ? FString::Printf(TEXT("uv_lightmap_channel_%d"), Channel) : FString::Printf(TEXT("uv_channel_%d"), Channel);
        VisualImages.Add(JsonObjectValue(RenderStaticMeshUvImage(StaticMesh, AssetData, *MeshDescription, Channel, OutputDir, ViewName)));
    }
}

struct FObservationLine3d
{
    FVector3d A;
    FVector3d B;
};

FVector2d ProjectObservationPoint(const FVector3d& Point, const FVector3d& U, const FVector3d& V)
{
    return FVector2d(FVector3d::DotProduct(Point, U), FVector3d::DotProduct(Point, V));
}

void ExpandProjectionBounds(const FVector2d& Point, FVector2d& Min, FVector2d& Max)
{
    Min.X = FMath::Min(Min.X, Point.X);
    Min.Y = FMath::Min(Min.Y, Point.Y);
    Max.X = FMath::Max(Max.X, Point.X);
    Max.Y = FMath::Max(Max.Y, Point.Y);
}

void AddBoxObservationLines(const FTransform& Transform, const FVector3d& Extents, TArray<FObservationLine3d>& Lines)
{
    const int32 StartIndex = Lines.Num();
    TArray<FVector3d> Corners;
    Corners.Reserve(8);
    for (const double XSign : { -1.0, 1.0 })
    {
        for (const double YSign : { -1.0, 1.0 })
        {
            for (const double ZSign : { -1.0, 1.0 })
            {
                const FVector Local(XSign * Extents.X, YSign * Extents.Y, ZSign * Extents.Z);
                const FVector World = Transform.TransformPosition(Local);
                Corners.Add(FVector3d(World.X, World.Y, World.Z));
            }
        }
    }

    const int32 Edges[][2] = {
        { 0, 1 }, { 0, 2 }, { 0, 4 }, { 3, 1 }, { 3, 2 }, { 3, 7 },
        { 5, 1 }, { 5, 4 }, { 5, 7 }, { 6, 2 }, { 6, 4 }, { 6, 7 }
    };
    for (const auto& Edge : Edges)
    {
        if (Corners.IsValidIndex(Edge[0]) && Corners.IsValidIndex(Edge[1]))
        {
            Lines.Add({ Corners[Edge[0]], Corners[Edge[1]] });
        }
    }

    if (Lines.Num() == StartIndex)
    {
        Lines.Add({ FVector3d::ZeroVector, FVector3d::ZeroVector });
    }
}

void AddCircleObservationLines(const FTransform& Transform, const double Radius, const FVector3d& LocalAxisA, const FVector3d& LocalAxisB, TArray<FObservationLine3d>& Lines)
{
    constexpr int32 SegmentCount = 32;
    FVector3d Previous = FVector3d::ZeroVector;
    for (int32 SegmentIndex = 0; SegmentIndex <= SegmentCount; ++SegmentIndex)
    {
        const double Angle = (static_cast<double>(SegmentIndex) / SegmentCount) * UE_DOUBLE_TWO_PI;
        const FVector3d Local = LocalAxisA * (FMath::Cos(Angle) * Radius) + LocalAxisB * (FMath::Sin(Angle) * Radius);
        const FVector World = Transform.TransformPosition(FVector(Local.X, Local.Y, Local.Z));
        const FVector3d Current(World.X, World.Y, World.Z);
        if (SegmentIndex > 0)
        {
            Lines.Add({ Previous, Current });
        }
        Previous = Current;
    }
}

TSharedRef<FJsonObject> RenderStaticMeshLodProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 LodIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    const FString FullViewName = FString::Printf(TEXT("lod%d_%s"), LodIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_lod_projection"), AssetPath, FullViewName);
    Image->SetNumberField(TEXT("lod_index"), LodIndex);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FStaticMeshRenderData* RenderData = StaticMesh->GetRenderData();
    if (!RenderData || !RenderData->LODResources.IsValidIndex(LodIndex))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh render data for the requested LOD is unavailable"));
        return Image;
    }

    const FStaticMeshLODResources& LOD = RenderData->LODResources[LodIndex];
    const uint32 VertexCount = LOD.VertexBuffers.PositionVertexBuffer.GetNumVertices();
    const FIndexArrayView Indices = LOD.IndexBuffer.GetArrayView();
    if (VertexCount <= 0 || Indices.Num() < 3)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD render data has no CPU-readable vertices or indices"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(static_cast<int32>(VertexCount));
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (uint32 VertexIndex = 0; VertexIndex < VertexCount; ++VertexIndex)
    {
        const FVector3f Position = LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(VertexIndex);
        const FVector2d Point = ProjectObservationPoint(FVector3d(Position.X, Position.Y, Position.Z), U, V);
        Projected[static_cast<int32>(VertexIndex)] = Point;
        ExpandProjectionBounds(Point, Min, Max);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor EdgeColor(36, 89, 143, 255);
    int32 TriangleCount = 0;
    int32 InvalidIndexCount = 0;
    for (int32 Index = 0; Index + 2 < Indices.Num(); Index += 3)
    {
        const int32 AIndex = static_cast<int32>(Indices[Index]);
        const int32 BIndex = static_cast<int32>(Indices[Index + 1]);
        const int32 CIndex = static_cast<int32>(Indices[Index + 2]);
        if (!Projected.IsValidIndex(AIndex) || !Projected.IsValidIndex(BIndex) || !Projected.IsValidIndex(CIndex))
        {
            ++InvalidIndexCount;
            continue;
        }

        const FIntPoint A = ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin);
        const FIntPoint B = ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin);
        const FIntPoint C = ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin);
        DrawLine(Pixels, Size, Size, A, B, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, B, C, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, C, A, EdgeColor, 1);
        ++TriangleCount;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + FullViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidIndexCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("vertex_count"), static_cast<double>(VertexCount));
    Image->SetNumberField(TEXT("index_count"), Indices.Num());
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetStringField(TEXT("source"), TEXT("UStaticMesh.GetRenderData LODResources PositionVertexBuffer and IndexBuffer"));
    return Image;
}

void AppendStaticMeshLodProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const FStaticMeshRenderData* RenderData = IsValid(StaticMesh) ? StaticMesh->GetRenderData() : nullptr;
    if (!RenderData || RenderData->LODResources.Num() <= 0)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_lod_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh render LOD resources are unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    const int32 LodCount = RenderData->LODResources.Num();
    for (int32 LodIndex = 0; LodIndex < LodCount; ++LodIndex)
    {
        VisualImages.Add(JsonObjectValue(RenderStaticMeshLodProjection(StaticMesh, AssetData, OutputDir, LodIndex, TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87))));
    }
}

TSharedRef<FJsonObject> RenderStaticMeshNormalsTangents(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_normals_tangents"), AssetPath, TEXT("lod0_three_quarter"));
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (MeshDescription.Triangles().Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no triangles for normal/tangent projection"));
        return Image;
    }

    FStaticMeshConstAttributes Attributes(MeshDescription);
    const auto Normals = Attributes.GetVertexInstanceNormals();
    const auto Tangents = Attributes.GetVertexInstanceTangents();
    const FVector3d U = FVector3d(1.0, -1.0, 0.0).GetSafeNormal();
    const FVector3d V = FVector3d(0.35, 0.35, 0.87).GetSafeNormal();
    constexpr double VectorScale = 0.12;

    TArray<FObservationLine3d> EdgeLines;
    TArray<FObservationLine3d> NormalLines;
    TArray<FObservationLine3d> TangentLines;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }

        FVector3d Positions[3];
        FVector3d AverageNormal = FVector3d::ZeroVector;
        FVector3d AverageTangent = FVector3d::ZeroVector;
        for (int32 Corner = 0; Corner < 3; ++Corner)
        {
            const FVertexID VertexID = MeshDescription.GetVertexInstanceVertex(VertexInstances[Corner]);
            const FVector3f Position = MeshDescription.GetVertexPosition(VertexID);
            Positions[Corner] = FVector3d(Position.X, Position.Y, Position.Z);
            const FVector3f Normal = Normals.Get(VertexInstances[Corner]);
            const FVector3f Tangent = Tangents.Get(VertexInstances[Corner]);
            AverageNormal += FVector3d(Normal.X, Normal.Y, Normal.Z);
            AverageTangent += FVector3d(Tangent.X, Tangent.Y, Tangent.Z);
            ExpandProjectionBounds(ProjectObservationPoint(Positions[Corner], U, V), Min, Max);
        }

        EdgeLines.Add({ Positions[0], Positions[1] });
        EdgeLines.Add({ Positions[1], Positions[2] });
        EdgeLines.Add({ Positions[2], Positions[0] });
        const FVector3d Center = (Positions[0] + Positions[1] + Positions[2]) / 3.0;
        const double ApproxEdgeLength = FMath::Max((Positions[0] - Positions[1]).Length(), FMath::Max((Positions[1] - Positions[2]).Length(), (Positions[2] - Positions[0]).Length()));
        const double LineLength = FMath::Max(ApproxEdgeLength * VectorScale, 1.0);
        const FVector3d NormalEnd = Center + AverageNormal.GetSafeNormal() * LineLength;
        const FVector3d TangentEnd = Center + AverageTangent.GetSafeNormal() * LineLength;
        NormalLines.Add({ Center, NormalEnd });
        TangentLines.Add({ Center, TangentEnd });
        ExpandProjectionBounds(ProjectObservationPoint(NormalEnd, U, V), Min, Max);
        ExpandProjectionBounds(ProjectObservationPoint(TangentEnd, U, V), Min, Max);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const auto DrawLine3d = [&Pixels, &Min, &Max, U, V](const FObservationLine3d& Line, const FColor& Color, const int32 Radius)
    {
        DrawLine(
            Pixels,
            640,
            640,
            ProjectedPointToPixel(ProjectObservationPoint(Line.A, U, V), Min, Max, 640, 42),
            ProjectedPointToPixel(ProjectObservationPoint(Line.B, U, V), Min, Max, 640, 42),
            Color,
            Radius
        );
    };

    for (const FObservationLine3d& Line : EdgeLines)
    {
        DrawLine3d(Line, FColor(170, 170, 164, 255), 1);
    }
    for (const FObservationLine3d& Line : NormalLines)
    {
        DrawLine3d(Line, FColor(30, 120, 70, 255), 1);
    }
    for (const FObservationLine3d& Line : TangentLines)
    {
        DrawLine3d(Line, FColor(188, 91, 36, 255), 1);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_normals_tangents_lod0_three_quarter")) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("triangle_count"), MeshDescription.Triangles().Num());
    Image->SetNumberField(TEXT("normal_line_count"), NormalLines.Num());
    Image->SetNumberField(TEXT("tangent_line_count"), TangentLines.Num());
    Image->SetStringField(TEXT("source"), TEXT("FMeshDescription VertexInstance Normal and Tangent attributes"));
    return Image;
}

void AppendStaticMeshNormalsTangentsImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (!MeshDescription)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_normals_tangents"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0_three_quarter"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable for normal/tangent projection"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }
    VisualImages.Add(JsonObjectValue(RenderStaticMeshNormalsTangents(StaticMesh, AssetData, *MeshDescription, OutputDir)));
}

TSharedRef<FJsonObject> RenderStaticMeshSimpleCollisionProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_simple_collision_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const UBodySetup* BodySetup = StaticMesh->GetBodySetup();
    if (!BodySetup)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh has no BodySetup for simple collision projection"));
        return Image;
    }

    const FKAggregateGeom& AggGeom = BodySetup->AggGeom;
    const int32 ShapeCount = AggGeom.BoxElems.Num() + AggGeom.SphereElems.Num() + AggGeom.SphylElems.Num() + AggGeom.ConvexElems.Num();
    if (ShapeCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh BodySetup has no simple collision shapes"));
        return Image;
    }

    TArray<FObservationLine3d> Lines;
    for (const FKBoxElem& Box : AggGeom.BoxElems)
    {
        AddBoxObservationLines(Box.GetTransform(), FVector3d(Box.X * 0.5, Box.Y * 0.5, Box.Z * 0.5), Lines);
    }
    for (const FKSphereElem& Sphere : AggGeom.SphereElems)
    {
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0), Lines);
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0), Lines);
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0), Lines);
    }
    for (const FKSphylElem& Capsule : AggGeom.SphylElems)
    {
        AddBoxObservationLines(Capsule.GetTransform(), FVector3d(Capsule.Radius, Capsule.Radius, Capsule.Length * 0.5 + Capsule.Radius), Lines);
    }
    for (const FKConvexElem& Convex : AggGeom.ConvexElems)
    {
        FBox Bounds(ForceInit);
        for (const FVector& Vertex : Convex.VertexData)
        {
            Bounds += Vertex;
        }
        if (Bounds.IsValid)
        {
            AddBoxObservationLines(Convex.GetTransform(), FVector3d(Bounds.GetExtent()), Lines);
        }
    }

    if (Lines.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Simple collision shapes produced no drawable wire segments"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (const FObservationLine3d& Line : Lines)
    {
        ExpandProjectionBounds(ProjectObservationPoint(Line.A, U, V), Min, Max);
        ExpandProjectionBounds(ProjectObservationPoint(Line.B, U, V), Min, Max);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor CollisionColor(189, 54, 44, 255);
    for (const FObservationLine3d& Line : Lines)
    {
        DrawLine(
            Pixels,
            Size,
            Size,
            ProjectedPointToPixel(ProjectObservationPoint(Line.A, U, V), Min, Max, Size, Margin),
            ProjectedPointToPixel(ProjectObservationPoint(Line.B, U, V), Min, Max, Size, Margin),
            CollisionColor,
            2
        );
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_collision_") + ViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("shape_count"), ShapeCount);
    Image->SetNumberField(TEXT("box_count"), AggGeom.BoxElems.Num());
    Image->SetNumberField(TEXT("sphere_count"), AggGeom.SphereElems.Num());
    Image->SetNumberField(TEXT("capsule_count"), AggGeom.SphylElems.Num());
    Image->SetNumberField(TEXT("convex_count"), AggGeom.ConvexElems.Num());
    Image->SetNumberField(TEXT("line_count"), Lines.Num());
    Image->SetStringField(TEXT("source"), TEXT("UStaticMesh BodySetup AggGeom simple collision shapes"));
    return Image;
}

void AppendStaticMeshCollisionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderStaticMeshSimpleCollisionProjection(StaticMesh, AssetData, OutputDir, TEXT("front"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderStaticMeshSimpleCollisionProjection(StaticMesh, AssetData, OutputDir, TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87))));
}

TArray<FTransform> BuildReferenceSkeletonComponentTransforms(const FReferenceSkeleton& RefSkeleton)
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

TSharedRef<FJsonObject> RenderSkeletalReferenceSkeletonProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_reference_skeleton_projection"), AssetPath, ViewName);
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

    const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    if (BoneCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh reference skeleton has no bones"));
        return Image;
    }

    const TArray<FTransform> ComponentTransforms = BuildReferenceSkeletonComponentTransforms(RefSkeleton);
    TArray<FVector2d> Projected;
    Projected.SetNum(ComponentTransforms.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    for (int32 BoneIndex = 0; BoneIndex < ComponentTransforms.Num(); ++BoneIndex)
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

    const FColor BoneColor(33, 91, 149, 255);
    const FColor JointColor(190, 55, 46, 255);
    int32 DrawnBoneCount = 0;
    int32 RootCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FIntPoint BonePoint = ProjectedPointToPixel(Projected[BoneIndex], Min, Max, Size, Margin);
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        if (ParentIndex >= 0 && Projected.IsValidIndex(ParentIndex))
        {
            DrawLine(Pixels, Size, Size, ProjectedPointToPixel(Projected[ParentIndex], Min, Max, Size, Margin), BonePoint, BoneColor, 2);
            ++DrawnBoneCount;
        }
        else
        {
            ++RootCount;
        }
        DrawPoint(Pixels, Size, Size, BonePoint.X, BonePoint.Y, JointColor, 2);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skeleton_") + ViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("bone_count"), BoneCount);
    Image->SetNumberField(TEXT("drawn_bone_count"), DrawnBoneCount);
    Image->SetNumberField(TEXT("root_count"), RootCount);
    Image->SetStringField(TEXT("source"), TEXT("USkeletalMesh.GetRefSkeleton ref-pose component transforms"));
    return Image;
}

void AppendSkeletalReferenceSkeletonImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("top"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0) },
        { TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87) }
    };

    for (const FProjectionView& View : Views)
    {
        VisualImages.Add(JsonObjectValue(RenderSkeletalReferenceSkeletonProjection(SkeletalMesh, AssetData, OutputDir, View.Name, View.U, View.V)));
    }
}

TSharedRef<FJsonObject> RenderSkeletalSkinWeightHistogram(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_histogram"), AssetPath, TEXT("lod0_influence_counts"));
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

    TArray<int32> InfluenceCounts;
    InfluenceCounts.Init(0, MAX_TOTAL_INFLUENCES + 1);
    int32 VertexCount = 0;
