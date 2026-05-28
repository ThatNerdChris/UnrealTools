    }
    return Object;
}

TSharedRef<FJsonObject> BuildCapabilityObject()
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("tool"), TEXT("CodexAssetAutomationCommandlet"));
    Object->SetStringField(TEXT("schema_version"), SchemaVersion);
    Object->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Object->SetBoolField(TEXT("direct_ue_migrate_packages"), true);
    Object->SetBoolField(TEXT("uses_live_uefn_python_bridge"), false);
    Object->SetNumberField(TEXT("uefn_static_mesh_vertex_limit"), UefnStaticMeshVertexLimit);
    Object->SetStringField(TEXT("asset_tools_migration_api"), TEXT("IAssetTools::MigratePackages"));
    Object->SetBoolField(TEXT("generic_asset_import_task"), true);
    Object->SetBoolField(TEXT("image_texture_import"), true);
    Object->SetBoolField(TEXT("texture_settings_repair"), true);
    Object->SetBoolField(TEXT("fbx_static_mesh_import"), true);
    Object->SetBoolField(TEXT("fbx_skeletal_mesh_import"), true);
    Object->SetBoolField(TEXT("fbx_animation_import_requires_skeleton"), true);
    Object->SetBoolField(TEXT("audio_import_via_unreal_factories"), true);
    Object->SetStringField(TEXT("live_editor_authoring_runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetBoolField(TEXT("material_authoring"), true);
    Object->SetBoolField(TEXT("material_authoring_commandlet"), false);
    Object->SetBoolField(TEXT("material_authoring_live_editor"), true);
    Object->SetStringField(TEXT("material_authoring_status"), TEXT("production supported through the tested live UE editor runtime; commandlet runtime is blocked because UE 5.7 commandlet-created material graphs do not survive fresh reload"));
    Object->SetBoolField(TEXT("material_instance_authoring"), true);
    Object->SetBoolField(TEXT("material_instance_authoring_commandlet"), false);
    Object->SetBoolField(TEXT("material_instance_authoring_live_editor"), true);
    Object->SetStringField(TEXT("material_instance_authoring_status"), TEXT("production supported through the tested live UE editor runtime with parent dependency planning/export; commandlet parent material graph authoring remains blocked"));
    Object->SetBoolField(TEXT("material_function_authoring"), true);
    Object->SetBoolField(TEXT("material_function_authoring_commandlet"), false);
    Object->SetBoolField(TEXT("material_function_authoring_live_editor"), true);
    Object->SetBoolField(TEXT("material_function_live_editor_fresh_reload_validation"), true);
    Object->SetBoolField(TEXT("material_function_commandlet_graph_validation"), false);
    Object->SetBoolField(TEXT("material_function_export_ready"), false);
    Object->SetStringField(TEXT("material_function_authoring_status"), TEXT("production supported through the tested live UE editor runtime with separate live-editor reload validation; commandlet graph validation is blocked because UE 5.7 commandlets expose empty material-function graphs even for stock engine functions; direct host export to UEFN Content is proven; export-ready remains false until UEFN Python ingestion loads generated material-function packages"));
    Object->SetBoolField(TEXT("widget_blueprint_authoring"), true);
    Object->SetBoolField(TEXT("niagara_system_authoring"), true);
    Object->SetStringField(TEXT("niagara_system_authoring_status"), TEXT("empty Niagara systems author through UE commandlets; non-empty stateless sprite systems are supported through the tested live UE editor runtime; commandlet non-empty emitter persistence is blocked in UE 5.7 save/reload tests"));
    Object->SetBoolField(TEXT("niagara_non_empty_emitter_authoring"), true);
    Object->SetBoolField(TEXT("niagara_non_empty_emitter_authoring_commandlet"), false);
    Object->SetBoolField(TEXT("niagara_non_empty_stateless_sprite_authoring_live_editor"), true);
    Object->SetBoolField(TEXT("control_rig_blueprint_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_expected_set_transform_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_source_fk_control_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_modular_source_skeleton_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_rigvm_graph_inspector"), true);
    Object->SetStringField(TEXT("control_rig_authoring_status"), TEXT("source-skeleton Control Rig Blueprints, source-backed FK custom-control fixtures, source-backed modular Control Rig Blueprints, and Codex-authored FRigUnit_SetTransform root/named-bone solve fixtures are supported through UE commandlets with runtime pose validation and RigVM graph/control inspection; arbitrary production rig graphs, module graph assembly, and gameplay integration need targeted fixtures"));

    TSharedPtr<FJsonObject> LibraryCaps = ParseJsonObjectString(UCodexAssetAutomationBPLibrary::GetPluginCapabilityJson());
    if (LibraryCaps.IsValid())
    {
        Object->SetObjectField(TEXT("validator_capabilities"), LibraryCaps.ToSharedRef());
    }

    TArray<FString> Domains = {
        TEXT("static_meshes"),
        TEXT("textures"),
        TEXT("materials"),
        TEXT("material_instances"),
        TEXT("material_functions"),
        TEXT("skeletal_meshes"),
        TEXT("animations"),
        TEXT("control_rig"),
        TEXT("niagara_vfx"),
        TEXT("audio"),
        TEXT("widgets_ui")
    };
    Object->SetArrayField(TEXT("validated_domains"), ToJsonStringArray(Domains));
    return Object;
}

TSharedRef<FJsonObject> BuildValidationReport(const TSharedPtr<FJsonObject>& Request)
{
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);
    AssetRegistry.WaitForCompletion();

    TArray<FString> AssetPaths;
    Request->TryGetStringArrayField(TEXT("assets"), AssetPaths);

    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("schema_version"), SchemaVersion);
    Report->SetStringField(TEXT("mode"), TEXT("validate"));
    Report->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Report->SetBoolField(TEXT("unknown_is_pass"), false);

    TArray<TSharedPtr<FJsonValue>> AssetReports;
    TArray<TSharedPtr<FJsonValue>> GlobalIssues;
    TArray<FName> RootPackages;
    int32 ErrorCount = 0;
    int32 WarningCount = 0;
    int32 WaiverCount = 0;

    for (const FString& AssetPath : AssetPaths)
    {
        TSharedRef<FJsonObject> AssetObject = MakeShared<FJsonObject>();
        AssetObject->SetStringField(TEXT("requested_path"), AssetPath);

        FAssetData AssetData;
        UObject* Asset = LoadAssetFromPath(AssetRegistry, AssetPath, AssetData);
        if (!IsValid(Asset))
        {
            AssetObject->SetStringField(TEXT("status"), TEXT("failed"));
            AssetObject->SetBoolField(TEXT("ready"), false);
            TArray<TSharedPtr<FJsonValue>> Issues;
            AddIssue(Issues, TEXT("error"), TEXT("asset.load_failed"), TEXT("Asset could not be resolved or loaded"));
            AssetObject->SetArrayField(TEXT("issues"), Issues);
            ++ErrorCount;
            AssetReports.Add(JsonObjectValue(AssetObject));
            continue;
        }

        const FString PackageName = AssetData.IsValid() ? AssetData.PackageName.ToString() : NormalizePackageName(AssetPath);
        RootPackages.AddUnique(FName(*PackageName));
        AssetObject->SetStringField(TEXT("package"), PackageName);
        AssetObject->SetStringField(TEXT("object_path"), Asset->GetPathName());
        AssetObject->SetStringField(TEXT("asset_class"), Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
        AssetObject->SetStringField(TEXT("domain"), DomainForAsset(Asset));

        TSharedPtr<FJsonObject> DomainReport = BuildDomainReport(Asset);
        TArray<TSharedPtr<FJsonValue>> Issues;
        AddPolicyFindings(DomainReport, Issues);
        int32 AssetErrorCount = 0;
        int32 AssetWarningCount = 0;
        int32 AssetWaiverCount = 0;
        for (const TSharedPtr<FJsonValue>& IssueValue : Issues)
        {
            TSharedPtr<FJsonObject> Issue = IssueValue.IsValid() && IssueValue->Type == EJson::Object ? IssueValue->AsObject() : nullptr;
            const FString Severity = Issue.IsValid() ? Issue->GetStringField(TEXT("severity")) : FString();
            if (Severity == TEXT("error"))
            {
                ++ErrorCount;
                ++AssetErrorCount;
            }
            else if (Severity == TEXT("warning"))
            {
                ++WarningCount;
                ++AssetWarningCount;
            }
            else if (Severity == TEXT("waiver_required"))
            {
                ++WaiverCount;
                ++AssetWaiverCount;
            }
        }

        AssetObject->SetStringField(TEXT("status"), AssetErrorCount > 0 ? TEXT("failed") : (AssetWaiverCount > 0 ? TEXT("waiver_required") : TEXT("checked")));
        AssetObject->SetBoolField(TEXT("ready"), AssetErrorCount == 0 && AssetWaiverCount == 0);
        AssetObject->SetNumberField(TEXT("error_count"), AssetErrorCount);
        AssetObject->SetNumberField(TEXT("warning_count"), AssetWarningCount);
        AssetObject->SetNumberField(TEXT("waiver_required_count"), AssetWaiverCount);
        AssetObject->SetArrayField(TEXT("issues"), Issues);
        if (DomainReport.IsValid())
        {
            AssetObject->SetObjectField(TEXT("domain_report"), DomainReport.ToSharedRef());
        }
        AssetReports.Add(JsonObjectValue(AssetObject));
    }

    if (AssetPaths.IsEmpty())
    {
        AddIssue(GlobalIssues, TEXT("error"), TEXT("request.assets_empty"), TEXT("Request contains no assets"));
        ++ErrorCount;
    }

    TArray<FName> DependencyPackages;
    TArray<FName> ExternalPackages;
    GatherDependencyClosure(AssetRegistry, RootPackages, DependencyPackages, ExternalPackages);

    Report->SetStringField(TEXT("status"), ErrorCount == 0 && WaiverCount == 0 ? TEXT("passed") : (ErrorCount == 0 ? TEXT("waiver_required") : TEXT("failed")));
    Report->SetBoolField(TEXT("ready"), ErrorCount == 0 && WaiverCount == 0);
    Report->SetNumberField(TEXT("error_count"), ErrorCount);
    Report->SetNumberField(TEXT("warning_count"), WarningCount);
    Report->SetNumberField(TEXT("waiver_required_count"), WaiverCount);
    Report->SetArrayField(TEXT("global_issues"), GlobalIssues);
    Report->SetArrayField(TEXT("assets"), AssetReports);
    Report->SetArrayField(TEXT("root_packages"), ToJsonNameArray(RootPackages));
    Report->SetArrayField(TEXT("dependency_packages"), ToJsonNameArray(DependencyPackages));
    Report->SetArrayField(TEXT("external_dependency_packages"), ToJsonNameArray(ExternalPackages));
    return Report;
}

