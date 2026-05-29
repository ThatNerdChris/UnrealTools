#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

bool CodexRenderThumbnailImage(UObject* Asset, const uint32 ThumbnailSize, FImage& OutImage, FString& OutError)
{
    if (!IsValid(Asset))
    {
        OutError = TEXT("Asset could not be loaded");
        return false;
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor thumbnail rendering is not available in this runtime");
        return false;
    }
    UThumbnailManager* ThumbnailManager = UThumbnailManager::TryGet();
    if (ThumbnailManager == nullptr)
    {
        OutError = TEXT("UE thumbnail manager is not initialized in this runtime");
        return false;
    }
    FThumbnailRenderingInfo* RenderInfo = ThumbnailManager->GetRenderingInfo(Asset);
    if (RenderInfo == nullptr || RenderInfo->Renderer == nullptr)
    {
        OutError = FString::Printf(TEXT("UE thumbnail renderer is not registered for asset class %s"), *GetNameSafe(Asset->GetClass()));
        return false;
    }
    if (!RenderInfo->Renderer->CanVisualizeAsset(Asset))
    {
        OutError = FString::Printf(TEXT("UE thumbnail renderer cannot visualize asset class %s in its current state"), *GetNameSafe(Asset->GetClass()));
        return false;
    }

    FObjectThumbnail Thumbnail;
    ThumbnailTools::RenderThumbnail(
        Asset,
        ThumbnailSize,
        ThumbnailSize,
        ThumbnailTools::EThumbnailTextureFlushMode::AlwaysFlush,
        nullptr,
        &Thumbnail);

    FImageView ThumbnailImage = Thumbnail.GetImage();
    if (Thumbnail.IsEmpty() || ThumbnailImage.GetNumPixels() <= 0 || ThumbnailImage.RawData == nullptr)
    {
        OutError = TEXT("UE thumbnail renderer did not return image data for this asset class");
        return false;
    }

    ThumbnailImage.CopyTo(OutImage, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    if (CodexIsBlankPreviewImage(OutImage))
    {
        OutError = TEXT("UE thumbnail renderer returned no visible pixels");
        return false;
    }
    return true;
}

UMaterialInterface* CodexBuildMaterialThumbnailRenderTarget(UMaterialInterface* Material, UMaterialInstanceConstant*& OutProxy)
{
    OutProxy = nullptr;
    if (!IsValid(Material))
    {
        return nullptr;
    }

    UMaterial* RawMaterial = Cast<UMaterial>(Material);
    if (RawMaterial == nullptr)
    {
        return Material;
    }

    OutProxy = NewObject<UMaterialInstanceConstant>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(OutProxy))
    {
        return Material;
    }
    OutProxy->SetParentEditorOnly(RawMaterial);
    return OutProxy;
}

FString CodexDescribeThumbnailPrimitive(const EThumbnailPrimType PrimitiveType)
{
    switch (PrimitiveType)
    {
    case TPT_None:
        return TEXT("custom_or_plane");
    case TPT_Cube:
        return TEXT("cube");
    case TPT_Sphere:
        return TEXT("sphere");
    case TPT_Cylinder:
        return TEXT("cylinder");
    case TPT_Plane:
        return TEXT("plane");
    default:
        return TEXT("unknown");
    }
}

FString CodexDescribeMaterialPreviewPrimitive(UMaterialInterface* Material)
{
    if (!IsValid(Material))
    {
        return TEXT("unknown");
    }

    UMaterial* BaseMaterial = Material->GetBaseMaterial();
    const bool bForcePlanePreview = BaseMaterial ? BaseMaterial->ShouldForcePlanePreview() : Material->ShouldForcePlanePreview();
    if (bForcePlanePreview)
    {
        return TEXT("plane_forced_by_material");
    }

    const USceneThumbnailInfoWithPrimitive* ThumbnailInfo = Cast<USceneThumbnailInfoWithPrimitive>(Material->ThumbnailInfo);
    if (!ThumbnailInfo)
    {
        ThumbnailInfo = USceneThumbnailInfoWithPrimitive::StaticClass()->GetDefaultObject<USceneThumbnailInfoWithPrimitive>();
    }
    return CodexDescribeThumbnailPrimitive(ThumbnailInfo ? ThumbnailInfo->PrimitiveType.GetValue() : TPT_Sphere);
}

