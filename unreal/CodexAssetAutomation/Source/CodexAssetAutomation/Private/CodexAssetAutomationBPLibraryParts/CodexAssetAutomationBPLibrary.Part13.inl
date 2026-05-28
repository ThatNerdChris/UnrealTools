
    // UNiagaraStatelessEmitter::AddRenderer resets renderer bindings to CDO defaults.
    // Re-apply explicit particle bindings afterwards so reload validation and runtime draw data agree.
    Renderer->PositionBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_POSITION);
    Renderer->ColorBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_COLOR);
    Renderer->VelocityBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VELOCITY);
    Renderer->MeshOrientationBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MESH_ORIENTATION);
    Renderer->ScaleBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SCALE);
    Renderer->SubImageIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SUB_IMAGE_INDEX);
    Renderer->DynamicMaterialBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM);
    Renderer->DynamicMaterial1Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_1);
    Renderer->DynamicMaterial2Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_2);
    Renderer->DynamicMaterial3Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_3);
    Renderer->MaterialRandomBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MATERIAL_RANDOM);
    Renderer->NormalizedAgeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_NORMALIZED_AGE);
    Renderer->CameraOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_CAMERA_OFFSET);
    Renderer->RendererVisibilityTagBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VISIBILITY_TAG);
    Renderer->MeshIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MESH_INDEX);
    Renderer->CustomSortingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_AGE);
    Renderer->UpdateMICs();
#if WITH_EDITOR
    Renderer->CheckMaterialUsage();
    Renderer->OnMeshChanged();
    Renderer->PostEditChange();
    StatelessEmitter->PostEditChange();
#endif

    UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
        GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UNiagaraEmitter::StaticClass(), FName(*EmitterName)),
        RF_Transactional);
    if (!IsValid(EmptyEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless mesh emitter: %s"), *EmitterName);
        return false;
    }
    UNiagaraEmitterFactoryNew::InitializeEmitter(EmptyEmitter, false);
    EmptyEmitter->SetUniqueEmitterName(EmitterName);
    EmptyEmitter->bIsInheritable = false;

    const FGuid AddedEmitterId = FNiagaraEditorUtilities::AddEmitterToSystem(
        *NiagaraSystem,
        *EmptyEmitter,
        FGuid(),
        true);
    if (!AddedEmitterId.IsValid() || NiagaraSystem->GetNumEmitters() == 0)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add Niagara stateless mesh emitter to system: %s"), *EmitterName);
        return false;
    }

    FNiagaraEmitterHandle* AddedHandle = nullptr;
    for (FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
    {
        if (Handle.GetId() == AddedEmitterId)
        {
            AddedHandle = &Handle;
            break;
        }
    }
    if (AddedHandle == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Niagara system did not expose newly-added mesh emitter handle: %s"), *AddedEmitterId.ToString(EGuidFormats::DigitsWithHyphens));
        return false;
    }
    AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
    AddedHandle->SetStatelessEmitter(StatelessEmitter);
    AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
    return true;
}

