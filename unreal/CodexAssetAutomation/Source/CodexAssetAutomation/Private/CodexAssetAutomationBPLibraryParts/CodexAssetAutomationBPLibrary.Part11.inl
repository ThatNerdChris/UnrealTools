    {
        return nullptr;
    }

    Expression->Material = Material;
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->Group = TEXT("Codex");
    Expression->UpdateMaterialExpressionGuid(true, true);
    Expression->UpdateParameterGuid(true, true);
    CodexEnsureExpressionInCollections(Material, Expression);
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionScalarParameter* CodexAddScalarParameterExpression(UMaterial* Material, const FName ParameterName, const float Value, const int32 X, const int32 Y)
{
    UMaterialExpressionScalarParameter* Expression = Cast<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }

    Expression->Material = Material;
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->Group = TEXT("Codex");
    Expression->UpdateMaterialExpressionGuid(true, true);
    Expression->UpdateParameterGuid(true, true);
    CodexEnsureExpressionInCollections(Material, Expression);
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionTextureSampleParameter2D* CodexAddTextureParameterExpression(
    UMaterial* Material,
    const FName ParameterName,
    UTexture2D* Texture,
    const EMaterialSamplerType SamplerType,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionTextureSampleParameter2D* Expression = Cast<UMaterialExpressionTextureSampleParameter2D>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }

    Expression->Material = Material;
    Expression->ParameterName = ParameterName;
    Expression->Texture = Texture;
    Expression->SamplerType = SamplerType;
    Expression->Group = TEXT("Codex");
    Expression->UpdateMaterialExpressionGuid(true, true);
    Expression->UpdateParameterGuid(true, true);
    CodexEnsureExpressionInCollections(Material, Expression);
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionMultiply* CodexAddMultiplyExpression(UMaterial* Material, const int32 X, const int32 Y)
{
    UMaterialExpressionMultiply* Expression = Cast<UMaterialExpressionMultiply>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }

    Expression->Material = Material;
    CodexEnsureExpressionInCollections(Material, Expression);
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionComponentMask* CodexAddComponentMaskExpression(
    UMaterial* Material,
    const bool bR,
    const bool bG,
    const bool bB,
    const bool bA,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionComponentMask* Expression = Cast<UMaterialExpressionComponentMask>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), X, Y)
    );
    if (!Expression)
    {
        return nullptr;
    }

    Expression->Material = Material;
    Expression->R = bR ? 1 : 0;
    Expression->G = bG ? 1 : 0;
    Expression->B = bB ? 1 : 0;
    Expression->A = bA ? 1 : 0;
    CodexEnsureExpressionInCollections(Material, Expression);
    Expression->MarkPackageDirty();
    return Expression;
}

void CodexConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression, const int32 OutputIndex = 0)
{
    UMaterialEditorOnlyData* EditorOnly = Material ? Material->GetEditorOnlyData() : nullptr;
    if (!EditorOnly || !Expression)
    {
        return;
    }

    EditorOnly->Modify();
    switch (Property)
    {
    case MP_BaseColor:
        Expression->ConnectExpression(&EditorOnly->BaseColor, OutputIndex);
        break;
    case MP_Roughness:
        Expression->ConnectExpression(&EditorOnly->Roughness, OutputIndex);
        break;
    case MP_Metallic:
        Expression->ConnectExpression(&EditorOnly->Metallic, OutputIndex);
        break;
    case MP_EmissiveColor:
        Expression->ConnectExpression(&EditorOnly->EmissiveColor, OutputIndex);
        break;
    case MP_Normal:
        Expression->ConnectExpression(&EditorOnly->Normal, OutputIndex);
        break;
    case MP_Opacity:
        Expression->ConnectExpression(&EditorOnly->Opacity, OutputIndex);
        break;
    case MP_OpacityMask:
        Expression->ConnectExpression(&EditorOnly->OpacityMask, OutputIndex);
        break;
    case MP_AmbientOcclusion:
        Expression->ConnectExpression(&EditorOnly->AmbientOcclusion, OutputIndex);
        break;
    case MP_WorldPositionOffset:
        Expression->ConnectExpression(&EditorOnly->WorldPositionOffset, OutputIndex);
        break;
    default:
        if (FExpressionInput* Input = Material->GetExpressionInputForProperty(Property))
        {
            Expression->ConnectExpression(Input, OutputIndex);
        }
        break;
    }
    EditorOnly->MarkPackageDirty();
}

