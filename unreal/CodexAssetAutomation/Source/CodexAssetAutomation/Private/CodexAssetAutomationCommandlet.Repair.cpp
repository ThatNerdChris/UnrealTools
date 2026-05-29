#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

void AppendPolicyIssues(const TSharedPtr<FJsonObject>& DomainReport, TArray<TSharedPtr<FJsonValue>>& Issues, int32& ErrorCount, int32& WaiverCount)
{
    TArray<TSharedPtr<FJsonValue>> PolicyIssues;
    AddPolicyFindings(DomainReport, PolicyIssues);
    for (const TSharedPtr<FJsonValue>& IssueValue : PolicyIssues)
    {
        Issues.Add(IssueValue);
        TSharedPtr<FJsonObject> Issue = IssueValue.IsValid() && IssueValue->Type == EJson::Object ? IssueValue->AsObject() : nullptr;
        const FString Severity = Issue.IsValid() ? Issue->GetStringField(TEXT("severity")) : FString();
        if (Severity == TEXT("error"))
        {
            ++ErrorCount;
        }
        else if (Severity == TEXT("waiver_required"))
        {
            ++WaiverCount;
        }
    }
}

bool SaveAuthoredAssetPackage(UObject* AuthoredAsset)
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

    if (GEditor != nullptr && !AuthoredAsset->IsA<UNiagaraSystem>())
    {
        TArray<UPackage*> Packages;
        Packages.Add(Package);
        return UEditorLoadingAndSavingUtils::SavePackages(Packages, false);
    }

    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    SaveArgs.Error = GWarn;
    SaveArgs.bWarnOfLongFilename = false;
    SaveArgs.bSlowTask = false;
    return UPackage::SavePackage(Package, nullptr, *PackageFilename, SaveArgs);
}

bool TryParseCollisionTraceFlag(const FString& RawValue, ECollisionTraceFlag& OutFlag)
{
    const FString Value = RawValue.ToLower();
    if (Value == TEXT("default") || Value == TEXT("use-default") || Value == TEXT("project-default"))
    {
        OutFlag = CTF_UseDefault;
        return true;
    }
    if (Value == TEXT("simple-and-complex") || Value == TEXT("use-simple-and-complex"))
    {
        OutFlag = CTF_UseSimpleAndComplex;
        return true;
    }
    if (Value == TEXT("simple-as-complex") || Value == TEXT("use-simple-as-complex"))
    {
        OutFlag = CTF_UseSimpleAsComplex;
        return true;
    }
    if (Value == TEXT("complex-as-simple") || Value == TEXT("use-complex-as-simple"))
    {
        OutFlag = CTF_UseComplexAsSimple;
        return true;
    }
    return false;
}

bool TryReadNumberArrayField(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, TArray<double>& OutValues, FString& OutFailureReason)
{
    OutValues.Reset();
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values))
    {
        return true;
    }
    if (Values == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("%s must be an array of numbers"), FieldName);
        return false;
    }

    for (int32 Index = 0; Index < Values->Num(); ++Index)
    {
        const TSharedPtr<FJsonValue>& Value = (*Values)[Index];
        double NumberValue = 0.0;
        if (!Value.IsValid() || !Value->TryGetNumber(NumberValue))
        {
            OutFailureReason = FString::Printf(TEXT("%s[%d] must be a number"), FieldName, Index);
            return false;
        }
        OutValues.Add(NumberValue);
    }
    return true;
}

FString NormalizeRepairToken(FString Value)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    Value.RemoveFromStart(TEXT("tc-"));
    Value.RemoveFromStart(TEXT("texturegroup-"));
    Value.RemoveFromStart(TEXT("texture-group-"));
    return Value;
}

bool TryParseTextureCompressionSetting(const FString& Value, TextureCompressionSettings& OutCompression)
{
    const FString Normalized = NormalizeRepairToken(Value);
    if (Normalized == TEXT("default") || Normalized == TEXT("color") || Normalized == TEXT("diffuse"))
    {
        OutCompression = TC_Default;
        return true;
    }
    if (Normalized == TEXT("normal") || Normalized == TEXT("normal-map") || Normalized == TEXT("normalmap"))
    {
        OutCompression = TC_Normalmap;
        return true;
    }
    if (Normalized == TEXT("masks") || Normalized == TEXT("mask"))
    {
        OutCompression = TC_Masks;
        return true;
    }
    if (Normalized == TEXT("grayscale") || Normalized == TEXT("greyscale") || Normalized == TEXT("gray") || Normalized == TEXT("grey"))
    {
        OutCompression = TC_Grayscale;
        return true;
    }
    return false;
}

