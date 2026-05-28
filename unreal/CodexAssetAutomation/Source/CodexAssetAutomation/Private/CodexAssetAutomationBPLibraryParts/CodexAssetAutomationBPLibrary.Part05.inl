
        if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
        {
            UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter();
            HandleObject->SetStringField(TEXT("instance_path"), IsValid(StatelessEmitter) ? StatelessEmitter->GetPathName() : FString());
            HandleObject->SetStringField(TEXT("instance_version"), FString());
            if (!IsValid(StatelessEmitter))
            {
                HandleObject->SetStringField(TEXT("status"), TEXT("failed"));
                HandleObject->SetStringField(TEXT("reason"), TEXT("Stateless emitter handle did not expose a valid stateless emitter"));
                ++FailedEmitterDataCount;
                HandleObjects.Add(ObjectValue(HandleObject));
                continue;
            }

            HandleObject->SetStringField(TEXT("status"), TEXT("checked"));
            HandleObject->SetStringField(TEXT("sim_target"), TEXT("stateless"));

            TSharedRef<FJsonObject> CpuGpuObject = MakeShared<FJsonObject>();
            CpuGpuObject->SetStringField(TEXT("emitter"), Handle.GetName().ToString());
            CpuGpuObject->SetStringField(TEXT("mode"), TEXT("stateless"));
            CpuGpuModes.Add(ObjectValue(CpuGpuObject));

            TArray<TSharedPtr<FJsonValue>> RendererObjects;
            for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
            {
                if (!IsValid(Renderer))
                {
                    continue;
                }

                ++RendererCount;
                TSharedRef<FJsonObject> RendererObject = MakeShared<FJsonObject>();
                RendererObject->SetStringField(TEXT("class"), Renderer->GetClass()->GetName());
                RendererObject->SetStringField(TEXT("path"), Renderer->GetPathName());
                RendererObject->SetBoolField(TEXT("enabled"), Renderer->GetIsEnabled());
                RendererObject->SetBoolField(TEXT("sim_target_supported"), Renderer->IsSimTargetSupported(ENiagaraSimTarget::CPUSim));

                TArray<UMaterialInterface*> UsedMaterials;
                Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                TArray<TSharedPtr<FJsonValue>> RendererMaterialPaths;
                for (UMaterialInterface* Material : UsedMaterials)
                {
                    if (!IsValid(Material))
                    {
                        continue;
                    }

                    const FString MaterialPath = Material->GetPathName();
                    RendererMaterialPaths.Add(StringValue(MaterialPath));
                    if (!UniqueMaterialPaths.Contains(MaterialPath))
                    {
                        UniqueMaterialPaths.Add(MaterialPath);
                        TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
                        MaterialObject->SetStringField(TEXT("path"), MaterialPath);
                        MaterialObject->SetStringField(TEXT("class"), Material->GetClass()->GetName());
                        MaterialObjects.Add(ObjectValue(MaterialObject));
                    }
                }
                RendererObject->SetNumberField(TEXT("used_material_count"), RendererMaterialPaths.Num());
                RendererObject->SetArrayField(TEXT("used_materials"), RendererMaterialPaths);
                if (const UNiagaraMeshRendererProperties* MeshRenderer = Cast<UNiagaraMeshRendererProperties>(Renderer))
                {
                    TArray<TSharedPtr<FJsonValue>> MeshObjects;
                    int32 ValidMeshCount = 0;
                    for (int32 MeshIndex = 0; MeshIndex < MeshRenderer->Meshes.Num(); ++MeshIndex)
                    {
                        const FNiagaraMeshRendererMeshProperties& MeshProperties = MeshRenderer->Meshes[MeshIndex];
                        TSharedRef<FJsonObject> MeshObject = MakeShared<FJsonObject>();
                        MeshObject->SetNumberField(TEXT("index"), MeshIndex);
                        MeshObject->SetStringField(TEXT("mesh_path"), IsValid(MeshProperties.Mesh) ? MeshProperties.Mesh->GetPathName() : FString());
                        MeshObject->SetBoolField(TEXT("valid"), IsValid(MeshProperties.Mesh));
                        MeshObject->SetNumberField(TEXT("scale_x"), MeshProperties.Scale.X);
                        MeshObject->SetNumberField(TEXT("scale_y"), MeshProperties.Scale.Y);
                        MeshObject->SetNumberField(TEXT("scale_z"), MeshProperties.Scale.Z);
                        MeshObject->SetNumberField(TEXT("lod_level"), MeshProperties.LODLevel);
                        if (IsValid(MeshProperties.Mesh))
                        {
                            ++ValidMeshCount;
                            MeshObject->SetNumberField(TEXT("material_slot_count"), MeshProperties.Mesh->GetStaticMaterials().Num());
                            const FStaticMeshRenderData* RenderData = MeshProperties.Mesh->GetRenderData();
                            MeshObject->SetNumberField(TEXT("render_lod_count"), RenderData ? RenderData->LODResources.Num() : 0);
                        }
                        MeshObjects.Add(ObjectValue(MeshObject));
                    }

                    TArray<TSharedPtr<FJsonValue>> OverrideMaterialObjects;
                    for (int32 OverrideIndex = 0; OverrideIndex < MeshRenderer->OverrideMaterials.Num(); ++OverrideIndex)
                    {
                        const FNiagaraMeshMaterialOverride& MaterialOverride = MeshRenderer->OverrideMaterials[OverrideIndex];
                        TSharedRef<FJsonObject> OverrideObject = MakeShared<FJsonObject>();
                        OverrideObject->SetNumberField(TEXT("index"), OverrideIndex);
                        OverrideObject->SetStringField(TEXT("explicit_material"), IsValid(MaterialOverride.ExplicitMat) ? MaterialOverride.ExplicitMat->GetPathName() : FString());
                        OverrideMaterialObjects.Add(ObjectValue(OverrideObject));
                    }

                    RendererObject->SetStringField(TEXT("renderer_detail"), TEXT("mesh"));
                    RendererObject->SetStringField(TEXT("source_mode"), EnumToString(MeshRenderer->SourceMode));
                    RendererObject->SetStringField(TEXT("facing_mode"), EnumToString(MeshRenderer->FacingMode));
                    RendererObject->SetBoolField(TEXT("override_materials_enabled"), MeshRenderer->bOverrideMaterials != 0);
                    RendererObject->SetNumberField(TEXT("mesh_count"), MeshRenderer->Meshes.Num());
                    RendererObject->SetNumberField(TEXT("valid_mesh_count"), ValidMeshCount);
                    RendererObject->SetNumberField(TEXT("override_material_count"), MeshRenderer->OverrideMaterials.Num());
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_x"), MeshRenderer->MeshBoundsScale.X);
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_y"), MeshRenderer->MeshBoundsScale.Y);
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_z"), MeshRenderer->MeshBoundsScale.Z);
                    RendererObject->SetArrayField(TEXT("meshes"), MeshObjects);
                    RendererObject->SetArrayField(TEXT("override_materials"), OverrideMaterialObjects);
                }
                RendererObjects.Add(ObjectValue(RendererObject));
            }
            HandleObject->SetNumberField(TEXT("renderer_count"), RendererObjects.Num());
            HandleObject->SetArrayField(TEXT("renderers"), RendererObjects);

            TArray<TSharedPtr<FJsonValue>> SpawnInfoObjects;
            const int32 SpawnInfoCount = StatelessEmitter->GetNumSpawnInfos();
            for (int32 SpawnInfoIndex = 0; SpawnInfoIndex < SpawnInfoCount; ++SpawnInfoIndex)
            {
                FNiagaraStatelessSpawnInfo* SpawnInfo = StatelessEmitter->GetSpawnInfoByIndex(SpawnInfoIndex);
                if (SpawnInfo == nullptr)
                {
                    continue;
                }

                TSharedRef<FJsonObject> SpawnInfoObject = MakeShared<FJsonObject>();
                SpawnInfoObject->SetStringField(TEXT("script_role"), TEXT("stateless_spawn"));
                SpawnInfoObject->SetStringField(TEXT("script_name"), Handle.GetName().ToString());
                SpawnInfoObject->SetStringField(TEXT("parameter"), TEXT("SpawnRate"));
                SpawnInfoObject->SetNumberField(TEXT("index"), SpawnInfoIndex);
                SpawnInfoObject->SetBoolField(TEXT("enabled"), SpawnInfo->bEnabled != 0);
                SpawnInfoObject->SetStringField(TEXT("type"), EnumToString(SpawnInfo->Type));
                if (SpawnInfo->Type == ENiagaraStatelessSpawnInfoType::Rate && SpawnInfo->bEnabled)
                {
                    SpawnInfoObject->SetStringField(TEXT("source"), TEXT("FNiagaraStatelessSpawnInfo::Rate"));
                    SpawnInfoObject->SetStringField(TEXT("distribution_mode"), EnumToString(SpawnInfo->Rate.Mode));
                    SpawnInfoObject->SetNumberField(TEXT("min"), SpawnInfo->Rate.Min);
                    SpawnInfoObject->SetNumberField(TEXT("max"), SpawnInfo->Rate.Max);
                    SpawnInfoObject->SetNumberField(TEXT("value"), SpawnInfo->Rate.Min == SpawnInfo->Rate.Max ? SpawnInfo->Rate.Min : SpawnInfo->Rate.Max);
                    AggregateSpawnRate += SpawnInfo->Rate.Min == SpawnInfo->Rate.Max ? SpawnInfo->Rate.Min : SpawnInfo->Rate.Max;
                    ++SpawnRateParameterCount;
                    bHasStatelessSpawnRate = true;
                }
                SpawnInfoObjects.Add(ObjectValue(SpawnInfoObject));
            }
            HandleObject->SetNumberField(TEXT("spawn_info_count"), SpawnInfoObjects.Num());
            HandleObject->SetArrayField(TEXT("spawn_infos"), SpawnInfoObjects);

            HandleObjects.Add(ObjectValue(HandleObject));
            continue;
        }

        const FVersionedNiagaraEmitter Instance = Handle.GetInstance();
        HandleObject->SetStringField(TEXT("instance_path"), IsValid(Instance.Emitter) ? Instance.Emitter->GetPathName() : FString());
        HandleObject->SetStringField(TEXT("instance_version"), Instance.Version.ToString(EGuidFormats::DigitsWithHyphens));

        FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData();
        if (!EmitterData)
        {
            HandleObject->SetStringField(TEXT("status"), TEXT("failed"));
            HandleObject->SetStringField(TEXT("reason"), TEXT("Emitter handle did not expose versioned emitter data"));
            ++FailedEmitterDataCount;
            HandleObjects.Add(ObjectValue(HandleObject));
            continue;
        }

        HandleObject->SetStringField(TEXT("status"), TEXT("checked"));
        HandleObject->SetStringField(TEXT("sim_target"), EnumToString(EmitterData->SimTarget));

        TSharedRef<FJsonObject> CpuGpuObject = MakeShared<FJsonObject>();
        CpuGpuObject->SetStringField(TEXT("emitter"), Handle.GetName().ToString());
        CpuGpuObject->SetStringField(TEXT("mode"), EnumToString(EmitterData->SimTarget));
        CpuGpuModes.Add(ObjectValue(CpuGpuObject));

        TArray<TSharedPtr<FJsonValue>> RendererObjects;
        for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
        {
            if (!IsValid(Renderer))
            {
                continue;
            }

            ++RendererCount;
            TSharedRef<FJsonObject> RendererObject = MakeShared<FJsonObject>();
            RendererObject->SetStringField(TEXT("class"), Renderer->GetClass()->GetName());
            RendererObject->SetStringField(TEXT("path"), Renderer->GetPathName());
            RendererObject->SetBoolField(TEXT("enabled"), Renderer->GetIsEnabled());
            RendererObject->SetBoolField(TEXT("sim_target_supported"), Renderer->IsSimTargetSupported(EmitterData->SimTarget));

            TArray<UMaterialInterface*> UsedMaterials;
            Renderer->GetUsedMaterials(nullptr, UsedMaterials);
            TArray<TSharedPtr<FJsonValue>> RendererMaterialPaths;
            for (UMaterialInterface* Material : UsedMaterials)
            {
                if (!IsValid(Material))
                {
                    continue;
                }

                const FString MaterialPath = Material->GetPathName();
                RendererMaterialPaths.Add(StringValue(MaterialPath));
                if (!UniqueMaterialPaths.Contains(MaterialPath))
                {
                    UniqueMaterialPaths.Add(MaterialPath);
                    TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
                    MaterialObject->SetStringField(TEXT("path"), MaterialPath);
                    MaterialObject->SetStringField(TEXT("class"), Material->GetClass()->GetName());
                    MaterialObjects.Add(ObjectValue(MaterialObject));
                }
            }
            RendererObject->SetNumberField(TEXT("used_material_count"), RendererMaterialPaths.Num());
            RendererObject->SetArrayField(TEXT("used_materials"), RendererMaterialPaths);
            if (const UNiagaraMeshRendererProperties* MeshRenderer = Cast<UNiagaraMeshRendererProperties>(Renderer))
            {
                TArray<TSharedPtr<FJsonValue>> MeshObjects;
                int32 ValidMeshCount = 0;
                for (int32 MeshIndex = 0; MeshIndex < MeshRenderer->Meshes.Num(); ++MeshIndex)
                {
                    const FNiagaraMeshRendererMeshProperties& MeshProperties = MeshRenderer->Meshes[MeshIndex];
                    TSharedRef<FJsonObject> MeshObject = MakeShared<FJsonObject>();
                    MeshObject->SetNumberField(TEXT("index"), MeshIndex);
                    MeshObject->SetStringField(TEXT("mesh_path"), IsValid(MeshProperties.Mesh) ? MeshProperties.Mesh->GetPathName() : FString());
                    MeshObject->SetBoolField(TEXT("valid"), IsValid(MeshProperties.Mesh));
                    MeshObject->SetNumberField(TEXT("scale_x"), MeshProperties.Scale.X);
                    MeshObject->SetNumberField(TEXT("scale_y"), MeshProperties.Scale.Y);
                    MeshObject->SetNumberField(TEXT("scale_z"), MeshProperties.Scale.Z);
                    MeshObject->SetNumberField(TEXT("lod_level"), MeshProperties.LODLevel);
                    if (IsValid(MeshProperties.Mesh))
                    {
                        ++ValidMeshCount;
                        MeshObject->SetNumberField(TEXT("material_slot_count"), MeshProperties.Mesh->GetStaticMaterials().Num());
                        const FStaticMeshRenderData* RenderData = MeshProperties.Mesh->GetRenderData();
                        MeshObject->SetNumberField(TEXT("render_lod_count"), RenderData ? RenderData->LODResources.Num() : 0);
                    }
                    MeshObjects.Add(ObjectValue(MeshObject));
                }

                TArray<TSharedPtr<FJsonValue>> OverrideMaterialObjects;
                for (int32 OverrideIndex = 0; OverrideIndex < MeshRenderer->OverrideMaterials.Num(); ++OverrideIndex)
                {
                    const FNiagaraMeshMaterialOverride& MaterialOverride = MeshRenderer->OverrideMaterials[OverrideIndex];
                    TSharedRef<FJsonObject> OverrideObject = MakeShared<FJsonObject>();
                    OverrideObject->SetNumberField(TEXT("index"), OverrideIndex);
                    OverrideObject->SetStringField(TEXT("explicit_material"), IsValid(MaterialOverride.ExplicitMat) ? MaterialOverride.ExplicitMat->GetPathName() : FString());
                    OverrideMaterialObjects.Add(ObjectValue(OverrideObject));
                }

                RendererObject->SetStringField(TEXT("renderer_detail"), TEXT("mesh"));
                RendererObject->SetStringField(TEXT("source_mode"), EnumToString(MeshRenderer->SourceMode));
                RendererObject->SetStringField(TEXT("facing_mode"), EnumToString(MeshRenderer->FacingMode));
                RendererObject->SetBoolField(TEXT("override_materials_enabled"), MeshRenderer->bOverrideMaterials != 0);
                RendererObject->SetNumberField(TEXT("mesh_count"), MeshRenderer->Meshes.Num());
                RendererObject->SetNumberField(TEXT("valid_mesh_count"), ValidMeshCount);
                RendererObject->SetNumberField(TEXT("override_material_count"), MeshRenderer->OverrideMaterials.Num());
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_x"), MeshRenderer->MeshBoundsScale.X);
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_y"), MeshRenderer->MeshBoundsScale.Y);
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_z"), MeshRenderer->MeshBoundsScale.Z);
                RendererObject->SetArrayField(TEXT("meshes"), MeshObjects);
                RendererObject->SetArrayField(TEXT("override_materials"), OverrideMaterialObjects);
            }
            RendererObjects.Add(ObjectValue(RendererObject));
        }
        HandleObject->SetNumberField(TEXT("renderer_count"), RendererObjects.Num());
        HandleObject->SetArrayField(TEXT("renderers"), RendererObjects);

        const int32 SpawnRateParameterCountBeforeRapidIteration = SpawnRateParameterCount;
        AddRapidIterationFloatParameters(EmitterData->EmitterSpawnScriptProps.Script, TEXT("emitter_spawn"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->EmitterUpdateScriptProps.Script, TEXT("emitter_update"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->SpawnScriptProps.Script, TEXT("particle_spawn"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->UpdateScriptProps.Script, TEXT("particle_update"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        bHasRapidIterationSpawnRate = bHasRapidIterationSpawnRate || SpawnRateParameterCount > SpawnRateParameterCountBeforeRapidIteration;

        HandleObjects.Add(ObjectValue(HandleObject));
    }

    TSharedRef<FJsonObject> Emitters = MakeShared<FJsonObject>();
    Emitters->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    Emitters->SetStringField(TEXT("source"), TEXT("UNiagaraSystem::GetEmitterHandles"));
    Emitters->SetNumberField(TEXT("count"), EmitterHandles.Num());
    Emitters->SetNumberField(TEXT("failed_emitter_data_count"), FailedEmitterDataCount);
    Emitters->SetNumberField(TEXT("renderer_count"), RendererCount);
    Emitters->SetArrayField(TEXT("handles"), HandleObjects);
    if (bZeroHandleInnerEmitterMismatch)
    {
        Emitters->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
        Emitters->SetStringField(TEXT("reason"), TEXT("Niagara package contains inner emitter objects but UNiagaraSystem::GetEmitterHandles returned zero handles in this runtime."));
        Emitters->SetNumberField(TEXT("inner_emitter_like_count"), InnerEmitterLikeCount);
    }
    Object->SetObjectField(TEXT("emitters"), Emitters);

    TSharedRef<FJsonObject> SpawnRate = MakeShared<FJsonObject>();
    if (bZeroHandleInnerEmitterMismatch)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("failed"));
        SpawnRate->SetStringField(TEXT("reason"), TEXT("Spawn rate cannot be trusted because emitter handles are empty while inner emitter objects exist."));
        SpawnRate->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), 0.0);
    }
    else if (EmitterHandles.Num() == 0)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("checked"));
        SpawnRate->SetStringField(TEXT("source"), TEXT("zero_emitters"));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), 0.0);
        SpawnRate->SetStringField(TEXT("coverage_note"), TEXT("No emitters are present, so aggregate spawn rate is deterministically zero."));
    }
    else if (SpawnRateParameterCount > 0)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("checked"));
        SpawnRate->SetStringField(TEXT("source"), bHasStatelessSpawnRate && bHasRapidIterationSpawnRate ? TEXT("mixed_spawn_rate_parameters") : (bHasStatelessSpawnRate ? TEXT("stateless_spawn_infos") : TEXT("rapid_iteration_parameters")));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), AggregateSpawnRate);
        SpawnRate->SetNumberField(TEXT("parameter_count"), SpawnRateParameterCount);
        SpawnRate->SetArrayField(TEXT("parameters"), SpawnRateParameters);
    }
    else
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("unknown"));
        SpawnRate->SetStringField(TEXT("reason"), TEXT("No rapid-iteration SpawnRate parameter was found in non-empty Niagara emitters"));
        SpawnRate->SetArrayField(TEXT("parameters"), SpawnRateParameters);
    }
    Object->SetObjectField(TEXT("spawn_rate"), SpawnRate);

    TSharedRef<FJsonObject> CpuGpuMode = MakeShared<FJsonObject>();
    CpuGpuMode->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    CpuGpuMode->SetStringField(TEXT("source"), EmitterHandles.Num() == 0 ? TEXT("zero_emitters") : TEXT("FVersionedNiagaraEmitterData::SimTarget"));
    CpuGpuMode->SetStringField(TEXT("mode"), EmitterHandles.Num() == 0 ? TEXT("not_applicable_no_emitters") : TEXT("per_emitter"));
    if (bZeroHandleInnerEmitterMismatch)
    {
        CpuGpuMode->SetStringField(TEXT("reason"), TEXT("CPU/GPU mode cannot be trusted because emitter handles are empty while inner emitter objects exist."));
    }
    CpuGpuMode->SetArrayField(TEXT("emitters"), CpuGpuModes);
    Object->SetObjectField(TEXT("cpu_gpu_mode"), CpuGpuMode);

    TSharedRef<FJsonObject> Materials = MakeShared<FJsonObject>();
    Materials->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    Materials->SetStringField(TEXT("source"), EmitterHandles.Num() == 0 ? TEXT("zero_emitters") : TEXT("UNiagaraRendererProperties::GetUsedMaterials"));
    Materials->SetNumberField(TEXT("count"), MaterialObjects.Num());
    if (bZeroHandleInnerEmitterMismatch)
    {
        Materials->SetStringField(TEXT("reason"), TEXT("Renderer material extraction cannot be trusted because emitter handles are empty while inner emitter objects exist."));
    }
    Materials->SetArrayField(TEXT("items"), MaterialObjects);
    Object->SetObjectField(TEXT("materials"), Materials);

    FString ScalabilityOverrides;
    if (TryExportPropertyText(Asset, TEXT("ScalabilityOverrides"), ScalabilityOverrides))
    {
        TSharedRef<FJsonObject> Scalability = MakeShared<FJsonObject>();
        Scalability->SetStringField(TEXT("status"), TEXT("checked"));
        Scalability->SetStringField(TEXT("source"), TEXT("ScalabilityOverrides reflection"));
        Scalability->SetStringField(TEXT("raw"), ScalabilityOverrides);
        Scalability->SetNumberField(TEXT("override_count"), ScalabilityOverrides.TrimStartAndEnd().IsEmpty() ? 0 : 1);
        Object->SetObjectField(TEXT("scalability"), Scalability);
    }
    else
    {
        SetUnknownField(Object, TEXT("scalability"), TEXT("Niagara scalability overrides were not readable through reflection"));
    }
}