void GatherBlockingIssueCodesFromJsonValue(const TSharedPtr<FJsonValue>& Value, TArray<FString>& OutCodes)
{
    if (!Value.IsValid())
    {
        return;
    }

    const TSharedPtr<FJsonObject>* ObjectPtr = nullptr;
    if (Value->TryGetObject(ObjectPtr) && ObjectPtr && ObjectPtr->IsValid())
    {
        FString Severity;
        FString Code;
        if ((*ObjectPtr)->TryGetStringField(TEXT("severity"), Severity)
            && (*ObjectPtr)->TryGetStringField(TEXT("code"), Code)
            && (Severity.Equals(TEXT("error"), ESearchCase::IgnoreCase)
                || Severity.Equals(TEXT("waiver_required"), ESearchCase::IgnoreCase)))
        {
            OutCodes.Add(Code);
        }

        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*ObjectPtr)->Values)
        {
            GatherBlockingIssueCodesFromJsonValue(Pair.Value, OutCodes);
        }
        return;
    }

    const TArray<TSharedPtr<FJsonValue>>* ArrayPtr = nullptr;
    if (Value->TryGetArray(ArrayPtr) && ArrayPtr)
    {
        for (const TSharedPtr<FJsonValue>& Item : *ArrayPtr)
        {
            GatherBlockingIssueCodesFromJsonValue(Item, OutCodes);
        }
    }
}

