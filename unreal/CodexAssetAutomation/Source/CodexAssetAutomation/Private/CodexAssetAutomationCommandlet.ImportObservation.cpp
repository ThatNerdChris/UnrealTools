#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

TSharedRef<FJsonObject> AuthorAssets(const TSharedPtr<FJsonObject>& Request, const FString& ResultMode )
{
    TSharedRef<FJsonObject> Result = MakeShared<FJsonObject>();
    Result->SetStringField(TEXT("schema_version"), SchemaVersion);
    Result->SetStringField(TEXT("mode"), ResultMode);

    const TArray<TSharedPtr<FJsonValue>>* Operations = nullptr;
    if (!Request->TryGetArrayField(TEXT("operations"), Operations) || Operations == nullptr || Operations->Num() == 0)
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetNumberField(TEXT("error_count"), 1);
        TArray<TSharedPtr<FJsonValue>> Issues;
        AddIssue(Issues, TEXT("error"), TEXT("request.operations_empty"), TEXT("Request contains no authoring operations"));
        Result->SetArrayField(TEXT("issues"), Issues);
        return Result;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);
    AssetRegistry.WaitForCompletion();

    TArray<TSharedPtr<FJsonValue>> OperationReports;
    TArray<TSharedPtr<FJsonValue>> GlobalIssues;
    int32 AuthoredAssetCount = 0;
    int32 ErrorCount = 0;
    int32 WaiverCount = 0;

    for (const TSharedPtr<FJsonValue>& OperationValue : *Operations)
    {
        TSharedRef<FJsonObject> OperationReport = MakeShared<FJsonObject>();
        TArray<TSharedPtr<FJsonValue>> Issues;
        TSharedPtr<FJsonObject> Operation = OperationValue.IsValid() && OperationValue->Type == EJson::Object ? OperationValue->AsObject() : nullptr;
        if (!Operation.IsValid())
        {
            AddIssue(Issues, TEXT("error"), TEXT("author.operation_invalid"), TEXT("Authoring operation is not an object"));
            ++ErrorCount;
            OperationReport->SetStringField(TEXT("status"), TEXT("failed"));
            OperationReport->SetArrayField(TEXT("issues"), Issues);
            OperationReports.Add(JsonObjectValue(OperationReport));
            continue;
        }

        FString OperationName;
        Operation->TryGetStringField(TEXT("operation"), OperationName);
        OperationReport->SetStringField(TEXT("operation"), OperationName);
        OperationReport->SetStringField(TEXT("asset_path"), Operation->GetStringField(TEXT("asset_path")));

        FString FailureReason;
        UObject* AuthoredAsset = nullptr;
        const bool bRepairOperation = OperationName.StartsWith(TEXT("repair_"));
        if (OperationName == TEXT("create_static_mesh"))
        {
            AuthoredAsset = AuthorStaticMeshAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_vehicle_skeletal_mesh"))
        {
            AuthoredAsset = AuthorVehicleSkeletalMeshAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_material"))
        {
            AuthoredAsset = AuthorMaterialAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_material_instance"))
        {
            AuthoredAsset = AuthorMaterialInstanceAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_widget_blueprint"))
        {
            AuthoredAsset = AuthorWidgetBlueprintAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_vehicle_showcase_blueprint"))
        {
            AuthoredAsset = AuthorVehicleShowcaseBlueprintAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_niagara_system"))
        {
            AuthoredAsset = AuthorNiagaraSystemAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_control_rig_blueprint"))
        {
            AuthoredAsset = AuthorControlRigBlueprintAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("repair_static_mesh"))
        {
            AuthoredAsset = RepairStaticMeshAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("repair_texture"))
        {
            AuthoredAsset = RepairTextureAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("repair_audio"))
        {
            AuthoredAsset = RepairAudioAsset(Operation, AssetRegistry, FailureReason);
        }
        else
        {
            FailureReason = FString::Printf(TEXT("Unsupported authoring operation: %s"), *OperationName);
        }

        if (!IsValid(AuthoredAsset))
        {
            AddIssue(Issues, TEXT("error"), TEXT("author.operation_failed"), FailureReason);
            ++ErrorCount;
            OperationReport->SetStringField(TEXT("status"), TEXT("failed"));
            OperationReport->SetStringField(TEXT("reason"), FailureReason);
            OperationReport->SetArrayField(TEXT("issues"), Issues);
            OperationReports.Add(JsonObjectValue(OperationReport));
            continue;
        }

        TArray<UPackage*> PackagesToSave;
        TArray<TSharedPtr<FJsonValue>> AuthoredAssetObjects;
        AppendImportedAssetRecord(AuthoredAsset, PackagesToSave, AuthoredAssetObjects);
        const int32 PreSaveNiagaraEmitterCount = AuthoredAsset->IsA<UNiagaraSystem>()
            ? CastChecked<UNiagaraSystem>(AuthoredAsset)->GetNumEmitters()
            : INDEX_NONE;
        const bool bSaved = PackagesToSave.Num() > 0 && SaveAuthoredAssetPackage(AuthoredAsset);
        const int32 PostSaveNiagaraEmitterCount = AuthoredAsset->IsA<UNiagaraSystem>()
            ? CastChecked<UNiagaraSystem>(AuthoredAsset)->GetNumEmitters()
            : INDEX_NONE;

        TSharedPtr<FJsonObject> DomainReport = BuildDomainReport(AuthoredAsset);
        bool bHasOperationSpecificBlockingIssue = false;
        if (OperationName == TEXT("create_niagara_system"))
        {
            TSharedRef<FJsonObject> NiagaraAuthoringCheck = MakeShared<FJsonObject>();
            NiagaraAuthoringCheck->SetNumberField(TEXT("pre_save_emitter_count"), PreSaveNiagaraEmitterCount);
            NiagaraAuthoringCheck->SetNumberField(TEXT("post_save_emitter_count"), PostSaveNiagaraEmitterCount);
            OperationReport->SetObjectField(TEXT("authoring_check"), NiagaraAuthoringCheck);

            FString RequestedEmitterMode = TEXT("empty");
            Operation->TryGetStringField(TEXT("emitter_mode"), RequestedEmitterMode);
            const bool bRequestedNonEmptyNiagara =
                RequestedEmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
                || RequestedEmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase)
                || RequestedEmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase);
            const TSharedPtr<FJsonObject>* EmittersObject = nullptr;
            double ExtractedEmitterCount = 0.0;
            if (bRequestedNonEmptyNiagara
                && (!DomainReport.IsValid()
                    || !DomainReport->TryGetObjectField(TEXT("emitters"), EmittersObject)
                    || !EmittersObject
                    || !EmittersObject->IsValid()
                    || !(*EmittersObject)->TryGetNumberField(TEXT("count"), ExtractedEmitterCount)
                    || ExtractedEmitterCount <= 0.0))
            {
                AddIssue(Issues, TEXT("error"), TEXT("niagara.non_empty_authoring_not_persisted"), FString::Printf(
                    TEXT("Requested Niagara emitter_mode '%s' produced no persisted emitter handles after save."),
                    *RequestedEmitterMode));
                ++ErrorCount;
                bHasOperationSpecificBlockingIssue = true;
            }
        }
        const int32 ErrorCountBeforePolicy = ErrorCount;
        const int32 WaiverCountBeforePolicy = WaiverCount;
        AppendPolicyIssues(DomainReport, Issues, ErrorCount, WaiverCount);
        const bool bHasBlockingPolicyIssue = ErrorCount > ErrorCountBeforePolicy || WaiverCount > WaiverCountBeforePolicy;
        const FString SuccessStatus = bRepairOperation ? TEXT("repaired") : TEXT("authored");
        const FString WarningStatus = bRepairOperation ? TEXT("repaired_with_warnings") : TEXT("authored_with_warnings");

        OperationReport->SetStringField(TEXT("status"), bSaved && !bHasBlockingPolicyIssue && !bHasOperationSpecificBlockingIssue ? (Issues.Num() == 0 ? SuccessStatus : WarningStatus) : TEXT("failed"));
        OperationReport->SetBoolField(TEXT("saved"), bSaved);
        OperationReport->SetNumberField(TEXT("saved_package_count"), PackagesToSave.Num());
        OperationReport->SetArrayField(TEXT("authored_assets"), AuthoredAssetObjects);
        OperationReport->SetArrayField(TEXT("issues"), Issues);
        if (DomainReport.IsValid())
        {
            OperationReport->SetObjectField(TEXT("domain_report"), DomainReport.ToSharedRef());
        }
        if (!bSaved)
        {
            AddIssue(GlobalIssues, TEXT("error"), TEXT("author.save_failed"), FString::Printf(TEXT("Failed to save authored package for %s"), *AuthoredAsset->GetPathName()));
            ++ErrorCount;
        }
        else if (!bHasBlockingPolicyIssue && !bHasOperationSpecificBlockingIssue)
        {
            ++AuthoredAssetCount;
        }
        OperationReports.Add(JsonObjectValue(OperationReport));
    }

    Result->SetArrayField(TEXT("operations"), OperationReports);
    Result->SetArrayField(TEXT("issues"), GlobalIssues);
    Result->SetNumberField(TEXT("authored_asset_count"), AuthoredAssetCount);
    Result->SetNumberField(TEXT("error_count"), ErrorCount);
    Result->SetNumberField(TEXT("waiver_required_count"), WaiverCount);
    Result->SetStringField(TEXT("status"), ErrorCount == 0 && WaiverCount == 0 && AuthoredAssetCount > 0 ? TEXT("completed") : TEXT("failed"));
    return Result;
}

bool LoadSkeletonForImport(const FString& SkeletonAssetPath, USkeleton*& OutSkeleton, FString& OutFailureReason)
{
    OutSkeleton = nullptr;
    if (SkeletonAssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("Animation FBX import requires a --skeleton /Game/... skeleton asset");
        return false;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    FAssetData SkeletonAssetData;
    UObject* SkeletonObject = LoadAssetFromPath(AssetRegistryModule.Get(), SkeletonAssetPath, SkeletonAssetData);
    OutSkeleton = Cast<USkeleton>(SkeletonObject);
    if (!IsValid(OutSkeleton))
    {
        OutFailureReason = FString::Printf(TEXT("Skeleton asset could not be loaded or is not a USkeleton: %s"), *SkeletonAssetPath);
        return false;
    }
    return true;
}

bool ResolveOptionalBoolImportSetting(
    const TSharedPtr<FJsonObject>& ImportSettings,
    const TCHAR* FieldName,
    const bool DefaultValue,
    const TSharedRef<FJsonObject>& EffectiveSettings)
{
    bool RequestedValue = false;
    const bool bWasRequested = ImportSettings.IsValid() && ImportSettings->TryGetBoolField(FieldName, RequestedValue);
    const bool EffectiveValue = bWasRequested ? RequestedValue : DefaultValue;
    EffectiveSettings->SetBoolField(FieldName, EffectiveValue);
    EffectiveSettings->SetBoolField(FString::Printf(TEXT("%s_requested"), FieldName), bWasRequested);
    return EffectiveValue;
}

bool ConfigureFbxImportTask(
    UAssetImportTask* Task,
    const FString& ImportKind,
    const FString& SkeletonAssetPath,
    const TSharedPtr<FJsonObject>& ImportSettings,
    TSharedPtr<FJsonObject>& OutEffectiveSettings,
    FString& OutFailureReason)
{
    if (!Task)
    {
        OutFailureReason = TEXT("Import task was not allocated");
        return false;
    }

    TSharedRef<FJsonObject> EffectiveSettings = MakeShared<FJsonObject>();
    OutEffectiveSettings = EffectiveSettings;

    if (!FPaths::GetExtension(Task->Filename).Equals(TEXT("fbx"), ESearchCase::IgnoreCase))
    {
        EffectiveSettings->SetStringField(TEXT("status"), TEXT("not_applicable"));
        EffectiveSettings->SetStringField(TEXT("reason"), TEXT("Only FBX import settings are currently configurable through this path"));
        return true;
    }

    const FString Kind = NormalizeImportKind(ImportKind);
    UFbxImportUI* Options = NewObject<UFbxImportUI>(Task);
    Options->bAutomatedImportShouldDetectType = Kind == TEXT("auto");
    Options->bImportMaterials = true;
    Options->bImportTextures = true;
    Options->bOverrideFullName = true;
    Options->bImportMaterials = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_import_materials"), Options->bImportMaterials, EffectiveSettings);
    Options->bImportTextures = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_import_textures"), Options->bImportTextures, EffectiveSettings);

    const bool bMeshImportKind = Kind == TEXT("auto")
        || Kind == TEXT("static_mesh")
        || Kind == TEXT("staticmesh")
        || Kind == TEXT("skeletal_mesh")
        || Kind == TEXT("skeletalmesh");
    if (bMeshImportKind)
    {
        const bool bRequestedMaterials = Options->bImportMaterials;
        const bool bRequestedTextures = Options->bImportTextures;
        Options->bImportMaterials = true;
        Options->bImportTextures = true;
        EffectiveSettings->SetStringField(TEXT("mesh_material_import_policy"), TEXT("materials_and_textures_required_for_mesh_imports"));
        EffectiveSettings->SetBoolField(TEXT("fbx_import_materials_user_effective_before_policy"), bRequestedMaterials);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_textures_user_effective_before_policy"), bRequestedTextures);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_materials_overridden_to_required"), !bRequestedMaterials);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_textures_overridden_to_required"), !bRequestedTextures);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_materials"), Options->bImportMaterials);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_textures"), Options->bImportTextures);
    }

    EffectiveSettings->SetStringField(TEXT("status"), TEXT("applied"));
    EffectiveSettings->SetStringField(TEXT("format"), TEXT("fbx"));
    EffectiveSettings->SetStringField(TEXT("normalized_import_kind"), Kind);
    EffectiveSettings->SetStringField(TEXT("task_options_class"), Options->GetClass()->GetName());
    EffectiveSettings->SetBoolField(TEXT("fbx_override_full_name"), Options->bOverrideFullName);
    EffectiveSettings->SetBoolField(TEXT("fbx_automated_import_should_detect_type"), Options->bAutomatedImportShouldDetectType);

    if (Kind == TEXT("auto"))
    {
        EffectiveSettings->SetStringField(TEXT("mesh_type_to_import"), TEXT("auto"));
        Task->Options = Options;
        return true;
    }

    if (Kind == TEXT("static_mesh") || Kind == TEXT("staticmesh"))
    {
        Options->OriginalImportType = FBXIT_StaticMesh;
        Options->MeshTypeToImport = FBXIT_StaticMesh;
        Options->bAutomatedImportShouldDetectType = false;
        Options->bImportAsSkeletal = false;
        Options->bImportMesh = true;
        Options->bImportAnimations = false;
        if (Options->StaticMeshImportData)
        {
            Options->StaticMeshImportData->bGenerateLightmapUVs = true;
            Options->StaticMeshImportData->bAutoGenerateCollision = true;
            Options->StaticMeshImportData->bCombineMeshes = true;
            Options->StaticMeshImportData->bOneConvexHullPerUCX = false;
            Options->StaticMeshImportData->bGenerateLightmapUVs = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_generate_lightmap_uvs"), Options->StaticMeshImportData->bGenerateLightmapUVs, EffectiveSettings);
            Options->StaticMeshImportData->bAutoGenerateCollision = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_auto_generate_collision"), Options->StaticMeshImportData->bAutoGenerateCollision, EffectiveSettings);
            Options->StaticMeshImportData->bCombineMeshes = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_combine_meshes"), Options->StaticMeshImportData->bCombineMeshes, EffectiveSettings);
            Options->StaticMeshImportData->bOneConvexHullPerUCX = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_one_convex_hull_per_ucx"), Options->StaticMeshImportData->bOneConvexHullPerUCX, EffectiveSettings);
        }
        EffectiveSettings->SetStringField(TEXT("mesh_type_to_import"), TEXT("static_mesh"));
        EffectiveSettings->SetBoolField(TEXT("fbx_import_as_skeletal"), Options->bImportAsSkeletal);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_mesh"), Options->bImportMesh);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_animations"), Options->bImportAnimations);
        Task->Options = Options;
        return true;
    }

    if (Kind == TEXT("skeletal_mesh") || Kind == TEXT("skeletalmesh"))
    {
        Options->OriginalImportType = FBXIT_SkeletalMesh;
        Options->MeshTypeToImport = FBXIT_SkeletalMesh;
        Options->bAutomatedImportShouldDetectType = false;
        Options->bImportAsSkeletal = true;
        Options->bImportMesh = true;
        Options->bImportAnimations = false;
        Options->bCreatePhysicsAsset = true;
        Options->bCreatePhysicsAsset = ResolveOptionalBoolImportSetting(ImportSettings, TEXT("fbx_create_physics_asset"), Options->bCreatePhysicsAsset, EffectiveSettings);
        if (Options->SkeletalMeshImportData)
        {
            Options->SkeletalMeshImportData->ImportContentType = FBXICT_All;
        }
        EffectiveSettings->SetStringField(TEXT("mesh_type_to_import"), TEXT("skeletal_mesh"));
        EffectiveSettings->SetBoolField(TEXT("fbx_import_as_skeletal"), Options->bImportAsSkeletal);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_mesh"), Options->bImportMesh);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_animations"), Options->bImportAnimations);
        Task->Options = Options;
        return true;
    }

    if (Kind == TEXT("animation") || Kind == TEXT("anim_sequence") || Kind == TEXT("animsequence"))
    {
        USkeleton* Skeleton = nullptr;
        if (!LoadSkeletonForImport(SkeletonAssetPath, Skeleton, OutFailureReason))
        {
            return false;
        }

        Options->OriginalImportType = FBXIT_Animation;
        Options->MeshTypeToImport = FBXIT_Animation;
        Options->bAutomatedImportShouldDetectType = false;
        Options->bImportAsSkeletal = true;
        Options->bImportMesh = false;
        Options->bImportAnimations = true;
        Options->Skeleton = Skeleton;
        EffectiveSettings->SetStringField(TEXT("mesh_type_to_import"), TEXT("animation"));
        EffectiveSettings->SetBoolField(TEXT("fbx_import_as_skeletal"), Options->bImportAsSkeletal);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_mesh"), Options->bImportMesh);
        EffectiveSettings->SetBoolField(TEXT("fbx_import_animations"), Options->bImportAnimations);
        EffectiveSettings->SetStringField(TEXT("skeleton_asset"), SkeletonAssetPath);
        Task->Options = Options;
        return true;
    }

    OutFailureReason = FString::Printf(TEXT("Unsupported FBX import kind '%s'. Expected auto, static_mesh, skeletal_mesh, or animation."), *ImportKind);
    return false;
}

