#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

FColor CodexMaterialExpressionClassColor(const UMaterialExpression* Expression)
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
    return CodexStableObservationColor(ClassName);
}

const FExpressionInput* CodexTryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container)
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

void CodexAppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FCodexMaterialObservationEdge>& OutEdges)
{
    if (Container == nullptr || Struct == nullptr || OwnerIndex == INDEX_NONE)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(Struct, EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = CodexTryGetExpressionInputProperty(StructProperty, Container);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FCodexMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = OwnerIndex;
        OutEdges.Add(Edge);
    }
}

void CodexAppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FCodexMaterialObservationEdge>& OutEdges)
{
    if (!EditorOnlyData)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(EditorOnlyData->GetClass(), EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = CodexTryGetExpressionInputProperty(StructProperty, EditorOnlyData);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FCodexMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = INDEX_NONE;
        Edge.RootInputName = PropertyIt->GetName();
        OutEdges.Add(Edge);
    }
}

TSharedRef<FJsonObject> CodexRenderMaterialPreviewThumbnail(
    UMaterialInterface* ObservedMaterial,
    UMaterialInterface* PreviewMaterial,
    const FString& OutputDir,
    const FString& ViewName,
    const FString& FileSuffix)
{
    const FString AssetPathText = IsValid(ObservedMaterial) ? ObservedMaterial->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_preview_thumbnail"), AssetPathText, ViewName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material thumbnail renderer"));

    if (!IsValid(ObservedMaterial) || !IsValid(PreviewMaterial))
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

    constexpr uint32 ThumbnailSize = 512;
    FImage Raster;
    FString RenderError;
    UMaterialInstanceConstant* PreviewProxy = nullptr;
    UMaterialInterface* ThumbnailRenderMaterial = CodexBuildMaterialThumbnailRenderTarget(PreviewMaterial, PreviewProxy);
    if (!CodexRenderThumbnailImage(ThumbnailRenderMaterial, ThumbnailSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        Image->SetStringField(TEXT("preview_material"), PreviewMaterial->GetPathName());
        return Image;
    }

    const UPackage* Package = ObservedMaterial->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : ObservedMaterial->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + FileSuffix) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Raster.SizeX);
    Image->SetNumberField(TEXT("height"), Raster.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("preview_material"), PreviewMaterial->GetPathName());
    Image->SetStringField(TEXT("thumbnail_render_asset_class"), GetNameSafe(ThumbnailRenderMaterial ? ThumbnailRenderMaterial->GetClass() : nullptr));
    if (PreviewProxy)
    {
        Image->SetStringField(TEXT("thumbnail_render_proxy"), TEXT("transient_material_instance_constant"));
    }
    if (const UMaterial* BaseMaterial = PreviewMaterial->GetMaterial())
    {
        Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    }
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParentPreviewComparison(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_instance_parent_preview_comparison"), AssetPathText, TEXT("parent_vs_instance_thumbnail"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material thumbnail renderer side-by-side parent/instance comparison"));

    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    if (!MaterialInstance)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset is not a UMaterialInstance"));
        return Image;
    }
    UMaterialInterface* ParentMaterial = MaterialInstance->Parent;
    if (!IsValid(ParentMaterial))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material instance parent could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    constexpr uint32 ThumbnailSize = 512;
    FImage ParentImage;
    FImage InstanceImage;
    FString ParentError;
    FString InstanceError;
    UMaterialInstanceConstant* ParentPreviewProxy = nullptr;
    UMaterialInterface* ParentThumbnailRenderMaterial = CodexBuildMaterialThumbnailRenderTarget(ParentMaterial, ParentPreviewProxy);
    if (!CodexRenderThumbnailImage(ParentThumbnailRenderMaterial, ThumbnailSize, ParentImage, ParentError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("Parent thumbnail failed: %s"), *ParentError));
        Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
        return Image;
    }
    if (!CodexRenderThumbnailImage(const_cast<UMaterialInstance*>(MaterialInstance), ThumbnailSize, InstanceImage, InstanceError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("Instance thumbnail failed: %s"), *InstanceError));
        Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
        return Image;
    }

    constexpr int32 CompositeWidth = static_cast<int32>(ThumbnailSize) * 3;
    constexpr int32 CompositeHeight = static_cast<int32>(ThumbnailSize);
    FImage Composite(CompositeWidth, CompositeHeight, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> CompositePixels = Composite.AsBGRA8();
    TArrayView64<FColor> ParentPixels = ParentImage.AsBGRA8();
    TArrayView64<FColor> InstancePixels = InstanceImage.AsBGRA8();

    double SumAbsDelta = 0.0;
    int32 MaxAbsDelta = 0;
    int64 ComparedPixelCount = 0;
    for (int32 Y = 0; Y < static_cast<int32>(ThumbnailSize); ++Y)
    {
        for (int32 X = 0; X < static_cast<int32>(ThumbnailSize); ++X)
        {
            const int64 SourceIndex = static_cast<int64>(Y) * ThumbnailSize + X;
            const FColor ParentPixel = ParentPixels[SourceIndex];
            const FColor InstancePixel = InstancePixels[SourceIndex];
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + X] = ParentPixel;
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + static_cast<int32>(ThumbnailSize) + X] = InstancePixel;

            const int32 DR = FMath::Abs(static_cast<int32>(InstancePixel.R) - static_cast<int32>(ParentPixel.R));
            const int32 DG = FMath::Abs(static_cast<int32>(InstancePixel.G) - static_cast<int32>(ParentPixel.G));
            const int32 DB = FMath::Abs(static_cast<int32>(InstancePixel.B) - static_cast<int32>(ParentPixel.B));
            const int32 PixelDelta = (DR + DG + DB) / 3;
            SumAbsDelta += static_cast<double>(PixelDelta);
            MaxAbsDelta = FMath::Max(MaxAbsDelta, PixelDelta);
            ++ComparedPixelCount;
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + static_cast<int32>(ThumbnailSize) * 2 + X] = FColor(
                static_cast<uint8>(DR),
                static_cast<uint8>(DG),
                static_cast<uint8>(DB),
                255);
        }
    }

    const UPackage* Package = MaterialInstance->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInstance->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_parent_instance_preview_comparison")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Composite, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), CompositeWidth);
    Image->SetNumberField(TEXT("height"), CompositeHeight);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
    Image->SetStringField(TEXT("instance"), MaterialInstance->GetPathName());
    Image->SetNumberField(TEXT("compared_pixel_count"), static_cast<double>(ComparedPixelCount));
    Image->SetNumberField(TEXT("mean_absolute_rgb_delta"), ComparedPixelCount > 0 ? SumAbsDelta / static_cast<double>(ComparedPixelCount) : 0.0);
    Image->SetNumberField(TEXT("max_absolute_rgb_delta"), MaxAbsDelta);
    Image->SetStringField(TEXT("layout"), TEXT("left=parent, middle=instance, right=absolute_rgb_delta"));
    Image->SetStringField(TEXT("parent_thumbnail_render_asset_class"), GetNameSafe(ParentThumbnailRenderMaterial ? ParentThumbnailRenderMaterial->GetClass() : nullptr));
    if (ParentPreviewProxy)
    {
        Image->SetStringField(TEXT("parent_thumbnail_render_proxy"), TEXT("transient_material_instance_constant"));
    }
    TSharedRef<FJsonObject> ParentStats = MakeShared<FJsonObject>();
    CodexWriteImageColorStats(ParentStats, CodexMeasureImageColorStats(ParentImage));
    Image->SetObjectField(TEXT("parent_thumbnail_stats"), ParentStats);
    TSharedRef<FJsonObject> InstanceStats = MakeShared<FJsonObject>();
    CodexWriteImageColorStats(InstanceStats, CodexMeasureImageColorStats(InstanceImage));
    Image->SetObjectField(TEXT("instance_thumbnail_stats"), InstanceStats);
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Composite));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_graph_summary"), AssetPathText, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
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

    TArray<FCodexMaterialObservationNode> Nodes;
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

        FCodexMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = CodexMaterialExpressionClassColor(Expression);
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
    for (FCodexMaterialObservationNode& Node : Nodes)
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

    TArray<FCodexMaterialObservationEdge> Edges;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        CodexAppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }
    CodexAppendMaterialRootInputEdges(BaseMaterial->GetEditorOnlyData(), NodeIndices, Edges);

    TMap<FString, int32> RootInputRows;
    for (const FCodexMaterialObservationEdge& Edge : Edges)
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
    for (const FCodexMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex))
        {
            continue;
        }
        const FIntPoint From = Nodes[Edge.FromIndex].Pixel;
        if (Nodes.IsValidIndex(Edge.ToIndex))
        {
            CodexDrawLine(Pixels, Width, Height, From, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
        }
        else
        {
            const int32* Row = RootInputRows.Find(Edge.RootInputName);
            const int32 RootCount = FMath::Max(1, RootInputRows.Num());
            const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(Row ? *Row : 0) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
            CodexDrawLine(Pixels, Width, Height, From, FIntPoint(RootLaneX, RootY), RootEdgeColor, 2);
        }
    }

    for (const TPair<FString, int32>& RootInput : RootInputRows)
    {
        const int32 RootCount = FMath::Max(1, RootInputRows.Num());
        const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(RootInput.Value) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
        const FIntPoint RootMin(RootLaneX - 16, RootY - 16);
        const FIntPoint RootMax(RootLaneX + 16, RootY + 16);
        CodexDrawFilledRect(Pixels, Width, Height, RootMin, RootMax, RootColor);
        CodexDrawRectOutline(Pixels, Width, Height, RootMin, RootMax, NodeBorderColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        CodexDrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        CodexDrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        CodexDrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = MaterialInterface->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInterface->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Base material has no editor expression nodes in the active editor runtime"));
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

TSharedRef<FJsonObject> CodexRenderMaterialFunctionGraphSummary(UMaterialFunctionInterface* FunctionInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(FunctionInterface) ? FunctionInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_function_graph_summary"), AssetPathText, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterialFunction.GetExpressions plus function input/output metadata"));

    UMaterialFunction* Function = IsValid(FunctionInterface) ? FunctionInterface->GetBaseFunction() : nullptr;
    if (!IsValid(Function))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material function asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

#if WITH_EDITORONLY_DATA
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = Function->GetExpressions();
    constexpr int32 Width = 1024;
    constexpr int32 Height = 720;
    constexpr int32 Margin = 54;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 243, 255);
    }

    TArray<FCodexMaterialObservationNode> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    double MinX = TNumericLimits<double>::Max();
    double MinY = TNumericLimits<double>::Max();
    double MaxX = TNumericLimits<double>::Lowest();
    double MaxY = TNumericLimits<double>::Lowest();
    int32 NodeIndex = 0;
    int32 FunctionInputCount = 0;
    int32 FunctionOutputCount = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }
        if (Cast<UMaterialExpressionFunctionInput>(Expression))
        {
            ++FunctionInputCount;
        }
        if (Cast<UMaterialExpressionFunctionOutput>(Expression))
        {
            ++FunctionOutputCount;
        }

        FCodexMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = CodexMaterialExpressionClassColor(Expression);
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
    const int32 GraphRight = Width - Margin;
    const int32 GraphBottom = Height - Margin;
    const int32 AvailableWidth = GraphRight - Margin;
    const int32 AvailableHeight = GraphBottom - Margin;
    const int32 GridColumns = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<double>(FMath::Max(1, Nodes.Num())))));
    for (FCodexMaterialObservationNode& Node : Nodes)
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

    TArray<FCodexMaterialObservationEdge> Edges;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        CodexAppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }

    const FColor EdgeColor(116, 120, 122, 255);
    const FColor NodeBorderColor(36, 38, 40, 255);
    for (const FCodexMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex) || !Nodes.IsValidIndex(Edge.ToIndex))
        {
            continue;
        }
        CodexDrawLine(Pixels, Width, Height, Nodes[Edge.FromIndex].Pixel, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        CodexDrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        CodexDrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        CodexDrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = Function->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Function->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_function_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Material function has no editor expression nodes in the active editor runtime"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("material_function"), Function->GetPathName());
    Image->SetStringField(TEXT("usage"), EnumToString(Function->GetMaterialFunctionUsage()));
    Image->SetNumberField(TEXT("node_count"), Nodes.Num());
    Image->SetNumberField(TEXT("edge_count"), Edges.Num());
    Image->SetNumberField(TEXT("function_input_count"), FunctionInputCount);
    Image->SetNumberField(TEXT("function_output_count"), FunctionOutputCount);
    Image->SetBoolField(TEXT("used_editor_positions"), bUseEditorPositions);
    Image->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    return Image;
#else
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available for material function graph observation"));
    return Image;
#endif
}

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_instance_parameter_summary"), AssetPathText, TEXT("overrides"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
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
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 6), FIntPoint(Width - MarginX, Y + 24), BorderColor, 1);
        const double Normalized = FMath::Clamp(static_cast<double>(Parameter.ParameterValue), 0.0, 1.0);
        const int32 FillRight = MarginX + FMath::RoundToInt(Normalized * static_cast<double>(Width - MarginX * 2));
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 1, Y + 7), FIntPoint(FillRight, Y + 23), ScalarColor);
        ++RowIndex;
    }

    for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FLinearColor& Value = Parameter.ParameterValue;
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), Value.ToFColor(true));
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), VectorBorderColor, 2);
        const int32 AlphaFill = FMath::RoundToInt(FMath::Clamp(static_cast<double>(Value.A), 0.0, 1.0) * static_cast<double>(Width - MarginX * 2 - 120));
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(MarginX + 120 + AlphaFill, Y + 22), VectorBorderColor);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(Width - MarginX, Y + 22), BorderColor, 1);
        ++RowIndex;
    }

    for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FString TexturePath = IsValid(Parameter.ParameterValue) ? Parameter.ParameterValue->GetPathName() : FString();
        const FColor TextureHashColor = TexturePath.IsEmpty() ? FColor(128, 128, 122, 255) : CodexStableObservationColor(TexturePath);
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), TextureColor);
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 8, Y + 7), FIntPoint(MarginX + 88, Y + 23), TextureHashColor);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), BorderColor, 1);
        ++RowIndex;
    }

    if (ScalarCount + VectorCount + TextureCount == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 70, Height / 2), FIntPoint(Width / 2 + 70, Height / 2), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = MaterialInstance->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInstance->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_instance_parameters")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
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

} // namespace CodexAssetAutomation::BPLibraryPrivate
