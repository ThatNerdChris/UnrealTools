#include "CodexAssetAutomationCommandlet.h"

#include "CodexAssetAutomationBPLibrary.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "Engine/Blueprint.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Factories/FbxAnimSequenceImportData.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxSkeletalMeshImportData.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "IAssetTools.h"
#include "ImageUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstance.h"
#include "MeshDescription.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/EngineVersion.h"
#include "Misc/ObjectThumbnail.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ObjectTools.h"
#include "PackageMigrationContext.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Sound/SoundWave.h"
#include "StaticMeshAttributes.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY_STATIC(LogCodexAssetAutomationCommandlet, Log, All);

namespace
{
constexpr const TCHAR* SchemaVersion = TEXT("1.0.0");
constexpr int32 UefnStaticMeshVertexLimit = 20000;

TSharedPtr<FJsonValue> JsonString(const FString& Value)
{
    return MakeShared<FJsonValueString>(Value);
}

TSharedPtr<FJsonValue> JsonNumber(const double Value)
{
    return MakeShared<FJsonValueNumber>(Value);
}

TSharedPtr<FJsonValue> JsonBool(const bool Value)
{
    return MakeShared<FJsonValueBoolean>(Value);
}

TSharedPtr<FJsonValue> JsonObjectValue(const TSharedRef<FJsonObject>& Object)
{
    return MakeShared<FJsonValueObject>(Object);
}

TArray<TSharedPtr<FJsonValue>> ToJsonStringArray(const TArray<FString>& Values)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(Values.Num());
    for (const FString& Value : Values)
    {
        Output.Add(JsonString(Value));
    }
    return Output;
}

TArray<TSharedPtr<FJsonValue>> ToJsonNameArray(const TArray<FName>& Values)
{
    TArray<FString> Strings;
    Strings.Reserve(Values.Num());
    for (const FName& Value : Values)
    {
        Strings.Add(Value.ToString());
    }
    Strings.Sort();
    return ToJsonStringArray(Strings);
}

bool WriteJsonFile(const FString& Path, const TSharedRef<FJsonObject>& Object)
{
    FString Output;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
    if (!FJsonSerializer::Serialize(Object, Writer))
    {
        return false;
    }
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    return FFileHelper::SaveStringToFile(Output, *Path);
}

bool ReadJsonFile(const FString& Path, TSharedPtr<FJsonObject>& OutObject, FString& OutError)
{
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *Path))
    {
        OutError = FString::Printf(TEXT("Failed to read request JSON: %s"), *Path);
        return false;
    }
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
    if (!FJsonSerializer::Deserialize(Reader, OutObject) || !OutObject.IsValid())
    {
        OutError = FString::Printf(TEXT("Failed to parse request JSON: %s"), *Path);
        return false;
    }
    return true;
}

TSharedPtr<FJsonObject> ParseJsonObjectString(const FString& Text)
{
    TSharedPtr<FJsonObject> Object;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
    FJsonSerializer::Deserialize(Reader, Object);
    return Object;
}

void AddIssue(TArray<TSharedPtr<FJsonValue>>& Issues, const FString& Severity, const FString& Code, const FString& Message)
{
    TSharedRef<FJsonObject> Issue = MakeShared<FJsonObject>();
    Issue->SetStringField(TEXT("severity"), Severity);
    Issue->SetStringField(TEXT("code"), Code);
    Issue->SetStringField(TEXT("message"), Message);
    Issues.Add(JsonObjectValue(Issue));
}

FString NormalizePackageName(const FString& AssetPath)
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

FString PackageNameToObjectPath(const FString& PackageName)
{
    if (PackageName.Contains(TEXT(".")))
    {
        return PackageName;
    }
    return PackageName + TEXT(".") + FPackageName::GetLongPackageAssetName(PackageName);
}

