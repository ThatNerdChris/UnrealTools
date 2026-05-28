    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    double Opacity = 1.0;
    const bool bHasOpacity = Operation->TryGetNumberField(TEXT("opacity"), Opacity);
    double OpacityMask = 1.0;
    const bool bHasOpacityMask = Operation->TryGetNumberField(TEXT("opacity_mask"), OpacityMask);
    if (bHasOpacity && bHasOpacityMask)
    {
        OutFailureReason = TEXT("Material authoring supports either opacity or opacity_mask, not both");
        return nullptr;
    }

    FLinearColor EmissiveColor = FLinearColor::Black;
    const bool bHasEmissiveColor = Operation->HasField(TEXT("emissive_color"));
    if (bHasEmissiveColor && !CodexTryReadLinearColorField(Operation, TEXT("emissive_color"), EmissiveColor, OutFailureReason))
    {
        return nullptr;
    }
    double EmissiveStrength = 1.0;
    Operation->TryGetNumberField(TEXT("emissive_strength"), EmissiveStrength);
    FLinearColor WorldPositionOffset = FLinearColor::Black;
    const bool bHasWorldPositionOffset = Operation->HasField(TEXT("world_position_offset"));
    if (bHasWorldPositionOffset && !CodexTryReadVector3Field(Operation, TEXT("world_position_offset"), WorldPositionOffset, OutFailureReason))
    {
        return nullptr;
    }

    EBlendMode RequestedBlendMode = BLEND_Opaque;
    FString BlendModeText;
    if (Operation->TryGetStringField(TEXT("blend_mode"), BlendModeText))
    {
        if (!CodexTryParseMaterialBlendMode(BlendModeText, RequestedBlendMode))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported blend_mode: %s"), *BlendModeText);
            return nullptr;
        }
    }
    else if (bHasOpacity)
    {
        RequestedBlendMode = BLEND_Translucent;
    }
    else if (bHasOpacityMask)
    {
        RequestedBlendMode = BLEND_Masked;
    }
    EMaterialShadingModel RequestedShadingModel = MSM_DefaultLit;
    FString ShadingModelText;
    if (Operation->TryGetStringField(TEXT("shading_model"), ShadingModelText))
    {
        if (!CodexTryParseMaterialShadingModel(ShadingModelText, RequestedShadingModel))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported shading_model: %s"), *ShadingModelText);
            return nullptr;
        }
    }

    bool bUsedWithNiagaraSprites = false;
    Operation->TryGetBoolField(TEXT("used_with_niagara_sprites"), bUsedWithNiagaraSprites);
    bool bUsedWithNiagaraMeshParticles = false;
    Operation->TryGetBoolField(TEXT("used_with_niagara_mesh_particles"), bUsedWithNiagaraMeshParticles);
    bool bUsedWithSkeletalMesh = false;
    Operation->TryGetBoolField(TEXT("used_with_skeletal_mesh"), bUsedWithSkeletalMesh);
    const bool bUsedWithNiagaraRendererParticles = bUsedWithNiagaraSprites || bUsedWithNiagaraMeshParticles;

    if (bHasOpacity && RequestedBlendMode != BLEND_Translucent && RequestedBlendMode != BLEND_Additive)
    {
        OutFailureReason = TEXT("opacity requires blend_mode translucent or additive");
        return nullptr;
    }
    if (bHasOpacityMask && RequestedBlendMode != BLEND_Masked)
    {
        OutFailureReason = TEXT("opacity_mask requires blend_mode masked");
        return nullptr;
    }

    FString BaseColorTexturePath;
    UTexture2D* BaseColorTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("base_color_texture"), BaseColorTexturePath) && !BaseColorTexturePath.TrimStartAndEnd().IsEmpty())
    {
        BaseColorTexture = CodexLoadTexture2DFromPath(BaseColorTexturePath, OutFailureReason);
        if (!BaseColorTexture)
        {
            return nullptr;
        }
    }

    FString NormalTexturePath;
    UTexture2D* NormalTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("normal_texture"), NormalTexturePath) && !NormalTexturePath.TrimStartAndEnd().IsEmpty())
    {
        NormalTexture = CodexLoadTexture2DFromPath(NormalTexturePath, OutFailureReason);
        if (!NormalTexture)
        {
            return nullptr;
        }
    }

    FString OrmTexturePath;
    UTexture2D* OrmTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("orm_texture"), OrmTexturePath) && !OrmTexturePath.TrimStartAndEnd().IsEmpty())
    {
        OrmTexture = CodexLoadTexture2DFromPath(OrmTexturePath, OutFailureReason);
        if (!OrmTexture)
        {
            return nullptr;
        }
    }

    FString BaseColorFunctionPath;
    UMaterialFunctionInterface* BaseColorFunction = nullptr;
    if (Operation->TryGetStringField(TEXT("base_color_function"), BaseColorFunctionPath) && !BaseColorFunctionPath.TrimStartAndEnd().IsEmpty())
    {
        const FString ObjectPath = BaseColorFunctionPath.Contains(TEXT("."))
            ? BaseColorFunctionPath
            : CodexPackageNameToObjectPath(CodexNormalizePackageName(BaseColorFunctionPath));
        BaseColorFunction = LoadObject<UMaterialFunctionInterface>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
        if (!IsValid(BaseColorFunction))
        {
            OutFailureReason = FString::Printf(TEXT("Material function could not be loaded: %s"), *BaseColorFunctionPath);
            return nullptr;
        }
        if (BaseColorFunction->GetMaterialFunctionUsage() != EMaterialFunctionUsage::Default)
        {
            OutFailureReason = FString::Printf(TEXT("base_color_function must reference a default material function, not %s"), *EnumToString(BaseColorFunction->GetMaterialFunctionUsage()));
            return nullptr;
        }
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UMaterial::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UMaterial* Material = Cast<UMaterial>(ExistingObject);
    const bool bCreated = Material == nullptr;
    if (Material == nullptr)
    {
        UMaterialFactoryNew* MaterialFactory = NewObject<UMaterialFactoryNew>();
        FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
        UObject* CreatedAsset = AssetToolsModule.Get().CreateAsset(
            AssetName,
            FPackageName::GetLongPackagePath(PackageName),
            UMaterial::StaticClass(),
            MaterialFactory);
        Material = Cast<UMaterial>(CreatedAsset);
        if (!Material)
        {
            Material = Cast<UMaterial>(MaterialFactory->FactoryCreateNew(
                UMaterial::StaticClass(),
                Package,
                FName(*AssetName),
                RF_Public | RF_Standalone | RF_Transactional,
                nullptr,
                GWarn));
        }
    }
    if (!IsValid(Material))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create material: %s"), *AssetPathText);
        return nullptr;
    }

    Material->Modify();
    Material->PreEditChange(nullptr);
    Material->MaterialDomain = MD_Surface;
    Material->BlendMode = RequestedBlendMode;
    Material->SetShadingModel(RequestedShadingModel);
    if (bUsedWithNiagaraSprites)
    {
        Material->bUsedWithNiagaraSprites = true;
        Material->bUsedWithParticleSprites = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraSprites);
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_ParticleSprites);
    }
    if (bUsedWithNiagaraMeshParticles)
    {
        Material->bUsedWithNiagaraMeshParticles = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraMeshParticles);
    }
    if (bUsedWithSkeletalMesh)
    {
        Material->bUsedWithSkeletalMesh = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_SkeletalMesh);
    }
    Material->OpacityMaskClipValue = 0.3333f;
    CodexResetAuthoredMaterialGraph(Material);

    UMaterialExpressionVectorParameter* BaseColorExpression = CodexAddVectorParameterExpression(Material, TEXT("BaseColor"), BaseColor, -400, -120);
    UMaterialExpressionScalarParameter* RoughnessExpression = CodexAddScalarParameterExpression(
        Material,
        TEXT("Roughness"),
        static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)),
        -400,
        80);
    UMaterialExpressionScalarParameter* MetallicExpression = CodexAddScalarParameterExpression(
        Material,
        TEXT("Metallic"),
        static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0)),
        -400,
        260);
    if (!BaseColorExpression || !RoughnessExpression || !MetallicExpression)
    {
        OutFailureReason = TEXT("Failed to create BaseColor/Roughness/Metallic parameter expressions for authored material");
        return nullptr;
    }

    UMaterialExpression* BaseColorSourceExpression = BaseColorExpression;
    UMaterialExpressionTextureSampleParameter2D* BaseColorTextureExpression = nullptr;
    if (BaseColorTexture)
    {
        BaseColorTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("BaseColorTexture"),
            BaseColorTexture,
            SAMPLERTYPE_Color,
            -760,
            -120);
        UMaterialExpressionMultiply* BaseColorMultiplyExpression = CodexAddMultiplyExpression(Material, -120, -120);
        if (!BaseColorTextureExpression || !BaseColorMultiplyExpression)
        {
            OutFailureReason = TEXT("Failed to create BaseColor texture parameter graph for authored material");
            return nullptr;
        }
        BaseColorTextureExpression->ConnectExpression(&BaseColorMultiplyExpression->A, 0);
        BaseColorExpression->ConnectExpression(&BaseColorMultiplyExpression->B, 0);
        BaseColorSourceExpression = BaseColorMultiplyExpression;
    }

    if (BaseColorFunction)
    {
        UMaterialExpressionMaterialFunctionCall* FunctionCall = Cast<UMaterialExpressionMaterialFunctionCall>(
            UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMaterialFunctionCall::StaticClass(), 160, -120));
        if (!FunctionCall || !FunctionCall->SetMaterialFunction(BaseColorFunction))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create material function call for %s"), *BaseColorFunctionPath);
            return nullptr;
        }
        if (FunctionCall->FunctionInputs.Num() <= 0 || FunctionCall->FunctionOutputs.Num() <= 0)
        {
            OutFailureReason = FString::Printf(TEXT("Material function %s exposes no usable input/output pins"), *BaseColorFunctionPath);
            return nullptr;
        }
        BaseColorSourceExpression->ConnectExpression(&FunctionCall->FunctionInputs[0].Input, 0);
        CodexConnectMaterialProperty(Material, MP_BaseColor, FunctionCall);
    }
    else
    {
        CodexConnectMaterialProperty(Material, MP_BaseColor, BaseColorSourceExpression);
    }

    if (OrmTexture)
    {
        UMaterialExpressionTextureSampleParameter2D* OrmTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("OrmTexture"),
            OrmTexture,
            SAMPLERTYPE_Masks,
            -760,
            440);
        UMaterialExpressionComponentMask* AmbientOcclusionMask = CodexAddComponentMaskExpression(Material, true, false, false, false, -400, 440);
        UMaterialExpressionComponentMask* RoughnessMask = CodexAddComponentMaskExpression(Material, false, true, false, false, -400, 540);
        UMaterialExpressionComponentMask* MetallicMask = CodexAddComponentMaskExpression(Material, false, false, true, false, -400, 640);
        if (!OrmTextureExpression || !AmbientOcclusionMask || !RoughnessMask || !MetallicMask)
        {
            OutFailureReason = TEXT("Failed to create packed ORM texture graph for authored material");
            return nullptr;
        }

        OrmTextureExpression->ConnectExpression(&AmbientOcclusionMask->Input, 0);
        OrmTextureExpression->ConnectExpression(&RoughnessMask->Input, 0);
        OrmTextureExpression->ConnectExpression(&MetallicMask->Input, 0);
        CodexConnectMaterialProperty(Material, MP_AmbientOcclusion, AmbientOcclusionMask);
        CodexConnectMaterialProperty(Material, MP_Roughness, RoughnessMask);
        CodexConnectMaterialProperty(Material, MP_Metallic, MetallicMask);
    }
    else
    {
        CodexConnectMaterialProperty(Material, MP_Roughness, RoughnessExpression);
        CodexConnectMaterialProperty(Material, MP_Metallic, MetallicExpression);
    }
    UMaterialExpressionParticleColor* ParticleColorExpression = nullptr;
    if (bHasEmissiveColor || (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr))
    {
        UMaterialExpressionVectorParameter* EmissiveExpression = nullptr;
        if (bHasEmissiveColor)
        {
            EmissiveExpression = CodexAddVectorParameterExpression(
                Material,
                TEXT("EmissiveColor"),
                EmissiveColor,
                -400,
                620);
            if (!EmissiveExpression)
            {
                OutFailureReason = TEXT("Failed to create EmissiveColor parameter expression for authored material");
                return nullptr;
            }
        }

        UMaterialExpression* EmissiveSourceExpression = EmissiveExpression;
        if (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr)
        {
            EmissiveSourceExpression = BaseColorTextureExpression;
            if (EmissiveExpression)
            {
                UMaterialExpressionMultiply* TextureTintMultiply = CodexAddMultiplyExpression(Material, -180, 620);
                if (!TextureTintMultiply)
                {
                OutFailureReason = TEXT("Failed to create texture tint graph for Niagara renderer material");
                    return nullptr;
                }
                BaseColorTextureExpression->ConnectExpression(&TextureTintMultiply->A, 0);
                EmissiveExpression->ConnectExpression(&TextureTintMultiply->B, 0);
                EmissiveSourceExpression = TextureTintMultiply;
            }
        }
        else if (bUsedWithNiagaraSprites && EmissiveExpression)
        {
            ParticleColorExpression = Cast<UMaterialExpressionParticleColor>(
                UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionParticleColor::StaticClass(), -760, 620));
            UMaterialExpressionMultiply* ParticleTintMultiply = CodexAddMultiplyExpression(Material, -180, 620);
            if (!ParticleColorExpression || !ParticleTintMultiply)
            {
                OutFailureReason = TEXT("Failed to create ParticleColor tint graph for Niagara renderer material");
                return nullptr;
            }
            ParticleColorExpression->ConnectExpression(&ParticleTintMultiply->A, 0);
            EmissiveExpression->ConnectExpression(&ParticleTintMultiply->B, 0);
            EmissiveSourceExpression = ParticleTintMultiply;
        }
        if (!EmissiveSourceExpression)
        {
            OutFailureReason = TEXT("Failed to resolve emissive source expression for authored material");
            return nullptr;
        }
        if (!FMath::IsNearlyEqual(static_cast<float>(EmissiveStrength), 1.0f))
        {
            UMaterialExpressionScalarParameter* EmissiveStrengthExpression = CodexAddScalarParameterExpression(
                Material,
                TEXT("EmissiveStrength"),
                static_cast<float>(FMath::Max(0.0, EmissiveStrength)),
                -400,
                980);
            UMaterialExpressionMultiply* EmissiveStrengthMultiply = CodexAddMultiplyExpression(Material, 120, 620);
            if (!EmissiveStrengthExpression || !EmissiveStrengthMultiply)
            {
                OutFailureReason = TEXT("Failed to create EmissiveStrength graph for authored material");
                return nullptr;
            }
            EmissiveSourceExpression->ConnectExpression(&EmissiveStrengthMultiply->A, 0);
            EmissiveStrengthExpression->ConnectExpression(&EmissiveStrengthMultiply->B, 0);
            EmissiveSourceExpression = EmissiveStrengthMultiply;
        }
        CodexConnectMaterialProperty(Material, MP_EmissiveColor, EmissiveSourceExpression);
    }
    if (bHasOpacity)
    {
        UMaterialExpressionScalarParameter* OpacityExpression = CodexAddScalarParameterExpression(
            Material,
            TEXT("Opacity"),
            static_cast<float>(FMath::Clamp(Opacity, 0.0, 1.0)),
            -400,
            800);
        if (!OpacityExpression)
        {
            OutFailureReason = TEXT("Failed to create Opacity parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_Opacity, OpacityExpression);
    }
    if (bHasOpacityMask)
    {
        UMaterialExpressionScalarParameter* OpacityMaskExpression = CodexAddScalarParameterExpression(
            Material,
            TEXT("OpacityMask"),
            static_cast<float>(FMath::Clamp(OpacityMask, 0.0, 1.0)),
            -400,
            800);
        if (!OpacityMaskExpression)
        {
            OutFailureReason = TEXT("Failed to create OpacityMask parameter expression for authored material");
            return nullptr;
        }
        if (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr)
        {
            CodexConnectMaterialProperty(Material, MP_OpacityMask, BaseColorTextureExpression, 4);
        }
        else
        {
            CodexConnectMaterialProperty(Material, MP_OpacityMask, OpacityMaskExpression);
        }
    }
    if (NormalTexture)
    {
        UMaterialExpressionTextureSampleParameter2D* NormalTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("NormalTexture"),
            NormalTexture,
            SAMPLERTYPE_Normal,
            -400,
            440);
        if (!NormalTextureExpression)
        {
            OutFailureReason = TEXT("Failed to create Normal texture parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_Normal, NormalTextureExpression);
    }
    if (bHasWorldPositionOffset)
    {
        UMaterialExpressionVectorParameter* WorldPositionOffsetExpression = CodexAddVectorParameterExpression(
            Material,
            TEXT("WorldPositionOffset"),
            WorldPositionOffset,
            -400,
            980);
        if (!WorldPositionOffsetExpression)
        {
            OutFailureReason = TEXT("Failed to create WorldPositionOffset parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_WorldPositionOffset, WorldPositionOffsetExpression);
    }

    CodexFinalizeMaterialEdit(Material);
    if (!Material->GetShadingModels().HasOnlyShadingModel(RequestedShadingModel))
    {
        Material->SetShadingModel(RequestedShadingModel);
        CodexFinalizeMaterialEdit(Material);
    }
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Material);
    }
    return Material;
}

UMaterialInstanceConstant* CodexAuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);
    FString ParentPath;
    Operation->TryGetStringField(TEXT("parent"), ParentPath);
    if (ParentPath.IsEmpty())
    {
        OutFailureReason = TEXT("Material instance operation requires parent");
        return nullptr;
    }

    FAssetData ParentAssetData;
    UMaterialInterface* ParentMaterial = Cast<UMaterialInterface>(CodexLoadAssetFromPath(AssetRegistry, ParentPath, ParentAssetData));
    if (!IsValid(ParentMaterial))
    {
        OutFailureReason = FString::Printf(TEXT("Parent material could not be loaded: %s"), *ParentPath);
        return nullptr;
    }

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UMaterialInstanceConstant::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    UMaterialInstanceConstant* Instance = Cast<UMaterialInstanceConstant>(ExistingObject);
    const bool bCreated = Instance == nullptr;
    if (Instance == nullptr)
    {
        Instance = NewObject<UMaterialInstanceConstant>(Package, FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
    }
    if (!IsValid(Instance))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create material instance: %s"), *AssetPathText);
        return nullptr;
    }

    Instance->Modify();
    Instance->PreEditChange(nullptr);
    Instance->SetParentEditorOnly(ParentMaterial);

    const TSharedPtr<FJsonObject>* ScalarParameters = nullptr;
    if (Operation->TryGetObjectField(TEXT("scalar_parameters"), ScalarParameters) && ScalarParameters && ScalarParameters->IsValid())
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*ScalarParameters)->Values)
        {
            if (!Pair.Value.IsValid() || Pair.Value->Type != EJson::Number)
            {
                OutFailureReason = FString::Printf(TEXT("Scalar material parameter '%s' must be numeric"), *Pair.Key);
                return nullptr;
            }
            Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), static_cast<float>(Pair.Value->AsNumber()));
        }
    }

    const TSharedPtr<FJsonObject>* VectorParameters = nullptr;
    if (Operation->TryGetObjectField(TEXT("vector_parameters"), VectorParameters) && VectorParameters && VectorParameters->IsValid())
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*VectorParameters)->Values)
        {
            FLinearColor Value;
            if (!CodexTryReadLinearColorValue(Pair.Value, Value, OutFailureReason))
            {
                OutFailureReason = FString::Printf(TEXT("Vector material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Value);
        }
    }

    const TSharedPtr<FJsonObject>* TextureParameters = nullptr;
    if (Operation->TryGetObjectField(TEXT("texture_parameters"), TextureParameters) && TextureParameters && TextureParameters->IsValid())
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*TextureParameters)->Values)
        {
            if (!Pair.Value.IsValid() || Pair.Value->Type != EJson::String)
            {
                OutFailureReason = FString::Printf(TEXT("Texture material parameter '%s' must be a /Game/... asset path"), *Pair.Key);
                return nullptr;
            }

            UTexture2D* Texture = CodexLoadTexture2DFromPath(Pair.Value->AsString(), OutFailureReason);
            if (!Texture)
            {
                OutFailureReason = FString::Printf(TEXT("Texture material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Texture);
        }
    }
    if (Operation->HasField(TEXT("world_position_offset")))
    {
        FLinearColor WorldPositionOffset;
        if (!CodexTryReadVector3Field(Operation, TEXT("world_position_offset"), WorldPositionOffset, OutFailureReason))
        {
            return nullptr;
        }
        Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(TEXT("WorldPositionOffset"))), WorldPositionOffset);
    }

    Instance->PostEditChange();
    Instance->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Instance);
    }
    return Instance;
}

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

template <typename TModule>
TModule* CodexGetMutableStatelessModule(UNiagaraStatelessEmitter* StatelessEmitter)
{
    return IsValid(StatelessEmitter)
        ? Cast<TModule>(StatelessEmitter->GetModule(TModule::StaticClass()))
        : nullptr;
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
