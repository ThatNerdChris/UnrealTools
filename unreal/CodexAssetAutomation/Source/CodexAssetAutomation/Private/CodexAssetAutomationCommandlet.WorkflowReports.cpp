#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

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

    TArray<FString> MigrationPackageStrings;
    const TSharedPtr<FJsonObject>* RootValidation = nullptr;
    if (Plan->TryGetObjectField(TEXT("validation"), RootValidation) && RootValidation && RootValidation->IsValid())
    {
        (*RootValidation)->TryGetStringArrayField(TEXT("dependency_packages"), MigrationPackageStrings);
        if (MigrationPackageStrings.IsEmpty())
        {
            (*RootValidation)->TryGetStringArrayField(TEXT("root_packages"), MigrationPackageStrings);
        }
    }
    if (MigrationPackageStrings.IsEmpty())
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetStringField(TEXT("reason"), TEXT("No root packages were available to migrate"));
        return Result;
    }

    TArray<FName> MigrationPackages;
    MigrationPackages.Reserve(MigrationPackageStrings.Num());
    for (const FString& MigrationPackageString : MigrationPackageStrings)
    {
        MigrationPackages.Add(FName(*MigrationPackageString));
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

    AssetTools.MigratePackages(MigrationPackages, DestinationContentPath, Options);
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
    if (ExpectedFiles.Num() > 0 && ExistingCount < ExpectedFiles.Num())
    {
        Result->SetStringField(TEXT("status"), TEXT("failed"));
        Result->SetStringField(TEXT("reason"), FString::Printf(TEXT("ExecuteExport staged %d of %d expected files"), ExistingCount, ExpectedFiles.Num()));
        return Result;
    }

    Result->SetStringField(TEXT("status"), SkippedConflictCount == 0 ? TEXT("completed") : TEXT("completed_with_warnings"));
    return Result;
}

} // namespace CodexAssetAutomation::CommandletPrivate
