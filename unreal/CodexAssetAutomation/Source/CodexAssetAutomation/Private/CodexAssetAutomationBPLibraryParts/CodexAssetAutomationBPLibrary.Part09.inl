        const double MaxExtent = FMath::Max3(FMath::Abs(Extent.X), FMath::Abs(Extent.Y), FMath::Abs(Extent.Z));
        const double XRatio = FMath::Clamp(FMath::Abs(Extent.X) / FMath::Max(MaxExtent, 1.0), 0.05, 1.0);
        const double ZRatio = FMath::Clamp(FMath::Abs(Extent.Z) / FMath::Max(MaxExtent, 1.0), 0.05, 1.0);
        const int32 BoxHalfWidth = FMath::RoundToInt(XRatio * 64.0);
        const int32 BoxHalfHeight = FMath::RoundToInt(ZRatio * 64.0);
        const FIntPoint BoxCenter(MarginX + 72, SummaryTop + 58);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(BoxCenter.X - BoxHalfWidth, BoxCenter.Y - BoxHalfHeight), FIntPoint(BoxCenter.X + BoxHalfWidth, BoxCenter.Y + BoxHalfHeight), StatelessColor, 3);
        CodexDrawPoint(Pixels, Width, Height, BoxCenter.X, BoxCenter.Y, StatefulColor, 4);
    }
    else
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX + 24, SummaryTop + 22), FIntPoint(MarginX + 120, SummaryTop + 118), WarningColor, 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX + 120, SummaryTop + 22), FIntPoint(MarginX + 24, SummaryTop + 118), WarningColor, 4);
    }

    const int32 MaterialSwatches = FMath::Min(Stats.MaterialPaths.Num(), 20);
    int32 SwatchIndex = 0;
    for (const FString& MaterialPath : Stats.MaterialPaths)
    {
        if (SwatchIndex >= MaterialSwatches)
        {
            break;
        }
        const int32 SwatchX = MarginX + 20 + SwatchIndex * 32;
        const int32 SwatchY = Height - 80;
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(SwatchX, SwatchY), FIntPoint(SwatchX + 22, SwatchY + 22), CodexStableObservationColor(MaterialPath));
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(SwatchX, SwatchY), FIntPoint(SwatchX + 22, SwatchY + 22), BorderColor, 1);
        ++SwatchIndex;
    }

    const UPackage* Package = NiagaraSystem->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_niagara_system_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    const bool bWarning = Stats.bZeroHandleInnerEmitterMismatch || Stats.FailedEmitterDataCount > 0 || !Stats.bFixedBoundsValid;
    Image->SetStringField(TEXT("status"), bWarning ? TEXT("rendered_with_warnings") : TEXT("rendered"));
    if (Stats.bZeroHandleInnerEmitterMismatch)
    {
        Image->SetStringField(TEXT("reason"), TEXT("UNiagaraSystem::GetEmitterHandles returned zero handles while inner emitter objects exist in this runtime"));
        Image->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
    }
    else if (Stats.FailedEmitterDataCount > 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("One or more Niagara emitter handles did not expose renderer/spawn data"));
    }
    else if (!Stats.bFixedBoundsValid)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Niagara fixed bounds are not valid or not enabled; emitter/render/spawn summary still rendered"));
    }

    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("emitter_count"), Stats.Emitters.Num());
    Image->SetNumberField(TEXT("enabled_emitter_count"), Stats.EnabledEmitterCount);
    Image->SetNumberField(TEXT("stateless_emitter_count"), Stats.StatelessEmitterCount);
    Image->SetNumberField(TEXT("stateful_emitter_count"), Stats.StatefulEmitterCount);
    Image->SetNumberField(TEXT("renderer_count"), Stats.RendererCount);
    Image->SetNumberField(TEXT("material_count"), Stats.MaterialPaths.Num());
    Image->SetNumberField(TEXT("spawn_parameter_count"), Stats.SpawnParameterCount);
    Image->SetNumberField(TEXT("aggregate_spawn_rate"), Stats.AggregateSpawnRate);
    Image->SetNumberField(TEXT("failed_emitter_data_count"), Stats.FailedEmitterDataCount);
    Image->SetNumberField(TEXT("inner_niagara_emitter_count"), Stats.InnerNiagaraEmitterCount);
    Image->SetNumberField(TEXT("inner_stateless_emitter_count"), Stats.InnerStatelessEmitterCount);
    Image->SetNumberField(TEXT("inner_renderer_count"), Stats.InnerRendererCount);
    Image->SetBoolField(TEXT("fixed_bounds_valid"), Stats.bFixedBoundsValid);
    Image->SetBoolField(TEXT("zero_handle_inner_emitter_mismatch"), Stats.bZeroHandleInnerEmitterMismatch);
    if (Stats.bFixedBoundsValid)
    {
        const FVector Center = Stats.FixedBounds.GetCenter();
        const FVector Extent = Stats.FixedBounds.GetExtent();
        Image->SetNumberField(TEXT("fixed_bounds_center_x"), Center.X);
        Image->SetNumberField(TEXT("fixed_bounds_center_y"), Center.Y);
        Image->SetNumberField(TEXT("fixed_bounds_center_z"), Center.Z);
        Image->SetNumberField(TEXT("fixed_bounds_extent_x"), Extent.X);
        Image->SetNumberField(TEXT("fixed_bounds_extent_y"), Extent.Y);
        Image->SetNumberField(TEXT("fixed_bounds_extent_z"), Extent.Z);
    }
    return Image;
}