void CodexClearExpressionInput(FExpressionInput& Input)
{
    Input.Expression = nullptr;
    Input.OutputIndex = 0;
    Input.InputName = NAME_None;
    Input.Mask = 0;
    Input.MaskR = 0;
    Input.MaskG = 0;
    Input.MaskB = 0;
    Input.MaskA = 0;
}

void CodexClearMaterialInput(FColorMaterialInput& Input)
{
    CodexClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FLinearColor::Black;
}

void CodexClearMaterialInput(FScalarMaterialInput& Input)
{
    CodexClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = 0.0f;
}

void CodexClearMaterialInput(FVectorMaterialInput& Input)
{
    CodexClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector3f::ZeroVector;
}

void CodexClearMaterialInput(FVector2MaterialInput& Input)
{
    CodexClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector2f::ZeroVector;
}

void CodexClearMaterialInput(FShadingModelMaterialInput& Input)
{
    CodexClearExpressionInput(Input);
}

void CodexClearMaterialInput(FSubstrateMaterialInput& Input)
{
    CodexClearExpressionInput(Input);
}

void CodexClearMaterialInput(FMaterialAttributesInput& Input)
{
    CodexClearExpressionInput(Input);
    Input.PropertyConnectedMask = 0;
}

void CodexClearMaterialRootInputs(UMaterialEditorOnlyData* EditorOnly)
{
    if (!EditorOnly)
    {
        return;
    }

    CodexClearMaterialInput(EditorOnly->BaseColor);
    CodexClearMaterialInput(EditorOnly->Metallic);
    CodexClearMaterialInput(EditorOnly->Specular);
    CodexClearMaterialInput(EditorOnly->Roughness);
    CodexClearMaterialInput(EditorOnly->Anisotropy);
    CodexClearMaterialInput(EditorOnly->Normal);
    CodexClearMaterialInput(EditorOnly->Tangent);
    CodexClearMaterialInput(EditorOnly->EmissiveColor);
    CodexClearMaterialInput(EditorOnly->Opacity);
    CodexClearMaterialInput(EditorOnly->OpacityMask);
    CodexClearMaterialInput(EditorOnly->WorldPositionOffset);
    CodexClearMaterialInput(EditorOnly->Displacement);
    CodexClearMaterialInput(EditorOnly->SubsurfaceColor);
    CodexClearMaterialInput(EditorOnly->ClearCoat);
    CodexClearMaterialInput(EditorOnly->ClearCoatRoughness);
    CodexClearMaterialInput(EditorOnly->AmbientOcclusion);
    CodexClearMaterialInput(EditorOnly->Refraction);
    CodexClearMaterialInput(EditorOnly->MaterialAttributes);
    CodexClearMaterialInput(EditorOnly->PixelDepthOffset);
    CodexClearMaterialInput(EditorOnly->ShadingModelFromMaterialExpression);
    CodexClearMaterialInput(EditorOnly->SurfaceThickness);
    CodexClearMaterialInput(EditorOnly->FrontMaterial);

    for (FVector2MaterialInput& CustomizedUv : EditorOnly->CustomizedUVs)
    {
        CodexClearMaterialInput(CustomizedUv);
    }
}

void CodexResetAuthoredMaterialGraph(UMaterial* Material)
{
    if (!Material)
    {
        return;
    }

    Material->GetExpressionCollection().Empty();
    Material->EditorParameters.Empty();
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        EditorOnly->ExpressionCollection.Empty();
        CodexClearMaterialRootInputs(EditorOnly);
        EditorOnly->MarkPackageDirty();
    }
}

