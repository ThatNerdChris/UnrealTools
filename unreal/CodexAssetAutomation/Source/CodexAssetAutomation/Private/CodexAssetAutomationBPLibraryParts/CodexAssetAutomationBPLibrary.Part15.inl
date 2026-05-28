            ++PrimitiveComponentCount;
        }
    }
    if (!Bounds.IsValid)
    {
        Bounds = FBox(FVector(-230.0, -120.0, 0.0), FVector(185.0, 120.0, 170.0));
    }

    const FVector Center = Bounds.GetCenter();
    const FVector Extent = Bounds.GetExtent();
    const double Radius = FMath::Max(60.0, FMath::Max3(Extent.X, Extent.Y, Extent.Z));
    TArray<UPrimitiveComponent*> CapturePrimitiveComponents = PrimitiveComponents;
    UStaticMeshComponent* FloorComponent = nullptr;
    if (UStaticMesh* FloorMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
    {
        FloorComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (FloorComponent)
        {
            FloorComponent->SetStaticMesh(FloorMesh);
            FloorComponent->SetMobility(EComponentMobility::Movable);
            FloorComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            FloorComponent->SetVisibility(true, true);
            FloorComponent->SetHiddenInGame(false);
            const double FloorScale = FMath::Max(5.5, Radius * 0.034);
            const FVector FloorLocation(Center.X - Radius * 0.14, Center.Y, Bounds.Min.Z - 1.5);
            PreviewScene->AddComponent(FloorComponent, FTransform(FRotator::ZeroRotator, FloorLocation, FVector(FloorScale, FloorScale, 1.0)));
            FloorComponent->MarkRenderStateDirty();
            CapturePrimitiveComponents.Add(FloorComponent);
            Image->SetBoolField(TEXT("neutral_floor_added"), true);
        }
    }
    UStaticMeshComponent* BackdropComponent = nullptr;
    if (UStaticMesh* BackdropMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
    {
        BackdropComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (BackdropComponent)
        {
            BackdropComponent->SetStaticMesh(BackdropMesh);
            BackdropComponent->SetMobility(EComponentMobility::Movable);
            BackdropComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BackdropComponent->SetVisibility(true, true);
            BackdropComponent->SetHiddenInGame(false);
            const double BackdropWidthScale = FMath::Max(3.2, Radius * 0.026);
            const double BackdropHeightScale = FMath::Max(1.9, Radius * 0.017);
            const FVector BackdropLocation(Center.X - Radius * 1.90, Center.Y + Radius * 0.34, Bounds.Min.Z + Radius * 0.92);
            PreviewScene->AddComponent(
                BackdropComponent,
                FTransform(FRotator::ZeroRotator, BackdropLocation, FVector(0.035, BackdropWidthScale, BackdropHeightScale)));
            BackdropComponent->MarkRenderStateDirty();
            CapturePrimitiveComponents.Add(BackdropComponent);
            Image->SetBoolField(TEXT("neutral_backdrop_added"), true);
        }
    }

    const FVector CameraTarget = Center + FVector(-Radius * 0.06, -Radius * 0.02, Radius * 0.10);
    const FVector CameraLocation = CameraTarget + FVector(Radius * 3.10, -Radius * 2.45, Radius * 1.36);
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(CameraTarget - CameraLocation).Rotator();

    UPointLightComponent* FillLight = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (FillLight)
    {
        FillLight->SetWorldLocation(CameraLocation + FVector(0.0, 0.0, Radius * 0.72));
        FillLight->Intensity = 76000.0f;
        FillLight->AttenuationRadius = Radius * 14.0f;
        FillLight->LightColor = FColor(255, 255, 255);
        PreviewScene->AddComponent(FillLight, FTransform(CameraRotation, CameraLocation));
    }
    UPointLightComponent* RimLight = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (RimLight)
    {
        const FVector RimLocation = Center + FVector(-Radius * 1.8, Radius * 2.2, Radius * 2.1);
        RimLight->SetWorldLocation(RimLocation);
        RimLight->Intensity = 42000.0f;
        RimLight->AttenuationRadius = Radius * 9.0f;
        RimLight->LightColor = FColor(210, 230, 255);
        PreviewScene->AddComponent(RimLight, FTransform(FRotator::ZeroRotator, RimLocation));
    }

    USceneCaptureComponent2D* CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!CaptureComponent)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient scene capture component for Actor Blueprint preview"));
    }
    CaptureComponent->TextureTarget = RenderTargetTexture;
    CaptureComponent->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
    CaptureComponent->FOVAngle = 42.0f;
    CaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
    CaptureComponent->OrthoWidth = static_cast<float>(Radius * 4.10);
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(CapturePrimitiveComponents.Num());
    for (UPrimitiveComponent* PrimitiveComponent : CapturePrimitiveComponents)
    {
        if (IsValid(PrimitiveComponent))
        {
            CaptureComponent->ShowOnlyComponents.Add(PrimitiveComponent);
        }
    }
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetStaticMeshes(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    CaptureComponent->bCaptureEveryFrame = false;
    CaptureComponent->bCaptureOnMovement = false;
    PreviewScene->AddComponent(CaptureComponent, FTransform(CameraRotation, CameraLocation));
    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(0.0f, FrameDelta), GMaxRHIFeatureLevel);
    Canvas.Clear(PreviewBackgroundColor);
    Canvas.Flush_GameThread();
    CaptureComponent->CaptureScene();
    FlushRenderingCommands();

    TArray<FColor> SurfacePixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize));
    if (!RenderTargetResource->ReadPixels(SurfacePixels, FReadSurfaceDataFlags(), ReadRect) || SurfacePixels.Num() != static_cast<int32>(PreviewSize * PreviewSize))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint scene capture did not return readable pixels"));
    }

    FImage Raster(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        OutputPixels[Index] = SurfacePixels[Index];
    }

    const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
    const FCodexImageMagentaStats MagentaStats = CodexMeasureImageMagentaStats(Raster, 24.0);
    CodexWriteImageColorStats(Image, ColorStats);
    CodexWriteImageMagentaStats(Image, MagentaStats);
    const bool bRequiresMagentaVisual = AssetPathText.Contains(TEXT("CodexMagenta"), ESearchCase::IgnoreCase)
        || AssetPathText.Contains(TEXT("CodexVehicleShowcase"), ESearchCase::IgnoreCase);
    Image->SetBoolField(TEXT("requires_magenta_visual"), bRequiresMagentaVisual);
    Image->SetNumberField(TEXT("min_magenta_pixel_count"), 24.0);
    Image->SetNumberField(TEXT("synchronously_compiled_material_count"), SynchronouslyCompiledMaterialCount);

    const UPackage* Package = Blueprint->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Blueprint->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_actor_blueprint_lit_preview_scene")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(Error);
    }

    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), PreviewSize);
    Image->SetNumberField(TEXT("height"), PreviewSize);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("primitive_component_count"), PrimitiveComponentCount);
    Image->SetNumberField(TEXT("captured_primitive_component_count"), CapturePrimitiveComponents.Num());
    Image->SetNumberField(TEXT("skeletal_mesh_component_count"), MeshComponents.Num());
    Image->SetNumberField(TEXT("control_rig_component_count"), ControlRigComponents.Num());
    Image->SetNumberField(TEXT("niagara_component_count"), NiagaraComponents.Num());
    Image->SetNumberField(TEXT("sampled_drive_distance_cm"), 160.0);
    Image->SetNumberField(TEXT("sampled_steer_degrees"), 24.0);
    Image->SetNumberField(TEXT("frame_rate"), 24.0);
    Image->SetNumberField(TEXT("ortho_width"), CaptureComponent->OrthoWidth);
    Image->SetArrayField(TEXT("mesh_materials"), MeshMaterialReports);

    if (ColorStats.LumaStdDev < 0.85 || ColorStats.MaxLuma < 18.0)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview scene returned no useful visible detail"));
    }
    if (bRequiresMagentaVisual && MagentaStats.MagentaPixelCount < 24)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview did not contain enough magenta pixels to prove the expected paint/VFX rendered in the assembled asset"));
    }
    Image->SetNumberField(TEXT("max_magenta_bright_pixel_fraction_for_readable_showcase"), 0.58);
    if (bRequiresMagentaVisual && MagentaStats.MagentaBrightPixelFraction > 0.58)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview is dominated by overbright magenta pixels instead of a readable assembled vehicle showcase"));
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));

    RenderTargetTexture->RemoveFromRoot();
    return Image;
}