bool TryParseTextureGroupSetting(const FString& Value, TextureGroup& OutGroup)
{
    const FString Normalized = NormalizeRepairToken(Value);
    if (Normalized == TEXT("world"))
    {
        OutGroup = TEXTUREGROUP_World;
        return true;
    }
    if (Normalized == TEXT("world-normal-map") || Normalized == TEXT("worldnormalmap") || Normalized == TEXT("normal-map") || Normalized == TEXT("normalmap"))
    {
        OutGroup = TEXTUREGROUP_WorldNormalMap;
        return true;
    }
    if (Normalized == TEXT("ui") || Normalized == TEXT("user-interface"))
    {
        OutGroup = TEXTUREGROUP_UI;
        return true;
    }
    if (Normalized == TEXT("effects") || Normalized == TEXT("effect"))
    {
        OutGroup = TEXTUREGROUP_Effects;
        return true;
    }
    if (Normalized == TEXT("character"))
    {
        OutGroup = TEXTUREGROUP_Character;
        return true;
    }
    return false;
}

bool TryParseTextureMipGenSetting(const FString& Value, TextureMipGenSettings& OutMipGenSettings)
{
    const FString Normalized = NormalizeRepairToken(Value);
    if (Normalized == TEXT("from-texture-group") || Normalized == TEXT("fromtexturegroup") || Normalized == TEXT("default"))
    {
        OutMipGenSettings = TMGS_FromTextureGroup;
        return true;
    }
    if (Normalized == TEXT("no-mipmaps") || Normalized == TEXT("no-mips") || Normalized == TEXT("nomipmaps"))
    {
        OutMipGenSettings = TMGS_NoMipmaps;
        return true;
    }
    return false;
}

bool TryParseSoundVirtualizationMode(const FString& Value, EVirtualizationMode& OutMode)
{
    const FString Normalized = NormalizeRepairToken(Value);
    if (Normalized == TEXT("disabled") || Normalized == TEXT("disable") || Normalized == TEXT("off"))
    {
        OutMode = EVirtualizationMode::Disabled;
        return true;
    }
    if (Normalized == TEXT("play-when-silent") || Normalized == TEXT("playwhensilent"))
    {
        OutMode = EVirtualizationMode::PlayWhenSilent;
        return true;
    }
    if (Normalized == TEXT("restart"))
    {
        OutMode = EVirtualizationMode::Restart;
        return true;
    }
    if (Normalized == TEXT("seek-restart") || Normalized == TEXT("seekrestart"))
    {
        OutMode = EVirtualizationMode::SeekRestart;
        return true;
    }
    return false;
}

