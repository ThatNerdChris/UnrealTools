#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

bool IsImageImportExtension(const FString& SourceFile)
{
    const FString Extension = FPaths::GetExtension(SourceFile).ToLower();
    return Extension == TEXT("png")
        || Extension == TEXT("jpg")
        || Extension == TEXT("jpeg")
        || Extension == TEXT("bmp")
        || Extension == TEXT("exr")
        || Extension == TEXT("hdr")
        || Extension == TEXT("tga");
}

FString NormalizeImportKind(FString ImportKind)
{
    ImportKind.TrimStartAndEndInline();
    ImportKind = ImportKind.ToLower();
    ImportKind.ReplaceInline(TEXT("-"), TEXT("_"));
    return ImportKind.IsEmpty() ? TEXT("auto") : ImportKind;
}

void AppendImportedAssetRecord(UObject* ImportedAsset, TArray<UPackage*>& PackagesToSave, TArray<TSharedPtr<FJsonValue>>& ImportedAssetObjects)
{
    if (!IsValid(ImportedAsset))
    {
        return;
    }

    UPackage* ImportedPackage = ImportedAsset->GetOutermost();
    if (ImportedPackage != nullptr)
    {
        PackagesToSave.AddUnique(ImportedPackage);
    }

    TSharedRef<FJsonObject> AssetObject = MakeShared<FJsonObject>();
    AssetObject->SetStringField(TEXT("object_path"), ImportedAsset->GetPathName());
    AssetObject->SetStringField(TEXT("package"), ImportedPackage != nullptr ? ImportedPackage->GetName() : FString());
    AssetObject->SetStringField(TEXT("asset_class"), ImportedAsset->GetClass() ? ImportedAsset->GetClass()->GetName() : FString());
    AssetObject->SetStringField(TEXT("domain"), DomainForAsset(ImportedAsset));
    AppendAssetImportDataFields(AssetObject, ImportedAsset);
    if (ImportedPackage != nullptr)
    {
        AssetObject->SetStringField(TEXT("package_file"), FPackageName::LongPackageNameToFilename(ImportedPackage->GetName(), FPackageName::GetAssetPackageExtension()));
    }
    ImportedAssetObjects.Add(JsonObjectValue(AssetObject));
}

bool ResolveAuthorAssetPath(const FString& InputAssetPath, FString& OutPackageName, FString& OutAssetName, FString& OutFailureReason)
{
    FString AssetPath = InputAssetPath;
    AssetPath.TrimStartAndEndInline();
    if (!AssetPath.StartsWith(TEXT("/Game/")))
    {
        OutFailureReason = TEXT("Authored asset path must start with /Game/");
        return false;
    }

    OutPackageName = NormalizePackageName(AssetPath);
    FText PackageNameReason;
    if (!FPackageName::IsValidLongPackageName(OutPackageName, false, &PackageNameReason))
    {
        OutFailureReason = FString::Printf(TEXT("Invalid authored package name: %s"), *PackageNameReason.ToString());
        return false;
    }

    OutAssetName = FPackageName::GetLongPackageAssetName(OutPackageName);
    if (OutAssetName.IsEmpty() || ObjectTools::SanitizeObjectName(OutAssetName) != OutAssetName)
    {
        OutFailureReason = FString::Printf(TEXT("Invalid authored asset name: %s"), *OutAssetName);
        return false;
    }
    return true;
}