bool CodexSaveAuthoredAssetPackage(UObject* AuthoredAsset)
{
    if (!IsValid(AuthoredAsset))
    {
        return false;
    }

    UPackage* Package = AuthoredAsset->GetOutermost();
    if (!Package)
    {
        return false;
    }

    const FString PackageName = Package->GetName();
    if (!FPackageName::IsValidLongPackageName(PackageName))
    {
        return false;
    }

    const FString PackageFilename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PackageFilename), true);

    AuthoredAsset->MarkPackageDirty();
    Package->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    FlushRenderingCommands();

    auto ScanSavedPackage = [&PackageName, &PackageFilename]() -> bool
    {
        TArray<FString> PathsToScan;
        PathsToScan.Add(FPackageName::GetLongPackagePath(PackageName));
        FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
        AssetRegistryModule.Get().ScanPathsSynchronous(PathsToScan, false);
        return IFileManager::Get().FileExists(*PackageFilename);
    };

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    SaveArgs.Error = GWarn;
    SaveArgs.bWarnOfLongFilename = false;
    SaveArgs.bSlowTask = false;

    if (GEditor != nullptr)
    {
        TArray<UObject*> ObjectsToSave;
        ObjectsToSave.Add(AuthoredAsset);
        if (UPackageTools::SavePackagesForObjects(ObjectsToSave) && IFileManager::Get().FileExists(*PackageFilename))
        {
            return ScanSavedPackage();
        }

        AuthoredAsset->MarkPackageDirty();
        Package->MarkPackageDirty();
        Package->SetDirtyFlag(true);

        TArray<UPackage*> PackagesToSave;
        PackagesToSave.Add(Package);
        const FEditorFileUtils::EPromptReturnCode PromptSaveResult =
            FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, false, false);
        if (PromptSaveResult == FEditorFileUtils::PR_Success && IFileManager::Get().FileExists(*PackageFilename))
        {
            return ScanSavedPackage();
        }

        AuthoredAsset->MarkPackageDirty();
        Package->MarkPackageDirty();
        Package->SetDirtyFlag(true);
        if (UEditorLoadingAndSavingUtils::SavePackages(PackagesToSave, false) && IFileManager::Get().FileExists(*PackageFilename))
        {
            return ScanSavedPackage();
        }

        AuthoredAsset->MarkPackageDirty();
        Package->MarkPackageDirty();
        Package->SetDirtyFlag(true);
        if (GEditor->SavePackage(Package, AuthoredAsset, *PackageFilename, SaveArgs))
        {
            return ScanSavedPackage();
        }
    }

    AuthoredAsset->MarkPackageDirty();
    Package->MarkPackageDirty();
    Package->SetDirtyFlag(true);

    if (UPackage::SavePackage(Package, AuthoredAsset, *PackageFilename, SaveArgs))
    {
        return ScanSavedPackage();
    }

    AuthoredAsset->MarkPackageDirty();
    Package->MarkPackageDirty();
    Package->SetDirtyFlag(true);

    return false;
}

void CodexFinalizeMaterialEdit(UMaterial* Material)
{
    if (!Material)
    {
        return;
    }

    UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
    UMaterialEditingLibrary::RecompileMaterial(Material);
    Material->BuildEditorParameterList();
    Material->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
    FAssetCompilingManager::Get().FinishAllCompilation();
    Material->MarkPackageDirty();
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->MarkPackageDirty();
    }

    FPropertyChangedEvent PropertyChangedEvent(nullptr);
    Material->PostEditChangeProperty(PropertyChangedEvent);
    Material->PostEditChange();
}

bool CodexTryParseMaterialBlendMode(FString Value, EBlendMode& OutBlendMode)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value == TEXT("opaque"))
    {
        OutBlendMode = BLEND_Opaque;
        return true;
    }
    if (Value == TEXT("masked") || Value == TEXT("mask"))
    {
        OutBlendMode = BLEND_Masked;
        return true;
    }
    if (Value == TEXT("translucent") || Value == TEXT("transparency"))
    {
        OutBlendMode = BLEND_Translucent;
        return true;
    }
    if (Value == TEXT("additive") || Value == TEXT("add"))
    {
        OutBlendMode = BLEND_Additive;
        return true;
    }
    return false;
}

bool CodexTryParseMaterialShadingModel(FString Value, EMaterialShadingModel& OutShadingModel)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value.IsEmpty() || Value == TEXT("default-lit") || Value == TEXT("lit"))
    {
        OutShadingModel = MSM_DefaultLit;
        return true;
    }
    if (Value == TEXT("unlit"))
    {
        OutShadingModel = MSM_Unlit;
        return true;
    }
    return false;
}

bool CodexTryParseMaterialFunctionKind(FString Value, FString& OutKind)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value.IsEmpty() || Value == TEXT("default") || Value == TEXT("regular") || Value == TEXT("function"))
    {
        OutKind = TEXT("default");
        return true;
    }
    if (Value == TEXT("layer") || Value == TEXT("material-layer"))
    {
        OutKind = TEXT("material-layer");
        return true;
    }
    if (Value == TEXT("blend") || Value == TEXT("layer-blend") || Value == TEXT("material-layer-blend"))
    {
        OutKind = TEXT("material-layer-blend");
        return true;
    }
    return false;
}