bool TryParseMaxConcurrentResolutionRule(const FString& Value, EMaxConcurrentResolutionRule::Type& OutRule)
{
    const FString Normalized = NormalizeRepairToken(Value);
    if (Normalized == TEXT("prevent-new") || Normalized == TEXT("preventnew"))
    {
        OutRule = EMaxConcurrentResolutionRule::PreventNew;
        return true;
    }
    if (Normalized == TEXT("stop-oldest") || Normalized == TEXT("stopoldest"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopOldest;
        return true;
    }
    if (Normalized == TEXT("stop-farthest-then-prevent-new") || Normalized == TEXT("stopfarthestthenpreventnew"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopFarthestThenPreventNew;
        return true;
    }
    if (Normalized == TEXT("stop-farthest-then-oldest") || Normalized == TEXT("stopfarthestthenoldest"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
        return true;
    }
    if (Normalized == TEXT("stop-lowest-priority") || Normalized == TEXT("stoplowestpriority"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopLowestPriority;
        return true;
    }
    if (Normalized == TEXT("stop-quietest") || Normalized == TEXT("stopquietest"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopQuietest;
        return true;
    }
    if (Normalized == TEXT("stop-lowest-priority-then-prevent-new") || Normalized == TEXT("stoplowestprioritythenpreventnew"))
    {
        OutRule = EMaxConcurrentResolutionRule::StopLowestPriorityThenPreventNew;
        return true;
    }
    return false;
}

FString BuildDefaultRelatedAudioAssetPath(const FString& SoundAssetPath, const FString& Prefix)
{
    const FString SoundPackageName = NormalizePackageName(SoundAssetPath);
    const FString Folder = FPaths::GetPath(SoundPackageName);
    const FString SoundAssetName = FPackageName::GetLongPackageAssetName(SoundPackageName);
    return Folder / (Prefix + SoundAssetName);
}

USoundBase* RepairAudioAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("repair_audio requires asset_path");
        return nullptr;
    }

    FAssetData AssetData;
    USoundBase* SoundBase = Cast<USoundBase>(LoadAssetFromPath(AssetRegistry, AssetPath, AssetData));
    if (!IsValid(SoundBase))
    {
        OutFailureReason = FString::Printf(TEXT("Sound asset could not be loaded: %s"), *AssetPath);
        return nullptr;
    }

    const bool bHasLooping = Operation->HasTypedField<EJson::Boolean>(TEXT("looping"));
    const bool bHasAttenuationEnabled = Operation->HasTypedField<EJson::Boolean>(TEXT("attenuation_enabled"));
    const bool bHasSpatialization = Operation->HasTypedField<EJson::Boolean>(TEXT("spatialization"));
    const bool bHasConcurrencyEnabled = Operation->HasTypedField<EJson::Boolean>(TEXT("concurrency_enabled"));
    const bool bHasAttenuationWork = bHasAttenuationEnabled
        || bHasSpatialization
        || Operation->HasField(TEXT("attenuation_path"))
        || Operation->HasField(TEXT("attenuation_radius"))
        || Operation->HasField(TEXT("attenuation_falloff"));
    const bool bHasConcurrencyWork = bHasConcurrencyEnabled
        || Operation->HasField(TEXT("concurrency_path"))
        || Operation->HasField(TEXT("max_concurrent"))
        || Operation->HasField(TEXT("resolution_rule"));
    if (!bHasLooping && !bHasAttenuationWork && !bHasConcurrencyWork && !Operation->HasField(TEXT("virtualization_mode")))
    {
        OutFailureReason = TEXT("repair_audio requested no supported repair actions");
        return nullptr;
    }

    SoundBase->Modify();

    if (bHasLooping)
    {
        USoundWave* SoundWave = Cast<USoundWave>(SoundBase);
        if (!IsValid(SoundWave))
        {
            OutFailureReason = FString::Printf(TEXT("looping can only be set on SoundWave assets: %s"), *AssetPath);
            return nullptr;
        }
        bool bLooping = SoundWave->bLooping != 0;
        Operation->TryGetBoolField(TEXT("looping"), bLooping);
        SoundWave->bLooping = bLooping;
    }

    FString VirtualizationModeValue;
    if (Operation->TryGetStringField(TEXT("virtualization_mode"), VirtualizationModeValue))
    {
        EVirtualizationMode VirtualizationMode = SoundBase->VirtualizationMode;
        if (!TryParseSoundVirtualizationMode(VirtualizationModeValue, VirtualizationMode))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported virtualization_mode: %s"), *VirtualizationModeValue);
            return nullptr;
        }
        SoundBase->VirtualizationMode = VirtualizationMode;
    }

    if (bHasAttenuationWork)
    {
        bool bAttenuationEnabled = true;
        Operation->TryGetBoolField(TEXT("attenuation_enabled"), bAttenuationEnabled);
        if (!bAttenuationEnabled)
        {
            SoundBase->AttenuationSettings = nullptr;
        }
        else
        {
            FString AttenuationPath;
            if (!Operation->TryGetStringField(TEXT("attenuation_path"), AttenuationPath) || AttenuationPath.IsEmpty())
            {
                AttenuationPath = BuildDefaultRelatedAudioAssetPath(AssetPath, TEXT("SA_"));
            }

            USoundAttenuation* AttenuationAsset = LoadOrCreateRelatedAudioAsset<USoundAttenuation>(AttenuationPath, OutFailureReason);
            if (!IsValid(AttenuationAsset))
            {
                return nullptr;
            }

            AttenuationAsset->Attenuation.bAttenuate = true;
            bool bSpatialize = true;
            Operation->TryGetBoolField(TEXT("spatialization"), bSpatialize);
            AttenuationAsset->Attenuation.bSpatialize = bSpatialize;
            AttenuationAsset->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
            AttenuationAsset->Attenuation.AttenuationShape = EAttenuationShape::Sphere;

            double NumberValue = 0.0;
            float Radius = AttenuationAsset->Attenuation.AttenuationShapeExtents.X > 0.0f ? AttenuationAsset->Attenuation.AttenuationShapeExtents.X : 400.0f;
            if (Operation->TryGetNumberField(TEXT("attenuation_radius"), NumberValue))
            {
                if (NumberValue < 0.0)
                {
                    OutFailureReason = TEXT("attenuation_radius must be non-negative");
                    return nullptr;
                }
                Radius = static_cast<float>(NumberValue);
            }
            float Falloff = AttenuationAsset->Attenuation.FalloffDistance > 0.0f ? AttenuationAsset->Attenuation.FalloffDistance : 3600.0f;
            if (Operation->TryGetNumberField(TEXT("attenuation_falloff"), NumberValue))
            {
                if (NumberValue < 0.0)
                {
                    OutFailureReason = TEXT("attenuation_falloff must be non-negative");
                    return nullptr;
                }
                Falloff = static_cast<float>(NumberValue);
            }

            AttenuationAsset->Attenuation.AttenuationShapeExtents = FVector(Radius, 0.0f, 0.0f);
            AttenuationAsset->Attenuation.FalloffDistance = Falloff;
            AttenuationAsset->PostEditChange();
            AttenuationAsset->MarkPackageDirty();
            if (!SaveAuthoredAssetPackage(AttenuationAsset))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to save SoundAttenuation asset: %s"), *AttenuationAsset->GetPathName());
                return nullptr;
            }
            SoundBase->AttenuationSettings = AttenuationAsset;
        }
    }

    if (bHasConcurrencyWork)
    {
        bool bConcurrencyEnabled = true;
        Operation->TryGetBoolField(TEXT("concurrency_enabled"), bConcurrencyEnabled);
        if (!bConcurrencyEnabled)
        {
            SoundBase->bOverrideConcurrency = false;
            SoundBase->ConcurrencySet.Empty();
        }
        else
        {
            FString ConcurrencyPath;
            if (!Operation->TryGetStringField(TEXT("concurrency_path"), ConcurrencyPath) || ConcurrencyPath.IsEmpty())
            {
                ConcurrencyPath = BuildDefaultRelatedAudioAssetPath(AssetPath, TEXT("SC_"));
            }

            USoundConcurrency* ConcurrencyAsset = LoadOrCreateRelatedAudioAsset<USoundConcurrency>(ConcurrencyPath, OutFailureReason);
            if (!IsValid(ConcurrencyAsset))
            {
                return nullptr;
            }

            double NumberValue = 0.0;
            int32 MaxConcurrent = ConcurrencyAsset->Concurrency.GetMaxCount();
            if (MaxConcurrent <= 0)
            {
                MaxConcurrent = 2;
            }
            if (Operation->TryGetNumberField(TEXT("max_concurrent"), NumberValue))
            {
                if (NumberValue <= 0.0)
                {
                    OutFailureReason = TEXT("max_concurrent must be positive");
                    return nullptr;
                }
                MaxConcurrent = FMath::RoundToInt(NumberValue);
            }
            ConcurrencyAsset->Concurrency.MaxCount = MaxConcurrent;
            ConcurrencyAsset->Concurrency.SetEnableMaxCountPlatformScaling(false);

            FString ResolutionRuleValue;
            if (Operation->TryGetStringField(TEXT("resolution_rule"), ResolutionRuleValue))
            {
                EMaxConcurrentResolutionRule::Type ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
                if (!TryParseMaxConcurrentResolutionRule(ResolutionRuleValue, ResolutionRule))
                {
                    OutFailureReason = FString::Printf(TEXT("Unsupported resolution_rule: %s"), *ResolutionRuleValue);
                    return nullptr;
                }
                ConcurrencyAsset->Concurrency.ResolutionRule = ResolutionRule;
            }
            else
            {
                ConcurrencyAsset->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
            }

            ConcurrencyAsset->PostEditChange();
            ConcurrencyAsset->MarkPackageDirty();
            if (!SaveAuthoredAssetPackage(ConcurrencyAsset))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to save SoundConcurrency asset: %s"), *ConcurrencyAsset->GetPathName());
                return nullptr;
            }
            SoundBase->bOverrideConcurrency = false;
            SoundBase->ConcurrencySet.Empty();
            SoundBase->ConcurrencySet.Add(ConcurrencyAsset);
        }
    }

    // USoundWave::PostEditChange can force compressed audio decoder initialization in
    // commandlet mode. These edits are serialized metadata, so avoid turning a
    // settings repair into a BINKA decoder ensure when commandlets run without audio.
    SoundBase->MarkPackageDirty();
    return SoundBase;
}