FString DomainForAsset(UObject* Asset)
{
    if (!IsValid(Asset))
    {
        return TEXT("unknown");
    }
    if (Asset->IsA<UStaticMesh>())
    {
        return TEXT("static_meshes");
    }
    if (Asset->IsA<UTexture2D>())
    {
        return TEXT("textures");
    }
    if (Asset->IsA<UMaterialInterface>())
    {
        return Asset->IsA<UMaterialInstance>() ? TEXT("material_instances") : TEXT("materials");
    }
    if (Asset->IsA<USkeletalMesh>())
    {
        return TEXT("skeletal_meshes");
    }
    if (Asset->IsA<UAnimSequence>())
    {
        return TEXT("animations");
    }
    if (Asset->IsA<USoundWave>())
    {
        return TEXT("audio");
    }

    const FString ClassName = Asset->GetClass() ? Asset->GetClass()->GetName() : FString();
    if (ClassName.Contains(TEXT("WidgetBlueprint")))
    {
        return TEXT("widgets_ui");
    }
    if (ClassName.Contains(TEXT("ControlRig")))
    {
        return TEXT("control_rig");
    }
    if (ClassName.Contains(TEXT("Niagara")))
    {
        return TEXT("niagara_vfx");
    }
    return TEXT("unknown");
}