bool CodexRenderMaterialPreviewSceneImage(UMaterialInterface* Material, const uint32 ImageSize, FImage& OutImage, FString& OutError)
{
    if (!IsValid(Material))
    {
        OutError = TEXT("Material asset could not be loaded");
        return false;
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor preview-scene rendering is not available in this runtime");
        return false;
    }
    if (!GIsRHIInitialized)
    {
        OutError = TEXT("RHI is not initialized for material preview-scene rendering");
        return false;
    }

    UTextureRenderTarget2D* RenderTargetTexture = GEditor->GetScratchRenderTarget(ImageSize);
    if (!RenderTargetTexture)
    {
        OutError = TEXT("UE editor scratch render target was unavailable");
        return false;
    }

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        OutError = TEXT("UE editor scratch render target resource was unavailable");
        return false;
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    UMaterialInstanceConstant* PreviewProxy = nullptr;
    UMaterialInterface* RenderMaterial = CodexBuildMaterialThumbnailRenderTarget(Material, PreviewProxy);
    if (!IsValid(RenderMaterial))
    {
        OutError = TEXT("Preview material proxy could not be prepared");
        return false;
    }

    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::GetTimeSinceAppStart(), GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor(0.018f, 0.018f, 0.018f, 1.0f));

    FMaterialThumbnailScene PreviewScene;
    PreviewScene.SetMaterialInterface(RenderMaterial);
    FSceneViewFamilyContext ViewFamily(
        FSceneViewFamily::ConstructionValues(RenderTargetResource, PreviewScene.GetScene(), FEngineShowFlags(ESFIM_Game))
        .SetTime(FGameTime::GetTimeSinceAppStart())
        .SetAdditionalViewFamily(false));

    ViewFamily.EngineShowFlags.DisableAdvancedFeatures();
    ViewFamily.EngineShowFlags.SetSeparateTranslucency(PreviewScene.ShouldSetSeparateTranslucency(RenderMaterial));
    ViewFamily.EngineShowFlags.MotionBlur = 0;
    ViewFamily.EngineShowFlags.AntiAliasing = 0;
    ViewFamily.EngineShowFlags.ScreenPercentage = false;
    ViewFamily.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(ViewFamily, 1.0f));

    FSceneView* View = PreviewScene.CreateView(&ViewFamily, 0, 0, ImageSize, ImageSize);
    if (!View)
    {
        PreviewScene.SetMaterialInterface(nullptr);
        OutError = TEXT("UE material preview scene failed to create a scene view");
        return false;
    }

    GetRendererModule().BeginRenderingViewFamily(&Canvas, &ViewFamily);
    PreviewScene.SetMaterialInterface(nullptr);
    Canvas.Flush_GameThread();

    ENQUEUE_RENDER_COMMAND(CodexMaterialPreviewSceneCopy)(
        [RenderTargetResource](FRHICommandListImmediate& RHICmdList)
        {
            TransitionAndCopyTexture(RHICmdList, RenderTargetResource->GetRenderTargetTexture(), RenderTargetResource->TextureRHI, {});
        });
    FlushRenderingCommands();

    TArray<FColor> Pixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(ImageSize), static_cast<int32>(ImageSize));
    if (!RenderTargetResource->ReadPixels(Pixels, FReadSurfaceDataFlags(), ReadRect))
    {
        OutError = TEXT("UE material preview scene did not return readable pixels");
        return false;
    }
    if (Pixels.Num() != static_cast<int32>(ImageSize * ImageSize))
    {
        OutError = FString::Printf(TEXT("UE material preview scene returned %d pixels for %ux%u output"), Pixels.Num(), ImageSize, ImageSize);
        return false;
    }

    OutImage = FImage(static_cast<int32>(ImageSize), static_cast<int32>(ImageSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = OutImage.AsBGRA8();
    for (int32 Index = 0; Index < Pixels.Num(); ++Index)
    {
        OutputPixels[Index] = Pixels[Index];
    }

    if (CodexIsBlankPreviewImage(OutImage))
    {
        OutError = TEXT("UE material preview scene returned no visible pixels");
        return false;
    }
    return true;
}

TSharedRef<FJsonObject> CodexRenderMaterialPreviewScene(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_preview_scene_render"), AssetPathText, TEXT("lit_preview_scene"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FMaterialThumbnailScene + FSceneViewFamily"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material preview scene with the observed material applied to the thumbnail primitive"));
    Image->SetBoolField(TEXT("is_interactive_material_editor_viewport"), false);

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

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderMaterialPreviewSceneImage(MaterialInterface, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = MaterialInterface->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInterface->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_preview_scene")) + TEXT(".png"));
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
    Image->SetStringField(TEXT("preview_primitive"), CodexDescribeMaterialPreviewPrimitive(MaterialInterface));
    Image->SetStringField(TEXT("preview_material"), MaterialInterface->GetPathName());
    if (const UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
    {
        Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    }
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

USkeletalMesh* CodexResolveAnimationThumbnailMesh(UAnimSequence* Sequence, FString& OutResolution)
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

    if (USkeletalMesh* AssetPreviewMesh = Skeleton->GetAssetPreviewMesh(Sequence))
    {
        OutResolution = TEXT("USkeleton.GetAssetPreviewMesh");
        return AssetPreviewMesh;
    }

    if (USkeletalMesh* CompatibleMesh = Skeleton->FindCompatibleMesh())
    {
        OutResolution = TEXT("USkeleton.FindCompatibleMesh");
        return CompatibleMesh;
    }

    OutResolution = TEXT("no thumbnail-compatible skeletal mesh found through USkeleton.GetAssetPreviewMesh or USkeleton.FindCompatibleMesh");
    return nullptr;
}

bool CodexRenderAnimationPreviewSceneImage(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    const uint32 ImageSize,
    FImage& OutImage,
    FString& OutError)
{
    if (!IsValid(Sequence))
    {
        OutError = TEXT("Animation sequence could not be loaded");
        return false;
    }
    if (!IsValid(SkeletalMesh))
    {
        OutError = TEXT("No compatible skeletal mesh was available for live animation preview-scene rendering");
        return false;
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor preview-scene rendering is not available in this runtime");
        return false;
    }
    if (!GIsRHIInitialized)
    {
        OutError = TEXT("RHI is not initialized for animation preview-scene rendering");
        return false;
    }

    UTextureRenderTarget2D* RenderTargetTexture = GEditor->GetScratchRenderTarget(ImageSize);
    if (!RenderTargetTexture)
    {
        OutError = TEXT("UE editor scratch render target was unavailable");
        return false;
    }

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        OutError = TEXT("UE editor scratch render target resource was unavailable");
        return false;
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    FCodexAnimationPlaybackPreviewScene PreviewScene;
    if (!PreviewScene.SetAnimationAtTime(Sequence, SkeletalMesh, TimeSeconds, OutError))
    {
        return false;
    }
    PreviewScene.UpdateCaptureContents();

    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::GetTimeSinceAppStart(), GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor(0.018f, 0.018f, 0.018f, 1.0f));

    FSceneViewFamilyContext ViewFamily(
        FSceneViewFamily::ConstructionValues(RenderTargetResource, PreviewScene.GetScene(), FEngineShowFlags(ESFIM_Game))
        .SetTime(FGameTime::GetTimeSinceAppStart())
        .SetAdditionalViewFamily(false));

    ViewFamily.EngineShowFlags.DisableAdvancedFeatures();
    ViewFamily.EngineShowFlags.MotionBlur = 0;
    ViewFamily.EngineShowFlags.AntiAliasing = 0;
    ViewFamily.EngineShowFlags.ScreenPercentage = false;
    ViewFamily.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(ViewFamily, 1.0f));

    FSceneView* View = PreviewScene.CreateView(&ViewFamily, 0, 0, ImageSize, ImageSize);
    if (!View)
    {
        OutError = TEXT("UE animation preview scene failed to create a scene view");
        return false;
    }

    GetRendererModule().BeginRenderingViewFamily(&Canvas, &ViewFamily);
    Canvas.Flush_GameThread();

    ENQUEUE_RENDER_COMMAND(CodexAnimationPreviewSceneCopy)(
        [RenderTargetResource](FRHICommandListImmediate& RHICmdList)
        {
            TransitionAndCopyTexture(RHICmdList, RenderTargetResource->GetRenderTargetTexture(), RenderTargetResource->TextureRHI, {});
        });
    FlushRenderingCommands();

    TArray<FColor> Pixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(ImageSize), static_cast<int32>(ImageSize));
    if (!RenderTargetResource->ReadPixels(Pixels, FReadSurfaceDataFlags(), ReadRect))
    {
        OutError = TEXT("UE animation preview scene did not return readable pixels");
        return false;
    }
    if (Pixels.Num() != static_cast<int32>(ImageSize * ImageSize))
    {
        OutError = FString::Printf(TEXT("UE animation preview scene returned %d pixels for %ux%u output"), Pixels.Num(), ImageSize, ImageSize);
        return false;
    }

    OutImage = FImage(static_cast<int32>(ImageSize), static_cast<int32>(ImageSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = OutImage.AsBGRA8();
    for (int32 Index = 0; Index < Pixels.Num(); ++Index)
    {
        OutputPixels[Index] = Pixels[Index];
    }

    const FCodexImageColorStats Stats = CodexMeasureImageColorStats(OutImage);
    if (Stats.VisiblePixelCount < 16 || Stats.LumaStdDev < 1.0 || Stats.MaxLuma < 10.0)
    {
        OutError = TEXT("UE animation preview scene returned no useful visible detail");
        return false;
    }
    return true;
}

TSharedRef<FJsonObject> CodexRenderAnimationPreviewSceneFrame(
    UAnimSequence* Sequence,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& SampleName)
{
    const FString AssetPathText = IsValid(Sequence) ? Sequence->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("animation_lit_preview_scene_frame"), AssetPathText, SampleName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FThumbnailPreviewScene + USkeletalMeshComponent single-node animation playback + FSceneViewFamily"));
    Image->SetStringField(TEXT("source"), TEXT("Live editor preview scene with a real USkeletalMeshComponent posed by UAnimSequence single-node playback at an explicit sample time"));
    Image->SetBoolField(TEXT("is_interactive_animation_editor_viewport"), false);
    Image->SetBoolField(TEXT("uses_lit_editor_renderer"), true);
    Image->SetStringField(TEXT("sample_policy"), TEXT("start/mid/end explicit animation times"));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);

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

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("time_seconds"), ClampedTime);
    Image->SetNumberField(TEXT("sampled_key_count"), Sequence->GetNumberOfSampledKeys());
    if (USkeleton* Skeleton = Sequence->GetSkeleton())
    {
        Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
        Image->SetNumberField(TEXT("skeleton_bone_count"), Skeleton->GetReferenceSkeleton().GetNum());
    }

    FString MeshResolution;
    USkeletalMesh* PreviewMesh = CodexResolveAnimationThumbnailMesh(Sequence, MeshResolution);
    Image->SetStringField(TEXT("preview_mesh_resolution"), MeshResolution);
    if (IsValid(PreviewMesh))
    {
        Image->SetStringField(TEXT("preview_skeletal_mesh"), PreviewMesh->GetPathName());
        Image->SetNumberField(TEXT("preview_mesh_material_slot_count"), PreviewMesh->GetMaterials().Num());
    }

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderAnimationPreviewSceneImage(Sequence, PreviewMesh, ClampedTime, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = Sequence->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Sequence->GetPathName();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), ClampedTime).Replace(TEXT("."), TEXT("_"));
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_animation_preview_scene_") + SampleName + TEXT("_") + SafeTime) + TEXT(".png"));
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
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderAnimationEditorThumbnail(UAnimSequence* Sequence, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(Sequence) ? Sequence->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("animation_editor_thumbnail_render"), AssetPathText, TEXT("ue_thumbnail_mid_pose"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail + UAnimSequenceThumbnailRenderer + FAnimationSequenceThumbnailScene"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor animation thumbnail renderer using a real preview skeletal mesh component posed at the animation midpoint"));
    Image->SetBoolField(TEXT("is_interactive_animation_editor_viewport"), false);
    Image->SetStringField(TEXT("sample_policy"), TEXT("UE animation thumbnail renderer poses UAnimSequenceBase at PlayLength / 2"));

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

    const float PlayLength = Sequence->GetPlayLength();
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("sample_time_seconds"), PlayLength * 0.5f);
    Image->SetNumberField(TEXT("sampled_key_count"), Sequence->GetNumberOfSampledKeys());
    if (USkeleton* Skeleton = Sequence->GetSkeleton())
    {
        Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
        Image->SetNumberField(TEXT("skeleton_bone_count"), Skeleton->GetReferenceSkeleton().GetNum());
    }

    FString MeshResolution;
    USkeletalMesh* ThumbnailMesh = CodexResolveAnimationThumbnailMesh(Sequence, MeshResolution);
    Image->SetStringField(TEXT("thumbnail_mesh_resolution"), MeshResolution);
    if (IsValid(ThumbnailMesh))
    {
        Image->SetStringField(TEXT("thumbnail_skeletal_mesh"), ThumbnailMesh->GetPathName());
        Image->SetNumberField(TEXT("thumbnail_mesh_material_slot_count"), ThumbnailMesh->GetMaterials().Num());
    }

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderThumbnailImage(Sequence, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = Sequence->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Sequence->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_animation_editor_thumbnail")) + TEXT(".png"));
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
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

} // namespace CodexAssetAutomation::BPLibraryPrivate