FString UCodexAssetAutomationBPLibrary::RenderWidgetPreviewImagesJson(UObject* Asset, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("widgets_ui"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    Images.Add(ObjectValue(CodexRenderWidgetPreviewImage(Asset, OutputDir, FIntPoint(1280, 720), TEXT("render_1280x720"))));
    Images.Add(ObjectValue(CodexRenderWidgetPreviewImage(Asset, OutputDir, FIntPoint(1920, 1080), TEXT("render_1920x1080"))));
    TSharedRef<FJsonObject> RuntimeNavigation = CodexRunWidgetRuntimeNavigationCheck(Asset, FIntPoint(1280, 720));
    TSharedRef<FJsonObject> GameplayViewportInput = CodexIsUnsafeWidgetPIEViewportProbeEnabled()
        ? CodexRunWidgetPIEViewportInputCheck(Asset, FIntPoint(1280, 720))
        : CodexBuildWidgetPIEViewportInputQuarantineReport(Asset, FIntPoint(1280, 720));
    TSharedRef<FJsonObject> AnimationState = CodexRunWidgetAnimationStateCheck(Asset, OutputDir, Images);

    int32 RenderedCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && Status == TEXT("rendered"))
        {
            ++RenderedCount;
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetObjectField(TEXT("runtime_navigation"), RuntimeNavigation);
    Object->SetObjectField(TEXT("gameplay_viewport_input"), GameplayViewportInput);
    Object->SetObjectField(TEXT("animation_state"), AnimationState);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    FString AnimationStateStatus;
    const bool bAnimationStateFailed = AnimationState->TryGetStringField(TEXT("status"), AnimationStateStatus)
        && AnimationStateStatus == TEXT("failed");
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() && !bAnimationStateFailed ? TEXT("rendered") : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderMaterialObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset);
    UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), MaterialFunction ? TEXT("material_functions") : (MaterialInterface && Cast<UMaterialInstance>(MaterialInterface) ? TEXT("material_instances") : TEXT("materials")));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    if (MaterialFunction)
    {
        Images.Add(ObjectValue(CodexRenderMaterialFunctionGraphSummary(MaterialFunction, OutputDir)));
    }
    else if (!MaterialInterface)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("material_graph_summary"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("editor_expressions"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is neither a UMaterialInterface nor a UMaterialFunctionInterface"));
        Images.Add(ObjectValue(Failure));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderMaterialGraphSummary(MaterialInterface, OutputDir)));
        Images.Add(ObjectValue(CodexRenderMaterialPreviewThumbnail(
            MaterialInterface,
            MaterialInterface,
            OutputDir,
            TEXT("asset_thumbnail_preview"),
            TEXT("_material_preview_thumbnail"))));
        Images.Add(ObjectValue(CodexRenderMaterialPreviewScene(MaterialInterface, OutputDir)));
        if (Cast<UMaterialInstance>(MaterialInterface))
        {
            Images.Add(ObjectValue(CodexRenderMaterialInstanceParameterSummary(MaterialInterface, OutputDir)));
            Images.Add(ObjectValue(CodexRenderMaterialInstanceParentPreviewComparison(MaterialInterface, OutputDir)));
        }
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderNiagaraObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("niagara_vfx"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    TSharedPtr<FJsonObject> ActualVisual;
    if (!NiagaraSystem)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("niagara_system_summary"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("emitters_renderers_spawn"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a UNiagaraSystem"));
        Images.Add(ObjectValue(Failure));
        ActualVisual = MakeShared<FJsonObject>();
        ActualVisual->SetStringField(TEXT("visual_kind"), TEXT("niagara_actual_visual"));
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), TEXT("Asset is not a UNiagaraSystem"));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderNiagaraSystemSummary(NiagaraSystem, OutputDir)));
        ActualVisual = CodexRenderNiagaraActualVisualFrames(NiagaraSystem, OutputDir, Images);
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    bool bActualVisualChecked = false;
    if (ActualVisual.IsValid())
    {
        FString ActualStatus;
        bActualVisualChecked = ActualVisual->TryGetStringField(TEXT("status"), ActualStatus) && ActualStatus == TEXT("checked");
        Object->SetObjectField(TEXT("actual_visual"), ActualVisual.ToSharedRef());
        if (!bActualVisualChecked)
        {
            Failures.Add(ObjectValue(ActualVisual.ToSharedRef()));
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(
        TEXT("status"),
        bActualVisualChecked && RenderedCount == Images.Num()
            ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered"))
            : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderAnimationObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UAnimSequence* Sequence = Cast<UAnimSequence>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("animations"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail + UAnimSequenceThumbnailRenderer + FThumbnailPreviewScene animation frame renderer"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    if (!Sequence)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("animation_editor_thumbnail_render"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("ue_thumbnail_mid_pose"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a UAnimSequence"));
        Images.Add(ObjectValue(Failure));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderAnimationEditorThumbnail(Sequence, OutputDir)));
        const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
        TArray<double> SampleTimes;
        TArray<FString> SampleNames;
        SampleTimes.Add(0.0);
        SampleNames.Add(TEXT("start"));
        if (PlayLength > 0.0)
        {
            SampleTimes.Add(PlayLength * 0.5);
            SampleNames.Add(TEXT("mid"));
            SampleTimes.Add(PlayLength);
            SampleNames.Add(TEXT("end"));
        }

        for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
        {
            Images.Add(ObjectValue(CodexRenderAnimationPreviewSceneFrame(
                Sequence,
                OutputDir,
                SampleIndex,
                SampleTimes[SampleIndex],
                SampleNames.IsValidIndex(SampleIndex) ? SampleNames[SampleIndex] : FString::Printf(TEXT("sample_%d"), SampleIndex))));
        }
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderAudioObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    USoundWave* SoundWave = Cast<USoundWave>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("audio"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("UAudioComponent playback probe + imported PCM waveform raster"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    TSharedPtr<FJsonObject> PlaybackProbe;
    if (!SoundWave)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("sound_live_playback_probe"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("live_editor_audio_component"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a USoundWave"));
        Images.Add(ObjectValue(Failure));

        PlaybackProbe = MakeShared<FJsonObject>();
        PlaybackProbe->SetStringField(TEXT("status"), TEXT("failed"));
        PlaybackProbe->SetStringField(TEXT("reason"), TEXT("Asset is not a USoundWave"));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderSoundLivePlaybackProbeImage(SoundWave, OutputDir, PlaybackProbe)));
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    if (PlaybackProbe.IsValid())
    {
        Object->SetObjectField(TEXT("playback_probe"), PlaybackProbe.ToSharedRef());
    }
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderActorBlueprintObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("actor_blueprints"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    Images.Add(ObjectValue(CodexRenderActorBlueprintPreviewImage(Asset, OutputDir)));

    int32 RenderedCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && Status == TEXT("rendered"))
        {
            ++RenderedCount;
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? TEXT("rendered") : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

bool UCodexAssetAutomationBPLibrary::RunLiveEditorAuthoringRequest(const FString& RequestPath, const FString& ReportPath)
{
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("schemaVersion"), TEXT("1.0.0"));
    Report->SetStringField(TEXT("tool"), TEXT("CodexAssetAutomation"));
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("request_path"), RequestPath);
    Report->SetStringField(TEXT("status"), TEXT("completed"));

    TArray<TSharedPtr<FJsonValue>> Operations;
    TArray<TSharedPtr<FJsonValue>> Issues;

    if (IsRunningCommandlet() || GEditor == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(
            Issues,
            TEXT("error"),
            TEXT("authoring.editor_runtime_required"),
            TEXT("Live editor authoring requires UnrealEditor.exe editor runtime, not commandlet runtime."));
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    TSharedPtr<FJsonObject> Request;
    FString Error;
    if (!CodexReadJsonFile(RequestPath, Request, Error))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.request_read_failed"), Error);
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* RequestedOperations = nullptr;
    if (!Request->TryGetArrayField(TEXT("operations"), RequestedOperations) || RequestedOperations == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.operations_missing"), TEXT("Request is missing an operations array."));
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);

    bool bSuccess = true;
    for (const TSharedPtr<FJsonValue>& OperationValue : *RequestedOperations)
    {
        const TSharedPtr<FJsonObject> Operation = OperationValue.IsValid() && OperationValue->Type == EJson::Object
            ? OperationValue->AsObject()
            : nullptr;
        if (!Operation.IsValid())
        {
            bSuccess = false;
            CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.operation_invalid"), TEXT("Operation entry is not an object."));
            break;
        }

        FString OperationName;
        Operation->TryGetStringField(TEXT("operation"), OperationName);
        FString FailureReason;
        UObject* AuthoredAsset = nullptr;
        if (OperationName == TEXT("create_material"))
        {
            AuthoredAsset = CodexAuthorMaterialAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_material_function"))
        {
            AuthoredAsset = CodexAuthorMaterialFunctionAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_material_instance"))
        {
            AuthoredAsset = CodexAuthorMaterialInstanceAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_niagara_system"))
        {
            AuthoredAsset = CodexAuthorNiagaraSystemAsset(Operation, FailureReason);
        }
        else
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.unsupported_operation"),
                FString::Printf(TEXT("Unsupported live editor operation: %s"), *OperationName),
                OperationName);
            break;
        }

        if (!IsValid(AuthoredAsset))
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.asset_create_failed"),
                FailureReason.IsEmpty() ? TEXT("Asset authoring failed without a detailed reason.") : FailureReason,
                OperationName);
            break;
        }

        const bool bSaved = CodexSaveAuthoredAssetPackage(AuthoredAsset);
        CodexAddAuthoredOperationRecord(Operations, OperationName, AuthoredAsset, bSaved);
        if (!bSaved)
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.save_failed"),
                FString::Printf(TEXT("Failed to save authored asset package: %s"), *AuthoredAsset->GetPathName()),
                OperationName);
            break;
        }
    }

    if (!bSuccess)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
    }
    Report->SetArrayField(TEXT("operations"), Operations);
    Report->SetArrayField(TEXT("issues"), Issues);
    CodexWriteJsonFile(ReportPath, Report);
    return bSuccess;
}
