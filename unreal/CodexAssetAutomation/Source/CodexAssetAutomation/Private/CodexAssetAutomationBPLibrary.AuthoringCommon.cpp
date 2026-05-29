#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

TSharedRef<FJsonObject> BuildDomainReflectionReport(
    const FString& Domain,
    UObject* Asset,
    const TArray<FString>& RawPropertyNames
)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), Domain);
    Object->SetStringField(TEXT("asset_path"), AssetPath(Asset));
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));
    AddRawProperties(Asset, RawPropertyNames, Object);
    return Object;
}

bool CodexWriteJsonFile(const FString& Path, const TSharedRef<FJsonObject>& Object)
{
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    return FFileHelper::SaveStringToFile(WriteJson(Object), *Path);
}

bool CodexReadJsonFile(const FString& Path, TSharedPtr<FJsonObject>& OutObject, FString& OutError)
{
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *Path))
    {
        OutError = FString::Printf(TEXT("Failed to read JSON file: %s"), *Path);
        return false;
    }

    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
    if (!FJsonSerializer::Deserialize(Reader, OutObject) || !OutObject.IsValid())
    {
        OutError = FString::Printf(TEXT("Failed to parse JSON file: %s"), *Path);
        return false;
    }
    return true;
}

void CodexAddIssue(
    TArray<TSharedPtr<FJsonValue>>& OutIssues,
    const FString& Severity,
    const FString& Code,
    const FString& Message,
    const FString& Operation )
{
    TSharedRef<FJsonObject> Issue = MakeShared<FJsonObject>();
    Issue->SetStringField(TEXT("severity"), Severity);
    Issue->SetStringField(TEXT("code"), Code);
    Issue->SetStringField(TEXT("message"), Message);
    if (!Operation.IsEmpty())
    {
        Issue->SetStringField(TEXT("operation"), Operation);
    }
    OutIssues.Add(ObjectValue(Issue));
}

FString CodexNormalizePackageName(const FString& AssetPath)
{
    FString Input = AssetPath;
    Input.TrimStartAndEndInline();
    if (Input.IsEmpty())
    {
        return FString();
    }

    if (Input.Contains(TEXT(".")))
    {
        return FPackageName::ObjectPathToPackageName(Input);
    }
    return Input;
}

FString CodexPackageNameToObjectPath(const FString& PackageName)
{
    if (PackageName.Contains(TEXT(".")))
    {
        return PackageName;
    }
    return PackageName + TEXT(".") + FPackageName::GetLongPackageAssetName(PackageName);
}

FAssetData CodexResolveAssetData(IAssetRegistry& AssetRegistry, const FString& AssetPath)
{
    const FString PackageName = CodexNormalizePackageName(AssetPath);
    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : CodexPackageNameToObjectPath(PackageName);

    FAssetData ByObject = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(ObjectPath));
    if (ByObject.IsValid())
    {
        return ByObject;
    }

    TArray<FAssetData> PackageAssets;
    if (!PackageName.IsEmpty() && AssetRegistry.GetAssetsByPackageName(FName(*PackageName), PackageAssets, false, false) && PackageAssets.Num() > 0)
    {
        PackageAssets.Sort([](const FAssetData& A, const FAssetData& B) {
            return A.AssetName.LexicalLess(B.AssetName);
        });
        return PackageAssets[0];
    }

    return FAssetData();
}

UObject* CodexLoadAssetFromPath(IAssetRegistry& AssetRegistry, const FString& AssetPath, FAssetData& OutAssetData)
{
    OutAssetData = CodexResolveAssetData(AssetRegistry, AssetPath);
    if (OutAssetData.IsValid())
    {
        UObject* LoadedAsset = LoadObject<UObject>(nullptr, *OutAssetData.GetSoftObjectPath().ToString(), nullptr, LOAD_EditorOnly);
        if (LoadedAsset && LoadedAsset->GetOutermost())
        {
            LoadedAsset->GetOutermost()->FullyLoad();
        }
        return LoadedAsset ? LoadedAsset : OutAssetData.GetAsset();
    }

    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : CodexPackageNameToObjectPath(CodexNormalizePackageName(AssetPath));
    UObject* LoadedAsset = LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
    if (LoadedAsset && LoadedAsset->GetOutermost())
    {
        LoadedAsset->GetOutermost()->FullyLoad();
    }
    return LoadedAsset;
}

UTexture2D* CodexLoadTexture2DFromPath(const FString& AssetPath, FString& OutFailureReason)
{
    if (AssetPath.TrimStartAndEnd().IsEmpty())
    {
        OutFailureReason = TEXT("Texture asset path is empty");
        return nullptr;
    }

    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : CodexPackageNameToObjectPath(CodexNormalizePackageName(AssetPath));
    UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
    if (!IsValid(Texture))
    {
        OutFailureReason = FString::Printf(TEXT("Texture2D could not be loaded: %s"), *AssetPath);
        return nullptr;
    }
    return Texture;
}

