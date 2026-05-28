    if (!Resource)
    {
        MaterialInterface->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
        Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
    }
    if (!Resource && BaseMaterial)
    {
        const_cast<UMaterial*>(BaseMaterial)->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
    }
    Object->SetStringField(TEXT("shader_platform"), ShaderPlatformToString(AnalysisShaderPlatform));
    Object->SetNumberField(TEXT("shader_platform_code"), static_cast<int32>(AnalysisShaderPlatform));
    if (!Resource)
    {
        Object->SetStringField(TEXT("compile_status"), TEXT("unknown"));
        Object->SetArrayField(TEXT("compile_errors"), SingleStringArray(TEXT("material resource is unavailable after synchronous ForceRecompileForRendering and CacheShaders")));
        return WriteJson(Object);
    }

    FMaterialAnalysisResult Analysis;
    MaterialInterface->AnalyzeMaterialTranslationOutput(Resource, AnalysisShaderPlatform, true, Analysis);
    Object->SetBoolField(TEXT("translation_success"), Analysis.bTranslationSuccess);
    Object->SetNumberField(TEXT("estimated_texture_samples_vs"), Analysis.EstimatedNumTextureSamplesVS);
    Object->SetNumberField(TEXT("estimated_texture_samples_ps"), Analysis.EstimatedNumTextureSamplesPS);

    TArray<TSharedPtr<FJsonValue>> PropertyAnalyses;
    struct FPropertyToAnalyze
    {
        EMaterialProperty Property;
        const TCHAR* Name;
    };
    const FPropertyToAnalyze PropertiesToAnalyze[] = {
        {MP_BaseColor, TEXT("base_color")},
        {MP_Metallic, TEXT("metallic")},
        {MP_Roughness, TEXT("roughness")},
        {MP_Normal, TEXT("normal")},
        {MP_EmissiveColor, TEXT("emissive_color")},
        {MP_Opacity, TEXT("opacity")},
        {MP_OpacityMask, TEXT("opacity_mask")},
        {MP_AmbientOcclusion, TEXT("ambient_occlusion")},
        {MP_WorldPositionOffset, TEXT("world_position_offset")}
    };
    for (const FPropertyToAnalyze& PropertyToAnalyze : PropertiesToAnalyze)
    {
        FMaterialAnalysisResult PropertyAnalysis;
        MaterialInterface->AnalyzeMaterialPropertyEx(PropertyToAnalyze.Property, PropertyAnalysis);
        TSharedRef<FJsonObject> PropertyObject = MakeShared<FJsonObject>();
        PropertyObject->SetStringField(TEXT("property"), PropertyToAnalyze.Name);
        PropertyObject->SetNumberField(TEXT("texture_coordinate_count"), PropertyAnalysis.TextureCoordinates.FindLast(true) + 1);
        PropertyObject->SetBoolField(TEXT("requires_vertex_data"), PropertyAnalysis.bRequiresVertexData);
        PropertyObject->SetNumberField(TEXT("estimated_texture_samples_vs"), PropertyAnalysis.EstimatedNumTextureSamplesVS);
        PropertyObject->SetNumberField(TEXT("estimated_texture_samples_ps"), PropertyAnalysis.EstimatedNumTextureSamplesPS);
        PropertyAnalyses.Add(ObjectValue(PropertyObject));
    }
    Object->SetArrayField(TEXT("property_analysis"), PropertyAnalyses);

    const TArray<FString>& CompileErrors = Resource->GetCompileErrors();
    Object->SetArrayField(TEXT("compile_errors"), StringArray(CompileErrors));
    Object->SetStringField(TEXT("compile_status"), (Analysis.bTranslationSuccess && CompileErrors.Num() == 0) ? TEXT("passed") : TEXT("failed"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildSkeletalMeshReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("Skeleton"));
    RawProperties.Add(TEXT("PhysicsAsset"));
    RawProperties.Add(TEXT("LODInfo"));
    RawProperties.Add(TEXT("ImportedBounds"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("skeletal_meshes"), Asset, RawProperties);
    USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Asset);

    TArray<FString> SkeletonCandidates;
    SkeletonCandidates.Add(TEXT("Skeleton"));
    SkeletonCandidates.Add(TEXT("skeleton"));
    SetFirstAvailableProperty(Object, Asset, TEXT("skeleton"), SkeletonCandidates, TEXT("Skeletal mesh skeleton was not readable through reflection"));

    TArray<FString> PhysicsCandidates;
    PhysicsCandidates.Add(TEXT("PhysicsAsset"));
    PhysicsCandidates.Add(TEXT("physics_asset"));
    SetFirstAvailableProperty(Object, Asset, TEXT("physics_asset"), PhysicsCandidates, TEXT("Physics asset was not readable through reflection"));

    AddSkeletalMeshWeightQuality(SkeletalMesh, Object);
    AddSkeletalMaterialSlotQuality(SkeletalMesh, Object);
    AddSkeletalBindPoseQuality(SkeletalMesh, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildAnimationReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("SequenceLength"));
    RawProperties.Add(TEXT("NumberOfSampledKeys"));
    RawProperties.Add(TEXT("bEnableRootMotion"));
    RawProperties.Add(TEXT("RootMotionRootLock"));
    RawProperties.Add(TEXT("RawCurveData"));
    RawProperties.Add(TEXT("Notifies"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("animations"), Asset, RawProperties);

    TArray<FString> DurationCandidates;
    DurationCandidates.Add(TEXT("SequenceLength"));
    DurationCandidates.Add(TEXT("sequence_length"));
    SetFirstAvailableProperty(Object, Asset, TEXT("duration"), DurationCandidates, TEXT("Animation duration was not readable through reflection"));

    TArray<FString> FrameCandidates;
    FrameCandidates.Add(TEXT("NumberOfSampledKeys"));
    FrameCandidates.Add(TEXT("number_of_sampled_keys"));
    SetFirstAvailableProperty(Object, Asset, TEXT("frame_count"), FrameCandidates, TEXT("Animation frame count was not readable through reflection"));

    TArray<FString> RootCandidates;
    RootCandidates.Add(TEXT("bEnableRootMotion"));
    RootCandidates.Add(TEXT("RootMotionRootLock"));
    SetFirstAvailableProperty(Object, Asset, TEXT("root_motion"), RootCandidates, TEXT("Root-motion settings were not readable through reflection"));

    TArray<FString> CurveCandidates;
    CurveCandidates.Add(TEXT("RawCurveData"));
    CurveCandidates.Add(TEXT("DataModel"));
    SetFirstAvailableProperty(Object, Asset, TEXT("curves"), CurveCandidates, TEXT("Animation curve data was not readable through reflection"));

    TArray<FString> NotifyCandidates;
    NotifyCandidates.Add(TEXT("Notifies"));
    NotifyCandidates.Add(TEXT("AnimNotifies"));
    SetFirstAvailableProperty(Object, Asset, TEXT("notifies"), NotifyCandidates, TEXT("Animation notifies were not readable through reflection"));

    TSharedRef<FJsonObject> LoopPolicy = MakeShared<FJsonObject>();
    LoopPolicy->SetStringField(TEXT("status"), TEXT("not_applicable_asset_level"));
    LoopPolicy->SetStringField(TEXT("reason"), TEXT("AnimSequence looping is controlled by animation players, montages, or gameplay policy rather than a standalone asset property"));
    LoopPolicy->SetBoolField(TEXT("asset_has_loop_flag"), false);
    Object->SetObjectField(TEXT("loop"), LoopPolicy);
    AddAnimationSequenceQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildControlRigReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("GeneratedClass"));
    RawProperties.Add(TEXT("Skeleton"));
    RawProperties.Add(TEXT("Hierarchy"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("control_rig"), Asset, RawProperties);

    TArray<FString> DependencyCandidates;
    DependencyCandidates.Add(TEXT("GeneratedClass"));
    DependencyCandidates.Add(TEXT("Skeleton"));
    SetFirstAvailableProperty(Object, Asset, TEXT("dependencies"), DependencyCandidates, TEXT("Control Rig dependencies were not readable through reflection"));

    AddControlRigBlueprintQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildNiagaraReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("EmitterHandles"));
    RawProperties.Add(TEXT("FixedBounds"));
    RawProperties.Add(TEXT("ScalabilityOverrides"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("niagara_vfx"), Asset, RawProperties);

    TArray<FString> EmitterCandidates;
    EmitterCandidates.Add(TEXT("EmitterHandles"));
    EmitterCandidates.Add(TEXT("emitters"));
    SetFirstAvailableProperty(Object, Asset, TEXT("emitters"), EmitterCandidates, TEXT("Niagara emitters were not readable through reflection"));

    TArray<FString> BoundsCandidates;
    BoundsCandidates.Add(TEXT("FixedBounds"));
    BoundsCandidates.Add(TEXT("bounds"));
    SetFirstAvailableProperty(Object, Asset, TEXT("bounds"), BoundsCandidates, TEXT("Niagara bounds were not readable through reflection"));

    AddNiagaraSystemQuality(Asset, Object);
    return WriteJson(Object);
}

FString AttenuationShapeToString(const EAttenuationShape::Type Value)
{
    switch (Value)
    {
    case EAttenuationShape::Sphere:
        return TEXT("Sphere");
    case EAttenuationShape::Capsule:
        return TEXT("Capsule");
    case EAttenuationShape::Box:
        return TEXT("Box");
    case EAttenuationShape::Cone:
        return TEXT("Cone");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString MaxConcurrentResolutionRuleToString(const EMaxConcurrentResolutionRule::Type Value)
{
    switch (Value)
    {
    case EMaxConcurrentResolutionRule::PreventNew:
        return TEXT("PreventNew");
    case EMaxConcurrentResolutionRule::StopOldest:
        return TEXT("StopOldest");
    case EMaxConcurrentResolutionRule::StopFarthestThenPreventNew:
        return TEXT("StopFarthestThenPreventNew");
    case EMaxConcurrentResolutionRule::StopFarthestThenOldest:
        return TEXT("StopFarthestThenOldest");
    case EMaxConcurrentResolutionRule::StopLowestPriority:
        return TEXT("StopLowestPriority");
    case EMaxConcurrentResolutionRule::StopQuietest:
        return TEXT("StopQuietest");
    case EMaxConcurrentResolutionRule::StopLowestPriorityThenPreventNew:
        return TEXT("StopLowestPriorityThenPreventNew");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString ConcurrencyVolumeScaleModeToString(const EConcurrencyVolumeScaleMode Value)
{
    switch (Value)
    {
    case EConcurrencyVolumeScaleMode::Default:
        return TEXT("Default");
    case EConcurrencyVolumeScaleMode::Distance:
        return TEXT("Distance");
    case EConcurrencyVolumeScaleMode::Priority:
        return TEXT("Priority");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

TSharedRef<FJsonObject> VectorObject(const FVector& Value)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("x"), Value.X);
    Object->SetNumberField(TEXT("y"), Value.Y);
    Object->SetNumberField(TEXT("z"), Value.Z);
    return Object;
}

void AddAttenuationSettingsFields(const FSoundAttenuationSettings& Settings, const TSharedRef<FJsonObject>& Object)
{
    Object->SetBoolField(TEXT("attenuate_enabled"), Settings.bAttenuate != 0);
    Object->SetBoolField(TEXT("spatialization_enabled"), Settings.bSpatialize != 0);
    Object->SetStringField(TEXT("distance_algorithm"), EnumToString(Settings.DistanceAlgorithm));
    Object->SetStringField(TEXT("attenuation_shape"), AttenuationShapeToString(static_cast<EAttenuationShape::Type>(Settings.AttenuationShape.GetValue())));
    Object->SetObjectField(TEXT("attenuation_shape_extents"), VectorObject(Settings.AttenuationShapeExtents));
    Object->SetNumberField(TEXT("falloff_distance"), Settings.FalloffDistance);
    Object->SetBoolField(TEXT("air_absorption_enabled"), Settings.bAttenuateWithLPF != 0);
    Object->SetBoolField(TEXT("occlusion_enabled"), Settings.bEnableOcclusion != 0);
    Object->SetBoolField(TEXT("reverb_send_enabled"), Settings.bEnableReverbSend != 0);
}

void AddConcurrencySettingsFields(const FSoundConcurrencySettings& Settings, const TSharedRef<FJsonObject>& Object)
{
    Object->SetNumberField(TEXT("max_count"), Settings.GetMaxCount());
    Object->SetStringField(TEXT("resolution_rule"), MaxConcurrentResolutionRuleToString(static_cast<EMaxConcurrentResolutionRule::Type>(Settings.ResolutionRule.GetValue())));
    Object->SetBoolField(TEXT("limit_to_owner"), Settings.bLimitToOwner != 0);
    Object->SetNumberField(TEXT("retrigger_time"), Settings.RetriggerTime);
    Object->SetStringField(TEXT("volume_scale_mode"), ConcurrencyVolumeScaleModeToString(Settings.VolumeScaleMode));
    Object->SetNumberField(TEXT("volume_scale_attack_time"), Settings.VolumeScaleAttackTime);
    Object->SetNumberField(TEXT("volume_scale_release_time"), Settings.VolumeScaleReleaseTime);
}

FString UCodexAssetAutomationBPLibrary::BuildAudioReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("Duration"));
    RawProperties.Add(TEXT("SampleRate"));
    RawProperties.Add(TEXT("NumChannels"));
    RawProperties.Add(TEXT("SoundAssetCompressionType"));
    RawProperties.Add(TEXT("CompressionQuality"));
    RawProperties.Add(TEXT("bLooping"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("audio"), Asset, RawProperties);

    TArray<FString> DurationCandidates;
    DurationCandidates.Add(TEXT("Duration"));
    DurationCandidates.Add(TEXT("duration"));
    SetFirstAvailableProperty(Object, Asset, TEXT("duration"), DurationCandidates, TEXT("Audio duration was not readable through reflection"));

    TArray<FString> SampleRateCandidates;
    SampleRateCandidates.Add(TEXT("SampleRate"));
    SampleRateCandidates.Add(TEXT("SampleRateQuality"));
    SetFirstAvailableProperty(Object, Asset, TEXT("sample_rate"), SampleRateCandidates, TEXT("Audio sample rate was not readable through reflection"));

    TArray<FString> ChannelCandidates;
    ChannelCandidates.Add(TEXT("NumChannels"));
    ChannelCandidates.Add(TEXT("channels"));
    SetFirstAvailableProperty(Object, Asset, TEXT("channels"), ChannelCandidates, TEXT("Audio channel count was not readable through reflection"));

    TArray<FString> CompressionCandidates;
    CompressionCandidates.Add(TEXT("SoundAssetCompressionType"));
    CompressionCandidates.Add(TEXT("CompressionQuality"));
    SetFirstAvailableProperty(Object, Asset, TEXT("compression"), CompressionCandidates, TEXT("Audio compression was not readable through reflection"));

    TArray<FString> LoopCandidates;
    LoopCandidates.Add(TEXT("bLooping"));
    LoopCandidates.Add(TEXT("Looping"));
    SetFirstAvailableProperty(Object, Asset, TEXT("loop"), LoopCandidates, TEXT("Audio loop setting was not readable through reflection"));

    Object->SetStringField(TEXT("format"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());

    USoundWave* SoundWave = Cast<USoundWave>(Asset);
    USoundBase* SoundBase = Cast<USoundBase>(Asset);
    if (IsValid(SoundBase))
    {
        Object->SetStringField(TEXT("virtualization_mode"), EnumToString(SoundBase->VirtualizationMode));

        TSharedRef<FJsonObject> Attenuation = MakeShared<FJsonObject>();
        if (IsValid(SoundBase->AttenuationSettings))
        {
            Attenuation->SetStringField(TEXT("status"), TEXT("checked"));
            Attenuation->SetStringField(TEXT("settings_asset"), SoundBase->AttenuationSettings->GetPathName());
            AddAttenuationSettingsFields(SoundBase->AttenuationSettings->Attenuation, Attenuation);
        }
        else
        {
            Attenuation->SetStringField(TEXT("status"), TEXT("not_configured"));
            Attenuation->SetStringField(TEXT("settings_asset"), FString());
        }
        Object->SetObjectField(TEXT("attenuation"), Attenuation);

        TSharedRef<FJsonObject> Concurrency = MakeShared<FJsonObject>();
        Concurrency->SetStringField(TEXT("status"), TEXT("checked"));
        Concurrency->SetBoolField(TEXT("override_enabled"), SoundBase->bOverrideConcurrency != 0);
        Concurrency->SetNumberField(TEXT("concurrency_set_count"), SoundBase->ConcurrencySet.Num());
        TArray<TSharedPtr<FJsonValue>> ConcurrencyAssets;
        for (const TObjectPtr<USoundConcurrency>& ConcurrencyAssetPtr : SoundBase->ConcurrencySet)
        {
            USoundConcurrency* ConcurrencyAsset = ConcurrencyAssetPtr.Get();
            if (!IsValid(ConcurrencyAsset))
            {
                continue;
            }
            TSharedRef<FJsonObject> ConcurrencyAssetObject = MakeShared<FJsonObject>();
            ConcurrencyAssetObject->SetStringField(TEXT("settings_asset"), ConcurrencyAsset->GetPathName());
            AddConcurrencySettingsFields(ConcurrencyAsset->Concurrency, ConcurrencyAssetObject);
            ConcurrencyAssets.Add(ObjectValue(ConcurrencyAssetObject));
        }
        Concurrency->SetArrayField(TEXT("settings_assets"), ConcurrencyAssets);
        if (SoundBase->bOverrideConcurrency)
        {
            TSharedRef<FJsonObject> Override = MakeShared<FJsonObject>();
            AddConcurrencySettingsFields(SoundBase->ConcurrencyOverrides, Override);
            Concurrency->SetObjectField(TEXT("override"), Override);
        }
        Object->SetObjectField(TEXT("concurrency"), Concurrency);
    }
    else
    {
        SetUnknownField(Object, TEXT("sound_base"), TEXT("Asset is not a valid USoundBase"));
    }

    TSharedRef<FJsonObject> MemoryEstimate = MakeShared<FJsonObject>();
    if (IsValid(SoundWave))
    {
        const SIZE_T EstimatedTotalBytes = SoundWave->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
        const SIZE_T ExclusiveRuntimeBytes = SoundWave->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
        MemoryEstimate->SetStringField(TEXT("status"), TEXT("checked"));
        MemoryEstimate->SetStringField(TEXT("method"), TEXT("USoundWave::GetResourceSizeBytes plus editor imported PCM extraction"));
        MemoryEstimate->SetNumberField(TEXT("estimated_total_bytes"), static_cast<double>(EstimatedTotalBytes));
        MemoryEstimate->SetNumberField(TEXT("exclusive_runtime_bytes"), static_cast<double>(ExclusiveRuntimeBytes));
#if WITH_EDITOR
        TArray<uint8> ImportedPcmData;
        uint32 ImportedSampleRate = 0;
        uint16 ImportedChannels = 0;
        if (SoundWave->GetImportedSoundWaveData(ImportedPcmData, ImportedSampleRate, ImportedChannels))
        {
            MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("available"));
            MemoryEstimate->SetNumberField(TEXT("imported_pcm_bytes"), static_cast<double>(ImportedPcmData.Num()));
            MemoryEstimate->SetNumberField(TEXT("imported_sample_rate"), static_cast<double>(ImportedSampleRate));
            MemoryEstimate->SetNumberField(TEXT("imported_channels"), static_cast<double>(ImportedChannels));
        }
        else
        {
            MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("unavailable"));
            MemoryEstimate->SetStringField(TEXT("imported_pcm_note"), TEXT("Source PCM bulk data was not available for this SoundWave"));
        }
#else
        MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("not_available_without_editor"));
#endif
    }
    else
    {
        MemoryEstimate->SetStringField(TEXT("status"), IsValid(Asset) ? TEXT("not_applicable") : TEXT("unknown"));
        MemoryEstimate->SetStringField(TEXT("reason"), IsValid(Asset) ? TEXT("Asset is not a SoundWave") : TEXT("Asset is not valid"));
    }
    Object->SetObjectField(TEXT("memory_estimate"), MemoryEstimate);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildWidgetReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("WidgetTree"));
    RawProperties.Add(TEXT("GeneratedClass"));
    RawProperties.Add(TEXT("Animations"));
    RawProperties.Add(TEXT("DesignerFlags"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("widgets_ui"), Asset, RawProperties);

    TArray<FString> TreeCandidates;
    TreeCandidates.Add(TEXT("WidgetTree"));
    TreeCandidates.Add(TEXT("widget_tree"));
    SetFirstAvailableProperty(Object, Asset, TEXT("widget_tree"), TreeCandidates, TEXT("Widget tree was not readable through reflection"));

    AddWidgetBlueprintQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildActorBlueprintReportJson(UObject* Asset)
{
    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!Blueprint)
    {
        return WriteJson(ErrorObject(TEXT("actor_blueprints"), AssetPath(Asset), TEXT("asset is not a UBlueprint")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("actor_blueprints"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Blueprint));
    Object->SetStringField(TEXT("asset_class"), Blueprint->GetClass()->GetName());
    Object->SetStringField(TEXT("parent_class"), IsValid(Blueprint->ParentClass) ? Blueprint->ParentClass->GetPathName() : FString());
    Object->SetStringField(TEXT("generated_class"), IsValid(Blueprint->GeneratedClass) ? Blueprint->GeneratedClass->GetPathName() : FString());
    Object->SetStringField(TEXT("blueprint_status"), BlueprintStatusToString(static_cast<EBlueprintStatus>(Blueprint->Status.GetValue())));
    Object->SetBoolField(TEXT("generated_class_is_actor"), Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()));
    Object->SetStringField(TEXT("compile_status"), (Blueprint->GeneratedClass && Blueprint->Status.GetValue() != BS_Error) ? TEXT("passed") : TEXT("failed"));

    const FString ShowcaseMetadata = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleShowcaseBlueprint"));
    const bool bRequiresVehicleContract = ShowcaseMetadata.Equals(TEXT("true"), ESearchCase::IgnoreCase)
        || Blueprint->GetPathName().Contains(TEXT("CodexVehicleShowcase"), ESearchCase::IgnoreCase);
    Object->SetBoolField(TEXT("codex_vehicle_showcase_contract_required"), bRequiresVehicleContract);
    Object->SetStringField(TEXT("codex_authoring_source"), GetAssetMetadataValue(Blueprint, TEXT("CodexAuthoringSource")));

    const FString ExpectedSkeletalMeshPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleSkeletalMesh"));
    const FString ExpectedPaintMaterialPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehiclePaintMaterial"));
    const FString ExpectedNiagaraPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleNiagaraSystem"));
    const FString ExpectedControlRigPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleControlRig"));
    const FString ExpectedTailpipeSocket = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleTailpipeSocket"));

    TSharedRef<FJsonObject> Expected = MakeShared<FJsonObject>();
    Expected->SetStringField(TEXT("skeletal_mesh"), ExpectedSkeletalMeshPath);
    Expected->SetStringField(TEXT("paint_material"), ExpectedPaintMaterialPath);
    Expected->SetStringField(TEXT("niagara_system"), ExpectedNiagaraPath);
    Expected->SetStringField(TEXT("control_rig"), ExpectedControlRigPath);
    Expected->SetStringField(TEXT("tailpipe_socket"), ExpectedTailpipeSocket);
    Object->SetObjectField(TEXT("expected_assets"), Expected);

    TArray<TSharedPtr<FJsonValue>> ComponentObjects;
    TArray<FString> ContractFailures;
    int32 SceneComponentCount = 0;
    int32 SkeletalMeshComponentCount = 0;
    int32 ControlRigComponentCount = 0;
    int32 NiagaraComponentCount = 0;
    int32 AudioComponentCount = 0;
    int32 RuntimeDriverComponentCount = 0;

    bool bHasCarMesh = false;
    bool bCarMeshUsesExpectedMesh = false;
    bool bCarMeshUsesPaintMaterial = false;
    bool bHasControlRig = false;
    bool bControlRigUsesExpectedClass = false;
    bool bHasTailpipeNiagara = false;
    bool bNiagaraUsesExpectedSystem = false;
    bool bNiagaraUsesTailpipeSocket = false;
    bool bHasRuntimeDriver = false;
    bool bHasEngineLoopAudio = false;
    bool bHasAccelerationAudio = false;
    bool bHasBrakeAudio = false;
    bool bHasHardTurnAudio = false;

    TArray<USCS_Node*> Nodes;
    if (Blueprint->SimpleConstructionScript)
    {
        Nodes = Blueprint->SimpleConstructionScript->GetAllNodes();
    }

    for (USCS_Node* Node : Nodes)
    {
        UActorComponent* ComponentTemplate = Node ? Node->ComponentTemplate.Get() : nullptr;
        if (!IsValid(ComponentTemplate))
        {
            continue;
        }

        TSharedRef<FJsonObject> Component = MakeShared<FJsonObject>();
        const FString VariableName = Node->GetVariableName().ToString();
        Component->SetStringField(TEXT("variable_name"), VariableName);
        Component->SetStringField(TEXT("component_class"), ComponentTemplate->GetClass() ? ComponentTemplate->GetClass()->GetName() : FString());
        Component->SetStringField(TEXT("template_name"), ComponentTemplate->GetName());
        Component->SetStringField(TEXT("attach_to_name"), Node->AttachToName.ToString());
        Component->SetBoolField(TEXT("auto_activate"), ComponentTemplate->bAutoActivate);

        if (USceneComponent* SceneComponent = Cast<USceneComponent>(ComponentTemplate))
        {
            ++SceneComponentCount;
            Component->SetNumberField(TEXT("relative_location_x"), SceneComponent->GetRelativeLocation().X);
            Component->SetNumberField(TEXT("relative_location_y"), SceneComponent->GetRelativeLocation().Y);
            Component->SetNumberField(TEXT("relative_location_z"), SceneComponent->GetRelativeLocation().Z);
            Component->SetNumberField(TEXT("relative_rotation_pitch"), SceneComponent->GetRelativeRotation().Pitch);
            Component->SetNumberField(TEXT("relative_rotation_yaw"), SceneComponent->GetRelativeRotation().Yaw);
            Component->SetNumberField(TEXT("relative_rotation_roll"), SceneComponent->GetRelativeRotation().Roll);
        }
        if (USkeletalMeshComponent* MeshComponent = Cast<USkeletalMeshComponent>(ComponentTemplate))
        {
            ++SkeletalMeshComponentCount;
            bHasCarMesh = bHasCarMesh || VariableName.Equals(TEXT("CarMesh"), ESearchCase::IgnoreCase);
            USkeletalMesh* SkeletalMesh = MeshComponent->GetSkeletalMeshAsset();
            const FString MeshPath = AssetPath(SkeletalMesh);
            Component->SetStringField(TEXT("skeletal_mesh"), MeshPath);
            bCarMeshUsesExpectedMesh = bCarMeshUsesExpectedMesh || (!ExpectedSkeletalMeshPath.IsEmpty() && MeshPath == ExpectedSkeletalMeshPath);

            TArray<TSharedPtr<FJsonValue>> MaterialSlots;
            const int32 MaterialCount = MeshComponent->GetNumMaterials();
            for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
            {
                UMaterialInterface* Material = MeshComponent->GetMaterial(MaterialIndex);
                TSharedRef<FJsonObject> Slot = MakeShared<FJsonObject>();
                Slot->SetNumberField(TEXT("index"), MaterialIndex);
                Slot->SetStringField(TEXT("material"), AssetPath(Material));
                MaterialSlots.Add(ObjectValue(Slot));
                if (MaterialIndex == 0 && !ExpectedPaintMaterialPath.IsEmpty() && AssetPath(Material) == ExpectedPaintMaterialPath)
                {
                    bCarMeshUsesPaintMaterial = true;
                }
            }
            Component->SetArrayField(TEXT("materials"), MaterialSlots);
        }
        if (UControlRigComponent* ControlRigComponent = Cast<UControlRigComponent>(ComponentTemplate))
        {
            ++ControlRigComponentCount;
            bHasControlRig = true;
            UClass* ControlRigClass = ControlRigComponent->ControlRigClass.Get();
            UObject* GeneratedBy = ControlRigClass ? ControlRigClass->ClassGeneratedBy : nullptr;
            const FString ControlRigBlueprintPath = AssetPath(GeneratedBy);
            Component->SetStringField(TEXT("control_rig_class"), IsValid(ControlRigClass) ? ControlRigClass->GetPathName() : FString());
            Component->SetStringField(TEXT("control_rig_blueprint"), ControlRigBlueprintPath);
            Component->SetBoolField(TEXT("update_rig_on_tick"), ControlRigComponent->bUpdateRigOnTick);
            Component->SetBoolField(TEXT("update_in_editor"), ControlRigComponent->bUpdateInEditor);
            bControlRigUsesExpectedClass = bControlRigUsesExpectedClass || (!ExpectedControlRigPath.IsEmpty() && ControlRigBlueprintPath == ExpectedControlRigPath);
        }
        if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(ComponentTemplate))
        {
            ++NiagaraComponentCount;
            bHasTailpipeNiagara = bHasTailpipeNiagara || VariableName.Equals(TEXT("TailpipeFireSparks"), ESearchCase::IgnoreCase);
            const FString NiagaraPath = AssetPath(NiagaraComponent->GetAsset());
            Component->SetStringField(TEXT("niagara_system"), NiagaraPath);
            bNiagaraUsesExpectedSystem = bNiagaraUsesExpectedSystem || (!ExpectedNiagaraPath.IsEmpty() && NiagaraPath == ExpectedNiagaraPath);
            bNiagaraUsesTailpipeSocket = bNiagaraUsesTailpipeSocket || (!ExpectedTailpipeSocket.IsEmpty() && Node->AttachToName.ToString() == ExpectedTailpipeSocket);
        }
        if (UAudioComponent* AudioComponent = Cast<UAudioComponent>(ComponentTemplate))
        {
            ++AudioComponentCount;
            Component->SetStringField(TEXT("sound"), AssetPath(AudioComponent->GetSound()));
            bHasEngineLoopAudio = bHasEngineLoopAudio || VariableName.Equals(TEXT("EngineLoopAudio"), ESearchCase::IgnoreCase);
            bHasAccelerationAudio = bHasAccelerationAudio || VariableName.Equals(TEXT("AccelerationAudio"), ESearchCase::IgnoreCase);
            bHasBrakeAudio = bHasBrakeAudio || VariableName.Equals(TEXT("BrakeAudio"), ESearchCase::IgnoreCase);
            bHasHardTurnAudio = bHasHardTurnAudio || VariableName.Equals(TEXT("HardTurnAudio"), ESearchCase::IgnoreCase);
        }
        if (UCodexVehicleShowcaseDriveComponent* DriveComponent = Cast<UCodexVehicleShowcaseDriveComponent>(ComponentTemplate))
        {
            ++RuntimeDriverComponentCount;
            bHasRuntimeDriver = true;
            Component->SetStringField(TEXT("drive_distance_control"), DriveComponent->DriveDistanceControlName.ToString());
            Component->SetStringField(TEXT("steer_control"), DriveComponent->SteerControlName.ToString());
            Component->SetNumberField(TEXT("wheel_radius_cm"), DriveComponent->WheelRadiusCm);
            Component->SetBoolField(TEXT("auto_preview_motion_when_stationary"), DriveComponent->bAutoPreviewMotionWhenStationary);
            Component->SetNumberField(TEXT("preview_drive_speed_cm_per_second"), DriveComponent->PreviewDriveSpeedCmPerSecond);
            Component->SetNumberField(TEXT("preview_steer_amplitude_degrees"), DriveComponent->PreviewSteerAmplitudeDegrees);
        }
        ComponentObjects.Add(ObjectValue(Component));
    }

    TSharedRef<FJsonObject> Components = MakeShared<FJsonObject>();
    Components->SetNumberField(TEXT("total_count"), Nodes.Num());
    Components->SetNumberField(TEXT("scene_component_count"), SceneComponentCount);
    Components->SetNumberField(TEXT("skeletal_mesh_component_count"), SkeletalMeshComponentCount);
    Components->SetNumberField(TEXT("control_rig_component_count"), ControlRigComponentCount);
    Components->SetNumberField(TEXT("niagara_component_count"), NiagaraComponentCount);
    Components->SetNumberField(TEXT("audio_component_count"), AudioComponentCount);
    Components->SetNumberField(TEXT("runtime_driver_component_count"), RuntimeDriverComponentCount);
    Components->SetArrayField(TEXT("items"), ComponentObjects);
    Object->SetObjectField(TEXT("components"), Components);

    auto Require = [&ContractFailures](const bool bCondition, const FString& Failure)
    {
        if (!bCondition)
        {
            ContractFailures.Add(Failure);
        }
    };

    if (bRequiresVehicleContract)
    {
        Require(Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()), TEXT("Blueprint generated class is not an Actor"));
        Require(Blueprint->Status.GetValue() != BS_Error, TEXT("Blueprint compile status is error"));
        Require(bHasCarMesh, TEXT("Missing CarMesh skeletal mesh component"));
        Require(bCarMeshUsesExpectedMesh, TEXT("CarMesh does not reference the expected from-scratch skeletal mesh"));
        Require(bCarMeshUsesPaintMaterial, TEXT("CarMesh material slot 0 does not reference the expected animated paint material"));
        Require(bHasControlRig, TEXT("Missing VehicleControlRig component"));
        Require(bControlRigUsesExpectedClass, TEXT("VehicleControlRig does not reference the expected Control Rig Blueprint generated class"));
        Require(bHasTailpipeNiagara, TEXT("Missing TailpipeFireSparks Niagara component"));
        Require(bNiagaraUsesExpectedSystem, TEXT("TailpipeFireSparks does not reference the expected Niagara system"));
        Require(bNiagaraUsesTailpipeSocket, TEXT("TailpipeFireSparks is not attached to the expected tailpipe socket"));
        Require(bHasRuntimeDriver, TEXT("Missing runtime drive component that applies movement to Control Rig controls"));
        Require(bHasEngineLoopAudio && bHasAccelerationAudio && bHasBrakeAudio && bHasHardTurnAudio, TEXT("Missing one or more required vehicle audio components"));
    }

    TSharedRef<FJsonObject> Contract = MakeShared<FJsonObject>();
    Contract->SetStringField(TEXT("status"), ContractFailures.Num() == 0 ? TEXT("checked") : TEXT("failed"));
    Contract->SetBoolField(TEXT("ready"), ContractFailures.Num() == 0);
    Contract->SetArrayField(TEXT("failures"), StringArray(ContractFailures));
    Contract->SetBoolField(TEXT("has_car_mesh"), bHasCarMesh);
    Contract->SetBoolField(TEXT("car_mesh_uses_expected_mesh"), bCarMeshUsesExpectedMesh);
    Contract->SetBoolField(TEXT("car_mesh_uses_paint_material"), bCarMeshUsesPaintMaterial);
    Contract->SetBoolField(TEXT("has_control_rig"), bHasControlRig);
    Contract->SetBoolField(TEXT("control_rig_uses_expected_class"), bControlRigUsesExpectedClass);
    Contract->SetBoolField(TEXT("has_tailpipe_niagara"), bHasTailpipeNiagara);
    Contract->SetBoolField(TEXT("niagara_uses_expected_system"), bNiagaraUsesExpectedSystem);
    Contract->SetBoolField(TEXT("niagara_uses_tailpipe_socket"), bNiagaraUsesTailpipeSocket);
    Contract->SetBoolField(TEXT("has_runtime_driver"), bHasRuntimeDriver);
    Contract->SetBoolField(TEXT("has_all_audio_components"), bHasEngineLoopAudio && bHasAccelerationAudio && bHasBrakeAudio && bHasHardTurnAudio);
    Object->SetObjectField(TEXT("vehicle_showcase_contract"), Contract);

    Object->SetBoolField(TEXT("ready"), ContractFailures.Num() == 0 && Blueprint->GeneratedClass && Blueprint->Status.GetValue() != BS_Error);
    Object->SetStringField(TEXT("status"), ContractFailures.Num() == 0 ? TEXT("extracted") : TEXT("failed"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::ConfigureDomainSmokeWidgetJson(UObject* Asset)
{
    if (!IsValid(Asset))
    {
        return WriteJson(ErrorObject(TEXT("widgets_ui"), FString(), TEXT("asset is not valid")));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* Tree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!Tree)
    {
        return WriteJson(ErrorObject(TEXT("widgets_ui"), AssetPath(Asset), TEXT("Widget blueprint generated class or widget tree archetype was unavailable")));
    }

    TArray<UWidget*> Widgets;
    Tree->GetAllWidgets(Widgets);
    TArray<TSharedPtr<FJsonValue>> Changes;
    int32 TextWidgetCount = 0;
    int32 ChangedTextWidgetCount = 0;

    for (UWidget* Widget : Widgets)
    {
        UTextBlock* TextBlock = Cast<UTextBlock>(Widget);
        if (!IsValid(TextBlock))
        {
            continue;
        }
        ++TextWidgetCount;
        const FString CurrentText = TextBlock->GetText().ToString().TrimStartAndEnd();
        if (!CurrentText.IsEmpty())
        {
            continue;
        }

        const FString ReplacementText = FString::Printf(TEXT("Codex %s"), *TextBlock->GetName());
        TextBlock->Modify();
        TextBlock->SetText(FText::FromString(ReplacementText));
        ++ChangedTextWidgetCount;

        TSharedRef<FJsonObject> Change = MakeShared<FJsonObject>();
        Change->SetStringField(TEXT("widget"), TextBlock->GetName());
        Change->SetStringField(TEXT("text"), ReplacementText);
        Changes.Add(ObjectValue(Change));
    }

    if (ChangedTextWidgetCount > 0)
    {
        Tree->Modify();
        Asset->Modify();
        Asset->MarkPackageDirty();
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("widgets_ui"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Asset));
    Object->SetStringField(TEXT("asset_class"), Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("generated_class"), GeneratedClass ? GeneratedClass->GetPathName() : FString());
    Object->SetStringField(TEXT("status"), TEXT("passed"));
    Object->SetNumberField(TEXT("widget_count"), Widgets.Num());
    Object->SetNumberField(TEXT("text_widget_count"), TextWidgetCount);
    Object->SetNumberField(TEXT("changed_text_widget_count"), ChangedTextWidgetCount);
    Object->SetArrayField(TEXT("changes"), Changes);
    Object->SetStringField(TEXT("method"), TEXT("domain_smoke_widget_text_seed"));
    return WriteJson(Object);
}

TSharedRef<FJsonObject> CodexRenderActorBlueprintPreviewImage(UObject* Asset, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("actor_blueprint_lit_preview_scene"), AssetPathText, TEXT("assembled_vehicle_preview"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + generated Actor Blueprint instance + USceneCaptureComponent2D"));
    Image->SetStringField(TEXT("source"), TEXT("Live editor preview scene with a transient generated Actor Blueprint instance, real component templates, Control Rig control samples, Niagara activation, and UE scene capture"));
    Image->SetBoolField(TEXT("uses_generated_actor_instance"), true);
    Image->SetBoolField(TEXT("uses_scene_capture_component"), true);

    auto Fail = [&Image](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Reason);
        return Image;
    };

    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!IsValid(Blueprint) || !Blueprint->GeneratedClass || !Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
    {
        return Fail(TEXT("Asset is not a compiled Actor Blueprint"));
    }
    if (OutputDir.IsEmpty())
    {
        return Fail(TEXT("No observation_output_dir was provided"));
    }
    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Actor Blueprint preview rendering requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        return Fail(TEXT("UE editor preview-scene rendering is not available in this runtime"));
    }
    if (!GIsRHIInitialized)
    {
        return Fail(TEXT("RHI is not initialized for Actor Blueprint preview-scene rendering"));
    }

    constexpr uint32 PreviewSize = 960;
    constexpr float FrameDelta = 1.0f / 24.0f;

    const FName RenderTargetName = MakeUniqueObjectName(GetTransientPackage(), UTextureRenderTarget2D::StaticClass(), TEXT("CodexActorBlueprintPreviewRT"));
    UTextureRenderTarget2D* RenderTargetTexture = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), RenderTargetName, RF_Transient);
    if (!RenderTargetTexture)
    {
        return Fail(TEXT("Failed to create transient Actor Blueprint preview render target"));
    }
    const FLinearColor PreviewBackgroundColor(0.070f, 0.074f, 0.084f, 1.0f);
    RenderTargetTexture->ClearColor = PreviewBackgroundColor;
    RenderTargetTexture->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8_SRGB;
    RenderTargetTexture->TargetGamma = GEngine ? GEngine->GetDisplayGamma() : 2.2f;
    RenderTargetTexture->InitAutoFormat(PreviewSize, PreviewSize);
    RenderTargetTexture->UpdateResourceImmediate(true);
    RenderTargetTexture->AddToRoot();

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview render target resource was unavailable"));
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    TSharedPtr<FAdvancedPreviewScene> PreviewScene = MakeShareable(new FAdvancedPreviewScene(FPreviewScene::ConstructionValues()));
    UWorld* PreviewWorld = PreviewScene->GetWorld();
    if (!PreviewWorld)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview scene world was unavailable"));
    }
    PreviewScene->SetFloorVisibility(false);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.ObjectFlags = RF_Transient;
    SpawnParameters.Name = MakeUniqueObjectName(PreviewWorld, Blueprint->GeneratedClass, TEXT("CodexActorBlueprintPreview"));
    AActor* PreviewActor = PreviewWorld->SpawnActor<AActor>(Blueprint->GeneratedClass, FTransform::Identity, SpawnParameters);
    if (!IsValid(PreviewActor))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to spawn a transient instance of the Actor Blueprint in the preview scene"));
    }
    PreviewActor->RegisterAllComponents();

    TArray<USkeletalMeshComponent*> MeshComponents;
    PreviewActor->GetComponents(MeshComponents);
    TArray<UControlRigComponent*> ControlRigComponents;
    PreviewActor->GetComponents(ControlRigComponents);
    TArray<TSharedPtr<FJsonValue>> MeshMaterialReports;
    int32 SynchronouslyCompiledMaterialCount = 0;
    auto PrecompileMaterialForActorPreview = [&SynchronouslyCompiledMaterialCount](UMaterialInterface* MaterialInterface, const EMaterialUsage Usage) -> bool
    {
        if (!IsValid(MaterialInterface))
        {
            return false;
        }
        const bool bUsagePass = MaterialInterface->CheckMaterialUsage_Concurrent(Usage);
        if (UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
        {
            BaseMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
            ++SynchronouslyCompiledMaterialCount;
        }
        return bUsagePass;
    };
    for (USkeletalMeshComponent* MeshComponent : MeshComponents)
    {
        if (!IsValid(MeshComponent))
        {
            continue;
        }
        const int32 MaterialCount = MeshComponent->GetNumMaterials();
        for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
        {
            UMaterialInterface* MaterialInterface = MeshComponent->GetMaterial(MaterialIndex);
            const bool bSkeletalUsagePass = PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_SkeletalMesh);
            TSharedRef<FJsonObject> MaterialReport = MakeShared<FJsonObject>();
            MaterialReport->SetStringField(TEXT("component"), MeshComponent->GetName());
            MaterialReport->SetNumberField(TEXT("index"), MaterialIndex);
            MaterialReport->SetStringField(TEXT("material"), IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString());
            MaterialReport->SetBoolField(TEXT("check_usage_skeletal_mesh"), bSkeletalUsagePass);
            if (UMaterial* BaseMaterial = IsValid(MaterialInterface) ? MaterialInterface->GetMaterial() : nullptr)
            {
                MaterialReport->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
            }
            MeshMaterialReports.Add(ObjectValue(MaterialReport));
        }
    }
    for (UControlRigComponent* ControlRigComponent : ControlRigComponents)
    {
        if (!IsValid(ControlRigComponent))
        {
            continue;
        }
        if (MeshComponents.Num() > 0 && IsValid(MeshComponents[0]))
        {
            ControlRigComponent->Initialize();
            ControlRigComponent->ClearMappedElements();
            ControlRigComponent->AddMappedCompleteSkeletalMesh(MeshComponents[0], EControlRigComponentMapDirection::Output);
        }
        ControlRigComponent->SetControlFloat(TEXT("DriveDistanceCm"), 160.0f);
        ControlRigComponent->SetControlFloat(TEXT("SteerDegrees"), 24.0f);
        ControlRigComponent->Update(FrameDelta);
    }

    TArray<UNiagaraComponent*> NiagaraComponents;
    PreviewActor->GetComponents(NiagaraComponents);
    for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
    {
        if (IsValid(NiagaraComponent))
        {
            NiagaraComponent->SetAllowScalability(false);
            NiagaraComponent->SetForceSolo(true);
            NiagaraComponent->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
            NiagaraComponent->SetSeekDelta(static_cast<float>(FrameDelta));
            NiagaraComponent->SetLockDesiredAgeDeltaTimeToSeekDelta(true);
            NiagaraComponent->SetCanRenderWhileSeeking(true);
            NiagaraComponent->SetRenderingEnabled(true);
            NiagaraComponent->SetVisibility(true, true);
            NiagaraComponent->SetHiddenInGame(false);
            if (UNiagaraSystem* NiagaraSystem = NiagaraComponent->GetAsset())
            {
                for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
                {
                    if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
                    {
                        if (const UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter())
                        {
                            for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
                            {
                                TArray<UMaterialInterface*> UsedMaterials;
                                Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                                for (UMaterialInterface* MaterialInterface : UsedMaterials)
                                {
                                    PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraMeshParticles);
                                    PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraSprites);
                                }
                            }
                        }
                        continue;
                    }

                    if (FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData())
                    {
                        for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
                        {
                            TArray<UMaterialInterface*> UsedMaterials;
                            Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                            for (UMaterialInterface* MaterialInterface : UsedMaterials)
                            {
                                PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraMeshParticles);
                                PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraSprites);
                            }
                        }
                    }
                }
            }
            NiagaraComponent->SetAutoActivate(true);
            NiagaraComponent->Activate(true);
            NiagaraComponent->TickComponent(FrameDelta, LEVELTICK_All, nullptr);
        }
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    FlushRenderingCommands();

    auto DriveNiagaraComponentsToTime = [&NiagaraComponents, PreviewWorld](const double SampleTimeSeconds, const double DeltaSeconds) -> void
    {
        if (!PreviewWorld)
        {
            return;
        }

        const float DeltaTime = static_cast<float>(DeltaSeconds);
        const float SampleTime = static_cast<float>(SampleTimeSeconds);
        PreviewWorld->TimeSeconds = SampleTime;
        PreviewWorld->UnpausedTimeSeconds = SampleTime;
        PreviewWorld->RealTimeSeconds = SampleTime;
        PreviewWorld->DeltaRealTimeSeconds = DeltaTime;
        PreviewWorld->DeltaTimeSeconds = DeltaTime;

        for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
        {
            if (!IsValid(NiagaraComponent))
            {
                continue;
            }
            if (!NiagaraComponent->IsActive() || SampleTimeSeconds + UE_SMALL_NUMBER < NiagaraComponent->GetDesiredAge())
            {
                NiagaraComponent->ReinitializeSystem();
                NiagaraComponent->Activate(true);
            }
            NiagaraComponent->SetSeekDelta(DeltaTime);
            NiagaraComponent->SeekToDesiredAge(SampleTime);
            NiagaraComponent->TickComponent(DeltaTime, LEVELTICK_All, nullptr);
            NiagaraComponent->SetLastRenderTime(SampleTime);
            if (FNiagaraSystemInstanceControllerPtr Controller = NiagaraComponent->GetSystemInstanceController())
            {
                if (Controller->IsValid())
                {
                    Controller->SetForceSolo(true);
                    Controller->SetPaused(false);
                    Controller->SetLastRenderTime(SampleTime);
                }
            }
            NiagaraComponent->UpdateBounds();
            NiagaraComponent->MarkRenderDynamicDataDirty();
        }

        PreviewWorld->SendAllEndOfFrameUpdates();
        if (FNiagaraWorldManager* WorldManager = FNiagaraWorldManager::Get(PreviewWorld))
        {
            WorldManager->FlushComputeAndDeferredQueues(false);
        }
        FlushRenderingCommands();
    };

    for (int32 TickIndex = 0; TickIndex < 12; ++TickIndex)
    {
        const double SampleTimeSeconds = static_cast<double>(TickIndex + 1) * static_cast<double>(FrameDelta);
        PreviewWorld->Tick(LEVELTICK_All, FrameDelta);
        DriveNiagaraComponentsToTime(SampleTimeSeconds, FrameDelta);
        for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
        {
            if (IsValid(NiagaraComponent))
            {
                NiagaraComponent->TickComponent(FrameDelta, LEVELTICK_All, nullptr);
            }
        }
        for (UControlRigComponent* ControlRigComponent : ControlRigComponents)
        {
            if (IsValid(ControlRigComponent))
            {
                ControlRigComponent->Update(FrameDelta);
            }
        }
    }

    PreviewActor->UpdateComponentTransforms();
    FBox Bounds(EForceInit::ForceInit);
    for (USkeletalMeshComponent* MeshComponent : MeshComponents)
    {
        if (IsValid(MeshComponent))
        {
            Bounds += MeshComponent->Bounds.GetBox();
        }
    }
    int32 PrimitiveComponentCount = 0;
    TArray<UPrimitiveComponent*> PrimitiveComponents;
    PreviewActor->GetComponents(PrimitiveComponents);
    if (!Bounds.IsValid)
    {
        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!IsValid(PrimitiveComponent))
            {
                continue;
            }
            Bounds += PrimitiveComponent->Bounds.GetBox();
        }
    }
    for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
    {
        if (IsValid(PrimitiveComponent))
        {
            PrimitiveComponent->SetVisibility(true, true);
            PrimitiveComponent->SetHiddenInGame(false);
            PrimitiveComponent->MarkRenderStateDirty();