bool ImportWithAssetTask(
    const FString& SourceFile,
    const FString& DestinationPath,
    const FString& AssetName,
    const bool bReplaceExisting,
    const FString& ImportKind,
    const FString& SkeletonAssetPath,
    const TSharedPtr<FJsonObject>& ImportSettings,
    TArray<UObject*>& OutImportedAssets,
    TSharedPtr<FJsonObject>& OutEffectiveImportSettings,
    FString& OutFailureReason)
{
    UAssetImportTask* Task = NewObject<UAssetImportTask>();
    Task->Filename = SourceFile;
    Task->DestinationPath = DestinationPath;
    Task->DestinationName = AssetName;
    Task->bReplaceExisting = bReplaceExisting;
    Task->bReplaceExistingSettings = bReplaceExisting;
    Task->bAutomated = true;
    Task->bAsync = false;
    Task->bSave = false;

    if (!ConfigureFbxImportTask(Task, ImportKind, SkeletonAssetPath, ImportSettings, OutEffectiveImportSettings, OutFailureReason))
    {
        return false;
    }

    const FString Extension = FPaths::GetExtension(SourceFile).ToLower();
    if (Extension == TEXT("wav") || Extension == TEXT("ogg") || Extension == TEXT("flac") || Extension == TEXT("aif") || Extension == TEXT("aiff"))
    {
        FModuleManager::Get().LoadModule(TEXT("BinkAudioDecoder"));
        FModuleManager::Get().LoadModule(TEXT("AudioFormatBink"));
    }

    FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
    if (IConsoleVariable* SyncToBrowserCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Interchange.FeatureFlags.Import.SyncToBrowser")))
    {
        SyncToBrowserCVar->Set(false, ECVF_SetByCode);
    }

    TArray<UAssetImportTask*> Tasks;
    Tasks.Add(Task);
    AssetToolsModule.Get().ImportAssetTasks(Tasks);

    TArray<FString> UnresolvedObjectPaths;
    for (const FString& ObjectPath : Task->ImportedObjectPaths)
    {
        UObject* ImportedObject = LoadObject<UObject>(nullptr, *ObjectPath);
        if (IsValid(ImportedObject))
        {
            OutImportedAssets.AddUnique(ImportedObject);
        }
        else
        {
            UnresolvedObjectPaths.Add(ObjectPath);
        }
    }

    // UE 5.7 Interchange imports can leave UAssetImportTask::AsyncResults in a
    // state where GetObjects() asserts in commandlets. ImportedObjectPaths is
    // the stable public result, with Result retained here only as a no-crash
    // fallback for legacy importers that do not populate paths.
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    for (const TObjectPtr<UObject>& ImportedObjectPtr : Task->Result)
    {
        UObject* ImportedObject = ImportedObjectPtr.Get();
        if (IsValid(ImportedObject))
        {
            OutImportedAssets.AddUnique(ImportedObject);
        }
    }
    PRAGMA_ENABLE_DEPRECATION_WARNINGS

    if (OutImportedAssets.IsEmpty())
    {
        if (!UnresolvedObjectPaths.IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("Unreal AssetImportTask returned object paths but they could not be loaded: %s"), *FString::Join(UnresolvedObjectPaths, TEXT(", ")));
        }
        else if (!Task->ImportedObjectPaths.IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("Unreal AssetImportTask returned object paths but they were not valid imported assets: %s"), *FString::Join(Task->ImportedObjectPaths, TEXT(", ")));
        }
        else
        {
            OutFailureReason = TEXT("Unreal AssetImportTask returned no imported object paths or legacy result objects");
        }
        return false;
    }

    return true;
}