TSharedRef<FJsonObject> CodexRenderNiagaraActualVisualFrames(
    UNiagaraSystem* NiagaraSystem,
    const FString& OutputDir,
    TArray<TSharedPtr<FJsonValue>>& Images)
{
    const FString AssetPathText = IsValid(NiagaraSystem) ? NiagaraSystem->GetPathName() : FString();
    TSharedRef<FJsonObject> ActualVisual = MakeShared<FJsonObject>();
    ActualVisual->SetStringField(TEXT("visual_kind"), TEXT("niagara_actual_visual"));
    ActualVisual->SetStringField(TEXT("asset"), AssetPathText);
    ActualVisual->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    ActualVisual->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
    ActualVisual->SetStringField(TEXT("source"), TEXT("Niagara editor-style preview scene capture with a transient real UNiagaraComponent driven to explicit 24fps sample times and captured through UE scene capture"));
    ActualVisual->SetBoolField(TEXT("direct_preview_scene_render"), true);
    ActualVisual->SetBoolField(TEXT("direct_editor_world_scene_capture_render"), false);
    ActualVisual->SetBoolField(TEXT("uses_real_niagara_component"), true);
    ActualVisual->SetBoolField(TEXT("uses_scene_capture_component"), true);
    ActualVisual->SetBoolField(TEXT("uses_scene_view_family"), false);
    ActualVisual->SetNumberField(TEXT("frame_rate"), 24.0);
    ActualVisual->SetNumberField(TEXT("required_frame_count"), 3.0);
    ActualVisual->SetNumberField(TEXT("required_motion_pair_count"), 1.0);
    ActualVisual->SetNumberField(TEXT("rendered_frame_count"), 0.0);
    ActualVisual->SetNumberField(TEXT("useful_frame_count"), 0.0);
    ActualVisual->SetNumberField(TEXT("motion_pair_count"), 0.0);

    auto Fail = [&ActualVisual, &Images, &AssetPathText](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), Reason);
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("niagara_lit_preview_scene_frame"), AssetPathText, TEXT("actual_visual_failed"));
        Failure->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
        Failure->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), Reason);
        Failure->SetBoolField(TEXT("uses_real_niagara_component"), true);
        Failure->SetBoolField(TEXT("uses_scene_capture_component"), true);
        Failure->SetBoolField(TEXT("uses_scene_view_family"), false);
        Images.Add(ObjectValue(Failure));
        return ActualVisual;
    };

    if (!IsValid(NiagaraSystem))
    {
        return Fail(TEXT("Asset is not a UNiagaraSystem"));
    }
    if (OutputDir.IsEmpty())
    {
        return Fail(TEXT("No observation_output_dir was provided"));
    }
    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Direct Niagara frame rendering requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        return Fail(TEXT("UE editor preview-scene rendering is not available in this runtime"));
    }
    if (!GIsRHIInitialized)
    {
        return Fail(TEXT("RHI is not initialized for Niagara preview-scene rendering"));
    }

    constexpr uint32 PreviewSize = 768;
    constexpr double FrameRate = 24.0;
    constexpr double FrameDelta = 1.0 / FrameRate;
    constexpr double FirstSampleTime = 0.25;
    constexpr double BrightLumaThreshold = 24.0;
    constexpr int64 MinimumBrightPixels = 24;
    constexpr double MinimumFrameLumaStdDev = 0.75;
    constexpr double MinimumFrameMaxLuma = 30.0;
    constexpr double ChangedLumaThreshold = 6.0;
    constexpr double MinimumChangedPixelFraction = 0.00005;
    constexpr double MinimumMeanAbsLumaDelta = 0.01;
    constexpr int64 MinimumMagentaPixels = 24;
    constexpr double MinimumMagentaBrightPixelFraction = 0.25;

    bool bRequiresMagentaVisual = AssetPathText.Contains(TEXT("Magenta"), ESearchCase::IgnoreCase);
    if (UPackage* NiagaraPackage = NiagaraSystem->GetOutermost())
    {
        const FString NiagaraStyle = NiagaraPackage->GetMetaData().GetValue(NiagaraSystem, TEXT("CodexNiagaraStyle"));
        bRequiresMagentaVisual = bRequiresMagentaVisual || NiagaraStyle.Contains(TEXT("magenta"), ESearchCase::IgnoreCase);
        ActualVisual->SetStringField(TEXT("niagara_style"), NiagaraStyle);
    }
    ActualVisual->SetBoolField(TEXT("requires_magenta_visual"), bRequiresMagentaVisual);
    ActualVisual->SetNumberField(TEXT("min_magenta_pixel_count"), static_cast<double>(MinimumMagentaPixels));
    ActualVisual->SetNumberField(TEXT("min_magenta_bright_pixel_fraction"), MinimumMagentaBrightPixelFraction);

    const FName RenderTargetName = MakeUniqueObjectName(GetTransientPackage(), UTextureRenderTarget2D::StaticClass(), TEXT("CodexNiagaraActualVisualRT"));
    UTextureRenderTarget2D* RenderTargetTexture = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), RenderTargetName, RF_Transient);
    if (!RenderTargetTexture)
    {
        return Fail(TEXT("Failed to create transient Niagara actual-visual render target"));
    }

    RenderTargetTexture->ClearColor = FLinearColor::Black;
    RenderTargetTexture->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8_SRGB;
    RenderTargetTexture->TargetGamma = GEngine ? GEngine->GetDisplayGamma() : 2.2f;
    RenderTargetTexture->InitAutoFormat(PreviewSize, PreviewSize);
    RenderTargetTexture->UpdateResourceImmediate(true);
    RenderTargetTexture->AddToRoot();

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Niagara actual-visual render target resource was unavailable"));
    }

    TArray<UMaterialInterface*> NiagaraVisualMaterials;
    TSet<FString> NiagaraVisualMaterialPaths;
    auto AddNiagaraVisualMaterials = [&NiagaraVisualMaterials, &NiagaraVisualMaterialPaths](const UNiagaraRendererProperties* Renderer) -> void
    {
        if (!IsValid(Renderer))
        {
            return;
        }

        TArray<UMaterialInterface*> UsedMaterials;
        Renderer->GetUsedMaterials(nullptr, UsedMaterials);
        for (UMaterialInterface* Material : UsedMaterials)
        {
            if (!IsValid(Material))
            {
                continue;
            }

            const FString MaterialPath = Material->GetPathName();
            if (!NiagaraVisualMaterialPaths.Contains(MaterialPath))
            {
                NiagaraVisualMaterialPaths.Add(MaterialPath);
                NiagaraVisualMaterials.Add(Material);
            }
        }
    };

    for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
    {
        if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
        {
            if (const UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter())
            {
                for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
                {
                    AddNiagaraVisualMaterials(Renderer);
                }
            }
            continue;
        }

        if (FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData())
        {
            for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
            {
                AddNiagaraVisualMaterials(Renderer);
            }
        }
    }

    TArray<TSharedPtr<FJsonValue>> NiagaraVisualMaterialObjects;
    int32 SynchronouslyCompiledMaterialCount = 0;
    for (UMaterialInterface* MaterialInterface : NiagaraVisualMaterials)
    {
        if (!IsValid(MaterialInterface))
        {
            continue;
        }

        TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
        MaterialObject->SetStringField(TEXT("path"), MaterialInterface->GetPathName());
        MaterialObject->SetStringField(TEXT("class"), MaterialInterface->GetClass()->GetName());
        if (UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
        {
            BaseMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
            MaterialObject->SetBoolField(TEXT("base_material_valid"), true);
            MaterialObject->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
            MaterialObject->SetBoolField(TEXT("usage_niagara_mesh_particles"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles));
            MaterialObject->SetBoolField(TEXT("usage_niagara_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites));
            ++SynchronouslyCompiledMaterialCount;
        }
        else
        {
            MaterialObject->SetBoolField(TEXT("base_material_valid"), false);
        }
        NiagaraVisualMaterialObjects.Add(ObjectValue(MaterialObject));
    }
    ActualVisual->SetNumberField(TEXT("renderer_material_precompile_count"), SynchronouslyCompiledMaterialCount);
    ActualVisual->SetArrayField(TEXT("renderer_materials_precompiled"), NiagaraVisualMaterialObjects);

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();
    NiagaraSystem->RequestCompile(false);
    NiagaraSystem->WaitForCompilationComplete();

    FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Disabled);

    const FVector EditorWorldOrigin = FVector::ZeroVector;
    TSharedPtr<FAdvancedPreviewScene> AdvancedPreviewScene = MakeShareable(new FAdvancedPreviewScene(FPreviewScene::ConstructionValues()));
    if (!AdvancedPreviewScene)
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create Niagara actual-visual advanced preview scene"));
    }
    AdvancedPreviewScene->SetFloorVisibility(false);

    UNiagaraComponent* PreviewComponent = NewObject<UNiagaraComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(PreviewComponent))
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient UNiagaraComponent for Niagara actual-visual preview-scene capture"));
    }
    PreviewComponent->CastShadow = true;
    PreviewComponent->bCastDynamicShadow = true;
    PreviewComponent->SetAllowScalability(false);
    PreviewComponent->SetAsset(NiagaraSystem);
    PreviewComponent->SetForceSolo(true);
    PreviewComponent->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
    PreviewComponent->SetSeekDelta(static_cast<float>(FrameDelta));
    PreviewComponent->SetLockDesiredAgeDeltaTimeToSeekDelta(true);
    PreviewComponent->SetCanRenderWhileSeeking(true);
    PreviewComponent->SetMaxSimTime(0.0f);
    PreviewComponent->SetRenderingEnabled(true);
    PreviewComponent->SetVisibility(true, true);
    PreviewComponent->SetHiddenInGame(false);
    PreviewComponent->SetGpuComputeDebug(true);
    PreviewComponent->SetRelativeLocation(EditorWorldOrigin);
    PreviewComponent->Activate(true);
    AdvancedPreviewScene->AddComponent(PreviewComponent, PreviewComponent->GetRelativeTransform());

    UPointLightComponent* KeyLightComponent = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (IsValid(KeyLightComponent))
    {
        KeyLightComponent->SetWorldLocation(EditorWorldOrigin + FVector(-220.0, -180.0, 260.0));
        KeyLightComponent->Intensity = 250000.0f;
        KeyLightComponent->AttenuationRadius = 2000.0f;
        AdvancedPreviewScene->AddComponent(KeyLightComponent, KeyLightComponent->GetComponentTransform());
    }

    UWorld* World = PreviewComponent->GetWorld();
    if (!World)
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Niagara actual-visual preview scene did not provide a renderable world"));
    }

    ActualVisual->SetStringField(TEXT("component_initialize_system_call"), TEXT("not_called_epic_baker_pattern"));
    ActualVisual->SetBoolField(TEXT("component_registered_after_init"), PreviewComponent->IsRegistered());
    ActualVisual->SetBoolField(TEXT("component_active_after_init"), PreviewComponent->IsActive());
    ActualVisual->SetBoolField(TEXT("component_render_state_created_after_init"), PreviewComponent->IsRenderStateCreated());

    USceneCaptureComponent2D* CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(CaptureComponent))
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            PreviewComponent->SetGpuComputeDebug(false);
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient USceneCaptureComponent2D for Niagara preview-scene rendering"));
    }

    CaptureComponent->RegisterComponentWithWorld(World);
    CaptureComponent->SetComponentTickEnabled(false);
    CaptureComponent->SetVisibility(true);
    CaptureComponent->bCaptureEveryFrame = false;
    CaptureComponent->bCaptureOnMovement = false;
    CaptureComponent->bAlwaysPersistRenderingState = true;
    CaptureComponent->TextureTarget = RenderTargetTexture;
    CaptureComponent->CaptureSource = SCS_FinalColorLDR;
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(1);
    CaptureComponent->ShowOnlyComponents.Add(PreviewComponent);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ShowFlags.SetStaticMeshes(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;

    auto ReadCaptureRaster = [&RenderTargetTexture, &RenderTargetResource, PreviewSize](FImage& OutRaster, FString& OutError) -> bool
    {
        if (RenderTargetTexture && RenderTargetTexture->GetFormat() == PF_FloatRGBA)
        {
            TArray<FFloat16Color> FloatPixels;
            if (RenderTargetResource->ReadFloat16Pixels(FloatPixels) && FloatPixels.Num() == static_cast<int32>(PreviewSize * PreviewSize))
            {
                OutRaster = FImage(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
                TArrayView64<FColor> OutputPixels = OutRaster.AsBGRA8();
                for (int32 PixelIndex = 0; PixelIndex < FloatPixels.Num(); ++PixelIndex)
                {
                    OutputPixels[PixelIndex] = FloatPixels[PixelIndex].GetFloats().ToFColor(true);
                }
                return true;
            }
        }

        TArray<FColor> SurfacePixels;
        const FIntRect ReadRect(0, 0, static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize));
        if (RenderTargetResource->ReadPixels(SurfacePixels, FReadSurfaceDataFlags(), ReadRect) && SurfacePixels.Num() == static_cast<int32>(PreviewSize * PreviewSize))
        {
            OutRaster = FImage(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
            TArrayView64<FColor> OutputPixels = OutRaster.AsBGRA8();
            for (int32 PixelIndex = 0; PixelIndex < SurfacePixels.Num(); ++PixelIndex)
            {
                OutputPixels[PixelIndex] = SurfacePixels[PixelIndex];
            }
            return true;
        }

        OutError = FString::Printf(TEXT("Scene capture did not return a readable %ux%u pixel buffer"), PreviewSize, PreviewSize);
        return false;
    };

    ON_SCOPE_EXIT
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        CaptureComponent->TextureTarget = nullptr;
        RenderTargetTexture->RemoveFromRoot();
        if (CaptureComponent->IsRegistered())
        {
            CaptureComponent->UnregisterComponent();
        }
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            PreviewComponent->SetGpuComputeDebug(false);
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
    };

    auto RenderSceneCaptureDiagnosticMesh = [&]() -> void
    {
        TSharedRef<FJsonObject> DiagnosticImage = CodexBuildImageRecord(TEXT("niagara_scene_capture_diagnostic_mesh_frame"), AssetPathText, TEXT("scene_capture_static_mesh_control"));
        DiagnosticImage->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
        DiagnosticImage->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + UStaticMeshComponent + USceneCaptureComponent2D"));
        DiagnosticImage->SetStringField(TEXT("source"), TEXT("Non-gating static-mesh control render through the same preview-scene scene capture used for Niagara actual visual checks"));
        DiagnosticImage->SetBoolField(TEXT("diagnostic_only"), true);
        DiagnosticImage->SetBoolField(TEXT("satisfies_niagara_actual_visual_gate"), false);
        DiagnosticImage->SetBoolField(TEXT("uses_scene_capture_component"), true);
        DiagnosticImage->SetBoolField(TEXT("uses_real_niagara_component"), false);

        auto FinishDiagnostic = [&ActualVisual, &Images, &DiagnosticImage](const FString& Status, const FString& Reason = FString()) -> void
        {
            DiagnosticImage->SetStringField(TEXT("status"), Status);
            if (!Reason.IsEmpty())
            {
                DiagnosticImage->SetStringField(TEXT("reason"), Reason);
            }
            ActualVisual->SetStringField(TEXT("scene_capture_static_mesh_diagnostic_status"), Status);
            if (!Reason.IsEmpty())
            {
                ActualVisual->SetStringField(TEXT("scene_capture_static_mesh_diagnostic_reason"), Reason);
            }
            Images.Add(ObjectValue(DiagnosticImage));
        };

        UStaticMesh* DiagnosticMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        if (!IsValid(DiagnosticMesh))
        {
            FinishDiagnostic(TEXT("failed"), TEXT("Static-mesh control could not load /Engine/BasicShapes/Sphere.Sphere"));
            return;
        }

        UStaticMeshComponent* DiagnosticComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (!IsValid(DiagnosticComponent))
        {
            FinishDiagnostic(TEXT("failed"), TEXT("Static-mesh control could not create UStaticMeshComponent"));
            return;
        }

        DiagnosticComponent->SetStaticMesh(DiagnosticMesh);
        DiagnosticComponent->SetMobility(EComponentMobility::Movable);
        DiagnosticComponent->SetRelativeScale3D(FVector(1.25, 1.25, 1.25));
        if (UMaterialInterface* DiagnosticMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
        {
            DiagnosticComponent->SetMaterial(0, DiagnosticMaterial);
            DiagnosticImage->SetStringField(TEXT("diagnostic_material"), DiagnosticMaterial->GetPathName());
        }
        DiagnosticImage->SetStringField(TEXT("diagnostic_mesh"), DiagnosticMesh->GetPathName());

        DiagnosticComponent->SetWorldLocation(EditorWorldOrigin);
        AdvancedPreviewScene->AddComponent(DiagnosticComponent, DiagnosticComponent->GetComponentTransform());
        CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        CaptureComponent->ShowOnlyComponents.Empty(1);
        CaptureComponent->ShowOnlyComponents.Add(DiagnosticComponent);
        CaptureComponent->ShowFlags.SetStaticMeshes(true);
        CaptureComponent->ShowFlags.SetMaterials(true);
        CaptureComponent->ShowFlags.SetLighting(true);
        const FVector DiagnosticViewCenter = EditorWorldOrigin;
        const FVector DiagnosticCameraLocation = EditorWorldOrigin + FVector(-360.0, -160.0, 120.0);
        const FRotator DiagnosticCameraRotation = FRotationMatrix::MakeFromX(DiagnosticViewCenter - DiagnosticCameraLocation).Rotator();
        CaptureComponent->SetWorldLocationAndRotation(DiagnosticCameraLocation, DiagnosticCameraRotation);
        CaptureComponent->OrthoWidth = 420.0f;

        FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(0.0f, 1.0f / 24.0f), GMaxRHIFeatureLevel);
        Canvas.Clear(FLinearColor::Black);
        Canvas.Flush_GameThread();
        CaptureComponent->CaptureScene();
        FlushRenderingCommands();

        FImage Raster;
        FString ReadError;
        if (!ReadCaptureRaster(Raster, ReadError))
        {
            if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
            {
                AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
                DiagnosticComponent->DestroyComponent();
            }
            CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
            CaptureComponent->ShowOnlyComponents.Empty();
            FinishDiagnostic(TEXT("failed"), ReadError.IsEmpty() ? TEXT("Static-mesh control scene capture did not return a readable 768x768 pixel buffer") : ReadError);
            return;
        }

        const UPackage* Package = NiagaraSystem->GetOutermost();
        const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
        const FString PngPath = FPaths::Combine(
            OutputDir,
            CodexSanitizeObservationFileName(PackageName + TEXT("_niagara_scene_capture_static_mesh_control")) + TEXT(".png"));
        int64 Bytes = 0;
        FString Error;
        if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
        {
            if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
            {
                AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
                DiagnosticComponent->DestroyComponent();
            }
            CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
            CaptureComponent->ShowOnlyComponents.Empty();
            FinishDiagnostic(TEXT("failed"), Error);
            return;
        }

        const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
        const FCodexImageBrightStats BrightStats = CodexMeasureImageBrightStats(Raster, BrightLumaThreshold);
        const bool bVisibleDiagnostic = BrightStats.BrightPixelCount >= MinimumBrightPixels && ColorStats.MaxLuma >= MinimumFrameMaxLuma;
        DiagnosticImage->SetStringField(TEXT("path"), PngPath);
        DiagnosticImage->SetNumberField(TEXT("width"), PreviewSize);
        DiagnosticImage->SetNumberField(TEXT("height"), PreviewSize);
        DiagnosticImage->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
        DiagnosticImage->SetNumberField(TEXT("bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        DiagnosticImage->SetNumberField(TEXT("bright_pixel_fraction"), BrightStats.BrightPixelFraction);
        DiagnosticImage->SetBoolField(TEXT("useful_frame"), bVisibleDiagnostic);
        CodexWriteImageColorStats(DiagnosticImage, ColorStats);
        ActualVisual->SetNumberField(TEXT("scene_capture_static_mesh_diagnostic_bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        ActualVisual->SetNumberField(TEXT("scene_capture_static_mesh_diagnostic_max_luma"), ColorStats.MaxLuma);
        ActualVisual->SetBoolField(TEXT("scene_capture_static_mesh_diagnostic_visible"), bVisibleDiagnostic);

        if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
        {
            AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
            DiagnosticComponent->DestroyComponent();
        }
        CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
        CaptureComponent->ShowOnlyComponents.Empty();
        FinishDiagnostic(bVisibleDiagnostic ? TEXT("rendered") : TEXT("failed"), bVisibleDiagnostic ? FString() : TEXT("Static-mesh control scene capture was readable but not visibly lit"));
    };

    RenderSceneCaptureDiagnosticMesh();
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(1);
    CaptureComponent->ShowOnlyComponents.Add(PreviewComponent);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);

    auto DriveNiagaraToTime = [&PreviewComponent, World](const double SampleTimeSeconds, const double DeltaSeconds) -> bool
    {
        if (!IsValid(PreviewComponent) || !World)
        {
            return false;
        }

        if (!PreviewComponent->IsActive() || SampleTimeSeconds + UE_SMALL_NUMBER < PreviewComponent->GetDesiredAge())
        {
            PreviewComponent->ReinitializeSystem();
            PreviewComponent->Activate(true);
        }

        const float DeltaTime = static_cast<float>(DeltaSeconds);
        const float SampleTime = static_cast<float>(SampleTimeSeconds);
        PreviewComponent->SetSeekDelta(DeltaTime);
        PreviewComponent->SeekToDesiredAge(SampleTime);
        World->TimeSeconds = SampleTime;
        World->UnpausedTimeSeconds = SampleTime;
        World->RealTimeSeconds = SampleTime;
        World->DeltaRealTimeSeconds = DeltaTime;
        World->DeltaTimeSeconds = DeltaTime;
        World->Tick(ELevelTick::LEVELTICK_PauseTick, 0.0f);
        PreviewComponent->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, nullptr);
        PreviewComponent->SetLastRenderTime(SampleTime);
        if (FNiagaraSystemInstanceControllerPtr Controller = PreviewComponent->GetSystemInstanceController())
        {
            if (Controller->IsValid())
            {
                Controller->SetForceSolo(true);
                Controller->SetPaused(false);
                Controller->SetLastRenderTime(SampleTime);
            }
        }
        PreviewComponent->UpdateBounds();
        PreviewComponent->MarkRenderDynamicDataDirty();
        World->SendAllEndOfFrameUpdates();
        if (FNiagaraWorldManager* WorldManager = FNiagaraWorldManager::Get(World))
        {
            WorldManager->FlushComputeAndDeferredQueues(false);
        }
        FlushRenderingCommands();
        return true;
    };

    if (!DriveNiagaraToTime(FirstSampleTime, FrameDelta))
    {
        return Fail(TEXT("Failed to drive Niagara component to the first 24fps sample time"));
    }

    const FBox FixedBounds = NiagaraSystem->GetFixedBounds();
    const bool bFixedBoundsValid = FixedBounds.IsValid != 0;
    const FVector LocalViewCenter = bFixedBoundsValid ? FixedBounds.GetCenter() : (PreviewComponent->Bounds.Origin - EditorWorldOrigin);
    FVector ViewCenter = EditorWorldOrigin + LocalViewCenter;
    double ViewRadius = PreviewComponent->Bounds.SphereRadius > 1.0f ? static_cast<double>(PreviewComponent->Bounds.SphereRadius) : 128.0;
    if (bFixedBoundsValid)
    {
        const FVector Extent = FixedBounds.GetExtent();
        ViewRadius = FMath::Max(ViewRadius, FMath::Max3(FMath::Abs(Extent.X), FMath::Abs(Extent.Y), FMath::Abs(Extent.Z)));
    }
    ViewRadius = FMath::Clamp(ViewRadius, 64.0, 2048.0);
    const double OrthoWidth = FMath::Clamp(ViewRadius * 3.0, 192.0, 4096.0);
    const FVector CameraLocation = ViewCenter + FVector(-OrthoWidth, -OrthoWidth * 0.35, OrthoWidth * 0.25);
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(ViewCenter - CameraLocation).Rotator();
    CaptureComponent->SetWorldLocationAndRotation(CameraLocation, CameraRotation);
    CaptureComponent->OrthoWidth = static_cast<float>(OrthoWidth);
    ActualVisual->SetNumberField(TEXT("ortho_width"), OrthoWidth);
    ActualVisual->SetNumberField(TEXT("view_center_x"), ViewCenter.X);
    ActualVisual->SetNumberField(TEXT("view_center_y"), ViewCenter.Y);
    ActualVisual->SetNumberField(TEXT("view_center_z"), ViewCenter.Z);
    ActualVisual->SetNumberField(TEXT("camera_location_x"), CameraLocation.X);
    ActualVisual->SetNumberField(TEXT("camera_location_y"), CameraLocation.Y);
    ActualVisual->SetNumberField(TEXT("camera_location_z"), CameraLocation.Z);
    ActualVisual->SetBoolField(TEXT("fixed_bounds_valid"), bFixedBoundsValid);
    ActualVisual->SetStringField(TEXT("capture_source"), TEXT("SCS_FinalColorLDR"));
    ActualVisual->SetStringField(TEXT("component_age_update_mode"), TEXT("DesiredAge"));
    ActualVisual->SetStringField(TEXT("render_target_format"), TEXT("RTF_RGBA8_SRGB"));
    ActualVisual->SetStringField(TEXT("render_target_pixel_format"), TEXT("PF_B8G8R8A8"));
    ActualVisual->SetStringField(TEXT("engine_show_flags_profile"), TEXT("USceneCaptureComponent2D_default"));
    ActualVisual->SetStringField(TEXT("primitive_render_mode"), TEXT("PRM_UseShowOnlyList"));
    ActualVisual->SetBoolField(TEXT("show_only_preview_component"), true);
    ActualVisual->SetBoolField(TEXT("show_flag_particles"), CaptureComponent->ShowFlags.Particles);
    ActualVisual->SetBoolField(TEXT("show_flag_niagara"), CaptureComponent->ShowFlags.Niagara);
    ActualVisual->SetBoolField(TEXT("show_flag_materials"), CaptureComponent->ShowFlags.Materials);
    ActualVisual->SetBoolField(TEXT("show_flag_lighting"), CaptureComponent->ShowFlags.Lighting);
    ActualVisual->SetBoolField(TEXT("show_flag_translucency"), CaptureComponent->ShowFlags.Translucency);
    ActualVisual->SetBoolField(TEXT("show_flag_billboard_sprites"), CaptureComponent->ShowFlags.BillboardSprites);
    ActualVisual->SetBoolField(TEXT("show_flag_static_meshes"), CaptureComponent->ShowFlags.StaticMeshes);
    ActualVisual->SetBoolField(TEXT("show_flag_atmosphere"), CaptureComponent->ShowFlags.Atmosphere);
    ActualVisual->SetBoolField(TEXT("show_flag_fog"), CaptureComponent->ShowFlags.Fog);
    ActualVisual->SetBoolField(TEXT("show_flag_cloud"), CaptureComponent->ShowFlags.Cloud);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    ActualVisual->SetBoolField(TEXT("show_flag_post_processing"), CaptureComponent->ShowFlags.PostProcessing);

    const UPackage* Package = NiagaraSystem->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
    int32 RenderedFrameCount = 0;
    int32 UsefulFrameCount = 0;
    int32 MotionPairCount = 0;
    int32 MaxTotalParticleCount = 0;
    double MaxChangedPixelFraction = 0.0;
    double MaxMeanAbsLumaDelta = 0.0;
    int64 MaxMagentaPixelCount = 0;
    double MaxMagentaBrightPixelFraction = 0.0;
    FImage PreviousFrame;
    bool bHasPreviousFrame = false;

    for (int32 SampleIndex = 0; SampleIndex < 3; ++SampleIndex)
    {
        const double SampleTimeSeconds = FirstSampleTime + static_cast<double>(SampleIndex) * FrameDelta;
        if (!DriveNiagaraToTime(SampleTimeSeconds, FrameDelta))
        {
            return Fail(FString::Printf(TEXT("Failed to drive Niagara component to sample frame %d at %.6fs"), SampleIndex, SampleTimeSeconds));
        }

        FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(static_cast<float>(SampleTimeSeconds), static_cast<float>(FrameDelta)), GMaxRHIFeatureLevel);
        Canvas.Clear(FLinearColor(0.012f, 0.012f, 0.012f, 1.0f));
        Canvas.Flush_GameThread();
        CaptureComponent->CaptureScene();
        FlushRenderingCommands();

        FImage Raster;
        FString ReadError;
        if (!ReadCaptureRaster(Raster, ReadError))
        {
            return Fail(ReadError.IsEmpty()
                ? FString::Printf(TEXT("Scene capture did not return readable pixels for Niagara sample frame %d"), SampleIndex)
                : ReadError);
        }

        TSharedRef<FJsonObject> FrameImage = CodexBuildImageRecord(TEXT("niagara_lit_preview_scene_frame"), AssetPathText, FString::Printf(TEXT("sample_%02d_24fps"), SampleIndex));
        FrameImage->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
        FrameImage->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
        FrameImage->SetStringField(TEXT("source"), TEXT("Niagara editor-style preview scene capture of a transient real UNiagaraComponent at an explicit 24fps sample time"));
        FrameImage->SetBoolField(TEXT("uses_real_niagara_component"), true);
        FrameImage->SetBoolField(TEXT("uses_scene_capture_component"), true);
        FrameImage->SetBoolField(TEXT("uses_scene_view_family"), false);
        FrameImage->SetBoolField(TEXT("uses_lit_editor_renderer"), true);
        FrameImage->SetBoolField(TEXT("dynamic_data_marked_after_tick"), true);
        FrameImage->SetStringField(TEXT("capture_source"), TEXT("SCS_FinalColorLDR"));
        FrameImage->SetStringField(TEXT("component_age_update_mode"), TEXT("DesiredAge"));
        FrameImage->SetStringField(TEXT("render_target_format"), TEXT("RTF_RGBA8_SRGB"));
        FrameImage->SetStringField(TEXT("render_target_pixel_format"), TEXT("PF_B8G8R8A8"));
        FrameImage->SetStringField(TEXT("engine_show_flags_profile"), TEXT("USceneCaptureComponent2D_default"));
        FrameImage->SetStringField(TEXT("primitive_render_mode"), TEXT("PRM_UseShowOnlyList"));
        FrameImage->SetBoolField(TEXT("show_only_preview_component"), true);
        FrameImage->SetBoolField(TEXT("show_flag_particles"), CaptureComponent->ShowFlags.Particles);
        FrameImage->SetBoolField(TEXT("show_flag_niagara"), CaptureComponent->ShowFlags.Niagara);
        FrameImage->SetBoolField(TEXT("show_flag_translucency"), CaptureComponent->ShowFlags.Translucency);
        FrameImage->SetBoolField(TEXT("show_flag_billboard_sprites"), CaptureComponent->ShowFlags.BillboardSprites);
        FrameImage->SetBoolField(TEXT("show_flag_static_meshes"), CaptureComponent->ShowFlags.StaticMeshes);
        FrameImage->SetBoolField(TEXT("show_flag_atmosphere"), CaptureComponent->ShowFlags.Atmosphere);
        FrameImage->SetBoolField(TEXT("show_flag_fog"), CaptureComponent->ShowFlags.Fog);
        FrameImage->SetBoolField(TEXT("show_flag_cloud"), CaptureComponent->ShowFlags.Cloud);
        FrameImage->SetBoolField(TEXT("show_flag_post_processing"), CaptureComponent->ShowFlags.PostProcessing);
        FrameImage->SetNumberField(TEXT("sample_index"), SampleIndex);
        FrameImage->SetNumberField(TEXT("sample_time_seconds"), SampleTimeSeconds);
        FrameImage->SetNumberField(TEXT("frame_rate"), FrameRate);
        FrameImage->SetBoolField(TEXT("component_registered"), PreviewComponent->IsRegistered());
        FrameImage->SetBoolField(TEXT("component_active"), PreviewComponent->IsActive());
        FrameImage->SetBoolField(TEXT("component_render_state_created"), PreviewComponent->IsRenderStateCreated());
        FrameImage->SetNumberField(TEXT("component_bounds_origin_x"), PreviewComponent->Bounds.Origin.X);
        FrameImage->SetNumberField(TEXT("component_bounds_origin_y"), PreviewComponent->Bounds.Origin.Y);
        FrameImage->SetNumberField(TEXT("component_bounds_origin_z"), PreviewComponent->Bounds.Origin.Z);
        FrameImage->SetNumberField(TEXT("component_bounds_sphere_radius"), PreviewComponent->Bounds.SphereRadius);

        int32 TotalParticleCount = 0;
        bool bControllerValid = false;
        bool bSystemInstanceValid = false;
        TArray<TSharedPtr<FJsonValue>> EmitterParticleCounts;
        if (FNiagaraSystemInstanceControllerPtr Controller = PreviewComponent->GetSystemInstanceController())
        {
            bControllerValid = Controller->IsValid();
            if (FNiagaraSystemInstance* SystemInstance = Controller->GetSoloSystemInstance())
            {
                bSystemInstanceValid = true;
                for (const FNiagaraEmitterInstanceRef& EmitterInstance : SystemInstance->GetEmitters())
                {
                    const int32 EmitterParticleCount = EmitterInstance->GetNumParticles();
                    TotalParticleCount += EmitterParticleCount;
                    TSharedRef<FJsonObject> CountObject = MakeShared<FJsonObject>();
                    CountObject->SetStringField(TEXT("emitter"), EmitterInstance->GetEmitterHandle().GetName().ToString());
                    CountObject->SetNumberField(TEXT("particle_count"), EmitterParticleCount);
                    CountObject->SetStringField(TEXT("execution_state"), UEnum::GetValueAsString(EmitterInstance->GetExecutionState()));
                    CountObject->SetStringField(TEXT("emitter_mode"), EmitterInstance->GetEmitterHandle().GetEmitterMode() == ENiagaraEmitterMode::Stateless ? TEXT("stateless") : TEXT("standard"));
                    EmitterParticleCounts.Add(ObjectValue(CountObject));
                }
            }
        }
        MaxTotalParticleCount = FMath::Max(MaxTotalParticleCount, TotalParticleCount);
        FrameImage->SetBoolField(TEXT("controller_valid"), bControllerValid);
        FrameImage->SetBoolField(TEXT("system_instance_valid"), bSystemInstanceValid);
        FrameImage->SetNumberField(TEXT("total_particle_count"), TotalParticleCount);
        FrameImage->SetArrayField(TEXT("emitter_particle_counts"), EmitterParticleCounts);

        const FString PngPath = FPaths::Combine(
            OutputDir,
            CodexSanitizeObservationFileName(PackageName + FString::Printf(TEXT("_niagara_lit_preview_scene_frame_%02d"), SampleIndex)) + TEXT(".png"));
        int64 Bytes = 0;
        FString Error;
        if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
        {
            FrameImage->SetStringField(TEXT("status"), TEXT("failed"));
            FrameImage->SetStringField(TEXT("reason"), Error);
            Images.Add(ObjectValue(FrameImage));
            return Fail(Error);
        }

        const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
        const FCodexImageBrightStats BrightStats = CodexMeasureImageBrightStats(Raster, BrightLumaThreshold);
        const FCodexImageMagentaStats MagentaStats = CodexMeasureImageMagentaStats(Raster, BrightLumaThreshold);
        const bool bUsefulFrame = BrightStats.BrightPixelCount >= MinimumBrightPixels
            && ColorStats.MaxLuma >= MinimumFrameMaxLuma
            && ColorStats.LumaStdDev >= MinimumFrameLumaStdDev;
        const bool bMagentaFrame = MagentaStats.MagentaPixelCount >= MinimumMagentaPixels
            && MagentaStats.MagentaBrightPixelFraction >= MinimumMagentaBrightPixelFraction;

        FrameImage->SetStringField(TEXT("status"), TEXT("rendered"));
        FrameImage->SetStringField(TEXT("path"), PngPath);
        FrameImage->SetNumberField(TEXT("width"), PreviewSize);
        FrameImage->SetNumberField(TEXT("height"), PreviewSize);
        FrameImage->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
        FrameImage->SetNumberField(TEXT("bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        FrameImage->SetNumberField(TEXT("bright_pixel_fraction"), BrightStats.BrightPixelFraction);
        FrameImage->SetBoolField(TEXT("useful_frame"), bUsefulFrame);
        FrameImage->SetBoolField(TEXT("magenta_visual_frame"), bMagentaFrame);
        CodexWriteImageColorStats(FrameImage, ColorStats);
        CodexWriteImageMagentaStats(FrameImage, MagentaStats);
        MaxMagentaPixelCount = FMath::Max(MaxMagentaPixelCount, MagentaStats.MagentaPixelCount);
        MaxMagentaBrightPixelFraction = FMath::Max(MaxMagentaBrightPixelFraction, MagentaStats.MagentaBrightPixelFraction);

        if (bHasPreviousFrame)
        {
            const FCodexImageDeltaStats DeltaStats = CodexMeasureImageDeltaStats(PreviousFrame, Raster, ChangedLumaThreshold);
            const bool bMotionPair = DeltaStats.ChangedPixelFraction >= MinimumChangedPixelFraction
                && DeltaStats.MeanAbsLumaDelta >= MinimumMeanAbsLumaDelta;
            FrameImage->SetNumberField(TEXT("changed_pixel_count_from_previous"), static_cast<double>(DeltaStats.ChangedPixelCount));
            FrameImage->SetNumberField(TEXT("changed_pixel_fraction_from_previous"), DeltaStats.ChangedPixelFraction);
            FrameImage->SetNumberField(TEXT("mean_abs_luma_delta_from_previous"), DeltaStats.MeanAbsLumaDelta);
            FrameImage->SetNumberField(TEXT("max_abs_luma_delta_from_previous"), DeltaStats.MaxAbsLumaDelta);
            FrameImage->SetBoolField(TEXT("motion_from_previous_passed"), bMotionPair);
            MaxChangedPixelFraction = FMath::Max(MaxChangedPixelFraction, DeltaStats.ChangedPixelFraction);
            MaxMeanAbsLumaDelta = FMath::Max(MaxMeanAbsLumaDelta, DeltaStats.MeanAbsLumaDelta);
            if (bMotionPair)
            {
                ++MotionPairCount;
            }
        }

        Images.Add(ObjectValue(FrameImage));
        ++RenderedFrameCount;
        if (bUsefulFrame)
        {
            ++UsefulFrameCount;
        }
        PreviousFrame = MoveTemp(Raster);
        bHasPreviousFrame = true;
    }

    ActualVisual->SetNumberField(TEXT("rendered_frame_count"), RenderedFrameCount);
    ActualVisual->SetNumberField(TEXT("useful_frame_count"), UsefulFrameCount);
    ActualVisual->SetNumberField(TEXT("motion_pair_count"), MotionPairCount);
    ActualVisual->SetNumberField(TEXT("max_total_particle_count"), MaxTotalParticleCount);
    ActualVisual->SetNumberField(TEXT("max_changed_pixel_fraction"), MaxChangedPixelFraction);
    ActualVisual->SetNumberField(TEXT("max_mean_abs_luma_delta"), MaxMeanAbsLumaDelta);
    ActualVisual->SetNumberField(TEXT("max_magenta_pixel_count"), static_cast<double>(MaxMagentaPixelCount));
    ActualVisual->SetNumberField(TEXT("max_magenta_bright_pixel_fraction"), MaxMagentaBrightPixelFraction);
    ActualVisual->SetNumberField(TEXT("min_bright_pixel_count"), static_cast<double>(MinimumBrightPixels));
    ActualVisual->SetNumberField(TEXT("min_changed_pixel_fraction"), MinimumChangedPixelFraction);
    ActualVisual->SetNumberField(TEXT("min_mean_abs_luma_delta"), MinimumMeanAbsLumaDelta);

    const bool bPassedVisualGate = RenderedFrameCount >= 3 && UsefulFrameCount >= 3 && MotionPairCount >= 1;
    const bool bPassedMagentaGate = !bRequiresMagentaVisual
        || (MaxMagentaPixelCount >= MinimumMagentaPixels && MaxMagentaBrightPixelFraction >= MinimumMagentaBrightPixelFraction);
    ActualVisual->SetBoolField(TEXT("passed_non_empty_motion_gate"), bPassedVisualGate);
    ActualVisual->SetBoolField(TEXT("passed_magenta_visual_gate"), bPassedMagentaGate);

    if (bPassedVisualGate && bPassedMagentaGate)
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), bPassedVisualGate
            ? TEXT("Niagara preview scene rendered and moved, but did not produce enough magenta-dominant pixels for a magenta-tagged effect")
            : TEXT("Niagara preview scene did not produce three useful rendered frames with at least one 24fps motion pair"));
    }
    return ActualVisual;
}