TSharedRef<FJsonObject> Vector2DObject(const FVector2D& Value)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("x"), Value.X);
    Object->SetNumberField(TEXT("y"), Value.Y);
    return Object;
}

bool IsFiniteVector2D(const FVector2D& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y);
}

void AddWidgetNavigationRule(
    const FString& Direction,
    const FWidgetNavigationData& Data,
    TArray<TSharedPtr<FJsonValue>>& OutRules,
    int32& OutExplicitRuleCount
)
{
    TSharedRef<FJsonObject> Rule = MakeShared<FJsonObject>();
    Rule->SetStringField(TEXT("direction"), Direction);
    Rule->SetStringField(TEXT("rule"), EnumToString(Data.Rule));
    Rule->SetStringField(TEXT("widget_to_focus"), Data.WidgetToFocus.ToString());
    Rule->SetStringField(TEXT("resolved_widget"), Data.Widget.IsValid() ? Data.Widget->GetPathName() : FString());
    if (Data.Rule == EUINavigationRule::Explicit && (!Data.WidgetToFocus.IsNone() || Data.Widget.IsValid()))
    {
        ++OutExplicitRuleCount;
    }
    OutRules.Add(ObjectValue(Rule));
}

UWidgetTree* ResolveWidgetTreeArchetype(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass)
{
    OutGeneratedClass = nullptr;
    const UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    OutGeneratedClass = Blueprint
        ? Cast<UWidgetBlueprintGeneratedClass>(Blueprint->GeneratedClass)
        : Cast<UWidgetBlueprintGeneratedClass>(Asset ? Asset->GetClass() : nullptr);
#if WITH_EDITORONLY_DATA
    if (UBaseWidgetBlueprint* WidgetBlueprint = Cast<UBaseWidgetBlueprint>(Asset))
    {
        if (WidgetBlueprint->WidgetTree)
        {
            return WidgetBlueprint->WidgetTree;
        }
    }
#endif
    return OutGeneratedClass ? OutGeneratedClass->GetWidgetTreeArchetype() : nullptr;
}