UMaterialExpressionVectorParameter* CodexAddFunctionVectorParameterExpression(UMaterialFunction* Function, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y)
{
    UMaterialExpressionVectorParameter* Expression = Cast<UMaterialExpressionVectorParameter>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionVectorParameter::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->UpdateMaterialExpressionGuid(true, true);
    return Expression;
}

UMaterialExpressionScalarParameter* CodexAddFunctionScalarParameterExpression(UMaterialFunction* Function, const FName ParameterName, const float Value, const int32 X, const int32 Y)
{
    UMaterialExpressionScalarParameter* Expression = Cast<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionScalarParameter::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->UpdateMaterialExpressionGuid(true, true);
    return Expression;
}

UMaterialExpressionFunctionInput* CodexAddFunctionInputExpression(
    UMaterialFunction* Function,
    const FName InputName,
    const EFunctionInputType InputType,
    const FVector4f PreviewValue,
    const int32 SortPriority,
    const EBlendInputRelevance BlendInputRelevance,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionFunctionInput* Expression = Cast<UMaterialExpressionFunctionInput>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionFunctionInput::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->InputName = InputName;
    Expression->InputType = InputType;
    Expression->PreviewValue = PreviewValue;
    Expression->bUsePreviewValueAsDefault = true;
    Expression->SortPriority = SortPriority;
    Expression->BlendInputRelevance = BlendInputRelevance;
    Expression->ConditionallyGenerateId(true);
#if WITH_EDITOR
    Expression->ValidateName();
#endif
    return Expression;
}

UMaterialExpressionFunctionOutput* CodexAddFunctionOutputExpression(
    UMaterialFunction* Function,
    const FName OutputName,
    const int32 SortPriority,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionFunctionOutput* Expression = Cast<UMaterialExpressionFunctionOutput>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionFunctionOutput::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->OutputName = OutputName;
    Expression->SortPriority = SortPriority;
    Expression->ConditionallyGenerateId(true);
#if WITH_EDITOR
    Expression->ValidateName();
#endif
    return Expression;
}

UMaterialExpressionMultiply* CodexAddFunctionMultiplyExpression(UMaterialFunction* Function, const int32 X, const int32 Y)
{
    return Cast<UMaterialExpressionMultiply>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionMultiply::StaticClass(), X, Y));
}

bool CodexSetDeprecatedObjectArrayProperty(
    UObject* Owner,
    const FName PropertyName,
    const TArray<UObject*>& Objects,
    FString& OutFailureReason)
{
    if (!Owner)
    {
        OutFailureReason = FString::Printf(TEXT("Cannot mirror %s because the owning object is invalid"), *PropertyName.ToString());
        return false;
    }

    FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Owner->GetClass(), PropertyName);
    if (!ArrayProperty)
    {
        OutFailureReason = FString::Printf(TEXT("Required reflected array property %s was not found on %s"), *PropertyName.ToString(), *Owner->GetClass()->GetName());
        return false;
    }

    FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(ArrayProperty->Inner);
    if (!ObjectProperty || !ObjectProperty->PropertyClass)
    {
        OutFailureReason = FString::Printf(TEXT("Reflected array property %s is not an object-reference array"), *PropertyName.ToString());
        return false;
    }

    for (UObject* Object : Objects)
    {
        if (Object && !Object->IsA(ObjectProperty->PropertyClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("Cannot mirror %s into %s because %s is not a %s"),
                *Object->GetName(),
                *PropertyName.ToString(),
                *Object->GetClass()->GetName(),
                *ObjectProperty->PropertyClass->GetName());
            return false;
        }
    }

    void* ArrayValue = ArrayProperty->ContainerPtrToValuePtr<void>(Owner);
    FScriptArrayHelper ArrayHelper(ArrayProperty, ArrayValue);
    ArrayHelper.EmptyAndAddValues(Objects.Num());
    for (int32 Index = 0; Index < Objects.Num(); ++Index)
    {
        ObjectProperty->SetObjectPropertyValue(ArrayHelper.GetRawPtr(Index), Objects[Index]);
    }
    Owner->MarkPackageDirty();
    return true;
}