TSharedRef<FJsonObject> CodexRenderWidgetPreviewImage(UObject* Asset, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("widget_umg_render"), AssetPath, ViewName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Image->SetNumberField(TEXT("width"), DrawSize.X);
    Image->SetNumberField(TEXT("height"), DrawSize.Y);

    if (IsRunningCommandlet())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget Blueprint rendered previews require live UnrealEditor.exe runtime, not commandlet runtime"));
        return Image;
    }
    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!FSlateApplication::IsInitialized())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Slate application is not initialized; Widget Blueprint rendered previews require an initialized Unreal Editor UI runtime"));
        return Image;
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* WidgetTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!WidgetTree || !WidgetTree->RootWidget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget tree root was unavailable"));
        return Image;
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    UUserWidget* Instance = nullptr;
    const bool bCanInstantiate = GeneratedClass
        && GeneratedClass->IsChildOf(UUserWidget::StaticClass())
        && EditorWorld != nullptr;
    if (bCanInstantiate)
    {
        Instance = CreateWidget<UUserWidget>(EditorWorld, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
        if (Instance)
        {
            Instance->AddToRoot();
        }
    }

    TSharedRef<SWidget> SlateWidget = Instance
        ? Instance->TakeWidget()
        : WidgetTree->RootWidget->TakeWidget();
    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    SlateWidget->SlatePrepass(1.0f);

    FWidgetRenderer WidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
    UTextureRenderTarget2D* RenderTarget = FWidgetRenderer::CreateTargetFor(RenderDrawSize, TF_Bilinear, true);
    if (!RenderTarget)
    {
        if (Instance)
        {
            Instance->RemoveFromRoot();
        }
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer did not create a render target"));
        return Image;
    }

    RenderTarget->AddToRoot();
    WidgetRenderer.DrawWidget(RenderTarget, SlateWidget, RenderDrawSize, 0.0f, false);
    FlushRenderingCommands();

    TArray<FColor> SurfacePixels;
    FTextureRenderTargetResource* Resource = RenderTarget->GameThread_GetRenderTargetResource();
    const bool bReadPixels = Resource && Resource->ReadPixels(SurfacePixels);
    RenderTarget->RemoveFromRoot();
    if (Instance)
    {
        Instance->RemoveFromRoot();
    }

    if (!bReadPixels || SurfacePixels.Num() != DrawSize.X * DrawSize.Y)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Rendered widget pixels could not be read back from the render target"));
        return Image;
    }

    FImage Raster(DrawSize.X, DrawSize.Y, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        Pixels[Index] = SurfacePixels[Index];
    }

    if (!CodexHasVisibleAlphaPixels(Raster))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer returned a fully transparent or empty image"));
        return Image;
