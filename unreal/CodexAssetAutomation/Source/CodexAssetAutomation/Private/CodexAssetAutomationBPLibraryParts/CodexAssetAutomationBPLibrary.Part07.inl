    Probe->SetStringField(TEXT("play_state_after_stop"), CodexAudioPlayStateToString(StateAfterStop));

    if ((bImmediateIsPlaying || bPostWaitIsPlaying) && bStoppedAfterStop)
    {
        Probe->SetStringField(TEXT("status"), TEXT("checked"));
        Probe->SetStringField(TEXT("coverage_note"), TEXT("This proves live editor runtime playback state transitions for the imported SoundWave through UAudioComponent. It does not capture audible output or judge subjective mix quality."));
    }
    else
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), TEXT("UAudioComponent did not report a playing state after Play followed by a stopped state after Stop"));
    }
    return Probe;
}

TSharedRef<FJsonObject> CodexRenderSoundLivePlaybackProbeImage(
    USoundWave* SoundWave,
    const FString& OutputDir,
    TSharedPtr<FJsonObject>& OutPlaybackProbe)
{
    const FString AssetPathText = IsValid(SoundWave) ? SoundWave->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("sound_live_playback_probe"), AssetPathText, TEXT("live_editor_audio_component"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("UAudioComponent playback probe + imported PCM waveform raster"));

    OutPlaybackProbe = CodexRunSoundWavePlaybackProbe(SoundWave);
    Image->SetObjectField(TEXT("playback_probe"), OutPlaybackProbe.ToSharedRef());

    FString ProbeStatus;
    if (!OutPlaybackProbe->TryGetStringField(TEXT("status"), ProbeStatus) || ProbeStatus != TEXT("checked"))
    {
        FString Reason;
        OutPlaybackProbe->TryGetStringField(TEXT("reason"), Reason);
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Reason.IsEmpty() ? TEXT("Live audio playback probe did not pass") : Reason);
        return Image;
    }
    if (!IsValid(SoundWave))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("SoundWave could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    TArray<uint8> RawPcmData;
    uint32 SampleRate = 0;
    uint16 NumChannels = 0;
    if (!SoundWave->GetImportedSoundWaveData(RawPcmData, SampleRate, NumChannels) || RawPcmData.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data for the playback probe raster"));
        return Image;
    }
    if (SampleRate == 0 || NumChannels == 0 || RawPcmData.Num() < static_cast<int32>(sizeof(int16)))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM metadata is invalid"));
        return Image;
    }

    const int32 TotalSamples = RawPcmData.Num() / static_cast<int32>(sizeof(int16));
    const int32 FrameCount = TotalSamples / static_cast<int32>(NumChannels);
    if (FrameCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM data contains no complete frames"));
        return Image;
    }

    const int16* Samples = reinterpret_cast<const int16*>(RawPcmData.GetData());
    int32 ClippedSampleCount = 0;
    int32 PeakAbsSample = 0;
    double SumSquares = 0.0;
    for (int32 SampleIndex = 0; SampleIndex < TotalSamples; ++SampleIndex)
    {
        const int32 Value = static_cast<int32>(Samples[SampleIndex]);
        const int32 AbsValue = FMath::Abs(Value);
        PeakAbsSample = FMath::Max(PeakAbsSample, AbsValue);
        if (AbsValue >= 32767)
        {
            ++ClippedSampleCount;
        }
        const double Normalized = static_cast<double>(Value) / 32768.0;
        SumSquares += Normalized * Normalized;
    }

    constexpr int32 Width = 1024;
    constexpr int32 HeaderHeight = 30;
    const int32 DrawnChannelCount = FMath::Clamp(static_cast<int32>(NumChannels), 1, 8);
    const int32 LaneHeight = 86;
    const int32 Height = HeaderHeight + DrawnChannelCount * LaneHeight;
    constexpr int32 MarginX = 20;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 243, 255);
    }

    CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(0, 0), FIntPoint(Width - 1, HeaderHeight - 1), FColor(42, 135, 83, 255));
    const FColor CenterColor(186, 188, 183, 255);
    const FColor WaveColor(32, 88, 146, 255);
    const FColor PeakColor(30, 130, 80, 255);
    for (int32 ChannelIndex = 0; ChannelIndex < DrawnChannelCount; ++ChannelIndex)
    {
        const int32 LaneTop = HeaderHeight + ChannelIndex * LaneHeight;
        const int32 CenterY = LaneTop + LaneHeight / 2;
        const int32 AmplitudePixels = FMath::Max(1, LaneHeight / 2 - 10);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, CenterY), FIntPoint(Width - MarginX - 1, CenterY), CenterColor, 1);

        for (int32 X = MarginX; X < Width - MarginX; ++X)
        {
            const double StartRatio = static_cast<double>(X - MarginX) / static_cast<double>(Width - MarginX * 2);
            const double EndRatio = static_cast<double>(X - MarginX + 1) / static_cast<double>(Width - MarginX * 2);
            const int32 StartFrame = FMath::Clamp(FMath::FloorToInt(StartRatio * FrameCount), 0, FrameCount - 1);
            const int32 EndFrame = FMath::Clamp(FMath::Max(StartFrame + 1, FMath::CeilToInt(EndRatio * FrameCount)), 1, FrameCount);
            int32 MinValue = 0;
            int32 MaxValue = 0;
            for (int32 FrameIndex = StartFrame; FrameIndex < EndFrame; ++FrameIndex)
            {
                const int32 SampleIndex = FrameIndex * static_cast<int32>(NumChannels) + ChannelIndex;
                if (SampleIndex >= TotalSamples)
                {
                    continue;
                }
                const int32 Value = static_cast<int32>(Samples[SampleIndex]);
                MinValue = FMath::Min(MinValue, Value);
                MaxValue = FMath::Max(MaxValue, Value);
            }

            const int32 Y0 = CenterY - FMath::RoundToInt((static_cast<double>(MaxValue) / 32768.0) * AmplitudePixels);
            const int32 Y1 = CenterY - FMath::RoundToInt((static_cast<double>(MinValue) / 32768.0) * AmplitudePixels);
            CodexDrawLine(Pixels, Width, Height, FIntPoint(X, Y0), FIntPoint(X, Y1), WaveColor, 1);
        }
        const int32 PeakY = CenterY - FMath::RoundToInt((static_cast<double>(PeakAbsSample) / 32768.0) * AmplitudePixels);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, PeakY), FIntPoint(Width - MarginX - 1, PeakY), PeakColor, 1);
    }

    FString PackageName = SoundWave->GetOutermost() ? SoundWave->GetOutermost()->GetName() : SoundWave->GetPathName();
    int32 ObjectDelimiterIndex = INDEX_NONE;
    if (PackageName.FindChar(TEXT('.'), ObjectDelimiterIndex))
    {
        PackageName = PackageName.Left(ObjectDelimiterIndex);
    }
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_live_audio_playback_probe")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    const double DurationSeconds = static_cast<double>(FrameCount) / static_cast<double>(SampleRate);
    const double PeakLevel = static_cast<double>(PeakAbsSample) / 32768.0;
    const double RmsLevel = FMath::Sqrt(SumSquares / static_cast<double>(TotalSamples));
    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_rate"), SampleRate);
    Image->SetNumberField(TEXT("num_channels"), NumChannels);
    Image->SetNumberField(TEXT("drawn_channels"), DrawnChannelCount);
    Image->SetNumberField(TEXT("frame_count"), FrameCount);
    Image->SetNumberField(TEXT("duration_seconds"), DurationSeconds);
    Image->SetNumberField(TEXT("raw_pcm_bytes"), RawPcmData.Num());
    Image->SetNumberField(TEXT("peak_abs_sample"), PeakAbsSample);
    Image->SetNumberField(TEXT("peak_level"), PeakLevel);
    Image->SetNumberField(TEXT("rms_level"), RmsLevel);
    Image->SetNumberField(TEXT("clipped_sample_count"), ClippedSampleCount);
    Image->SetStringField(TEXT("source"), TEXT("Live UAudioComponent playback state plus USoundWave.GetImportedSoundWaveData imported PCM"));
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