void CodexAssignMaterialFunctionExpressionOwners(UMaterialFunction* Function)
{
    if (!Function)
    {
        return;
    }

    FMaterialExpressionCollection& Collection = Function->GetExpressionCollection();
    for (const TObjectPtr<UMaterialExpression>& Expression : Collection.Expressions)
    {
        if (!Expression)
        {
            continue;
        }

        Expression->Modify();
        Expression->Material = nullptr;
        Expression->Function = Function;
        Expression->ClearFlags(RF_Transient);
        Expression->SetFlags(RF_Transactional);
        Expression->MarkPackageDirty();
    }

    for (const TObjectPtr<UMaterialExpressionComment>& Comment : Collection.EditorComments)
    {
        if (!Comment)
        {
            continue;
        }

        Comment->Modify();
        Comment->Material = nullptr;
        Comment->Function = Function;
        Comment->ClearFlags(RF_Transient);
        Comment->SetFlags(RF_Transactional);
        Comment->MarkPackageDirty();
    }

    if (UMaterialFunctionEditorOnlyData* EditorOnly = Function->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        EditorOnly->MarkPackageDirty();
    }

    Function->MarkPackageDirty();
}

bool CodexMirrorMaterialFunctionGraphForPackageSave(UMaterialFunction* Function, FString& OutFailureReason)
{
    if (!Function)
    {
        OutFailureReason = TEXT("Cannot mirror material function graph because the function is invalid");
        return false;
    }

    CodexAssignMaterialFunctionExpressionOwners(Function);

    TArray<UObject*> Expressions;
    for (const TObjectPtr<UMaterialExpression>& Expression : Function->GetExpressionCollection().Expressions)
    {
        if (Expression)
        {
            Expression->SetFlags(RF_Transactional);
            Expression->MarkPackageDirty();
            Expressions.Add(Expression.Get());
        }
    }

    if (Expressions.Num() == 0)
    {
        OutFailureReason = TEXT("Cannot mirror material function graph because no function expressions were authored");
        return false;
    }

    if (!FindFProperty<FArrayProperty>(Function->GetClass(), TEXT("FunctionExpressions_DEPRECATED")))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Material function graph mirroring skipped: FunctionExpressions_DEPRECATED is not reflected on %s. Fresh reload validation must prove graph persistence."),
            *Function->GetClass()->GetName());
        return true;
    }

    if (!CodexSetDeprecatedObjectArrayProperty(Function, TEXT("FunctionExpressions_DEPRECATED"), Expressions, OutFailureReason))
    {
        return false;
    }

    TArray<UObject*> Comments;
    for (const TObjectPtr<UMaterialExpressionComment>& Comment : Function->GetExpressionCollection().EditorComments)
    {
        if (Comment)
        {
            Comment->SetFlags(RF_Transactional);
            Comment->MarkPackageDirty();
            Comments.Add(Comment.Get());
        }
    }

    if (!FindFProperty<FArrayProperty>(Function->GetClass(), TEXT("FunctionEditorComments_DEPRECATED")))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Material function editor-comment mirroring skipped: FunctionEditorComments_DEPRECATED is not reflected on %s."),
            *Function->GetClass()->GetName());
        return true;
    }

    if (!CodexSetDeprecatedObjectArrayProperty(Function, TEXT("FunctionEditorComments_DEPRECATED"), Comments, OutFailureReason))
    {
        return false;
    }

    return true;
}

bool CodexFinalizeMaterialFunctionEdit(UMaterialFunction* Function, FString& OutFailureReason)
{
    if (!Function)
    {
        OutFailureReason = TEXT("Cannot finalize material function because the function is invalid");
        return false;
    }

    CodexAssignMaterialFunctionExpressionOwners(Function);
    UMaterialEditingLibrary::LayoutMaterialFunctionExpressions(Function);
    UMaterialEditingLibrary::UpdateMaterialFunction(Function, nullptr);
    CodexAssignMaterialFunctionExpressionOwners(Function);
    Function->UpdateInputOutputTypes();
    Function->MarkPackageDirty();
    if (UMaterialFunctionEditorOnlyData* EditorOnly = Function->GetEditorOnlyData())
    {
        EditorOnly->MarkPackageDirty();
    }

    FPropertyChangedEvent PropertyChangedEvent(nullptr);
    Function->PostEditChangeProperty(PropertyChangedEvent);
    CodexAssignMaterialFunctionExpressionOwners(Function);
    return CodexMirrorMaterialFunctionGraphForPackageSave(Function, OutFailureReason);
}

bool CodexBuildDefaultMaterialFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor Tint,
    const double Scale,
    FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionFunctionInput* InputColor = CodexAddFunctionInputExpression(
        Function,
        TEXT("InputColor"),
        FunctionInput_Vector3,
        FVector4f(1.0f, 1.0f, 1.0f, 1.0f),
        0,
        EBlendInputRelevance::General,
        -760,
        -120);
    UMaterialExpressionVectorParameter* TintExpression = CodexAddFunctionVectorParameterExpression(Function, TEXT("Tint"), Tint, -760, 80);
    UMaterialExpressionScalarParameter* ScaleExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("Scale"), static_cast<float>(Scale), -760, 280);
    UMaterialExpressionMultiply* TintMultiply = CodexAddFunctionMultiplyExpression(Function, -380, -80);
    UMaterialExpressionMultiply* ScaleMultiply = CodexAddFunctionMultiplyExpression(Function, -120, 40);
    UMaterialExpressionFunctionOutput* OutputColor = CodexAddFunctionOutputExpression(Function, TEXT("OutColor"), 0, 180, 40);
    if (!InputColor || !TintExpression || !ScaleExpression || !TintMultiply || !ScaleMultiply || !OutputColor)
    {
        OutFailureReason = TEXT("Failed to create material function expressions for default function graph");
        return false;
    }

    InputColor->ConnectExpression(&TintMultiply->A, 0);
    TintExpression->ConnectExpression(&TintMultiply->B, 0);
    TintMultiply->ConnectExpression(&ScaleMultiply->A, 0);
    ScaleExpression->ConnectExpression(&ScaleMultiply->B, 0);
    ScaleMultiply->ConnectExpression(&OutputColor->A, 0);
    return true;
}

bool CodexBuildMaterialLayerFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor BaseColor,
    const double Roughness,
    const double Metallic,
    FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionVectorParameter* BaseColorExpression = CodexAddFunctionVectorParameterExpression(Function, TEXT("LayerBaseColor"), BaseColor, -760, -160);
    UMaterialExpressionScalarParameter* RoughnessExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("LayerRoughness"), static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)), -760, 40);
    UMaterialExpressionScalarParameter* MetallicExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("LayerMetallic"), static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0)), -760, 240);
    UMaterialExpressionMakeMaterialAttributes* MakeAttributes = Cast<UMaterialExpressionMakeMaterialAttributes>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionMakeMaterialAttributes::StaticClass(), -320, 40));
    UMaterialExpressionFunctionOutput* OutputAttributes = CodexAddFunctionOutputExpression(Function, TEXT("MaterialAttributes"), 0, 120, 40);
    if (!BaseColorExpression || !RoughnessExpression || !MetallicExpression || !MakeAttributes || !OutputAttributes)
    {
        OutFailureReason = TEXT("Failed to create material layer function expressions");
        return false;
    }

    BaseColorExpression->ConnectExpression(&MakeAttributes->BaseColor, 0);
    RoughnessExpression->ConnectExpression(&MakeAttributes->Roughness, 0);
    MetallicExpression->ConnectExpression(&MakeAttributes->Metallic, 0);
    MakeAttributes->ConnectExpression(&OutputAttributes->A, 0);
    return true;
}

bool CodexBuildMaterialLayerBlendFunctionGraph(UMaterialFunction* Function, const double Alpha, FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionFunctionInput* BottomLayer = CodexAddFunctionInputExpression(
        Function,
        TEXT("Bottom Layer"),
        FunctionInput_MaterialAttributes,
        FVector4f(0.0f, 0.0f, 0.0f, 0.0f),
        0,
        EBlendInputRelevance::Bottom,
        -760,
        -120);
    UMaterialExpressionFunctionInput* TopLayer = CodexAddFunctionInputExpression(
        Function,
        TEXT("Top Layer"),
        FunctionInput_MaterialAttributes,
        FVector4f(0.0f, 0.0f, 0.0f, 0.0f),
        1,
        EBlendInputRelevance::Top,
        -760,
        80);
    UMaterialExpressionScalarParameter* AlphaExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("BlendAlpha"), static_cast<float>(FMath::Clamp(Alpha, 0.0, 1.0)), -760, 280);
    UMaterialExpressionBlendMaterialAttributes* BlendAttributes = Cast<UMaterialExpressionBlendMaterialAttributes>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionBlendMaterialAttributes::StaticClass(), -300, 40));
    UMaterialExpressionFunctionOutput* OutputAttributes = CodexAddFunctionOutputExpression(Function, TEXT("MaterialAttributes"), 0, 140, 40);
    if (!BottomLayer || !TopLayer || !AlphaExpression || !BlendAttributes || !OutputAttributes)
    {
        OutFailureReason = TEXT("Failed to create material layer blend function expressions");
        return false;
    }

    BottomLayer->ConnectExpression(&BlendAttributes->A, 0);
    TopLayer->ConnectExpression(&BlendAttributes->B, 0);
    AlphaExpression->ConnectExpression(&BlendAttributes->Alpha, 0);
    BlendAttributes->ConnectExpression(&OutputAttributes->A, 0);
    return true;
}