const FWidgetNavigationData* GetWidgetNavigationDataForDirection(const UWidgetNavigation* Navigation, const EUINavigation Direction)
{
    if (!Navigation)
    {
        return nullptr;
    }

    switch (Direction)
    {
    case EUINavigation::Up:
        return &Navigation->Up;
    case EUINavigation::Down:
        return &Navigation->Down;
    case EUINavigation::Left:
        return &Navigation->Left;
    case EUINavigation::Right:
        return &Navigation->Right;
    case EUINavigation::Next:
        return &Navigation->Next;
    case EUINavigation::Previous:
        return &Navigation->Previous;
    default:
        return nullptr;
    }
}

FString WidgetNameForSlateWidget(const TArray<UWidget*>& Widgets, const TSharedPtr<SWidget>& SlateWidget)
{
    if (!SlateWidget.IsValid())
    {
        return FString();
    }

    for (UWidget* Widget : Widgets)
    {
        if (IsValid(Widget) && Widget->GetCachedWidget() == SlateWidget)
        {
            return Widget->GetName();
        }
    }
    return SlateWidget->ToString();
}

void CollectWidgetAnimationAssets(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass, TArray<UWidgetAnimation*>& OutAnimations)
{
    OutAnimations.Reset();
#if WITH_EDITORONLY_DATA
    if (const UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Asset))
    {
        for (UWidgetAnimation* Animation : WidgetBlueprint->Animations)
        {
            if (IsValid(Animation))
            {
                OutAnimations.Add(Animation);
            }
        }
    }