bool CodexIsBlankPreviewImage(const FImageView& Image)
{
    const FCodexImageColorStats Stats = CodexMeasureImageColorStats(Image);
    return Stats.VisiblePixelCount < 16;
}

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

class FCodexAnimationPlaybackPreviewScene : public FThumbnailPreviewScene
{
public:
    FCodexAnimationPlaybackPreviewScene()
        : FThumbnailPreviewScene()
    {
        bForceAllUsedMipsResident = false;
        PreviewComponent = NewObject<USkeletalMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (IsValid(PreviewComponent))
        {
            PreviewComponent->SetMobility(EComponentMobility::Movable);
            PreviewComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            PreviewComponent->bSelectable = false;
            AddComponent(PreviewComponent, FTransform::Identity);
        }
    }

    bool SetAnimationAtTime(UAnimSequence* Sequence, USkeletalMesh* SkeletalMesh, const double TimeSeconds, FString& OutError)
    {
        if (!IsValid(PreviewComponent))
        {
            OutError = TEXT("Preview skeletal mesh component could not be created");
            return false;
        }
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

        CurrentSequence = Sequence;
        CurrentMesh = SkeletalMesh;
        const float ClampedTime = static_cast<float>(FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength())));

        PreviewComponent->SetSkeletalMesh(SkeletalMesh);
        PreviewComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        PreviewComponent->SetAnimation(Sequence);
        PreviewComponent->Play(false);
        PreviewComponent->Stop();
        PreviewComponent->SetPosition(ClampedTime, false);
        if (UAnimSingleNodeInstance* SingleNodeInstance = PreviewComponent->GetSingleNodeInstance())
        {
            SingleNodeInstance->UpdateMontageWeightForTimeSkip(ClampedTime);
        }
        PreviewComponent->RefreshBoneTransforms(nullptr);
        PreviewComponent->TickComponent(0.0f, LEVELTICK_All, nullptr);

        PreviewComponent->SetWorldLocation(FVector::ZeroVector, false, nullptr, ETeleportType::TeleportPhysics);
        PreviewComponent->UpdateBounds();
        const float BoundsZOffset = GetBoundsZOffset(PreviewComponent->Bounds);
        PreviewComponent->SetWorldLocation(-PreviewComponent->Bounds.Origin + FVector(0.0, 0.0, BoundsZOffset), false, nullptr, ETeleportType::TeleportPhysics);
        PreviewComponent->UpdateBounds();
        PreviewComponent->RecreateRenderState_Concurrent();
        return true;
    }