TSharedRef<FJsonObject> ImportAssetsIntoSandbox(const TSharedPtr<FJsonObject>& Request)
{
    TSharedRef<FJsonObject> Result = MakeShared<FJsonObject>();
    Result->SetStringField(TEXT("schema_version"), SchemaVersion);
    Result->SetStringField(TEXT("mode"), TEXT("import_assets"));

    const TArray<TSharedPtr<FJsonValue>>* ImportArray = nullptr;
    if (!Request->TryGetArrayField(TEXT("imports"), ImportArray) || ImportArray == nullptr || ImportArray->Num() == 0)
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetNumberField(TEXT("error_count"), 1);
        TArray<TSharedPtr<FJsonValue>> Issues;
        AddIssue(Issues, TEXT("error"), TEXT("request.imports_empty"), TEXT("Request contains no imports"));
        Result->SetArrayField(TEXT("issues"), Issues);
        return Result;
    }

    TArray<TSharedPtr<FJsonValue>> ImportedGroups;
    TArray<TSharedPtr<FJsonValue>> Issues;
    TMap<FString, FString> RequestedPackageSources;
    int32 ImportedAssetCount = 0;
    int32 ErrorCount = 0;

    TArray<TSharedPtr<FJsonValue>> DuplicatePreflightGroups;
    TMap<FString, FString> PreflightPackageSources;
    int32 DuplicatePreflightErrorCount = 0;
    for (const TSharedPtr<FJsonValue>& ImportValue : *ImportArray)
    {
        TSharedPtr<FJsonObject> Import = ImportValue.IsValid() && ImportValue->Type == EJson::Object ? ImportValue->AsObject() : nullptr;
        if (!Import.IsValid())
        {
            continue;
        }

        FString SourceFile;
        FString DestinationPath;
        FString QuarantineId;
        FString ImportKind;
        FString SkeletonAssetPath;
        bool bReplaceExisting = false;
        Import->TryGetStringField(TEXT("source_file"), SourceFile);
        Import->TryGetStringField(TEXT("destination_path"), DestinationPath);
        Import->TryGetStringField(TEXT("quarantine_id"), QuarantineId);
        Import->TryGetStringField(TEXT("import_kind"), ImportKind);
        Import->TryGetStringField(TEXT("skeleton_asset"), SkeletonAssetPath);
        Import->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
        ImportKind = NormalizeImportKind(ImportKind);

        DestinationPath.TrimStartAndEndInline();
        while (DestinationPath.EndsWith(TEXT("/")))
        {
            DestinationPath.LeftChopInline(1);
        }

        if (SourceFile.IsEmpty() || !DestinationPath.StartsWith(TEXT("/Game/")))
        {
            continue;
        }

        FString AssetName = ObjectTools::SanitizeObjectName(FPaths::GetBaseFilename(SourceFile));
        if (AssetName.IsEmpty())
        {
            AssetName = TEXT("ImportedTexture");
        }

        const FString PackageName = DestinationPath / AssetName;
        FText PackageNameReason;
        if (!FPackageName::IsValidLongPackageName(PackageName, false, &PackageNameReason))
        {
            continue;
        }

        const FString PackageNameKey = PackageName.ToLower();
        if (const FString* FirstSourceFile = PreflightPackageSources.Find(PackageNameKey))
        {
            const FString FirstSourceFileText = *FirstSourceFile;
            TSharedRef<FJsonObject> Group = MakeShared<FJsonObject>();
            Group->SetStringField(TEXT("source_file"), SourceFile);
            Group->SetStringField(TEXT("destination_path"), DestinationPath);
            Group->SetStringField(TEXT("quarantine_id"), QuarantineId);
            Group->SetStringField(TEXT("import_kind"), ImportKind);
            if (!SkeletonAssetPath.IsEmpty())
            {
                Group->SetStringField(TEXT("skeleton_asset"), SkeletonAssetPath);
            }
            Group->SetBoolField(TEXT("replace_existing"), bReplaceExisting);
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), FString::Printf(TEXT("Multiple import entries resolve to the same destination package before import: %s"), *PackageName));
            Group->SetStringField(TEXT("duplicate_package"), PackageName);
            Group->SetStringField(TEXT("first_source_file_for_package"), FirstSourceFileText);
            DuplicatePreflightGroups.Add(JsonObjectValue(Group));
            AddIssue(
                Issues,
                TEXT("error"),
                TEXT("import.duplicate_destination_in_request"),
                FString::Printf(TEXT("Multiple source files in one import request resolve to the same destination package %s: %s and %s"), *PackageName, *FirstSourceFileText, *SourceFile));
            ++DuplicatePreflightErrorCount;
            continue;
        }
        PreflightPackageSources.Add(PackageNameKey, SourceFile);
    }

    if (DuplicatePreflightErrorCount > 0)
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetNumberField(TEXT("imported_asset_count"), 0);
        Result->SetNumberField(TEXT("error_count"), DuplicatePreflightErrorCount);
        Result->SetArrayField(TEXT("imports"), DuplicatePreflightGroups);
        Result->SetArrayField(TEXT("issues"), Issues);
        return Result;
    }

    for (const TSharedPtr<FJsonValue>& ImportValue : *ImportArray)
    {
        TSharedPtr<FJsonObject> Import = ImportValue.IsValid() && ImportValue->Type == EJson::Object ? ImportValue->AsObject() : nullptr;
        TSharedRef<FJsonObject> Group = MakeShared<FJsonObject>();
        if (!Import.IsValid())
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), TEXT("Import entry is not an object"));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.entry_invalid"), TEXT("Import entry is not an object"));
            ++ErrorCount;
            continue;
        }

        FString SourceFile;
        FString DestinationPath;
        FString QuarantineId;
        FString ImportKind;
        FString SkeletonAssetPath;
        bool bReplaceExisting = false;
        Import->TryGetStringField(TEXT("source_file"), SourceFile);
        Import->TryGetStringField(TEXT("destination_path"), DestinationPath);
        Import->TryGetStringField(TEXT("quarantine_id"), QuarantineId);
        Import->TryGetStringField(TEXT("import_kind"), ImportKind);
        Import->TryGetStringField(TEXT("skeleton_asset"), SkeletonAssetPath);
        Import->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
        const TSharedPtr<FJsonObject>* QuarantineMetadata = nullptr;
        const TSharedPtr<FJsonObject>* ImportSettings = nullptr;
        Import->TryGetObjectField(TEXT("quarantine_metadata"), QuarantineMetadata);
        Import->TryGetObjectField(TEXT("import_settings"), ImportSettings);
        ImportKind = NormalizeImportKind(ImportKind);

        Group->SetStringField(TEXT("source_file"), SourceFile);
        Group->SetStringField(TEXT("destination_path"), DestinationPath);
        Group->SetStringField(TEXT("quarantine_id"), QuarantineId);
        Group->SetStringField(TEXT("import_kind"), ImportKind);
        if (!SkeletonAssetPath.IsEmpty())
        {
            Group->SetStringField(TEXT("skeleton_asset"), SkeletonAssetPath);
        }
        Group->SetBoolField(TEXT("replace_existing"), bReplaceExisting);
        if (QuarantineMetadata != nullptr && QuarantineMetadata->IsValid())
        {
            Group->SetObjectField(TEXT("quarantine_metadata"), *QuarantineMetadata);
        }
        if (ImportSettings != nullptr && ImportSettings->IsValid())
        {
            Group->SetObjectField(TEXT("import_settings"), *ImportSettings);
        }

        if (!IFileManager::Get().FileExists(*SourceFile))
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), TEXT("Source file does not exist"));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.source_missing"), FString::Printf(TEXT("Source file does not exist: %s"), *SourceFile));
            ++ErrorCount;
            continue;
        }
        if (!DestinationPath.StartsWith(TEXT("/Game/")))
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), TEXT("Destination path must be under /Game"));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.destination_outside_game"), FString::Printf(TEXT("Destination path must be under /Game: %s"), *DestinationPath));
            ++ErrorCount;
            continue;
        }
        if (QuarantineId.IsEmpty())
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), TEXT("Import is missing quarantine_id"));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.quarantine_missing"), FString::Printf(TEXT("Import is missing quarantine_id for source file: %s"), *SourceFile));
            ++ErrorCount;
            continue;
        }

        DestinationPath.TrimStartAndEndInline();
        while (DestinationPath.EndsWith(TEXT("/")))
        {
            DestinationPath.LeftChopInline(1);
        }

        FString AssetName = ObjectTools::SanitizeObjectName(FPaths::GetBaseFilename(SourceFile));
        if (AssetName.IsEmpty())
        {
            AssetName = TEXT("ImportedTexture");
        }

        const FString PackageName = DestinationPath / AssetName;
        FText PackageNameReason;
        if (!FPackageName::IsValidLongPackageName(PackageName, false, &PackageNameReason))
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), FString::Printf(TEXT("Invalid destination package name: %s"), *PackageNameReason.ToString()));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.package_invalid"), FString::Printf(TEXT("Invalid destination package name for source file: %s"), *SourceFile));
            ++ErrorCount;
            continue;
        }

        const FString PackageNameKey = PackageName.ToLower();
        if (const FString* FirstSourceFile = RequestedPackageSources.Find(PackageNameKey))
        {
            const FString FirstSourceFileText = *FirstSourceFile;
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), FString::Printf(TEXT("Multiple import entries resolve to the same destination package: %s"), *PackageName));
            Group->SetStringField(TEXT("duplicate_package"), PackageName);
            Group->SetStringField(TEXT("first_source_file_for_package"), FirstSourceFileText);
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(
                Issues,
                TEXT("error"),
                TEXT("import.duplicate_destination_in_request"),
                FString::Printf(TEXT("Multiple source files in one import request resolve to the same destination package %s: %s and %s"), *PackageName, *FirstSourceFileText, *SourceFile));
            ++ErrorCount;
            continue;
        }
        RequestedPackageSources.Add(PackageNameKey, SourceFile);

        FString ExistingPackageFile;
        const bool bPackageExists = FPackageName::DoesPackageExist(PackageName, &ExistingPackageFile);
        if (!bReplaceExisting && bPackageExists)
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), FString::Printf(TEXT("Destination package already exists: %s"), *PackageName));
            ImportedGroups.Add(JsonObjectValue(Group));
            AddIssue(Issues, TEXT("error"), TEXT("import.destination_exists"), FString::Printf(TEXT("Destination package already exists: %s"), *PackageName));
            ++ErrorCount;
            continue;
        }

        TArray<UObject*> ImportedAssets;
        if (IsImageImportExtension(SourceFile))
        {
            Group->SetStringField(TEXT("import_method"), TEXT("FImageUtils::CreateTexture"));

            FImage SourceImage;
            if (!FImageUtils::LoadImage(*SourceFile, SourceImage) || SourceImage.GetNumPixels() <= 0)
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), TEXT("Source file is not a supported image import format or could not be decoded"));
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.decode_failed"), FString::Printf(TEXT("Source file could not be decoded by Unreal image utilities: %s"), *SourceFile));
                ++ErrorCount;
                continue;
            }

            UPackage* Package = bPackageExists ? LoadPackage(nullptr, *PackageName, LOAD_None) : CreatePackage(*PackageName);
            if (Package == nullptr)
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), TEXT("Failed to create destination package"));
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.package_create_failed"), FString::Printf(TEXT("Failed to create destination package: %s"), *PackageName));
                ++ErrorCount;
                continue;
            }
            Package->FullyLoad();

            UObject* ExistingObject = StaticFindObject(UObject::StaticClass(), Package, *AssetName);
            if (ExistingObject != nullptr && !bReplaceExisting)
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), FString::Printf(TEXT("Destination object already exists: %s.%s"), *PackageName, *AssetName));
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.destination_object_exists"), FString::Printf(TEXT("Destination object already exists: %s.%s"), *PackageName, *AssetName));
                ++ErrorCount;
                continue;
            }

            UTexture* Texture = nullptr;
            if (ExistingObject != nullptr)
            {
                Texture = Cast<UTexture>(ExistingObject);
                if (!IsValid(Texture))
                {
                    Group->SetStringField(TEXT("status"), TEXT("failed"));
                    Group->SetStringField(TEXT("reason"), TEXT("Destination object exists but is not a texture asset"));
                    ImportedGroups.Add(JsonObjectValue(Group));
                    AddIssue(Issues, TEXT("error"), TEXT("import.destination_type_mismatch"), FString::Printf(TEXT("Destination object exists but is not a texture asset: %s.%s"), *PackageName, *AssetName));
                    ++ErrorCount;
                    continue;
                }

                Texture->Modify();
                Texture->Source.Init(SourceImage);
                Texture->SetModernSettingsForNewOrChangedTexture();
                Texture->PostEditChange();
            }
            else
            {
                Texture = FImageUtils::CreateTexture(ETextureClass::TwoD, SourceImage, Package, AssetName, RF_Public | RF_Standalone, true);
            }

            if (!IsValid(Texture))
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), TEXT("Unreal failed to create a UTexture2D from the decoded source image"));
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.texture_create_failed"), FString::Printf(TEXT("Failed to create texture asset from source file: %s"), *SourceFile));
                ++ErrorCount;
                continue;
            }

            Texture->MarkPackageDirty();
            FAssetRegistryModule::AssetCreated(Texture);
            ImportedAssets.Add(Texture);
        }
        else
        {
            Group->SetStringField(TEXT("import_method"), TEXT("UAssetImportTask"));
            FString ImportFailureReason;
            TSharedPtr<FJsonObject> EffectiveImportSettings;
            if (!ImportWithAssetTask(SourceFile, DestinationPath, AssetName, bReplaceExisting, ImportKind, SkeletonAssetPath, ImportSettings != nullptr && ImportSettings->IsValid() ? *ImportSettings : nullptr, ImportedAssets, EffectiveImportSettings, ImportFailureReason))
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), ImportFailureReason);
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.asset_task_failed"), FString::Printf(TEXT("Unreal AssetImportTask failed for source file %s: %s"), *SourceFile, *ImportFailureReason));
                ++ErrorCount;
                continue;
            }
            if (EffectiveImportSettings.IsValid())
            {
                Group->SetObjectField(TEXT("effective_import_settings"), EffectiveImportSettings);
            }
        }

        TArray<UPackage*> PackagesToSave;
        TArray<TSharedPtr<FJsonValue>> ImportedAssetObjects;
        for (UObject* ImportedAsset : ImportedAssets)
        {
            EnsureAssetImportSourceFile(ImportedAsset, SourceFile);
            AppendImportedAssetRecord(ImportedAsset, PackagesToSave, ImportedAssetObjects);
        }

        const bool bSaved = PackagesToSave.Num() > 0 && UEditorLoadingAndSavingUtils::SavePackages(PackagesToSave, false);
        Group->SetArrayField(TEXT("imported_assets"), ImportedAssetObjects);
        Group->SetNumberField(TEXT("imported_asset_count"), ImportedAssetObjects.Num());
        Group->SetNumberField(TEXT("saved_package_count"), PackagesToSave.Num());
        Group->SetBoolField(TEXT("saved"), bSaved);

        if (ImportedAssetObjects.Num() == 0 || !bSaved)
        {
            Group->SetStringField(TEXT("status"), TEXT("failed"));
            Group->SetStringField(TEXT("reason"), ImportedAssetObjects.Num() == 0 ? TEXT("Unreal did not import any assets") : TEXT("Imported package save failed"));
            AddIssue(Issues, TEXT("error"), TEXT("import.failed"), FString::Printf(TEXT("Import failed for source file: %s"), *SourceFile));
            ++ErrorCount;
        }
        else
        {
            Group->SetStringField(TEXT("status"), TEXT("imported"));
            ImportedAssetCount += ImportedAssetObjects.Num();
        }
        ImportedGroups.Add(JsonObjectValue(Group));
    }

    Result->SetArrayField(TEXT("imports"), ImportedGroups);
    Result->SetNumberField(TEXT("import_group_count"), ImportedGroups.Num());
    Result->SetNumberField(TEXT("imported_asset_count"), ImportedAssetCount);
    Result->SetNumberField(TEXT("error_count"), ErrorCount);
    Result->SetArrayField(TEXT("issues"), Issues);
    Result->SetStringField(TEXT("status"), ErrorCount == 0 && ImportedAssetCount > 0 ? TEXT("completed") : TEXT("failed"));
    return Result;
}