UTexture2D* RepairTextureAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("repair_texture requires asset_path");
        return nullptr;
    }

    FAssetData AssetData;
    UTexture2D* Texture = Cast<UTexture2D>(LoadAssetFromPath(AssetRegistry, AssetPath, AssetData));
    if (!IsValid(Texture))
    {
        OutFailureReason = FString::Printf(TEXT("Texture2D could not be loaded: %s"), *AssetPath);
        return nullptr;
    }

    bool bNormalMap = false;
    Operation->TryGetBoolField(TEXT("normal_map"), bNormalMap);
    FString CompressionValue;
    FString LodGroupValue;
    FString MipGenValue;
    const bool bHasCompression = Operation->TryGetStringField(TEXT("compression"), CompressionValue);
    const bool bHasLodGroup = Operation->TryGetStringField(TEXT("lod_group"), LodGroupValue);
    const bool bHasMipGenSettings = Operation->TryGetStringField(TEXT("mip_gen_settings"), MipGenValue);
    const bool bHasSrgb = Operation->HasTypedField<EJson::Boolean>(TEXT("srgb"));

    if (!bNormalMap && !bHasCompression && !bHasLodGroup && !bHasMipGenSettings && !bHasSrgb)
    {
        OutFailureReason = TEXT("repair_texture requested no supported repair actions");
        return nullptr;
    }

    Texture->Modify();
    if (bNormalMap)
    {
        Texture->CompressionSettings = TC_Normalmap;
        Texture->SRGB = false;
        Texture->LODGroup = TEXTUREGROUP_WorldNormalMap;
        Texture->MipGenSettings = TMGS_FromTextureGroup;
    }

    if (bHasCompression)
    {
        TextureCompressionSettings Compression = TC_Default;
        if (!TryParseTextureCompressionSetting(CompressionValue, Compression))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported texture compression setting: %s"), *CompressionValue);
            return nullptr;
        }
        Texture->CompressionSettings = Compression;
    }
    if (bHasLodGroup)
    {
        TextureGroup Group = TEXTUREGROUP_World;
        if (!TryParseTextureGroupSetting(LodGroupValue, Group))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported texture LOD group: %s"), *LodGroupValue);
            return nullptr;
        }
        Texture->LODGroup = Group;
    }
    if (bHasMipGenSettings)
    {
        TextureMipGenSettings MipGenSettings = TMGS_FromTextureGroup;
        if (!TryParseTextureMipGenSetting(MipGenValue, MipGenSettings))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported texture mip generation setting: %s"), *MipGenValue);
            return nullptr;
        }
        Texture->MipGenSettings = MipGenSettings;
    }
    if (bHasSrgb)
    {
        bool bSrgb = Texture->SRGB != 0;
        Operation->TryGetBoolField(TEXT("srgb"), bSrgb);
        Texture->SRGB = bSrgb;
    }

    Texture->PostEditChange();
    Texture->UpdateResource();
    Texture->MarkPackageDirty();
    return Texture;
}

} // namespace CodexAssetAutomation::CommandletPrivate