protected:
    virtual void GetViewMatrixParameters(const float InFOVDegrees, FVector& OutOrigin, float& OutOrbitPitch, float& OutOrbitYaw, float& OutOrbitZoom) const override
    {
        const FBoxSphereBounds Bounds = IsValid(PreviewComponent)
            ? PreviewComponent->Bounds
            : FBoxSphereBounds(FVector::ZeroVector, FVector(64.0, 64.0, 64.0), 64.0);
        const float HalfFOVRadians = FMath::DegreesToRadians<float>(InFOVDegrees) * 0.5f;
        const float HalfMeshSize = FMath::Max(1.0f, static_cast<float>(Bounds.SphereRadius));
        const float BoundsZOffset = GetBoundsZOffset(Bounds);
        const float TargetDistance = HalfMeshSize / FMath::Tan(HalfFOVRadians);

        USceneThumbnailInfo* ThumbnailInfo = nullptr;
        if (IsValid(CurrentMesh))
        {
            ThumbnailInfo = Cast<USceneThumbnailInfo>(CurrentMesh->GetThumbnailInfo());
        }
        if (!ThumbnailInfo)
        {
            ThumbnailInfo = USceneThumbnailInfo::StaticClass()->GetDefaultObject<USceneThumbnailInfo>();
        }

        OutOrigin = FVector(0.0, 0.0, -BoundsZOffset);
        OutOrbitPitch = ThumbnailInfo ? ThumbnailInfo->OrbitPitch : -11.25f;
        OutOrbitYaw = ThumbnailInfo ? ThumbnailInfo->OrbitYaw : -157.5f;
        OutOrbitZoom = TargetDistance + (ThumbnailInfo ? ThumbnailInfo->OrbitZoom : 0.0f);
    }

private:
    USkeletalMeshComponent* PreviewComponent = nullptr;
    UAnimSequence* CurrentSequence = nullptr;
    USkeletalMesh* CurrentMesh = nullptr;
};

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

struct FCodexMaterialObservationNode
{
    const UMaterialExpression* Expression = nullptr;
    int32 Index = INDEX_NONE;
    FVector2D EditorPosition = FVector2D::ZeroVector;
    FIntPoint Pixel = FIntPoint::ZeroValue;
    FColor Color = FColor::White;
};

struct FCodexMaterialObservationEdge
{
    int32 FromIndex = INDEX_NONE;
    int32 ToIndex = INDEX_NONE;
    FString RootInputName;
};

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