TSharedPtr<FJsonObject> BuildDomainReport(UObject* Asset)
{
    const FString Domain = DomainForAsset(Asset);
    FString ReportText;
    if (Domain == TEXT("static_meshes"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildStaticMeshDeepReportJson(Asset);
    }
    else if (Domain == TEXT("textures"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildTextureReportJson(Asset);
    }
    else if (Domain == TEXT("materials") || Domain == TEXT("material_instances"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildMaterialReportJson(Asset);
    }
    else if (Domain == TEXT("skeletal_meshes"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildSkeletalMeshReportJson(Asset);
    }
    else if (Domain == TEXT("animations"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildAnimationReportJson(Asset);
    }
    else if (Domain == TEXT("control_rig"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildControlRigReportJson(Asset);
    }
    else if (Domain == TEXT("niagara_vfx"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildNiagaraReportJson(Asset);
    }
    else if (Domain == TEXT("audio"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildAudioReportJson(Asset);
    }
    else if (Domain == TEXT("widgets_ui"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildWidgetReportJson(Asset);
    }
    else
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildUnknownValidatorJson(Domain, IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("No deterministic validator exists for this asset class"));
    }

    TSharedPtr<FJsonObject> Report = ParseJsonObjectString(ReportText);
    if (!Report.IsValid())
    {
        Report = MakeShared<FJsonObject>();
        Report->SetStringField(TEXT("domain"), Domain);
        Report->SetStringField(TEXT("status"), TEXT("unknown"));
        Report->SetStringField(TEXT("reason"), TEXT("Validator returned invalid JSON"));
    }
    return Report;
}

bool ReportContainsUnknown(const TSharedPtr<FJsonObject>& Object)
{
    if (!Object.IsValid())
    {
        return true;
    }

    FString Status;
    if (Object->TryGetStringField(TEXT("status"), Status) && Status.Contains(TEXT("unknown")))
    {
        return true;
    }
    FString CompileStatus;
    if (Object->TryGetStringField(TEXT("compile_status"), CompileStatus) && CompileStatus == TEXT("unknown"))
    {
        return true;
    }

    for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Object->Values)
    {
        if (!Pair.Value.IsValid())
        {
            continue;
        }
        if (Pair.Value->Type == EJson::String)
        {
            FString Value = Pair.Value->AsString();
            if (Value == TEXT("unknown") || Value.Contains(TEXT("unknown")))
            {
                return true;
            }
        }
        else if (Pair.Value->Type == EJson::Object)
        {
            if (ReportContainsUnknown(Pair.Value->AsObject()))
            {
                return true;
            }
        }
        else if (Pair.Value->Type == EJson::Array)
        {
            const TArray<TSharedPtr<FJsonValue>>& Array = Pair.Value->AsArray();
            for (const TSharedPtr<FJsonValue>& Item : Array)
            {
                if (Item.IsValid() && Item->Type == EJson::Object && ReportContainsUnknown(Item->AsObject()))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

void AddPolicyFindings(const TSharedPtr<FJsonObject>& Report, TArray<TSharedPtr<FJsonValue>>& Issues)
{
    if (!Report.IsValid())
    {
        AddIssue(Issues, TEXT("error"), TEXT("report.invalid"), TEXT("Validator report is invalid"));
        return;
    }

    const FString Domain = Report->GetStringField(TEXT("domain"));
    FString Status;
    if (Report->TryGetStringField(TEXT("status"), Status) && Status == TEXT("unknown"))
    {
        AddIssue(Issues, TEXT("waiver_required"), TEXT("validation.unknown"), TEXT("Validator returned unknown status"));
    }

    if (Domain == TEXT("unknown"))
    {
        AddIssue(Issues, TEXT("error"), TEXT("asset.unsupported_class"), TEXT("Asset class is not in the supported UEFN export validator set"));
    }

    if (Domain == TEXT("static_meshes"))
    {
        double VertexCount = 0.0;
        if (Report->TryGetNumberField(TEXT("vertex_count"), VertexCount) && VertexCount > UefnStaticMeshVertexLimit)
        {
            AddIssue(
                Issues,
                TEXT("error"),
                TEXT("uefn.static_mesh.vertex_limit"),
                FString::Printf(TEXT("Static mesh has %.0f vertices, above the UEFN static mesh policy limit of %d"), VertexCount, UefnStaticMeshVertexLimit)
            );
        }
        bool bDegenerate = false;
        if (Report->TryGetBoolField(TEXT("degenerate_triangles"), bDegenerate) && bDegenerate)
        {
            AddIssue(Issues, TEXT("error"), TEXT("mesh.degenerate_triangles"), TEXT("Static mesh contains degenerate triangles"));
        }
        bool bNonManifold = false;
        if (Report->TryGetBoolField(TEXT("non_manifold_edges"), bNonManifold) && bNonManifold)
        {
            AddIssue(Issues, TEXT("warning"), TEXT("mesh.non_manifold_edges"), TEXT("Static mesh contains non-manifold edges"));
        }
        double CollisionCount = 0.0;
        if (Report->TryGetNumberField(TEXT("simple_collision_count"), CollisionCount) && CollisionCount <= 0.0)
        {
            AddIssue(Issues, TEXT("warning"), TEXT("collision.simple_missing"), TEXT("Static mesh has no simple collision primitives"));
        }
    }
    else if (Domain == TEXT("textures"))
    {
        bool bPowerOfTwo = false;
        if (Report->TryGetBoolField(TEXT("power_of_two"), bPowerOfTwo) && !bPowerOfTwo)
        {
            AddIssue(Issues, TEXT("warning"), TEXT("texture.non_power_of_two"), TEXT("Texture dimensions are not power-of-two"));
        }
        TSharedPtr<FJsonObject> Dimensions = Report->GetObjectField(TEXT("dimensions"));
        if (Dimensions.IsValid())
        {
            double Width = 0.0;
            double Height = 0.0;
            if (Dimensions->TryGetNumberField(TEXT("width"), Width) && Dimensions->TryGetNumberField(TEXT("height"), Height)
                && (Width > 2048.0 || Height > 2048.0))
            {
                AddIssue(Issues, TEXT("warning"), TEXT("texture.switch_size_review"), TEXT("Texture exceeds 2048 pixels on at least one axis; review Nintendo Switch budget"));
            }
        }
    }
    else if (Domain == TEXT("materials") || Domain == TEXT("material_instances"))
    {
        FString CompileStatus;
        if (Report->TryGetStringField(TEXT("compile_status"), CompileStatus) && CompileStatus != TEXT("passed"))
        {
            AddIssue(Issues, CompileStatus == TEXT("unknown") ? TEXT("waiver_required") : TEXT("error"), TEXT("material.compile_status"), FString::Printf(TEXT("Material compile status is %s"), *CompileStatus));
        }
    }
    else if (Domain == TEXT("skeletal_meshes"))
    {
        const TSharedPtr<FJsonObject>* SkinWeights = nullptr;
        if (Report->TryGetObjectField(TEXT("skin_weights"), SkinWeights) && SkinWeights && SkinWeights->IsValid())
        {
            double Unweighted = 0.0;
            if ((*SkinWeights)->TryGetNumberField(TEXT("unweighted_vertices"), Unweighted) && Unweighted > 0.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("skeletal.unweighted_vertices"), TEXT("Skeletal mesh has unweighted vertices"));
            }
        }
    }

    if (ReportContainsUnknown(Report))
    {
        AddIssue(Issues, TEXT("waiver_required"), TEXT("validation.unknown_fields"), TEXT("Report contains one or more explicit unknown fields"));
    }
}

FAssetData ResolveAssetData(IAssetRegistry& AssetRegistry, const FString& AssetPath)
{
    const FString PackageName = NormalizePackageName(AssetPath);
    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : PackageNameToObjectPath(PackageName);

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

UObject* LoadAssetFromPath(IAssetRegistry& AssetRegistry, const FString& AssetPath, FAssetData& OutAssetData)
{
    OutAssetData = ResolveAssetData(AssetRegistry, AssetPath);
    if (OutAssetData.IsValid())
    {
        return OutAssetData.GetAsset();
    }

    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : PackageNameToObjectPath(NormalizePackageName(AssetPath));
    return LoadObject<UObject>(nullptr, *ObjectPath);
}

void GatherDependencyClosure(IAssetRegistry& AssetRegistry, const TArray<FName>& Roots, TArray<FName>& OutPackages, TArray<FName>& OutExternalPackages)
{
    TSet<FName> Visited;
    TSet<FName> External;
    TArray<FName> Stack = Roots;

    while (!Stack.IsEmpty())
    {
        const FName PackageName = Stack.Pop(EAllowShrinking::No);
        if (Visited.Contains(PackageName))
        {
            continue;
        }
        Visited.Add(PackageName);

        TArray<FName> Dependencies;
        AssetRegistry.GetDependencies(
            PackageName,
            Dependencies,
            UE::AssetRegistry::EDependencyCategory::Package,
            UE::AssetRegistry::FDependencyQuery(UE::AssetRegistry::EDependencyQuery::NoRequirements)
        );

        for (const FName& Dependency : Dependencies)
        {
            const FString DependencyString = Dependency.ToString();
            if (DependencyString.StartsWith(TEXT("/Game/")))
            {
                if (!Visited.Contains(Dependency))
                {
                    Stack.Add(Dependency);
                }
            }
            else
            {
                External.Add(Dependency);
            }
        }
    }

    OutPackages.Reset();
    OutExternalPackages.Reset();
    for (const FName& Package : Visited)
    {
        OutPackages.Add(Package);
    }
    for (const FName& Package : External)
    {
        OutExternalPackages.Add(Package);
    }
    OutPackages.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
    OutExternalPackages.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
}

FString DestinationFileForPackage(const FString& PackageName, const FString& DestinationContentPath)
{
    FString SourceFilename;
    FString Extension = TEXT(".uasset");
    if (FPackageName::DoesPackageExist(PackageName, &SourceFilename))
    {
        Extension = FPaths::GetExtension(SourceFilename, true);
    }

    FString Relative = PackageName;
    if (Relative.StartsWith(TEXT("/Game/")))
    {
        Relative.RightChopInline(6);
    }
    Relative += Extension;
    return FPaths::ConvertRelativePathToFull(FPaths::Combine(DestinationContentPath, Relative));
}

TSharedRef<FJsonObject> PackageFileObject(const FName& PackageName, const FString& DestinationContentPath)
{
    const FString PackageString = PackageName.ToString();
    FString SourceFilename;
    const bool bSourceExists = FPackageName::DoesPackageExist(PackageString, &SourceFilename);
    const FString DestinationFilename = DestinationFileForPackage(PackageString, DestinationContentPath);

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("package"), PackageString);
    Object->SetBoolField(TEXT("source_exists"), bSourceExists);
    Object->SetStringField(TEXT("source_file"), bSourceExists ? FPaths::ConvertRelativePathToFull(SourceFilename) : FString());
    Object->SetStringField(TEXT("destination_file"), DestinationFilename);
    Object->SetBoolField(TEXT("destination_exists"), IFileManager::Get().FileExists(*DestinationFilename));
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
    Object->SetBoolField(TEXT("fbx_static_mesh_import"), true);
    Object->SetBoolField(TEXT("fbx_skeletal_mesh_import"), true);
    Object->SetBoolField(TEXT("fbx_animation_import_requires_skeleton"), true);
    Object->SetBoolField(TEXT("audio_import_via_unreal_factories"), true);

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
        for (const TSharedPtr<FJsonValue>& IssueValue : Issues)
        {
            TSharedPtr<FJsonObject> Issue = IssueValue.IsValid() && IssueValue->Type == EJson::Object ? IssueValue->AsObject() : nullptr;
            const FString Severity = Issue.IsValid() ? Issue->GetStringField(TEXT("severity")) : FString();
            if (Severity == TEXT("error"))
            {
                ++ErrorCount;
            }
            else if (Severity == TEXT("warning"))
            {
                ++WarningCount;
            }
            else if (Severity == TEXT("waiver_required"))
            {
                ++WaiverCount;
            }
        }

        AssetObject->SetStringField(TEXT("status"), ErrorCount > 0 ? TEXT("checked") : TEXT("checked"));
        AssetObject->SetBoolField(TEXT("ready"), Issues.Num() == 0);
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

TSharedRef<FJsonObject> BuildPlanReport(const TSharedPtr<FJsonObject>& Request)
{
    TSharedRef<FJsonObject> Validation = BuildValidationReport(Request);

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
    Plan->SetObjectField(TEXT("validation"), Validation);

    TArray<FString> PackageStrings;
    Validation->TryGetStringArrayField(TEXT("dependency_packages"), PackageStrings);
    TArray<TSharedPtr<FJsonValue>> PackageFiles;
    TArray<TSharedPtr<FJsonValue>> Conflicts;
    for (const FString& PackageString : PackageStrings)
    {
        TSharedRef<FJsonObject> PackageFile = PackageFileObject(FName(*PackageString), DestinationContentPath);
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
    Plan->SetBoolField(TEXT("ready"), Validation->GetBoolField(TEXT("ready")) && IFileManager::Get().DirectoryExists(*DestinationContentPath));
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
    int32 ExistingCount = 0;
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
            ExpectedFiles.Add(JsonObjectValue(FileObj.ToSharedRef()));
        }
    }

    Result->SetArrayField(TEXT("migration_events"), MigrationEvents);
    Result->SetArrayField(TEXT("expected_files"), ExpectedFiles);
    Result->SetNumberField(TEXT("expected_file_count"), ExpectedFiles.Num());
    Result->SetNumberField(TEXT("existing_after_export_count"), ExistingCount);
    Result->SetStringField(TEXT("conflict_policy"), ConflictPolicy);
    Result->SetStringField(TEXT("status"), ExistingCount > 0 && ExistingCount == ExpectedFiles.Num() ? TEXT("completed") : TEXT("completed_with_warnings"));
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

FIntPoint ProjectedPointToPixel(const FVector2d& Point, const FVector2d& Min, const FVector2d& Max, const int32 Size, const int32 Margin)
{
    const double RangeX = FMath::Max(Max.X - Min.X, 1.0);
    const double RangeY = FMath::Max(Max.Y - Min.Y, 1.0);
    const double Usable = static_cast<double>(Size - Margin * 2 - 1);
    const int32 X = Margin + FMath::RoundToInt(((Point.X - Min.X) / RangeX) * Usable);
    const int32 Y = Size - Margin - 1 - FMath::RoundToInt(((Point.Y - Min.Y) / RangeY) * Usable);
    return FIntPoint(X, Y);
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

TSharedRef<FJsonObject> RenderStaticMeshUvImage(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const int32 ChannelIndex,
    const FString& OutputDir,
    const FString& ViewName)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_uv"), AssetPath, ViewName);
    FStaticMeshConstAttributes Attributes(MeshDescription);
    const auto UVs = Attributes.GetVertexInstanceUVs();
    if (ChannelIndex < 0 || ChannelIndex >= UVs.GetNumChannels())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("UV channel %d is unavailable"), ChannelIndex));
        return Image;
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor BorderColor(80, 80, 80, 255);
    const FIntPoint BottomLeft(Margin, Size - Margin - 1);
    const FIntPoint BottomRight(Size - Margin - 1, Size - Margin - 1);
    const FIntPoint TopLeft(Margin, Margin);
    const FIntPoint TopRight(Size - Margin - 1, Margin);
    DrawLine(Pixels, Size, Size, BottomLeft, BottomRight, BorderColor, 1);
    DrawLine(Pixels, Size, Size, BottomRight, TopRight, BorderColor, 1);
    DrawLine(Pixels, Size, Size, TopRight, TopLeft, BorderColor, 1);
    DrawLine(Pixels, Size, Size, TopLeft, BottomLeft, BorderColor, 1);

    auto UvToPixel = [](const FVector2f& Uv)
    {
        constexpr int32 LocalSize = 512;
        constexpr int32 LocalMargin = 34;
        const float U = FMath::Clamp(Uv.X, 0.0f, 1.0f);
        const float V = FMath::Clamp(Uv.Y, 0.0f, 1.0f);
        const float Usable = static_cast<float>(LocalSize - LocalMargin * 2 - 1);
        return FIntPoint(
            LocalMargin + FMath::RoundToInt(U * Usable),
            LocalSize - LocalMargin - 1 - FMath::RoundToInt(V * Usable)
        );
    };

    const FColor UvColor(150, 35, 40, 255);
    int32 TriangleCount = 0;
    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }
        const FIntPoint A = UvToPixel(UVs.Get(VertexInstances[0], ChannelIndex));
        const FIntPoint B = UvToPixel(UVs.Get(VertexInstances[1], ChannelIndex));
        const FIntPoint C = UvToPixel(UVs.Get(VertexInstances[2], ChannelIndex));
        DrawLine(Pixels, Size, Size, A, B, UvColor, 1);
        DrawLine(Pixels, Size, Size, B, C, UvColor, 1);
        DrawLine(Pixels, Size, Size, C, A, UvColor, 1);
        ++TriangleCount;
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
    Image->SetNumberField(TEXT("uv_channel"), ChannelIndex);
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    return Image;
}

void AppendStaticMeshUvImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        return;
    }

    FStaticMeshConstAttributes Attributes(*MeshDescription);
    const auto UVs = Attributes.GetVertexInstanceUVs();
    if (UVs.GetNumChannels() <= 0)
    {
        return;
    }

    TArray<int32> Channels;
    Channels.Add(0);
    const int32 LightmapChannel = StaticMesh->GetLightMapCoordinateIndex();
    if (LightmapChannel > 0 && LightmapChannel < UVs.GetNumChannels())
    {
        Channels.AddUnique(LightmapChannel);
    }

    for (const int32 Channel : Channels)
    {
        const FString ViewName = Channel == LightmapChannel ? FString::Printf(TEXT("uv_lightmap_channel_%d"), Channel) : FString::Printf(TEXT("uv_channel_%d"), Channel);
        VisualImages.Add(JsonObjectValue(RenderStaticMeshUvImage(StaticMesh, AssetData, *MeshDescription, Channel, OutputDir, ViewName)));
    }
}

TSharedRef<FJsonObject> RenderTextureSourcePreview(UTexture2D* Texture, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(Texture) ? Texture->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("texture_source_preview"), AssetPath, TEXT("source"));
    if (!IsValid(Texture))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Texture could not be loaded"));
        return Image;
    }

    FImage SourceImage;
    if (!FImageUtils::GetTexture2DSourceImage(Texture, SourceImage) || SourceImage.GetNumPixels() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Texture source image could not be extracted"));
        return Image;
    }

    FImage PreviewImage;
    constexpr int32 MaxPreviewSize = 512;
    if (SourceImage.SizeX > MaxPreviewSize || SourceImage.SizeY > MaxPreviewSize)
    {
        const double Scale = FMath::Min(static_cast<double>(MaxPreviewSize) / SourceImage.SizeX, static_cast<double>(MaxPreviewSize) / SourceImage.SizeY);
        const int32 Width = FMath::Max(1, FMath::RoundToInt(SourceImage.SizeX * Scale));
        const int32 Height = FMath::Max(1, FMath::RoundToInt(SourceImage.SizeY * Scale));
        FImageCore::ResizeImageAllocDest(SourceImage, PreviewImage, Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    }
    else
    {
        SourceImage.CopyTo(PreviewImage, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Texture->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_source")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(PreviewImage, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), PreviewImage.SizeX);
    Image->SetNumberField(TEXT("height"), PreviewImage.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("source_width"), SourceImage.SizeX);
    Image->SetNumberField(TEXT("source_height"), SourceImage.SizeY);
    return Image;
}

TSharedRef<FJsonObject> RenderObservationThumbnail(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("editor_thumbnail"), IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString(), TEXT("thumbnail"));

    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset could not be loaded"));
        return Image;
    }

    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Unreal commandlet rendering is not available; observe must run with -AllowCommandletRendering and an initialized editor renderer"));
        return Image;
    }

    constexpr uint32 ThumbnailSize = 512;
    FObjectThumbnail Thumbnail;
    ThumbnailTools::RenderThumbnail(
        Asset,
        ThumbnailSize,
        ThumbnailSize,
        ThumbnailTools::EThumbnailTextureFlushMode::AlwaysFlush,
        nullptr,
        &Thumbnail
    );

    FImageView ThumbnailImage = Thumbnail.GetImage();
    if (Thumbnail.IsEmpty() || ThumbnailImage.GetNumPixels() <= 0 || ThumbnailImage.RawData == nullptr)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("UE thumbnail renderer did not return image data for this asset class"));
        return Image;
    }

    if (IsNearlyBlackImage(ThumbnailImage))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("UE thumbnail renderer returned a blank black image"));
        return Image;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_thumbnail")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(ThumbnailImage, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Thumbnail.GetImageWidth());
    Image->SetNumberField(TEXT("height"), Thumbnail.GetImageHeight());
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    return Image;
}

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
    if (ImportedPackage != nullptr)
    {
        AssetObject->SetStringField(TEXT("package_file"), FPackageName::LongPackageNameToFilename(ImportedPackage->GetName(), FPackageName::GetAssetPackageExtension()));
    }
    ImportedAssetObjects.Add(JsonObjectValue(AssetObject));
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

bool ConfigureFbxImportTask(UAssetImportTask* Task, const FString& ImportKind, const FString& SkeletonAssetPath, FString& OutFailureReason)
{
    if (!Task)
    {
        OutFailureReason = TEXT("Import task was not allocated");
        return false;
    }

    if (!FPaths::GetExtension(Task->Filename).Equals(TEXT("fbx"), ESearchCase::IgnoreCase))
    {
        return true;
    }

    const FString Kind = NormalizeImportKind(ImportKind);
    UFbxImportUI* Options = NewObject<UFbxImportUI>(Task);
    Options->bAutomatedImportShouldDetectType = Kind == TEXT("auto");
    Options->bImportMaterials = false;
    Options->bImportTextures = false;
    Options->bOverrideFullName = true;

    if (Kind == TEXT("auto"))
    {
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
        }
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
        if (Options->SkeletalMeshImportData)
        {
            Options->SkeletalMeshImportData->ImportContentType = FBXICT_All;
        }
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
    TArray<UObject*>& OutImportedAssets,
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

    if (!ConfigureFbxImportTask(Task, ImportKind, SkeletonAssetPath, OutFailureReason))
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

    const TArray<UObject*>& ImportedObjects = Task->GetObjects();
    for (UObject* ImportedObject : ImportedObjects)
    {
        if (IsValid(ImportedObject))
        {
            OutImportedAssets.AddUnique(ImportedObject);
        }
    }

    for (const FString& ObjectPath : Task->ImportedObjectPaths)
    {
        UObject* ImportedObject = LoadObject<UObject>(nullptr, *ObjectPath);
        if (IsValid(ImportedObject))
        {
            OutImportedAssets.AddUnique(ImportedObject);
        }
    }

    if (OutImportedAssets.IsEmpty())
    {
        OutFailureReason = Task->ImportedObjectPaths.IsEmpty()
            ? TEXT("Unreal AssetImportTask returned no imported objects or object paths")
            : FString::Printf(TEXT("Unreal AssetImportTask returned object paths but they could not be loaded: %s"), *FString::Join(Task->ImportedObjectPaths, TEXT(", ")));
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
    int32 ImportedAssetCount = 0;
    int32 ErrorCount = 0;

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
            if (!ImportWithAssetTask(SourceFile, DestinationPath, AssetName, bReplaceExisting, ImportKind, SkeletonAssetPath, ImportedAssets, ImportFailureReason))
            {
                Group->SetStringField(TEXT("status"), TEXT("failed"));
                Group->SetStringField(TEXT("reason"), ImportFailureReason);
                ImportedGroups.Add(JsonObjectValue(Group));
                AddIssue(Issues, TEXT("error"), TEXT("import.asset_task_failed"), FString::Printf(TEXT("Unreal AssetImportTask failed for source file %s: %s"), *SourceFile, *ImportFailureReason));
                ++ErrorCount;
                continue;
            }
        }

        TArray<UPackage*> PackagesToSave;
        TArray<TSharedPtr<FJsonValue>> ImportedAssetObjects;
        for (UObject* ImportedAsset : ImportedAssets)
        {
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
    Observation->SetStringField(TEXT("status"), TEXT("observation_bundle_ready"));
    Observation->SetObjectField(TEXT("validation"), Validation);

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
            AppendStaticMeshUvImages(StaticMesh, AssetData, OutputDir, VisualImages);
        }
        else if (UTexture2D* Texture = Cast<UTexture2D>(Asset))
        {
            VisualImages.Add(JsonObjectValue(RenderTextureSourcePreview(Texture, AssetData, OutputDir)));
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
    Observation->SetNumberField(TEXT("assets_with_visuals"), AssetsWithVisuals);
    Observation->SetStringField(TEXT("visual_status"), AssetsWithVisuals == AssetPaths.Num() && AssetsWithVisuals > 0 ? TEXT("rendered") : TEXT("partial"));
    Observation->SetStringField(TEXT("visual_reason"), TEXT("The commandlet writes visual evidence from real UE asset data. It rejects blank editor thumbnails, renders static mesh front/back/left/right/top/bottom/three-quarter wire projections and UV layouts from LOD0 mesh descriptions, and writes texture source previews. Viewport-only overlays such as lit material mode, collision overlay, normals/tangents, skeleton weights, and before/after comparisons remain listed as required views when the asset class needs deeper editor review."));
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
        TEXT("uv"),
        TEXT("material")
    };
    Observation->SetArrayField(TEXT("required_visual_views"), ToJsonStringArray(RequiredViews));
    return Observation;
}
}

