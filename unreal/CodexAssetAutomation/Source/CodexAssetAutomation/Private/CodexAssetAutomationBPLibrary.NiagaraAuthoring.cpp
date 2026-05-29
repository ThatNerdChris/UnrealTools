#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

UMaterialInterface* CodexResolveNiagaraRendererMaterial(const FString& RendererMaterialPath, FString& OutFailureReason)
{
    UMaterialInterface* RendererMaterial = nullptr;
    if (!RendererMaterialPath.TrimStartAndEnd().IsEmpty())
    {
        FString NormalizedRendererMaterialPath = RendererMaterialPath.TrimStartAndEnd();
        if (!NormalizedRendererMaterialPath.Contains(TEXT(".")) && NormalizedRendererMaterialPath.StartsWith(TEXT("/")))
        {
            NormalizedRendererMaterialPath = CodexPackageNameToObjectPath(CodexNormalizePackageName(NormalizedRendererMaterialPath));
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
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = TEXT("Niagara default sprite material could not be loaded: /Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial");
        return nullptr;
    }
    return RendererMaterial;
}

UNiagaraStatelessEmitterTemplate* CodexResolveDefaultStatelessEmitterTemplate(FString& OutFailureReason)
{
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
    return EmitterTemplate;
}

void CodexSetRange(FNiagaraDistributionRangeVector2& Distribution, const FVector2f& MinValue, const FVector2f& MaxValue)
{
    Distribution.Mode = ENiagaraDistributionMode::NonUniformRange;
    Distribution.Min = MinValue;
    Distribution.Max = MaxValue;
}

void CodexSetRange(FNiagaraDistributionRangeVector3& Distribution, const FVector3f& MinValue, const FVector3f& MaxValue)
{
    Distribution.Mode = ENiagaraDistributionMode::NonUniformRange;
    Distribution.Min = MinValue;
    Distribution.Max = MaxValue;
}

bool CodexConfigureMagentaTrailEmitter(UNiagaraStatelessEmitter* StatelessEmitter, const bool bSparkEmitter, FString& OutFailureReason)
{
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = TEXT("Cannot configure invalid Niagara stateless emitter.");
        return false;
    }

    UNiagaraStatelessModule_InitializeParticle* Initialize = CodexGetMutableStatelessModule<UNiagaraStatelessModule_InitializeParticle>(StatelessEmitter);
    UNiagaraStatelessModule_ShapeLocation* Shape = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ShapeLocation>(StatelessEmitter);
    UNiagaraStatelessModule_AddVelocity* AddVelocity = CodexGetMutableStatelessModule<UNiagaraStatelessModule_AddVelocity>(StatelessEmitter);
    UNiagaraStatelessModule_CurlNoiseForce* CurlNoise = CodexGetMutableStatelessModule<UNiagaraStatelessModule_CurlNoiseForce>(StatelessEmitter);
    UNiagaraStatelessModule_Drag* Drag = CodexGetMutableStatelessModule<UNiagaraStatelessModule_Drag>(StatelessEmitter);
    UNiagaraStatelessModule_ScaleColor* ScaleColor = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ScaleColor>(StatelessEmitter);
    UNiagaraStatelessModule_ScaleSpriteSize* ScaleSpriteSize = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ScaleSpriteSize>(StatelessEmitter);
    UNiagaraStatelessModule_SpriteRotationRate* RotationRate = CodexGetMutableStatelessModule<UNiagaraStatelessModule_SpriteRotationRate>(StatelessEmitter);

    if (!Initialize || !Shape || !AddVelocity || !CurlNoise || !Drag || !ScaleColor || !ScaleSpriteSize || !RotationRate)
    {
        OutFailureReason = FString::Printf(
            TEXT("Niagara stateless default template did not expose required modules for magenta fire trail: Initialize=%d Shape=%d Velocity=%d Curl=%d Drag=%d ScaleColor=%d ScaleSize=%d RotationRate=%d"),
            Initialize != nullptr,
            Shape != nullptr,
            AddVelocity != nullptr,
            CurlNoise != nullptr,
            Drag != nullptr,
            ScaleColor != nullptr,
            ScaleSpriteSize != nullptr,
            RotationRate != nullptr);
        return false;
    }

    Initialize->SetIsModuleEnabled(true);
    Shape->SetIsModuleEnabled(true);
    AddVelocity->SetIsModuleEnabled(true);
    CurlNoise->SetIsModuleEnabled(true);
    Drag->SetIsModuleEnabled(true);
    ScaleColor->SetIsModuleEnabled(true);
    ScaleSpriteSize->SetIsModuleEnabled(true);
    RotationRate->SetIsModuleEnabled(true);

    if (bSparkEmitter)
    {
        Initialize->LifetimeDistribution = FNiagaraDistributionRangeFloat(0.22f, 0.72f);
        Initialize->ColorDistribution.InitConstant(FLinearColor(1.0f, 0.05f, 0.95f, 1.0f));
        CodexSetRange(Initialize->SpriteSizeDistribution, FVector2f(3.0f, 10.0f), FVector2f(9.0f, 26.0f));
        CodexSetRange(Initialize->MeshScaleDistribution, FVector3f(0.35f, 0.18f, 0.18f), FVector3f(1.15f, 0.48f, 0.48f));
        Initialize->SpriteRotationDistribution = FNiagaraDistributionRangeFloat(-180.0f, 180.0f);

        Shape->ShapePrimitive = ENSM_ShapePrimitive::Cylinder;
        Shape->CylinderHeight = FNiagaraDistributionRangeFloat(24.0f);
        Shape->CylinderRadius = FNiagaraDistributionRangeFloat(16.0f);
        Shape->CylinderHeightMidpoint = FNiagaraDistributionRangeFloat(0.45f);
        Shape->bCylinderSurfaceOnly = false;
        Shape->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        AddVelocity->VelocityType = ENSM_VelocityType::Linear;
        CodexSetRange(AddVelocity->LinearVelocityDistribution, FVector3f(-720.0f, -170.0f, 70.0f), FVector3f(-260.0f, 170.0f, 360.0f));
        AddVelocity->LinearVelocityScale = FNiagaraDistributionRangeFloat(1.0f);
        AddVelocity->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        CurlNoise->NoiseStrength = 80.0f;
        CurlNoise->NoiseFrequency = 58.0f;
        Drag->DragDistribution = FNiagaraDistributionRangeFloat(0.08f, 0.55f);
        ScaleColor->ScaleDistribution.InitConstant(FLinearColor(2.2f, 0.12f, 2.6f, 1.0f));
        ScaleSpriteSize->ScaleDistribution.InitConstant(FVector2f(0.65f, 0.18f));
        RotationRate->RotationRateDistribution = FNiagaraDistributionRangeFloat(-540.0f, 540.0f);
    }
    else
    {
        Initialize->LifetimeDistribution = FNiagaraDistributionRangeFloat(0.46f, 1.05f);
        Initialize->ColorDistribution.InitConstant(FLinearColor(1.0f, 0.0f, 0.72f, 0.92f));
        CodexSetRange(Initialize->SpriteSizeDistribution, FVector2f(30.0f, 42.0f), FVector2f(92.0f, 138.0f));
        CodexSetRange(Initialize->MeshScaleDistribution, FVector3f(0.62f, 0.54f, 0.54f), FVector3f(1.55f, 1.22f, 1.22f));
        Initialize->SpriteRotationDistribution = FNiagaraDistributionRangeFloat(-80.0f, 80.0f);

        Shape->ShapePrimitive = ENSM_ShapePrimitive::Cylinder;
        Shape->CylinderHeight = FNiagaraDistributionRangeFloat(52.0f);
        Shape->CylinderRadius = FNiagaraDistributionRangeFloat(22.0f);
        Shape->CylinderHeightMidpoint = FNiagaraDistributionRangeFloat(0.38f);
        Shape->bCylinderSurfaceOnly = false;
        Shape->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        AddVelocity->VelocityType = ENSM_VelocityType::Linear;
        CodexSetRange(AddVelocity->LinearVelocityDistribution, FVector3f(-430.0f, -84.0f, 34.0f), FVector3f(-155.0f, 84.0f, 250.0f));
        AddVelocity->LinearVelocityScale = FNiagaraDistributionRangeFloat(1.0f);
        AddVelocity->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        CurlNoise->NoiseStrength = 54.0f;
        CurlNoise->NoiseFrequency = 32.0f;
        Drag->DragDistribution = FNiagaraDistributionRangeFloat(0.65f, 1.45f);
        ScaleColor->ScaleDistribution.InitConstant(FLinearColor(1.55f, 0.08f, 1.95f, 0.88f));
        ScaleSpriteSize->ScaleDistribution.InitConstant(FVector2f(1.18f, 1.42f));
        RotationRate->RotationRateDistribution = FNiagaraDistributionRangeFloat(-220.0f, 220.0f);
    }

    return true;
}

bool CodexAddStatelessSpriteEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason)
{
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = TEXT("Cannot add Niagara emitter to an invalid system.");
        return false;
    }
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara emitter '%s' without a valid renderer material."), *EmitterName);
        return false;
    }
    if (UMaterial* BaseRendererMaterial = RendererMaterial->GetMaterial())
    {
        BaseRendererMaterial->Modify();
        BaseRendererMaterial->bUsedWithNiagaraSprites = true;
        BaseRendererMaterial->bUsedWithParticleSprites = true;
        bool bNeedsUsageRecompile = false;
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraSprites, RendererMaterial);
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_ParticleSprites, RendererMaterial);
        BaseRendererMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        FAssetCompilingManager::Get().FinishAllCompilation();
        BaseRendererMaterial->MarkPackageDirty();
        CodexSaveAuthoredAssetPackage(BaseRendererMaterial);
    }
    if (!RendererMaterial->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites))
    {
        OutFailureReason = FString::Printf(
            TEXT("Renderer material '%s' does not pass MATUSAGE_NiagaraSprites; UE would render the default material instead."),
            *RendererMaterial->GetPathName());
        return false;
    }

    UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
        NiagaraSystem,
        MakeUniqueObjectName(NiagaraSystem, UNiagaraStatelessEmitter::StaticClass(), FName(*FString::Printf(TEXT("Stateless_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless sprite emitter: %s"), *EmitterName);
        return false;
    }

    StatelessEmitter->SetUniqueEmitterName(*EmitterName);

    FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
    SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
    SpawnInfo.Rate = FNiagaraDistributionRangeFloat(SpawnRate);
    SpawnInfo.bEnabled = true;

    UNiagaraStatelessEmitterTemplate* EmitterTemplate = CodexResolveDefaultStatelessEmitterTemplate(OutFailureReason);
    if (!IsValid(EmitterTemplate))
    {
        return false;
    }
    StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

    if (!CodexConfigureMagentaTrailEmitter(StatelessEmitter, bSparkEmitter, OutFailureReason))
    {
        return false;
    }

    UNiagaraSpriteRendererProperties* Renderer = NewObject<UNiagaraSpriteRendererProperties>(
        StatelessEmitter,
        MakeUniqueObjectName(StatelessEmitter, UNiagaraSpriteRendererProperties::StaticClass(), FName(*FString::Printf(TEXT("Renderer_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(Renderer))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara sprite renderer for emitter: %s"), *EmitterName);
        return false;
    }
    Renderer->Material = RendererMaterial;
    Renderer->PositionBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_POSITION);
    Renderer->ColorBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_COLOR);
    Renderer->VelocityBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VELOCITY);
    Renderer->SpriteRotationBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_ROTATION);
    Renderer->SpriteSizeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_SIZE);
    Renderer->SpriteFacingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_FACING);
    Renderer->SpriteAlignmentBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_ALIGNMENT);
    Renderer->SubImageIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SUB_IMAGE_INDEX);
    Renderer->DynamicMaterialBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM);
    Renderer->DynamicMaterial1Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_1);
    Renderer->DynamicMaterial2Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_2);
    Renderer->DynamicMaterial3Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_3);
    Renderer->CameraOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_CAMERA_OFFSET);
    Renderer->UVScaleBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_UV_SCALE);
    Renderer->PivotOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_PIVOT_OFFSET);
    Renderer->MaterialRandomBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MATERIAL_RANDOM);
    Renderer->NormalizedAgeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_NORMALIZED_AGE);
    Renderer->RendererVisibilityTagBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VISIBILITY_TAG);
    Renderer->CustomSortingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_AGE);
    StatelessEmitter->AddRenderer(Renderer, FGuid());

    UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
        GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UNiagaraEmitter::StaticClass(), FName(*EmitterName)),
        RF_Transactional);
    if (!IsValid(EmptyEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless sprite emitter: %s"), *EmitterName);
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
        OutFailureReason = FString::Printf(TEXT("Failed to add Niagara stateless sprite emitter to system: %s"), *EmitterName);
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
        OutFailureReason = FString::Printf(TEXT("Niagara system did not expose newly-added emitter handle: %s"), *AddedEmitterId.ToString(EGuidFormats::DigitsWithHyphens));
        return false;
    }
    AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
    AddedHandle->SetStatelessEmitter(StatelessEmitter);
    AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
    return true;
}

bool CodexAddStatelessMeshEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    UStaticMesh* ParticleMesh,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason)
{
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = TEXT("Cannot add Niagara mesh emitter to an invalid system.");
        return false;
    }
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara mesh emitter '%s' without a valid renderer material."), *EmitterName);
        return false;
    }
    if (!IsValid(ParticleMesh))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara mesh emitter '%s' without a valid particle mesh."), *EmitterName);
        return false;
    }
    if (UMaterial* BaseRendererMaterial = RendererMaterial->GetMaterial())
    {
        BaseRendererMaterial->Modify();
        BaseRendererMaterial->bUsedWithNiagaraMeshParticles = true;
        bool bNeedsUsageRecompile = false;
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraMeshParticles, RendererMaterial);
        BaseRendererMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        FAssetCompilingManager::Get().FinishAllCompilation();
        BaseRendererMaterial->MarkPackageDirty();
        CodexSaveAuthoredAssetPackage(BaseRendererMaterial);
    }
    if (!RendererMaterial->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles))
    {
        OutFailureReason = FString::Printf(
            TEXT("Renderer material '%s' does not pass MATUSAGE_NiagaraMeshParticles; UE would render the default material instead."),
            *RendererMaterial->GetPathName());
        return false;
    }

    UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
        NiagaraSystem,
        MakeUniqueObjectName(NiagaraSystem, UNiagaraStatelessEmitter::StaticClass(), FName(*FString::Printf(TEXT("Stateless_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless mesh emitter: %s"), *EmitterName);
        return false;
    }

    StatelessEmitter->SetUniqueEmitterName(*EmitterName);

    FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
    SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
    SpawnInfo.Rate = FNiagaraDistributionRangeFloat(SpawnRate);
    SpawnInfo.bEnabled = true;

    UNiagaraStatelessEmitterTemplate* EmitterTemplate = CodexResolveDefaultStatelessEmitterTemplate(OutFailureReason);
    if (!IsValid(EmitterTemplate))
    {
        return false;
    }
    StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

    if (!CodexConfigureMagentaTrailEmitter(StatelessEmitter, bSparkEmitter, OutFailureReason))
    {
        return false;
    }

    UNiagaraMeshRendererProperties* Renderer = NewObject<UNiagaraMeshRendererProperties>(
        StatelessEmitter,
        MakeUniqueObjectName(StatelessEmitter, UNiagaraMeshRendererProperties::StaticClass(), FName(*FString::Printf(TEXT("Renderer_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(Renderer))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara mesh renderer for emitter: %s"), *EmitterName);
        return false;
    }

    Renderer->Modify();
    Renderer->Meshes.Reset();
    Renderer->OverrideMaterials.Reset();

    FNiagaraMeshRendererMeshProperties& MeshProperties = Renderer->Meshes.AddDefaulted_GetRef();
    MeshProperties.Mesh = ParticleMesh;
    MeshProperties.Scale = bSparkEmitter ? FVector(0.82, 0.72, 0.72) : FVector(1.0, 1.0, 1.0);
    MeshProperties.Rotation = FRotator(0.0, 90.0, 0.0);
    MeshProperties.PivotOffset = FVector::ZeroVector;
    MeshProperties.PivotOffsetSpace = ENiagaraMeshPivotOffsetSpace::Mesh;
    MeshProperties.LODMode = ENiagaraMeshLODMode::LODLevel;
    MeshProperties.LODLevel = 0;

    Renderer->SourceMode = ENiagaraRendererSourceDataMode::Particles;
    Renderer->FacingMode = ENiagaraMeshFacingMode::Velocity;
    Renderer->MeshBoundsScale = FVector(2.75, 2.75, 2.75);
    Renderer->bOverrideMaterials = true;
    Renderer->bEnableFrustumCulling = false;
    Renderer->bEnableCameraDistanceCulling = false;
    Renderer->bCastShadows = 0;
    Renderer->RendererVisibility = 0;
    const int32 MaterialSlotCount = FMath::Max(1, ParticleMesh->GetStaticMaterials().Num());
    Renderer->OverrideMaterials.Reserve(MaterialSlotCount);
    for (int32 SlotIndex = 0; SlotIndex < MaterialSlotCount; ++SlotIndex)
    {
        FNiagaraMeshMaterialOverride& MaterialOverride = Renderer->OverrideMaterials.AddDefaulted_GetRef();
        MaterialOverride.ExplicitMat = RendererMaterial;
    }

    StatelessEmitter->AddRenderer(Renderer, FGuid());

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

} // namespace CodexAssetAutomation::BPLibraryPrivate