bool PrepareAuthorPackage(
    const FString& AssetPath,
    const bool bReplaceExisting,
    const UClass* ExpectedClass,
    UPackage*& OutPackage,
    UObject*& OutExistingObject,
    FString& OutPackageName,
    FString& OutAssetName,
    FString& OutFailureReason)
{
    OutPackage = nullptr;
    OutExistingObject = nullptr;
    if (!ResolveAuthorAssetPath(AssetPath, OutPackageName, OutAssetName, OutFailureReason))
    {
        return false;
    }

    FString ExistingPackageFile;
    const bool bPackageExists = FPackageName::DoesPackageExist(OutPackageName, &ExistingPackageFile);
    if (bPackageExists && !bReplaceExisting)
    {
        OutFailureReason = FString::Printf(TEXT("Destination package already exists: %s"), *OutPackageName);
        return false;
    }

    if (bPackageExists && bReplaceExisting && FindPackage(nullptr, *OutPackageName) == nullptr)
    {
        if (!IFileManager::Get().Delete(*ExistingPackageFile, false, true, true))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to delete existing package before replacement: %s"), *ExistingPackageFile);
            return false;
        }
        OutPackage = CreatePackage(*OutPackageName);
    }
    else
    {
        OutPackage = bPackageExists ? LoadPackage(nullptr, *OutPackageName, LOAD_EditorOnly) : CreatePackage(*OutPackageName);
    }
    if (OutPackage == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create or load package: %s"), *OutPackageName);
        return false;
    }
    OutPackage->FullyLoad();

    OutExistingObject = StaticFindObject(UObject::StaticClass(), OutPackage, *OutAssetName);
    if (OutExistingObject != nullptr)
    {
        if (!bReplaceExisting)
        {
            OutFailureReason = FString::Printf(TEXT("Destination object already exists: %s.%s"), *OutPackageName, *OutAssetName);
            return false;
        }
        if (!OutExistingObject->IsA(ExpectedClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("Destination object exists but is %s, not %s"),
                OutExistingObject->GetClass() ? *OutExistingObject->GetClass()->GetName() : TEXT("unknown"),
                ExpectedClass ? *ExpectedClass->GetName() : TEXT("expected class")
            );
            return false;
        }
    }

    return true;
}

bool MoveExistingObjectAsideForReplacement(UObject* ExistingObject, const FString& AssetName, FString& OutFailureReason)
{
    if (!IsValid(ExistingObject))
    {
        return true;
    }

    ExistingObject->ClearFlags(RF_Public | RF_Standalone);
    const FName ReplacementName = MakeUniqueObjectName(
        GetTransientPackage(),
        ExistingObject->GetClass(),
        FName(*(AssetName + TEXT("_Replaced")))
    );
    if (!ExistingObject->Rename(*ReplacementName.ToString(), GetTransientPackage(), REN_DontCreateRedirectors | REN_ForceNoResetLoaders | REN_NonTransactional))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to move existing object aside before replacement: %s"), *ExistingObject->GetPathName());
        return false;
    }
    return true;
}

bool TryReadLinearColorArray(const TArray<TSharedPtr<FJsonValue>>& Values, FLinearColor& OutColor, FString& OutFailureReason)
{
    if (Values.Num() < 3 || Values.Num() > 4)
    {
        OutFailureReason = TEXT("Expected color array with 3 or 4 numbers");
        return false;
    }

    double Components[4] = {0.0, 0.0, 0.0, 1.0};
    for (int32 Index = 0; Index < Values.Num(); ++Index)
    {
        if (!Values[Index].IsValid() || Values[Index]->Type != EJson::Number)
        {
            OutFailureReason = TEXT("Color array contains a non-numeric value");
            return false;
        }
        Components[Index] = Values[Index]->AsNumber();
    }

    OutColor = FLinearColor(
        static_cast<float>(FMath::Clamp(Components[0], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[1], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[2], 0.0, 1.0)),
        static_cast<float>(FMath::Clamp(Components[3], 0.0, 1.0))
    );
    return true;
}

bool TryReadLinearColorValue(const TSharedPtr<FJsonValue>& Value, FLinearColor& OutColor, FString& OutFailureReason)
{
    if (!Value.IsValid() || Value->Type != EJson::Array)
    {
        OutFailureReason = TEXT("Expected color array [r,g,b,a]");
        return false;
    }
    return TryReadLinearColorArray(Value->AsArray(), OutColor, OutFailureReason);
}

bool TryReadLinearColorField(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutColor, FString& OutFailureReason)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values) || Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Missing color field: %s"), *FieldName);
        return false;
    }
    return TryReadLinearColorArray(*Values, OutColor, OutFailureReason);
}