TArray<FString> GatherBlockingIssueCodes(const TSharedRef<FJsonObject>& Object)
{
    TArray<FString> Codes;
    GatherBlockingIssueCodesFromJsonValue(JsonObjectValue(Object), Codes);
    return Codes;
}

bool IsAllowedLiveEditorValidationOverrideCode(
    const FString& Code,
    const bool bHasMaterialGraphBlindSpot,
    const bool bHasMaterialFunctionCommandletGraphBlindSpot,
    const bool bHasNiagaraEmitterHandleBlindSpot)
{
    if (Code.Equals(TEXT("material.graph_empty"), ESearchCase::IgnoreCase))
    {
        return true;
    }
    if (Code.Equals(TEXT("material_function.graph_empty"), ESearchCase::IgnoreCase)
        || Code.Equals(TEXT("material_function.graph_unavailable"), ESearchCase::IgnoreCase)
        || Code.Equals(TEXT("material_function.graph_missing"), ESearchCase::IgnoreCase))
    {
        return true;
    }
    if (Code.Equals(TEXT("niagara.emitter_handles_empty_with_inner_emitters"), ESearchCase::IgnoreCase))
    {
        return true;
    }

    return (bHasMaterialGraphBlindSpot
            && (Code.Equals(TEXT("material.compile_status"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("validation.unknown_fields"), ESearchCase::IgnoreCase)))
        || (bHasMaterialFunctionCommandletGraphBlindSpot
            && (Code.Equals(TEXT("material_function.validation_status"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("material_function.output_missing"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("material_function.layer_blend_inputs_missing"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("validation.failed_fields"), ESearchCase::IgnoreCase)))
        || (bHasNiagaraEmitterHandleBlindSpot
            && Code.Equals(TEXT("validation.failed_fields"), ESearchCase::IgnoreCase));
}

void CopyValidationPackageArrayField(const TSharedRef<FJsonObject>& Source, const FString& FieldName, const TSharedRef<FJsonObject>& Destination)
{
    TArray<FString> Values;
    if (Source->TryGetStringArrayField(FieldName, Values))
    {
        Destination->SetArrayField(FieldName, ToJsonStringArray(Values));
    }
}

bool TryBuildEffectiveValidationOverride(
    const TSharedPtr<FJsonObject>& Request,
    const TSharedRef<FJsonObject>& CommandletValidation,
    TSharedPtr<FJsonObject>& OutEffectiveValidation,
    TSharedPtr<FJsonObject>& OutOverrideEvidence)
{
    const TSharedPtr<FJsonObject>* OverrideWrapper = nullptr;
    if (!Request.IsValid() || !Request->TryGetObjectField(TEXT("validation_override"), OverrideWrapper) || !OverrideWrapper || !OverrideWrapper->IsValid())
    {
        return false;
    }

    FString WrapperStatus;
    FString Runtime;
    if (!(*OverrideWrapper)->TryGetStringField(TEXT("status"), WrapperStatus)
        || !WrapperStatus.Equals(TEXT("accepted"), ESearchCase::IgnoreCase)
        || !(*OverrideWrapper)->TryGetStringField(TEXT("runtime"), Runtime)
        || !Runtime.Equals(TEXT("live_unreal_editor_python"), ESearchCase::IgnoreCase))
    {
        return false;
    }

    const TSharedPtr<FJsonObject>* ValidationObject = nullptr;
    if (!(*OverrideWrapper)->TryGetObjectField(TEXT("validation"), ValidationObject) || !ValidationObject || !ValidationObject->IsValid())
    {
        return false;
    }

    FString ValidationStatus;
    bool bReady = false;
    bool bUnknownIsPass = true;
    double ErrorCount = 0.0;
    double WaiverCount = 0.0;
    (*ValidationObject)->TryGetStringField(TEXT("status"), ValidationStatus);
    (*ValidationObject)->TryGetBoolField(TEXT("ready"), bReady);
    (*ValidationObject)->TryGetBoolField(TEXT("unknown_is_pass"), bUnknownIsPass);
    (*ValidationObject)->TryGetNumberField(TEXT("error_count"), ErrorCount);
    (*ValidationObject)->TryGetNumberField(TEXT("waiver_required_count"), WaiverCount);
    if (!ValidationStatus.Equals(TEXT("passed"), ESearchCase::IgnoreCase) || !bReady || bUnknownIsPass || ErrorCount > 0.0 || WaiverCount > 0.0)
    {
        return false;
    }

    const TArray<FString> BlockingCodes = GatherBlockingIssueCodes(CommandletValidation);
    const bool bHasMaterialGraphBlindSpot = BlockingCodes.ContainsByPredicate(
        [](const FString& Code)
        {
            return Code.Equals(TEXT("material.graph_empty"), ESearchCase::IgnoreCase);
        });
    const bool bHasMaterialFunctionCommandletGraphBlindSpot = BlockingCodes.ContainsByPredicate(
        [](const FString& Code)
        {
            return Code.Equals(TEXT("material_function.graph_empty"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("material_function.graph_unavailable"), ESearchCase::IgnoreCase)
                || Code.Equals(TEXT("material_function.graph_missing"), ESearchCase::IgnoreCase);
        });
    const bool bHasNiagaraEmitterHandleBlindSpot = BlockingCodes.ContainsByPredicate(
        [](const FString& Code)
        {
            return Code.Equals(TEXT("niagara.emitter_handles_empty_with_inner_emitters"), ESearchCase::IgnoreCase);
        });
    for (const FString& Code : BlockingCodes)
    {
        if (!IsAllowedLiveEditorValidationOverrideCode(Code, bHasMaterialGraphBlindSpot, bHasMaterialFunctionCommandletGraphBlindSpot, bHasNiagaraEmitterHandleBlindSpot))
        {
            return false;
        }
    }

    TSharedPtr<FJsonObject> Effective = CloneJsonObject(ValidationObject->ToSharedRef());
    if (!Effective.IsValid())
    {
        return false;
    }

    CopyValidationPackageArrayField(CommandletValidation, TEXT("root_packages"), Effective.ToSharedRef());
    CopyValidationPackageArrayField(CommandletValidation, TEXT("dependency_packages"), Effective.ToSharedRef());
    CopyValidationPackageArrayField(CommandletValidation, TEXT("external_dependency_packages"), Effective.ToSharedRef());
    Effective->SetStringField(TEXT("dependency_source"), TEXT("commandlet_plan_validation"));
    Effective->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_python"));
    Effective->SetBoolField(TEXT("commandlet_validation_overridden"), BlockingCodes.Num() > 0);
    Effective->SetArrayField(TEXT("accepted_commandlet_blocking_issue_codes"), ToJsonStringArray(BlockingCodes));

    TSharedPtr<FJsonObject> Evidence = CloneJsonObject((*OverrideWrapper).ToSharedRef());
    if (!Evidence.IsValid())
    {
        Evidence = MakeShared<FJsonObject>();
        Evidence->SetStringField(TEXT("status"), TEXT("accepted"));
        Evidence->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_python"));
    }
    Evidence->SetStringField(TEXT("applied_by"), TEXT("CodexAssetAutomationCommandlet"));
    Evidence->SetArrayField(TEXT("acceptedCommandletBlockingIssueCodes"), ToJsonStringArray(BlockingCodes));

    OutEffectiveValidation = Effective;
    OutOverrideEvidence = Evidence;
    return true;
}

TSharedRef<FJsonObject> BuildPlanReport(const TSharedPtr<FJsonObject>& Request)
{
    TSharedRef<FJsonObject> CommandletValidation = BuildValidationReport(Request);
    TSharedPtr<FJsonObject> EffectiveValidation = CommandletValidation;
    TSharedPtr<FJsonObject> AppliedValidationOverride;
    const bool bAppliedValidationOverride = TryBuildEffectiveValidationOverride(Request, CommandletValidation, EffectiveValidation, AppliedValidationOverride);

    FString DestinationContentPath;
    Request->TryGetStringField(TEXT("destination_content_path"), DestinationContentPath);
    DestinationContentPath = FPaths::ConvertRelativePathToFull(DestinationContentPath);
    FPaths::NormalizeDirectoryName(DestinationContentPath);

    TSharedRef<FJsonObject> Plan = MakeShared<FJsonObject>();
    Plan->SetStringField(TEXT("schema_version"), SchemaVersion);
    Plan->SetStringField(TEXT("mode"), TEXT("plan_export"));
    Plan->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Plan->SetStringField(TEXT("destination_content_path"), DestinationContentPath);
    Plan->SetBoolField(TEXT("destination_exists"), IFileManager::Get().DirectoryExists(*DestinationContentPath));
    Plan->SetBoolField(TEXT("direct_ue_migrate_packages"), true);
    Plan->SetStringField(TEXT("migration_api"), TEXT("IAssetTools::MigratePackages"));
    Plan->SetObjectField(TEXT("validation"), EffectiveValidation.ToSharedRef());
    if (bAppliedValidationOverride)
    {
        Plan->SetObjectField(TEXT("commandlet_validation_baseline"), CommandletValidation);
        if (AppliedValidationOverride.IsValid())
        {
            Plan->SetObjectField(TEXT("validation_override"), AppliedValidationOverride.ToSharedRef());
        }
    }

    TArray<FString> PackageStrings;
    CommandletValidation->TryGetStringArrayField(TEXT("dependency_packages"), PackageStrings);
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);

    TArray<TSharedPtr<FJsonValue>> PackageFiles;
    TArray<TSharedPtr<FJsonValue>> Conflicts;
    for (const FString& PackageString : PackageStrings)
    {
        TSharedRef<FJsonObject> PackageFile = PackageFileObject(AssetRegistry, FName(*PackageString), DestinationContentPath);
        bool bDestinationExists = false;
        PackageFile->TryGetBoolField(TEXT("destination_exists"), bDestinationExists);
        if (bDestinationExists)
        {
            Conflicts.Add(JsonObjectValue(PackageFile));
        }
        PackageFiles.Add(JsonObjectValue(PackageFile));
    }

    Plan->SetArrayField(TEXT("package_files"), PackageFiles);
    Plan->SetArrayField(TEXT("conflicts"), Conflicts);
    Plan->SetNumberField(TEXT("package_file_count"), PackageFiles.Num());
    Plan->SetNumberField(TEXT("conflict_count"), Conflicts.Num());
    FString ConflictPolicy = TEXT("skip");
    Request->TryGetStringField(TEXT("conflict_policy"), ConflictPolicy);
    Plan->SetStringField(TEXT("conflict_policy"), ConflictPolicy);
    bool bValidationReady = false;
    EffectiveValidation->TryGetBoolField(TEXT("ready"), bValidationReady);
    Plan->SetBoolField(TEXT("ready"), bValidationReady && IFileManager::Get().DirectoryExists(*DestinationContentPath));
    Plan->SetStringField(TEXT("status"), Plan->GetBoolField(TEXT("ready")) ? TEXT("ready_for_approval") : TEXT("blocked"));
    return Plan;
}

TSharedRef<FJsonObject> ExecuteExport(const TSharedPtr<FJsonObject>& Request)
{
    TSharedRef<FJsonObject> Plan = BuildPlanReport(Request);
    TSharedRef<FJsonObject> Result = MakeShared<FJsonObject>();
    Result->SetStringField(TEXT("schema_version"), SchemaVersion);
    Result->SetStringField(TEXT("mode"), TEXT("execute_export"));
    Result->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Result->SetObjectField(TEXT("plan"), Plan);

    bool bApproved = false;
    Request->TryGetBoolField(TEXT("approved"), bApproved);
    if (!bApproved)
    {
        Result->SetStringField(TEXT("status"), TEXT("blocked"));
        Result->SetStringField(TEXT("reason"), TEXT("Request is not marked approved by the host approval gate"));
        return Result;
    }

    FString DestinationContentPath;
    Request->TryGetStringField(TEXT("destination_content_path"), DestinationContentPath);
    DestinationContentPath = FPaths::ConvertRelativePathToFull(DestinationContentPath);
    FPaths::NormalizeDirectoryName(DestinationContentPath);
    if (!IFileManager::Get().DirectoryExists(*DestinationContentPath))
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetStringField(TEXT("reason"), TEXT("Destination content path does not exist"));
        return Result;
    }

    const TSharedPtr<FJsonObject>* Validation = nullptr;
    if (Plan->TryGetObjectField(TEXT("validation"), Validation) && Validation && Validation->IsValid())
    {
        bool bAllowWaivers = false;
        Request->TryGetBoolField(TEXT("allow_waivers"), bAllowWaivers);
        const bool bReady = (*Validation)->GetBoolField(TEXT("ready"));
        double ErrorCount = 0.0;
        double WaiverCount = 0.0;
        (*Validation)->TryGetNumberField(TEXT("error_count"), ErrorCount);
        (*Validation)->TryGetNumberField(TEXT("waiver_required_count"), WaiverCount);
        if (ErrorCount > 0.0 || (!bReady && (!bAllowWaivers || WaiverCount <= 0.0)))
        {
            Result->SetStringField(TEXT("status"), TEXT("blocked"));
            Result->SetStringField(TEXT("reason"), TEXT("Validation is not export-ready"));
            return Result;
        }
    }

    TArray<FString> RootPackageStrings;
    const TSharedPtr<FJsonObject>* RootValidation = nullptr;
    if (Plan->TryGetObjectField(TEXT("validation"), RootValidation) && RootValidation && RootValidation->IsValid())
    {
        (*RootValidation)->TryGetStringArrayField(TEXT("root_packages"), RootPackageStrings);
    }
    if (RootPackageStrings.IsEmpty())
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetStringField(TEXT("reason"), TEXT("No root packages were available to migrate"));
        return Result;
    }

    TArray<FName> RootPackages;
    RootPackages.Reserve(RootPackageStrings.Num());
    for (const FString& RootPackageString : RootPackageStrings)
    {
        RootPackages.Add(FName(*RootPackageString));
    }

    FString ConflictPolicy = TEXT("skip");
    Request->TryGetStringField(TEXT("conflict_policy"), ConflictPolicy);

    FMigrationOptions Options;
    Options.bPrompt = false;
    Options.bIgnoreDependencies = false;
    Options.AssetConflict = ConflictPolicy.Equals(TEXT("overwrite"), ESearchCase::IgnoreCase)
        ? EAssetMigrationConflict::Overwrite
        : EAssetMigrationConflict::Skip;

    TArray<TSharedPtr<FJsonValue>> MigrationEvents;
    FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
    IAssetTools& AssetTools = AssetToolsModule.Get();
    FDelegateHandle Handle = AssetTools.GetOnPackageMigration().AddLambda(
        [&MigrationEvents](UE::AssetTools::FPackageMigrationContext& Context)
        {
            if (Context.GetCurrentStep() != UE::AssetTools::FPackageMigrationContext::EPackageMigrationStep::EndMigration)
            {
                return;
            }
            for (const UE::AssetTools::FPackageMigrationContext::FMigrationPackageData& PackageData : Context.GetMigrationPackagesData())
            {
                TSharedRef<FJsonObject> Event = MakeShared<FJsonObject>();
                Event->SetStringField(TEXT("original_package"), PackageData.GetOriginalPackageName());
                Event->SetStringField(TEXT("instanced_package"), PackageData.GetInstancedPackageName());
                Event->SetStringField(TEXT("destination_file"), PackageData.GetDestinationFilename());
                MigrationEvents.Add(JsonObjectValue(Event));
            }
        }
    );

    AssetTools.MigratePackages(RootPackages, DestinationContentPath, Options);
    AssetTools.GetOnPackageMigration().Remove(Handle);

    TArray<TSharedPtr<FJsonValue>> ExpectedFiles;
    TArray<TSharedPtr<FJsonValue>> SkippedConflicts;
    int32 ExistingCount = 0;
    int32 SkippedConflictCount = 0;
    const bool bSkipConflicts = !ConflictPolicy.Equals(TEXT("overwrite"), ESearchCase::IgnoreCase);
    if (const TArray<TSharedPtr<FJsonValue>>* PackageFiles = nullptr; Plan->TryGetArrayField(TEXT("package_files"), PackageFiles) && PackageFiles)
    {
        for (const TSharedPtr<FJsonValue>& Value : *PackageFiles)
        {
            TSharedPtr<FJsonObject> FileObj = Value.IsValid() && Value->Type == EJson::Object ? Value->AsObject() : nullptr;
            if (!FileObj.IsValid())
            {
                continue;
            }
            FString DestinationFile;
            FileObj->TryGetStringField(TEXT("destination_file"), DestinationFile);
            const bool bExistsAfter = IFileManager::Get().FileExists(*DestinationFile);
            FileObj->SetBoolField(TEXT("exists_after_export"), bExistsAfter);
            if (bExistsAfter)
            {
                ++ExistingCount;
            }
            bool bDestinationExistedBefore = false;
            FileObj->TryGetBoolField(TEXT("destination_exists"), bDestinationExistedBefore);
            if (bSkipConflicts && bDestinationExistedBefore)
            {
                ++SkippedConflictCount;
                FileObj->SetBoolField(TEXT("skipped_existing_target_due_to_conflict_policy"), true);
                SkippedConflicts.Add(JsonObjectValue(FileObj.ToSharedRef()));
            }
            ExpectedFiles.Add(JsonObjectValue(FileObj.ToSharedRef()));
        }
    }

    Result->SetArrayField(TEXT("migration_events"), MigrationEvents);
    Result->SetArrayField(TEXT("expected_files"), ExpectedFiles);
    Result->SetArrayField(TEXT("skipped_conflicts"), SkippedConflicts);
    Result->SetNumberField(TEXT("expected_file_count"), ExpectedFiles.Num());
    Result->SetNumberField(TEXT("existing_after_export_count"), ExistingCount);
    Result->SetNumberField(TEXT("skipped_conflict_count"), SkippedConflictCount);
    Result->SetStringField(TEXT("conflict_policy"), ConflictPolicy);
    Result->SetStringField(TEXT("status"), ExistingCount > 0 && ExistingCount == ExpectedFiles.Num() && SkippedConflictCount == 0 ? TEXT("completed") : TEXT("completed_with_warnings"));
    return Result;
}

FString SanitizeObservationFileName(const FString& Value)
{
    FString Safe;
    Safe.Reserve(Value.Len());
    for (const TCHAR Character : Value)
    {
        Safe.AppendChar(FChar::IsAlnum(Character) ? Character : TEXT('_'));
    }
    return Safe.IsEmpty() ? TEXT("asset") : Safe;
}

TSharedRef<FJsonObject> BuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName)
{
    TSharedRef<FJsonObject> Image = MakeShared<FJsonObject>();
    Image->SetStringField(TEXT("kind"), Kind);
    Image->SetStringField(TEXT("asset"), AssetPath);
    if (!ViewName.IsEmpty())
    {
        Image->SetStringField(TEXT("view"), ViewName);
    }
    return Image;
}

bool SaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError)
{
    TArray64<uint8> PngData;
    if (!FImageUtils::CompressImage(PngData, TEXT("png"), Image) || PngData.Num() == 0)
    {
        OutError = TEXT("Failed to encode PNG");
        return false;
    }

    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PngPath), true);
    if (!FFileHelper::SaveArrayToFile(PngData, *PngPath))
    {
        OutError = FString::Printf(TEXT("Failed to write PNG: %s"), *PngPath);
        return false;
    }

    OutBytes = PngData.Num();
    return true;
}

void DrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius)
{
    for (int32 OffsetY = -Radius; OffsetY <= Radius; ++OffsetY)
    {
        for (int32 OffsetX = -Radius; OffsetX <= Radius; ++OffsetX)
        {
            const int32 PixelX = X + OffsetX;
            const int32 PixelY = Y + OffsetY;
            if (PixelX >= 0 && PixelX < Width && PixelY >= 0 && PixelY < Height)
            {
                Pixels[PixelY * Width + PixelX] = Color;
            }
        }
    }
}

void DrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius = 1)
{
    const int32 Dx = FMath::Abs(B.X - A.X);
    const int32 Sx = A.X < B.X ? 1 : -1;
    const int32 Dy = -FMath::Abs(B.Y - A.Y);
    const int32 Sy = A.Y < B.Y ? 1 : -1;
    int32 Error = Dx + Dy;

    for (;;)
    {
        DrawPoint(Pixels, Width, Height, A.X, A.Y, Color, Radius);
        if (A == B)
        {
            break;
        }
        const int32 TwiceError = 2 * Error;
        if (TwiceError >= Dy)
        {
            Error += Dy;
            A.X += Sx;
        }
        if (TwiceError <= Dx)
        {
            Error += Dx;
            A.Y += Sy;
        }
    }
}

void DrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color)
{
    const int32 X0 = FMath::Clamp(FMath::Min(Min.X, Max.X), 0, Width - 1);
    const int32 X1 = FMath::Clamp(FMath::Max(Min.X, Max.X), 0, Width - 1);
    const int32 Y0 = FMath::Clamp(FMath::Min(Min.Y, Max.Y), 0, Height - 1);
    const int32 Y1 = FMath::Clamp(FMath::Max(Min.Y, Max.Y), 0, Height - 1);
    for (int32 Y = Y0; Y <= Y1; ++Y)
    {
        for (int32 X = X0; X <= X1; ++X)
        {
            Pixels[Y * Width + X] = Color;
        }
    }
}

void DrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius = 1)
{
    DrawLine(Pixels, Width, Height, FIntPoint(Min.X, Min.Y), FIntPoint(Max.X, Min.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Max.X, Min.Y), FIntPoint(Max.X, Max.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Max.X, Max.Y), FIntPoint(Min.X, Max.Y), Color, Radius);
    DrawLine(Pixels, Width, Height, FIntPoint(Min.X, Max.Y), FIntPoint(Min.X, Min.Y), Color, Radius);
}

FColor StableObservationColor(const FString& Value)
{
    const uint32 Hash = GetTypeHash(Value);
    return FColor(
        static_cast<uint8>(72 + (Hash & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 8) & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 16) & 0x7Fu)),
        255);
}

