#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

FString SanitizeObservationFileName(const FString& Value)
{
    FString Safe;
    Safe.Reserve(Value.Len());
    for (const TCHAR Character : Value)
    {
        Safe.AppendChar(FChar::IsAlnum(Character) ? Character : TEXT('_'));
    }
    return Safe.IsEmpty() ? TEXT("asset") : Safe;
}

TSharedRef<FJsonObject> BuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName)
{
    TSharedRef<FJsonObject> Image = MakeShared<FJsonObject>();
    Image->SetStringField(TEXT("kind"), Kind);
    Image->SetStringField(TEXT("asset"), AssetPath);
    if (!ViewName.IsEmpty())
    {
        Image->SetStringField(TEXT("view"), ViewName);
    }
    return Image;
}

bool SaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError)
{
    TArray64<uint8> PngData;
    if (!FImageUtils::CompressImage(PngData, TEXT("png"), Image) || PngData.Num() == 0)
    {
        OutError = TEXT("Failed to encode PNG");
        return false;
    }

    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PngPath), true);
    if (!FFileHelper::SaveArrayToFile(PngData, *PngPath))
    {
        OutError = FString::Printf(TEXT("Failed to write PNG: %s"), *PngPath);
        return false;
    }

    OutBytes = PngData.Num();
    return true;
}

void DrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius)
{
    for (int32 OffsetY = -Radius; OffsetY <= Radius; ++OffsetY)
    {
        for (int32 OffsetX = -Radius; OffsetX <= Radius; ++OffsetX)
        {
            const int32 PixelX = X + OffsetX;
            const int32 PixelY = Y + OffsetY;
            if (PixelX >= 0 && PixelX < Width && PixelY >= 0 && PixelY < Height)
            {
                Pixels[PixelY * Width + PixelX] = Color;
            }
        }
    }
}

void DrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius )
{
    const int32 Dx = FMath::Abs(B.X - A.X);
    const int32 Sx = A.X < B.X ? 1 : -1;
    const int32 Dy = -FMath::Abs(B.Y - A.Y);
    const int32 Sy = A.Y < B.Y ? 1 : -1;
    int32 Error = Dx + Dy;

    for (;;)
    {
        DrawPoint(Pixels, Width, Height, A.X, A.Y, Color, Radius);
        if (A == B)
        {
            break;
        }
        const int32 TwiceError = 2 * Error;
        if (TwiceError >= Dy)
        {
            Error += Dy;
            A.X += Sx;
        }
        if (TwiceError <= Dx)
        {
            Error += Dx;
            A.Y += Sy;
        }
    }
}

void DrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color)
{
    const int32 X0 = FMath::Clamp(FMath::Min(Min.X, Max.X), 0, Width - 1);
    const int32 X1 = FMath::Clamp(FMath::Max(Min.X, Max.X), 0, Width - 1);
    const int32 Y0 = FMath::Clamp(FMath::Min(Min.Y, Max.Y), 0, Height - 1);
    const int32 Y1 = FMath::Clamp(FMath::Max(Min.Y, Max.Y), 0, Height - 1);
    for (int32 Y = Y0; Y <= Y1; ++Y)
    {
        for (int32 X = X0; X <= X1; ++X)
        {
            Pixels[Y * Width + X] = Color;
        }
    }
}

void DrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius )
{
    DrawLine(Pixels, Width, Height, FIntPoint(Min.X, Min.Y), FIntPoint(Max.X, Min.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Max.X, Min.Y), FIntPoint(Max.X, Max.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Max.X, Max.Y), FIntPoint(Min.X, Max.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Min.X, Max.Y), FIntPoint(Min.X, Min.Y), Color, Radius);
}

FColor StableObservationColor(const FString& Value)
{
    const uint32 Hash = GetTypeHash(Value);
    return FColor(
        static_cast<uint8>(72 + (Hash & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 8) & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 16) & 0x7Fu)),
        255);
}

FString ObservationColorToRgbaString(const FColor& Color)
{
    return FString::Printf(TEXT("%u,%u,%u,%u"), Color.R, Color.G, Color.B, Color.A);
}

FColor SpectrogramColor(const double Value)
{
    const double T = FMath::Clamp(Value, 0.0, 1.0);
    const uint8 R = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(32.0 + 222.0 * T), 0, 255));
    const uint8 G = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(40.0 + 185.0 * FMath::Sqrt(T)), 0, 255));
    const uint8 B = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(70.0 + 72.0 * (1.0 - T)), 0, 255));
    return FColor(R, G, B, 255);
}

bool IsNearlyBlackImage(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return true;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    uint8 MaxLuma = 0;
    uint8 MaxAlpha = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        MaxAlpha = FMath::Max(MaxAlpha, Pixel.A);
        MaxLuma = FMath::Max<uint8>(MaxLuma, static_cast<uint8>((static_cast<int32>(Pixel.R) + Pixel.G + Pixel.B) / 3));
        if (MaxAlpha > 0 && MaxLuma >= 4)
        {
            return false;
        }
    }
    return true;
}

bool HasVisibleAlphaPixels(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return false;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    int32 VisiblePixels = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        if (Pixel.A > 8)
        {
            ++VisiblePixels;
            if (VisiblePixels >= 16)
            {
                return true;
            }
        }
    }
    return false;
}

