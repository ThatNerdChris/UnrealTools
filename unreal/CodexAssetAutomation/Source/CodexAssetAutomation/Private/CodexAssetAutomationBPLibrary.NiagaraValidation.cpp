#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

void AddRapidIterationFloatParameters(
    UNiagaraScript* Script,
    const FString& ScriptRole,
    const FString& NameToken,
    TArray<TSharedPtr<FJsonValue>>& OutParameters,
    double& OutTotal,
    int32& OutCount)
{
    if (!IsValid(Script))
    {
        return;
    }

    for (const FNiagaraVariableWithOffset& Parameter : Script->RapidIterationParameters.ReadParameterVariables())
    {
        const FString ParameterName = Parameter.GetName().ToString();
        if (!ParameterName.Contains(NameToken, ESearchCase::IgnoreCase) || Parameter.GetSizeInBytes() != sizeof(float))
        {
            continue;
        }

        const uint8* Data = Script->RapidIterationParameters.GetParameterData(Parameter);
        if (!Data)
        {
            continue;
        }

        float Value = 0.0f;
        FMemory::Memcpy(&Value, Data, sizeof(float));
        if (!FMath::IsFinite(Value))
        {
            continue;
        }

        TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
        ParameterObject->SetStringField(TEXT("script_role"), ScriptRole);
        ParameterObject->SetStringField(TEXT("script_name"), Script->GetName());
        ParameterObject->SetStringField(TEXT("parameter"), ParameterName);
        ParameterObject->SetNumberField(TEXT("value"), Value);
        OutParameters.Add(ObjectValue(ParameterObject));
        OutTotal += Value;
        ++OutCount;
    }
}

void AddNiagaraSystemQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset);
    if (!IsValid(NiagaraSystem))
    {
        SetUnknownField(Object, TEXT("emitters"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("spawn_rate"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("cpu_gpu_mode"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("materials"), TEXT("Asset is not a Niagara System"));
        return;
    }

    const TArray<FNiagaraEmitterHandle>& EmitterHandles = NiagaraSystem->GetEmitterHandles();
    TArray<TSharedPtr<FJsonValue>> HandleObjects;
    TArray<TSharedPtr<FJsonValue>> CpuGpuModes;
    TArray<TSharedPtr<FJsonValue>> MaterialObjects;
    TSet<FString> UniqueMaterialPaths;
    TArray<TSharedPtr<FJsonValue>> SpawnRateParameters;
    double AggregateSpawnRate = 0.0;
    int32 SpawnRateParameterCount = 0;
    bool bHasRapidIterationSpawnRate = false;
    bool bHasStatelessSpawnRate = false;
    int32 FailedEmitterDataCount = 0;
    int32 RendererCount = 0;
    int32 InnerNiagaraEmitterCount = 0;
    int32 InnerStatelessEmitterCount = 0;
    int32 InnerRendererCount = 0;
    TArray<TSharedPtr<FJsonValue>> InnerNiagaraSamples;

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(NiagaraSystem, InnerObjects, true);
    for (UObject* InnerObject : InnerObjects)
    {
        if (!IsValid(InnerObject))
        {
            continue;
        }

        const bool bIsEmitter = InnerObject->IsA<UNiagaraEmitter>();
        const bool bIsStatelessEmitter = InnerObject->IsA<UNiagaraStatelessEmitter>();
        const bool bIsRenderer = InnerObject->IsA<UNiagaraRendererProperties>();
        if (bIsEmitter)
        {
            ++InnerNiagaraEmitterCount;
        }
        if (bIsStatelessEmitter)
        {
            ++InnerStatelessEmitterCount;
        }
        if (bIsRenderer)
        {
            ++InnerRendererCount;
        }

        if ((bIsEmitter || bIsStatelessEmitter || bIsRenderer) && InnerNiagaraSamples.Num() < 32)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("name"), InnerObject->GetName());
            Sample->SetStringField(TEXT("class"), InnerObject->GetClass() ? InnerObject->GetClass()->GetName() : FString());
            Sample->SetStringField(TEXT("path"), InnerObject->GetPathName());
            Sample->SetNumberField(TEXT("object_flags"), static_cast<double>(InnerObject->GetFlags()));
            InnerNiagaraSamples.Add(ObjectValue(Sample));
        }
    }
    const int32 InnerEmitterLikeCount = InnerNiagaraEmitterCount + InnerStatelessEmitterCount;
    const bool bZeroHandleInnerEmitterMismatch = EmitterHandles.Num() == 0 && InnerEmitterLikeCount > 0;

    TSharedRef<FJsonObject> InnerNiagara = MakeShared<FJsonObject>();
    InnerNiagara->SetStringField(TEXT("status"), TEXT("checked"));
    InnerNiagara->SetStringField(TEXT("source"), TEXT("GetObjectsWithOuter(NiagaraSystem, recursive=true)"));
    InnerNiagara->SetNumberField(TEXT("object_count"), InnerObjects.Num());
    InnerNiagara->SetNumberField(TEXT("niagara_emitter_count"), InnerNiagaraEmitterCount);
    InnerNiagara->SetNumberField(TEXT("stateless_emitter_count"), InnerStatelessEmitterCount);
    InnerNiagara->SetNumberField(TEXT("renderer_count"), InnerRendererCount);
    InnerNiagara->SetArrayField(TEXT("samples"), InnerNiagaraSamples);
    Object->SetObjectField(TEXT("inner_niagara_objects"), InnerNiagara);

    for (const FNiagaraEmitterHandle& Handle : EmitterHandles)
    {
        TSharedRef<FJsonObject> HandleObject = MakeShared<FJsonObject>();
        HandleObject->SetStringField(TEXT("name"), Handle.GetName().ToString());
        HandleObject->SetStringField(TEXT("id"), Handle.GetId().ToString(EGuidFormats::DigitsWithHyphens));
        HandleObject->SetBoolField(TEXT("enabled"), Handle.GetIsEnabled());
        HandleObject->SetStringField(TEXT("mode"), EnumToString(Handle.GetEmitterMode()));
        HandleObject->SetStringField(TEXT("unique_instance_name"), Handle.GetUniqueInstanceName());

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

} // namespace CodexAssetAutomation::BPLibraryPrivate