UStaticMesh* CodexLoadStaticMeshFromPath(const FString& AssetPath, FString& OutFailureReason)
{
    if (AssetPath.TrimStartAndEnd().IsEmpty())
    {
        OutFailureReason = TEXT("Static mesh asset path is empty");
        return nullptr;
    }

    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : CodexPackageNameToObjectPath(CodexNormalizePackageName(AssetPath));
    UStaticMesh* StaticMesh = LoadObject<UStaticMesh>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
    if (!IsValid(StaticMesh))
    {
        OutFailureReason = FString::Printf(TEXT("StaticMesh could not be loaded: %s"), *AssetPath);
        return nullptr;
    }
    return StaticMesh;
}

bool CodexResolveAuthorAssetPath(const FString& InputAssetPath, FString& OutPackageName, FString& OutAssetName, FString& OutFailureReason)
{
    FString AssetPathText = InputAssetPath;
    AssetPathText.TrimStartAndEndInline();
    if (!AssetPathText.StartsWith(TEXT("/Game/")))
    {
        OutFailureReason = TEXT("Authored asset path must start with /Game/");
        return false;
    }

    OutPackageName = CodexNormalizePackageName(AssetPathText);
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

bool CodexPrepareAuthorPackage(
    const FString& AssetPathText,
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
    if (!CodexResolveAuthorAssetPath(AssetPathText, OutPackageName, OutAssetName, OutFailureReason))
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

bool CodexMoveExistingObjectAsideForReplacement(UObject* ExistingObject, const FString& AssetName, FString& OutFailureReason)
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

bool CodexTryReadLinearColorArray(const TArray<TSharedPtr<FJsonValue>>& Values, FLinearColor& OutColor, FString& OutFailureReason)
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

bool CodexTryReadLinearColorValue(const TSharedPtr<FJsonValue>& Value, FLinearColor& OutColor, FString& OutFailureReason)
{
    if (!Value.IsValid() || Value->Type != EJson::Array)
    {
        OutFailureReason = TEXT("Expected color array [r,g,b,a]");
        return false;
    }
    return CodexTryReadLinearColorArray(Value->AsArray(), OutColor, OutFailureReason);
}

bool CodexTryReadLinearColorField(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutColor, FString& OutFailureReason)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values) || Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Missing color field: %s"), *FieldName);
        return false;
    }
    return CodexTryReadLinearColorArray(*Values, OutColor, OutFailureReason);
}

bool CodexTryReadVector3Field(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutVector, FString& OutFailureReason)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values) || Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Missing vector field: %s"), *FieldName);
        return false;
    }
    if (Values->Num() != 3)
    {
        OutFailureReason = FString::Printf(TEXT("%s must contain exactly 3 numbers"), *FieldName);
        return false;
    }

    double Components[3] = {0.0, 0.0, 0.0};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        if (!(*Values)[Index].IsValid() || (*Values)[Index]->Type != EJson::Number)
        {
            OutFailureReason = FString::Printf(TEXT("%s contains a non-numeric value"), *FieldName);
            return false;
        }
        Components[Index] = (*Values)[Index]->AsNumber();
    }

    OutVector = FLinearColor(
        static_cast<float>(Components[0]),
        static_cast<float>(Components[1]),
        static_cast<float>(Components[2]),
        1.0f
    );
    return true;
}

bool CodexExpressionCollectionContains(FMaterialExpressionCollection& Collection, UMaterialExpression* Expression)
{
    for (const TObjectPtr<UMaterialExpression>& Existing : Collection.Expressions)
    {
        if (Existing.Get() == Expression)
        {
            return true;
        }
    }
    return false;
}

void CodexEnsureExpressionInCollections(UMaterial* Material, UMaterialExpression* Expression)
{
    if (!Material || !Expression)
    {
        return;
    }

    Expression->Material = Material;
    FMaterialExpressionCollection& MaterialCollection = Material->GetExpressionCollection();
    if (!CodexExpressionCollectionContains(MaterialCollection, Expression))
    {
        MaterialCollection.AddExpression(Expression);
    }

    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        if (!CodexExpressionCollectionContains(EditorOnly->ExpressionCollection, Expression))
        {
            EditorOnly->ExpressionCollection.AddExpression(Expression);
        }
        EditorOnly->MarkPackageDirty();
    }
}

UMaterialExpressionVectorParameter* CodexAddVectorParameterExpression(UMaterial* Material, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y)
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

void CodexConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression, const int32 OutputIndex )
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

} // namespace CodexAssetAutomation::BPLibraryPrivate