FIntPoint ProjectedPointToPixel(const FVector2d& Point, const FVector2d& Min, const FVector2d& Max, const int32 Size, const int32 Margin)
{
    const double RangeX = FMath::Max(Max.X - Min.X, 1.0);
    const double RangeY = FMath::Max(Max.Y - Min.Y, 1.0);
    const double Usable = static_cast<double>(Size - Margin * 2 - 1);
    const int32 X = Margin + FMath::RoundToInt(((Point.X - Min.X) / RangeX) * Usable);
    const int32 Y = Size - Margin - 1 - FMath::RoundToInt(((Point.Y - Min.Y) / RangeY) * Usable);
    return FIntPoint(X, Y);
}

double TriangleEdgeFunction(const FVector2d& A, const FVector2d& B, const FVector2d& P)
{
    return (P.X - A.X) * (B.Y - A.Y) - (P.Y - A.Y) * (B.X - A.X);
}

void DrawFilledTriangle(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint& A, const FIntPoint& B, const FIntPoint& C, const FColor& Color)
{
    const int32 MinX = FMath::Clamp(FMath::Min(A.X, FMath::Min(B.X, C.X)), 0, Width - 1);
    const int32 MaxX = FMath::Clamp(FMath::Max(A.X, FMath::Max(B.X, C.X)), 0, Width - 1);
    const int32 MinY = FMath::Clamp(FMath::Min(A.Y, FMath::Min(B.Y, C.Y)), 0, Height - 1);
    const int32 MaxY = FMath::Clamp(FMath::Max(A.Y, FMath::Max(B.Y, C.Y)), 0, Height - 1);
    if (MinX > MaxX || MinY > MaxY)
    {
        return;
    }

    const FVector2d AF(static_cast<double>(A.X), static_cast<double>(A.Y));
    const FVector2d BF(static_cast<double>(B.X), static_cast<double>(B.Y));
    const FVector2d CF(static_cast<double>(C.X), static_cast<double>(C.Y));
    const double Area = TriangleEdgeFunction(AF, BF, CF);
    if (FMath::Abs(Area) <= UE_KINDA_SMALL_NUMBER)
    {
        return;
    }

    for (int32 Y = MinY; Y <= MaxY; ++Y)
    {
        for (int32 X = MinX; X <= MaxX; ++X)
        {
            const FVector2d P(static_cast<double>(X) + 0.5, static_cast<double>(Y) + 0.5);
            const double W0 = TriangleEdgeFunction(BF, CF, P);
            const double W1 = TriangleEdgeFunction(CF, AF, P);
            const double W2 = TriangleEdgeFunction(AF, BF, P);
            const bool bInsidePositive = W0 >= 0.0 && W1 >= 0.0 && W2 >= 0.0;
            const bool bInsideNegative = W0 <= 0.0 && W1 <= 0.0 && W2 <= 0.0;
            if (bInsidePositive || bInsideNegative)
            {
                Pixels[static_cast<int64>(Y) * Width + X] = Color;
            }
        }
    }
}

TSharedRef<FJsonObject> RenderStaticMeshProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (MeshDescription.Vertices().Num() == 0 || MeshDescription.Edges().Num() == 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no vertices or edges to project"));
        return Image;
    }

    TMap<FVertexID, FVector2d> Projected;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();

    for (const FVertexID VertexID : MeshDescription.Vertices().GetElementIDs())
    {
        const FVector3f Position3f = MeshDescription.GetVertexPosition(VertexID);
        const FVector3d Position(Position3f.X, Position3f.Y, Position3f.Z);
        const FVector2d ProjectedPoint(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected.Add(VertexID, ProjectedPoint);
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
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor EdgeColor(21, 75, 130, 255);
    for (const FEdgeID EdgeID : MeshDescription.Edges().GetElementIDs())
    {
        const TArrayView<const FVertexID> EdgeVertices = MeshDescription.GetEdgeVertices(EdgeID);
        if (EdgeVertices.Num() < 2)
        {
            continue;
        }
        const FVector2d* AProjected = Projected.Find(EdgeVertices[0]);
        const FVector2d* BProjected = Projected.Find(EdgeVertices[1]);
        if (AProjected == nullptr || BProjected == nullptr)
        {
            continue;
        }
        DrawLine(
            Pixels,
            Size,
            Size,
            ProjectedPointToPixel(*AProjected, Min, Max, Size, Margin),
            ProjectedPointToPixel(*BProjected, Min, Max, Size, Margin),
            EdgeColor,
            1
        );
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
    Image->SetNumberField(TEXT("edge_count"), MeshDescription.Edges().Num());
    return Image;
}

void AppendStaticMeshProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("back"), FVector3d(-1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("left"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("right"), FVector3d(0.0, -1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("top"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0) },
        { TEXT("bottom"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, -1.0, 0.0) },
        { TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87) }
    };

    for (const FProjectionView& View : Views)
    {
        VisualImages.Add(JsonObjectValue(RenderStaticMeshProjection(StaticMesh, AssetData, *MeshDescription, OutputDir, View.Name, View.U, View.V)));
    }
}

TSharedRef<FJsonObject> RenderStaticMeshMaterialSlotProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_material_slot_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (MeshDescription.Vertices().Num() == 0 || MeshDescription.Triangles().Num() == 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no vertices or triangles to project"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();

    struct FProjectedMaterialTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        FColor FillColor;
        double Depth = 0.0;
    };

    struct FMaterialSlotProjectionStats
    {
        FName SlotName = NAME_None;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        int32 MaterialIndex = INDEX_NONE;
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

} // namespace CodexAssetAutomation::CommandletPrivate
