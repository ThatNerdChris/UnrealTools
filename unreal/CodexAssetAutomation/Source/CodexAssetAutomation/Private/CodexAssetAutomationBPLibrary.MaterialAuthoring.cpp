#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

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

FString CodexNormalizeMaterialGraphToken(FString Value)
{
    Value = Value.TrimStartAndEnd().ToLower();
    FString Result;
    for (const TCHAR Character : Value)
    {
        if (FChar::IsAlnum(Character))
        {
            Result.AppendChar(Character);
        }
    }
    return Result;
}

bool CodexIsMaterialAttributeLayersNodeType(const FString& Type)
{
    const FString Normalized = CodexNormalizeMaterialGraphToken(Type);
    return Normalized == TEXT("materialattributelayers")
        || Normalized == TEXT("materialexpressionmaterialattributelayers")
        || Normalized == TEXT("layerstack")
        || Normalized == TEXT("materiallayerstack");
}

bool CodexTryReadGraphStringArray(
    const TSharedPtr<FJsonObject>& Node,
    const TSharedPtr<FJsonObject>* Properties,
    const TArray<FString>& FieldNames,
    TArray<FString>& OutValues,
    FString& OutFailureReason)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    FString MatchedField;
    auto TryReadFromSource = [&](const TSharedPtr<FJsonObject>& Source) -> bool
    {
        if (!Source.IsValid())
        {
            return false;
        }
        for (const FString& FieldName : FieldNames)
        {
            if (Source->TryGetArrayField(FieldName, Values) && Values != nullptr)
            {
                MatchedField = FieldName;
                return true;
            }
        }
        return false;
    };
    if (Properties != nullptr && Properties->IsValid())
    {
        TryReadFromSource(*Properties);
    }
    if (Values == nullptr)
    {
        TryReadFromSource(Node);
    }
    if (Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Material graph layer-stack node is missing array field %s"), *FString::Join(FieldNames, TEXT("/")));
        return false;
    }

    OutValues.Reset();
    for (int32 Index = 0; Index < Values->Num(); ++Index)
    {
        const TSharedPtr<FJsonValue>& Value = (*Values)[Index];
        if (!Value.IsValid() || Value->Type != EJson::String)
        {
            OutFailureReason = FString::Printf(TEXT("Material graph layer-stack field %s[%d] must be a string asset path"), *MatchedField, Index);
            return false;
        }
        OutValues.Add(Value->AsString());
    }
    return true;
}

UMaterialFunctionInterface* CodexLoadMaterialGraphFunction(
    const FString& FunctionPath,
    const EMaterialFunctionUsage ExpectedUsage,
    const FString& Label,
    FString& OutFailureReason)
{
    if (!FPackageName::IsValidLongPackageName(CodexNormalizePackageName(FunctionPath)))
    {
        OutFailureReason = FString::Printf(TEXT("%s must be a valid /Game/... material function path: %s"), *Label, *FunctionPath);
        return nullptr;
    }

    const FString ObjectPath = FunctionPath.Contains(TEXT("."))
        ? FunctionPath
        : CodexPackageNameToObjectPath(CodexNormalizePackageName(FunctionPath));
    UMaterialFunctionInterface* Function = LoadObject<UMaterialFunctionInterface>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
    if (!IsValid(Function))
    {
        OutFailureReason = FString::Printf(TEXT("%s could not be loaded: %s"), *Label, *FunctionPath);
        return nullptr;
    }
    if (Function->GetMaterialFunctionUsage() != ExpectedUsage)
    {
        OutFailureReason = FString::Printf(
            TEXT("%s has invalid usage %s: %s"),
            *Label,
            *EnumToString(Function->GetMaterialFunctionUsage()),
            *FunctionPath);
        return nullptr;
    }
    return Function;
}