FString ObservationColorToRgbaString(const FColor& Color)
{
    return FString::Printf(TEXT("%u,%u,%u,%u"), Color.R, Color.G, Color.B, Color.A);
}

FColor SpectrogramColor(const double Value)
{
    const double T = FMath::Clamp(Value, 0.0, 1.0);
    const uint8 R = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(32.0 + 222.0 * T), 0, 255));
    const uint8 G = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(40.0 + 185.0 * FMath::Sqrt(T)), 0, 255));
    const uint8 B = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(70.0 + 72.0 * (1.0 - T)), 0, 255));
    return FColor(R, G, B, 255);
}

bool IsNearlyBlackImage(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return true;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    uint8 MaxLuma = 0;
    uint8 MaxAlpha = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        MaxAlpha = FMath::Max(MaxAlpha, Pixel.A);
        MaxLuma = FMath::Max<uint8>(MaxLuma, static_cast<uint8>((static_cast<int32>(Pixel.R) + Pixel.G + Pixel.B) / 3));
        if (MaxAlpha > 0 && MaxLuma >= 4)
        {
            return false;
        }
    }
    return true;
}

bool HasVisibleAlphaPixels(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return false;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    int32 VisiblePixels = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        if (Pixel.A > 8)
        {
            ++VisiblePixels;
            if (VisiblePixels >= 16)
            {
                return true;
            }
        }
    }
    return false;
}