#endif
    if (OutAnimations.Num() == 0 && GeneratedClass)
    {
        for (UWidgetAnimation* Animation : GeneratedClass->Animations)
        {
            if (IsValid(Animation))
            {
                OutAnimations.Add(Animation);
            }
        }
    }
}

TSharedRef<FJsonObject> BuildWidgetMenuAnimationQuality(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass)
{
    TArray<UWidgetAnimation*> Animations;
    CollectWidgetAnimationAssets(Asset, GeneratedClass, Animations);

    TSharedRef<FJsonObject> Summary = MakeShared<FJsonObject>();
    Summary->SetStringField(TEXT("method"), TEXT("widget_animation_movie_scene_static_scan"));
    Summary->SetNumberField(TEXT("animation_count"), Animations.Num());

    TArray<TSharedPtr<FJsonValue>> AnimationItems;
    int32 CheckedAnimationCount = 0;
    int32 FailedAnimationCount = 0;
    int32 RenderOpacityTrackTotal = 0;
    int32 FloatKeyTotal = 0;

    for (UWidgetAnimation* Animation : Animations)
    {
        TSharedRef<FJsonObject> AnimationObject = MakeShared<FJsonObject>();
        AnimationObject->SetStringField(TEXT("name"), Animation->GetName());
        AnimationObject->SetStringField(TEXT("path"), Animation->GetPathName());
#if WITH_EDITOR
        AnimationObject->SetStringField(TEXT("display_label"), Animation->GetDisplayLabel());
#endif
        AnimationObject->SetNumberField(TEXT("start_time_seconds"), Animation->GetStartTime());
        AnimationObject->SetNumberField(TEXT("end_time_seconds"), Animation->GetEndTime());

        const UMovieScene* MovieScene = Animation->GetMovieScene();
        const bool bHasMovieScene = IsValid(MovieScene);
        AnimationObject->SetBoolField(TEXT("movie_scene_present"), bHasMovieScene);

        const TArray<FWidgetAnimationBinding>& AnimationBindings = Animation->GetBindings();
        AnimationObject->SetNumberField(TEXT("animation_binding_count"), AnimationBindings.Num());
        TArray<TSharedPtr<FJsonValue>> BindingItems;
        for (const FWidgetAnimationBinding& Binding : AnimationBindings)
        {
            TSharedRef<FJsonObject> BindingObject = MakeShared<FJsonObject>();
            BindingObject->SetStringField(TEXT("widget_name"), Binding.WidgetName.ToString());
            BindingObject->SetStringField(TEXT("slot_widget_name"), Binding.SlotWidgetName.ToString());
            BindingObject->SetStringField(TEXT("animation_guid"), Binding.AnimationGuid.ToString());
            BindingObject->SetBoolField(TEXT("is_root_widget"), Binding.bIsRootWidget);
            BindingItems.Add(ObjectValue(BindingObject));
        }
        AnimationObject->SetArrayField(TEXT("animation_bindings"), BindingItems);

        int32 PossessableCount = 0;
        int32 ObjectBindingCount = 0;
        int32 TrackCount = 0;
        int32 RenderOpacityTrackCount = 0;
        int32 FloatSectionCount = 0;
        int32 FloatKeyCount = 0;
        TArray<TSharedPtr<FJsonValue>> MovieSceneBindings;

        if (MovieScene)
        {
            PossessableCount = MovieScene->GetPossessableCount();
            const TArray<FMovieSceneBinding>& Bindings = MovieScene->GetBindings();
            ObjectBindingCount = Bindings.Num();
            for (const FMovieSceneBinding& Binding : Bindings)
            {
                TSharedRef<FJsonObject> BindingObject = MakeShared<FJsonObject>();
                BindingObject->SetStringField(TEXT("name"), Binding.GetName());
                BindingObject->SetStringField(TEXT("guid"), Binding.GetObjectGuid().ToString());

                TArray<TSharedPtr<FJsonValue>> TrackItems;
                for (UMovieSceneTrack* Track : Binding.GetTracks())
                {
                    if (!IsValid(Track))
                    {
                        continue;
                    }
                    ++TrackCount;
                    TSharedRef<FJsonObject> TrackObject = MakeShared<FJsonObject>();
                    TrackObject->SetStringField(TEXT("class"), Track->GetClass() ? Track->GetClass()->GetName() : FString());

                    const UMovieScenePropertyTrack* PropertyTrack = Cast<UMovieScenePropertyTrack>(Track);
                    const FName PropertyName = PropertyTrack ? PropertyTrack->GetPropertyName() : NAME_None;
                    const FName PropertyPath = PropertyTrack ? PropertyTrack->GetPropertyPath() : NAME_None;
                    TrackObject->SetStringField(TEXT("property_name"), PropertyName.ToString());
                    TrackObject->SetStringField(TEXT("property_path"), PropertyPath.ToString());

                    int32 TrackFloatSectionCount = 0;
                    int32 TrackFloatKeyCount = 0;
                    TArray<TSharedPtr<FJsonValue>> SectionItems;
                    for (UMovieSceneSection* Section : Track->GetAllSections())
                    {
                        if (!IsValid(Section))
                        {
                            continue;
                        }
                        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
                        SectionObject->SetStringField(TEXT("class"), Section->GetClass() ? Section->GetClass()->GetName() : FString());
                        SectionObject->SetBoolField(TEXT("has_start_frame"), Section->HasStartFrame());
                        SectionObject->SetBoolField(TEXT("has_end_frame"), Section->HasEndFrame());
                        if (Section->HasStartFrame())
                        {
                            SectionObject->SetNumberField(TEXT("inclusive_start_frame"), Section->GetInclusiveStartFrame().Value);
                        }
                        if (Section->HasEndFrame())
                        {
                            SectionObject->SetNumberField(TEXT("exclusive_end_frame"), Section->GetExclusiveEndFrame().Value);
                        }

                        const UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(Section);
                        if (FloatSection)
                        {
                            ++TrackFloatSectionCount;
                            ++FloatSectionCount;
                            const FMovieSceneFloatChannel& Channel = FloatSection->GetChannel();
                            const int32 KeyCount = Channel.GetNumKeys();
                            TrackFloatKeyCount += KeyCount;
                            FloatKeyCount += KeyCount;
                            SectionObject->SetNumberField(TEXT("float_key_count"), KeyCount);

                            TArray<TSharedPtr<FJsonValue>> Keys;
                            const TArrayView<const FFrameNumber> Times = Channel.GetTimes();
                            const TArrayView<const FMovieSceneFloatValue> Values = Channel.GetValues();
                            const int32 KeySampleCount = FMath::Min(Times.Num(), Values.Num());
                            for (int32 KeyIndex = 0; KeyIndex < KeySampleCount; ++KeyIndex)
                            {
                                TSharedRef<FJsonObject> KeyObject = MakeShared<FJsonObject>();
                                KeyObject->SetNumberField(TEXT("frame"), Times[KeyIndex].Value);
                                KeyObject->SetNumberField(TEXT("value"), Values[KeyIndex].Value);
                                Keys.Add(ObjectValue(KeyObject));
                            }
                            SectionObject->SetArrayField(TEXT("keys"), Keys);
                        }
                        SectionItems.Add(ObjectValue(SectionObject));
                    }

                    const bool bRenderOpacityTrack = PropertyName == FName(TEXT("RenderOpacity")) && TrackFloatSectionCount > 0;
                    if (bRenderOpacityTrack)
                    {
                        ++RenderOpacityTrackCount;
                    }
                    TrackObject->SetBoolField(TEXT("render_opacity_track"), bRenderOpacityTrack);
                    TrackObject->SetNumberField(TEXT("section_count"), Track->GetAllSections().Num());
                    TrackObject->SetNumberField(TEXT("float_section_count"), TrackFloatSectionCount);
                    TrackObject->SetNumberField(TEXT("float_key_count"), TrackFloatKeyCount);
                    TrackObject->SetArrayField(TEXT("sections"), SectionItems);
                    TrackItems.Add(ObjectValue(TrackObject));
                }

                BindingObject->SetNumberField(TEXT("track_count"), TrackItems.Num());
                BindingObject->SetArrayField(TEXT("tracks"), TrackItems);
                MovieSceneBindings.Add(ObjectValue(BindingObject));
            }
        }

        RenderOpacityTrackTotal += RenderOpacityTrackCount;
        FloatKeyTotal += FloatKeyCount;
        AnimationObject->SetNumberField(TEXT("movie_scene_possessable_count"), PossessableCount);
        AnimationObject->SetNumberField(TEXT("movie_scene_binding_count"), ObjectBindingCount);
        AnimationObject->SetNumberField(TEXT("track_count"), TrackCount);
        AnimationObject->SetNumberField(TEXT("render_opacity_track_count"), RenderOpacityTrackCount);
        AnimationObject->SetNumberField(TEXT("float_section_count"), FloatSectionCount);
        AnimationObject->SetNumberField(TEXT("float_key_count"), FloatKeyCount);
        AnimationObject->SetArrayField(TEXT("movie_scene_bindings"), MovieSceneBindings);

        const bool bAnimationValid = bHasMovieScene
            && AnimationBindings.Num() > 0
            && PossessableCount > 0
            && ObjectBindingCount > 0
            && RenderOpacityTrackCount > 0
            && FloatKeyCount >= 2
            && Animation->GetEndTime() > Animation->GetStartTime();
        if (bAnimationValid)
        {
            AnimationObject->SetStringField(TEXT("status"), TEXT("checked"));
            ++CheckedAnimationCount;
        }
        else
        {
            AnimationObject->SetStringField(TEXT("status"), TEXT("failed"));
            AnimationObject->SetStringField(TEXT("reason"), TEXT("Widget animation is missing a MovieScene, binding, possessable, RenderOpacity float track, keyed section, or positive duration"));
            ++FailedAnimationCount;
        }
        AnimationItems.Add(ObjectValue(AnimationObject));
    }

    Summary->SetNumberField(TEXT("checked_animation_count"), CheckedAnimationCount);
    Summary->SetNumberField(TEXT("failed_animation_count"), FailedAnimationCount);
    Summary->SetNumberField(TEXT("render_opacity_track_count"), RenderOpacityTrackTotal);
    Summary->SetNumberField(TEXT("float_key_count"), FloatKeyTotal);
    Summary->SetArrayField(TEXT("animations"), AnimationItems);
    Summary->SetStringField(
        TEXT("coverage_note"),
        TEXT("Static scan of UWidgetAnimation source data and MovieScene property tracks. Live time-sampled playback and pixel renders are verified during live editor widget observation.")
    );
    if (Animations.Num() == 0)
    {
        Summary->SetStringField(TEXT("status"), TEXT("not_applicable"));
        Summary->SetStringField(TEXT("reason"), TEXT("Widget Blueprint has no animations"));
    }
    else if (FailedAnimationCount == 0)
    {
        Summary->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        Summary->SetStringField(TEXT("status"), TEXT("failed"));
    }
    return Summary;
}