bool CodexTryReadMaterialLayerStackGraph(
    const TSharedPtr<FJsonObject>& Graph,
    FString& OutNodeId,
    TArray<FString>& OutLayerPaths,
    TArray<FString>& OutBlendPaths,
    FString& OutFailureReason)
{
    if (!Graph.IsValid())
    {
        OutFailureReason = TEXT("Material graph payload is missing.");
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* Nodes = nullptr;
    if (!Graph->TryGetArrayField(TEXT("nodes"), Nodes) || Nodes == nullptr)
    {
        OutFailureReason = TEXT("Material graph requires nodes for layer-stack authoring.");
        return false;
    }

    TSharedPtr<FJsonObject> StackNode;
    for (const TSharedPtr<FJsonValue>& NodeValue : *Nodes)
    {
        if (!NodeValue.IsValid() || NodeValue->Type != EJson::Object)
        {
            continue;
        }
        TSharedPtr<FJsonObject> Node = NodeValue->AsObject();
        FString Type;
        Node->TryGetStringField(TEXT("type"), Type);
        if (!CodexIsMaterialAttributeLayersNodeType(Type))
        {
            continue;
        }
        if (StackNode.IsValid())
        {
            OutFailureReason = TEXT("Material graph layer-stack authoring supports one MaterialAttributeLayers node per material.");
            return false;
        }
        StackNode = Node;
    }

    if (!StackNode.IsValid())
    {
        OutFailureReason = TEXT("Material graph does not contain a MaterialAttributeLayers layer-stack node.");
        return false;
    }

    if (!StackNode->TryGetStringField(TEXT("id"), OutNodeId) || OutNodeId.TrimStartAndEnd().IsEmpty())
    {
        OutFailureReason = TEXT("Material graph layer-stack node requires an id.");
        return false;
    }

    const TSharedPtr<FJsonObject>* Properties = nullptr;
    StackNode->TryGetObjectField(TEXT("properties"), Properties);
    if (!CodexTryReadGraphStringArray(StackNode, Properties, {TEXT("layers"), TEXT("layer_functions")}, OutLayerPaths, OutFailureReason))
    {
        return false;
    }
    if (!CodexTryReadGraphStringArray(StackNode, Properties, {TEXT("blends"), TEXT("blend_functions")}, OutBlendPaths, OutFailureReason))
    {
        return false;
    }
    if (OutLayerPaths.Num() < 2)
    {
        OutFailureReason = TEXT("Material graph layer-stack node requires at least two layer functions.");
        return false;
    }
    if (OutBlendPaths.Num() != OutLayerPaths.Num() - 1)
    {
        OutFailureReason = FString::Printf(
            TEXT("Material graph layer-stack requires exactly layers - 1 blend functions; layers=%d blends=%d"),
            OutLayerPaths.Num(),
            OutBlendPaths.Num());
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* Connections = nullptr;
    if ((!Graph->TryGetArrayField(TEXT("connections"), Connections) || Connections == nullptr)
        && (!Graph->TryGetArrayField(TEXT("edges"), Connections) || Connections == nullptr))
    {
        OutFailureReason = TEXT("Material graph layer-stack node must connect to root MaterialAttributes.");
        return false;
    }

    bool bRootMaterialAttributesConnected = false;
    for (const TSharedPtr<FJsonValue>& EdgeValue : *Connections)
    {
        if (!EdgeValue.IsValid() || EdgeValue->Type != EJson::Object)
        {
            continue;
        }
        const TSharedPtr<FJsonObject> Edge = EdgeValue->AsObject();
        FString From;
        FString To;
        FString Input;
        Edge->TryGetStringField(TEXT("from"), From);
        Edge->TryGetStringField(TEXT("to"), To);
        Edge->TryGetStringField(TEXT("input"), Input);
        if (From.Equals(OutNodeId, ESearchCase::IgnoreCase)
            && To.Equals(TEXT("root"), ESearchCase::IgnoreCase)
            && CodexNormalizeMaterialGraphToken(Input) == TEXT("materialattributes"))
        {
            bRootMaterialAttributesConnected = true;
            break;
        }
    }
    if (!bRootMaterialAttributesConnected)
    {
        OutFailureReason = FString::Printf(TEXT("Material graph layer-stack node '%s' must connect to root MaterialAttributes."), *OutNodeId);
        return false;
    }

    return true;
}

UMaterial* CodexAuthorMaterialLayerStackGraphAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    const TSharedPtr<FJsonObject>* Graph = nullptr;
    if (!Operation->TryGetObjectField(TEXT("graph"), Graph) || Graph == nullptr || !Graph->IsValid())
    {
        OutFailureReason = TEXT("create_material graph must be an object.");
        return nullptr;
    }

    FString StackNodeId;
    TArray<FString> LayerPaths;
    TArray<FString> BlendPaths;
    if (!CodexTryReadMaterialLayerStackGraph(*Graph, StackNodeId, LayerPaths, BlendPaths, OutFailureReason))
    {
        return nullptr;
    }

    TArray<UMaterialFunctionInterface*> LayerFunctions;
    for (const FString& LayerPath : LayerPaths)
    {
        UMaterialFunctionInterface* Function = CodexLoadMaterialGraphFunction(
            LayerPath,
            EMaterialFunctionUsage::MaterialLayer,
            TEXT("layer function"),
            OutFailureReason);
        if (!Function)
        {
            return nullptr;
        }
        LayerFunctions.Add(Function);
    }

    TArray<UMaterialFunctionInterface*> BlendFunctions;
    for (const FString& BlendPath : BlendPaths)
    {
        UMaterialFunctionInterface* Function = CodexLoadMaterialGraphFunction(
            BlendPath,
            EMaterialFunctionUsage::MaterialLayerBlend,
            TEXT("blend function"),
            OutFailureReason);
        if (!Function)
        {
            return nullptr;
        }
        BlendFunctions.Add(Function);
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
    Material->BlendMode = BLEND_Opaque;
    Material->SetShadingModel(MSM_DefaultLit);
    Material->bUseMaterialAttributes = true;
    CodexResetAuthoredMaterialGraph(Material);

    UMaterialExpressionMaterialAttributeLayers* LayersExpression = Cast<UMaterialExpressionMaterialAttributeLayers>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMaterialAttributeLayers::StaticClass(), -240, 0));
    if (!LayersExpression)
    {
        OutFailureReason = TEXT("Failed to create MaterialExpressionMaterialAttributeLayers.");
        return nullptr;
    }

    LayersExpression->DefaultLayers.Empty();
    LayersExpression->DefaultLayers.AddDefaultBackgroundLayer();
    LayersExpression->DefaultLayers.Layers[0] = LayerFunctions[0];
    LayersExpression->DefaultLayers.EditorOnly.LayerNames[0] = FText::FromString(FPaths::GetBaseFilename(LayerPaths[0]));
    for (int32 LayerIndex = 1; LayerIndex < LayerFunctions.Num(); ++LayerIndex)
    {
        const int32 AddedIndex = LayersExpression->DefaultLayers.AppendBlendedLayer();
        if (AddedIndex != LayerIndex)
        {
            OutFailureReason = FString::Printf(TEXT("Material layer stack helper returned unexpected layer index %d for requested index %d."), AddedIndex, LayerIndex);
            return nullptr;
        }
        LayersExpression->DefaultLayers.Layers[LayerIndex] = LayerFunctions[LayerIndex];
        LayersExpression->DefaultLayers.Blends[LayerIndex - 1] = BlendFunctions[LayerIndex - 1];
        LayersExpression->DefaultLayers.EditorOnly.LayerNames[LayerIndex] = FText::FromString(FPaths::GetBaseFilename(LayerPaths[LayerIndex]));
    }

    const FMaterialLayersFunctions& Stack = LayersExpression->DefaultLayers;
    if (Stack.Layers.Num() < 2
        || Stack.Blends.Num() != Stack.Layers.Num() - 1
        || Stack.EditorOnly.LayerStates.Num() != Stack.Layers.Num()
        || Stack.EditorOnly.LayerNames.Num() != Stack.Layers.Num()
        || Stack.EditorOnly.LayerGuids.Num() != Stack.Layers.Num()
        || Stack.EditorOnly.LayerLinkStates.Num() != Stack.Layers.Num())
    {
        OutFailureReason = FString::Printf(
            TEXT("Material layer stack invariant mismatch before save: layers=%d blends=%d states=%d names=%d guids=%d links=%d"),
            Stack.Layers.Num(),
            Stack.Blends.Num(),
            Stack.EditorOnly.LayerStates.Num(),
            Stack.EditorOnly.LayerNames.Num(),
            Stack.EditorOnly.LayerGuids.Num(),
            Stack.EditorOnly.LayerLinkStates.Num());
        return nullptr;
    }

    if (!LayersExpression->ValidateLayerConfiguration(nullptr, true))
    {
        OutFailureReason = TEXT("Material layer stack failed engine ValidateLayerConfiguration before save.");
        return nullptr;
    }
    LayersExpression->RebuildLayerGraph(true);
    if (!LayersExpression->bIsLayerGraphBuilt)
    {
        OutFailureReason = TEXT("Material layer stack failed to rebuild engine layer graph before save.");
        return nullptr;
    }

    CodexConnectMaterialProperty(Material, MP_MaterialAttributes, LayersExpression);
    CodexFinalizeMaterialEdit(Material);
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Material);
    }
    return Material;
}

UMaterial* CodexAuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    if (Operation->HasField(TEXT("graph")))
    {
        return CodexAuthorMaterialLayerStackGraphAsset(Operation, OutFailureReason);
    }

    FLinearColor BaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !CodexTryReadLinearColorField(Operation, TEXT("base_color"), BaseColor, OutFailureReason))
    {
        return nullptr;
    }

    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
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

} // namespace CodexAssetAutomation::BPLibraryPrivate