FIntPoint ProjectedPointToPixel(const FVector2d& Point, const FVector2d& Min, const FVector2d& Max, const int32 Size, const int32 Margin)
{
    const double RangeX = FMath::Max(Max.X - Min.X, 1.0);
    const double RangeY = FMath::Max(Max.Y - Min.Y, 1.0);
    const double Usable = static_cast<double>(Size - Margin * 2 - 1);
    const int32 X = Margin + FMath::RoundToInt(((Point.X - Min.X) / RangeX) * Usable);
    const int32 Y = Size - Margin - 1 - FMath::RoundToInt(((Point.Y - Min.Y) / RangeY) * Usable);
    return FIntPoint(X, Y);
}

double TriangleEdgeFunction(const FVector2d& A, const FVector2d& B, const FVector2d& P)
{
    return (P.X - A.X) * (B.Y - A.Y) - (P.Y - A.Y) * (B.X - A.X);
}

void DrawFilledTriangle(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint& A, const FIntPoint& B, const FIntPoint& C, const FColor& Color)
{
    const int32 MinX = FMath::Clamp(FMath::Min(A.X, FMath::Min(B.X, C.X)), 0, Width - 1);
    const int32 MaxX = FMath::Clamp(FMath::Max(A.X, FMath::Max(B.X, C.X)), 0, Width - 1);
    const int32 MinY = FMath::Clamp(FMath::Min(A.Y, FMath::Min(B.Y, C.Y)), 0, Height - 1);
    const int32 MaxY = FMath::Clamp(FMath::Max(A.Y, FMath::Max(B.Y, C.Y)), 0, Height - 1);
    if (MinX > MaxX || MinY > MaxY)
    {
        return;
    }

    const FVector2d AF(static_cast<double>(A.X), static_cast<double>(A.Y));
    const FVector2d BF(static_cast<double>(B.X), static_cast<double>(B.Y));
    const FVector2d CF(static_cast<double>(C.X), static_cast<double>(C.Y));
    const double Area = TriangleEdgeFunction(AF, BF, CF);
    if (FMath::Abs(Area) <= UE_KINDA_SMALL_NUMBER)
    {
        return;
    }

    for (int32 Y = MinY; Y <= MaxY; ++Y)
    {
        for (int32 X = MinX; X <= MaxX; ++X)
        {
            const FVector2d P(static_cast<double>(X) + 0.5, static_cast<double>(Y) + 0.5);
            const double W0 = TriangleEdgeFunction(BF, CF, P);
            const double W1 = TriangleEdgeFunction(CF, AF, P);
            const double W2 = TriangleEdgeFunction(AF, BF, P);
            const bool bInsidePositive = W0 >= 0.0 && W1 >= 0.0 && W2 >= 0.0;
            const bool bInsideNegative = W0 <= 0.0 && W1 <= 0.0 && W2 <= 0.0;
            if (bInsidePositive || bInsideNegative)
            {
                Pixels[static_cast<int64>(Y) * Width + X] = Color;
            }
        }
    }
}