TSharedRef<FJsonObject> BuildObservationBundle(const TSharedPtr<FJsonObject>& Request)
{
    TSharedRef<FJsonObject> Validation = BuildValidationReport(Request);
    TSharedRef<FJsonObject> Observation = MakeShared<FJsonObject>();
    Observation->SetStringField(TEXT("schema_version"), SchemaVersion);
    Observation->SetStringField(TEXT("mode"), TEXT("observe"));
    Observation->SetObjectField(TEXT("validation"), Validation);
    FString ValidationStatus;
    const bool bValidationPassed = Validation->TryGetStringField(TEXT("status"), ValidationStatus) && ValidationStatus == TEXT("passed");

    FString OutputDir;
    Request->TryGetStringField(TEXT("observation_output_dir"), OutputDir);

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);

    TArray<FString> AssetPaths;
    Request->TryGetStringArrayField(TEXT("assets"), AssetPaths);

    TArray<TSharedPtr<FJsonValue>> ThumbnailImages;
    TArray<TSharedPtr<FJsonValue>> VisualImages;
    int32 ThumbnailRenderedCount = 0;
    int32 VisualRenderedCount = 0;
    int32 VisualWarningCount = 0;
    int32 VisualFailedCount = 0;
    int32 AssetsWithVisuals = 0;
    for (const FString& AssetPath : AssetPaths)
    {
        FAssetData AssetData;
        UObject* Asset = LoadAssetFromPath(AssetRegistry, AssetPath, AssetData);
        const int32 VisualCountBeforeAsset = VisualImages.Num();

        TSharedRef<FJsonObject> ThumbnailImage = RenderObservationThumbnail(Asset, AssetData, OutputDir);
        FString ThumbnailStatus;
        if (ThumbnailImage->TryGetStringField(TEXT("status"), ThumbnailStatus) && ThumbnailStatus == TEXT("rendered"))
        {
            ++ThumbnailRenderedCount;
            VisualImages.Add(JsonObjectValue(ThumbnailImage));
        }
        ThumbnailImages.Add(JsonObjectValue(ThumbnailImage));

        if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(Asset))
        {
            AppendStaticMeshProjectionImages(StaticMesh, AssetData, OutputDir, VisualImages);
            AppendStaticMeshMaterialSlotImages(StaticMesh, AssetData, OutputDir, VisualImages);
            AppendStaticMeshUvImages(StaticMesh, AssetData, OutputDir, VisualImages);
            AppendStaticMeshLodProjectionImages(StaticMesh, AssetData, OutputDir, VisualImages);
            AppendStaticMeshNormalsTangentsImages(StaticMesh, AssetData, OutputDir, VisualImages);
            AppendStaticMeshCollisionImages(StaticMesh, AssetData, OutputDir, VisualImages);
        }
        else if (UTexture2D* Texture = Cast<UTexture2D>(Asset))
        {
            VisualImages.Add(JsonObjectValue(RenderTextureSourcePreview(Texture, AssetData, OutputDir)));
        }
        else if (USoundWave* SoundWave = Cast<USoundWave>(Asset))
        {
            VisualImages.Add(JsonObjectValue(RenderSoundWaveformPreview(SoundWave, AssetData, OutputDir)));
            VisualImages.Add(JsonObjectValue(RenderSoundSpectrogramPreview(SoundWave, AssetData, OutputDir)));
        }
        else if (UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset))
        {
            AppendMaterialObservationImages(MaterialInterface, AssetData, OutputDir, VisualImages);
        }
        else if (UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset))
        {
            AppendNiagaraObservationImages(NiagaraSystem, AssetData, OutputDir, VisualImages);
        }
        else if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Asset))
        {
            AppendSkeletalMeshObservationImages(SkeletalMesh, AssetData, OutputDir, VisualImages);
        }
        else if (UAnimSequence* Sequence = Cast<UAnimSequence>(Asset))
        {
            AppendAnimationPoseObservationImages(Sequence, AssetData, OutputDir, AssetRegistry, VisualImages);
        }
        else if (Cast<UControlRigBlueprint>(Asset))
        {
            AppendControlRigObservationImages(Asset, AssetData, OutputDir, VisualImages);
        }
        else if (DomainForAsset(Asset) == TEXT("widgets_ui"))
        {
            AppendWidgetRenderedPreviewImages(Asset, AssetData, OutputDir, VisualImages);
        }

        bool bAssetHasVisual = false;
        for (int32 Index = VisualCountBeforeAsset; Index < VisualImages.Num(); ++Index)
        {
            TSharedPtr<FJsonObject> VisualImage = VisualImages[Index].IsValid() && VisualImages[Index]->Type == EJson::Object ? VisualImages[Index]->AsObject() : nullptr;
            FString VisualStatus;
            if (VisualImage.IsValid() && VisualImage->TryGetStringField(TEXT("status"), VisualStatus) && VisualStatus == TEXT("rendered"))
            {
                ++VisualRenderedCount;
                bAssetHasVisual = true;
            }
            else if (VisualImage.IsValid() && VisualImage->TryGetStringField(TEXT("status"), VisualStatus) && VisualStatus == TEXT("rendered_with_warnings"))
            {
                ++VisualRenderedCount;
                ++VisualWarningCount;
                bAssetHasVisual = true;
            }
            else if (VisualImage.IsValid() && VisualImage->TryGetStringField(TEXT("status"), VisualStatus) && VisualStatus == TEXT("failed"))
            {
                ++VisualFailedCount;
            }
        }
        if (bAssetHasVisual)
        {
            ++AssetsWithVisuals;
        }
    }

    Observation->SetStringField(TEXT("observation_output_dir"), OutputDir);
    Observation->SetArrayField(TEXT("thumbnail_images"), ThumbnailImages);
    Observation->SetNumberField(TEXT("thumbnail_image_count"), ThumbnailImages.Num());
    Observation->SetNumberField(TEXT("thumbnail_rendered_count"), ThumbnailRenderedCount);
    Observation->SetArrayField(TEXT("visual_images"), VisualImages);
    Observation->SetNumberField(TEXT("visual_image_count"), VisualImages.Num());
    Observation->SetNumberField(TEXT("visual_rendered_count"), VisualRenderedCount);
    Observation->SetNumberField(TEXT("visual_warning_count"), VisualWarningCount);
    Observation->SetNumberField(TEXT("visual_failed_count"), VisualFailedCount);
    Observation->SetNumberField(TEXT("assets_with_visuals"), AssetsWithVisuals);
    const bool bAllAssetsHaveVisuals = AssetsWithVisuals == AssetPaths.Num() && AssetsWithVisuals > 0;
    Observation->SetStringField(TEXT("visual_status"), VisualFailedCount > 0 ? (VisualRenderedCount > 0 ? TEXT("partial") : TEXT("failed")) : (bAllAssetsHaveVisuals ? (VisualWarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : TEXT("partial")));
    FString ObservationStatus = TEXT("observation_bundle_ready");
    FString ObservationStatusReason = TEXT("Validation passed and every requested asset produced rendered visual evidence.");
    if (!bValidationPassed)
    {
        ObservationStatus = TEXT("failed");
        ObservationStatusReason = FString::Printf(TEXT("Validation status is '%s'; observation bundles cannot pass with validation errors, waivers, or unknowns."), *ValidationStatus);
    }
    else if (VisualFailedCount > 0)
    {
        ObservationStatus = TEXT("failed");
        ObservationStatusReason = FString::Printf(TEXT("%d visual evidence item(s) failed to render."), VisualFailedCount);
    }
    else if (!bAllAssetsHaveVisuals)
    {
        ObservationStatus = TEXT("failed");
        ObservationStatusReason = FString::Printf(TEXT("%d of %d requested asset(s) produced rendered visual evidence."), AssetsWithVisuals, AssetPaths.Num());
    }
    else if (VisualWarningCount > 0)
    {
        ObservationStatus = TEXT("observation_bundle_ready_with_warnings");
        ObservationStatusReason = FString::Printf(TEXT("All requested assets produced rendered visual evidence, with %d warning visual(s)."), VisualWarningCount);
    }
    Observation->SetStringField(TEXT("status"), ObservationStatus);
    Observation->SetStringField(TEXT("status_reason"), ObservationStatusReason);
    Observation->SetStringField(TEXT("visual_reason"), TEXT("The commandlet writes visual evidence from real UE asset data. It rejects blank editor thumbnails, renders static mesh front/back/left/right/top/bottom/three-quarter wire projections, filled LOD0 material-slot assignment projections from FMeshDescription polygon groups and UStaticMesh material slots, UV layouts, render-data LOD projections, normal/tangent vector projections, and simple-collision projections, writes texture source previews, renders SoundWave imported-PCM waveform and spectrogram previews, renders material graph diagrams from UMaterial editor expressions/root inputs, renders material instance scalar/vector/texture override summaries, renders Niagara emitter/renderer/material/spawn/bounds summary diagrams from UNiagaraSystem data, renders skeletal reference skeleton projections, writes skin-weight influence histograms from LOD0 soft vertices, renders per-dominant-bone LOD0 skin-weight heatmap projections from InfluenceBones/InfluenceWeights to expose weight-paint distribution visually, renders animation start/mid/end pose skeleton projections from UAnimSequence.GetBoneTransform, renders filled material-slot CPU-skinned animation projections with wire overlays from imported skeletal mesh LOD0 soft vertices, section material indices, material slots, and index buffers when a compatible skeletal mesh is available, and renders Control Rig Blueprint hierarchy/runtime forward-solve projections from URigHierarchy global transforms. Widget Blueprint pixel renders require live Unreal Editor runtime because commandlet runtime does not initialize Slate; use observe --runtime editor for UMG FWidgetRenderer 720p and 1080p renders. Live-authored Niagara systems should also use observe --runtime editor when commandlet validation reports the documented zero-handle/inner-emitter mismatch. Live animation observation adds explicit start/mid/end lit preview-scene frames through a real USkeletalMeshComponent single-node playback path. Viewport-only overlays such as interactive Persona tab control, interactive LOD switching, playback listening, and before/after comparisons remain listed as required views when the asset class needs deeper editor review."));
    TArray<FString> RequiredViews = {
        TEXT("front"),
        TEXT("back"),
        TEXT("left"),
        TEXT("right"),
        TEXT("top"),
        TEXT("bottom"),
        TEXT("three_quarter"),
        TEXT("wireframe"),
        TEXT("collision"),
        TEXT("normals_tangents"),
        TEXT("lod"),
        TEXT("uv"),
        TEXT("material_slots"),
        TEXT("material_graph"),
        TEXT("material_instance_parameters"),
        TEXT("waveform"),
        TEXT("spectrogram"),
        TEXT("niagara_system_summary"),
        TEXT("niagara_emitters_renderers_spawn"),
        TEXT("skeleton"),
        TEXT("skin_weights"),
        TEXT("skin_weight_heatmaps"),
        TEXT("animation_pose"),
        TEXT("animation_skinned_mesh"),
        TEXT("control_rig_hierarchy"),
        TEXT("control_rig_runtime_pose")
    };
    Observation->SetArrayField(TEXT("required_visual_views"), ToJsonStringArray(RequiredViews));
    return Observation;
}

} // namespace CodexAssetAutomation::CommandletPrivate