UMaterialFunction* CodexAuthorMaterialFunctionAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString KindText = TEXT("default");
    Operation->TryGetStringField(TEXT("function_kind"), KindText);
    FString FunctionKind;
    if (!CodexTryParseMaterialFunctionKind(KindText, FunctionKind))
    {
        OutFailureReason = FString::Printf(TEXT("Unsupported material function kind: %s"), *KindText);
        return nullptr;
    }

    FLinearColor Tint = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
    if (Operation->HasField(TEXT("tint")) && !CodexTryReadLinearColorField(Operation, TEXT("tint"), Tint, OutFailureReason))
    {
        return nullptr;
    }
    FLinearColor LayerBaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !CodexTryReadLinearColorField(Operation, TEXT("base_color"), LayerBaseColor, OutFailureReason))
    {
        return nullptr;
    }
    double Scale = 1.0;
    Operation->TryGetNumberField(TEXT("scale"), Scale);
    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    double Alpha = 0.5;
    Operation->TryGetNumberField(TEXT("alpha"), Alpha);

    UClass* FunctionClass = UMaterialFunction::StaticClass();
    UFactory* Factory = NewObject<UMaterialFunctionFactoryNew>();
    if (FunctionKind == TEXT("material-layer"))
    {
        FunctionClass = UMaterialFunctionMaterialLayer::StaticClass();
        Factory = NewObject<UMaterialFunctionMaterialLayerFactory>();
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        FunctionClass = UMaterialFunctionMaterialLayerBlend::StaticClass();
        Factory = NewObject<UMaterialFunctionMaterialLayerBlendFactory>();
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, FunctionClass, Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UMaterialFunction* Function = Cast<UMaterialFunction>(ExistingObject);
    const bool bCreated = Function == nullptr;
    if (Function == nullptr)
    {
        FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
        UObject* CreatedAsset = AssetToolsModule.Get().CreateAsset(
            AssetName,
            FPackageName::GetLongPackagePath(PackageName),
            FunctionClass,
            Factory);
        Function = Cast<UMaterialFunction>(CreatedAsset);
        if (!Function)
        {
            Function = Cast<UMaterialFunction>(Factory->FactoryCreateNew(
                FunctionClass,
                Package,
                FName(*AssetName),
                RF_Public | RF_Standalone | RF_Transactional,
                nullptr,
                GWarn));
        }
    }

    if (!IsValid(Function))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create material function: %s"), *AssetPathText);
        return nullptr;
    }

    Function->Modify();
    Function->PreEditChange(nullptr);
    Function->Description = TEXT("Codex-authored material function smoke asset");
    Function->UserExposedCaption = AssetName;
    Function->bExposeToLibrary = true;
    if (FunctionKind == TEXT("material-layer"))
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::MaterialLayer);
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::MaterialLayerBlend);
    }
    else
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::Default);
    }

    bool bGraphBuilt = false;
    if (FunctionKind == TEXT("material-layer"))
    {
        bGraphBuilt = CodexBuildMaterialLayerFunctionGraph(Function, LayerBaseColor, Roughness, Metallic, OutFailureReason);
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        bGraphBuilt = CodexBuildMaterialLayerBlendFunctionGraph(Function, Alpha, OutFailureReason);
    }
    else
    {
        bGraphBuilt = CodexBuildDefaultMaterialFunctionGraph(Function, Tint, Scale, OutFailureReason);
    }
    if (!bGraphBuilt)
    {
        return nullptr;
    }

    if (!CodexFinalizeMaterialFunctionEdit(Function, OutFailureReason))
    {
        return nullptr;
    }
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Function);
    }
    return Function;
}

UMaterial* CodexAuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FLinearColor BaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !CodexTryReadLinearColorField(Operation, TEXT("base_color"), BaseColor, OutFailureReason))
    {
        return nullptr;
    }

    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