TSharedRef<FJsonObject> RenderStaticMeshProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (MeshDescription.Vertices().Num() == 0 || MeshDescription.Edges().Num() == 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no vertices or edges to project"));
        return Image;
    }

    TMap<FVertexID, FVector2d> Projected;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();

    for (const FVertexID VertexID : MeshDescription.Vertices().GetElementIDs())
    {
        const FVector3f Position3f = MeshDescription.GetVertexPosition(VertexID);
        const FVector3d Position(Position3f.X, Position3f.Y, Position3f.Z);
        const FVector2d ProjectedPoint(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected.Add(VertexID, ProjectedPoint);
        Min.X = FMath::Min(Min.X, ProjectedPoint.X);
        Min.Y = FMath::Min(Min.Y, ProjectedPoint.Y);
        Max.X = FMath::Max(Max.X, ProjectedPoint.X);
        Max.Y = FMath::Max(Max.Y, ProjectedPoint.Y);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor EdgeColor(21, 75, 130, 255);
    for (const FEdgeID EdgeID : MeshDescription.Edges().GetElementIDs())
    {
        const TArrayView<const FVertexID> EdgeVertices = MeshDescription.GetEdgeVertices(EdgeID);
        if (EdgeVertices.Num() < 2)
        {
            continue;
        }
        const FVector2d* AProjected = Projected.Find(EdgeVertices[0]);
        const FVector2d* BProjected = Projected.Find(EdgeVertices[1]);
        if (AProjected == nullptr || BProjected == nullptr)
        {
            continue;
        }
        DrawLine(
            Pixels,
            Size,
            Size,
            ProjectedPointToPixel(*AProjected, Min, Max, Size, Margin),
            ProjectedPointToPixel(*BProjected, Min, Max, Size, Margin),
            EdgeColor,
            1
        );
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("edge_count"), MeshDescription.Edges().Num());
    return Image;
}

void AppendStaticMeshProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("back"), FVector3d(-1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("left"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("right"), FVector3d(0.0, -1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("top"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0) },
        { TEXT("bottom"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, -1.0, 0.0) },
        { TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87) }
    };

    for (const FProjectionView& View : Views)
    {
        VisualImages.Add(JsonObjectValue(RenderStaticMeshProjection(StaticMesh, AssetData, *MeshDescription, OutputDir, View.Name, View.U, View.V)));
    }
}

TSharedRef<FJsonObject> RenderStaticMeshMaterialSlotProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_material_slot_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (MeshDescription.Vertices().Num() == 0 || MeshDescription.Triangles().Num() == 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no vertices or triangles to project"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();

    struct FProjectedMaterialTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        FColor FillColor;
        double Depth = 0.0;
    };

    struct FMaterialSlotProjectionStats
    {
        FName SlotName = NAME_None;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        int32 MaterialIndex = INDEX_NONE;