UNiagaraSystem* CodexAuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString EmitterMode = TEXT("empty");
    Operation->TryGetStringField(TEXT("emitter_mode"), EmitterMode);
    EmitterMode = EmitterMode.TrimStartAndEnd();
    if (EmitterMode.IsEmpty())
    {
        EmitterMode = TEXT("empty");
    }

    FString EmitterName = TEXT("CodexSprite");
    Operation->TryGetStringField(TEXT("emitter_name"), EmitterName);
    EmitterName = EmitterName.TrimStartAndEnd();
    if (EmitterName.IsEmpty())
    {
        EmitterName = TEXT("CodexSprite");
    }

    FString EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    Operation->TryGetStringField(TEXT("emitter_template"), EmitterTemplatePath);
    EmitterTemplatePath = EmitterTemplatePath.TrimStartAndEnd();
    if (EmitterTemplatePath.IsEmpty())
    {
        EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    }

    FString RendererMaterialPath;
    Operation->TryGetStringField(TEXT("renderer_material"), RendererMaterialPath);
    RendererMaterialPath = RendererMaterialPath.TrimStartAndEnd();

    const bool bIsMagentaMeshFireTrail = EmitterMode.Equals(TEXT("magenta-fire-trail-mesh"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("magenta-fire-sparks-mesh"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("codex-magenta-fire-trail-mesh"), ESearchCase::IgnoreCase);
    const bool bIsMagentaFireTrail = EmitterMode.Equals(TEXT("magenta-fire-trail"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("magenta-fire-sparks"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("codex-magenta-fire-trail"), ESearchCase::IgnoreCase)
        || bIsMagentaMeshFireTrail;

    const bool bRequiresNonEmptyEmitter = bIsMagentaFireTrail
        || EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase);

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UNiagaraSystem::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!CodexMoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
        {
            return nullptr;
        }
        ExistingObject = nullptr;
    }

    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(ExistingObject);
    const bool bCreated = NiagaraSystem == nullptr;
    if (NiagaraSystem == nullptr)
    {
        NiagaraSystem = NewObject<UNiagaraSystem>(
            Package,
            UNiagaraSystem::StaticClass(),
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional);
        if (IsValid(NiagaraSystem))
        {
            UNiagaraSystemFactoryNew::InitializeSystem(NiagaraSystem, bRequiresNonEmptyEmitter);
        }
    }
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara system: %s"), *AssetPathText);
        return nullptr;
    }

    NiagaraSystem->Modify();

    bool bAuthoredStatelessEmitter = false;
    if (bIsMagentaFireTrail)
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UMaterialInterface* RendererMaterial = CodexResolveNiagaraRendererMaterial(RendererMaterialPath, OutFailureReason);
            if (!IsValid(RendererMaterial))
            {
                return nullptr;
            }

            const bool bUsingDefaultEmitterName = EmitterName.Equals(TEXT("CodexSprite"), ESearchCase::CaseSensitive);
            const FString FlameEmitterName = bUsingDefaultEmitterName ? TEXT("MagentaFlamePlumes") : FString::Printf(TEXT("%s_Flames"), *EmitterName);
            const FString SparkEmitterName = bUsingDefaultEmitterName ? TEXT("MagentaSparkStreaks") : FString::Printf(TEXT("%s_Sparks"), *EmitterName);
            if (bIsMagentaMeshFireTrail)
            {
                FString FlameMeshPath;
                Operation->TryGetStringField(TEXT("flame_mesh"), FlameMeshPath);
                FString SparkMeshPath;
                Operation->TryGetStringField(TEXT("spark_mesh"), SparkMeshPath);
                UStaticMesh* FlameMesh = CodexLoadStaticMeshFromPath(FlameMeshPath, OutFailureReason);
                if (!IsValid(FlameMesh))
                {
                    return nullptr;
                }
                UStaticMesh* SparkMesh = CodexLoadStaticMeshFromPath(SparkMeshPath, OutFailureReason);
                if (!IsValid(SparkMesh))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessMeshEmitterToSystem(NiagaraSystem, FlameEmitterName, RendererMaterial, FlameMesh, 145.0f, false, OutFailureReason))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessMeshEmitterToSystem(NiagaraSystem, SparkEmitterName, RendererMaterial, SparkMesh, 135.0f, true, OutFailureReason))
                {
                    return nullptr;
                }
            }
            else
            {
                if (!CodexAddStatelessSpriteEmitterToSystem(NiagaraSystem, FlameEmitterName, RendererMaterial, 165.0f, false, OutFailureReason))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessSpriteEmitterToSystem(NiagaraSystem, SparkEmitterName, RendererMaterial, 115.0f, true, OutFailureReason))
                {
                    return nullptr;
                }
            }
            bAuthoredStatelessEmitter = true;
        }

        NiagaraSystem->bFixedBounds = true;
        NiagaraSystem->SetFixedBounds(FBox(FVector(-620.0, -220.0, -100.0), FVector(190.0, 220.0, 380.0)));
        if (Package != nullptr)
        {
            Package->GetMetaData().SetValue(NiagaraSystem, TEXT("CodexNiagaraStyle"), bIsMagentaMeshFireTrail ? TEXT("magenta_fire_trail_two_emitter_stateless_mesh") : TEXT("magenta_fire_trail_two_emitter_stateless_sprite"));
        }
        if (NiagaraSystem->GetNumEmitters() < 2)
        {
            OutFailureReason = FString::Printf(TEXT("Magenta fire trail requires at least two emitters after authoring, but found %d."), NiagaraSystem->GetNumEmitters());
            return nullptr;
        }
    }
    else if (EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase))
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
                NiagaraSystem,
                TEXT("StatelessEmitter"),
                RF_Transactional);
            if (!IsValid(StatelessEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless sprite emitter: %s"), *EmitterName);
                return nullptr;
            }

            StatelessEmitter->SetUniqueEmitterName(*EmitterName);

            FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
            SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
            SpawnInfo.Rate = FNiagaraDistributionRangeFloat(60.0f);
            SpawnInfo.bEnabled = true;

            UClass* TemplateClass = FindObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraStatelessEmitterDefault"));
            if (!TemplateClass)
            {
                TemplateClass = LoadObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraStatelessEmitterDefault"));
            }
            UNiagaraStatelessEmitterTemplate* EmitterTemplate = TemplateClass
                ? Cast<UNiagaraStatelessEmitterTemplate>(TemplateClass->GetDefaultObject())
                : nullptr;
            if (!IsValid(EmitterTemplate))
            {
                OutFailureReason = TEXT("Niagara stateless default emitter template class could not be resolved: /Script/Niagara.NiagaraStatelessEmitterDefault");
                return nullptr;
            }
            StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

            UNiagaraSpriteRendererProperties* Renderer = NewObject<UNiagaraSpriteRendererProperties>(
                StatelessEmitter,
                TEXT("Renderer"),
                RF_Transactional);
            if (!IsValid(Renderer))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara sprite renderer for emitter: %s"), *EmitterName);
                return nullptr;
            }

            UMaterialInterface* RendererMaterial = nullptr;
            if (!RendererMaterialPath.IsEmpty())
            {
                FString NormalizedRendererMaterialPath = RendererMaterialPath;
                if (!NormalizedRendererMaterialPath.Contains(TEXT(".")) && NormalizedRendererMaterialPath.StartsWith(TEXT("/")))
                {
                    NormalizedRendererMaterialPath = FString::Printf(
                        TEXT("%s.%s"),
                        *NormalizedRendererMaterialPath,
                        *FPackageName::GetShortName(NormalizedRendererMaterialPath));
                }
                RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(NormalizedRendererMaterialPath).TryLoad());
                if (!IsValid(RendererMaterial))
                {
                    RendererMaterial = LoadObject<UMaterialInterface>(nullptr, *NormalizedRendererMaterialPath);
                }
                if (!IsValid(RendererMaterial))
                {
                    OutFailureReason = FString::Printf(TEXT("Niagara renderer material could not be loaded: %s"), *RendererMaterialPath);
                    return nullptr;
                }
            }
            if (!IsValid(RendererMaterial))
            {
                RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(TEXT("Material'/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial'")).TryLoad());
            }
            Renderer->Material = RendererMaterial;
            if (!IsValid(Renderer->Material))
            {
                OutFailureReason = TEXT("Niagara default sprite material could not be loaded: /Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial");
                return nullptr;
            }
            StatelessEmitter->AddRenderer(Renderer, FGuid());

            UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
                GetTransientPackage(),
                *EmitterName,
                RF_Transactional);
            if (!IsValid(EmptyEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless sprite emitter: %s"), *EmitterName);
                return nullptr;
            }
            UNiagaraEmitterFactoryNew::InitializeEmitter(EmptyEmitter, false);
            EmptyEmitter->SetUniqueEmitterName(EmitterName);
            EmptyEmitter->bIsInheritable = false;

            const FGuid AddedEmitterId = FNiagaraEditorUtilities::AddEmitterToSystem(
                *NiagaraSystem,
                *EmptyEmitter,
                FGuid(),
                true);
            if (!AddedEmitterId.IsValid() || NiagaraSystem->GetNumEmitters() == 0)
            {
                OutFailureReason = FString::Printf(TEXT("Failed to add Niagara stateless sprite emitter to system: %s"), *EmitterName);
                return nullptr;
            }

            FNiagaraEmitterHandle* AddedHandle = nullptr;
            for (FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
            {
                if (Handle.GetId() == AddedEmitterId)
                {
                    AddedHandle = &Handle;
                    break;
                }
            }
            if (AddedHandle == nullptr)
            {
                OutFailureReason = FString::Printf(TEXT("Niagara system did not expose newly-added emitter handle: %s"), *AddedEmitterId.ToString(EGuidFormats::DigitsWithHyphens));
                return nullptr;
            }
            AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
            AddedHandle->SetStatelessEmitter(StatelessEmitter);
            AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
            bAuthoredStatelessEmitter = true;
        }
    }
    else if (EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase))
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UNiagaraEmitter* TemplateEmitter = Cast<UNiagaraEmitter>(FSoftObjectPath(EmitterTemplatePath).TryLoad());
            if (!IsValid(TemplateEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Niagara emitter template could not be loaded: %s"), *EmitterTemplatePath);
                return nullptr;
            }

            const FGuid AddedEmitterId = FNiagaraEditorUtilities::AddEmitterToSystem(
                *NiagaraSystem,
                *TemplateEmitter,
                TemplateEmitter->GetExposedVersion().VersionGuid,
                true);
            if (!AddedEmitterId.IsValid() || NiagaraSystem->GetNumEmitters() == 0)
            {
                OutFailureReason = FString::Printf(TEXT("Failed to add Niagara emitter template to system: %s"), *EmitterTemplatePath);
                return nullptr;
            }

            FNiagaraEmitterHandle& AddedHandle = NiagaraSystem->GetEmitterHandles().Last();
            AddedHandle.SetName(FName(*EmitterName), *NiagaraSystem);
        }
    }
    else if (!EmitterMode.Equals(TEXT("empty"), ESearchCase::IgnoreCase))
    {
        OutFailureReason = FString::Printf(TEXT("Unsupported Niagara emitter_mode '%s'. Supported modes are magenta-fire-trail, magenta-fire-trail-mesh, default-sprite, stateless-sprite, template, and empty."), *EmitterMode);
        return nullptr;
    }

    if (!bAuthoredStatelessEmitter)
    {
        NiagaraSystem->RequestCompile(false);
        NiagaraSystem->WaitForCompilationComplete();
    }
    if (bRequiresNonEmptyEmitter && NiagaraSystem->GetNumEmitters() == 0)
    {
        OutFailureReason = FString::Printf(TEXT("Niagara system has zero emitters after authoring mode '%s'."), *EmitterMode);
        return nullptr;
    }

    NiagaraSystem->PostEditChange();
    NiagaraSystem->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(NiagaraSystem);
    }
    return NiagaraSystem;
}