UMaterial* DuplicateBasicShapeMaterialTemplate(UPackage* Package, const FString& AssetName, FString& OutFailureReason)
{
    if (!Package)
    {
        OutFailureReason = TEXT("Cannot duplicate material template without a destination package");
        return nullptr;
    }

    UMaterial* TemplateMaterial = LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!IsValid(TemplateMaterial))
    {
        OutFailureReason = TEXT("Failed to load engine material template: /Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
        return nullptr;
    }

    FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
    IAssetTools& AssetTools = AssetToolsModule.Get();
    const FString PackagePath = FPackageName::GetLongPackagePath(Package->GetName());
    UMaterial* Material = Cast<UMaterial>(AssetTools.DuplicateAsset(AssetName, PackagePath, TemplateMaterial));
    if (!IsValid(Material))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to duplicate material template into %s"), *AssetName);
        return nullptr;
    }
    return Material;
}

UMaterialExpressionVectorParameter* AddVectorParameterExpression(UMaterial* Material, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y)
{
    UMaterialExpressionVectorParameter* Expression = Cast<UMaterialExpressionVectorParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), X, Y)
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
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

UMaterialExpressionScalarParameter* AddScalarParameterExpression(UMaterial* Material, const FName ParameterName, const float Value, const int32 X, const int32 Y)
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
    Material->BuildEditorParameterList();
    Expression->MarkPackageDirty();
    return Expression;
}

void ConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression)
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
        Expression->ConnectExpression(&EditorOnly->BaseColor, 0);
        break;
    case MP_Roughness:
        Expression->ConnectExpression(&EditorOnly->Roughness, 0);
        break;
    case MP_Metallic:
        Expression->ConnectExpression(&EditorOnly->Metallic, 0);
        break;
    case MP_Specular:
        Expression->ConnectExpression(&EditorOnly->Specular, 0);
        break;
    case MP_EmissiveColor:
        Expression->ConnectExpression(&EditorOnly->EmissiveColor, 0);
        break;
    case MP_Normal:
        Expression->ConnectExpression(&EditorOnly->Normal, 0);
        break;
    case MP_Opacity:
        Expression->ConnectExpression(&EditorOnly->Opacity, 0);
        break;
    case MP_OpacityMask:
        Expression->ConnectExpression(&EditorOnly->OpacityMask, 0);
        break;
    default:
        if (FExpressionInput* Input = Material->GetExpressionInputForProperty(Property))
        {
            Expression->ConnectExpression(Input, 0);
        }
        break;
    }
    EditorOnly->MarkPackageDirty();
}

void ClearExpressionInput(FExpressionInput& Input)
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

void ClearMaterialInput(FColorMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FLinearColor::Black;
}

void ClearMaterialInput(FScalarMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = 0.0f;
}

void ClearMaterialInput(FVectorMaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector3f::ZeroVector;
}

void ClearMaterialInput(FVector2MaterialInput& Input)
{
    ClearExpressionInput(Input);
    Input.UseConstant = 0;
    Input.Constant = FVector2f::ZeroVector;
}

void ClearMaterialInput(FShadingModelMaterialInput& Input)
{
    ClearExpressionInput(Input);
}

void ClearMaterialInput(FSubstrateMaterialInput& Input)
{
    ClearExpressionInput(Input);
}

void ClearMaterialInput(FMaterialAttributesInput& Input)
{
    ClearExpressionInput(Input);
    Input.PropertyConnectedMask = 0;
}

void ClearMaterialRootInputs(UMaterialEditorOnlyData* EditorOnly)
{
    if (!EditorOnly)
    {
        return;
    }

    ClearMaterialInput(EditorOnly->BaseColor);
    ClearMaterialInput(EditorOnly->Metallic);
    ClearMaterialInput(EditorOnly->Specular);
    ClearMaterialInput(EditorOnly->Roughness);
    ClearMaterialInput(EditorOnly->Anisotropy);
    ClearMaterialInput(EditorOnly->Normal);
    ClearMaterialInput(EditorOnly->Tangent);
    ClearMaterialInput(EditorOnly->EmissiveColor);
    ClearMaterialInput(EditorOnly->Opacity);
    ClearMaterialInput(EditorOnly->OpacityMask);
    ClearMaterialInput(EditorOnly->WorldPositionOffset);
    ClearMaterialInput(EditorOnly->Displacement);
    ClearMaterialInput(EditorOnly->SubsurfaceColor);
    ClearMaterialInput(EditorOnly->ClearCoat);
    ClearMaterialInput(EditorOnly->ClearCoatRoughness);
    ClearMaterialInput(EditorOnly->AmbientOcclusion);
    ClearMaterialInput(EditorOnly->Refraction);
    ClearMaterialInput(EditorOnly->MaterialAttributes);
    ClearMaterialInput(EditorOnly->PixelDepthOffset);
    ClearMaterialInput(EditorOnly->ShadingModelFromMaterialExpression);
    ClearMaterialInput(EditorOnly->SurfaceThickness);
    ClearMaterialInput(EditorOnly->FrontMaterial);

    for (FVector2MaterialInput& CustomizedUv : EditorOnly->CustomizedUVs)
    {
        ClearMaterialInput(CustomizedUv);
    }
}