UCodexAssetAutomationCommandlet::UCodexAssetAutomationCommandlet()
{
    IsClient = false;
    IsEditor = true;
    LogToConsole = true;
    ShowErrorCount = true;
}

int32 UCodexAssetAutomationCommandlet::Main(const FString& Params)
{
    FString Mode;
    FString RequestPath;
    FString OutPath;

    FParse::Value(*Params, TEXT("Mode="), Mode);
    FParse::Value(*Params, TEXT("Request="), RequestPath);
    FParse::Value(*Params, TEXT("Out="), OutPath);

    if (Mode.IsEmpty())
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Missing -Mode=<Capability|Validate|PlanExport|ExecuteExport|Observe|ImportAssets>"));
        return 1;
    }
    if (OutPath.IsEmpty())
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Missing -Out=<report.json>"));
        return 1;
    }

    TSharedRef<FJsonObject> Output = MakeShared<FJsonObject>();
    if (Mode.Equals(TEXT("Capability"), ESearchCase::IgnoreCase))
    {
        Output = BuildCapabilityObject();
    }
    else
    {
        TSharedPtr<FJsonObject> Request;
        FString Error;
        if (RequestPath.IsEmpty() || !ReadJsonFile(RequestPath, Request, Error))
        {
            UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("%s"), *Error);
            return 1;
        }

        if (Mode.Equals(TEXT("Validate"), ESearchCase::IgnoreCase))
        {
            Output = BuildValidationReport(Request);
        }
        else if (Mode.Equals(TEXT("PlanExport"), ESearchCase::IgnoreCase))
        {
            Output = BuildPlanReport(Request);
        }
        else if (Mode.Equals(TEXT("ExecuteExport"), ESearchCase::IgnoreCase))
        {
            Output = ExecuteExport(Request);
        }
        else if (Mode.Equals(TEXT("Observe"), ESearchCase::IgnoreCase))
        {
            Output = BuildObservationBundle(Request);
        }
        else if (Mode.Equals(TEXT("ImportAssets"), ESearchCase::IgnoreCase))
        {
            Output = ImportAssetsIntoSandbox(Request);
        }
        else
        {
            UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Unknown mode: %s"), *Mode);
            return 1;
        }
    }

    if (!WriteJsonFile(OutPath, Output))
    {
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Failed to write output JSON: %s"), *OutPath);
        return 1;
    }

    UE_LOG(LogCodexAssetAutomationCommandlet, Display, TEXT("Wrote %s"), *OutPath);
    return 0;
}