void CodexAddAuthoredOperationRecord(
    TArray<TSharedPtr<FJsonValue>>& Operations,
    const FString& OperationName,
    UObject* Asset,
    const bool bSaved)
{
    TSharedRef<FJsonObject> Record = MakeShared<FJsonObject>();
    Record->SetStringField(TEXT("operation"), OperationName);
    Record->SetStringField(TEXT("asset_path"), AssetPath(Asset));
    Record->SetStringField(TEXT("class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Record->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Record->SetBoolField(TEXT("saved"), bSaved);
    if (UPackage* Package = IsValid(Asset) ? Asset->GetOutermost() : nullptr)
    {
        Record->SetStringField(TEXT("package"), Package->GetName());
        if (FPackageName::IsValidLongPackageName(Package->GetName()))
        {
            Record->SetStringField(TEXT("package_file"), FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension()));
        }
    }
    if (UMaterial* Material = Cast<UMaterial>(Asset))
    {
        Record->SetObjectField(TEXT("graph_after_authoring"), BuildMaterialGraphObject(Material));
    }
    if (UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset))
    {
        Record->SetObjectField(TEXT("graph_after_authoring"), BuildMaterialFunctionGraphObject(MaterialFunction));
    }
    if (UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset))
    {
        TArray<TSharedPtr<FJsonValue>> Emitters;
        for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
        {
            TSharedRef<FJsonObject> Emitter = MakeShared<FJsonObject>();
            Emitter->SetStringField(TEXT("name"), Handle.GetName().ToString());
            Emitter->SetStringField(TEXT("id"), Handle.GetId().ToString(EGuidFormats::DigitsWithHyphens));
            Emitter->SetStringField(TEXT("mode"), EnumToString(Handle.GetEmitterMode()));
            Emitter->SetBoolField(TEXT("enabled"), Handle.GetIsEnabled());
            Emitters.Add(ObjectValue(Emitter));
        }
        Record->SetNumberField(TEXT("emitter_count_after_authoring"), NiagaraSystem->GetNumEmitters());
        Record->SetArrayField(TEXT("emitters_after_authoring"), Emitters);
    }
    Operations.Add(ObjectValue(Record));
}
}