void ResetAuthoredMaterialGraph(UMaterial* Material)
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
        ClearMaterialRootInputs(EditorOnly);
        EditorOnly->MarkPackageDirty();
    }
}

UMaterial* AuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FLinearColor BaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !TryReadLinearColorField(Operation, TEXT("base_color"), BaseColor, OutFailureReason))
    {
        return nullptr;
    }

    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    bool bUsedWithSkeletalMesh = false;
    Operation->TryGetBoolField(TEXT("used_with_skeletal_mesh"), bUsedWithSkeletalMesh);

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UMaterial::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!MoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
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
        Material = Cast<UMaterial>(MaterialFactory->FactoryCreateNew(
            UMaterial::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(Material))
    {
        if (OutFailureReason.IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create material: %s"), *AssetPath);
        }
        return nullptr;
    }

    Material->Modify();
    Material->MaterialDomain = MD_Surface;
    Material->BlendMode = BLEND_Opaque;
    Material->SetShadingModel(MSM_DefaultLit);
    if (bUsedWithSkeletalMesh)
    {
        Material->bUsedWithSkeletalMesh = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_SkeletalMesh);
    }
    ResetAuthoredMaterialGraph(Material);

    UMaterialExpressionVectorParameter* BaseColorExpression = AddVectorParameterExpression(Material, TEXT("BaseColor"), BaseColor, -400, -120);
    UMaterialExpressionScalarParameter* RoughnessExpression = AddScalarParameterExpression(
        Material,
        TEXT("Roughness"),
        static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)),
        -400,
        80);
    if (!BaseColorExpression || !RoughnessExpression)
    {
        OutFailureReason = TEXT("Failed to create BaseColor/Roughness parameter expressions for authored material");
        return nullptr;
    }

    ConnectMaterialProperty(Material, MP_BaseColor, BaseColorExpression);
    ConnectMaterialProperty(Material, MP_Roughness, RoughnessExpression);
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        ClearMaterialInput(EditorOnly->Metallic);
        EditorOnly->Metallic.UseConstant = 1;
        EditorOnly->Metallic.Constant = static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0));
        EditorOnly->MarkPackageDirty();
    }

    Material->BuildEditorParameterList();
    Material->PostEditChange();
    Material->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Material);
    }
    return Material;
}

UMaterialInstanceConstant* AuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);
    FString ParentPath;
    Operation->TryGetStringField(TEXT("parent"), ParentPath);
    if (ParentPath.IsEmpty())
    {
        OutFailureReason = TEXT("Material instance operation requires parent");
        return nullptr;
    }

    FAssetData ParentAssetData;
    UMaterialInterface* ParentMaterial = Cast<UMaterialInterface>(LoadAssetFromPath(AssetRegistry, ParentPath, ParentAssetData));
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
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UMaterialInstanceConstant::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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
        OutFailureReason = FString::Printf(TEXT("Failed to create material instance: %s"), *AssetPath);
        return nullptr;
    }

    Instance->Modify();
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
            if (!TryReadLinearColorValue(Pair.Value, Value, OutFailureReason))
            {
                OutFailureReason = FString::Printf(TEXT("Vector material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Value);
        }
    }

    Instance->PostEditChange();
    Instance->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Instance);
    }
    return Instance;
}

} // namespace CodexAssetAutomation::CommandletPrivate