UWidget* ResolveRuntimeNavigationTarget(UWidgetTree* WidgetTree, const FWidgetNavigationData& NavigationData)
{
    if (NavigationData.Widget.IsValid())
    {
        return NavigationData.Widget.Get();
    }
    if (WidgetTree && !NavigationData.WidgetToFocus.IsNone())
    {
        return WidgetTree->FindWidget(NavigationData.WidgetToFocus);
    }
    return nullptr;
}

bool TryGetGamepadNavigationKey(const EUINavigation Direction, FKey& OutKey)
{
    switch (Direction)
    {
    case EUINavigation::Left:
        OutKey = EKeys::Gamepad_DPad_Left;
        return true;
    case EUINavigation::Right:
        OutKey = EKeys::Gamepad_DPad_Right;
        return true;
    case EUINavigation::Up:
        OutKey = EKeys::Gamepad_DPad_Up;
        return true;
    case EUINavigation::Down:
        OutKey = EKeys::Gamepad_DPad_Down;
        return true;
    default:
        return false;
    }
}

bool CodexWaitForPIEState(const bool bWantPlayWorld, const float TimeoutSeconds)
{
    (void)TimeoutSeconds;
    return GEditor && ((GEditor->PlayWorld != nullptr) == bWantPlayWorld);
}