FString UCodexAssetAutomationBPLibrary::GetPluginCapabilityJson()
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("plugin"), TEXT("CodexAssetAutomation"));
    Object->SetStringField(TEXT("schema_version"), TEXT("1.0.0"));
    Object->SetBoolField(TEXT("deterministic_unknown_is_pass"), false);
    Object->SetBoolField(TEXT("static_mesh_deep_topology_extractor"), true);
    Object->SetBoolField(TEXT("texture_format_extractor"), true);
    Object->SetBoolField(TEXT("material_graph_extractor"), true);
    Object->SetBoolField(TEXT("material_function_graph_extractor"), true);
    Object->SetBoolField(TEXT("material_function_authoring"), true);
    Object->SetBoolField(TEXT("material_layer_function_authoring"), true);
    Object->SetBoolField(TEXT("material_layer_blend_function_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_function_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_function_fresh_reload_validation"), true);
    Object->SetBoolField(TEXT("commandlet_material_function_graph_validation"), false);
    Object->SetBoolField(TEXT("material_function_fresh_commandlet_reload_persistence"), false);
    Object->SetBoolField(TEXT("material_function_export_ready"), false);
    Object->SetStringField(TEXT("material_function_runtime_note"), TEXT("UE 5.7 live editor can author and reload material-function graphs; commandlet graph extraction is not a valid production gate because stock engine material functions also expose empty expression graphs in commandlet validation. Direct host export to UEFN Content is proven; export-ready remains false until UEFN Python ingestion loads generated material-function packages."));
    Object->SetBoolField(TEXT("material_compile_extractor"), true);
    Object->SetBoolField(TEXT("material_property_analysis_extractor"), true);
    Object->SetBoolField(TEXT("material_graph_observation"), true);
    Object->SetBoolField(TEXT("material_function_graph_observation"), true);
    Object->SetBoolField(TEXT("material_preview_thumbnail_observation"), true);
    Object->SetBoolField(TEXT("material_preview_scene_observation"), true);
    Object->SetBoolField(TEXT("material_instance_parameter_observation"), true);
    Object->SetBoolField(TEXT("material_instance_parent_preview_comparison"), true);
    Object->SetBoolField(TEXT("skeletal_reflection_extractor"), true);
    Object->SetBoolField(TEXT("animation_reflection_extractor"), true);
    Object->SetBoolField(TEXT("control_rig_reflection_extractor"), true);
    Object->SetBoolField(TEXT("niagara_reflection_extractor"), true);
    Object->SetBoolField(TEXT("audio_reflection_extractor"), true);
    Object->SetBoolField(TEXT("widget_reflection_extractor"), true);
    Object->SetBoolField(TEXT("skeletal_skin_weight_extractor"), true);
    Object->SetBoolField(TEXT("animation_root_track_sampler"), true);
    Object->SetBoolField(TEXT("control_rig_generated_class_smoke_tester"), true);
    Object->SetBoolField(TEXT("control_rig_runtime_evaluator"), true);
    Object->SetBoolField(TEXT("control_rig_no_op_golden_pose_comparison"), true);
    Object->SetBoolField(TEXT("control_rig_rigvm_graph_inspector"), true);
    Object->SetBoolField(TEXT("control_rig_expected_set_transform_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_expected_set_transform_pose_comparison"), true);
    Object->SetBoolField(TEXT("control_rig_hierarchy_observation"), true);
    Object->SetBoolField(TEXT("control_rig_runtime_pose_observation"), true);
    Object->SetBoolField(TEXT("niagara_empty_system_static_extractor"), true);
    Object->SetBoolField(TEXT("niagara_emitter_renderer_extractor"), true);
    Object->SetBoolField(TEXT("niagara_spawn_rate_rapid_iteration_extractor"), true);
    Object->SetBoolField(TEXT("widget_static_tree_extractor"), true);
    Object->SetBoolField(TEXT("live_editor_material_authoring_bridge"), true);
    Object->SetBoolField(TEXT("live_editor_texture_material_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_instance_texture_overrides"), true);
    Object->SetBoolField(TEXT("niagara_graph_extractor"), false);
    Object->SetBoolField(TEXT("control_rig_pose_tester"), true);
    Object->SetStringField(TEXT("status"), TEXT("production_extractors_available_with_explicit_unknowns"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildUnknownValidatorJson(const FString& Domain, const FString& AssetPath, const FString& Reason)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), Domain);
    Object->SetStringField(TEXT("asset_path"), AssetPath);
    Object->SetStringField(TEXT("status"), TEXT("unknown"));
    Object->SetBoolField(TEXT("ready"), false);
    Object->SetStringField(TEXT("reason"), Reason);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildStaticMeshDeepReportJson(UObject* Asset)
{
    UStaticMesh* StaticMesh = Cast<UStaticMesh>(Asset);
    if (!StaticMesh)
    {
        return WriteJson(ErrorObject(TEXT("static_meshes"), AssetPath(Asset), TEXT("asset is not a UStaticMesh")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("static_meshes"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(StaticMesh));
    Object->SetStringField(TEXT("asset_class"), StaticMesh->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));
    Object->SetNumberField(TEXT("lod_count"), StaticMesh->GetNumLODs());
    Object->SetNumberField(TEXT("source_model_count"), StaticMesh->GetNumSourceModels());
    Object->SetBoolField(TEXT("auto_compute_lod_screen_size"), StaticMesh->GetAutoComputeLODScreenSize());
    Object->SetNumberField(TEXT("triangle_count"), StaticMesh->GetNumTriangles(0));

    TSharedRef<FJsonObject> Lightmap = MakeShared<FJsonObject>();
    Lightmap->SetStringField(TEXT("status"), TEXT("checked"));
    Lightmap->SetNumberField(TEXT("coordinate_index"), StaticMesh->GetLightMapCoordinateIndex());
    Lightmap->SetNumberField(TEXT("resolution"), StaticMesh->GetLightMapResolution());
    Object->SetObjectField(TEXT("lightmap"), Lightmap);

    TArray<TSharedPtr<FJsonValue>> Lods;
    for (int32 LODIndex = 0; LODIndex < StaticMesh->GetNumLODs(); ++LODIndex)
    {
        TSharedRef<FJsonObject> Lod = MakeShared<FJsonObject>();
        Lod->SetNumberField(TEXT("index"), LODIndex);
        Lod->SetNumberField(TEXT("triangle_count"), StaticMesh->GetNumTriangles(LODIndex));
        Lod->SetNumberField(TEXT("uv_channel_count"), StaticMesh->GetNumUVChannels(LODIndex));
        if (LODIndex < StaticMesh->GetNumSourceModels())
        {
            const FStaticMeshSourceModel& SourceModel = StaticMesh->GetSourceModel(LODIndex);
            Lod->SetBoolField(TEXT("source_model_available"), true);
            Lod->SetNumberField(TEXT("screen_size"), SourceModel.ScreenSize.Default);
            Lod->SetNumberField(TEXT("reduction_percent_triangles"), SourceModel.ReductionSettings.PercentTriangles);
            Lod->SetNumberField(TEXT("reduction_percent_vertices"), SourceModel.ReductionSettings.PercentVertices);
            Lod->SetNumberField(TEXT("reduction_base_lod_model"), SourceModel.ReductionSettings.BaseLODModel);
            Lod->SetNumberField(TEXT("reduction_max_num_triangles"), static_cast<double>(SourceModel.ReductionSettings.MaxNumOfTriangles));
            Lod->SetNumberField(TEXT("reduction_max_num_vertices"), static_cast<double>(SourceModel.ReductionSettings.MaxNumOfVerts));
        }
        else
        {
            Lod->SetBoolField(TEXT("source_model_available"), false);
        }
        Lods.Add(ObjectValue(Lod));
    }
    Object->SetArrayField(TEXT("lods"), Lods);

    TArray<TSharedPtr<FJsonValue>> MaterialSlots;
    for (const FStaticMaterial& StaticMaterial : StaticMesh->GetStaticMaterials())
    {
        TSharedRef<FJsonObject> Slot = MakeShared<FJsonObject>();
        Slot->SetStringField(TEXT("name"), StaticMaterial.MaterialSlotName.ToString());
        Slot->SetStringField(TEXT("material"), AssetPath(StaticMaterial.MaterialInterface));
        MaterialSlots.Add(ObjectValue(Slot));
    }
    Object->SetArrayField(TEXT("material_slots"), MaterialSlots);
    AddStaticMeshCollisionQuality(StaticMesh, Object);

    FMeshDescription* MeshDescription = StaticMesh->GetMeshDescription(0);
    if (!MeshDescription)
    {
        Object->SetStringField(TEXT("status"), TEXT("unknown"));
        Object->SetArrayField(TEXT("errors"), SingleStringArray(TEXT("LOD0 mesh description is unavailable")));
        Object->SetStringField(TEXT("degenerate_triangles"), TEXT("unknown"));
        Object->SetStringField(TEXT("non_manifold_edges"), TEXT("unknown"));
        Object->SetStringField(TEXT("flipped_normals"), TEXT("unknown"));
        Object->SetObjectField(TEXT("normals_tangents"), ErrorObject(TEXT("static_meshes"), AssetPath(StaticMesh), TEXT("LOD0 mesh description is unavailable")));
        return WriteJson(Object);
    }

    Object->SetNumberField(TEXT("vertex_count"), MeshDescription->Vertices().Num());
    Object->SetNumberField(TEXT("edge_count"), MeshDescription->Edges().Num());
    Object->SetNumberField(TEXT("vertex_instance_count"), MeshDescription->VertexInstances().Num());

    const bool bHasUVs = StaticMesh->GetNumUVChannels(0) > 0;
    const bool bHasNormals = MeshDescription->VertexInstanceAttributes().HasAttributeOfType<FVector3f>(MeshAttribute::VertexInstance::Normal);
    const bool bHasTangents = MeshDescription->VertexInstanceAttributes().HasAttributeOfType<FVector3f>(MeshAttribute::VertexInstance::Tangent);
    FStaticMeshConstAttributes Attributes(*MeshDescription);

    if (bHasUVs)
    {
        TArray<TSharedPtr<FJsonValue>> UvChannels;
        TSharedRef<FJsonObject> Uv = MakeShared<FJsonObject>();
        Uv->SetNumberField(TEXT("lod"), 0);
        Uv->SetNumberField(TEXT("count"), Attributes.GetVertexInstanceUVs().GetNumChannels());
        UvChannels.Add(ObjectValue(Uv));
        Object->SetArrayField(TEXT("uv_channels"), UvChannels);
        AddStaticMeshUvQuality(StaticMesh, *MeshDescription, Attributes, Object);
    }
    AddStaticMeshLodQuality(StaticMesh, Object);

    int32 DegenerateTriangleCount = 0;
    int32 FlippedNormalCount = 0;
    TMap<int32, int32> EdgeUseCounts;
    const auto Normals = bHasNormals ? Attributes.GetVertexInstanceNormals() : TVertexInstanceAttributesConstRef<FVector3f>();

    for (const FTriangleID TriangleID : MeshDescription->Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexID> Vertices = MeshDescription->GetTriangleVertices(TriangleID);
        if (Vertices.Num() < 3)
        {
            ++DegenerateTriangleCount;
            continue;
        }
        const FVector3f P0 = MeshDescription->GetVertexPosition(Vertices[0]);
        const FVector3f P1 = MeshDescription->GetVertexPosition(Vertices[1]);
        const FVector3f P2 = MeshDescription->GetVertexPosition(Vertices[2]);
        const FVector3f Cross = FVector3f::CrossProduct(P2 - P0, P1 - P0);
        if (Cross.SizeSquared() <= UE_SMALL_NUMBER)
        {
            ++DegenerateTriangleCount;
        }

        for (const FEdgeID EdgeID : MeshDescription->GetTriangleEdges(TriangleID))
        {
            EdgeUseCounts.FindOrAdd(EdgeID.GetValue()) += 1;
        }

        if (bHasNormals && Cross.SizeSquared() > UE_SMALL_NUMBER)
        {
            const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription->GetTriangleVertexInstances(TriangleID);
            FVector3f AverageNormal = FVector3f::ZeroVector;
            int32 NormalSamples = 0;
            for (const FVertexInstanceID VertexInstanceID : VertexInstances)
            {
                const FVector3f Normal = Normals[VertexInstanceID];
                if (IsFiniteVector(Normal) && Normal.SizeSquared() > UE_SMALL_NUMBER)
                {
                    AverageNormal += Normal.GetSafeNormal();
                    ++NormalSamples;
                }
            }
            if (NormalSamples > 0)
            {
                const FVector3f GeometricNormal = Cross.GetSafeNormal();
                const FVector3f SmoothedNormal = AverageNormal.GetSafeNormal();
                if (FVector3f::DotProduct(GeometricNormal, SmoothedNormal) < -0.1f)
                {
                    ++FlippedNormalCount;
                }
            }
        }
    }

    int32 NonManifoldEdgeCount = 0;
    int32 BoundaryEdgeCount = 0;
    for (const TPair<int32, int32>& Entry : EdgeUseCounts)
    {
        if (Entry.Value == 1)
        {
            ++BoundaryEdgeCount;
        }
        else if (Entry.Value > 2)
        {
            ++NonManifoldEdgeCount;
        }
    }

    int32 InvalidNormalCount = 0;
    int32 InvalidTangentCount = 0;
    if (bHasNormals || bHasTangents)
    {
        const auto Tangents = bHasTangents ? Attributes.GetVertexInstanceTangents() : TVertexInstanceAttributesConstRef<FVector3f>();
        for (const FVertexInstanceID VertexInstanceID : MeshDescription->VertexInstances().GetElementIDs())
        {
            if (bHasNormals)
            {
                const FVector3f Normal = Normals[VertexInstanceID];
                if (!IsFiniteVector(Normal) || Normal.SizeSquared() <= UE_SMALL_NUMBER)
                {
                    ++InvalidNormalCount;
                }
            }
            if (bHasTangents)
            {
                const FVector3f Tangent = Tangents[VertexInstanceID];
                if (!IsFiniteVector(Tangent) || Tangent.SizeSquared() <= UE_SMALL_NUMBER)
                {
                    ++InvalidTangentCount;
                }
            }
        }
    }

    Object->SetBoolField(TEXT("degenerate_triangles"), DegenerateTriangleCount > 0);
    Object->SetNumberField(TEXT("degenerate_triangle_count"), DegenerateTriangleCount);
    Object->SetBoolField(TEXT("non_manifold_edges"), NonManifoldEdgeCount > 0);
    Object->SetNumberField(TEXT("non_manifold_edge_count"), NonManifoldEdgeCount);
    Object->SetNumberField(TEXT("boundary_edge_count"), BoundaryEdgeCount);
    Object->SetBoolField(TEXT("flipped_normals"), FlippedNormalCount > 0);
    Object->SetNumberField(TEXT("flipped_normal_count"), FlippedNormalCount);

    TSharedRef<FJsonObject> NormalsTangents = MakeShared<FJsonObject>();
    if (!bHasNormals || !bHasTangents)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("unknown"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description is missing normal or tangent vertex-instance attributes"));
    }
    else if (InvalidNormalCount > 0)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("failed"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description contains non-finite or zero-length normals"));
    }
    else if (InvalidTangentCount > 0 || FlippedNormalCount > 0)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("checked_with_warnings"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description has tangent or normal-orientation warnings; UE render data may still rebuild tangents, but the source asset requires review"));
    }
    else
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("checked"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source normal and tangent samples are finite and non-zero"));
    }
    NormalsTangents->SetBoolField(TEXT("has_normals"), bHasNormals);
    NormalsTangents->SetBoolField(TEXT("has_tangents"), bHasTangents);
    NormalsTangents->SetNumberField(TEXT("vertex_instance_count"), MeshDescription->VertexInstances().Num());
    NormalsTangents->SetNumberField(TEXT("invalid_normal_count"), InvalidNormalCount);
    NormalsTangents->SetNumberField(TEXT("invalid_tangent_count"), InvalidTangentCount);
    NormalsTangents->SetNumberField(TEXT("normal_orientation_mismatch_count"), FlippedNormalCount);
    Object->SetObjectField(TEXT("normals_tangents"), NormalsTangents);

    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildTextureReportJson(UObject* Asset)
{
    UTexture2D* Texture = Cast<UTexture2D>(Asset);
    if (!Texture)
    {
        return WriteJson(ErrorObject(TEXT("textures"), AssetPath(Asset), TEXT("asset is not a UTexture2D")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("textures"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Texture));
    Object->SetStringField(TEXT("asset_class"), Texture->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));

    int32 Width = Texture->GetSizeX();
    int32 Height = Texture->GetSizeY();
    int64 MemoryEstimate = Texture->CalcTextureMemorySizeEnum(TMC_AllMips);
    FString DimensionsSource = TEXT("platform_data");
    FString FormatSource = TEXT("platform_data");
    EPixelFormat PixelFormat = Texture->GetPixelFormat();

#if WITH_EDITORONLY_DATA
    if (Texture->Source.IsValid())
    {
        if (Width <= 0 || Height <= 0)
        {
            Width = Texture->Source.GetSizeX();
            Height = Texture->Source.GetSizeY();
            DimensionsSource = TEXT("source_data");
        }
        const ETextureSourceFormat SourceFormatForFallback = Texture->Source.GetFormat();
        const int32 SourceFormatIndexForFallback = static_cast<int32>(SourceFormatForFallback);
        if (PixelFormat == PF_Unknown && SourceFormatIndexForFallback > 0 && SourceFormatIndexForFallback < TSF_MAX)
        {
            PixelFormat = GTextureSourceFormats[SourceFormatForFallback].PixelFormat;
            FormatSource = TEXT("source_data");
        }
        if (MemoryEstimate <= 0 && SourceFormatIndexForFallback > 0 && SourceFormatIndexForFallback < TSF_MAX)
        {
            MemoryEstimate =
                static_cast<int64>(Texture->Source.GetSizeX())
                * static_cast<int64>(Texture->Source.GetSizeY())
                * static_cast<int64>(FMath::Max(1, Texture->Source.GetNumSlices()))
                * static_cast<int64>(GTextureSourceFormats[SourceFormatForFallback].BytesPerPixel);
        }
    }
#endif

    TSharedRef<FJsonObject> Dimensions = MakeShared<FJsonObject>();
    Dimensions->SetNumberField(TEXT("width"), Width);
    Dimensions->SetNumberField(TEXT("height"), Height);
    Object->SetObjectField(TEXT("dimensions"), Dimensions);
    Object->SetStringField(TEXT("dimensions_source"), DimensionsSource);
    Object->SetBoolField(TEXT("power_of_two"), IsPowerOfTwo(Width) && IsPowerOfTwo(Height));

    const int32 PixelFormatIndex = static_cast<int32>(PixelFormat);
    Object->SetStringField(TEXT("format"), PixelFormatIndex >= 0 && PixelFormatIndex < PF_MAX ? FString(GPixelFormats[PixelFormat].Name) : EnumToString(PixelFormat));
    Object->SetStringField(TEXT("format_source"), FormatSource);
    Object->SetStringField(TEXT("pixel_format_enum"), EnumToString(PixelFormat));
    Object->SetNumberField(TEXT("pixel_format_code"), PixelFormatIndex);
    Object->SetNumberField(TEXT("memory_estimate"), MemoryEstimate);

    const TextureMipGenSettings MipGenSettings = static_cast<TextureMipGenSettings>(Texture->MipGenSettings.GetValue());
    Object->SetStringField(TEXT("mip_gen_settings"), EnumToString(MipGenSettings));
    Object->SetBoolField(TEXT("mipmaps"), MipGenSettings != TMGS_NoMipmaps);
    Object->SetStringField(TEXT("compression"), EnumToString(static_cast<TextureCompressionSettings>(Texture->CompressionSettings.GetValue())));
    Object->SetBoolField(TEXT("srgb"), Texture->SRGB != 0);
    Object->SetStringField(TEXT("lod_group"), EnumToString(static_cast<TextureGroup>(Texture->LODGroup.GetValue())));
    Object->SetBoolField(TEXT("virtual_texture_streaming"), Texture->VirtualTextureStreaming != 0);

#if WITH_EDITORONLY_DATA
    if (Texture->Source.IsValid())
    {
        const ETextureSourceFormat SourceFormat = Texture->Source.GetFormat();
        const int32 SourceFormatIndex = static_cast<int32>(SourceFormat);
        Object->SetStringField(TEXT("source_format"), SourceFormatIndex >= 0 && SourceFormatIndex < TSF_MAX ? FString(GTextureSourceFormats[SourceFormat].Name) : EnumToString(SourceFormat));
        Object->SetStringField(TEXT("source_format_enum"), EnumToString(SourceFormat));
        Object->SetStringField(TEXT("source_compression"), Texture->Source.GetSourceCompressionAsString());
        Object->SetBoolField(TEXT("source_is_compressed"), Texture->Source.IsSourceCompressed());

        TSharedRef<FJsonObject> SourceDimensions = MakeShared<FJsonObject>();
        SourceDimensions->SetNumberField(TEXT("width"), Texture->Source.GetSizeX());
        SourceDimensions->SetNumberField(TEXT("height"), Texture->Source.GetSizeY());
        SourceDimensions->SetNumberField(TEXT("slices"), Texture->Source.GetNumSlices());
        SourceDimensions->SetNumberField(TEXT("mips"), Texture->Source.GetNumMips());
        Object->SetObjectField(TEXT("source_dimensions"), SourceDimensions);
    }
    else
    {
        Object->SetStringField(TEXT("source_format"), TEXT("unknown"));
        Object->SetArrayField(TEXT("errors"), SingleStringArray(TEXT("texture source data is unavailable")));
    }
#endif

    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildMaterialReportJson(UObject* Asset)
{
    if (UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset))
    {
        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        const UMaterialFunction* BaseFunction = MaterialFunction->GetBaseFunction();
        Object->SetStringField(TEXT("domain"), TEXT("material_functions"));
        Object->SetStringField(TEXT("asset_path"), AssetPath(MaterialFunction));
        Object->SetStringField(TEXT("asset_class"), MaterialFunction->GetClass()->GetName());
        Object->SetStringField(TEXT("status"), TEXT("extracted"));
        Object->SetStringField(TEXT("usage"), EnumToString(MaterialFunction->GetMaterialFunctionUsage()));
        Object->SetStringField(TEXT("base_function"), AssetPath(BaseFunction));
#if WITH_EDITOR
        Object->SetStringField(TEXT("description"), MaterialFunction->GetDescription());
        Object->SetStringField(TEXT("user_exposed_caption"), MaterialFunction->GetUserExposedCaption());
        Object->SetStringField(TEXT("preview_material"), AssetPath(MaterialFunction->GetPreviewMaterial()));
#endif
        TSharedRef<FJsonObject> Graph = BuildMaterialFunctionGraphObject(MaterialFunction);
        Object->SetObjectField(TEXT("graph"), Graph);

        double NodeCount = 0.0;
        double OutputCount = 0.0;
        double InputCount = 0.0;
        Graph->TryGetNumberField(TEXT("node_count"), NodeCount);
        Graph->TryGetNumberField(TEXT("function_output_count"), OutputCount);
        Graph->TryGetNumberField(TEXT("function_input_count"), InputCount);
        TArray<TSharedPtr<FJsonValue>> Issues;
        FString GraphStatus;
        const bool bGraphExtracted = Graph->TryGetStringField(TEXT("status"), GraphStatus) && GraphStatus == TEXT("extracted");
        if (!bGraphExtracted)
        {
            Issues.Add(StringValue(TEXT("material_function.graph_unavailable")));
        }
        if (NodeCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.graph_empty")));
        }
        if (OutputCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.output_missing")));
        }
        const EMaterialFunctionUsage Usage = MaterialFunction->GetMaterialFunctionUsage();
        if ((Usage == EMaterialFunctionUsage::MaterialLayer || Usage == EMaterialFunctionUsage::MaterialLayerBlend) && OutputCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.layer_output_missing")));
        }
        if (Usage == EMaterialFunctionUsage::MaterialLayerBlend && InputCount < 2.0)
        {
            Issues.Add(StringValue(TEXT("material_function.layer_blend_inputs_missing")));
        }
        Object->SetArrayField(TEXT("validation_issues"), Issues);
        Object->SetNumberField(TEXT("validation_issue_count"), Issues.Num());
        Object->SetStringField(TEXT("validation_status"), Issues.Num() == 0 ? TEXT("passed") : TEXT("failed"));
        Object->SetStringField(TEXT("compile_status"), TEXT("not_applicable"));
        return WriteJson(Object);
    }

    UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset);
    if (!MaterialInterface)
    {
        return WriteJson(ErrorObject(TEXT("materials"), AssetPath(Asset), TEXT("asset is neither a UMaterialInterface nor a UMaterialFunctionInterface")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    Object->SetStringField(TEXT("domain"), MaterialInstance ? TEXT("material_instances") : TEXT("materials"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(MaterialInterface));
    Object->SetStringField(TEXT("asset_class"), MaterialInterface->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));

    const UMaterial* BaseMaterial = MaterialInterface->GetMaterial();
    Object->SetStringField(TEXT("base_material"), AssetPath(BaseMaterial));
    if (MaterialInstance)
    {
        Object->SetStringField(TEXT("parent"), AssetPath(MaterialInstance->Parent));

        TArray<TSharedPtr<FJsonValue>> ScalarOverrides;
        for (const FScalarParameterValue& Parameter : MaterialInstance->ScalarParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetNumberField(TEXT("value"), Parameter.ParameterValue);
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            ScalarOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("scalar_parameter_overrides"), ScalarOverrides);
        Object->SetNumberField(TEXT("scalar_parameter_override_count"), ScalarOverrides.Num());

        TArray<TSharedPtr<FJsonValue>> VectorOverrides;
        for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetNumberField(TEXT("r"), Parameter.ParameterValue.R);
            ParameterObject->SetNumberField(TEXT("g"), Parameter.ParameterValue.G);
            ParameterObject->SetNumberField(TEXT("b"), Parameter.ParameterValue.B);
            ParameterObject->SetNumberField(TEXT("a"), Parameter.ParameterValue.A);
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            VectorOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("vector_parameter_overrides"), VectorOverrides);
        Object->SetNumberField(TEXT("vector_parameter_override_count"), VectorOverrides.Num());

        TArray<TSharedPtr<FJsonValue>> TextureOverrides;
        for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetStringField(TEXT("texture"), AssetPath(Parameter.ParameterValue));
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            TextureOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("texture_parameter_overrides"), TextureOverrides);
        Object->SetNumberField(TEXT("texture_parameter_override_count"), TextureOverrides.Num());
    }
    if (BaseMaterial)
    {
        Object->SetStringField(TEXT("material_domain"), EnumToString(static_cast<EMaterialDomain>(BaseMaterial->MaterialDomain.GetValue())));
        Object->SetStringField(TEXT("blend_mode"), EnumToString(static_cast<EBlendMode>(BaseMaterial->BlendMode.GetValue())));
        Object->SetStringField(TEXT("shading_models"), GetShadingModelFieldString(BaseMaterial->GetShadingModels()));
        Object->SetStringField(TEXT("shading_model"), GetShadingModelString(BaseMaterial->GetShadingModels().GetFirstShadingModel()));
        Object->SetBoolField(TEXT("shading_model_unlit"), BaseMaterial->GetShadingModels().IsUnlit());
        Object->SetBoolField(TEXT("shading_model_lit"), BaseMaterial->GetShadingModels().IsLit());
        Object->SetBoolField(TEXT("used_with_particle_sprites"), BaseMaterial->bUsedWithParticleSprites);
        Object->SetBoolField(TEXT("used_with_skeletal_mesh"), BaseMaterial->bUsedWithSkeletalMesh);
        Object->SetBoolField(TEXT("used_with_niagara_sprites"), BaseMaterial->bUsedWithNiagaraSprites);
        Object->SetBoolField(TEXT("used_with_niagara_mesh_particles"), BaseMaterial->bUsedWithNiagaraMeshParticles);
        Object->SetBoolField(TEXT("check_usage_particle_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_ParticleSprites));
        Object->SetBoolField(TEXT("check_usage_skeletal_mesh"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_SkeletalMesh));
        Object->SetBoolField(TEXT("check_usage_niagara_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites));
        Object->SetBoolField(TEXT("check_usage_niagara_mesh_particles"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles));
        Object->SetNumberField(TEXT("opacity_mask_clip_value"), BaseMaterial->OpacityMaskClipValue);
    }
    Object->SetObjectField(TEXT("graph"), BuildMaterialGraphObject(BaseMaterial));

    TArray<UTexture*> UsedTextures;
    MaterialInterface->GetUsedTextures(UsedTextures, TOptional<EMaterialQualityLevel::Type>(), TOptional<EShaderPlatform>());
    TArray<FString> UsedTexturePaths;
    UsedTexturePaths.Reserve(UsedTextures.Num());
    for (const UTexture* Texture : UsedTextures)
    {
        UsedTexturePaths.Add(AssetPath(Texture));
    }
    Object->SetArrayField(TEXT("used_textures"), StringArray(UsedTexturePaths));

    EShaderPlatform AnalysisShaderPlatform = GMaxRHIShaderPlatform;
    if (AnalysisShaderPlatform == SP_NumPlatforms)
    {
        AnalysisShaderPlatform = GetFeatureLevelShaderPlatform(GMaxRHIFeatureLevel);
    }

    MaterialInterface->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
    FMaterialResource* Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