TSharedRef<FJsonObject> CodexRunWidgetRuntimeNavigationCheck(UObject* Asset, const FIntPoint DrawSize)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("status"), TEXT("failed"));
    Report->SetStringField(TEXT("asset_path"), AssetPath);
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("method"), TEXT("slate_virtual_window_controller_navigation"));
    Report->SetStringField(TEXT("navigation_genesis"), TEXT("controller"));
    Report->SetNumberField(TEXT("virtual_window_width"), DrawSize.X);
    Report->SetNumberField(TEXT("virtual_window_height"), DrawSize.Y);
    Report->SetBoolField(TEXT("registered_virtual_window"), false);

    auto Fail = [&Report](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), Reason);
        return Report;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Live controller navigation traversal requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(Asset))
    {
        return Fail(TEXT("Widget asset could not be loaded"));
    }
    if (!FSlateApplication::IsInitialized())
    {
        return Fail(TEXT("Slate application is not initialized; controller navigation traversal requires an initialized Unreal Editor UI runtime"));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* ArchetypeTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!ArchetypeTree || !ArchetypeTree->RootWidget)
    {
        return Fail(TEXT("Widget tree root was unavailable"));
    }
    if (!GeneratedClass || !GeneratedClass->IsChildOf(UUserWidget::StaticClass()))
    {
        return Fail(TEXT("Widget Blueprint generated class was unavailable or is not a UUserWidget class"));
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!EditorWorld)
    {
        return Fail(TEXT("Editor world was unavailable for live Widget Blueprint instantiation"));
    }

    UUserWidget* Instance = CreateWidget<UUserWidget>(EditorWorld, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
    if (!Instance)
    {
        return Fail(TEXT("CreateWidget did not instantiate the Widget Blueprint"));
    }

    Instance->AddToRoot();
    TSharedPtr<SVirtualWindow> VirtualWindow;
    bool bRegisteredVirtualWindow = false;
    FSlateApplication& SlateApplication = FSlateApplication::Get();
    ON_SCOPE_EXIT
    {
        if (FSlateApplication::IsInitialized())
        {
            SlateApplication.ClearUserFocus(0, EFocusCause::SetDirectly);
            SlateApplication.ClearKeyboardFocus(EFocusCause::SetDirectly);
            if (bRegisteredVirtualWindow && VirtualWindow.IsValid())
            {
                SlateApplication.UnregisterVirtualWindow(VirtualWindow.ToSharedRef());
            }
        }
        if (Instance)
        {
            Instance->RemoveFromRoot();
        }
    };

    TSharedRef<SWidget> RootSlateWidget = Instance->TakeWidget();
    if (!Instance->WidgetTree || !Instance->WidgetTree->RootWidget)
    {
        return Fail(TEXT("Instantiated Widget Blueprint has no runtime widget tree root"));
    }

    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    VirtualWindow = SNew(SVirtualWindow).Size(RenderDrawSize);
    VirtualWindow->SetIsFocusable(true);
    VirtualWindow->SetContent(RootSlateWidget);
    VirtualWindow->Resize(RenderDrawSize);
    SlateApplication.RegisterVirtualWindow(VirtualWindow.ToSharedRef());
    bRegisteredVirtualWindow = true;
    Report->SetBoolField(TEXT("registered_virtual_window"), true);

    VirtualWindow->SlatePrepass(1.0f);
    RootSlateWidget->SlatePrepass(1.0f);

    IConsoleVariable* GamepadEditorNavigationCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Slate.EnableGamepadEditorNavigation"));
    Report->SetBoolField(TEXT("slate_enable_gamepad_editor_navigation"), GamepadEditorNavigationCVar ? GamepadEditorNavigationCVar->GetBool() : true);
    Report->SetStringField(TEXT("generated_class"), GeneratedClass->GetPathName());
    Report->SetStringField(TEXT("widget_tree"), Instance->WidgetTree->GetPathName());

    TArray<UWidget*> Widgets;
    Instance->WidgetTree->GetAllWidgets(Widgets);

    static const EUINavigation DirectionsToAttempt[] = {
        EUINavigation::Left,
        EUINavigation::Right,
        EUINavigation::Up,
        EUINavigation::Down,
        EUINavigation::Next,
        EUINavigation::Previous
    };

    int32 FocusableWidgetCount = 0;
    int32 ExplicitTransitionCount = 0;
    int32 AttemptedTransitionCount = 0;
    int32 CheckedTransitionCount = 0;
    int32 FailedTransitionCount = 0;
    int32 InputEventAttemptedTransitionCount = 0;
    int32 InputEventCheckedTransitionCount = 0;
    int32 InputEventFailedTransitionCount = 0;
    int32 InputEventSkippedTransitionCount = 0;
    TArray<TSharedPtr<FJsonValue>> Attempts;

    for (UWidget* Widget : Widgets)
    {
        UButton* SourceButton = Cast<UButton>(Widget);
        if (!IsValid(SourceButton) || !SourceButton->GetIsFocusable())
        {
            continue;
        }

        ++FocusableWidgetCount;
        const TSharedPtr<SWidget> SourceSlateWidget = SourceButton->GetCachedWidget();
        for (const EUINavigation Direction : DirectionsToAttempt)
        {
            const FWidgetNavigationData* NavigationData = GetWidgetNavigationDataForDirection(SourceButton->Navigation, Direction);
            if (!NavigationData || NavigationData->Rule != EUINavigationRule::Explicit)
            {
                continue;
            }

            ++ExplicitTransitionCount;
            ++AttemptedTransitionCount;
            UWidget* TargetWidget = ResolveRuntimeNavigationTarget(Instance->WidgetTree, *NavigationData);
            const TSharedPtr<SWidget> TargetSlateWidget = IsValid(TargetWidget) ? TargetWidget->GetCachedWidget() : TSharedPtr<SWidget>();

            TSharedRef<FJsonObject> Attempt = MakeShared<FJsonObject>();
            Attempt->SetStringField(TEXT("status"), TEXT("failed"));
            Attempt->SetStringField(TEXT("source_widget"), SourceButton->GetName());
            Attempt->SetStringField(TEXT("source_path"), SourceButton->GetPathName());
            Attempt->SetStringField(TEXT("direction"), EnumToString(Direction));
            Attempt->SetStringField(TEXT("rule"), EnumToString(NavigationData->Rule));
            Attempt->SetStringField(TEXT("widget_to_focus"), NavigationData->WidgetToFocus.ToString());
            Attempt->SetStringField(TEXT("target_widget"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetStringField(TEXT("target_path"), IsValid(TargetWidget) ? TargetWidget->GetPathName() : FString());
            Attempt->SetStringField(TEXT("navigation_genesis"), TEXT("controller"));
            Attempt->SetStringField(TEXT("processor"), TEXT("FSlateApplication::ProcessReply(FReply::SetNavigation, ENavigationGenesis::Controller)"));
            Attempt->SetStringField(TEXT("input_event_status"), TEXT("not_attempted"));
            Attempt->SetStringField(TEXT("input_event_processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent)"));
            Attempt->SetBoolField(TEXT("source_slate_valid"), SourceSlateWidget.IsValid());
            Attempt->SetBoolField(TEXT("target_slate_valid"), TargetSlateWidget.IsValid());
            Attempt->SetBoolField(TEXT("source_supports_keyboard_focus"), SourceSlateWidget.IsValid() && SourceSlateWidget->SupportsKeyboardFocus());
            Attempt->SetBoolField(TEXT("target_supports_keyboard_focus"), TargetSlateWidget.IsValid() && TargetSlateWidget->SupportsKeyboardFocus());

            FWidgetPath SourcePath;
            const bool bSourcePathFound = SourceSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(SourceSlateWidget.ToSharedRef(), SourcePath, EVisibility::All);
            FWidgetPath TargetPath;
            const bool bTargetPathFound = TargetSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(TargetSlateWidget.ToSharedRef(), TargetPath, EVisibility::All);
            Attempt->SetBoolField(TEXT("source_path_found"), bSourcePathFound);
            Attempt->SetBoolField(TEXT("target_path_found"), bTargetPathFound);

            if (!SourceSlateWidget.IsValid() || !TargetSlateWidget.IsValid() || !bSourcePathFound || !bTargetPathFound)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Source or target Slate widget could not be resolved inside the registered virtual window"));
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("skipped"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Source or target Slate widget could not be resolved for raw gamepad key-event routing"));
                ++InputEventSkippedTransitionCount;
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const bool bSetFocus = SlateApplication.SetUserFocus(0, SourceSlateWidget, EFocusCause::SetDirectly);
            const TSharedPtr<SWidget> FocusBefore = SlateApplication.GetUserFocusedWidget(0);
            const bool bSourceFocusReady = FocusBefore == SourceSlateWidget;
            Attempt->SetBoolField(TEXT("set_focus_success"), bSetFocus);
            Attempt->SetStringField(TEXT("focus_before"), WidgetNameForSlateWidget(Widgets, FocusBefore));
            Attempt->SetBoolField(TEXT("focus_before_is_source"), bSourceFocusReady);
            Attempt->SetBoolField(TEXT("source_focus_ready"), bSourceFocusReady);
            if (!bSourceFocusReady)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Slate user focus could not be set to the source widget before traversal"));
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("skipped"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Slate user focus could not be set to the source widget before raw gamepad key-event routing"));
                ++InputEventSkippedTransitionCount;
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            FReply NavigationReply = FReply::Handled().SetNavigation(Direction, ENavigationGenesis::Controller, ENavigationSource::FocusedWidget);
            SlateApplication.ProcessReply(SourcePath, NavigationReply, nullptr, nullptr, 0);

            const TSharedPtr<SWidget> FocusAfter = SlateApplication.GetUserFocusedWidget(0);
            const bool bReachedExpected = FocusAfter == TargetSlateWidget;
            Attempt->SetStringField(TEXT("focus_after"), WidgetNameForSlateWidget(Widgets, FocusAfter));
            Attempt->SetStringField(TEXT("expected_focus_after"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetBoolField(TEXT("focus_reached_expected"), bReachedExpected);
            if (bReachedExpected)
            {
                Attempt->SetStringField(TEXT("status"), TEXT("checked"));
                ++CheckedTransitionCount;
            }
            else
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Controller navigation reply did not move Slate focus to the explicit target widget"));
                ++FailedTransitionCount;
            }

            FKey InputEventKey;
            if (!TryGetGamepadNavigationKey(Direction, InputEventKey))
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("not_applicable"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("This probe only maps directional controller navigation to UE gamepad D-pad key events; Next/Previous are covered by the FReply navigation gate."));
                ++InputEventSkippedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            ++InputEventAttemptedTransitionCount;
            Attempt->SetStringField(TEXT("input_event_key"), InputEventKey.ToString());
            Attempt->SetStringField(TEXT("input_event_origin"), TEXT("gamepad_dpad_synthesized_fkeyevent"));
            Attempt->SetBoolField(TEXT("input_event_physical_device_polled"), false);
            Attempt->SetStringField(TEXT("input_event_physical_device_note"), TEXT("This is a real Slate key-event routing probe using UE gamepad keys; it does not poll a physical controller device."));

            const bool bInputSetUserFocus = SlateApplication.SetUserFocus(0, SourceSlateWidget, EFocusCause::SetDirectly);
            const bool bInputSetKeyboardFocus = SlateApplication.SetKeyboardFocus(SourceSlateWidget, EFocusCause::SetDirectly);
            const TSharedPtr<SWidget> InputFocusBefore = SlateApplication.GetUserFocusedWidget(0);
            const bool bInputSourceFocusReady = InputFocusBefore == SourceSlateWidget;
            Attempt->SetBoolField(TEXT("input_event_set_user_focus_success"), bInputSetUserFocus);
            Attempt->SetBoolField(TEXT("input_event_set_keyboard_focus_success"), bInputSetKeyboardFocus);
            Attempt->SetStringField(TEXT("input_event_focus_before"), WidgetNameForSlateWidget(Widgets, InputFocusBefore));
            Attempt->SetBoolField(TEXT("input_event_focus_before_is_source"), bInputSourceFocusReady);

            if (!bInputSourceFocusReady)
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("failed"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Slate focus could not be reset to the source widget before raw gamepad key-event routing"));
                ++InputEventFailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const FKeyEvent KeyDownEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const EUINavigation InputDirection = SlateApplication.GetNavigationDirectionFromKey(KeyDownEvent);
            Attempt->SetStringField(TEXT("input_event_navigation_direction"), EnumToString(InputDirection));
            Attempt->SetBoolField(TEXT("input_event_direction_matches_rule"), InputDirection == Direction);

            const bool bKeyDownHandled = SlateApplication.ProcessKeyDownEvent(KeyDownEvent);
            const TSharedPtr<SWidget> InputFocusAfter = SlateApplication.GetUserFocusedWidget(0);
            const bool bInputReachedExpected = InputFocusAfter == TargetSlateWidget;
            const FKeyEvent KeyUpEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const bool bKeyUpHandled = SlateApplication.ProcessKeyUpEvent(KeyUpEvent);
            Attempt->SetBoolField(TEXT("input_event_key_down_handled"), bKeyDownHandled);
            Attempt->SetBoolField(TEXT("input_event_key_up_handled"), bKeyUpHandled);
            Attempt->SetStringField(TEXT("input_event_focus_after"), WidgetNameForSlateWidget(Widgets, InputFocusAfter));
            Attempt->SetStringField(TEXT("input_event_expected_focus_after"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetBoolField(TEXT("input_event_focus_reached_expected"), bInputReachedExpected);

            if (bKeyDownHandled && InputDirection == Direction && bInputReachedExpected)
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("checked"));
                ++InputEventCheckedTransitionCount;
            }
            else
