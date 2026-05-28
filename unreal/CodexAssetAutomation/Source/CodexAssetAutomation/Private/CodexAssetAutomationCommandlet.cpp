#include "CodexAssetAutomationCommandlet.h"

#include "CodexAssetAutomationBPLibrary.h"
#include "CodexVehicleControlRigUnits.h"
#include "CodexVehicleShowcaseDriveComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/WidgetAnimation.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetCompilingManager.h"
#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "BoneWeights.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetNavigation.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "ControlRig.h"
#include "ControlRigComponent.h"
#include "ControlRigBlueprintFactory.h"
#include "ControlRigBlueprintLegacy.h"
#include "ControlRigGizmoLibrary.h"
#include "Dom/JsonObject.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Editor.h"
#include "EditorFramework/AssetImportData.h"
#include "FileHelpers.h"
#include "Factories/FbxAnimSequenceImportData.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxSkeletalMeshImportData.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "Factories/MaterialFactoryNew.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "IAssetTools.h"
#include "ImageUtils.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "MaterialExpressionIO.h"
#include "MaterialEditingLibrary.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialFunctionInterface.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceConstant.h"
#include "MeshReductionSettings.h"
#include "MeshDescription.h"
#include "MeshUtilitiesCommon.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/FeedbackContext.h"
#include "Misc/EngineVersion.h"
#include "Misc/ObjectThumbnail.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ModularRig.h"
#include "MovieScene.h"
#include "NiagaraComponent.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterFactoryNew.h"
#include "NiagaraEditorSettings.h"
#include "NiagaraEditorUtilities.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemFactoryNew.h"
#include "ObjectTools.h"
#include "OverlappingCorners.h"
#include "PackageMigrationContext.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "PhysicsEngine/ConvexElem.h"
#include "ReferenceSkeleton.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "RigVMModel/RigVMClient.h"
#include "RigVMModel/RigVMController.h"
#include "RigVMModel/RigVMGraph.h"
#include "RigVMModel/RigVMNode.h"
#include "RigVMModel/RigVMPin.h"
#include "RigVMModel/Nodes/RigVMUnitNode.h"
#include "Rigs/RigHierarchy.h"
#include "Rigs/RigHierarchyController.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Sections/MovieSceneFloatSection.h"
#include "SkeletalMeshAttributes.h"
#include "SkeletalMeshOperations.h"
#include "SkeletalMeshTypes.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "Slate/WidgetRenderer.h"
#include "RenderingThread.h"
#include "PhysicsEngine/SphereElem.h"
#include "PhysicsEngine/SphylElem.h"
#include "Stateless/NiagaraStatelessEmitter.h"
#include "Stateless/NiagaraStatelessEmitterTemplate.h"
#include "Stateless/NiagaraStatelessSpawnInfo.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshOperations.h"
#include "StaticMeshResources.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"
#include "Units/Execution/RigUnit_BeginExecution.h"
#include "Units/Execution/RigUnit_PrepareForExecution.h"
#include "Units/Hierarchy/RigUnit_GetControlTransform.h"
#include "Units/Hierarchy/RigUnit_SetTransform.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/SWidget.h"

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

TSharedPtr<FJsonObject> CloneJsonObject(const TSharedRef<FJsonObject>& Object)
{
    FString Text;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
    if (!FJsonSerializer::Serialize(Object, Writer))
    {
        return nullptr;
    }
    return ParseJsonObjectString(Text);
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

bool SaveAuthoredAssetPackage(UObject* AuthoredAsset);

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
    if (Asset->IsA<UMaterialFunctionInterface>())
    {
        return TEXT("material_functions");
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
    if (UBlueprint* Blueprint = Cast<UBlueprint>(Asset))
    {
        if ((Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
            || (Blueprint->ParentClass && Blueprint->ParentClass->IsChildOf(AActor::StaticClass())))
        {
            return TEXT("actor_blueprints");
        }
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
    else if (Domain == TEXT("materials") || Domain == TEXT("material_instances") || Domain == TEXT("material_functions"))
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
    else if (Domain == TEXT("actor_blueprints"))
    {
        ReportText = UCodexAssetAutomationBPLibrary::BuildActorBlueprintReportJson(Asset);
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

bool StringContainsUnknownToken(const FString& Value)
{
    return Value == TEXT("unknown") || Value.Contains(TEXT("unknown"));
}

bool ReportContainsUnknown(const TSharedPtr<FJsonObject>& Object);

bool JsonValueContainsUnknown(const TSharedPtr<FJsonValue>& Value)
{
    if (!Value.IsValid())
    {
        return false;
    }

    if (Value->Type == EJson::String)
    {
        return StringContainsUnknownToken(Value->AsString());
    }
    if (Value->Type == EJson::Object)
    {
        return ReportContainsUnknown(Value->AsObject());
    }
    if (Value->Type == EJson::Array)
    {
        for (const TSharedPtr<FJsonValue>& Item : Value->AsArray())
        {
            if (JsonValueContainsUnknown(Item))
            {
                return true;
            }
        }
    }
    return false;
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
        if (JsonValueContainsUnknown(Pair.Value))
        {
            return true;
        }
    }
    return false;
}

bool ReportContainsFailedStatus(const TSharedPtr<FJsonObject>& Object)
{
    if (!Object.IsValid())
    {
        return true;
    }

    FString Status;
    if (Object->TryGetStringField(TEXT("status"), Status) && Status == TEXT("failed"))
    {
        return true;
    }

    for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Object->Values)
    {
        if (!Pair.Value.IsValid())
        {
            continue;
        }
        if (Pair.Value->Type == EJson::Object)
        {
            if (ReportContainsFailedStatus(Pair.Value->AsObject()))
            {
                return true;
            }
        }
        else if (Pair.Value->Type == EJson::Array)
        {
            const TArray<TSharedPtr<FJsonValue>>& Array = Pair.Value->AsArray();
            for (const TSharedPtr<FJsonValue>& Item : Array)
            {
                if (Item.IsValid() && Item->Type == EJson::Object && ReportContainsFailedStatus(Item->AsObject()))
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
        bool bFlippedNormals = false;
        if (Report->TryGetBoolField(TEXT("flipped_normals"), bFlippedNormals) && bFlippedNormals)
        {
            AddIssue(Issues, TEXT("warning"), TEXT("mesh.normal_orientation_mismatch"), TEXT("Static mesh contains triangles whose geometric normal opposes the stored vertex normals"));
        }
        const TSharedPtr<FJsonObject>* NormalsTangents = nullptr;
        if (Report->TryGetObjectField(TEXT("normals_tangents"), NormalsTangents) && NormalsTangents && NormalsTangents->IsValid())
        {
            double InvalidNormalCount = 0.0;
            double InvalidTangentCount = 0.0;
            (*NormalsTangents)->TryGetNumberField(TEXT("invalid_normal_count"), InvalidNormalCount);
            (*NormalsTangents)->TryGetNumberField(TEXT("invalid_tangent_count"), InvalidTangentCount);
            if (InvalidNormalCount > 0.0)
            {
                AddIssue(
                    Issues,
                    TEXT("error"),
                    TEXT("mesh.invalid_normals"),
                    FString::Printf(TEXT("Static mesh source MeshDescription contains %.0f non-finite or zero-length normals"), InvalidNormalCount));
            }
            if (InvalidTangentCount > 0.0)
            {
                AddIssue(
                    Issues,
                    TEXT("warning"),
                    TEXT("mesh.invalid_tangents"),
                    FString::Printf(TEXT("Static mesh source MeshDescription contains %.0f non-finite or zero-length tangents; UE render data may rebuild tangents, but source data requires review"), InvalidTangentCount));
            }
        }
        double CollisionCount = 0.0;
        if (Report->TryGetNumberField(TEXT("simple_collision_count"), CollisionCount) && CollisionCount <= 0.0)
        {
            AddIssue(Issues, TEXT("warning"), TEXT("collision.simple_missing"), TEXT("Static mesh has no simple collision primitives"));
        }
        const TArray<TSharedPtr<FJsonValue>>* Lods = nullptr;
        if (Report->TryGetArrayField(TEXT("lods"), Lods) && Lods)
        {
            for (int32 LODIndex = 1; LODIndex < Lods->Num(); ++LODIndex)
            {
                const TSharedPtr<FJsonObject> PreviousLod = (*Lods)[LODIndex - 1].IsValid() && (*Lods)[LODIndex - 1]->Type == EJson::Object
                    ? (*Lods)[LODIndex - 1]->AsObject()
                    : nullptr;
                const TSharedPtr<FJsonObject> CurrentLod = (*Lods)[LODIndex].IsValid() && (*Lods)[LODIndex]->Type == EJson::Object
                    ? (*Lods)[LODIndex]->AsObject()
                    : nullptr;
                if (!PreviousLod.IsValid() || !CurrentLod.IsValid())
                {
                    continue;
                }

                double PreviousTriangles = 0.0;
                double CurrentTriangles = 0.0;
                double RequestedPercentTriangles = 1.0;
                const bool bHasTriangleData = PreviousLod->TryGetNumberField(TEXT("triangle_count"), PreviousTriangles)
                    && CurrentLod->TryGetNumberField(TEXT("triangle_count"), CurrentTriangles);
                const bool bHasRequestedReduction = CurrentLod->TryGetNumberField(TEXT("reduction_percent_triangles"), RequestedPercentTriangles)
                    && RequestedPercentTriangles < 1.0 - UE_KINDA_SMALL_NUMBER;
                if (!bHasTriangleData || !bHasRequestedReduction)
                {
                    continue;
                }

                if (PreviousTriangles <= 64.0 && CurrentTriangles >= PreviousTriangles)
                {
                    AddIssue(
                        Issues,
                        TEXT("warning"),
                        TEXT("lod.reduction_below_engine_floor"),
                        FString::Printf(TEXT("LOD%d requested %.3f triangle reduction but the source LOD has %.0f triangles, at or below UE's automatic static mesh reduction floor."), LODIndex, RequestedPercentTriangles, PreviousTriangles)
                    );
                }
                else if (CurrentTriangles >= PreviousTriangles)
                {
                    AddIssue(
                        Issues,
                        TEXT("warning"),
                        TEXT("lod.reduction_no_effect"),
                        FString::Printf(TEXT("LOD%d requested %.3f triangle reduction but triangle count stayed %.0f from previous LOD %.0f."), LODIndex, RequestedPercentTriangles, CurrentTriangles, PreviousTriangles)
                    );
                }
            }
        }
        const TSharedPtr<FJsonObject>* LightmapUvChannel = nullptr;
        if (Report->TryGetObjectField(TEXT("lightmap_uv_channel"), LightmapUvChannel) && LightmapUvChannel && LightmapUvChannel->IsValid())
        {
            FString LightmapUvStatus;
            if ((*LightmapUvChannel)->TryGetStringField(TEXT("status"), LightmapUvStatus) && LightmapUvStatus == TEXT("failed"))
            {
                double CoordinateIndex = 0.0;
                double AvailableChannelCount = 0.0;
                (*LightmapUvChannel)->TryGetNumberField(TEXT("coordinate_index"), CoordinateIndex);
                (*LightmapUvChannel)->TryGetNumberField(TEXT("available_channel_count"), AvailableChannelCount);
                AddIssue(
                    Issues,
                    TEXT("error"),
                    TEXT("static_mesh.lightmap_uv_channel_unavailable"),
                    FString::Printf(TEXT("Static mesh lightmap coordinate index %.0f is unavailable; UV channel count is %.0f"), CoordinateIndex, AvailableChannelCount)
                );
            }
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

        if (Domain == TEXT("materials") || Domain == TEXT("material_instances"))
        {
            const TSharedPtr<FJsonObject>* Graph = nullptr;
            if (Report->TryGetObjectField(TEXT("graph"), Graph) && Graph && Graph->IsValid())
            {
                FString GraphStatus;
                double NodeCount = 0.0;
                const bool bExtracted = (*Graph)->TryGetStringField(TEXT("status"), GraphStatus) && GraphStatus == TEXT("extracted");
                const bool bHasNodeCount = (*Graph)->TryGetNumberField(TEXT("node_count"), NodeCount);
                bool bHasConnectedInput = false;
                const TArray<TSharedPtr<FJsonValue>>* MaterialInputs = nullptr;
                if ((*Graph)->TryGetArrayField(TEXT("material_inputs"), MaterialInputs) && MaterialInputs)
                {
                    for (const TSharedPtr<FJsonValue>& InputValue : *MaterialInputs)
                    {
                        const TSharedPtr<FJsonObject> Input = InputValue.IsValid() && InputValue->Type == EJson::Object
                            ? InputValue->AsObject()
                            : nullptr;
                        bool bConnected = false;
                        if (Input.IsValid() && Input->TryGetBoolField(TEXT("connected"), bConnected) && bConnected)
                        {
                            bHasConnectedInput = true;
                            break;
                        }
                    }
                }

                if (bExtracted && bHasNodeCount && NodeCount <= 0.0 && !bHasConnectedInput)
                {
                    AddIssue(
                        Issues,
                        TEXT("error"),
                        TEXT("material.graph_empty"),
                        Domain == TEXT("material_instances")
                            ? TEXT("Material instance parent graph has no nodes and no connected root inputs")
                            : TEXT("Material graph has no nodes and no connected root inputs")
                    );
                }
            }
        }
    }
    else if (Domain == TEXT("material_functions"))
    {
        FString ValidationStatus;
        if (Report->TryGetStringField(TEXT("validation_status"), ValidationStatus) && ValidationStatus != TEXT("passed"))
        {
            AddIssue(Issues, TEXT("error"), TEXT("material_function.validation_status"), FString::Printf(TEXT("Material function validation status is %s"), *ValidationStatus));
        }

        const TSharedPtr<FJsonObject>* Graph = nullptr;
        if (Report->TryGetObjectField(TEXT("graph"), Graph) && Graph && Graph->IsValid())
        {
            FString GraphStatus;
            double NodeCount = 0.0;
            double OutputCount = 0.0;
            double InputCount = 0.0;
            const bool bExtracted = (*Graph)->TryGetStringField(TEXT("status"), GraphStatus) && GraphStatus == TEXT("extracted");
            (*Graph)->TryGetNumberField(TEXT("node_count"), NodeCount);
            (*Graph)->TryGetNumberField(TEXT("function_output_count"), OutputCount);
            (*Graph)->TryGetNumberField(TEXT("function_input_count"), InputCount);
            if (!bExtracted)
            {
                AddIssue(Issues, TEXT("error"), TEXT("material_function.graph_unavailable"), TEXT("Material function graph could not be extracted"));
            }
            if (NodeCount <= 0.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("material_function.graph_empty"), TEXT("Material function graph has no expression nodes"));
            }
            if (OutputCount <= 0.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("material_function.output_missing"), TEXT("Material function exposes no function output"));
            }

            FString Usage;
            Report->TryGetStringField(TEXT("usage"), Usage);
            if (Usage == TEXT("MaterialLayerBlend") && InputCount < 2.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("material_function.layer_blend_inputs_missing"), TEXT("Material layer blend function exposes fewer than two material-attribute inputs"));
            }
        }
        else
        {
            AddIssue(Issues, TEXT("error"), TEXT("material_function.graph_missing"), TEXT("Material function report is missing graph data"));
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
            double NonNormalized = 0.0;
            if ((*SkinWeights)->TryGetNumberField(TEXT("non_normalized_weight_sum_vertices"), NonNormalized) && NonNormalized > 0.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("skeletal.non_normalized_skin_weights"), FString::Printf(TEXT("Skeletal mesh has %.0f vertices whose skin weights do not sum to the expected normalized value"), NonNormalized));
            }
            double InvalidBoneMapInfluences = 0.0;
            if ((*SkinWeights)->TryGetNumberField(TEXT("invalid_bone_map_influences"), InvalidBoneMapInfluences) && InvalidBoneMapInfluences > 0.0)
            {
                AddIssue(Issues, TEXT("error"), TEXT("skeletal.invalid_bone_map_influences"), FString::Printf(TEXT("Skeletal mesh has %.0f skin-weight influences that reference invalid section bone-map entries"), InvalidBoneMapInfluences));
            }
        }

        const TSharedPtr<FJsonObject>* MaterialSlots = nullptr;
        if (Report->TryGetObjectField(TEXT("material_slots"), MaterialSlots) && MaterialSlots && MaterialSlots->IsValid())
        {
            double UnknownMaterialTriangles = 0.0;
            if ((*MaterialSlots)->TryGetNumberField(TEXT("unknown_material_triangle_count"), UnknownMaterialTriangles) && UnknownMaterialTriangles > 0.0)
            {
                AddIssue(Issues, TEXT("warning"), TEXT("skeletal.material_slots_unresolved"), FString::Printf(TEXT("Skeletal mesh has %.0f LOD0 triangles whose section material could not be resolved to a material asset"), UnknownMaterialTriangles));
            }
        }
    }
    else if (Domain == TEXT("niagara_vfx"))
    {
        const TSharedPtr<FJsonObject>* Emitters = nullptr;
        if (Report->TryGetObjectField(TEXT("emitters"), Emitters) && Emitters && Emitters->IsValid())
        {
            FString EmitterStatus;
            if ((*Emitters)->TryGetStringField(TEXT("status"), EmitterStatus) && EmitterStatus == TEXT("failed"))
            {
                FString IssueCode;
                if (!(*Emitters)->TryGetStringField(TEXT("issue_code"), IssueCode) || IssueCode.IsEmpty())
                {
                    IssueCode = TEXT("niagara.emitters_failed");
                }
                FString Reason;
                (*Emitters)->TryGetStringField(TEXT("reason"), Reason);
                AddIssue(Issues, TEXT("error"), IssueCode, Reason.IsEmpty() ? TEXT("Niagara emitter validation failed") : Reason);
            }
        }

        const TSharedPtr<FJsonObject>* SpawnRate = nullptr;
        if (Report->TryGetObjectField(TEXT("spawn_rate"), SpawnRate) && SpawnRate && SpawnRate->IsValid())
        {
            FString SpawnRateStatus;
            if ((*SpawnRate)->TryGetStringField(TEXT("status"), SpawnRateStatus) && SpawnRateStatus == TEXT("failed"))
            {
                FString IssueCode;
                if (!(*SpawnRate)->TryGetStringField(TEXT("issue_code"), IssueCode) || IssueCode.IsEmpty())
                {
                    IssueCode = TEXT("niagara.spawn_rate_failed");
                }
                FString Reason;
                (*SpawnRate)->TryGetStringField(TEXT("reason"), Reason);
                AddIssue(Issues, TEXT("error"), IssueCode, Reason.IsEmpty() ? TEXT("Niagara spawn-rate validation failed") : Reason);
            }
        }
    }
    else if (Domain == TEXT("widgets_ui"))
    {
        const TSharedPtr<FJsonObject>* Navigation = nullptr;
        if (Report->TryGetObjectField(TEXT("controller_navigation"), Navigation) && Navigation && Navigation->IsValid())
        {
            FString NavigationStatus;
            (*Navigation)->TryGetStringField(TEXT("status"), NavigationStatus);
            double FocusableWidgetCount = 0.0;
            double FocusableWithoutExplicitNavigationCount = 0.0;
            (*Navigation)->TryGetNumberField(TEXT("focusable_widget_count"), FocusableWidgetCount);
            (*Navigation)->TryGetNumberField(TEXT("focusable_without_explicit_navigation_count"), FocusableWithoutExplicitNavigationCount);
            if (NavigationStatus == TEXT("checked_with_warnings")
                || (FocusableWidgetCount > 1.0 && FocusableWithoutExplicitNavigationCount > 0.0))
            {
                AddIssue(
                    Issues,
                    TEXT("warning"),
                    TEXT("widget.controller_navigation_missing"),
                    TEXT("Widget blueprint has multiple focusable widgets without explicit controller navigation coverage"));
            }
        }
    }
    else if (Domain == TEXT("animations"))
    {
        const TSharedPtr<FJsonObject>* SampledFrames = nullptr;
        if (Report->TryGetObjectField(TEXT("sampled_frames"), SampledFrames) && SampledFrames && SampledFrames->IsValid())
        {
            FString SampleStatus;
            if ((*SampledFrames)->TryGetStringField(TEXT("status"), SampleStatus) && SampleStatus == TEXT("failed"))
            {
                AddIssue(Issues, TEXT("error"), TEXT("animation.root_track_sample_failed"), TEXT("Animation root-track transform sampling failed"));
            }
        }

        const TSharedPtr<FJsonObject>* PerBonePoseSamples = nullptr;
        if (Report->TryGetObjectField(TEXT("per_bone_pose_samples"), PerBonePoseSamples) && PerBonePoseSamples && PerBonePoseSamples->IsValid())
        {
            FString SampleStatus;
            if ((*PerBonePoseSamples)->TryGetStringField(TEXT("status"), SampleStatus) && SampleStatus == TEXT("failed"))
            {
                AddIssue(Issues, TEXT("error"), TEXT("animation.per_bone_pose_sample_failed"), TEXT("Animation per-bone local transform sampling failed"));
            }
        }
    }

    if (ReportContainsUnknown(Report))
    {
        AddIssue(Issues, TEXT("waiver_required"), TEXT("validation.unknown_fields"), TEXT("Report contains one or more explicit unknown fields"));
    }

    if (ReportContainsFailedStatus(Report))
    {
        AddIssue(Issues, TEXT("error"), TEXT("validation.failed_fields"), TEXT("Report contains one or more failed validator sections"));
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
        UObject* LoadedAsset = LoadObject<UObject>(nullptr, *OutAssetData.GetSoftObjectPath().ToString(), nullptr, LOAD_EditorOnly);
        if (LoadedAsset && LoadedAsset->GetOutermost())
        {
            LoadedAsset->GetOutermost()->FullyLoad();
        }
        return LoadedAsset ? LoadedAsset : OutAssetData.GetAsset();
    }

    const FString ObjectPath = AssetPath.Contains(TEXT(".")) ? AssetPath : PackageNameToObjectPath(NormalizePackageName(AssetPath));
    UObject* LoadedAsset = LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
    if (LoadedAsset && LoadedAsset->GetOutermost())
    {
        LoadedAsset->GetOutermost()->FullyLoad();
    }
    return LoadedAsset;
}

UAssetImportData* GetAssetImportDataForObject(UObject* Asset)
{
#if WITH_EDITORONLY_DATA
    if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(Asset))
    {
        return StaticMesh->GetAssetImportData();
    }
    if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Asset))
    {
        return SkeletalMesh->GetAssetImportData();
    }
    if (UAnimSequence* Sequence = Cast<UAnimSequence>(Asset))
    {
        return Sequence->AssetImportData;
    }
    if (UTexture* Texture = Cast<UTexture>(Asset))
    {
        return Texture->AssetImportData;
    }
    if (USoundWave* SoundWave = Cast<USoundWave>(Asset))
    {
        return SoundWave->AssetImportData;
    }
    if (UMaterialInterface* Material = Cast<UMaterialInterface>(Asset))
    {
        return Material->AssetImportData;
    }
#endif
    return nullptr;
}

void SetAssetImportDataForObject(UObject* Asset, UAssetImportData* ImportData)
{
#if WITH_EDITORONLY_DATA
    if (!IsValid(Asset) || ImportData == nullptr)
    {
        return;
    }
    if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(Asset))
    {
        StaticMesh->SetAssetImportData(ImportData);
        return;
    }
    if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Asset))
    {
        SkeletalMesh->SetAssetImportData(ImportData);
        return;
    }
    if (UAnimSequence* Sequence = Cast<UAnimSequence>(Asset))
    {
        Sequence->AssetImportData = ImportData;
        return;
    }
    if (UTexture* Texture = Cast<UTexture>(Asset))
    {
        Texture->AssetImportData = ImportData;
        return;
    }
    if (USoundWave* SoundWave = Cast<USoundWave>(Asset))
    {
        SoundWave->AssetImportData = ImportData;
        return;
    }
    if (UMaterialInterface* Material = Cast<UMaterialInterface>(Asset))
    {
        Material->AssetImportData = ImportData;
        return;
    }
#endif
}

void EnsureAssetImportSourceFile(UObject* Asset, const FString& SourceFile)
{
#if WITH_EDITORONLY_DATA
    if (!IsValid(Asset) || SourceFile.IsEmpty())
    {
        return;
    }

    UAssetImportData* ImportData = GetAssetImportDataForObject(Asset);
    if (ImportData == nullptr)
    {
        ImportData = NewObject<UAssetImportData>(Asset, UAssetImportData::StaticClass(), NAME_None, RF_Transactional);
        SetAssetImportDataForObject(Asset, ImportData);
    }
    if (ImportData != nullptr)
    {
        ImportData->Update(SourceFile);
    }
#endif
}

void AppendAssetImportDataFields(TSharedRef<FJsonObject> Object, UObject* Asset)
{
    UAssetImportData* ImportData = GetAssetImportDataForObject(Asset);
    Object->SetBoolField(TEXT("has_asset_import_data"), ImportData != nullptr);
    if (ImportData == nullptr)
    {
        Object->SetNumberField(TEXT("asset_import_source_file_count"), 0);
        Object->SetArrayField(TEXT("asset_import_source_files"), TArray<TSharedPtr<FJsonValue>>());
        return;
    }

    TArray<FString> SourceFilenames;
    ImportData->ExtractFilenames(SourceFilenames);
    TArray<TSharedPtr<FJsonValue>> SourceFilenameValues;
    for (const FString& SourceFilename : SourceFilenames)
    {
        SourceFilenameValues.Add(JsonString(FPaths::ConvertRelativePathToFull(SourceFilename)));
    }

    Object->SetStringField(TEXT("asset_import_data_class"), ImportData->GetClass() ? ImportData->GetClass()->GetName() : FString());
    Object->SetNumberField(TEXT("asset_import_source_file_count"), SourceFilenames.Num());
    Object->SetArrayField(TEXT("asset_import_source_files"), SourceFilenameValues);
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

TSharedRef<FJsonObject> PackageFileObject(IAssetRegistry& AssetRegistry, const FName& PackageName, const FString& DestinationContentPath)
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
    FAssetData AssetData;
    UObject* Asset = LoadAssetFromPath(AssetRegistry, PackageString, AssetData);
    if (IsValid(Asset))
    {
        Object->SetBoolField(TEXT("asset_loadable_for_provenance"), true);
        Object->SetStringField(TEXT("asset_object_path"), Asset->GetPathName());
        Object->SetStringField(TEXT("asset_class"), Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
        Object->SetStringField(TEXT("domain"), DomainForAsset(Asset));
        AppendAssetImportDataFields(Object, Asset);
        double SourceFileCount = 0.0;
        Object->TryGetNumberField(TEXT("asset_import_source_file_count"), SourceFileCount);
        Object->SetBoolField(TEXT("requires_external_provenance"), SourceFileCount > 0.0);
    }
    else
    {
        Object->SetBoolField(TEXT("asset_loadable_for_provenance"), false);
        Object->SetBoolField(TEXT("has_asset_import_data"), false);
        Object->SetNumberField(TEXT("asset_import_source_file_count"), 0);
        Object->SetArrayField(TEXT("asset_import_source_files"), TArray<TSharedPtr<FJsonValue>>());
        Object->SetBoolField(TEXT("requires_external_provenance"), false);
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
        FString MaterialPath;
        FColor Color = FColor::White;
        int32 TriangleCount = 0;
    };

    TMap<FVertexID, FVector2d> Projected;
    TMap<FVertexID, double> DepthByVertex;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());

    for (const FVertexID VertexID : MeshDescription.Vertices().GetElementIDs())
    {
        const FVector3f Position3f = MeshDescription.GetVertexPosition(VertexID);
        const FVector3d Position(Position3f.X, Position3f.Y, Position3f.Z);
        const FVector2d ProjectedPoint(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected.Add(VertexID, ProjectedPoint);
        DepthByVertex.Add(VertexID, FVector3d::DotProduct(Position, W));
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
        Pixel = FColor(248, 248, 244, 255);
    }

    FStaticMeshConstAttributes Attributes(MeshDescription);
    const TPolygonGroupAttributesConstRef<FName> PolygonGroupMaterialSlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
    const TArray<FStaticMaterial>& StaticMaterials = StaticMesh->GetStaticMaterials();

    TArray<FProjectedMaterialTriangle> TrianglesToDraw;
    TArray<FMaterialSlotProjectionStats> SlotStats;
    TMap<FString, int32> SlotStatsByKey;
    int32 TriangleCount = 0;
    int32 FilledTriangleCount = 0;
    int32 UnknownSlotTriangleCount = 0;

    auto ResolveStats = [&](const FName SlotName, const int32 MaterialIndex) -> FMaterialSlotProjectionStats&
    {
        FString MaterialPath;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        if (StaticMaterials.IsValidIndex(MaterialIndex))
        {
            const FStaticMaterial& StaticMaterial = StaticMaterials[MaterialIndex];
            MaterialSlotName = StaticMaterial.MaterialSlotName;
            ImportedMaterialSlotName = StaticMaterial.ImportedMaterialSlotName;
            if (UMaterialInterface* MaterialInterface = StaticMaterial.MaterialInterface.Get())
            {
                MaterialPath = MaterialInterface->GetPathName();
            }
        }

        const FString SlotKey = FString::Printf(
            TEXT("%s|%d|%s|%s|%s"),
            *SlotName.ToString(),
            MaterialIndex,
            *MaterialSlotName.ToString(),
            *ImportedMaterialSlotName.ToString(),
            *MaterialPath);

        if (const int32* ExistingIndex = SlotStatsByKey.Find(SlotKey))
        {
            return SlotStats[*ExistingIndex];
        }

        const int32 NewIndex = SlotStats.AddDefaulted();
        SlotStatsByKey.Add(SlotKey, NewIndex);
        FMaterialSlotProjectionStats& Stats = SlotStats[NewIndex];
        Stats.SlotName = SlotName;
        Stats.MaterialIndex = MaterialIndex;
        Stats.MaterialSlotName = MaterialSlotName;
        Stats.ImportedMaterialSlotName = ImportedMaterialSlotName;
        Stats.MaterialPath = MaterialPath;
        Stats.Color = StableObservationColor(MaterialPath.IsEmpty() ? SlotKey : MaterialPath);
        return Stats;
    };

    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }

        const FVertexID VertexA = MeshDescription.GetVertexInstanceVertex(VertexInstances[0]);
        const FVertexID VertexB = MeshDescription.GetVertexInstanceVertex(VertexInstances[1]);
        const FVertexID VertexC = MeshDescription.GetVertexInstanceVertex(VertexInstances[2]);
        const FVector2d* AProjected = Projected.Find(VertexA);
        const FVector2d* BProjected = Projected.Find(VertexB);
        const FVector2d* CProjected = Projected.Find(VertexC);
        const double* DepthA = DepthByVertex.Find(VertexA);
        const double* DepthB = DepthByVertex.Find(VertexB);
        const double* DepthC = DepthByVertex.Find(VertexC);
        if (AProjected == nullptr || BProjected == nullptr || CProjected == nullptr || DepthA == nullptr || DepthB == nullptr || DepthC == nullptr)
        {
            continue;
        }

        const FPolygonGroupID PolygonGroupID = MeshDescription.GetTrianglePolygonGroup(TriangleID);
        const FName SlotName = PolygonGroupID != INDEX_NONE ? PolygonGroupMaterialSlotNames[PolygonGroupID] : NAME_None;
        int32 MaterialIndex = SlotName.IsNone() ? INDEX_NONE : StaticMesh->GetMaterialIndexFromImportedMaterialSlotName(SlotName);
        if (MaterialIndex == INDEX_NONE && !SlotName.IsNone())
        {
            MaterialIndex = StaticMesh->GetMaterialIndex(SlotName);
        }

        FMaterialSlotProjectionStats& Stats = ResolveStats(SlotName, MaterialIndex);
        ++Stats.TriangleCount;
        ++TriangleCount;
        if (MaterialIndex == INDEX_NONE || SlotName.IsNone())
        {
            ++UnknownSlotTriangleCount;
        }

        FProjectedMaterialTriangle ProjectedTriangle;
        ProjectedTriangle.A = ProjectedPointToPixel(*AProjected, Min, Max, Size, Margin);
        ProjectedTriangle.B = ProjectedPointToPixel(*BProjected, Min, Max, Size, Margin);
        ProjectedTriangle.C = ProjectedPointToPixel(*CProjected, Min, Max, Size, Margin);
        ProjectedTriangle.FillColor = Stats.Color;
        ProjectedTriangle.Depth = (*DepthA + *DepthB + *DepthC) / 3.0;
        TrianglesToDraw.Add(ProjectedTriangle);
    }

    TrianglesToDraw.Sort([](const FProjectedMaterialTriangle& A, const FProjectedMaterialTriangle& B)
    {
        return A.Depth < B.Depth;
    });

    const FColor EdgeColor(32, 32, 32, 180);
    for (const FProjectedMaterialTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, Triangle.FillColor);
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, EdgeColor, 1);
        ++FilledTriangleCount;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_slots_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    SlotStats.Sort([](const FMaterialSlotProjectionStats& A, const FMaterialSlotProjectionStats& B)
    {
        if (A.MaterialIndex != B.MaterialIndex)
        {
            return A.MaterialIndex < B.MaterialIndex;
        }
        return A.SlotName.LexicalLess(B.SlotName);
    });

    TArray<TSharedPtr<FJsonValue>> SlotObjects;
    for (const FMaterialSlotProjectionStats& Stats : SlotStats)
    {
        TSharedRef<FJsonObject> SlotObject = MakeShared<FJsonObject>();
        SlotObject->SetStringField(TEXT("polygon_group_slot_name"), Stats.SlotName.IsNone() ? TEXT("<none>") : Stats.SlotName.ToString());
        SlotObject->SetNumberField(TEXT("material_index"), Stats.MaterialIndex);
        SlotObject->SetStringField(TEXT("material_slot_name"), Stats.MaterialSlotName.IsNone() ? TEXT("<none>") : Stats.MaterialSlotName.ToString());
        SlotObject->SetStringField(TEXT("imported_material_slot_name"), Stats.ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : Stats.ImportedMaterialSlotName.ToString());
        SlotObject->SetStringField(TEXT("material"), Stats.MaterialPath);
        SlotObject->SetNumberField(TEXT("triangle_count"), Stats.TriangleCount);
        SlotObject->SetStringField(TEXT("color_rgba"), ObservationColorToRgbaString(Stats.Color));
        SlotObjects.Add(JsonObjectValue(SlotObject));
    }

    Image->SetStringField(TEXT("status"), UnknownSlotTriangleCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("render_style"), TEXT("filled_lod0_material_slot_projection_with_wire_overlay"));
    Image->SetStringField(TEXT("source"), TEXT("FMeshDescription triangle polygon groups, FStaticMeshConstAttributes.GetPolygonGroupMaterialSlotNames, and UStaticMesh.GetStaticMaterials"));
    Image->SetStringField(TEXT("coverage_note"), TEXT("Maps persisted LOD0 triangles to resolved static mesh material slots. This is an assignment/coverage projection, not a lit shader render."));
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("material_slot_count"), SlotStats.Num());
    Image->SetNumberField(TEXT("unknown_slot_triangle_count"), UnknownSlotTriangleCount);
    Image->SetArrayField(TEXT("material_slots"), SlotObjects);
    return Image;
}

void AppendStaticMeshMaterialSlotImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (MeshDescription == nullptr)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_material_slot_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0_three_quarter"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    VisualImages.Add(JsonObjectValue(RenderStaticMeshMaterialSlotProjection(
        StaticMesh,
        AssetData,
        *MeshDescription,
        OutputDir,
        TEXT("lod0_three_quarter"),
        FVector3d(1.0, -1.0, 0.0),
        FVector3d(0.35, 0.35, 0.87))));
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

struct FObservationLine3d
{
    FVector3d A;
    FVector3d B;
};

FVector2d ProjectObservationPoint(const FVector3d& Point, const FVector3d& U, const FVector3d& V)
{
    return FVector2d(FVector3d::DotProduct(Point, U), FVector3d::DotProduct(Point, V));
}

void ExpandProjectionBounds(const FVector2d& Point, FVector2d& Min, FVector2d& Max)
{
    Min.X = FMath::Min(Min.X, Point.X);
    Min.Y = FMath::Min(Min.Y, Point.Y);
    Max.X = FMath::Max(Max.X, Point.X);
    Max.Y = FMath::Max(Max.Y, Point.Y);
}

void AddBoxObservationLines(const FTransform& Transform, const FVector3d& Extents, TArray<FObservationLine3d>& Lines)
{
    const int32 StartIndex = Lines.Num();
    TArray<FVector3d> Corners;
    Corners.Reserve(8);
    for (const double XSign : { -1.0, 1.0 })
    {
        for (const double YSign : { -1.0, 1.0 })
        {
            for (const double ZSign : { -1.0, 1.0 })
            {
                const FVector Local(XSign * Extents.X, YSign * Extents.Y, ZSign * Extents.Z);
                const FVector World = Transform.TransformPosition(Local);
                Corners.Add(FVector3d(World.X, World.Y, World.Z));
            }
        }
    }

    const int32 Edges[][2] = {
        { 0, 1 }, { 0, 2 }, { 0, 4 }, { 3, 1 }, { 3, 2 }, { 3, 7 },
        { 5, 1 }, { 5, 4 }, { 5, 7 }, { 6, 2 }, { 6, 4 }, { 6, 7 }
    };
    for (const auto& Edge : Edges)
    {
        if (Corners.IsValidIndex(Edge[0]) && Corners.IsValidIndex(Edge[1]))
        {
            Lines.Add({ Corners[Edge[0]], Corners[Edge[1]] });
        }
    }

    if (Lines.Num() == StartIndex)
    {
        Lines.Add({ FVector3d::ZeroVector, FVector3d::ZeroVector });
    }
}

void AddCircleObservationLines(const FTransform& Transform, const double Radius, const FVector3d& LocalAxisA, const FVector3d& LocalAxisB, TArray<FObservationLine3d>& Lines)
{
    constexpr int32 SegmentCount = 32;
    FVector3d Previous = FVector3d::ZeroVector;
    for (int32 SegmentIndex = 0; SegmentIndex <= SegmentCount; ++SegmentIndex)
    {
        const double Angle = (static_cast<double>(SegmentIndex) / SegmentCount) * UE_DOUBLE_TWO_PI;
        const FVector3d Local = LocalAxisA * (FMath::Cos(Angle) * Radius) + LocalAxisB * (FMath::Sin(Angle) * Radius);
        const FVector World = Transform.TransformPosition(FVector(Local.X, Local.Y, Local.Z));
        const FVector3d Current(World.X, World.Y, World.Z);
        if (SegmentIndex > 0)
        {
            Lines.Add({ Previous, Current });
        }
        Previous = Current;
    }
}

TSharedRef<FJsonObject> RenderStaticMeshLodProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 LodIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    const FString FullViewName = FString::Printf(TEXT("lod%d_%s"), LodIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_lod_projection"), AssetPath, FullViewName);
    Image->SetNumberField(TEXT("lod_index"), LodIndex);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FStaticMeshRenderData* RenderData = StaticMesh->GetRenderData();
    if (!RenderData || !RenderData->LODResources.IsValidIndex(LodIndex))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh render data for the requested LOD is unavailable"));
        return Image;
    }

    const FStaticMeshLODResources& LOD = RenderData->LODResources[LodIndex];
    const uint32 VertexCount = LOD.VertexBuffers.PositionVertexBuffer.GetNumVertices();
    const FIndexArrayView Indices = LOD.IndexBuffer.GetArrayView();
    if (VertexCount <= 0 || Indices.Num() < 3)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD render data has no CPU-readable vertices or indices"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(static_cast<int32>(VertexCount));
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (uint32 VertexIndex = 0; VertexIndex < VertexCount; ++VertexIndex)
    {
        const FVector3f Position = LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(VertexIndex);
        const FVector2d Point = ProjectObservationPoint(FVector3d(Position.X, Position.Y, Position.Z), U, V);
        Projected[static_cast<int32>(VertexIndex)] = Point;
        ExpandProjectionBounds(Point, Min, Max);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor EdgeColor(36, 89, 143, 255);
    int32 TriangleCount = 0;
    int32 InvalidIndexCount = 0;
    for (int32 Index = 0; Index + 2 < Indices.Num(); Index += 3)
    {
        const int32 AIndex = static_cast<int32>(Indices[Index]);
        const int32 BIndex = static_cast<int32>(Indices[Index + 1]);
        const int32 CIndex = static_cast<int32>(Indices[Index + 2]);
        if (!Projected.IsValidIndex(AIndex) || !Projected.IsValidIndex(BIndex) || !Projected.IsValidIndex(CIndex))
        {
            ++InvalidIndexCount;
            continue;
        }

        const FIntPoint A = ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin);
        const FIntPoint B = ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin);
        const FIntPoint C = ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin);
        DrawLine(Pixels, Size, Size, A, B, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, B, C, EdgeColor, 1);
        DrawLine(Pixels, Size, Size, C, A, EdgeColor, 1);
        ++TriangleCount;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + FullViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidIndexCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("vertex_count"), static_cast<double>(VertexCount));
    Image->SetNumberField(TEXT("index_count"), Indices.Num());
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetStringField(TEXT("source"), TEXT("UStaticMesh.GetRenderData LODResources PositionVertexBuffer and IndexBuffer"));
    return Image;
}

void AppendStaticMeshLodProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const FStaticMeshRenderData* RenderData = IsValid(StaticMesh) ? StaticMesh->GetRenderData() : nullptr;
    if (!RenderData || RenderData->LODResources.Num() <= 0)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_lod_projection"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh render LOD resources are unavailable"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    const int32 LodCount = RenderData->LODResources.Num();
    for (int32 LodIndex = 0; LodIndex < LodCount; ++LodIndex)
    {
        VisualImages.Add(JsonObjectValue(RenderStaticMeshLodProjection(StaticMesh, AssetData, OutputDir, LodIndex, TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87))));
    }
}

TSharedRef<FJsonObject> RenderStaticMeshNormalsTangents(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_normals_tangents"), AssetPath, TEXT("lod0_three_quarter"));
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (MeshDescription.Triangles().Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 has no triangles for normal/tangent projection"));
        return Image;
    }

    FStaticMeshConstAttributes Attributes(MeshDescription);
    const auto Normals = Attributes.GetVertexInstanceNormals();
    const auto Tangents = Attributes.GetVertexInstanceTangents();
    const FVector3d U = FVector3d(1.0, -1.0, 0.0).GetSafeNormal();
    const FVector3d V = FVector3d(0.35, 0.35, 0.87).GetSafeNormal();
    constexpr double VectorScale = 0.12;

    TArray<FObservationLine3d> EdgeLines;
    TArray<FObservationLine3d> NormalLines;
    TArray<FObservationLine3d> TangentLines;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }

        FVector3d Positions[3];
        FVector3d AverageNormal = FVector3d::ZeroVector;
        FVector3d AverageTangent = FVector3d::ZeroVector;
        for (int32 Corner = 0; Corner < 3; ++Corner)
        {
            const FVertexID VertexID = MeshDescription.GetVertexInstanceVertex(VertexInstances[Corner]);
            const FVector3f Position = MeshDescription.GetVertexPosition(VertexID);
            Positions[Corner] = FVector3d(Position.X, Position.Y, Position.Z);
            const FVector3f Normal = Normals.Get(VertexInstances[Corner]);
            const FVector3f Tangent = Tangents.Get(VertexInstances[Corner]);
            AverageNormal += FVector3d(Normal.X, Normal.Y, Normal.Z);
            AverageTangent += FVector3d(Tangent.X, Tangent.Y, Tangent.Z);
            ExpandProjectionBounds(ProjectObservationPoint(Positions[Corner], U, V), Min, Max);
        }

        EdgeLines.Add({ Positions[0], Positions[1] });
        EdgeLines.Add({ Positions[1], Positions[2] });
        EdgeLines.Add({ Positions[2], Positions[0] });
        const FVector3d Center = (Positions[0] + Positions[1] + Positions[2]) / 3.0;
        const double ApproxEdgeLength = FMath::Max((Positions[0] - Positions[1]).Length(), FMath::Max((Positions[1] - Positions[2]).Length(), (Positions[2] - Positions[0]).Length()));
        const double LineLength = FMath::Max(ApproxEdgeLength * VectorScale, 1.0);
        const FVector3d NormalEnd = Center + AverageNormal.GetSafeNormal() * LineLength;
        const FVector3d TangentEnd = Center + AverageTangent.GetSafeNormal() * LineLength;
        NormalLines.Add({ Center, NormalEnd });
        TangentLines.Add({ Center, TangentEnd });
        ExpandProjectionBounds(ProjectObservationPoint(NormalEnd, U, V), Min, Max);
        ExpandProjectionBounds(ProjectObservationPoint(TangentEnd, U, V), Min, Max);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const auto DrawLine3d = [&Pixels, &Min, &Max, U, V](const FObservationLine3d& Line, const FColor& Color, const int32 Radius)
    {
        DrawLine(
            Pixels,
            640,
            640,
            ProjectedPointToPixel(ProjectObservationPoint(Line.A, U, V), Min, Max, 640, 42),
            ProjectedPointToPixel(ProjectObservationPoint(Line.B, U, V), Min, Max, 640, 42),
            Color,
            Radius
        );
    };

    for (const FObservationLine3d& Line : EdgeLines)
    {
        DrawLine3d(Line, FColor(170, 170, 164, 255), 1);
    }
    for (const FObservationLine3d& Line : NormalLines)
    {
        DrawLine3d(Line, FColor(30, 120, 70, 255), 1);
    }
    for (const FObservationLine3d& Line : TangentLines)
    {
        DrawLine3d(Line, FColor(188, 91, 36, 255), 1);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_normals_tangents_lod0_three_quarter")) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("triangle_count"), MeshDescription.Triangles().Num());
    Image->SetNumberField(TEXT("normal_line_count"), NormalLines.Num());
    Image->SetNumberField(TEXT("tangent_line_count"), TangentLines.Num());
    Image->SetStringField(TEXT("source"), TEXT("FMeshDescription VertexInstance Normal and Tangent attributes"));
    return Image;
}

void AppendStaticMeshNormalsTangentsImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    FMeshDescription* MeshDescription = IsValid(StaticMesh) ? StaticMesh->GetMeshDescription(0) : nullptr;
    if (!MeshDescription)
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_normals_tangents"), IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString(), TEXT("lod0_three_quarter"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh LOD0 mesh description is unavailable for normal/tangent projection"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }
    VisualImages.Add(JsonObjectValue(RenderStaticMeshNormalsTangents(StaticMesh, AssetData, *MeshDescription, OutputDir)));
}

TSharedRef<FJsonObject> RenderStaticMeshSimpleCollisionProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(StaticMesh) ? StaticMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("static_mesh_simple_collision_projection"), AssetPath, ViewName);
    if (!IsValid(StaticMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const UBodySetup* BodySetup = StaticMesh->GetBodySetup();
    if (!BodySetup)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh has no BodySetup for simple collision projection"));
        return Image;
    }

    const FKAggregateGeom& AggGeom = BodySetup->AggGeom;
    const int32 ShapeCount = AggGeom.BoxElems.Num() + AggGeom.SphereElems.Num() + AggGeom.SphylElems.Num() + AggGeom.ConvexElems.Num();
    if (ShapeCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Static mesh BodySetup has no simple collision shapes"));
        return Image;
    }

    TArray<FObservationLine3d> Lines;
    for (const FKBoxElem& Box : AggGeom.BoxElems)
    {
        AddBoxObservationLines(Box.GetTransform(), FVector3d(Box.X * 0.5, Box.Y * 0.5, Box.Z * 0.5), Lines);
    }
    for (const FKSphereElem& Sphere : AggGeom.SphereElems)
    {
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0), Lines);
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0), Lines);
        AddCircleObservationLines(Sphere.GetTransform(), Sphere.Radius, FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0), Lines);
    }
    for (const FKSphylElem& Capsule : AggGeom.SphylElems)
    {
        AddBoxObservationLines(Capsule.GetTransform(), FVector3d(Capsule.Radius, Capsule.Radius, Capsule.Length * 0.5 + Capsule.Radius), Lines);
    }
    for (const FKConvexElem& Convex : AggGeom.ConvexElems)
    {
        FBox Bounds(ForceInit);
        for (const FVector& Vertex : Convex.VertexData)
        {
            Bounds += Vertex;
        }
        if (Bounds.IsValid)
        {
            AddBoxObservationLines(Convex.GetTransform(), FVector3d(Bounds.GetExtent()), Lines);
        }
    }

    if (Lines.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Simple collision shapes produced no drawable wire segments"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (const FObservationLine3d& Line : Lines)
    {
        ExpandProjectionBounds(ProjectObservationPoint(Line.A, U, V), Min, Max);
        ExpandProjectionBounds(ProjectObservationPoint(Line.B, U, V), Min, Max);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 34;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor CollisionColor(189, 54, 44, 255);
    for (const FObservationLine3d& Line : Lines)
    {
        DrawLine(
            Pixels,
            Size,
            Size,
            ProjectedPointToPixel(ProjectObservationPoint(Line.A, U, V), Min, Max, Size, Margin),
            ProjectedPointToPixel(ProjectObservationPoint(Line.B, U, V), Min, Max, Size, Margin),
            CollisionColor,
            2
        );
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(StaticMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_collision_") + ViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("shape_count"), ShapeCount);
    Image->SetNumberField(TEXT("box_count"), AggGeom.BoxElems.Num());
    Image->SetNumberField(TEXT("sphere_count"), AggGeom.SphereElems.Num());
    Image->SetNumberField(TEXT("capsule_count"), AggGeom.SphylElems.Num());
    Image->SetNumberField(TEXT("convex_count"), AggGeom.ConvexElems.Num());
    Image->SetNumberField(TEXT("line_count"), Lines.Num());
    Image->SetStringField(TEXT("source"), TEXT("UStaticMesh BodySetup AggGeom simple collision shapes"));
    return Image;
}

void AppendStaticMeshCollisionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderStaticMeshSimpleCollisionProjection(StaticMesh, AssetData, OutputDir, TEXT("front"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderStaticMeshSimpleCollisionProjection(StaticMesh, AssetData, OutputDir, TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87))));
}

TArray<FTransform> BuildReferenceSkeletonComponentTransforms(const FReferenceSkeleton& RefSkeleton)
{
    const TArray<FTransform>& LocalTransforms = RefSkeleton.GetRefBonePose();
    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(LocalTransforms.Num());
    for (int32 BoneIndex = 0; BoneIndex < LocalTransforms.Num(); ++BoneIndex)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalTransforms[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalTransforms[BoneIndex];
    }
    return ComponentTransforms;
}

TSharedRef<FJsonObject> RenderSkeletalReferenceSkeletonProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_reference_skeleton_projection"), AssetPath, ViewName);
    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    if (BoneCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh reference skeleton has no bones"));
        return Image;
    }

    const TArray<FTransform> ComponentTransforms = BuildReferenceSkeletonComponentTransforms(RefSkeleton);
    TArray<FVector2d> Projected;
    Projected.SetNum(ComponentTransforms.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    for (int32 BoneIndex = 0; BoneIndex < ComponentTransforms.Num(); ++BoneIndex)
    {
        const FVector Location = ComponentTransforms[BoneIndex].GetLocation();
        const FVector3d Position(Location.X, Location.Y, Location.Z);
        const FVector2d Point(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected[BoneIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 38;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor BoneColor(33, 91, 149, 255);
    const FColor JointColor(190, 55, 46, 255);
    int32 DrawnBoneCount = 0;
    int32 RootCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FIntPoint BonePoint = ProjectedPointToPixel(Projected[BoneIndex], Min, Max, Size, Margin);
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        if (ParentIndex >= 0 && Projected.IsValidIndex(ParentIndex))
        {
            DrawLine(Pixels, Size, Size, ProjectedPointToPixel(Projected[ParentIndex], Min, Max, Size, Margin), BonePoint, BoneColor, 2);
            ++DrawnBoneCount;
        }
        else
        {
            ++RootCount;
        }
        DrawPoint(Pixels, Size, Size, BonePoint.X, BonePoint.Y, JointColor, 2);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skeleton_") + ViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("bone_count"), BoneCount);
    Image->SetNumberField(TEXT("drawn_bone_count"), DrawnBoneCount);
    Image->SetNumberField(TEXT("root_count"), RootCount);
    Image->SetStringField(TEXT("source"), TEXT("USkeletalMesh.GetRefSkeleton ref-pose component transforms"));
    return Image;
}

void AppendSkeletalReferenceSkeletonImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("top"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 1.0, 0.0) },
        { TEXT("three_quarter"), FVector3d(1.0, -1.0, 0.0), FVector3d(0.35, 0.35, 0.87) }
    };

    for (const FProjectionView& View : Views)
    {
        VisualImages.Add(JsonObjectValue(RenderSkeletalReferenceSkeletonProjection(SkeletalMesh, AssetData, OutputDir, View.Name, View.U, View.V)));
    }
}

TSharedRef<FJsonObject> RenderSkeletalSkinWeightHistogram(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_histogram"), AssetPath, TEXT("lod0_influence_counts"));
    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return Image;
    }

    TArray<int32> InfluenceCounts;
    InfluenceCounts.Init(0, MAX_TOTAL_INFLUENCES + 1);
    int32 VertexCount = 0;
    int32 MaxInfluenceCount = 0;
    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (const FSoftSkinVertex& Vertex : Section.SoftVertices)
        {
            ++VertexCount;
            int32 VertexInfluenceCount = 0;
            for (int32 InfluenceIndex = 0; InfluenceIndex < MAX_TOTAL_INFLUENCES; ++InfluenceIndex)
            {
                if (static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]) > 0)
                {
                    ++VertexInfluenceCount;
                }
            }
            InfluenceCounts[FMath::Clamp(VertexInfluenceCount, 0, MAX_TOTAL_INFLUENCES)]++;
            MaxInfluenceCount = FMath::Max(MaxInfluenceCount, VertexInfluenceCount);
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        return Image;
    }

    constexpr int32 Width = 640;
    constexpr int32 Height = 360;
    constexpr int32 MarginLeft = 52;
    constexpr int32 MarginRight = 22;
    constexpr int32 MarginTop = 26;
    constexpr int32 MarginBottom = 42;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor AxisColor(72, 72, 72, 255);
    const FColor BarColor(41, 112, 102, 255);
    const FColor ZeroBarColor(180, 52, 45, 255);
    DrawLine(Pixels, Width, Height, FIntPoint(MarginLeft, Height - MarginBottom), FIntPoint(Width - MarginRight, Height - MarginBottom), AxisColor, 1);
    DrawLine(Pixels, Width, Height, FIntPoint(MarginLeft, MarginTop), FIntPoint(MarginLeft, Height - MarginBottom), AxisColor, 1);

    int32 MaxBucketCount = 1;
    for (const int32 Count : InfluenceCounts)
    {
        MaxBucketCount = FMath::Max(MaxBucketCount, Count);
    }
    const int32 BucketCount = InfluenceCounts.Num();
    const int32 PlotWidth = Width - MarginLeft - MarginRight;
    const int32 PlotHeight = Height - MarginTop - MarginBottom;
    const double BucketWidth = static_cast<double>(PlotWidth) / static_cast<double>(BucketCount);
    for (int32 BucketIndex = 0; BucketIndex < BucketCount; ++BucketIndex)
    {
        const int32 Count = InfluenceCounts[BucketIndex];
        const double Ratio = static_cast<double>(Count) / static_cast<double>(MaxBucketCount);
        const int32 BarHeight = FMath::RoundToInt(Ratio * static_cast<double>(PlotHeight));
        const int32 X0 = MarginLeft + FMath::RoundToInt(BucketIndex * BucketWidth) + 2;
        const int32 X1 = MarginLeft + FMath::RoundToInt((BucketIndex + 1) * BucketWidth) - 3;
        const int32 Y0 = Height - MarginBottom - BarHeight;
        const int32 Y1 = Height - MarginBottom - 1;
        DrawFilledRect(Pixels, Width, Height, FIntPoint(X0, Y0), FIntPoint(X1, Y1), BucketIndex == 0 ? ZeroBarColor : BarColor);
    }

    TArray<TSharedPtr<FJsonValue>> Histogram;
    for (int32 BucketIndex = 0; BucketIndex < InfluenceCounts.Num(); ++BucketIndex)
    {
        TSharedRef<FJsonObject> Bucket = MakeShared<FJsonObject>();
        Bucket->SetNumberField(TEXT("influence_count"), BucketIndex);
        Bucket->SetNumberField(TEXT("vertex_count"), InfluenceCounts[BucketIndex]);
        Histogram.Add(JsonObjectValue(Bucket));
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skin_weight_influence_histogram")) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("max_influence_count"), MaxInfluenceCount);
    Image->SetNumberField(TEXT("max_supported_influences"), MAX_TOTAL_INFLUENCES);
    Image->SetArrayField(TEXT("histogram"), Histogram);
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceWeights"));
    return Image;
}

struct FSkeletalSkinWeightBoneStats
{
    int32 BoneIndex = INDEX_NONE;
    FName BoneName = NAME_None;
    int32 WeightedVertexCount = 0;
    int64 TotalWeight = 0;
    int32 MaxWeight = 0;
};

FColor SkinWeightHeatColor(const double Weight)
{
    const double T = FMath::Clamp(Weight, 0.0, 1.0);
    const auto LerpColor = [](const FColor& A, const FColor& B, const double Alpha) -> FColor
    {
        return FColor(
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.R), static_cast<double>(B.R), Alpha)), 0, 255)),
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.G), static_cast<double>(B.G), Alpha)), 0, 255)),
            static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(A.B), static_cast<double>(B.B), Alpha)), 0, 255)),
            255);
    };

    if (T <= 0.0)
    {
        return FColor(214, 216, 210, 255);
    }
    if (T < 0.33)
    {
        return LerpColor(FColor(36, 58, 128, 255), FColor(43, 148, 129, 255), T / 0.33);
    }
    if (T < 0.66)
    {
        return LerpColor(FColor(43, 148, 129, 255), FColor(239, 194, 67, 255), (T - 0.33) / 0.33);
    }
    return LerpColor(FColor(239, 194, 67, 255), FColor(196, 55, 47, 255), (T - 0.66) / 0.34);
}

TArray<FSkeletalSkinWeightBoneStats> BuildSkeletalSkinWeightBoneStats(USkeletalMesh* SkeletalMesh)
{
    TArray<FSkeletalSkinWeightBoneStats> RankedStats;
    if (!IsValid(SkeletalMesh))
    {
        return RankedStats;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        return RankedStats;
    }

    const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    if (BoneCount <= 0)
    {
        return RankedStats;
    }

    TArray<int32> WeightedVertexCounts;
    TArray<int64> TotalWeights;
    TArray<int32> MaxWeights;
    WeightedVertexCounts.Init(0, BoneCount);
    TotalWeights.Init(0, BoneCount);
    MaxWeights.Init(0, BoneCount);

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
        for (const FSoftSkinVertex& Vertex : Section.SoftVertices)
        {
            for (int32 InfluenceIndex = 0; InfluenceIndex < MaxInfluenceCount; ++InfluenceIndex)
            {
                const int32 Weight = static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]);
                if (Weight <= 0)
                {
                    continue;
                }

                const int32 SectionBoneIndex = static_cast<int32>(Vertex.InfluenceBones[InfluenceIndex]);
                if (!Section.BoneMap.IsValidIndex(SectionBoneIndex))
                {
                    continue;
                }

                const int32 MeshBoneIndex = static_cast<int32>(Section.BoneMap[SectionBoneIndex]);
                if (!WeightedVertexCounts.IsValidIndex(MeshBoneIndex))
                {
                    continue;
                }

                ++WeightedVertexCounts[MeshBoneIndex];
                TotalWeights[MeshBoneIndex] += Weight;
                MaxWeights[MeshBoneIndex] = FMath::Max(MaxWeights[MeshBoneIndex], Weight);
            }
        }
    }

    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        if (TotalWeights[BoneIndex] <= 0)
        {
            continue;
        }

        FSkeletalSkinWeightBoneStats Stats;
        Stats.BoneIndex = BoneIndex;
        Stats.BoneName = RefSkeleton.GetBoneName(BoneIndex);
        Stats.WeightedVertexCount = WeightedVertexCounts[BoneIndex];
        Stats.TotalWeight = TotalWeights[BoneIndex];
        Stats.MaxWeight = MaxWeights[BoneIndex];
        RankedStats.Add(Stats);
    }

    RankedStats.Sort([](const FSkeletalSkinWeightBoneStats& Left, const FSkeletalSkinWeightBoneStats& Right)
    {
        if (Left.TotalWeight == Right.TotalWeight)
        {
            return Left.BoneIndex < Right.BoneIndex;
        }
        return Left.TotalWeight > Right.TotalWeight;
    });
    return RankedStats;
}

TSharedRef<FJsonObject> RenderSkeletalSkinWeightProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FSkeletalSkinWeightBoneStats& BoneStats,
    const int32 RankIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
    const FString BoneNameText = BoneStats.BoneName.IsNone() ? FString::Printf(TEXT("bone_%d"), BoneStats.BoneIndex) : BoneStats.BoneName.ToString();
    const FString FullViewName = FString::Printf(TEXT("rank_%02d_%s_%s"), RankIndex + 1, *SanitizeObservationFileName(BoneNameText), *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_projection"), AssetPath, FullViewName);
    Image->SetStringField(TEXT("render_style"), TEXT("filled_lod0_skin_weight_heatmap_projection_with_wire_overlay"));
    Image->SetNumberField(TEXT("bone_index"), BoneStats.BoneIndex);
    Image->SetStringField(TEXT("bone_name"), BoneNameText);
    Image->SetNumberField(TEXT("selected_bone_rank"), RankIndex + 1);
    Image->SetNumberField(TEXT("selected_bone_weighted_vertex_count"), BoneStats.WeightedVertexCount);
    Image->SetNumberField(TEXT("selected_bone_total_weight"), static_cast<double>(BoneStats.TotalWeight));
    Image->SetNumberField(TEXT("selected_bone_max_weight"), BoneStats.MaxWeight);
    Image->SetNumberField(TEXT("selected_bone_max_weight_normalized"), static_cast<double>(BoneStats.MaxWeight) / 65535.0);

    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal mesh could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return Image;
    }

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    if (LODModel.NumVertices <= 0 || LODModel.Sections.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no imported vertices or sections"));
        return Image;
    }

    TArray<FVector3f> Positions;
    TArray<bool> HasPosition;
    TArray<double> TargetWeights;
    Positions.SetNum(static_cast<int32>(LODModel.NumVertices));
    HasPosition.Init(false, static_cast<int32>(LODModel.NumVertices));
    TargetWeights.Init(0.0, static_cast<int32>(LODModel.NumVertices));

    int32 VertexCount = 0;
    int32 InfluencedVertexCount = 0;
    int32 InvalidInfluenceCount = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
        for (int32 SectionVertexIndex = 0; SectionVertexIndex < Section.SoftVertices.Num(); ++SectionVertexIndex)
        {
            const FSoftSkinVertex& Vertex = Section.SoftVertices[SectionVertexIndex];
            const int32 GlobalVertexIndex = static_cast<int32>(Section.BaseVertexIndex) + SectionVertexIndex;
            if (!Positions.IsValidIndex(GlobalVertexIndex))
            {
                ++InvalidInfluenceCount;
                continue;
            }

            Positions[GlobalVertexIndex] = Vertex.Position;
            HasPosition[GlobalVertexIndex] = true;
            ++VertexCount;

            int32 TargetWeight = 0;
            for (int32 InfluenceIndex = 0; InfluenceIndex < MaxInfluenceCount; ++InfluenceIndex)
            {
                const int32 Weight = static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]);
                if (Weight <= 0)
                {
                    continue;
                }

                const int32 SectionBoneIndex = static_cast<int32>(Vertex.InfluenceBones[InfluenceIndex]);
                if (!Section.BoneMap.IsValidIndex(SectionBoneIndex))
                {
                    ++InvalidInfluenceCount;
                    continue;
                }

                const int32 MeshBoneIndex = static_cast<int32>(Section.BoneMap[SectionBoneIndex]);
                if (MeshBoneIndex == BoneStats.BoneIndex)
                {
                    TargetWeight += Weight;
                }
            }

            if (TargetWeight > 0)
            {
                ++InfluencedVertexCount;
                TargetWeights[GlobalVertexIndex] = FMath::Clamp(static_cast<double>(TargetWeight) / 65535.0, 0.0, 1.0);
            }
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        return Image;
    }
    if (InfluencedVertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Selected bone has no weighted LOD0 vertices"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(Positions.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (int32 VertexIndex = 0; VertexIndex < Positions.Num(); ++VertexIndex)
    {
        if (!HasPosition[VertexIndex])
        {
            continue;
        }

        const FVector3f& Position = Positions[VertexIndex];
        const FVector3d PositionD(Position.X, Position.Y, Position.Z);
        const FVector2d Point(FVector3d::DotProduct(PositionD, U), FVector3d::DotProduct(PositionD, V));
        Projected[VertexIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    struct FWeightProjectedTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        double Depth = 0.0;
        double Weight = 0.0;
    };

    TArray<FWeightProjectedTriangle> TrianglesToDraw;
    TrianglesToDraw.Reserve(LODModel.IndexBuffer.Num() / 3);
    int32 TriangleCount = 0;
    int32 InfluencedTriangleCount = 0;
    int32 InvalidIndexCount = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (uint32 TriangleIndex = 0; TriangleIndex < Section.NumTriangles; ++TriangleIndex)
        {
            const int32 IndexBase = static_cast<int32>(Section.BaseIndex + TriangleIndex * 3);
            if (!LODModel.IndexBuffer.IsValidIndex(IndexBase + 2))
            {
                ++InvalidIndexCount;
                continue;
            }

            auto ResolveSectionIndex = [&HasPosition, &Section](const uint32 RawIndex) -> int32
            {
                const int32 RawAsGlobal = static_cast<int32>(RawIndex);
                if (HasPosition.IsValidIndex(RawAsGlobal) && HasPosition[RawAsGlobal])
                {
                    return RawAsGlobal;
                }

                const int32 SectionRelative = static_cast<int32>(Section.BaseVertexIndex + RawIndex);
                if (HasPosition.IsValidIndex(SectionRelative) && HasPosition[SectionRelative])
                {
                    return SectionRelative;
                }
                return INDEX_NONE;
            };

            const int32 AIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase]);
            const int32 BIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 1]);
            const int32 CIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 2]);
            if (AIndex == INDEX_NONE || BIndex == INDEX_NONE || CIndex == INDEX_NONE)
            {
                ++InvalidIndexCount;
                continue;
            }

            const double TriangleWeight = (TargetWeights[AIndex] + TargetWeights[BIndex] + TargetWeights[CIndex]) / 3.0;
            if (TriangleWeight > 0.0)
            {
                ++InfluencedTriangleCount;
            }

            const FVector3d A3(Positions[AIndex].X, Positions[AIndex].Y, Positions[AIndex].Z);
            const FVector3d B3(Positions[BIndex].X, Positions[BIndex].Y, Positions[BIndex].Z);
            const FVector3d C3(Positions[CIndex].X, Positions[CIndex].Y, Positions[CIndex].Z);
            TrianglesToDraw.Add({
                ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin),
                ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin),
                ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin),
                FVector3d::DotProduct((A3 + B3 + C3) / 3.0, W),
                TriangleWeight
            });
            ++TriangleCount;
        }
    }

    TrianglesToDraw.Sort([](const FWeightProjectedTriangle& Left, const FWeightProjectedTriangle& Right)
    {
        return Left.Depth < Right.Depth;
    });

    int32 FilledTriangleCount = 0;
    int32 DrawnEdgeCount = 0;
    const FColor EdgeColor(68, 73, 70, 255);
    for (const FWeightProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, SkinWeightHeatColor(Triangle.Weight));
        ++FilledTriangleCount;
    }
    for (const FWeightProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, EdgeColor, Triangle.Weight > 0.0 ? 1 : 0);
        DrawnEdgeCount += 3;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SkeletalMesh->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_skin_weight_projection_") + FullViewName) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("influenced_vertex_count"), InfluencedVertexCount);
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("influenced_triangle_count"), InfluencedTriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("drawn_edge_count"), DrawnEdgeCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetNumberField(TEXT("invalid_influence_count"), InvalidInfluenceCount);
    Image->SetStringField(TEXT("projection_axis"), ViewName);
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceBones/InfluenceWeights projected as per-bone LOD0 weight-paint heatmaps"));
    return Image;
}

void AppendSkeletalSkinWeightProjectionImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const TArray<FSkeletalSkinWeightBoneStats> RankedBones = BuildSkeletalSkinWeightBoneStats(SkeletalMesh);
    if (RankedBones.Num() <= 0)
    {
        const FString AssetPath = IsValid(SkeletalMesh) ? SkeletalMesh->GetPathName() : AssetData.GetObjectPathString();
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("skeletal_skin_weight_projection"), AssetPath, TEXT("top_weighted_bones"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No weighted bones were available for skin-weight projection"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    struct FWeightProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };

    const FWeightProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) }
    };
    const int32 BoneLimit = FMath::Min(4, RankedBones.Num());
    for (int32 BoneRank = 0; BoneRank < BoneLimit; ++BoneRank)
    {
        for (const FWeightProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderSkeletalSkinWeightProjection(SkeletalMesh, AssetData, OutputDir, RankedBones[BoneRank], BoneRank, View.Name, View.U, View.V)));
        }
    }
}

void AppendSkeletalMeshObservationImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    AppendSkeletalReferenceSkeletonImages(SkeletalMesh, AssetData, OutputDir, VisualImages);
    VisualImages.Add(JsonObjectValue(RenderSkeletalSkinWeightHistogram(SkeletalMesh, AssetData, OutputDir)));
    AppendSkeletalSkinWeightProjectionImages(SkeletalMesh, AssetData, OutputDir, VisualImages);
}

TArray<FTransform> BuildAnimationMeshComponentTransforms(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    int32& OutMappedBoneCount,
    int32& OutUnmappedBoneCount,
    int32& OutInvalidLocalTransformCount)
{
    OutMappedBoneCount = 0;
    OutUnmappedBoneCount = 0;
    OutInvalidLocalTransformCount = 0;

    TArray<FTransform> ComponentTransforms;
    if (!IsValid(Sequence) || !IsValid(SkeletalMesh))
    {
        return ComponentTransforms;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        return ComponentTransforms;
    }

    const FReferenceSkeleton& MeshRefSkeleton = SkeletalMesh->GetRefSkeleton();
    const FReferenceSkeleton& SkeletonRefSkeleton = Skeleton->GetReferenceSkeleton();
    const int32 BoneCount = MeshRefSkeleton.GetNum();
    const TArray<FTransform>& MeshReferencePose = MeshRefSkeleton.GetRefBonePose();
    const TArray<FTransform>& SkeletonReferencePose = SkeletonRefSkeleton.GetRefBonePose();
    if (BoneCount <= 0 || MeshReferencePose.Num() < BoneCount)
    {
        return ComponentTransforms;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);

    TArray<FTransform> LocalPose;
    LocalPose.SetNum(BoneCount);
    for (int32 MeshBoneIndex = 0; MeshBoneIndex < BoneCount; ++MeshBoneIndex)
    {
        FTransform BoneTransform = MeshReferencePose[MeshBoneIndex];
        int32 SkeletonBoneIndex = Skeleton->GetSkeletonBoneIndexFromMeshBoneIndex(SkeletalMesh, MeshBoneIndex);
        if (SkeletonBoneIndex == INDEX_NONE)
        {
            SkeletonBoneIndex = SkeletonRefSkeleton.FindBoneIndex(MeshRefSkeleton.GetBoneName(MeshBoneIndex));
        }

        if (SkeletonBoneIndex != INDEX_NONE && SkeletonReferencePose.IsValidIndex(SkeletonBoneIndex))
        {
            BoneTransform = SkeletonReferencePose[SkeletonBoneIndex];
            Sequence->GetBoneTransform(BoneTransform, FSkeletonPoseBoneIndex(SkeletonBoneIndex), FAnimExtractContext(ClampedTime), false);
            ++OutMappedBoneCount;
        }
        else
        {
            ++OutUnmappedBoneCount;
        }

        if (BoneTransform.ContainsNaN() || !BoneTransform.IsValid())
        {
            ++OutInvalidLocalTransformCount;
            BoneTransform = MeshReferencePose[MeshBoneIndex];
        }
        LocalPose[MeshBoneIndex] = BoneTransform;
    }

    ComponentTransforms.SetNum(BoneCount);
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const int32 ParentIndex = MeshRefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalPose[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalPose[BoneIndex];
    }
    return ComponentTransforms;
}

USkeletalMesh* ResolveSkeletalMeshForAnimationObservation(UAnimSequence* Sequence, IAssetRegistry& AssetRegistry, FString& OutResolution)
{
    OutResolution.Empty();
    if (!IsValid(Sequence))
    {
        OutResolution = TEXT("animation sequence is invalid");
        return nullptr;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        OutResolution = TEXT("animation sequence has no valid skeleton");
        return nullptr;
    }

    if (USkeletalMesh* RetargetMesh = Sequence->GetRetargetSourceAsset().LoadSynchronous())
    {
        if (RetargetMesh->GetSkeleton() == Skeleton || Skeleton->IsCompatibleForEditor(RetargetMesh->GetSkeleton()))
        {
            OutResolution = TEXT("UAnimSequence.GetRetargetSourceAsset");
            return RetargetMesh;
        }
    }

    if (USkeletalMesh* AssetPreviewMesh = Skeleton->GetAssetPreviewMesh(Sequence))
    {
        OutResolution = TEXT("USkeleton.GetAssetPreviewMesh");
        return AssetPreviewMesh;
    }

    if (USkeletalMesh* PreviewMesh = Skeleton->GetPreviewMesh(true))
    {
        OutResolution = TEXT("USkeleton.GetPreviewMesh");
        return PreviewMesh;
    }

    if (USkeletalMesh* CompatibleMesh = Skeleton->FindCompatibleMesh())
    {
        OutResolution = TEXT("USkeleton.FindCompatibleMesh");
        return CompatibleMesh;
    }

    TArray<FAssetData> SkeletalMeshAssets;
    AssetRegistry.GetAssetsByClass(USkeletalMesh::StaticClass()->GetClassPathName(), SkeletalMeshAssets, true);
    for (const FAssetData& CandidateData : SkeletalMeshAssets)
    {
        UObject* CandidateObject = CandidateData.GetAsset();
        USkeletalMesh* CandidateMesh = Cast<USkeletalMesh>(CandidateObject);
        if (IsValid(CandidateMesh) && (CandidateMesh->GetSkeleton() == Skeleton || Skeleton->IsCompatibleForEditor(CandidateMesh->GetSkeleton())))
        {
            OutResolution = FString::Printf(TEXT("asset registry compatible skeletal mesh: %s"), *CandidateMesh->GetPathName());
            return CandidateMesh;
        }
    }

    OutResolution = TEXT("no compatible skeletal mesh found via retarget source, preview mesh, compatible mesh, or asset registry scan");
    return nullptr;
}

TSharedRef<FJsonObject> RenderAnimationSkinnedMeshProjection(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& MeshResolution,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Sequence) ? Sequence->GetPathName() : AssetData.GetObjectPathString();
    const FString SampleViewName = FString::Printf(TEXT("skinned_%d_%s"), SampleIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_skinned_mesh_projection"), AssetPath, SampleViewName);
    Image->SetStringField(TEXT("mesh_resolution"), MeshResolution);
    if (IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("skeletal_mesh"), SkeletalMesh->GetPathName());
    }

    if (!IsValid(Sequence))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        return Image;
    }
    if (!IsValid(SkeletalMesh))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), MeshResolution.IsEmpty() ? TEXT("No compatible skeletal mesh was available for skinned animation projection") : MeshResolution);
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return Image;
    }

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    if (LODModel.NumVertices <= 0 || LODModel.Sections.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no imported vertices or sections"));
        return Image;
    }

    int32 MappedBoneCount = 0;
    int32 UnmappedBoneCount = 0;
    int32 InvalidLocalTransformCount = 0;
    const TArray<FTransform> ComponentTransforms = BuildAnimationMeshComponentTransforms(Sequence, SkeletalMesh, TimeSeconds, MappedBoneCount, UnmappedBoneCount, InvalidLocalTransformCount);
    const TArray<FMatrix44f>& RefBasesInvMatrix = SkeletalMesh->GetRefBasesInvMatrix();
    if (ComponentTransforms.Num() <= 0 || RefBasesInvMatrix.Num() < ComponentTransforms.Num())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Could not build animation component transforms or skeletal ref-bases inverse matrices"));
        return Image;
    }

    TArray<FMatrix44f> ReferenceToLocal;
    ReferenceToLocal.SetNum(ComponentTransforms.Num());
    for (int32 BoneIndex = 0; BoneIndex < ComponentTransforms.Num(); ++BoneIndex)
    {
        ReferenceToLocal[BoneIndex] = RefBasesInvMatrix[BoneIndex] * FMatrix44f(ComponentTransforms[BoneIndex].ToMatrixWithScale());
    }

    TArray<FVector3f> SkinnedPositions;
    TArray<bool> HasSkinnedPosition;
    SkinnedPositions.SetNum(static_cast<int32>(LODModel.NumVertices));
    HasSkinnedPosition.Init(false, static_cast<int32>(LODModel.NumVertices));

    int32 VertexCount = 0;
    int32 ZeroWeightVertexCount = 0;
    int32 InvalidInfluenceCount = 0;
    int32 MinWeightSum = TNumericLimits<int32>::Max();
    int32 MaxWeightSum = 0;
    for (const FSkelMeshSection& Section : LODModel.Sections)
    {
        for (int32 SectionVertexIndex = 0; SectionVertexIndex < Section.SoftVertices.Num(); ++SectionVertexIndex)
        {
            const FSoftSkinVertex& Vertex = Section.SoftVertices[SectionVertexIndex];
            const int32 GlobalVertexIndex = static_cast<int32>(Section.BaseVertexIndex) + SectionVertexIndex;
            if (!SkinnedPositions.IsValidIndex(GlobalVertexIndex))
            {
                ++InvalidInfluenceCount;
                continue;
            }

            FVector3f SkinnedPosition = FVector3f::ZeroVector;
            int32 WeightSum = 0;
            int32 ValidInfluenceCount = 0;
            const int32 MaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);
            for (int32 InfluenceIndex = 0; InfluenceIndex < MaxInfluenceCount; ++InfluenceIndex)
            {
                const int32 Weight = static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]);
                if (Weight <= 0)
                {
                    continue;
                }

                const int32 SectionBoneIndex = static_cast<int32>(Vertex.InfluenceBones[InfluenceIndex]);
                if (!Section.BoneMap.IsValidIndex(SectionBoneIndex))
                {
                    ++InvalidInfluenceCount;
                    continue;
                }

                const int32 MeshBoneIndex = static_cast<int32>(Section.BoneMap[SectionBoneIndex]);
                if (!ReferenceToLocal.IsValidIndex(MeshBoneIndex))
                {
                    ++InvalidInfluenceCount;
                    continue;
                }

                const float NormalizedWeight = static_cast<float>(Weight) / 65535.0f;
                SkinnedPosition += ReferenceToLocal[MeshBoneIndex].TransformPosition(Vertex.Position) * NormalizedWeight;
                WeightSum += Weight;
                ++ValidInfluenceCount;
            }

            if (ValidInfluenceCount <= 0 || WeightSum <= 0)
            {
                SkinnedPosition = Vertex.Position;
                ++ZeroWeightVertexCount;
            }

            MinWeightSum = FMath::Min(MinWeightSum, WeightSum);
            MaxWeightSum = FMath::Max(MaxWeightSum, WeightSum);
            SkinnedPositions[GlobalVertexIndex] = SkinnedPosition;
            HasSkinnedPosition[GlobalVertexIndex] = true;
            ++VertexCount;
        }
    }

    if (VertexCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Skeletal LOD0 contained no soft vertices to skin"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TArray<FVector2d> Projected;
    Projected.SetNum(SkinnedPositions.Num());
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    for (int32 VertexIndex = 0; VertexIndex < SkinnedPositions.Num(); ++VertexIndex)
    {
        if (!HasSkinnedPosition[VertexIndex])
        {
            continue;
        }

        const FVector3f& Position = SkinnedPositions[VertexIndex];
        const FVector3d PositionD(Position.X, Position.Y, Position.Z);
        const FVector2d Point(FVector3d::DotProduct(PositionD, U), FVector3d::DotProduct(PositionD, V));
        Projected[VertexIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor WireColor(32, 87, 143, 255);
    const FColor VertexColor(185, 54, 49, 255);
    const FVector3d W = FVector3d::CrossProduct(U, V).GetSafeNormal();
    const FVector3d LightDir = (U * -0.25 + V * 0.45 + W * 0.85).GetSafeNormal();
    const TArray<FSkeletalMaterial>& SkeletalMaterials = SkeletalMesh->GetMaterials();
    struct FSkinnedSectionMaterialStats
    {
        int32 SectionIndex = INDEX_NONE;
        int32 MaterialIndex = INDEX_NONE;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        FString MaterialPath;
        FColor Color = FColor::White;
        int32 TriangleCount = 0;
        int32 FilledTriangleCount = 0;
    };
    struct FSkinnedProjectedTriangle
    {
        FIntPoint A;
        FIntPoint B;
        FIntPoint C;
        double Depth = 0.0;
        FColor FillColor = FColor::White;
        int32 SectionIndex = INDEX_NONE;
    };
    TArray<FSkinnedSectionMaterialStats> SectionMaterialStats;
    SectionMaterialStats.SetNum(LODModel.Sections.Num());
    TSet<int32> ResolvedMaterialIndices;
    TArray<FSkinnedProjectedTriangle> TrianglesToDraw;
    TrianglesToDraw.Reserve(LODModel.IndexBuffer.Num() / 3);
    int32 TriangleCount = 0;
    int32 DrawnEdgeCount = 0;
    int32 FilledTriangleCount = 0;
    int32 InvalidIndexCount = 0;
    int32 UnknownMaterialTriangleCount = 0;
    for (int32 SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
    {
        const FSkelMeshSection& Section = LODModel.Sections[SectionIndex];
        FSkinnedSectionMaterialStats& MaterialStats = SectionMaterialStats[SectionIndex];
        MaterialStats.SectionIndex = SectionIndex;
        MaterialStats.MaterialIndex = Section.MaterialIndex;
        MaterialStats.TriangleCount = static_cast<int32>(Section.NumTriangles);
        if (SkeletalMaterials.IsValidIndex(Section.MaterialIndex))
        {
            const FSkeletalMaterial& SkeletalMaterial = SkeletalMaterials[Section.MaterialIndex];
            MaterialStats.MaterialSlotName = SkeletalMaterial.MaterialSlotName;
            MaterialStats.ImportedMaterialSlotName = SkeletalMaterial.ImportedMaterialSlotName;
            if (UMaterialInterface* MaterialInterface = SkeletalMaterial.MaterialInterface.Get())
            {
                MaterialStats.MaterialPath = MaterialInterface->GetPathName();
                ResolvedMaterialIndices.Add(Section.MaterialIndex);
            }
        }
        if (MaterialStats.MaterialPath.IsEmpty())
        {
            UnknownMaterialTriangleCount += static_cast<int32>(Section.NumTriangles);
        }

        const FString MaterialColorKey = FString::Printf(
            TEXT("%s|section=%d|material_index=%d|slot=%s|imported_slot=%s|material=%s"),
            *SkeletalMesh->GetPathName(),
            SectionIndex,
            Section.MaterialIndex,
            *MaterialStats.MaterialSlotName.ToString(),
            *MaterialStats.ImportedMaterialSlotName.ToString(),
            *MaterialStats.MaterialPath);
        MaterialStats.Color = StableObservationColor(MaterialColorKey);
        const FColor SectionBaseColor = MaterialStats.Color;
        for (uint32 TriangleIndex = 0; TriangleIndex < Section.NumTriangles; ++TriangleIndex)
        {
            const int32 IndexBase = static_cast<int32>(Section.BaseIndex + TriangleIndex * 3);
            if (!LODModel.IndexBuffer.IsValidIndex(IndexBase + 2))
            {
                ++InvalidIndexCount;
                continue;
            }

            auto ResolveSectionIndex = [&HasSkinnedPosition, &Section](const uint32 RawIndex) -> int32
            {
                const int32 RawAsGlobal = static_cast<int32>(RawIndex);
                if (HasSkinnedPosition.IsValidIndex(RawAsGlobal) && HasSkinnedPosition[RawAsGlobal])
                {
                    return RawAsGlobal;
                }

                const int32 SectionRelative = static_cast<int32>(Section.BaseVertexIndex + RawIndex);
                if (HasSkinnedPosition.IsValidIndex(SectionRelative) && HasSkinnedPosition[SectionRelative])
                {
                    return SectionRelative;
                }
                return INDEX_NONE;
            };

            const int32 AIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase]);
            const int32 BIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 1]);
            const int32 CIndex = ResolveSectionIndex(LODModel.IndexBuffer[IndexBase + 2]);
            if (AIndex == INDEX_NONE || BIndex == INDEX_NONE || CIndex == INDEX_NONE)
            {
                ++InvalidIndexCount;
                continue;
            }

            const FIntPoint A = ProjectedPointToPixel(Projected[AIndex], Min, Max, Size, Margin);
            const FIntPoint B = ProjectedPointToPixel(Projected[BIndex], Min, Max, Size, Margin);
            const FIntPoint C = ProjectedPointToPixel(Projected[CIndex], Min, Max, Size, Margin);
            const FVector3d A3(SkinnedPositions[AIndex].X, SkinnedPositions[AIndex].Y, SkinnedPositions[AIndex].Z);
            const FVector3d B3(SkinnedPositions[BIndex].X, SkinnedPositions[BIndex].Y, SkinnedPositions[BIndex].Z);
            const FVector3d C3(SkinnedPositions[CIndex].X, SkinnedPositions[CIndex].Y, SkinnedPositions[CIndex].Z);
            const FVector3d Normal = FVector3d::CrossProduct(B3 - A3, C3 - A3).GetSafeNormal();
            const double Lighting = FMath::Clamp(0.36 + 0.58 * FMath::Abs(FVector3d::DotProduct(Normal, LightDir)), 0.28, 1.0);
            const FColor FillColor(
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.R) * Lighting), 48, 232)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.G) * Lighting), 48, 232)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(static_cast<double>(SectionBaseColor.B) * Lighting), 48, 232)),
                255);
            TrianglesToDraw.Add({ A, B, C, FVector3d::DotProduct((A3 + B3 + C3) / 3.0, W), FillColor, SectionIndex });
            ++TriangleCount;
        }
    }

    TrianglesToDraw.Sort([](const FSkinnedProjectedTriangle& Left, const FSkinnedProjectedTriangle& Right)
    {
        return Left.Depth < Right.Depth;
    });

    for (const FSkinnedProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawFilledTriangle(Pixels, Size, Size, Triangle.A, Triangle.B, Triangle.C, Triangle.FillColor);
        if (SectionMaterialStats.IsValidIndex(Triangle.SectionIndex))
        {
            ++SectionMaterialStats[Triangle.SectionIndex].FilledTriangleCount;
        }
        ++FilledTriangleCount;
    }

    for (const FSkinnedProjectedTriangle& Triangle : TrianglesToDraw)
    {
        DrawLine(Pixels, Size, Size, Triangle.A, Triangle.B, WireColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.B, Triangle.C, WireColor, 1);
        DrawLine(Pixels, Size, Size, Triangle.C, Triangle.A, WireColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.A.X, Triangle.A.Y, VertexColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.B.X, Triangle.B.Y, VertexColor, 1);
        DrawPoint(Pixels, Size, Size, Triangle.C.X, Triangle.C.Y, VertexColor, 1);
        DrawnEdgeCount += 3;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Sequence->GetPathName()) : AssetData.PackageName.ToString();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength()))).Replace(TEXT("."), TEXT("_"));
    const FString MeshName = SanitizeObservationFileName(SkeletalMesh->GetName());
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + MeshName + TEXT("_skinned_") + SafeTime + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    TArray<TSharedPtr<FJsonValue>> SectionMaterialObjects;
    for (const FSkinnedSectionMaterialStats& Stats : SectionMaterialStats)
    {
        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
        SectionObject->SetNumberField(TEXT("section_index"), Stats.SectionIndex);
        SectionObject->SetNumberField(TEXT("material_index"), Stats.MaterialIndex);
        SectionObject->SetStringField(TEXT("material_slot_name"), Stats.MaterialSlotName.IsNone() ? TEXT("<none>") : Stats.MaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("imported_material_slot_name"), Stats.ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : Stats.ImportedMaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("material"), Stats.MaterialPath);
        SectionObject->SetBoolField(TEXT("material_resolved"), !Stats.MaterialPath.IsEmpty());
        SectionObject->SetNumberField(TEXT("triangle_count"), Stats.TriangleCount);
        SectionObject->SetNumberField(TEXT("filled_triangle_count"), Stats.FilledTriangleCount);
        SectionObject->SetStringField(TEXT("color_rgba"), ObservationColorToRgbaString(Stats.Color));
        SectionMaterialObjects.Add(JsonObjectValue(SectionObject));
    }

    Image->SetStringField(TEXT("status"), InvalidInfluenceCount == 0 && InvalidIndexCount == 0 && InvalidLocalTransformCount == 0 && UnmappedBoneCount == 0 && UnknownMaterialTriangleCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);
    Image->SetNumberField(TEXT("time_seconds"), FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength())));
    Image->SetNumberField(TEXT("vertex_count"), VertexCount);
    Image->SetNumberField(TEXT("lod_vertex_count"), static_cast<double>(LODModel.NumVertices));
    Image->SetNumberField(TEXT("section_count"), LODModel.Sections.Num());
    Image->SetNumberField(TEXT("triangle_count"), TriangleCount);
    Image->SetNumberField(TEXT("filled_triangle_count"), FilledTriangleCount);
    Image->SetNumberField(TEXT("material_slot_count"), SkeletalMaterials.Num());
    Image->SetNumberField(TEXT("resolved_material_slot_count"), ResolvedMaterialIndices.Num());
    Image->SetNumberField(TEXT("unknown_material_triangle_count"), UnknownMaterialTriangleCount);
    Image->SetArrayField(TEXT("section_materials"), SectionMaterialObjects);
    Image->SetNumberField(TEXT("drawn_edge_count"), DrawnEdgeCount);
    Image->SetNumberField(TEXT("invalid_index_count"), InvalidIndexCount);
    Image->SetNumberField(TEXT("invalid_influence_count"), InvalidInfluenceCount);
    Image->SetNumberField(TEXT("zero_weight_vertex_count"), ZeroWeightVertexCount);
    Image->SetNumberField(TEXT("min_weight_sum"), MinWeightSum == TNumericLimits<int32>::Max() ? 0 : MinWeightSum);
    Image->SetNumberField(TEXT("max_weight_sum"), MaxWeightSum);
    Image->SetNumberField(TEXT("mapped_bone_count"), MappedBoneCount);
    Image->SetNumberField(TEXT("unmapped_bone_count"), UnmappedBoneCount);
    Image->SetNumberField(TEXT("invalid_local_transform_count"), InvalidLocalTransformCount);
    Image->SetStringField(TEXT("render_style"), TEXT("filled_material_slot_cpu_skinned_projection_with_wire_overlay"));
    Image->SetStringField(TEXT("material_assignment_source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.MaterialIndex resolved through USkeletalMesh.GetMaterials"));
    Image->SetStringField(TEXT("shading_source"), TEXT("deterministic triangle normals from CPU-skinned LOD0 vertices with stable material-slot colors"));
    Image->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel LOD0 soft vertices, section material indices, and index buffer skinned with USkeletalMesh.GetRefBasesInvMatrix plus UAnimSequence.GetBoneTransform"));
    return Image;
}

TSharedRef<FJsonObject> RenderAnimationPoseSkeletonProjection(
    UAnimSequence* Sequence,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Sequence) ? Sequence->GetPathName() : AssetData.GetObjectPathString();
    const FString SampleViewName = FString::Printf(TEXT("pose_%d_%s"), SampleIndex, *ViewName);
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_pose_skeleton_projection"), AssetPath, SampleViewName);
    if (!IsValid(Sequence))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence has no valid skeleton"));
        return Image;
    }

    const FReferenceSkeleton& RefSkeleton = Skeleton->GetReferenceSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    const TArray<FTransform>& ReferencePose = RefSkeleton.GetRefBonePose();
    if (BoneCount <= 0 || ReferencePose.Num() < BoneCount)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation skeleton reference pose is unavailable"));
        return Image;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);
    TArray<FTransform> LocalPose;
    LocalPose.SetNum(BoneCount);
    int32 InvalidLocalTransformCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        FTransform BoneTransform = ReferencePose[BoneIndex];
        Sequence->GetBoneTransform(BoneTransform, FSkeletonPoseBoneIndex(BoneIndex), FAnimExtractContext(ClampedTime), false);
        if (BoneTransform.ContainsNaN() || !BoneTransform.IsValid())
        {
            ++InvalidLocalTransformCount;
            BoneTransform = ReferencePose[BoneIndex];
        }
        LocalPose[BoneIndex] = BoneTransform;
    }

    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(BoneCount);
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        ComponentTransforms[BoneIndex] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalPose[BoneIndex] * ComponentTransforms[ParentIndex]
            : LocalPose[BoneIndex];
    }

    TArray<FVector2d> Projected;
    Projected.SetNum(BoneCount);
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FVector Location = ComponentTransforms[BoneIndex].GetLocation();
        const FVector3d Position(Location.X, Location.Y, Location.Z);
        const FVector2d Point(FVector3d::DotProduct(Position, U), FVector3d::DotProduct(Position, V));
        Projected[BoneIndex] = Point;
        Min.X = FMath::Min(Min.X, Point.X);
        Min.Y = FMath::Min(Min.Y, Point.Y);
        Max.X = FMath::Max(Max.X, Point.X);
        Max.Y = FMath::Max(Max.Y, Point.Y);
    }

    constexpr int32 Size = 512;
    constexpr int32 Margin = 38;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor BoneColor(38, 84, 151, 255);
    const FColor JointColor(186, 50, 54, 255);
    int32 DrawnBoneCount = 0;
    for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
    {
        const FIntPoint BonePoint = ProjectedPointToPixel(Projected[BoneIndex], Min, Max, Size, Margin);
        const int32 ParentIndex = RefSkeleton.GetParentIndex(BoneIndex);
        if (ParentIndex >= 0 && Projected.IsValidIndex(ParentIndex))
        {
            DrawLine(Pixels, Size, Size, ProjectedPointToPixel(Projected[ParentIndex], Min, Max, Size, Margin), BonePoint, BoneColor, 2);
            ++DrawnBoneCount;
        }
        DrawPoint(Pixels, Size, Size, BonePoint.X, BonePoint.Y, JointColor, 2);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Sequence->GetPathName()) : AssetData.PackageName.ToString();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), ClampedTime).Replace(TEXT("."), TEXT("_"));
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_animation_pose_") + SafeTime + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidLocalTransformCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);
    Image->SetNumberField(TEXT("time_seconds"), ClampedTime);
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("bone_count"), BoneCount);
    Image->SetNumberField(TEXT("drawn_bone_count"), DrawnBoneCount);
    Image->SetNumberField(TEXT("invalid_local_transform_count"), InvalidLocalTransformCount);
    Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
    Image->SetStringField(TEXT("source"), TEXT("UAnimSequence.GetBoneTransform with FSkeletonPoseBoneIndex"));
    return Image;
}

void AppendAnimationPoseObservationImages(UAnimSequence* Sequence, const FAssetData& AssetData, const FString& OutputDir, IAssetRegistry& AssetRegistry, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    if (!IsValid(Sequence))
    {
        TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("animation_pose_skeleton_projection"), AssetData.GetObjectPathString(), TEXT("pose"));
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Animation sequence could not be loaded"));
        VisualImages.Add(JsonObjectValue(Image));
        return;
    }

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    TArray<double> SampleTimes;
    SampleTimes.Add(0.0);
    if (PlayLength > 0.0)
    {
        SampleTimes.Add(PlayLength * 0.5);
        SampleTimes.Add(PlayLength);
    }

    struct FProjectionView
    {
        const TCHAR* Name;
        FVector3d U;
        FVector3d V;
    };
    const FProjectionView Views[] = {
        { TEXT("front"), FVector3d(0.0, 1.0, 0.0), FVector3d(0.0, 0.0, 1.0) },
        { TEXT("side"), FVector3d(1.0, 0.0, 0.0), FVector3d(0.0, 0.0, 1.0) }
    };

    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        for (const FProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderAnimationPoseSkeletonProjection(Sequence, AssetData, OutputDir, SampleIndex, SampleTimes[SampleIndex], View.Name, View.U, View.V)));
        }
    }

    FString MeshResolution;
    USkeletalMesh* SkinnedMesh = ResolveSkeletalMeshForAnimationObservation(Sequence, AssetRegistry, MeshResolution);
    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        for (const FProjectionView& View : Views)
        {
            VisualImages.Add(JsonObjectValue(RenderAnimationSkinnedMeshProjection(Sequence, SkinnedMesh, AssetData, MeshResolution, OutputDir, SampleIndex, SampleTimes[SampleIndex], View.Name, View.U, View.V)));
        }
    }
}

void AppendUniqueRigKeys(TArray<FRigElementKey>& Keys, const TArray<FRigElementKey>& Incoming)
{
    for (const FRigElementKey& Key : Incoming)
    {
        if (Key.IsValid())
        {
            Keys.AddUnique(Key);
        }
    }
}

FColor RigElementColor(const FRigElementKey& Key)
{
    switch (Key.Type)
    {
    case ERigElementType::Bone:
        return FColor(38, 84, 151, 255);
    case ERigElementType::Control:
        return FColor(187, 76, 42, 255);
    case ERigElementType::Null:
        return FColor(41, 130, 96, 255);
    default:
        return FColor(76, 76, 76, 255);
    }
}

TSharedRef<FJsonObject> RenderControlRigHierarchyProjection(
    UObject* Asset,
    const FAssetData& AssetData,
    URigHierarchy* Hierarchy,
    const FString& OutputDir,
    const FString& Kind,
    const FString& ViewName,
    const FString& Source,
    const bool bInitialTransforms,
    const FVector3d& AxisU,
    const FVector3d& AxisV)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(Kind, AssetPath, ViewName);
    Image->SetStringField(TEXT("source"), Source);
    Image->SetBoolField(TEXT("initial_transforms"), bInitialTransforms);
    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!IsValid(Hierarchy))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig hierarchy was unavailable"));
        return Image;
    }

    const TArray<FRigElementKey> BoneKeys = Hierarchy->GetBoneKeys(true);
    const TArray<FRigElementKey> ControlKeys = Hierarchy->GetControlKeys(true);
    const TArray<FRigElementKey> NullKeys = Hierarchy->GetNullKeys(true);
    const TArray<FRigElementKey> RootKeys = Hierarchy->GetRootElementKeys();

    TArray<FRigElementKey> DrawableKeys;
    AppendUniqueRigKeys(DrawableKeys, BoneKeys);
    AppendUniqueRigKeys(DrawableKeys, ControlKeys);
    AppendUniqueRigKeys(DrawableKeys, NullKeys);
    AppendUniqueRigKeys(DrawableKeys, RootKeys);
    if (DrawableKeys.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Control Rig hierarchy contained no drawable bones, controls, nulls, or roots"));
        return Image;
    }

    const FVector3d U = AxisU.GetSafeNormal();
    const FVector3d V = AxisV.GetSafeNormal();
    TMap<FRigElementKey, FVector2d> Projected;
    FVector2d Min(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
    FVector2d Max(TNumericLimits<double>::Lowest(), TNumericLimits<double>::Lowest());
    int32 InvalidTransformCount = 0;
    for (const FRigElementKey& Key : DrawableKeys)
    {
        FTransform Transform = Hierarchy->GetGlobalTransform(Key, bInitialTransforms);
        if (Transform.ContainsNaN() || !Transform.IsValid())
        {
            ++InvalidTransformCount;
            Transform = FTransform::Identity;
        }
        const FVector Location = Transform.GetLocation();
        const FVector2d Point = ProjectObservationPoint(FVector3d(Location.X, Location.Y, Location.Z), U, V);
        Projected.Add(Key, Point);
        ExpandProjectionBounds(Point, Min, Max);
    }

    constexpr int32 Size = 640;
    constexpr int32 Margin = 42;
    FImage Raster(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 241, 255);
    }

    const FColor ParentLineColor(42, 90, 145, 255);
    const FColor NonBoneParentLineColor(126, 126, 118, 255);
    int32 DrawnParentLineCount = 0;
    int32 RootCount = 0;
    for (const FRigElementKey& Key : DrawableKeys)
    {
        const FVector2d* ProjectedPoint = Projected.Find(Key);
        if (ProjectedPoint == nullptr)
        {
            continue;
        }

        const FRigElementKey ParentKey = Hierarchy->GetFirstParent(Key);
        const FVector2d* ParentPoint = ParentKey.IsValid() ? Projected.Find(ParentKey) : nullptr;
        if (ParentPoint != nullptr)
        {
            DrawLine(
                Pixels,
                Size,
                Size,
                ProjectedPointToPixel(*ParentPoint, Min, Max, Size, Margin),
                ProjectedPointToPixel(*ProjectedPoint, Min, Max, Size, Margin),
                Key.Type == ERigElementType::Bone ? ParentLineColor : NonBoneParentLineColor,
                Key.Type == ERigElementType::Bone ? 2 : 1
            );
            ++DrawnParentLineCount;
        }
        else
        {
            ++RootCount;
        }
    }

    for (const FRigElementKey& Key : DrawableKeys)
    {
        const FVector2d* Point = Projected.Find(Key);
        if (Point == nullptr)
        {
            continue;
        }
        const int32 Radius = Key.Type == ERigElementType::Control ? 3 : 2;
        const FIntPoint Pixel = ProjectedPointToPixel(*Point, Min, Max, Size, Margin);
        DrawPoint(Pixels, Size, Size, Pixel.X, Pixel.Y, RigElementColor(Key), Radius);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), InvalidTransformCount == 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Size);
    Image->SetNumberField(TEXT("height"), Size);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("hierarchy_total_count"), Hierarchy->Num());
    Image->SetNumberField(TEXT("drawable_key_count"), DrawableKeys.Num());
    Image->SetNumberField(TEXT("bone_count"), BoneKeys.Num());
    Image->SetNumberField(TEXT("control_count"), ControlKeys.Num());
    Image->SetNumberField(TEXT("null_count"), NullKeys.Num());
    Image->SetNumberField(TEXT("root_count"), RootKeys.Num());
    Image->SetNumberField(TEXT("drawn_root_or_unresolved_parent_count"), RootCount);
    Image->SetNumberField(TEXT("drawn_parent_line_count"), DrawnParentLineCount);
    Image->SetNumberField(TEXT("invalid_transform_count"), InvalidTransformCount);
    return Image;
}

void AppendControlRigFailureImage(UObject* Asset, const FAssetData& AssetData, const FString& Kind, const FString& ViewName, const FString& Reason, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    TSharedRef<FJsonObject> Image = BuildImageRecord(Kind, IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString(), ViewName);
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), Reason);
    VisualImages.Add(JsonObjectValue(Image));
}

void AppendControlRigObservationImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(Asset);
    if (!IsValid(ControlRigBlueprint))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_hierarchy_projection"), TEXT("blueprint_initial_front"), TEXT("Asset is not a UControlRigBlueprint"), VisualImages);
        return;
    }

    URigHierarchy* BlueprintHierarchy = ControlRigBlueprint->GetHierarchy();
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        BlueprintHierarchy,
        OutputDir,
        TEXT("control_rig_hierarchy_projection"),
        TEXT("blueprint_initial_front"),
        TEXT("UControlRigBlueprint.GetHierarchy initial global transforms"),
        true,
        FVector3d(0.0, 1.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        BlueprintHierarchy,
        OutputDir,
        TEXT("control_rig_hierarchy_projection"),
        TEXT("blueprint_initial_side"),
        TEXT("UControlRigBlueprint.GetHierarchy initial global transforms"),
        true,
        FVector3d(1.0, 0.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));

    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!Blueprint || Blueprint->GeneratedClass == nullptr)
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated Control Rig class is missing"), VisualImages);
        return;
    }
    if (!Blueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass()) || Blueprint->GeneratedClass->HasAnyClassFlags(CLASS_Abstract))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated class is not an instantiable UControlRig subclass"), VisualImages);
        return;
    }

    UControlRig* RigInstance = NewObject<UControlRig>(GetTransientPackage(), Blueprint->GeneratedClass);
    if (!IsValid(RigInstance))
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Generated Control Rig instance could not be created"), VisualImages);
        return;
    }

    RigInstance->Initialize(true);
    if (USkeletalMesh* PreviewMesh = ControlRigBlueprint->GetPreviewMesh())
    {
        RigInstance->SetBoneInitialTransformsFromSkeletalMesh(PreviewMesh);
    }
    RigInstance->RequestInit();
    if (!RigInstance->CanExecute())
    {
        AppendControlRigFailureImage(Asset, AssetData, TEXT("control_rig_runtime_pose_projection"), TEXT("runtime_forward_solve_front"), TEXT("Runtime Control Rig reported CanExecute=false after initialization"), VisualImages);
        return;
    }

    RigInstance->SetEventQueue({FRigUnit_PrepareForExecution::EventName});
    RigInstance->Evaluate_AnyThread();
    RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
    RigInstance->Evaluate_AnyThread();

    URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy();
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        RuntimeHierarchy,
        OutputDir,
        TEXT("control_rig_runtime_pose_projection"),
        TEXT("runtime_forward_solve_front"),
        TEXT("Generated UControlRig initialized, RequestInit called, PrepareForExecution and BeginExecution event queues evaluated, then URigHierarchy current global transforms sampled"),
        false,
        FVector3d(0.0, 1.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
    VisualImages.Add(JsonObjectValue(RenderControlRigHierarchyProjection(
        Asset,
        AssetData,
        RuntimeHierarchy,
        OutputDir,
        TEXT("control_rig_runtime_pose_projection"),
        TEXT("runtime_forward_solve_side"),
        TEXT("Generated UControlRig initialized, RequestInit called, PrepareForExecution and BeginExecution event queues evaluated, then URigHierarchy current global transforms sampled"),
        false,
        FVector3d(1.0, 0.0, 0.0),
        FVector3d(0.0, 0.0, 1.0))));
}

struct FMaterialObservationNode
{
    const UMaterialExpression* Expression = nullptr;
    int32 Index = INDEX_NONE;
    FVector2D EditorPosition = FVector2D::ZeroVector;
    FIntPoint Pixel = FIntPoint::ZeroValue;
    FColor Color = FColor::White;
};

struct FMaterialObservationEdge
{
    int32 FromIndex = INDEX_NONE;
    int32 ToIndex = INDEX_NONE;
    FString RootInputName;
};

FColor MaterialExpressionClassColor(const UMaterialExpression* Expression)
{
    if (!Expression || !Expression->GetClass())
    {
        return FColor(130, 130, 124, 255);
    }

    const FString ClassName = Expression->GetClass()->GetName();
    if (ClassName.Contains(TEXT("Texture")))
    {
        return FColor(47, 111, 165, 255);
    }
    if (ClassName.Contains(TEXT("Vector")))
    {
        return FColor(190, 103, 48, 255);
    }
    if (ClassName.Contains(TEXT("Scalar")) || ClassName.Contains(TEXT("Constant")))
    {
        return FColor(123, 91, 154, 255);
    }
    if (ClassName.Contains(TEXT("Multiply")) || ClassName.Contains(TEXT("Add")) || ClassName.Contains(TEXT("Subtract")) || ClassName.Contains(TEXT("Divide")))
    {
        return FColor(62, 139, 95, 255);
    }
    if (ClassName.Contains(TEXT("Parameter")))
    {
        return FColor(38, 144, 126, 255);
    }
    return StableObservationColor(ClassName);
}

const FExpressionInput* TryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container)
{
    if (!StructProperty || !StructProperty->Struct || Container == nullptr)
    {
        return nullptr;
    }
    const FString StructName = StructProperty->Struct->GetName();
    if (StructProperty->Struct->FindPropertyByName(TEXT("Expression")) == nullptr
        || (StructName != TEXT("ExpressionInput") && !StructName.EndsWith(TEXT("MaterialInput"))))
    {
        return nullptr;
    }
    return StructProperty->ContainerPtrToValuePtr<FExpressionInput>(Container);
}

void AppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FMaterialObservationEdge>& OutEdges)
{
    if (Container == nullptr || Struct == nullptr || OwnerIndex == INDEX_NONE)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(Struct, EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = TryGetExpressionInputProperty(StructProperty, Container);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = OwnerIndex;
        OutEdges.Add(Edge);
    }
}

void AppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FMaterialObservationEdge>& OutEdges)
{
    if (!EditorOnlyData)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(EditorOnlyData->GetClass(), EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = TryGetExpressionInputProperty(StructProperty, EditorOnlyData);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = INDEX_NONE;
        Edge.RootInputName = PropertyIt->GetName();
        OutEdges.Add(Edge);
    }
}

TSharedRef<FJsonObject> RenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("material_graph_summary"), AssetPath, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterial.GetExpressions plus UMaterialEditorOnlyData root expression inputs"));

    if (!IsValid(MaterialInterface))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const UMaterial* BaseMaterial = MaterialInterface->GetMaterial();
    if (!BaseMaterial)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material interface did not resolve a base UMaterial"));
        return Image;
    }

#if WITH_EDITORONLY_DATA
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = BaseMaterial->GetExpressions();
    constexpr int32 Width = 1024;
    constexpr int32 Height = 768;
    constexpr int32 Margin = 54;
    constexpr int32 RootLaneX = Width - 66;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    TArray<FMaterialObservationNode> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    double MinX = TNumericLimits<double>::Max();
    double MinY = TNumericLimits<double>::Max();
    double MaxX = TNumericLimits<double>::Lowest();
    double MaxY = TNumericLimits<double>::Lowest();
    int32 NodeIndex = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }

        FMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = MaterialExpressionClassColor(Expression);
        Nodes.Add(Node);
        NodeIndices.Add(Expression, NodeIndex);
        MinX = FMath::Min(MinX, static_cast<double>(Expression->MaterialExpressionEditorX));
        MinY = FMath::Min(MinY, static_cast<double>(Expression->MaterialExpressionEditorY));
        MaxX = FMath::Max(MaxX, static_cast<double>(Expression->MaterialExpressionEditorX));
        MaxY = FMath::Max(MaxY, static_cast<double>(Expression->MaterialExpressionEditorY));
        ++NodeIndex;
        if (Nodes.Num() >= 500)
        {
            break;
        }
    }

    const bool bUseEditorPositions = Nodes.Num() > 0 && !FMath::IsNearlyEqual(MinX, MaxX, 1.0) && !FMath::IsNearlyEqual(MinY, MaxY, 1.0);
    const int32 GraphRight = Width - 150;
    const int32 GraphBottom = Height - Margin;
    const int32 AvailableWidth = GraphRight - Margin;
    const int32 AvailableHeight = GraphBottom - Margin;
    const int32 GridColumns = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<double>(FMath::Max(1, Nodes.Num())))));
    for (FMaterialObservationNode& Node : Nodes)
    {
        if (bUseEditorPositions)
        {
            const double XRatio = (Node.EditorPosition.X - MinX) / FMath::Max(1.0, MaxX - MinX);
            const double YRatio = (Node.EditorPosition.Y - MinY) / FMath::Max(1.0, MaxY - MinY);
            Node.Pixel = FIntPoint(
                Margin + FMath::RoundToInt(XRatio * AvailableWidth),
                Margin + FMath::RoundToInt(YRatio * AvailableHeight));
        }
        else
        {
            const int32 Row = Node.Index / GridColumns;
            const int32 Column = Node.Index % GridColumns;
            const int32 GridRows = FMath::Max(1, FMath::CeilToInt(static_cast<double>(Nodes.Num()) / static_cast<double>(GridColumns)));
            Node.Pixel = FIntPoint(
                Margin + FMath::RoundToInt((static_cast<double>(Column) + 0.5) * AvailableWidth / static_cast<double>(GridColumns)),
                Margin + FMath::RoundToInt((static_cast<double>(Row) + 0.5) * AvailableHeight / static_cast<double>(GridRows)));
        }
    }

    TArray<FMaterialObservationEdge> Edges;
    for (const FMaterialObservationNode& Node : Nodes)
    {
        AppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }
    AppendMaterialRootInputEdges(BaseMaterial->GetEditorOnlyData(), NodeIndices, Edges);

    TMap<FString, int32> RootInputRows;
    for (const FMaterialObservationEdge& Edge : Edges)
    {
        if (Edge.ToIndex != INDEX_NONE || Edge.RootInputName.IsEmpty())
        {
            continue;
        }
        if (!RootInputRows.Contains(Edge.RootInputName))
        {
            RootInputRows.Add(Edge.RootInputName, RootInputRows.Num());
        }
    }

    const FColor EdgeColor(116, 120, 122, 255);
    const FColor RootEdgeColor(31, 100, 162, 255);
    const FColor NodeBorderColor(36, 38, 40, 255);
    const FColor RootColor(35, 94, 150, 255);
    for (const FMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex))
        {
            continue;
        }
        const FIntPoint From = Nodes[Edge.FromIndex].Pixel;
        if (Nodes.IsValidIndex(Edge.ToIndex))
        {
            DrawLine(Pixels, Width, Height, From, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
        }
        else
        {
            const int32* Row = RootInputRows.Find(Edge.RootInputName);
            const int32 RootCount = FMath::Max(1, RootInputRows.Num());
            const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(Row ? *Row : 0) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
            DrawLine(Pixels, Width, Height, From, FIntPoint(RootLaneX, RootY), RootEdgeColor, 2);
        }
    }

    for (const TPair<FString, int32>& RootInput : RootInputRows)
    {
        const int32 RootCount = FMath::Max(1, RootInputRows.Num());
        const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(RootInput.Value) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
        const FIntPoint RootMin(RootLaneX - 16, RootY - 16);
        const FIntPoint RootMax(RootLaneX + 16, RootY + 16);
        DrawFilledRect(Pixels, Width, Height, RootMin, RootMax, RootColor);
        DrawRectOutline(Pixels, Width, Height, RootMin, RootMax, NodeBorderColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        DrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        DrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        DrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(MaterialInterface->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Base material has no editor expression nodes; rendered empty-graph marker from the real UMaterial"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    Image->SetNumberField(TEXT("node_count"), Nodes.Num());
    Image->SetNumberField(TEXT("edge_count"), Edges.Num());
    Image->SetNumberField(TEXT("root_input_count"), RootInputRows.Num());
    Image->SetBoolField(TEXT("used_editor_positions"), bUseEditorPositions);
    Image->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    return Image;
#else
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available for material graph observation"));
    return Image;
#endif
}

TSharedRef<FJsonObject> RenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("material_instance_parameter_summary"), AssetPath, TEXT("overrides"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterialInstance scalar/vector/texture parameter override arrays"));

    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    if (!MaterialInstance)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset is not a UMaterialInstance"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const int32 ScalarCount = MaterialInstance->ScalarParameterValues.Num();
    const int32 VectorCount = MaterialInstance->VectorParameterValues.Num();
    const int32 TextureCount = MaterialInstance->TextureParameterValues.Num();
    const int32 RowCount = FMath::Max(1, ScalarCount + VectorCount + TextureCount);
    constexpr int32 Width = 1024;
    const int32 Height = FMath::Clamp(96 + RowCount * 42, 220, 900);
    constexpr int32 MarginX = 44;
    constexpr int32 TopY = 48;
    constexpr int32 RowHeight = 36;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor BorderColor(50, 54, 56, 255);
    const FColor ScalarColor(123, 91, 154, 255);
    const FColor VectorBorderColor(190, 103, 48, 255);
    const FColor TextureColor(47, 111, 165, 255);
    int32 RowIndex = 0;
    for (const FScalarParameterValue& Parameter : MaterialInstance->ScalarParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 6), FIntPoint(Width - MarginX, Y + 24), BorderColor, 1);
        const double Normalized = FMath::Clamp(static_cast<double>(Parameter.ParameterValue), 0.0, 1.0);
        const int32 FillRight = MarginX + FMath::RoundToInt(Normalized * static_cast<double>(Width - MarginX * 2));
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 1, Y + 7), FIntPoint(FillRight, Y + 23), ScalarColor);
        ++RowIndex;
    }

    for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FLinearColor& Value = Parameter.ParameterValue;
        const FColor SwatchColor = Value.ToFColor(true);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), SwatchColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), VectorBorderColor, 2);
        const int32 AlphaFill = FMath::RoundToInt(FMath::Clamp(static_cast<double>(Value.A), 0.0, 1.0) * static_cast<double>(Width - MarginX * 2 - 120));
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(MarginX + 120 + AlphaFill, Y + 22), VectorBorderColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(Width - MarginX, Y + 22), BorderColor, 1);
        ++RowIndex;
    }

    for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FString TexturePath = IsValid(Parameter.ParameterValue) ? Parameter.ParameterValue->GetPathName() : FString();
        const FColor TextureHashColor = TexturePath.IsEmpty() ? FColor(128, 128, 122, 255) : StableObservationColor(TexturePath);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), TextureColor);
        DrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 8, Y + 7), FIntPoint(MarginX + 88, Y + 23), TextureHashColor);
        DrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), BorderColor, 1);
        ++RowIndex;
    }

    if (ScalarCount + VectorCount + TextureCount == 0)
    {
        DrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 70, Height / 2), FIntPoint(Width / 2 + 70, Height / 2), FColor(160, 91, 64, 255), 4);
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(MaterialInstance->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_material_instance_parameters")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), RowIndex > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (RowIndex == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Material instance has no scalar, vector, or texture parameter overrides"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("parent"), MaterialInstance->Parent ? MaterialInstance->Parent->GetPathName() : FString());
    Image->SetNumberField(TEXT("scalar_override_count"), ScalarCount);
    Image->SetNumberField(TEXT("vector_override_count"), VectorCount);
    Image->SetNumberField(TEXT("texture_override_count"), TextureCount);
    Image->SetNumberField(TEXT("drawn_row_count"), RowIndex);
    return Image;
}

void AppendMaterialObservationImages(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderMaterialGraphSummary(MaterialInterface, AssetData, OutputDir)));
    if (Cast<UMaterialInstance>(MaterialInterface))
    {
        VisualImages.Add(JsonObjectValue(RenderMaterialInstanceParameterSummary(MaterialInterface, AssetData, OutputDir)));
    }
}

void AppendNiagaraObservationImages(UNiagaraSystem* NiagaraSystem, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    const FString AssetPath = IsValid(NiagaraSystem) ? NiagaraSystem->GetPathName() : AssetData.GetObjectPathString();
    const FString ReportText = UCodexAssetAutomationBPLibrary::RenderNiagaraObservationImagesJson(NiagaraSystem, OutputDir);
    const TSharedPtr<FJsonObject> Report = ParseJsonObjectString(ReportText);
    const TArray<TSharedPtr<FJsonValue>>* Images = nullptr;
    if (Report.IsValid() && Report->TryGetArrayField(TEXT("visual_images"), Images) && Images != nullptr)
    {
        for (const TSharedPtr<FJsonValue>& Image : *Images)
        {
            VisualImages.Add(Image);
        }
        return;
    }

    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("niagara_system_summary"), AssetPath, TEXT("emitters_renderers_spawn"));
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("CodexAssetAutomationBPLibrary.RenderNiagaraObservationImagesJson returned invalid JSON"));
    VisualImages.Add(JsonObjectValue(Image));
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

TSharedRef<FJsonObject> RenderSoundWaveformPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SoundWave) ? SoundWave->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("sound_waveform_preview"), AssetPath, TEXT("imported_pcm"));
    if (!IsValid(SoundWave))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("SoundWave could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    TArray<uint8> RawPcmData;
    uint32 SampleRate = 0;
    uint16 NumChannels = 0;
    if (!SoundWave->GetImportedSoundWaveData(RawPcmData, SampleRate, NumChannels) || RawPcmData.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data"));
        return Image;
    }
    if (SampleRate == 0 || NumChannels == 0 || RawPcmData.Num() < static_cast<int32>(sizeof(int16)))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM metadata is invalid"));
        return Image;
    }

    const int32 TotalSamples = RawPcmData.Num() / static_cast<int32>(sizeof(int16));
    const int32 FrameCount = TotalSamples / static_cast<int32>(NumChannels);
    if (FrameCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM data contains no complete frames"));
        return Image;
    }

    const int16* Samples = reinterpret_cast<const int16*>(RawPcmData.GetData());
    int32 ClippedSampleCount = 0;
    int32 PeakAbsSample = 0;
    double SumSquares = 0.0;
    for (int32 SampleIndex = 0; SampleIndex < TotalSamples; ++SampleIndex)
    {
        const int32 Value = static_cast<int32>(Samples[SampleIndex]);
        const int32 AbsValue = FMath::Abs(Value);
        PeakAbsSample = FMath::Max(PeakAbsSample, AbsValue);
        if (AbsValue >= 32767)
        {
            ++ClippedSampleCount;
        }
        const double Normalized = static_cast<double>(Value) / 32768.0;
        SumSquares += Normalized * Normalized;
    }

    constexpr int32 Width = 1024;
    const int32 DrawnChannelCount = FMath::Clamp(static_cast<int32>(NumChannels), 1, 8);
    const int32 LaneHeight = 96;
    const int32 Height = DrawnChannelCount * LaneHeight;
    constexpr int32 MarginX = 20;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor CenterColor(190, 190, 184, 255);
    const FColor WaveColor(34, 97, 150, 255);
    for (int32 ChannelIndex = 0; ChannelIndex < DrawnChannelCount; ++ChannelIndex)
    {
        const int32 LaneTop = ChannelIndex * LaneHeight;
        const int32 CenterY = LaneTop + LaneHeight / 2;
        const int32 AmplitudePixels = FMath::Max(1, LaneHeight / 2 - 10);
        DrawLine(Pixels, Width, Height, FIntPoint(MarginX, CenterY), FIntPoint(Width - MarginX - 1, CenterY), CenterColor, 1);

        for (int32 X = MarginX; X < Width - MarginX; ++X)
        {
            const double StartRatio = static_cast<double>(X - MarginX) / static_cast<double>(Width - MarginX * 2);
            const double EndRatio = static_cast<double>(X - MarginX + 1) / static_cast<double>(Width - MarginX * 2);
            const int32 StartFrame = FMath::Clamp(FMath::FloorToInt(StartRatio * FrameCount), 0, FrameCount - 1);
            const int32 EndFrame = FMath::Clamp(FMath::Max(StartFrame + 1, FMath::CeilToInt(EndRatio * FrameCount)), 1, FrameCount);
            int32 MinValue = 0;
            int32 MaxValue = 0;
            for (int32 FrameIndex = StartFrame; FrameIndex < EndFrame; ++FrameIndex)
            {
                const int32 SampleIndex = FrameIndex * static_cast<int32>(NumChannels) + ChannelIndex;
                if (SampleIndex >= TotalSamples)
                {
                    continue;
                }
                const int32 Value = static_cast<int32>(Samples[SampleIndex]);
                MinValue = FMath::Min(MinValue, Value);
                MaxValue = FMath::Max(MaxValue, Value);
            }

            const int32 Y0 = CenterY - FMath::RoundToInt((static_cast<double>(MaxValue) / 32768.0) * AmplitudePixels);
            const int32 Y1 = CenterY - FMath::RoundToInt((static_cast<double>(MinValue) / 32768.0) * AmplitudePixels);
            DrawLine(Pixels, Width, Height, FIntPoint(X, Y0), FIntPoint(X, Y1), WaveColor, 1);
        }
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SoundWave->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_waveform_imported_pcm")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!SaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    const double DurationSeconds = static_cast<double>(FrameCount) / static_cast<double>(SampleRate);
    const double PeakLevel = static_cast<double>(PeakAbsSample) / 32768.0;
    const double RmsLevel = FMath::Sqrt(SumSquares / static_cast<double>(TotalSamples));
    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_rate"), SampleRate);
    Image->SetNumberField(TEXT("num_channels"), NumChannels);
    Image->SetNumberField(TEXT("drawn_channels"), DrawnChannelCount);
    Image->SetNumberField(TEXT("frame_count"), FrameCount);
    Image->SetNumberField(TEXT("duration_seconds"), DurationSeconds);
    Image->SetNumberField(TEXT("raw_pcm_bytes"), RawPcmData.Num());
    Image->SetNumberField(TEXT("peak_abs_sample"), PeakAbsSample);
    Image->SetNumberField(TEXT("peak_level"), PeakLevel);
    Image->SetNumberField(TEXT("rms_level"), RmsLevel);
    Image->SetNumberField(TEXT("clipped_sample_count"), ClippedSampleCount);
    Image->SetStringField(TEXT("source"), TEXT("USoundWave.GetImportedSoundWaveData imported PCM"));
    return Image;
}

TSharedRef<FJsonObject> RenderSoundSpectrogramPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir)
{
    const FString AssetPath = IsValid(SoundWave) ? SoundWave->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("sound_spectrogram_preview"), AssetPath, TEXT("imported_pcm_spectrogram"));
    if (!IsValid(SoundWave))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("SoundWave could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    TArray<uint8> RawPcmData;
    uint32 SampleRate = 0;
    uint16 NumChannels = 0;
    if (!SoundWave->GetImportedSoundWaveData(RawPcmData, SampleRate, NumChannels) || RawPcmData.Num() <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data"));
        return Image;
    }
    if (SampleRate == 0 || NumChannels == 0 || RawPcmData.Num() < static_cast<int32>(sizeof(int16)))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM metadata is invalid"));
        return Image;
    }

    const int32 TotalSamples = RawPcmData.Num() / static_cast<int32>(sizeof(int16));
    const int32 FrameCount = TotalSamples / static_cast<int32>(NumChannels);
    if (FrameCount <= 0)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Imported PCM data contains no complete frames"));
        return Image;
    }

    const int16* Samples = reinterpret_cast<const int16*>(RawPcmData.GetData());
    constexpr int32 Width = 384;
    constexpr int32 Height = 192;
    constexpr int32 FrequencyBins = 96;
    const int32 WindowSize = FMath::Clamp(FrameCount < 4096 ? 256 : 512, 64, FMath::Max(64, FrameCount));
    const int32 MaxDftBin = FMath::Max(1, WindowSize / 2);
    const double Nyquist = static_cast<double>(SampleRate) * 0.5;
    const double MaxDisplayFrequency = FMath::Min(Nyquist, 12000.0);

    TArray<double> Magnitudes;
    Magnitudes.SetNumZeroed(Width * FrequencyBins);
    double PeakMagnitude = 0.0;
    int32 PeakBin = 0;
    for (int32 X = 0; X < Width; ++X)
    {
        const double CenterRatio = Width <= 1 ? 0.0 : static_cast<double>(X) / static_cast<double>(Width - 1);
        const int32 CenterFrame = FMath::Clamp(FMath::RoundToInt(CenterRatio * static_cast<double>(FrameCount - 1)), 0, FrameCount - 1);
        const int32 StartFrame = CenterFrame - WindowSize / 2;
        for (int32 Bin = 0; Bin < FrequencyBins; ++Bin)
        {
            const double FrequencyRatio = static_cast<double>(Bin + 1) / static_cast<double>(FrequencyBins);
            const double FrequencyHz = FrequencyRatio * MaxDisplayFrequency;
            const int32 DftBin = FMath::Clamp(FMath::RoundToInt(FrequencyHz * static_cast<double>(WindowSize) / static_cast<double>(SampleRate)), 1, MaxDftBin);
            double Real = 0.0;
            double Imag = 0.0;
            double WindowTotal = 0.0;
            for (int32 N = 0; N < WindowSize; ++N)
            {
                const int32 FrameIndex = FMath::Clamp(StartFrame + N, 0, FrameCount - 1);
                double MixedSample = 0.0;
                for (int32 ChannelIndex = 0; ChannelIndex < static_cast<int32>(NumChannels); ++ChannelIndex)
                {
                    const int32 SampleIndex = FrameIndex * static_cast<int32>(NumChannels) + ChannelIndex;
                    if (SampleIndex < TotalSamples)
                    {
                        MixedSample += static_cast<double>(Samples[SampleIndex]) / 32768.0;
                    }
                }
                MixedSample /= static_cast<double>(NumChannels);
                const double Window = 0.5 - 0.5 * FMath::Cos((UE_DOUBLE_TWO_PI * static_cast<double>(N)) / static_cast<double>(FMath::Max(1, WindowSize - 1)));
                const double Phase = (UE_DOUBLE_TWO_PI * static_cast<double>(DftBin) * static_cast<double>(N)) / static_cast<double>(WindowSize);
                Real += MixedSample * Window * FMath::Cos(Phase);
                Imag -= MixedSample * Window * FMath::Sin(Phase);
                WindowTotal += Window;
            }

            const double Magnitude = FMath::Sqrt(Real * Real + Imag * Imag) / FMath::Max(WindowTotal, 1.0);
            Magnitudes[X * FrequencyBins + Bin] = Magnitude;
            if (Magnitude > PeakMagnitude)
            {
                PeakMagnitude = Magnitude;
                PeakBin = DftBin;
            }
        }
    }

    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(22, 25, 36, 255);
    }

    constexpr double DbFloor = -72.0;
    for (int32 X = 0; X < Width; ++X)
    {
        for (int32 Bin = 0; Bin < FrequencyBins; ++Bin)
        {
            const double Magnitude = Magnitudes[X * FrequencyBins + Bin];
            const double Db = 20.0 * FMath::LogX(10.0, FMath::Max(Magnitude, 1.0e-8));
            const double Normalized = FMath::Clamp((Db - DbFloor) / FMath::Abs(DbFloor), 0.0, 1.0);
            const int32 Y0 = Height - 1 - FMath::FloorToInt((static_cast<double>(Bin) / static_cast<double>(FrequencyBins)) * Height);
            const int32 Y1 = Height - 1 - FMath::FloorToInt((static_cast<double>(Bin + 1) / static_cast<double>(FrequencyBins)) * Height);
            const int32 MinY = FMath::Clamp(FMath::Min(Y0, Y1), 0, Height - 1);
            const int32 MaxY = FMath::Clamp(FMath::Max(Y0, Y1), 0, Height - 1);
            const FColor Color = SpectrogramColor(Normalized);
            for (int32 Y = MinY; Y <= MaxY; ++Y)
            {
                Pixels[static_cast<int64>(Y) * Width + X] = Color;
            }
        }
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(SoundWave->GetPathName()) : AssetData.PackageName.ToString();
    const FString PngPath = FPaths::Combine(OutputDir, SanitizeObservationFileName(PackageName + TEXT("_spectrogram_imported_pcm")) + TEXT(".png"));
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
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("sample_rate"), SampleRate);
    Image->SetNumberField(TEXT("num_channels"), NumChannels);
    Image->SetNumberField(TEXT("frame_count"), FrameCount);
    Image->SetNumberField(TEXT("duration_seconds"), static_cast<double>(FrameCount) / static_cast<double>(SampleRate));
    Image->SetNumberField(TEXT("window_size_frames"), WindowSize);
    Image->SetNumberField(TEXT("frequency_bin_count"), FrequencyBins);
    Image->SetNumberField(TEXT("max_display_frequency_hz"), MaxDisplayFrequency);
    Image->SetNumberField(TEXT("peak_magnitude"), PeakMagnitude);
    Image->SetNumberField(TEXT("dominant_frequency_hz"), static_cast<double>(PeakBin) * static_cast<double>(SampleRate) / static_cast<double>(WindowSize));
    Image->SetStringField(TEXT("source"), TEXT("USoundWave.GetImportedSoundWaveData imported PCM deterministic short-time DFT"));
    return Image;
}

UWidgetTree* ResolveWidgetTreeForObservation(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass)
{
    OutGeneratedClass = nullptr;
    if (!IsValid(Asset))
    {
        return nullptr;
    }

    if (UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Asset))
    {
        OutGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(WidgetBlueprint->GeneratedClass);
        if (WidgetBlueprint->WidgetTree)
        {
            return WidgetBlueprint->WidgetTree;
        }
    }
    else
    {
        OutGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(Asset->GetClass());
    }

    return OutGeneratedClass ? OutGeneratedClass->GetWidgetTreeArchetype() : nullptr;
}

TSharedRef<FJsonObject> RenderWidgetPreview(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : AssetData.GetObjectPathString();
    TSharedRef<FJsonObject> Image = BuildImageRecord(TEXT("widget_umg_render"), AssetPath, ViewName);
    Image->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Image->SetNumberField(TEXT("width"), DrawSize.X);
    Image->SetNumberField(TEXT("height"), DrawSize.Y);

    if (!IsValid(Asset))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!FApp::CanEverRender())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Unreal commandlet rendering is not available; observe must run with -AllowCommandletRendering"));
        return Image;
    }
    if (!FSlateApplication::IsInitialized())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Slate application is not initialized in commandlet runtime; Widget Blueprint rendered previews require a live Unreal Editor runtime"));
        return Image;
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* WidgetTree = ResolveWidgetTreeForObservation(Asset, GeneratedClass);
    if (!WidgetTree || !WidgetTree->RootWidget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget tree root was unavailable"));
        return Image;
    }

    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    TSharedRef<SWidget> SlateWidget = WidgetTree->RootWidget->TakeWidget();
    SlateWidget->SlatePrepass(1.0f);

    FWidgetRenderer WidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
    UTextureRenderTarget2D* RenderTarget = FWidgetRenderer::CreateTargetFor(RenderDrawSize, TF_Bilinear, true);
    if (!RenderTarget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer did not create a render target"));
        return Image;
    }

    RenderTarget->AddToRoot();
    WidgetRenderer.DrawWidget(RenderTarget, SlateWidget, RenderDrawSize, 0.0f, false);
    FlushRenderingCommands();

    TArray<FColor> SurfacePixels;
    FTextureRenderTargetResource* Resource = RenderTarget->GameThread_GetRenderTargetResource();
    const bool bReadPixels = Resource && Resource->ReadPixels(SurfacePixels);
    RenderTarget->RemoveFromRoot();

    if (!bReadPixels || SurfacePixels.Num() != DrawSize.X * DrawSize.Y)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Rendered widget pixels could not be read back from the render target"));
        return Image;
    }

    FImage Raster(DrawSize.X, DrawSize.Y, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        Pixels[Index] = SurfacePixels[Index];
    }

    if (!HasVisibleAlphaPixels(Raster))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer returned a fully transparent or empty image"));
        return Image;
    }

    const FString PackageName = AssetData.PackageName.IsNone() ? NormalizePackageName(Asset->GetPathName()) : AssetData.PackageName.ToString();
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
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("widget_tree"), WidgetTree->GetPathName());
    Image->SetStringField(TEXT("root_widget"), WidgetTree->RootWidget->GetPathName());
    Image->SetStringField(TEXT("generated_class"), GeneratedClass ? GeneratedClass->GetPathName() : FString());
    return Image;
}

void AppendWidgetRenderedPreviewImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages)
{
    VisualImages.Add(JsonObjectValue(RenderWidgetPreview(Asset, AssetData, OutputDir, FIntPoint(1280, 720), TEXT("render_1280x720"))));
    VisualImages.Add(JsonObjectValue(RenderWidgetPreview(Asset, AssetData, OutputDir, FIntPoint(1920, 1080), TEXT("render_1920x1080"))));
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

template <typename ExpressionType>
ExpressionType* FindFirstMaterialExpression(UMaterial* Material)
{
    if (!Material)
    {
        return nullptr;
    }

    for (UMaterialExpression* Expression : Material->GetExpressions())
    {
        if (ExpressionType* TypedExpression = Cast<ExpressionType>(Expression))
        {
            return TypedExpression;
        }
    }
    return nullptr;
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

bool SetButtonFocusableForAuthoring(UButton* Button, const bool bFocusable, FString& OutFailureReason)
{
    if (!IsValid(Button))
    {
        OutFailureReason = TEXT("Button is invalid");
        return false;
    }

    FBoolProperty* IsFocusableProperty = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"));
    if (!IsFocusableProperty)
    {
        OutFailureReason = TEXT("UButton IsFocusable property could not be resolved");
        return false;
    }

    IsFocusableProperty->SetPropertyValue_InContainer(Button, bFocusable);
    return true;
}

bool AuthorWidgetMenuStateAnimation(UWidgetBlueprint* WidgetBlueprint, UWidget* AnimationTarget, FString& OutFailureReason)
{
    if (!IsValid(WidgetBlueprint))
    {
        OutFailureReason = TEXT("Widget blueprint is invalid for menu-state animation authoring");
        return false;
    }
    if (!IsValid(AnimationTarget))
    {
        OutFailureReason = TEXT("Menu-state animation target widget is invalid");
        return false;
    }

    AnimationTarget->Modify();
    AnimationTarget->SetRenderOpacity(1.0f);

    const FName AnimationName = MakeUniqueObjectName(WidgetBlueprint, UWidgetAnimation::StaticClass(), TEXT("CodexMenuStatePulse"));
    UWidgetAnimation* MenuAnimation = NewObject<UWidgetAnimation>(WidgetBlueprint, AnimationName, RF_Transactional);
    if (!IsValid(MenuAnimation))
    {
        OutFailureReason = TEXT("Failed to create UWidgetAnimation for menu-state workflow");
        return false;
    }
    MenuAnimation->Modify();
#if WITH_EDITOR
    MenuAnimation->SetDisplayLabel(AnimationName.ToString());
#endif

    MenuAnimation->MovieScene = NewObject<UMovieScene>(MenuAnimation, AnimationName, RF_Transactional);
    UMovieScene* MovieScene = MenuAnimation->GetMovieScene();
    if (!IsValid(MovieScene))
    {
        OutFailureReason = TEXT("Failed to create MovieScene for Widget animation");
        return false;
    }
    MovieScene->Modify();
    MovieScene->SetTickResolutionDirectly(FFrameRate(20, 1));
    MovieScene->SetDisplayRate(FFrameRate(20, 1));

    const FFrameNumber StartFrame(0);
    const FFrameNumber MidFrame(10);
    const FFrameNumber EndFrame(20);
    MovieScene->SetPlaybackRange(StartFrame, EndFrame.Value + 1);
#if WITH_EDITORONLY_DATA
    MovieScene->GetEditorData().WorkStart = 0.0;
    MovieScene->GetEditorData().WorkEnd = 1.0;
    MovieScene->GetEditorData().ViewStart = 0.0;
    MovieScene->GetEditorData().ViewEnd = 1.0;
#endif

    const FGuid PossessableGuid = MovieScene->AddPossessable(AnimationTarget->GetName(), AnimationTarget->GetClass());
    if (!PossessableGuid.IsValid())
    {
        OutFailureReason = TEXT("Failed to add Widget animation possessable binding");
        return false;
    }

    FWidgetAnimationBinding Binding;
    Binding.WidgetName = AnimationTarget->GetFName();
    Binding.AnimationGuid = PossessableGuid;
    Binding.bIsRootWidget = false;
    MenuAnimation->AnimationBindings.Add(Binding);

    UMovieSceneFloatTrack* OpacityTrack = MovieScene->AddTrack<UMovieSceneFloatTrack>(PossessableGuid);
    if (!IsValid(OpacityTrack))
    {
        OutFailureReason = TEXT("Failed to add RenderOpacity float track to Widget animation");
        return false;
    }
    OpacityTrack->Modify();
    OpacityTrack->SetPropertyNameAndPath(FName(TEXT("RenderOpacity")), TEXT("RenderOpacity"));

    UMovieSceneSection* Section = OpacityTrack->CreateNewSection();
    UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(Section);
    if (!IsValid(FloatSection))
    {
        OutFailureReason = TEXT("Failed to create float section for Widget RenderOpacity animation");
        return false;
    }
    FloatSection->Modify();
    FloatSection->SetRange(TRange<FFrameNumber>(StartFrame, EndFrame + 1));
    OpacityTrack->AddSection(*FloatSection);
    OpacityTrack->SetSectionToKey(FloatSection);

    FMovieSceneFloatChannel& Channel = FloatSection->GetChannel();
    Channel.SetDefault(1.0f);
    Channel.AddCubicKey(StartFrame, 1.0f);
    Channel.AddCubicKey(MidFrame, 0.35f);
    Channel.AddCubicKey(EndFrame, 1.0f);
    Channel.AutoSetTangents();

    WidgetBlueprint->Animations.Add(MenuAnimation);
    return true;
}

UWidgetBlueprint* AuthorWidgetBlueprintAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString DisplayText = TEXT("Codex UI Smoke");
    Operation->TryGetStringField(TEXT("display_text"), DisplayText);
    if (DisplayText.TrimStartAndEnd().IsEmpty())
    {
        OutFailureReason = TEXT("Widget display_text must not be empty");
        return nullptr;
    }
    bool bIncludeControllerButtons = false;
    Operation->TryGetBoolField(TEXT("include_controller_buttons"), bIncludeControllerButtons);
    bool bIncludeMenuAnimation = false;
    Operation->TryGetBoolField(TEXT("include_menu_animation"), bIncludeMenuAnimation);
    FString PrimaryLabel = TEXT("Accept");
    Operation->TryGetStringField(TEXT("primary_label"), PrimaryLabel);
    FString SecondaryLabel = TEXT("Back");
    Operation->TryGetStringField(TEXT("secondary_label"), SecondaryLabel);
    if (bIncludeControllerButtons && (PrimaryLabel.TrimStartAndEnd().IsEmpty() || SecondaryLabel.TrimStartAndEnd().IsEmpty()))
    {
        OutFailureReason = TEXT("Widget controller button labels must not be empty");
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UWidgetBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(ExistingObject);
    const bool bCreated = WidgetBlueprint == nullptr;
    if (WidgetBlueprint == nullptr)
    {
        UWidgetBlueprintFactory* WidgetFactory = NewObject<UWidgetBlueprintFactory>();
        WidgetFactory->BlueprintType = BPTYPE_Normal;
        WidgetFactory->ParentClass = UUserWidget::StaticClass();
        WidgetBlueprint = Cast<UWidgetBlueprint>(WidgetFactory->FactoryCreateNew(
            UWidgetBlueprint::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(WidgetBlueprint) || !WidgetBlueprint->WidgetTree)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create widget blueprint: %s"), *AssetPath);
        return nullptr;
    }

    WidgetBlueprint->Modify();
    WidgetBlueprint->WidgetTree->Modify();

    const FName RootName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
    UCanvasPanel* RootCanvas = WidgetBlueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), RootName);
    if (!IsValid(RootCanvas))
    {
        OutFailureReason = TEXT("Failed to create root CanvasPanel for widget blueprint");
        return nullptr;
    }

    const FName TextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("StatusText"));
    UTextBlock* TextBlock = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TextName);
    if (!IsValid(TextBlock))
    {
        OutFailureReason = TEXT("Failed to create TextBlock for widget blueprint");
        return nullptr;
    }

    TextBlock->SetText(FText::FromString(DisplayText));
    TextBlock->SetVisibility(ESlateVisibility::Visible);
    TextBlock->SetClipping(EWidgetClipping::Inherit);

    WidgetBlueprint->WidgetTree->RootWidget = RootCanvas;
    if (UCanvasPanelSlot* TextSlot = RootCanvas->AddChildToCanvas(TextBlock))
    {
        TextSlot->SetAnchors(FAnchors(0.5f, 0.5f));
        TextSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        TextSlot->SetPosition(bIncludeControllerButtons ? FVector2D(0.0f, -110.0f) : FVector2D(0.0f, 0.0f));
        TextSlot->SetSize(FVector2D(420.0f, 80.0f));
    }

    UButton* PrimaryButton = nullptr;
    if (bIncludeControllerButtons)
    {
        const FName PrimaryButtonName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UButton::StaticClass(), TEXT("PrimaryButton"));
        PrimaryButton = WidgetBlueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), PrimaryButtonName);
        const FName SecondaryButtonName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UButton::StaticClass(), TEXT("SecondaryButton"));
        UButton* SecondaryButton = WidgetBlueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), SecondaryButtonName);
        const FName PrimaryTextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("PrimaryButtonText"));
        UTextBlock* PrimaryText = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), PrimaryTextName);
        const FName SecondaryTextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("SecondaryButtonText"));
        UTextBlock* SecondaryText = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), SecondaryTextName);
        if (!IsValid(PrimaryButton) || !IsValid(SecondaryButton) || !IsValid(PrimaryText) || !IsValid(SecondaryText))
        {
            OutFailureReason = TEXT("Failed to create controller navigation buttons for widget blueprint");
            return nullptr;
        }

        PrimaryText->SetText(FText::FromString(PrimaryLabel));
        PrimaryText->SetVisibility(ESlateVisibility::Visible);
        PrimaryText->SetClipping(EWidgetClipping::Inherit);
        SecondaryText->SetText(FText::FromString(SecondaryLabel));
        SecondaryText->SetVisibility(ESlateVisibility::Visible);
        SecondaryText->SetClipping(EWidgetClipping::Inherit);

        if (!SetButtonFocusableForAuthoring(PrimaryButton, true, OutFailureReason)
            || !SetButtonFocusableForAuthoring(SecondaryButton, true, OutFailureReason))
        {
            return nullptr;
        }
        PrimaryButton->SetVisibility(ESlateVisibility::Visible);
        PrimaryButton->SetClipping(EWidgetClipping::Inherit);
        PrimaryButton->SetContent(PrimaryText);
        SecondaryButton->SetVisibility(ESlateVisibility::Visible);
        SecondaryButton->SetClipping(EWidgetClipping::Inherit);
        SecondaryButton->SetContent(SecondaryText);

        if (UCanvasPanelSlot* PrimarySlot = RootCanvas->AddChildToCanvas(PrimaryButton))
        {
            PrimarySlot->SetAnchors(FAnchors(0.5f, 0.5f));
            PrimarySlot->SetAlignment(FVector2D(0.5f, 0.5f));
            PrimarySlot->SetPosition(FVector2D(-130.0f, 40.0f));
            PrimarySlot->SetSize(FVector2D(220.0f, 64.0f));
        }
        if (UCanvasPanelSlot* SecondarySlot = RootCanvas->AddChildToCanvas(SecondaryButton))
        {
            SecondarySlot->SetAnchors(FAnchors(0.5f, 0.5f));
            SecondarySlot->SetAlignment(FVector2D(0.5f, 0.5f));
            SecondarySlot->SetPosition(FVector2D(130.0f, 40.0f));
            SecondarySlot->SetSize(FVector2D(220.0f, 64.0f));
        }

        PrimaryButton->Navigation = NewObject<UWidgetNavigation>(PrimaryButton, UWidgetNavigation::StaticClass(), NAME_None, RF_Transactional);
        SecondaryButton->Navigation = NewObject<UWidgetNavigation>(SecondaryButton, UWidgetNavigation::StaticClass(), NAME_None, RF_Transactional);
        if (PrimaryButton->Navigation && SecondaryButton->Navigation)
        {
            PrimaryButton->Navigation->Right.Rule = EUINavigationRule::Explicit;
            PrimaryButton->Navigation->Right.Widget = SecondaryButton;
            PrimaryButton->Navigation->Right.WidgetToFocus = SecondaryButton->GetFName();
            PrimaryButton->Navigation->Next.Rule = EUINavigationRule::Explicit;
            PrimaryButton->Navigation->Next.Widget = SecondaryButton;
            PrimaryButton->Navigation->Next.WidgetToFocus = SecondaryButton->GetFName();

            SecondaryButton->Navigation->Left.Rule = EUINavigationRule::Explicit;
            SecondaryButton->Navigation->Left.Widget = PrimaryButton;
            SecondaryButton->Navigation->Left.WidgetToFocus = PrimaryButton->GetFName();
            SecondaryButton->Navigation->Previous.Rule = EUINavigationRule::Explicit;
            SecondaryButton->Navigation->Previous.Widget = PrimaryButton;
            SecondaryButton->Navigation->Previous.WidgetToFocus = PrimaryButton->GetFName();
        }
    }

    if (bIncludeMenuAnimation)
    {
        UWidget* AnimationTarget = IsValid(PrimaryButton) ? Cast<UWidget>(PrimaryButton) : Cast<UWidget>(TextBlock);
        if (!AuthorWidgetMenuStateAnimation(WidgetBlueprint, AnimationTarget, OutFailureReason))
        {
            return nullptr;
        }
    }

    FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);
    WidgetBlueprint->PostEditChange();
    WidgetBlueprint->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(WidgetBlueprint);
    }
    return WidgetBlueprint;
}

UBlueprint* AuthorVehicleShowcaseBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("create_vehicle_showcase_blueprint requires asset_path");
        return nullptr;
    }

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    auto LoadRequiredAsset = [&AssetRegistry, &OutFailureReason](const TSharedPtr<FJsonObject>& SourceOperation, const TCHAR* FieldName, UClass* ExpectedClass) -> UObject*
    {
        FString Path;
        SourceOperation->TryGetStringField(FieldName, Path);
        if (Path.TrimStartAndEnd().IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("create_vehicle_showcase_blueprint requires %s"), FieldName);
            return nullptr;
        }

        FAssetData AssetData;
        UObject* LoadedAsset = LoadAssetFromPath(AssetRegistry, Path, AssetData);
        if (!IsValid(LoadedAsset) || !LoadedAsset->IsA(ExpectedClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("%s could not be loaded as %s: %s"),
                FieldName,
                ExpectedClass ? *ExpectedClass->GetName() : TEXT("expected asset class"),
                *Path);
            return nullptr;
        }
        return LoadedAsset;
    };

    USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(LoadRequiredAsset(Operation, TEXT("skeletal_mesh"), USkeletalMesh::StaticClass()));
    if (!IsValid(SkeletalMesh))
    {
        return nullptr;
    }
    UMaterialInterface* PaintMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("paint_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(PaintMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TireMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("tire_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(TireMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* HubMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("hub_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(HubMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TrimMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("trim_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(TrimMaterial))
    {
        return nullptr;
    }
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(LoadRequiredAsset(Operation, TEXT("niagara_system"), UNiagaraSystem::StaticClass()));
    if (!IsValid(NiagaraSystem))
    {
        return nullptr;
    }
    UBlueprint* ControlRigBlueprint = Cast<UBlueprint>(LoadRequiredAsset(Operation, TEXT("control_rig"), UBlueprint::StaticClass()));
    if (!IsValid(ControlRigBlueprint) || !ControlRigBlueprint->GeneratedClass || !ControlRigBlueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass()))
    {
        OutFailureReason = TEXT("control_rig must be a compiled Control Rig Blueprint with a generated UControlRig class");
        return nullptr;
    }
    USoundBase* EngineSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("engine_sound"), USoundBase::StaticClass()));
    if (!IsValid(EngineSound))
    {
        return nullptr;
    }
    USoundBase* AccelerationSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("acceleration_sound"), USoundBase::StaticClass()));
    if (!IsValid(AccelerationSound))
    {
        return nullptr;
    }
    USoundBase* BrakeSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("brake_sound"), USoundBase::StaticClass()));
    if (!IsValid(BrakeSound))
    {
        return nullptr;
    }
    USoundBase* HardTurnSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("hard_turn_sound"), USoundBase::StaticClass()));
    if (!IsValid(HardTurnSound))
    {
        return nullptr;
    }

    double NumberValue = 0.0;
    float WheelRadiusCm = 34.0f;
    if (Operation->TryGetNumberField(TEXT("wheel_radius"), NumberValue))
    {
        WheelRadiusCm = FMath::Clamp(static_cast<float>(NumberValue), 1.0f, 250.0f);
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UBlueprint* Blueprint = Cast<UBlueprint>(ExistingObject);
    const bool bCreated = Blueprint == nullptr;
    if (Blueprint == nullptr)
    {
        Blueprint = FKismetEditorUtilities::CreateBlueprint(
            AActor::StaticClass(),
            Package,
            FName(*AssetName),
            BPTYPE_Normal,
            UBlueprint::StaticClass(),
            UBlueprintGeneratedClass::StaticClass());
    }
    if (!IsValid(Blueprint) || !Blueprint->SimpleConstructionScript)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Actor Blueprint: %s"), *AssetPath);
        return nullptr;
    }

    Blueprint->Modify();
    USimpleConstructionScript* SCS = Blueprint->SimpleConstructionScript;
    SCS->Modify();

    const FName TailpipeSocketName(TEXT("TailpipeSocket"));
    auto CreateNode = [&SCS, &OutFailureReason](UClass* ComponentClass, const FName VariableName) -> USCS_Node*
    {
        USCS_Node* Node = SCS->CreateNode(ComponentClass, VariableName);
        if (!IsValid(Node) || !IsValid(Node->ComponentTemplate))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create Blueprint component node: %s"), *VariableName.ToString());
            return nullptr;
        }
        Node->ComponentTemplate->ComponentTags.AddUnique(TEXT("CodexVehicleShowcase"));
        return Node;
    };

    USCS_Node* RootNode = CreateNode(USceneComponent::StaticClass(), TEXT("SceneRoot"));
    if (!RootNode)
    {
        return nullptr;
    }
    USceneComponent* RootComponent = Cast<USceneComponent>(RootNode->ComponentTemplate);
    RootComponent->Mobility = EComponentMobility::Movable;
    SCS->AddNode(RootNode);

    USCS_Node* MeshNode = CreateNode(USkeletalMeshComponent::StaticClass(), TEXT("CarMesh"));
    if (!MeshNode)
    {
        return nullptr;
    }
    USkeletalMeshComponent* MeshComponent = Cast<USkeletalMeshComponent>(MeshNode->ComponentTemplate);
    MeshComponent->SetSkeletalMesh(SkeletalMesh);
    MeshComponent->SetMaterial(0, PaintMaterial);
    MeshComponent->SetMaterial(1, TireMaterial);
    MeshComponent->SetMaterial(2, HubMaterial);
    MeshComponent->SetMaterial(3, TrimMaterial);
    MeshComponent->SetRelativeLocation(FVector::ZeroVector);
    MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
    RootNode->AddChildNode(MeshNode);

    USCS_Node* ControlRigNode = CreateNode(UControlRigComponent::StaticClass(), TEXT("VehicleControlRig"));
    if (!ControlRigNode)
    {
        return nullptr;
    }
    UControlRigComponent* ControlRigComponent = Cast<UControlRigComponent>(ControlRigNode->ComponentTemplate);
    ControlRigComponent->SetControlRigClass(TSubclassOf<UControlRig>(ControlRigBlueprint->GeneratedClass));
    ControlRigComponent->bUpdateRigOnTick = true;
    ControlRigComponent->bUpdateInEditor = true;
    ControlRigComponent->bDrawBones = false;
    ControlRigComponent->bAutoActivate = true;
    MeshNode->AddChildNode(ControlRigNode);

    USCS_Node* NiagaraNode = CreateNode(UNiagaraComponent::StaticClass(), TEXT("TailpipeFireSparks"));
    if (!NiagaraNode)
    {
        return nullptr;
    }
    UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(NiagaraNode->ComponentTemplate);
    NiagaraComponent->SetAsset(NiagaraSystem);
    NiagaraComponent->bAutoActivate = true;
    NiagaraComponent->SetRelativeLocation(FVector(-18.0f, 0.0f, 0.0f));
    NiagaraComponent->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
    NiagaraComponent->SetRelativeScale3D(FVector(0.48f, 0.48f, 0.48f));
    NiagaraNode->AttachToName = TailpipeSocketName;
    MeshNode->AddChildNode(NiagaraNode);

    auto AddAudioNode = [&CreateNode, &MeshNode](const FName NodeName, USoundBase* Sound, const bool bAutoActivate, const FVector& RelativeLocation) -> UAudioComponent*
    {
        USCS_Node* AudioNode = CreateNode(UAudioComponent::StaticClass(), NodeName);
        if (!AudioNode)
        {
            return nullptr;
        }
        UAudioComponent* AudioComponent = Cast<UAudioComponent>(AudioNode->ComponentTemplate);
        AudioComponent->SetSound(Sound);
        AudioComponent->bAutoActivate = bAutoActivate;
        AudioComponent->VolumeMultiplier = bAutoActivate ? 0.55f : 0.82f;
        AudioComponent->SetRelativeLocation(RelativeLocation);
        MeshNode->AddChildNode(AudioNode);
        return AudioComponent;
    };

    if (!AddAudioNode(TEXT("EngineLoopAudio"), EngineSound, true, FVector(24.0f, 0.0f, 78.0f))
        || !AddAudioNode(TEXT("AccelerationAudio"), AccelerationSound, false, FVector(64.0f, 0.0f, 70.0f))
        || !AddAudioNode(TEXT("BrakeAudio"), BrakeSound, false, FVector(-40.0f, 0.0f, 54.0f))
        || !AddAudioNode(TEXT("HardTurnAudio"), HardTurnSound, false, FVector(0.0f, 0.0f, 82.0f)))
    {
        OutFailureReason = TEXT("Failed to create one or more vehicle audio components");
        return nullptr;
    }

    USCS_Node* DriveNode = CreateNode(UCodexVehicleShowcaseDriveComponent::StaticClass(), TEXT("VehicleDriveRuntime"));
    if (!DriveNode)
    {
        return nullptr;
    }
    UCodexVehicleShowcaseDriveComponent* DriveComponent = Cast<UCodexVehicleShowcaseDriveComponent>(DriveNode->ComponentTemplate);
    DriveComponent->WheelRadiusCm = WheelRadiusCm;
    DriveComponent->bAutoPreviewMotionWhenStationary = true;
    DriveComponent->PreviewDriveSpeedCmPerSecond = 180.0f;
    DriveComponent->PreviewSteerAmplitudeDegrees = 26.0f;
    SCS->AddNode(DriveNode);

#if WITH_METADATA
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleShowcaseBlueprint"), TEXT("true"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexAuthoringSource"), TEXT("ue_native_from_scratch_actor_blueprint"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleSkeletalMesh"), *SkeletalMesh->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehiclePaintMaterial"), *PaintMaterial->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleNiagaraSystem"), *NiagaraSystem->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleControlRig"), *ControlRigBlueprint->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleTailpipeSocket"), *TailpipeSocketName.ToString());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleRuntimeDriverComponent"), TEXT("VehicleDriveRuntime"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleAudioComponents"), TEXT("EngineLoopAudio;AccelerationAudio;BrakeAudio;HardTurnAudio"));
#endif

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error || !Blueprint->GeneratedClass || !Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
    {
        OutFailureReason = TEXT("Vehicle showcase Actor Blueprint failed to compile as an AActor Blueprint");
        return nullptr;
    }

    Blueprint->PostEditChange();
    Blueprint->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Blueprint);
    }
    return Blueprint;
}

UNiagaraSystem* AuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
    FString EmitterMode = TEXT("empty");
    Operation->TryGetStringField(TEXT("emitter_mode"), EmitterMode);
    FString EmitterName = TEXT("CodexSprite");
    Operation->TryGetStringField(TEXT("emitter_name"), EmitterName);
    if (EmitterName.TrimStartAndEnd().IsEmpty())
    {
        EmitterName = TEXT("CodexSprite");
    }
    FString EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    Operation->TryGetStringField(TEXT("emitter_template"), EmitterTemplatePath);
    if (EmitterTemplatePath.TrimStartAndEnd().IsEmpty())
    {
        EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UNiagaraSystem::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(ExistingObject);
    const bool bCreated = NiagaraSystem == nullptr;
    if (NiagaraSystem == nullptr)
    {
        NiagaraSystem = NewObject<UNiagaraSystem>(
            Package,
            UNiagaraSystem::StaticClass(),
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional);
        if (IsValid(NiagaraSystem))
        {
            UNiagaraSystemFactoryNew::InitializeSystem(NiagaraSystem, false);
        }
    }
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara system: %s"), *AssetPath);
        return nullptr;
    }

    bool bAuthoredStatelessEmitter = false;
    const bool bRequiresNonEmptyEmitter = EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase);

    if (EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase))
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
                NiagaraSystem,
                TEXT("StatelessEmitter"),
                RF_Transactional);
            if (!IsValid(StatelessEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless sprite emitter: %s"), *EmitterName);
                return nullptr;
            }

            StatelessEmitter->SetUniqueEmitterName(*EmitterName);

            FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
            SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
            SpawnInfo.Rate = FNiagaraDistributionRangeFloat(60.0f);
            SpawnInfo.bEnabled = true;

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
            StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

            UNiagaraSpriteRendererProperties* Renderer = NewObject<UNiagaraSpriteRendererProperties>(
                StatelessEmitter,
                TEXT("Renderer"),
                RF_Transactional);
            if (!IsValid(Renderer))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara sprite renderer for emitter: %s"), *EmitterName);
                return nullptr;
            }

            Renderer->Material = Cast<UMaterialInterface>(FSoftObjectPath(TEXT("Material'/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial'")).TryLoad());
            if (!IsValid(Renderer->Material))
            {
                OutFailureReason = TEXT("Niagara default sprite material could not be loaded: /Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial");
                return nullptr;
            }
            StatelessEmitter->AddRenderer(Renderer, FGuid());

            UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
                GetTransientPackage(),
                *EmitterName,
                RF_Transactional);
            if (!IsValid(EmptyEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless sprite emitter: %s"), *EmitterName);
                return nullptr;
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
                return nullptr;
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
                return nullptr;
            }
            AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
            AddedHandle->SetStatelessEmitter(StatelessEmitter);
            AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
            bAuthoredStatelessEmitter = true;
        }
    }
    else if (EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase))
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UNiagaraEmitter* TemplateEmitter = Cast<UNiagaraEmitter>(FSoftObjectPath(EmitterTemplatePath).TryLoad());
            if (!IsValid(TemplateEmitter))
            {
                OutFailureReason = FString::Printf(TEXT("Niagara emitter template could not be loaded: %s"), *EmitterTemplatePath);
                return nullptr;
            }

            const FGuid AddedEmitterId = FNiagaraEditorUtilities::AddEmitterToSystem(
                *NiagaraSystem,
                *TemplateEmitter,
                TemplateEmitter->GetExposedVersion().VersionGuid,
                true);
            if (!AddedEmitterId.IsValid() || NiagaraSystem->GetNumEmitters() == 0)
            {
                OutFailureReason = FString::Printf(TEXT("Failed to add Niagara emitter template to system: %s"), *EmitterTemplatePath);
                return nullptr;
            }

            FNiagaraEmitterHandle& AddedHandle = NiagaraSystem->GetEmitterHandles().Last();
            AddedHandle.SetName(FName(*EmitterName), *NiagaraSystem);
        }
    }
    else if (!EmitterMode.Equals(TEXT("empty"), ESearchCase::IgnoreCase))
    {
        OutFailureReason = FString::Printf(TEXT("Unsupported Niagara emitter_mode '%s'. Supported modes are default-sprite, stateless-sprite, template, and empty."), *EmitterMode);
        return nullptr;
    }

    if (!bAuthoredStatelessEmitter)
    {
        NiagaraSystem->RequestCompile(false);
        NiagaraSystem->WaitForCompilationComplete();
    }
    if (bRequiresNonEmptyEmitter && NiagaraSystem->GetNumEmitters() == 0)
    {
        OutFailureReason = FString::Printf(TEXT("Niagara system has zero emitters after authoring mode '%s'."), *EmitterMode);
        return nullptr;
    }
    NiagaraSystem->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(NiagaraSystem);
    }
    return NiagaraSystem;
}

bool TryReadVector3Field(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, FVector& OutValue, FString& OutFailureReason)
{
    OutValue = FVector::ZeroVector;
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object.IsValid() || !Object->TryGetArrayField(FieldName, Values))
    {
        OutFailureReason = FString::Printf(TEXT("%s must be an array of three numbers"), FieldName);
        return false;
    }
    if (Values == nullptr || Values->Num() != 3)
    {
        OutFailureReason = FString::Printf(TEXT("%s must be an array of three numbers"), FieldName);
        return false;
    }

    double Components[3] = {0.0, 0.0, 0.0};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        if (!(*Values)[Index].IsValid() || !(*Values)[Index]->TryGetNumber(Components[Index]))
        {
            OutFailureReason = FString::Printf(TEXT("%s[%d] must be a number"), FieldName, Index);
            return false;
        }
    }

    OutValue = FVector(Components[0], Components[1], Components[2]);
    return true;
}

bool IsFiniteVector3(const FVector& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsPositiveFiniteScale3D(const FVector& Value)
{
    return IsFiniteVector3(Value)
        && Value.X > UE_KINDA_SMALL_NUMBER
        && Value.Y > UE_KINDA_SMALL_NUMBER
        && Value.Z > UE_KINDA_SMALL_NUMBER;
}

bool TryGetReferenceSkeletonComponentTransform(const FReferenceSkeleton& RefSkeleton, const FName BoneName, FTransform& OutTransform)
{
    const int32 BoneIndex = RefSkeleton.FindBoneIndex(BoneName);
    if (BoneIndex == INDEX_NONE)
    {
        return false;
    }

    const TArray<FTransform>& LocalTransforms = RefSkeleton.GetRefBonePose();
    if (!LocalTransforms.IsValidIndex(BoneIndex))
    {
        return false;
    }

    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(LocalTransforms.Num());
    for (int32 Index = 0; Index < LocalTransforms.Num(); ++Index)
    {
        const int32 ParentIndex = RefSkeleton.GetParentIndex(Index);
        ComponentTransforms[Index] = ParentIndex >= 0 && ComponentTransforms.IsValidIndex(ParentIndex)
            ? LocalTransforms[Index] * ComponentTransforms[ParentIndex]
            : LocalTransforms[Index];
    }

    OutTransform = ComponentTransforms[BoneIndex];
    return true;
}

FString ExportTransformText(const FTransform& Transform)
{
    FString Output;
    TBaseStructure<FTransform>::Get()->ExportText(Output, &Transform, nullptr, nullptr, PPF_None, nullptr);
    return Output;
}

void SetControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key, const FString& Value)
{
#if WITH_METADATA
    if (IsValid(ControlRigBlueprint))
    {
        if (UPackage* Package = ControlRigBlueprint->GetOutermost())
        {
            Package->GetMetaData().SetValue(ControlRigBlueprint, Key, *Value);
        }
    }
#endif
}

void RemoveControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key)
{
#if WITH_METADATA
    if (IsValid(ControlRigBlueprint))
    {
        if (UPackage* Package = ControlRigBlueprint->GetOutermost())
        {
            Package->GetMetaData().RemoveValue(ControlRigBlueprint, Key);
        }
    }
#endif
}

void ClearCodexControlRigSolveMetadata(UControlRigBlueprint* ControlRigBlueprint)
{
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTranslationOffset"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigExpectedGlobalTransform"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigPropagateToChildren"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSourceAsset"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelRadiusCm"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveDistanceCm"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerDegrees"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSpinDegrees"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelCount"));
    for (int32 Index = 0; Index < 8; ++Index)
    {
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index));
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index));
        RemoveControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index));
    }
}

void ClearCodexControlRigControlMetadata(UControlRigBlueprint* ControlRigBlueprint)
{
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlFixture"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlName"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlTargetBone"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlType"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeVisible"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeName"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeColor"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeTransform"));
    RemoveControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlSourceAsset"));
}

bool ResolveControlRigShapeDefinitionStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ShapeName,
    const FControlRigShapeDefinition*& OutShapeDefinition,
    FString& OutFailureReason)
{
    OutShapeDefinition = nullptr;
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable for shape-library lookup");
        return false;
    }
    if (ShapeName.IsNone())
    {
        OutFailureReason = TEXT("Control Rig control shape name is empty");
        return false;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSoftObjectPtr<UControlRigShapeLibrary>> ShapeLibraries = ControlRigBlueprint->GetShapeLibraries();
    TArray<FString> AvailableShapes;
    int32 LoadedLibraryCount = 0;
    for (TSoftObjectPtr<UControlRigShapeLibrary>& ShapeLibraryPtr : ShapeLibraries)
    {
        UControlRigShapeLibrary* ShapeLibrary = ShapeLibraryPtr.IsValid() ? ShapeLibraryPtr.Get() : ShapeLibraryPtr.LoadSynchronous();
        if (!IsValid(ShapeLibrary))
        {
            continue;
        }

        ++LoadedLibraryCount;
        const FString LibraryName = ShapeLibrary->GetName();
        AvailableShapes.Add(ShapeLibrary->DefaultShape.ShapeName.ToString());
        AvailableShapes.Add(FString::Printf(TEXT("%s.%s"), *LibraryName, *ShapeLibrary->DefaultShape.ShapeName.ToString()));
        for (const FControlRigShapeDefinition& Shape : ShapeLibrary->Shapes)
        {
            AvailableShapes.Add(Shape.ShapeName.ToString());
            AvailableShapes.Add(FString::Printf(TEXT("%s.%s"), *LibraryName, *Shape.ShapeName.ToString()));
        }
    }

    TMap<FString, FString> LibraryNameMap;
    OutShapeDefinition = UControlRigShapeLibrary::GetShapeByName(ShapeName, ShapeLibraries, LibraryNameMap, false);
    if (OutShapeDefinition == nullptr)
    {
        AvailableShapes.Sort();
        OutFailureReason = FString::Printf(
            TEXT("Control Rig shape '%s' was not found in %d loaded shape libraries. Available shapes: %s"),
            *ShapeName.ToString(),
            LoadedLibraryCount,
            AvailableShapes.Num() > 0 ? *FString::Join(AvailableShapes, TEXT(", ")) : TEXT("<none>"));
        return false;
    }
    return true;
#else
    OutFailureReason = TEXT("Control Rig shape-library lookup requires editor-only data");
    return false;
#endif
}

URigVMUnitNode* FindUnitNodeByScriptStruct(URigVMGraph* Model, UScriptStruct* ScriptStruct)
{
    if (!IsValid(Model) || ScriptStruct == nullptr)
    {
        return nullptr;
    }

    for (URigVMNode* Node : Model->GetNodes())
    {
        URigVMUnitNode* UnitNode = Cast<URigVMUnitNode>(Node);
        if (IsValid(UnitNode) && UnitNode->GetScriptStruct() == ScriptStruct)
        {
            return UnitNode;
        }
    }
    return nullptr;
}

const URigVMPin* FindLastExecutePinInChain(const URigVMPin* StartPin)
{
    const URigVMPin* LastPin = StartPin;
    TSet<const URigVMPin*> VisitedPins;
    while (LastPin && !VisitedPins.Contains(LastPin))
    {
        VisitedPins.Add(LastPin);
        const TArray<URigVMPin*> TargetPins = LastPin->GetLinkedTargetPins();
        if (TargetPins.IsEmpty())
        {
            break;
        }
        LastPin = TargetPins[0];
    }
    return LastPin;
}

bool SetRigVMPinDefault(URigVMController* Controller, const FString& PinPath, const FString& DefaultValue, FString& OutFailureReason)
{
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("RigVM controller is unavailable");
        return false;
    }
    if (!Controller->SetPinDefaultValue(PinPath, DefaultValue, true, true, false, false, true))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to set RigVM pin default: %s = %s"), *PinPath, *DefaultValue);
        return false;
    }
    return true;
}

bool AuthorControlRigExpectedSetTransformSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName TargetBone,
    const FVector TranslationOffset,
    const FTransform& ExpectedGlobalTransform,
    const bool bPropagateToChildren,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (TargetBone.IsNone())
    {
        OutFailureReason = TEXT("Control Rig solve target bone is empty");
        return false;
    }

    FRigVMClient* RigVMClient = Cast<URigVMBlueprint>(ControlRigBlueprint)->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        OutFailureReason = TEXT("Control Rig RigVM client is unavailable");
        return false;
    }

    URigVMGraph* Model = RigVMClient->GetDefaultModel();
    if (!IsValid(Model))
    {
        Model = RigVMClient->AddModel(TEXT("RigGraph"), true);
    }
    if (!IsValid(Model))
    {
        OutFailureReason = TEXT("Control Rig default RigVM model is unavailable");
        return false;
    }

    URigVMController* Controller = RigVMClient->GetOrCreateController(Model);
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig RigVM controller is unavailable");
        return false;
    }

    URigVMUnitNode* BeginNode = FindUnitNodeByScriptStruct(Model, FRigUnit_BeginExecution::StaticStruct());
    if (!IsValid(BeginNode))
    {
        BeginNode = Controller->AddUnitNode(FRigUnit_BeginExecution::StaticStruct(), FRigUnit::GetMethodName(), FVector2D::ZeroVector, FString(), true, false);
    }
    if (!IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig BeginExecution node");
        return false;
    }

    URigVMUnitNode* SetTransformNode = Controller->AddUnitNode(
        FRigUnit_SetTransform::StaticStruct(),
        FRigUnit::GetMethodName(),
        FVector2D(420.0f, 0.0f),
        TEXT("CodexExpectedSetTransform"),
        true,
        false);
    if (!IsValid(SetTransformNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig SetTransform node");
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* SetExecutePin = SetTransformNode->FindExecutePin();
    if (!LastExecutePin || !SetExecutePin)
    {
        OutFailureReason = TEXT("Control Rig execute pins were unavailable for authored solve graph");
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), SetExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link Control Rig solve graph from %s to %s"), *LastExecutePin->GetPinPath(), *SetExecutePin->GetPinPath());
        return false;
    }

    const FString NodeName = SetTransformNode->GetName();
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Name"), *NodeName), TargetBone.ToString(), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Type"), *NodeName), TEXT("Bone"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Space"), *NodeName), TEXT("GlobalSpace"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bInitial"), *NodeName), TEXT("False"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Value"), *NodeName), ExportTransformText(ExpectedGlobalTransform), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *NodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *NodeName), bPropagateToChildren ? TEXT("True") : TEXT("False"), OutFailureReason))
    {
        return false;
    }

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"), TEXT("expected_set_transform"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"), TargetBone.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTranslationOffset"), TranslationOffset.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigExpectedGlobalTransform"), ExportTransformText(ExpectedGlobalTransform));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigPropagateToChildren"), bPropagateToChildren ? TEXT("true") : TEXT("false"));
    return true;
}

bool AddControlRigSetTransformNode(
    UControlRigBlueprint* ControlRigBlueprint,
    URigVMGraph* Model,
    URigVMController* Controller,
    URigVMUnitNode* BeginNode,
    const FName TargetBone,
    const FTransform& ExpectedGlobalTransform,
    const FString& NodeNameHint,
    const FVector2D NodePosition,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint) || !IsValid(Model) || !IsValid(Controller) || !IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Control Rig graph context is unavailable for SetTransform authoring");
        return false;
    }
    if (TargetBone.IsNone())
    {
        OutFailureReason = TEXT("Control Rig SetTransform target bone is empty");
        return false;
    }

    URigVMUnitNode* SetTransformNode = Controller->AddUnitNode(
        FRigUnit_SetTransform::StaticStruct(),
        FRigUnit::GetMethodName(),
        NodePosition,
        NodeNameHint,
        true,
        false);
    if (!IsValid(SetTransformNode))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add Control Rig SetTransform node '%s'"), *NodeNameHint);
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* SetExecutePin = SetTransformNode->FindExecutePin();
    if (!LastExecutePin || !SetExecutePin)
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig execute pins were unavailable for SetTransform node '%s'"), *NodeNameHint);
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), SetExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link Control Rig graph from %s to %s"), *LastExecutePin->GetPinPath(), *SetExecutePin->GetPinPath());
        return false;
    }

    const FString NodeName = SetTransformNode->GetName();
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Name"), *NodeName), TargetBone.ToString(), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Item.Type"), *NodeName), TEXT("Bone"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Space"), *NodeName), TEXT("GlobalSpace"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bInitial"), *NodeName), TEXT("False"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Value"), *NodeName), ExportTransformText(ExpectedGlobalTransform), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *NodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *NodeName), TEXT("True"), OutFailureReason))
    {
        return false;
    }

    return true;
}

FTransform BuildVehicleWheelExpectedTransform(
    const FTransform& ReferenceGlobalTransform,
    const bool bFrontAxle,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees)
{
    FTransform ExpectedGlobalTransform = ReferenceGlobalTransform;
    const double SpinDegrees = FMath::RadiansToDegrees(DriveDistanceCm / WheelRadiusCm);
    const FQuat SpinRotation(FVector::YAxisVector, FMath::DegreesToRadians(SpinDegrees));
    const FQuat SteerRotation = bFrontAxle
        ? FQuat(FVector::UpVector, FMath::DegreesToRadians(SteerDegrees))
        : FQuat::Identity;
    ExpectedGlobalTransform.SetRotation((SteerRotation * SpinRotation * ReferenceGlobalTransform.GetRotation()).GetNormalized());
    ExpectedGlobalTransform.NormalizeRotation();
    return ExpectedGlobalTransform;
}

bool AddControlRigVehicleFloatControl(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ControlName,
    const FString& DisplayName,
    const float DefaultValue,
    const FLinearColor& ShapeColor,
    const FTransform& ShapeTransform,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable for vehicle control authoring");
        return false;
    }

    URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy();
    URigHierarchyController* HierarchyController = ControlRigBlueprint->GetHierarchyController();
    if (!IsValid(Hierarchy) || !IsValid(HierarchyController))
    {
        OutFailureReason = TEXT("Control Rig hierarchy or hierarchy controller was unavailable for vehicle control authoring");
        return false;
    }

    const FRigElementKey ControlKey(ControlName, ERigElementType::Control);
    if (Hierarchy->Contains(ControlKey))
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle Control Rig control '%s' already exists"), *ControlName.ToString());
        return false;
    }

    FRigControlSettings Settings;
    Settings.AnimationType = ERigControlAnimationType::AnimationControl;
    Settings.ControlType = ERigControlType::Float;
    Settings.DisplayName = FName(*DisplayName);
    Settings.PrimaryAxis = ERigControlAxis::X;
    Settings.bShapeVisible = true;
    Settings.ShapeVisibility = ERigControlVisibility::BasedOnSelection;
    Settings.ShapeName = FName(TEXT("Default"));
    Settings.ShapeColor = ShapeColor;

    const FRigControlValue ControlValue = FRigControlValue::Make<float>(DefaultValue);
    const FRigElementKey AddedControlKey = HierarchyController->AddControl(
        ControlName,
        FRigElementKey(),
        Settings,
        ControlValue,
        FTransform::Identity,
        ShapeTransform,
        false,
        false);
    if (!AddedControlKey.IsValid() || Hierarchy->Find<FRigControlElement>(AddedControlKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add vehicle Control Rig float control '%s'"), *ControlName.ToString());
        return false;
    }

    Hierarchy->SetControlValue(AddedControlKey, ControlValue, ERigControlValueType::Initial, false, false);
    Hierarchy->SetControlValue(AddedControlKey, ControlValue, ERigControlValueType::Current, false, false);
    Hierarchy->SetControlShapeTransform(AddedControlKey, ShapeTransform, true, false);
    Hierarchy->SetControlShapeTransform(AddedControlKey, ShapeTransform, false, false);
    return true;
}

bool AddVehicleControlGetterNode(
    URigVMController* Controller,
    const FName ControlName,
    const FVector2D NodePosition,
    URigVMUnitNode*& OutNode,
    FString& OutFailureReason)
{
    OutNode = nullptr;
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("RigVM controller is unavailable for vehicle control getter authoring");
        return false;
    }

    OutNode = Controller->AddUnitNode(
        FRigUnit_GetControlFloat::StaticStruct(),
        FRigUnit::GetMethodName(),
        NodePosition,
        FString::Printf(TEXT("Get_%s"), *ControlName.ToString()),
        true,
        false);
    if (!IsValid(OutNode))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add GetControlFloat node for vehicle control '%s'"), *ControlName.ToString());
        return false;
    }

    const FString NodeName = OutNode->GetName();
    return SetRigVMPinDefault(
        Controller,
        FString::Printf(TEXT("%s.Control"), *NodeName),
        ControlName.ToString(),
        OutFailureReason);
}

bool AuthorControlRigVehicleWheelSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (RefSkeleton.GetNum() <= 0)
    {
        OutFailureReason = TEXT("Vehicle wheel solve requires a non-empty source skeleton");
        return false;
    }
    if (!FMath::IsFinite(WheelRadiusCm) || WheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle wheel radius must be finite and positive: %.6f"), WheelRadiusCm);
        return false;
    }
    if (!FMath::IsFinite(DriveDistanceCm) || FMath::Abs(DriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle drive distance must be finite and non-zero: %.6f"), DriveDistanceCm);
        return false;
    }
    if (!FMath::IsFinite(SteerDegrees) || FMath::Abs(SteerDegrees) > 75.0)
    {
        OutFailureReason = FString::Printf(TEXT("Vehicle steer degrees must be finite and within +/-75 degrees: %.6f"), SteerDegrees);
        return false;
    }

    FRigVMClient* RigVMClient = Cast<URigVMBlueprint>(ControlRigBlueprint)->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        OutFailureReason = TEXT("Control Rig RigVM client is unavailable");
        return false;
    }

    URigVMGraph* Model = RigVMClient->GetDefaultModel();
    if (!IsValid(Model))
    {
        Model = RigVMClient->AddModel(TEXT("RigGraph"), true);
    }
    if (!IsValid(Model))
    {
        OutFailureReason = TEXT("Control Rig default RigVM model is unavailable");
        return false;
    }

    URigVMController* Controller = RigVMClient->GetOrCreateController(Model);
    if (!IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig RigVM controller is unavailable");
        return false;
    }

    URigVMUnitNode* BeginNode = FindUnitNodeByScriptStruct(Model, FRigUnit_BeginExecution::StaticStruct());
    if (!IsValid(BeginNode))
    {
        BeginNode = Controller->AddUnitNode(FRigUnit_BeginExecution::StaticStruct(), FRigUnit::GetMethodName(), FVector2D::ZeroVector, FString(), true, false);
    }
    if (!IsValid(BeginNode))
    {
        OutFailureReason = TEXT("Failed to add Control Rig BeginExecution node");
        return false;
    }

    const FName DriveControlName(TEXT("DriveDistanceCm"));
    const FName SteerControlName(TEXT("SteerDegrees"));
    if (!AddControlRigVehicleFloatControl(
        ControlRigBlueprint,
        DriveControlName,
        TEXT("Drive Distance Cm"),
        static_cast<float>(DriveDistanceCm),
        FLinearColor(0.95f, 0.05f, 0.75f, 1.0f),
        FTransform(FRotator::ZeroRotator, FVector(-110.0, -120.0, 85.0), FVector(1.25, 1.25, 1.25)),
        OutFailureReason))
    {
        return false;
    }
    if (!AddControlRigVehicleFloatControl(
        ControlRigBlueprint,
        SteerControlName,
        TEXT("Steer Degrees"),
        static_cast<float>(SteerDegrees),
        FLinearColor(0.20f, 0.95f, 1.0f, 1.0f),
        FTransform(FRotator::ZeroRotator, FVector(110.0, -120.0, 85.0), FVector(1.25, 1.25, 1.25)),
        OutFailureReason))
    {
        return false;
    }

    URigVMUnitNode* DriveGetterNode = nullptr;
    if (!AddVehicleControlGetterNode(Controller, DriveControlName, FVector2D(260.0f, -160.0f), DriveGetterNode, OutFailureReason))
    {
        return false;
    }
    URigVMUnitNode* SteerGetterNode = nullptr;
    if (!AddVehicleControlGetterNode(Controller, SteerControlName, FVector2D(260.0f, 30.0f), SteerGetterNode, OutFailureReason))
    {
        return false;
    }

    URigVMUnitNode* WheelDriveNode = Controller->AddUnitNode(
        FRigUnit_CodexVehicleWheelDrive::StaticStruct(),
        FRigUnit::GetMethodName(),
        FVector2D(600.0f, -80.0f),
        TEXT("CodexVehicleWheelDrive"),
        true,
        false);
    if (!IsValid(WheelDriveNode))
    {
        OutFailureReason = TEXT("Failed to add Codex vehicle wheel drive RigVM node");
        return false;
    }

    const URigVMPin* BeginExecutePin = BeginNode->FindExecutePin();
    const URigVMPin* LastExecutePin = FindLastExecutePinInChain(BeginExecutePin);
    const URigVMPin* WheelDriveExecutePin = WheelDriveNode->FindExecutePin();
    if (!LastExecutePin || !WheelDriveExecutePin)
    {
        OutFailureReason = TEXT("Control Rig execute pins were unavailable for dynamic vehicle wheel drive graph");
        return false;
    }
    if (!Controller->AddLink(LastExecutePin->GetPinPath(), WheelDriveExecutePin->GetPinPath(), true, false))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to link dynamic vehicle wheel drive graph from %s to %s"), *LastExecutePin->GetPinPath(), *WheelDriveExecutePin->GetPinPath());
        return false;
    }

    const FString DriveGetterNodeName = DriveGetterNode->GetName();
    const FString SteerGetterNodeName = SteerGetterNode->GetName();
    const FString WheelDriveNodeName = WheelDriveNode->GetName();
    if (!Controller->AddLink(
        FString::Printf(TEXT("%s.FloatValue"), *DriveGetterNodeName),
        FString::Printf(TEXT("%s.DriveDistanceCm"), *WheelDriveNodeName),
        true,
        false))
    {
        OutFailureReason = TEXT("Failed to link DriveDistanceCm control to the vehicle wheel drive node");
        return false;
    }
    if (!Controller->AddLink(
        FString::Printf(TEXT("%s.FloatValue"), *SteerGetterNodeName),
        FString::Printf(TEXT("%s.SteerDegrees"), *WheelDriveNodeName),
        true,
        false))
    {
        OutFailureReason = TEXT("Failed to link SteerDegrees control to the vehicle wheel drive node");
        return false;
    }

    struct FVehicleWheelSolveTarget
    {
        FName Bone;
        bool bFrontAxle;
    };

    const FVehicleWheelSolveTarget WheelTargets[] = {
        {FName(TEXT("Wheel_FL")), true},
        {FName(TEXT("Wheel_FR")), true},
        {FName(TEXT("Wheel_RL")), false},
        {FName(TEXT("Wheel_RR")), false},
    };

    const double SpinDegrees = FMath::RadiansToDegrees(DriveDistanceCm / WheelRadiusCm);
    TArray<FString> WheelNames;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(WheelTargets); ++Index)
    {
        const FVehicleWheelSolveTarget& Target = WheelTargets[Index];
        FTransform ReferenceGlobalTransform = FTransform::Identity;
        if (!TryGetReferenceSkeletonComponentTransform(RefSkeleton, Target.Bone, ReferenceGlobalTransform))
        {
            OutFailureReason = FString::Printf(TEXT("Vehicle wheel solve target bone '%s' was not found in the source skeleton"), *Target.Bone.ToString());
            return false;
        }

        const FTransform ExpectedGlobalTransform = BuildVehicleWheelExpectedTransform(
            ReferenceGlobalTransform,
            Target.bFrontAxle,
            WheelRadiusCm,
            DriveDistanceCm,
            SteerDegrees);
        const FString PinPrefix = Index == 0
            ? TEXT("WheelFL")
            : (Index == 1
                ? TEXT("WheelFR")
                : (Index == 2 ? TEXT("WheelRL") : TEXT("WheelRR")));
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.%s.Name"), *WheelDriveNodeName, *PinPrefix), Target.Bone.ToString(), OutFailureReason))
        {
            return false;
        }
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.%s.Type"), *WheelDriveNodeName, *PinPrefix), TEXT("Bone"), OutFailureReason))
        {
            return false;
        }
        if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Reference%s"), *WheelDriveNodeName, *PinPrefix), ExportTransformText(ReferenceGlobalTransform), OutFailureReason))
        {
            return false;
        }

        WheelNames.Add(Target.Bone.ToString());
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index), Target.Bone.ToString());
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index), Target.bFrontAxle ? TEXT("front") : TEXT("rear"));
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform"), Index), ExportTransformText(ReferenceGlobalTransform));
        SetControlRigMetadataValue(ControlRigBlueprint, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index), ExportTransformText(ExpectedGlobalTransform));
    }

    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.WheelRadiusCm"), *WheelDriveNodeName), FString::Printf(TEXT("%.6f"), WheelRadiusCm), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.Weight"), *WheelDriveNodeName), TEXT("1.000000"), OutFailureReason))
    {
        return false;
    }
    if (!SetRigVMPinDefault(Controller, FString::Printf(TEXT("%s.bPropagateToChildren"), *WheelDriveNodeName), TEXT("True"), OutFailureReason))
    {
        return false;
    }

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSolveMode"), TEXT("vehicle_wheel_spin_steer"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelRadiusCm"), FString::Printf(TEXT("%.6f"), WheelRadiusCm));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveDistanceCm"), FString::Printf(TEXT("%.6f"), DriveDistanceCm));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerDegrees"), FString::Printf(TEXT("%.6f"), SteerDegrees));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSpinDegrees"), FString::Printf(TEXT("%.6f"), SpinDegrees));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleWheelCount"), FString::FromInt(WheelNames.Num()));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDynamicControls"), TEXT("true"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleDriveControlName"), DriveControlName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigVehicleSteerControlName"), SteerControlName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigTargetBone"), FString::Join(WheelNames, TEXT(";")));
    return true;
}

FName ChooseControlRigFixtureTargetBone(const FReferenceSkeleton& RefSkeleton, const FString& RequestedTargetBone)
{
    if (!RequestedTargetBone.IsEmpty())
    {
        const FName RequestedName(*RequestedTargetBone);
        return RefSkeleton.FindBoneIndex(RequestedName) != INDEX_NONE ? RequestedName : NAME_None;
    }

    static const FName PreferredHandLeft(TEXT("HandLeft"));
    if (RefSkeleton.FindBoneIndex(PreferredHandLeft) != INDEX_NONE)
    {
        return PreferredHandLeft;
    }

    if (RefSkeleton.GetNum() > 1)
    {
        return RefSkeleton.GetBoneName(RefSkeleton.GetNum() - 1);
    }

    return RefSkeleton.GetNum() == 1 ? RefSkeleton.GetBoneName(0) : NAME_None;
}

FString SanitizeControlRigElementNameToken(const FString& Value)
{
    FString Output = Value.ToLower();
    for (TCHAR& Character : Output)
    {
        if (!FChar::IsAlnum(Character))
        {
            Character = TEXT('_');
        }
    }
    return Output;
}

bool AuthorControlRigSourceFkControlFixture(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const FString& RequestedTargetBone,
    const FString& RequestedShapeName,
    const FTransform& ShapeTransform,
    const FString& SourceAssetPath,
    FString& OutFailureReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (RefSkeleton.GetNum() <= 0)
    {
        OutFailureReason = TEXT("Control Rig custom control fixture requires a non-empty source skeleton");
        return false;
    }

    URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy();
    URigHierarchyController* Controller = ControlRigBlueprint->GetHierarchyController();
    if (!IsValid(Hierarchy) || !IsValid(Controller))
    {
        OutFailureReason = TEXT("Control Rig hierarchy or hierarchy controller was unavailable");
        return false;
    }
    if (ShapeTransform.ContainsNaN() || !ShapeTransform.IsValid() || !IsPositiveFiniteScale3D(ShapeTransform.GetScale3D()))
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig control shape transform is invalid: %s"), *ExportTransformText(ShapeTransform));
        return false;
    }

    const FName TargetBone = ChooseControlRigFixtureTargetBone(RefSkeleton, RequestedTargetBone);
    if (TargetBone.IsNone())
    {
        OutFailureReason = RequestedTargetBone.IsEmpty()
            ? TEXT("Control Rig custom control fixture could not choose a target bone")
            : FString::Printf(TEXT("Control Rig custom control target bone '%s' was not found in the source skeleton"), *RequestedTargetBone);
        return false;
    }

    const FRigElementKey TargetBoneKey(TargetBone, ERigElementType::Bone);
    if (Hierarchy->Find<FRigBoneElement>(TargetBoneKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Control Rig hierarchy does not contain target bone '%s' after source import"), *TargetBone.ToString());
        return false;
    }

    const FString ControlNameToken = SanitizeControlRigElementNameToken(TargetBone.ToString());
    const FName ControlName(*FString::Printf(TEXT("codex_%s_control"), *ControlNameToken));
    const FRigElementKey ParentKey = Hierarchy->GetFirstParent(TargetBoneKey);
    const FName ShapeName(*RequestedShapeName);
    const FControlRigShapeDefinition* ShapeDefinition = nullptr;
    if (!ResolveControlRigShapeDefinitionStrict(ControlRigBlueprint, ShapeName, ShapeDefinition, OutFailureReason))
    {
        return false;
    }

    FRigControlSettings Settings;
    Settings.AnimationType = ERigControlAnimationType::AnimationControl;
    Settings.ControlType = ERigControlType::EulerTransform;
    Settings.DisplayName = FName(*FString::Printf(TEXT("Codex_%s_FK"), *TargetBone.ToString()));
    Settings.bShapeVisible = true;
    Settings.ShapeVisibility = ERigControlVisibility::BasedOnSelection;
    Settings.ShapeName = ShapeName;
    Settings.ShapeColor = FLinearColor(0.05f, 0.42f, 1.0f, 1.0f);

    const FRigElementKey ControlKey = Controller->AddControl(
        ControlName,
        ParentKey,
        Settings,
        FRigControlValue::Make(FEulerTransform(FTransform::Identity)),
        FTransform::Identity,
        ShapeTransform,
        false,
        false);
    if (!ControlKey.IsValid() || Hierarchy->Find<FRigControlElement>(ControlKey) == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to add Control Rig FK control for bone '%s'"), *TargetBone.ToString());
        return false;
    }

    Hierarchy->SetControlShapeTransform(ControlKey, ShapeTransform, true, false);
    Hierarchy->SetControlShapeTransform(ControlKey, ShapeTransform, false, false);

    FTransform OffsetTransform = FTransform::Identity;
    if (ParentKey.IsValid())
    {
        const FTransform BoneGlobalTransform = Hierarchy->GetGlobalTransform(TargetBoneKey, true);
        const FTransform ParentGlobalTransform = Hierarchy->GetGlobalTransform(ParentKey, true);
        OffsetTransform = BoneGlobalTransform.GetRelativeTransform(ParentGlobalTransform);
    }
    else
    {
        OffsetTransform = Hierarchy->GetLocalTransform(TargetBoneKey, true);
    }
    OffsetTransform.NormalizeRotation();
    Hierarchy->SetControlOffsetTransform(ControlKey, OffsetTransform, true, false, false, false);
    Hierarchy->SetControlOffsetTransform(ControlKey, OffsetTransform, false, false, false, false);

    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlFixture"), TEXT("source_fk_control"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlName"), ControlKey.Name.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlTargetBone"), TargetBone.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlType"), TEXT("EulerTransform"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeVisible"), TEXT("true"));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeName"), Settings.ShapeName.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeColor"), Settings.ShapeColor.ToString());
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlShapeTransform"), ExportTransformText(ShapeTransform));
    SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigControlSourceAsset"), SourceAssetPath);
    return true;
}

UControlRigBlueprint* AuthorControlRigBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
    bool bModular = false;
    Operation->TryGetBoolField(TEXT("modular"), bModular);
    bool bIncludeControls = false;
    Operation->TryGetBoolField(TEXT("include_controls"), bIncludeControls);
    FString RequestedControlTargetBone;
    Operation->TryGetStringField(TEXT("control_target_bone"), RequestedControlTargetBone);
    RequestedControlTargetBone.TrimStartAndEndInline();
    const bool bHasControlShapeOptions = Operation->HasField(TEXT("control_shape_name"))
        || Operation->HasField(TEXT("control_shape_translation"))
        || Operation->HasField(TEXT("control_shape_rotation"))
        || Operation->HasField(TEXT("control_shape_scale"));
    FString RequestedControlShapeName(TEXT("Default"));
    FVector ControlShapeTranslation = FVector::ZeroVector;
    FVector ControlShapeRotationEuler = FVector::ZeroVector;
    FVector ControlShapeScale = FVector::OneVector;
    if (bHasControlShapeOptions && !bIncludeControls)
    {
        OutFailureReason = TEXT("Control Rig control_shape_* fields require include_controls=true");
        return nullptr;
    }
    if (bIncludeControls)
    {
        Operation->TryGetStringField(TEXT("control_shape_name"), RequestedControlShapeName);
        RequestedControlShapeName.TrimStartAndEndInline();
        if (RequestedControlShapeName.IsEmpty())
        {
            OutFailureReason = TEXT("control_shape_name must not be empty when include_controls=true");
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_translation"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_translation"), ControlShapeTranslation, OutFailureReason))
        {
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_rotation"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_rotation"), ControlShapeRotationEuler, OutFailureReason))
        {
            return nullptr;
        }
        if (Operation->HasField(TEXT("control_shape_scale"))
            && !TryReadVector3Field(Operation, TEXT("control_shape_scale"), ControlShapeScale, OutFailureReason))
        {
            return nullptr;
        }
        if (!IsFiniteVector3(ControlShapeTranslation) || !IsFiniteVector3(ControlShapeRotationEuler) || !IsPositiveFiniteScale3D(ControlShapeScale))
        {
            OutFailureReason = FString::Printf(
                TEXT("Control Rig control shape transform components must be finite and scale must be positive. translation=%s rotation=%s scale=%s"),
                *ControlShapeTranslation.ToString(),
                *ControlShapeRotationEuler.ToString(),
                *ControlShapeScale.ToString());
            return nullptr;
        }
    }
    FString SolveMode;
    Operation->TryGetStringField(TEXT("solve_mode"), SolveMode);
    SolveMode.TrimStartAndEndInline();
    const bool bHasSolveMode = !SolveMode.IsEmpty();
    FVector TranslationOffset = FVector::ZeroVector;
    double VehicleWheelRadiusCm = 34.0;
    double VehicleDriveDistanceCm = 150.0;
    double VehicleSteerDegrees = 28.0;
    bool bPropagateToChildren = true;
    Operation->TryGetBoolField(TEXT("propagate_to_children"), bPropagateToChildren);
    FString RequestedTargetBone;
    Operation->TryGetStringField(TEXT("target_bone"), RequestedTargetBone);
    RequestedTargetBone.TrimStartAndEndInline();
    if (bHasSolveMode)
    {
        if (bModular)
        {
            OutFailureReason = TEXT("Authored solve fixtures are supported only for non-modular Control Rig Blueprints");
            return nullptr;
        }
        if (!SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase)
            && !SolveMode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported Control Rig solve_mode '%s'. Supported modes are root-translation, bone-translation, and vehicle-wheel-spin-steer."), *SolveMode);
            return nullptr;
        }
        if (SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase)
            || SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase))
        {
            if (!TryReadVector3Field(Operation, TEXT("translation_offset"), TranslationOffset, OutFailureReason))
            {
                return nullptr;
            }
            if (SolveMode.Equals(TEXT("bone-translation"), ESearchCase::IgnoreCase) && RequestedTargetBone.IsEmpty())
            {
                OutFailureReason = TEXT("target_bone is required for Control Rig solve_mode bone-translation");
                return nullptr;
            }
        }
        else
        {
            Operation->TryGetNumberField(TEXT("vehicle_wheel_radius"), VehicleWheelRadiusCm);
            Operation->TryGetNumberField(TEXT("vehicle_drive_distance"), VehicleDriveDistanceCm);
            Operation->TryGetNumberField(TEXT("vehicle_steer_degrees"), VehicleSteerDegrees);
            if (!FMath::IsFinite(VehicleWheelRadiusCm) || VehicleWheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_wheel_radius must be finite and positive: %.6f"), VehicleWheelRadiusCm);
                return nullptr;
            }
            if (!FMath::IsFinite(VehicleDriveDistanceCm) || FMath::Abs(VehicleDriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_drive_distance must be finite and non-zero: %.6f"), VehicleDriveDistanceCm);
                return nullptr;
            }
            if (!FMath::IsFinite(VehicleSteerDegrees) || FMath::Abs(VehicleSteerDegrees) > 75.0)
            {
                OutFailureReason = FString::Printf(TEXT("vehicle_steer_degrees must be finite and within +/-75 degrees: %.6f"), VehicleSteerDegrees);
                return nullptr;
            }
        }
    }
    if (bIncludeControls && bModular)
    {
        OutFailureReason = TEXT("Authored custom control fixtures are currently supported only for non-modular Control Rig Blueprints");
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UControlRigBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(ExistingObject);
    const bool bCreated = ControlRigBlueprint == nullptr;
    if (ControlRigBlueprint == nullptr)
    {
        UControlRigBlueprintFactory* ControlRigFactory = NewObject<UControlRigBlueprintFactory>();
        ControlRigFactory->ParentClass = bModular ? UModularRig::StaticClass() : UControlRig::StaticClass();
        ControlRigBlueprint = Cast<UControlRigBlueprint>(ControlRigFactory->FactoryCreateNew(
            UControlRigBlueprint::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(ControlRigBlueprint))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Control Rig Blueprint: %s"), *AssetPath);
        return nullptr;
    }
    if (!bHasSolveMode && (bCreated || bReplaceExisting))
    {
        ClearCodexControlRigSolveMetadata(ControlRigBlueprint);
    }
    if (!bIncludeControls && (bCreated || bReplaceExisting))
    {
        ClearCodexControlRigControlMetadata(ControlRigBlueprint);
    }

    FString SourceAssetPath;
    Operation->TryGetStringField(TEXT("source_asset"), SourceAssetPath);
    if (bHasSolveMode && SourceAssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("source_asset is required for authored Control Rig solve fixtures");
        return nullptr;
    }
    if (bIncludeControls && SourceAssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("source_asset is required for authored Control Rig custom control fixtures");
        return nullptr;
    }
    if (!SourceAssetPath.IsEmpty())
    {
        FAssetData SourceAssetData;
        UObject* SourceAsset = LoadAssetFromPath(AssetRegistry, SourceAssetPath, SourceAssetData);
        USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(SourceAsset);
        USkeleton* Skeleton = SkeletalMesh ? SkeletalMesh->GetSkeleton() : Cast<USkeleton>(SourceAsset);
        if (!IsValid(Skeleton))
        {
            OutFailureReason = FString::Printf(TEXT("Control Rig source must be a skeletal mesh or skeleton: %s"), *SourceAssetPath);
            return nullptr;
        }

        if (URigHierarchyController* Controller = ControlRigBlueprint->GetHierarchyController())
        {
            if (SkeletalMesh)
            {
                Controller->ImportBonesFromSkeletalMesh(SkeletalMesh, NAME_None, true, true, false, false);
                Controller->ImportCurvesFromSkeletalMesh(SkeletalMesh, NAME_None, false, false);
            }
            else
            {
                Controller->ImportBones(Skeleton, NAME_None, true, true, false, false);
                Controller->ImportCurves(Skeleton, NAME_None, false, false);
            }
        }
        else
        {
            OutFailureReason = TEXT("Control Rig hierarchy controller was unavailable");
            return nullptr;
        }

        ControlRigBlueprint->GetSourceHierarchyImport() = Skeleton;
        ControlRigBlueprint->GetSourceCurveImport() = Skeleton;
        if (SkeletalMesh)
        {
            ControlRigBlueprint->SetPreviewMesh(SkeletalMesh);
        }
        ControlRigBlueprint->PropagateHierarchyFromBPToInstances();

        if (bIncludeControls)
        {
            const FReferenceSkeleton& RefSkeleton = SkeletalMesh ? SkeletalMesh->GetRefSkeleton() : Skeleton->GetReferenceSkeleton();
            FTransform ControlShapeTransform(
                FRotator(ControlShapeRotationEuler.X, ControlShapeRotationEuler.Y, ControlShapeRotationEuler.Z),
                ControlShapeTranslation,
                ControlShapeScale);
            ControlShapeTransform.NormalizeRotation();
            if (!AuthorControlRigSourceFkControlFixture(
                ControlRigBlueprint,
                RefSkeleton,
                RequestedControlTargetBone,
                RequestedControlShapeName,
                ControlShapeTransform,
                SourceAssetPath,
                OutFailureReason))
            {
                return nullptr;
            }
        }

        if (bHasSolveMode)
        {
            const FReferenceSkeleton& RefSkeleton = SkeletalMesh ? SkeletalMesh->GetRefSkeleton() : Skeleton->GetReferenceSkeleton();
            if (RefSkeleton.GetNum() <= 0)
            {
                OutFailureReason = FString::Printf(TEXT("Control Rig source has an empty reference skeleton: %s"), *SourceAssetPath);
                return nullptr;
            }

            if (SolveMode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase)
                || SolveMode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase))
            {
                if (!AuthorControlRigVehicleWheelSolve(
                    ControlRigBlueprint,
                    RefSkeleton,
                    VehicleWheelRadiusCm,
                    VehicleDriveDistanceCm,
                    VehicleSteerDegrees,
                    OutFailureReason))
                {
                    return nullptr;
                }
            }
            else
            {
                FName TargetBone = NAME_None;
                if (SolveMode.Equals(TEXT("root-translation"), ESearchCase::IgnoreCase))
                {
                    TargetBone = RefSkeleton.GetBoneName(0);
                }
                else
                {
                    TargetBone = FName(*RequestedTargetBone);
                }

                FTransform ReferenceGlobalTransform = FTransform::Identity;
                if (!TryGetReferenceSkeletonComponentTransform(RefSkeleton, TargetBone, ReferenceGlobalTransform))
                {
                    OutFailureReason = FString::Printf(TEXT("Control Rig solve target bone '%s' was not found in source skeleton %s"), *TargetBone.ToString(), *SourceAssetPath);
                    return nullptr;
                }

                FTransform ExpectedGlobalTransform = ReferenceGlobalTransform;
                ExpectedGlobalTransform.SetLocation(ReferenceGlobalTransform.GetLocation() + TranslationOffset);
                if (!AuthorControlRigExpectedSetTransformSolve(
                    ControlRigBlueprint,
                    TargetBone,
                    TranslationOffset,
                    ExpectedGlobalTransform,
                    bPropagateToChildren,
                    OutFailureReason))
                {
                    return nullptr;
                }
            }
            SetControlRigMetadataValue(ControlRigBlueprint, TEXT("CodexControlRigSourceAsset"), SourceAssetPath);
        }
    }

    if (!bModular)
    {
        ControlRigBlueprint->RecompileVM();
    }
    FKismetEditorUtilities::CompileBlueprint(ControlRigBlueprint);
    ControlRigBlueprint->PostEditChange();
    ControlRigBlueprint->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(ControlRigBlueprint);
    }
    return ControlRigBlueprint;
}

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

template <typename AssetType>
AssetType* LoadOrCreateRelatedAudioAsset(const FString& AssetPath, FString& OutFailureReason)
{
    FString PackageName;
    FString AssetName;
    if (!ResolveAuthorAssetPath(AssetPath, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    FString ExistingPackageFile;
    const bool bPackageExists = FPackageName::DoesPackageExist(PackageName, &ExistingPackageFile);
    UPackage* Package = bPackageExists ? LoadPackage(nullptr, *PackageName, LOAD_None) : CreatePackage(*PackageName);
    if (Package == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create or load audio settings package: %s"), *PackageName);
        return nullptr;
    }
    Package->FullyLoad();

    UObject* ExistingObject = StaticFindObject(UObject::StaticClass(), Package, *AssetName);
    if (ExistingObject == nullptr)
    {
        ExistingObject = LoadObject<UObject>(Package, *AssetName);
    }
    if (ExistingObject != nullptr && !ExistingObject->IsA<AssetType>())
    {
        OutFailureReason = FString::Printf(
            TEXT("Audio settings object exists but is %s, not %s: %s.%s"),
            ExistingObject->GetClass() ? *ExistingObject->GetClass()->GetName() : TEXT("invalid"),
            *AssetType::StaticClass()->GetName(),
            *PackageName,
            *AssetName);
        return nullptr;
    }

    AssetType* Asset = Cast<AssetType>(ExistingObject);
    if (Asset == nullptr)
    {
        Asset = NewObject<AssetType>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
        FAssetRegistryModule::AssetCreated(Asset);
    }
    Asset->SetFlags(RF_Public | RF_Standalone);
    Asset->Modify();
    Asset->MarkPackageDirty();
    return Asset;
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

bool CreateFallbackLightmapUvLayout(FMeshDescription& MeshDescription, const int32 DestinationChannelIndex)
{
    if (DestinationChannelIndex < 0 || DestinationChannelIndex >= MAX_MESH_TEXTURE_COORDS_MD)
    {
        return false;
    }

    const int32 TriangleCount = MeshDescription.Triangles().Num();
    if (TriangleCount <= 0)
    {
        return false;
    }

    FStaticMeshAttributes Attributes(MeshDescription);
    TVertexInstanceAttributesRef<FVector2f> VertexInstanceUVs = Attributes.GetVertexInstanceUVs();
    if (DestinationChannelIndex >= VertexInstanceUVs.GetNumChannels())
    {
        VertexInstanceUVs.SetNumChannels(DestinationChannelIndex + 1);
    }

    const int32 GridSize = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<float>(TriangleCount))));
    const float CellSize = 1.0f / static_cast<float>(GridSize);
    const float Padding = FMath::Clamp(CellSize * 0.12f, 0.005f, 0.04f);

    int32 TriangleIndex = 0;
    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        if (VertexInstances.Num() < 3)
        {
            continue;
        }

        const int32 CellX = TriangleIndex % GridSize;
        const int32 CellY = TriangleIndex / GridSize;
        const float MinU = FMath::Clamp(CellX * CellSize + Padding, 0.0f, 1.0f);
        const float MinV = FMath::Clamp(CellY * CellSize + Padding, 0.0f, 1.0f);
        const float MaxU = FMath::Clamp((CellX + 1) * CellSize - Padding, 0.0f, 1.0f);
        const float MaxV = FMath::Clamp((CellY + 1) * CellSize - Padding, 0.0f, 1.0f);

        if (MaxU <= MinU || MaxV <= MinV)
        {
            return false;
        }

        VertexInstanceUVs.Set(VertexInstances[0], DestinationChannelIndex, FVector2f(MinU, MinV));
        VertexInstanceUVs.Set(VertexInstances[1], DestinationChannelIndex, FVector2f(MaxU, MinV));
        VertexInstanceUVs.Set(VertexInstances[2], DestinationChannelIndex, FVector2f(MinU, MaxV));
        ++TriangleIndex;
    }

    return TriangleIndex > 0;
}

USkeletalMesh* AuthorVehicleSkeletalMeshAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("create_vehicle_skeletal_mesh requires asset_path");
        return nullptr;
    }

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    double NumberValue = 0.0;
    float WheelRadius = 34.0f;
    if (Operation->TryGetNumberField(TEXT("wheel_radius"), NumberValue))
    {
        WheelRadius = static_cast<float>(NumberValue);
    }
    WheelRadius = FMath::Clamp(WheelRadius, 16.0f, 80.0f);

    float WheelWidth = 22.0f;
    if (Operation->TryGetNumberField(TEXT("wheel_width"), NumberValue))
    {
        WheelWidth = static_cast<float>(NumberValue);
    }
    WheelWidth = FMath::Clamp(WheelWidth, 8.0f, 60.0f);

    int32 WheelSides = 40;
    if (Operation->TryGetNumberField(TEXT("wheel_sides"), NumberValue))
    {
        WheelSides = FMath::RoundToInt(NumberValue);
    }
    WheelSides = FMath::Clamp(WheelSides, 16, 96);

    auto ResolveMaterial = [&AssetRegistry, &OutFailureReason](const FString& MaterialPath, UMaterialInterface* FallbackMaterial) -> UMaterialInterface*
    {
        if (MaterialPath.IsEmpty())
        {
            return FallbackMaterial;
        }

        FAssetData MaterialAssetData;
        UMaterialInterface* Material = Cast<UMaterialInterface>(LoadAssetFromPath(AssetRegistry, MaterialPath, MaterialAssetData));
        if (!IsValid(Material))
        {
            OutFailureReason = FString::Printf(TEXT("Material could not be loaded or is not a UMaterialInterface: %s"), *MaterialPath);
            return nullptr;
        }
        return Material;
    };

    FString PaintMaterialPath;
    Operation->TryGetStringField(TEXT("paint_material"), PaintMaterialPath);
    FString TireMaterialPath;
    Operation->TryGetStringField(TEXT("tire_material"), TireMaterialPath);
    FString HubMaterialPath;
    Operation->TryGetStringField(TEXT("hub_material"), HubMaterialPath);
    FString TrimMaterialPath;
    Operation->TryGetStringField(TEXT("trim_material"), TrimMaterialPath);

    UMaterialInterface* DefaultMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
    UMaterialInterface* PaintMaterial = ResolveMaterial(PaintMaterialPath, DefaultMaterial);
    if (!IsValid(PaintMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TireMaterial = ResolveMaterial(TireMaterialPath, DefaultMaterial);
    if (!IsValid(TireMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* HubMaterial = ResolveMaterial(HubMaterialPath, DefaultMaterial);
    if (!IsValid(HubMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TrimMaterial = ResolveMaterial(TrimMaterialPath, HubMaterial);
    if (!IsValid(TrimMaterial))
    {
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, USkeletalMesh::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(ExistingObject);
    const bool bCreated = SkeletalMesh == nullptr;
    if (SkeletalMesh == nullptr)
    {
        SkeletalMesh = NewObject<USkeletalMesh>(Package, FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
    }
    if (!IsValid(SkeletalMesh))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create skeletal mesh: %s"), *AssetPath);
        return nullptr;
    }

    const FName RootBoneName(TEXT("Root"));
    const FName BodyBoneName(TEXT("Body"));
    const FName WheelFLBoneName(TEXT("Wheel_FL"));
    const FName WheelFRBoneName(TEXT("Wheel_FR"));
    const FName WheelRLBoneName(TEXT("Wheel_RL"));
    const FName WheelRRBoneName(TEXT("Wheel_RR"));
    const FName TailpipeBoneName(TEXT("Tailpipe"));

    const FVector FrontAxle(118.0f, 0.0f, WheelRadius);
    const FVector RearAxle(-118.0f, 0.0f, WheelRadius);
    const float TrackHalf = 86.0f;
    const FVector WheelFL(FrontAxle.X, -TrackHalf, FrontAxle.Z);
    const FVector WheelFR(FrontAxle.X, TrackHalf, FrontAxle.Z);
    const FVector WheelRL(RearAxle.X, -TrackHalf, RearAxle.Z);
    const FVector WheelRR(RearAxle.X, TrackHalf, RearAxle.Z);
    const FVector TailpipeLocation(-178.0f, -48.0f, 45.0f);

    FReferenceSkeleton RefSkeleton;
    {
        FReferenceSkeletonModifier Modifier(RefSkeleton, nullptr);
        Modifier.Add(FMeshBoneInfo(RootBoneName, RootBoneName.ToString(), INDEX_NONE), FTransform::Identity);
        Modifier.Add(FMeshBoneInfo(BodyBoneName, BodyBoneName.ToString(), 0), FTransform::Identity);
        Modifier.Add(FMeshBoneInfo(WheelFLBoneName, WheelFLBoneName.ToString(), 1), FTransform(FQuat::Identity, WheelFL));
        Modifier.Add(FMeshBoneInfo(WheelFRBoneName, WheelFRBoneName.ToString(), 1), FTransform(FQuat::Identity, WheelFR));
        Modifier.Add(FMeshBoneInfo(WheelRLBoneName, WheelRLBoneName.ToString(), 1), FTransform(FQuat::Identity, WheelRL));
        Modifier.Add(FMeshBoneInfo(WheelRRBoneName, WheelRRBoneName.ToString(), 1), FTransform(FQuat::Identity, WheelRR));
        Modifier.Add(FMeshBoneInfo(TailpipeBoneName, TailpipeBoneName.ToString(), 1), FTransform(FQuat::Identity, TailpipeLocation));
    }

    SkeletalMesh->Modify();
    SkeletalMesh->ReleaseResources();
    SkeletalMesh->GetImportedModel()->LODModels.Reset();
    SkeletalMesh->SetNumSourceModels(0);
    SkeletalMesh->SetRefSkeleton(RefSkeleton);
    SkeletalMesh->CalculateInvRefMatrices();

    USkeleton* Skeleton = Cast<USkeleton>(StaticFindObject(UObject::StaticClass(), Package, *(AssetName + TEXT("_Skeleton"))));
    if (!IsValid(Skeleton))
    {
        Skeleton = NewObject<USkeleton>(Package, FName(*(AssetName + TEXT("_Skeleton"))), RF_Public | RF_Standalone | RF_Transactional);
        FAssetRegistryModule::AssetCreated(Skeleton);
    }
    Skeleton->Modify();
    SkeletalMesh->SetSkeleton(Skeleton);

    FSkeletalMeshLODInfo& LODInfo = SkeletalMesh->AddLODInfo();
    SkeletalMesh->GetImportedModel()->LODModels.Add(new FSkeletalMeshLODModel);
    LODInfo.BuildSettings.bRecomputeNormals = false;
    LODInfo.BuildSettings.bRecomputeTangents = false;
    LODInfo.BuildSettings.bUseMikkTSpace = true;
    LODInfo.BuildSettings.bComputeWeightedNormals = true;
    LODInfo.BuildSettings.bUseHighPrecisionTangentBasis = true;
    LODInfo.BuildSettings.bUseHighPrecisionSkinWeights = false;
    LODInfo.BuildSettings.bUseFullPrecisionUVs = true;
    LODInfo.BuildSettings.bRemoveDegenerates = true;
    LODInfo.BuildSettings.BoneInfluenceLimit = 1;
    LODInfo.ReductionSettings.NumOfTrianglesPercentage = 1.0f;
    LODInfo.ReductionSettings.NumOfVertPercentage = 1.0f;
    LODInfo.ReductionSettings.MaxNumOfTriangles = MAX_int32;
    LODInfo.ReductionSettings.MaxNumOfVerts = MAX_int32;
    LODInfo.ReductionSettings.BaseLOD = 0;
    LODInfo.bAllowCPUAccess = true;

    FMeshDescription* MeshDescription = SkeletalMesh->CreateMeshDescription(0);
    if (MeshDescription == nullptr)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create skeletal mesh description: %s"), *AssetPath);
        return nullptr;
    }

    FSkeletalMeshAttributes Attributes(*MeshDescription);
    Attributes.Register();
    TVertexAttributesRef<FVector3f> VertexPositions = Attributes.GetVertexPositions();
    TVertexInstanceAttributesRef<FVector2f> VertexInstanceUVs = Attributes.GetVertexInstanceUVs();
    TVertexInstanceAttributesRef<FVector4f> VertexInstanceColors = Attributes.GetVertexInstanceColors();
    TPolygonGroupAttributesRef<FName> PolygonGroupMaterialSlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
    FSkinWeightsVertexAttributesRef SkinWeights = Attributes.GetVertexSkinWeights();
    VertexInstanceUVs.SetNumChannels(2);

    Attributes.ReserveNewBones(RefSkeleton.GetRawBoneNum());
    FSkeletalMeshAttributes::FBoneNameAttributesRef BoneNames = Attributes.GetBoneNames();
    FSkeletalMeshAttributes::FBoneParentIndexAttributesRef BoneParents = Attributes.GetBoneParentIndices();
    FSkeletalMeshAttributes::FBonePoseAttributesRef BonePoses = Attributes.GetBonePoses();
    for (int32 BoneIndex = 0; BoneIndex < RefSkeleton.GetRawBoneNum(); ++BoneIndex)
    {
        const FBoneID BoneID = Attributes.CreateBone();
        BoneNames.Set(BoneID, RefSkeleton.GetBoneName(BoneIndex));
        BoneParents.Set(BoneID, RefSkeleton.GetRawParentIndex(BoneIndex));
        BonePoses.Set(BoneID, RefSkeleton.GetRefBonePose()[BoneIndex]);
    }

    const FName PaintSlotName(TEXT("VehicleAnimatedSubsurfacePaint"));
    const FName TireSlotName(TEXT("VehicleTireRubber"));
    const FName HubSlotName(TEXT("VehicleWheelMetal"));
    const FName TrimSlotName(TEXT("VehicleGlassAndTrim"));
    const FPolygonGroupID PaintGroup = MeshDescription->CreatePolygonGroup();
    const FPolygonGroupID TireGroup = MeshDescription->CreatePolygonGroup();
    const FPolygonGroupID HubGroup = MeshDescription->CreatePolygonGroup();
    const FPolygonGroupID TrimGroup = MeshDescription->CreatePolygonGroup();
    PolygonGroupMaterialSlotNames[PaintGroup] = PaintSlotName;
    PolygonGroupMaterialSlotNames[TireGroup] = TireSlotName;
    PolygonGroupMaterialSlotNames[HubGroup] = HubSlotName;
    PolygonGroupMaterialSlotNames[TrimGroup] = TrimSlotName;

    auto MakeBinding = [](const int32 BoneIndex) -> UE::AnimationCore::FBoneWeights
    {
        return UE::AnimationCore::FBoneWeights::Create({ UE::AnimationCore::FBoneWeight(BoneIndex, 1.0f) });
    };
    const UE::AnimationCore::FBoneWeights BodyBinding = MakeBinding(1);
    const UE::AnimationCore::FBoneWeights WheelFLBinding = MakeBinding(2);
    const UE::AnimationCore::FBoneWeights WheelFRBinding = MakeBinding(3);
    const UE::AnimationCore::FBoneWeights WheelRLBinding = MakeBinding(4);
    const UE::AnimationCore::FBoneWeights WheelRRBinding = MakeBinding(5);

    auto AddVertex = [&](const FVector3f& Position, const UE::AnimationCore::FBoneWeights& Binding) -> FVertexID
    {
        const FVertexID VertexID = MeshDescription->CreateVertex();
        VertexPositions[VertexID] = Position;
        SkinWeights.Set(VertexID, Binding);
        return VertexID;
    };

    auto AddTriangle = [&](
        const FPolygonGroupID Group,
        const FVertexID A,
        const FVertexID B,
        const FVertexID C,
        const FLinearColor& Color)
    {
        FVertexInstanceID VertexInstanceIDs[3];
        VertexInstanceIDs[0] = MeshDescription->CreateVertexInstance(A);
        VertexInstanceIDs[1] = MeshDescription->CreateVertexInstance(B);
        VertexInstanceIDs[2] = MeshDescription->CreateVertexInstance(C);
        const FVector2f TriangleUvs[3] = { FVector2f(0.0f, 0.0f), FVector2f(1.0f, 0.0f), FVector2f(0.0f, 1.0f) };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            VertexInstanceUVs.Set(VertexInstanceIDs[Index], 0, TriangleUvs[Index]);
            VertexInstanceUVs.Set(VertexInstanceIDs[Index], 1, TriangleUvs[Index]);
            VertexInstanceColors[VertexInstanceIDs[Index]] = FVector4f(Color);
        }
        MeshDescription->CreateTriangle(Group, MakeConstArrayView(VertexInstanceIDs, 3));
    };

    auto AddBox = [&](
        const FVector3f& Center,
        const FVector3f& Extent,
        const FPolygonGroupID Group,
        const UE::AnimationCore::FBoneWeights& Binding,
        const FLinearColor& Color)
    {
        const FVector3f C = Center;
        const FVector3f E = Extent;
        TArray<FVertexID> V;
        V.Reserve(8);
        V.Add(AddVertex(C + FVector3f(-E.X, -E.Y, -E.Z), Binding));
        V.Add(AddVertex(C + FVector3f( E.X, -E.Y, -E.Z), Binding));
        V.Add(AddVertex(C + FVector3f( E.X,  E.Y, -E.Z), Binding));
        V.Add(AddVertex(C + FVector3f(-E.X,  E.Y, -E.Z), Binding));
        V.Add(AddVertex(C + FVector3f(-E.X, -E.Y,  E.Z), Binding));
        V.Add(AddVertex(C + FVector3f( E.X, -E.Y,  E.Z), Binding));
        V.Add(AddVertex(C + FVector3f( E.X,  E.Y,  E.Z), Binding));
        V.Add(AddVertex(C + FVector3f(-E.X,  E.Y,  E.Z), Binding));

        AddTriangle(Group, V[0], V[2], V[1], Color);
        AddTriangle(Group, V[0], V[3], V[2], Color);
        AddTriangle(Group, V[4], V[5], V[6], Color);
        AddTriangle(Group, V[4], V[6], V[7], Color);
        AddTriangle(Group, V[1], V[2], V[6], Color);
        AddTriangle(Group, V[1], V[6], V[5], Color);
        AddTriangle(Group, V[0], V[4], V[7], Color);
        AddTriangle(Group, V[0], V[7], V[3], Color);
        AddTriangle(Group, V[2], V[3], V[7], Color);
        AddTriangle(Group, V[2], V[7], V[6], Color);
        AddTriangle(Group, V[0], V[1], V[5], Color);
        AddTriangle(Group, V[0], V[5], V[4], Color);
    };

    auto AddWheel = [&](
        const FVector& Center,
        const UE::AnimationCore::FBoneWeights& Binding,
        const FLinearColor& TireColor,
        const FLinearColor& HubColor)
    {
        TArray<FVertexID> LeftRing;
        TArray<FVertexID> RightRing;
        LeftRing.Reserve(WheelSides);
        RightRing.Reserve(WheelSides);
        for (int32 Side = 0; Side < WheelSides; ++Side)
        {
            const float Angle = (static_cast<float>(Side) / static_cast<float>(WheelSides)) * UE_TWO_PI;
            const float X = FMath::Cos(Angle) * WheelRadius;
            const float Z = FMath::Sin(Angle) * WheelRadius;
            LeftRing.Add(AddVertex(FVector3f(Center + FVector(X, -WheelWidth * 0.5f, Z)), Binding));
            RightRing.Add(AddVertex(FVector3f(Center + FVector(X, WheelWidth * 0.5f, Z)), Binding));
        }

        const FVertexID LeftCenter = AddVertex(FVector3f(Center + FVector(0.0f, -WheelWidth * 0.54f, 0.0f)), Binding);
        const FVertexID RightCenter = AddVertex(FVector3f(Center + FVector(0.0f, WheelWidth * 0.54f, 0.0f)), Binding);
        for (int32 Side = 0; Side < WheelSides; ++Side)
        {
            const int32 NextSide = (Side + 1) % WheelSides;
            AddTriangle(TireGroup, LeftRing[Side], RightRing[NextSide], RightRing[Side], TireColor);
            AddTriangle(TireGroup, LeftRing[Side], LeftRing[NextSide], RightRing[NextSide], TireColor);
            AddTriangle(HubGroup, LeftCenter, LeftRing[Side], LeftRing[NextSide], HubColor);
            AddTriangle(HubGroup, RightCenter, RightRing[NextSide], RightRing[Side], HubColor);
        }
    };

    MeshDescription->ReserveNewVertices(256 + WheelSides * 10);
    MeshDescription->ReserveNewTriangles(360 + WheelSides * 16);
    MeshDescription->ReserveNewVertexInstances((360 + WheelSides * 16) * 3);

    AddBox(FVector3f(6.0f, 0.0f, 45.0f), FVector3f(184.0f, 70.0f, 12.0f), TrimGroup, BodyBinding, FLinearColor(0.035f, 0.034f, 0.048f, 1.0f));
    AddBox(FVector3f(0.0f, 0.0f, 72.0f), FVector3f(172.0f, 64.0f, 34.0f), PaintGroup, BodyBinding, FLinearColor(0.28f, 0.00f, 0.42f, 1.0f));
    AddBox(FVector3f(112.0f, 0.0f, 103.0f), FVector3f(56.0f, 58.0f, 8.0f), PaintGroup, BodyBinding, FLinearColor(0.34f, 0.00f, 0.52f, 1.0f));
    AddBox(FVector3f(-112.0f, 0.0f, 104.0f), FVector3f(52.0f, 58.0f, 7.0f), PaintGroup, BodyBinding, FLinearColor(0.30f, 0.00f, 0.48f, 1.0f));
    AddBox(FVector3f(18.0f, 0.0f, 111.0f), FVector3f(82.0f, 50.0f, 34.0f), PaintGroup, BodyBinding, FLinearColor(0.36f, 0.02f, 0.54f, 1.0f));
    AddBox(FVector3f(92.0f, 0.0f, 126.0f), FVector3f(34.0f, 52.0f, 11.0f), TrimGroup, BodyBinding, FLinearColor(0.12f, 0.17f, 0.24f, 1.0f));
    AddBox(FVector3f(-46.0f, 0.0f, 128.0f), FVector3f(44.0f, 52.0f, 11.0f), TrimGroup, BodyBinding, FLinearColor(0.09f, 0.13f, 0.20f, 1.0f));
    AddBox(FVector3f(118.0f, -74.0f, 74.0f), FVector3f(50.0f, 9.0f, 20.0f), PaintGroup, BodyBinding, FLinearColor(0.32f, 0.00f, 0.50f, 1.0f));
    AddBox(FVector3f(118.0f, 74.0f, 74.0f), FVector3f(50.0f, 9.0f, 20.0f), PaintGroup, BodyBinding, FLinearColor(0.32f, 0.00f, 0.50f, 1.0f));
    AddBox(FVector3f(-118.0f, -74.0f, 74.0f), FVector3f(50.0f, 9.0f, 20.0f), PaintGroup, BodyBinding, FLinearColor(0.30f, 0.00f, 0.46f, 1.0f));
    AddBox(FVector3f(-118.0f, 74.0f, 74.0f), FVector3f(50.0f, 9.0f, 20.0f), PaintGroup, BodyBinding, FLinearColor(0.30f, 0.00f, 0.46f, 1.0f));
    AddBox(FVector3f(176.0f, -34.0f, 72.0f), FVector3f(4.0f, 20.0f, 9.0f), HubGroup, BodyBinding, FLinearColor(0.86f, 0.83f, 0.96f, 1.0f));
    AddBox(FVector3f(176.0f, 34.0f, 72.0f), FVector3f(4.0f, 20.0f, 9.0f), HubGroup, BodyBinding, FLinearColor(0.86f, 0.83f, 0.96f, 1.0f));
    AddBox(FVector3f(-176.0f, -34.0f, 72.0f), FVector3f(4.0f, 18.0f, 9.0f), TrimGroup, BodyBinding, FLinearColor(0.55f, 0.02f, 0.16f, 1.0f));
    AddBox(FVector3f(-176.0f, 34.0f, 72.0f), FVector3f(4.0f, 18.0f, 9.0f), TrimGroup, BodyBinding, FLinearColor(0.55f, 0.02f, 0.16f, 1.0f));
    AddBox(FVector3f(0.0f, -66.0f, 92.0f), FVector3f(124.0f, 4.0f, 8.0f), TrimGroup, BodyBinding, FLinearColor(0.06f, 0.08f, 0.12f, 1.0f));
    AddBox(FVector3f(0.0f, 66.0f, 92.0f), FVector3f(124.0f, 4.0f, 8.0f), TrimGroup, BodyBinding, FLinearColor(0.06f, 0.08f, 0.12f, 1.0f));
    AddBox(FVector3f(-168.0f, -48.0f, 45.0f), FVector3f(16.0f, 8.0f, 7.0f), TrimGroup, BodyBinding, FLinearColor(0.85f, 0.82f, 0.88f, 1.0f));
    AddBox(FVector3f(-176.0f, -48.0f, 45.0f), FVector3f(6.0f, 13.0f, 11.0f), HubGroup, BodyBinding, FLinearColor(0.70f, 0.68f, 0.76f, 1.0f));
    AddBox(FVector3f(-146.0f, 0.0f, 120.0f), FVector3f(18.0f, 69.0f, 8.0f), PaintGroup, BodyBinding, FLinearColor(0.31f, 0.00f, 0.50f, 1.0f));
    AddBox(FVector3f(-166.0f, 0.0f, 132.0f), FVector3f(12.0f, 74.0f, 6.0f), TrimGroup, BodyBinding, FLinearColor(0.10f, 0.10f, 0.14f, 1.0f));

    AddWheel(WheelFL, WheelFLBinding, FLinearColor(0.02f, 0.02f, 0.025f, 1.0f), FLinearColor(0.72f, 0.70f, 0.78f, 1.0f));
    AddWheel(WheelFR, WheelFRBinding, FLinearColor(0.02f, 0.02f, 0.025f, 1.0f), FLinearColor(0.72f, 0.70f, 0.78f, 1.0f));
    AddWheel(WheelRL, WheelRLBinding, FLinearColor(0.02f, 0.02f, 0.025f, 1.0f), FLinearColor(0.72f, 0.70f, 0.78f, 1.0f));
    AddWheel(WheelRR, WheelRRBinding, FLinearColor(0.02f, 0.02f, 0.025f, 1.0f), FLinearColor(0.72f, 0.70f, 0.78f, 1.0f));

    if (!CreateFallbackLightmapUvLayout(*MeshDescription, 0) || !CreateFallbackLightmapUvLayout(*MeshDescription, 1))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to write generated skeletal mesh UV atlas for %s"), *AssetPath);
        return nullptr;
    }

    FStaticMeshOperations::ComputeTriangleTangentsAndNormals(*MeshDescription, 0.0f, *AssetName);
    FStaticMeshOperations::ComputeTangentsAndNormals(*MeshDescription, EComputeNTBsFlags::Normals | EComputeNTBsFlags::Tangents);
    FStaticMeshOperations::DetermineEdgeHardnessesFromVertexInstanceNormals(*MeshDescription);

    auto MakeSkeletalMaterial = [](UMaterialInterface* Material, const FName SlotName) -> FSkeletalMaterial
    {
        FSkeletalMaterial SkeletalMaterial(Material, SlotName, SlotName);
        SkeletalMaterial.UVChannelData = FMeshUVChannelInfo(1.0f);
        return SkeletalMaterial;
    };

    TArray<FSkeletalMaterial> Materials;
    Materials.Add(MakeSkeletalMaterial(PaintMaterial, PaintSlotName));
    Materials.Add(MakeSkeletalMaterial(TireMaterial, TireSlotName));
    Materials.Add(MakeSkeletalMaterial(HubMaterial, HubSlotName));
    Materials.Add(MakeSkeletalMaterial(TrimMaterial, TrimSlotName));
    SkeletalMesh->SetMaterials(Materials);
    LODInfo.LODMaterialMap.Empty();

    if (!SkeletalMesh->CommitMeshDescription(0))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to commit skeletal mesh description: %s"), *AssetPath);
        return nullptr;
    }

    SkeletalMesh->SetHasVertexColors(true);
#if WITH_EDITORONLY_DATA
    SkeletalMesh->SetVertexColorGuid(FGuid::NewGuid());
#endif
    SkeletalMesh->GetMeshOnlySocketList().Reset();
    USkeletalMeshSocket* TailpipeSocket = NewObject<USkeletalMeshSocket>(SkeletalMesh, TEXT("TailpipeSocket"));
    TailpipeSocket->SocketName = TEXT("TailpipeSocket");
    TailpipeSocket->BoneName = BodyBoneName;
    TailpipeSocket->RelativeLocation = TailpipeLocation;
    TailpipeSocket->RelativeRotation = FRotator(0.0f, 180.0f, 0.0f);
    SkeletalMesh->GetMeshOnlySocketList().Add(TailpipeSocket);

    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexAuthoringSource"), TEXT("ue_native_from_scratch_mesh_description"));
    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexVehicleWheelBones"), TEXT("Wheel_FL;Wheel_FR;Wheel_RL;Wheel_RR"));
    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexVehicleFrontWheelBones"), TEXT("Wheel_FL;Wheel_FR"));
    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexVehicleRearWheelBones"), TEXT("Wheel_RL;Wheel_RR"));
    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexVehicleWheelRadiusCm"), *FString::SanitizeFloat(WheelRadius));
    Package->GetMetaData().SetValue(SkeletalMesh, TEXT("CodexVehicleTailpipeSocket"), TEXT("TailpipeSocket"));

    Skeleton->MergeAllBonesToBoneTree(SkeletalMesh, false);
    Skeleton->SetPreviewMesh(SkeletalMesh);
    Skeleton->MarkPackageDirty();

    SkeletalMesh->Build();
    FAssetCompilingManager::Get().FinishAllCompilation();
    SkeletalMesh->PostEditChange();
    SkeletalMesh->InitResources();
    SkeletalMesh->MarkPackageDirty();
    Package->SetDirtyFlag(true);

    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(SkeletalMesh);
    }
    return SkeletalMesh;
}

UStaticMesh* AuthorStaticMeshAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("create_static_mesh requires asset_path");
        return nullptr;
    }

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    double NumberValue = 0.0;
    int32 SideCount = 48;
    if (Operation->TryGetNumberField(TEXT("sides"), NumberValue))
    {
        SideCount = FMath::RoundToInt(NumberValue);
    }
    SideCount = FMath::Clamp(SideCount, 8, 128);

    float Radius = 90.0f;
    if (Operation->TryGetNumberField(TEXT("radius"), NumberValue))
    {
        Radius = static_cast<float>(NumberValue);
    }
    Radius = FMath::Clamp(Radius, 10.0f, 1000.0f);

    float Height = 140.0f;
    if (Operation->TryGetNumberField(TEXT("height"), NumberValue))
    {
        Height = static_cast<float>(NumberValue);
    }
    Height = FMath::Clamp(Height, 20.0f, 2000.0f);

    FString MeshProfile = TEXT("faceted-column");
    Operation->TryGetStringField(TEXT("profile"), MeshProfile);
    MeshProfile.TrimStartAndEndInline();
    if (MeshProfile.IsEmpty())
    {
        MeshProfile = TEXT("faceted-column");
    }
    const bool bVfxFlameShardProfile = MeshProfile.Equals(TEXT("vfx-flame-shard"), ESearchCase::IgnoreCase);
    const bool bVfxSparkStreakProfile = MeshProfile.Equals(TEXT("vfx-spark-streak"), ESearchCase::IgnoreCase);
    if (!MeshProfile.Equals(TEXT("faceted-column"), ESearchCase::IgnoreCase) && !bVfxFlameShardProfile && !bVfxSparkStreakProfile)
    {
        OutFailureReason = FString::Printf(TEXT("Unsupported static mesh profile: %s"), *MeshProfile);
        return nullptr;
    }

    auto ResolveMaterial = [&AssetRegistry, &OutFailureReason](const FString& MaterialPath, UMaterialInterface* FallbackMaterial) -> UMaterialInterface*
    {
        if (MaterialPath.IsEmpty())
        {
            return FallbackMaterial;
        }

        FAssetData MaterialAssetData;
        UMaterialInterface* Material = Cast<UMaterialInterface>(LoadAssetFromPath(AssetRegistry, MaterialPath, MaterialAssetData));
        if (!IsValid(Material))
        {
            OutFailureReason = FString::Printf(TEXT("Material could not be loaded or is not a UMaterialInterface: %s"), *MaterialPath);
            return nullptr;
        }
        return Material;
    };

    FString PrimaryMaterialPath;
    Operation->TryGetStringField(TEXT("material"), PrimaryMaterialPath);
    FString AccentMaterialPath;
    Operation->TryGetStringField(TEXT("accent_material"), AccentMaterialPath);

    UMaterialInterface* DefaultMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
    UMaterialInterface* PrimaryMaterial = ResolveMaterial(PrimaryMaterialPath, DefaultMaterial);
    if (!IsValid(PrimaryMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* AccentMaterial = ResolveMaterial(AccentMaterialPath, PrimaryMaterial);
    if (!IsValid(AccentMaterial))
    {
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UStaticMesh::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UStaticMesh* StaticMesh = Cast<UStaticMesh>(ExistingObject);
    const bool bCreated = StaticMesh == nullptr;
    if (StaticMesh == nullptr)
    {
        StaticMesh = NewObject<UStaticMesh>(Package, FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
    }
    if (!IsValid(StaticMesh))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create static mesh: %s"), *AssetPath);
        return nullptr;
    }

    StaticMesh->Modify();

    FMeshDescription MeshDescription;
    FStaticMeshAttributes Attributes(MeshDescription);
    Attributes.Register();
    TVertexAttributesRef<FVector3f> VertexPositions = Attributes.GetVertexPositions();
    TVertexInstanceAttributesRef<FVector2f> VertexInstanceUVs = Attributes.GetVertexInstanceUVs();
    TVertexInstanceAttributesRef<FVector4f> VertexInstanceColors = Attributes.GetVertexInstanceColors();
    TPolygonGroupAttributesRef<FName> PolygonGroupMaterialSlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
    VertexInstanceUVs.SetNumChannels(2);

    const FName PrimarySlotName(TEXT("CodexProceduralPrimary"));
    const FName AccentSlotName(TEXT("CodexProceduralAccent"));
    const FPolygonGroupID PrimaryGroup = MeshDescription.CreatePolygonGroup();
    const FPolygonGroupID AccentGroup = MeshDescription.CreatePolygonGroup();
    PolygonGroupMaterialSlotNames[PrimaryGroup] = PrimarySlotName;
    PolygonGroupMaterialSlotNames[AccentGroup] = AccentSlotName;

    struct FRingSpec
    {
        float Z = 0.0f;
        float RadiusScale = 1.0f;
        float RadiusXScale = 1.0f;
        float RadiusYScale = 1.0f;
        float OffsetX = 0.0f;
        float OffsetY = 0.0f;
        float TwistRadians = 0.0f;
        bool bAccentBand = false;
    };

    TArray<FRingSpec> Rings;
    if (bVfxFlameShardProfile)
    {
        Rings =
        {
            { -Height * 0.50f, 0.10f, 0.55f, 0.32f, -Radius * 0.04f, -Radius * 0.05f, 0.00f, true },
            { -Height * 0.38f, 0.62f, 1.10f, 0.62f,  Radius * 0.18f, -Radius * 0.18f, 0.38f, true },
            { -Height * 0.20f, 1.00f, 0.88f, 1.20f, -Radius * 0.24f,  Radius * 0.08f, 0.92f, false },
            {  Height * 0.02f, 0.82f, 1.24f, 0.78f,  Radius * 0.30f,  Radius * 0.20f, 1.42f, false },
            {  Height * 0.22f, 0.52f, 0.72f, 1.05f, -Radius * 0.10f, -Radius * 0.24f, 2.04f, false },
            {  Height * 0.39f, 0.28f, 0.82f, 0.46f,  Radius * 0.10f,  Radius * 0.12f, 2.58f, true },
            {  Height * 0.50f, 0.04f, 0.40f, 0.30f,  Radius * 0.02f,  Radius * 0.05f, 3.08f, true }
        };
    }
    else if (bVfxSparkStreakProfile)
    {
        Rings =
        {
            { -Height * 0.50f, 0.04f, 0.70f, 0.35f, 0.0f, 0.0f, 0.00f, true },
            { -Height * 0.42f, 0.46f, 1.00f, 0.32f, 0.0f, 0.0f, 0.48f, true },
            { -Height * 0.04f, 0.34f, 0.64f, 0.44f, Radius * 0.06f, -Radius * 0.08f, 0.96f, false },
            {  Height * 0.36f, 0.24f, 0.48f, 0.28f, -Radius * 0.04f, Radius * 0.04f, 1.32f, false },
            {  Height * 0.50f, 0.03f, 0.58f, 0.26f, 0.0f, 0.0f, 1.80f, true }
        };
    }
    else
    {
        Rings =
        {
            { -Height * 0.50f, 0.68f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, true },
            { -Height * 0.44f, 0.92f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, true },
            { -Height * 0.30f, 1.00f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, false },
            {  Height * 0.18f, 1.00f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, false },
            {  Height * 0.32f, 0.82f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, true },
            {  Height * 0.44f, 0.72f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, true },
            {  Height * 0.50f, 0.58f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, false }
        };
    }

    TArray<TArray<FVertexID>> RingVertices;
    RingVertices.SetNum(Rings.Num());
    MeshDescription.ReserveNewVertices(Rings.Num() * SideCount + 2);
    MeshDescription.ReserveNewVertexInstances((Rings.Num() - 1) * SideCount * 6 + SideCount * 6);
    MeshDescription.ReserveNewTriangles((Rings.Num() - 1) * SideCount * 2 + SideCount * 2);

    for (int32 RingIndex = 0; RingIndex < Rings.Num(); ++RingIndex)
    {
        RingVertices[RingIndex].Reserve(SideCount);
        const float RingRadius = Radius * Rings[RingIndex].RadiusScale;
        for (int32 SideIndex = 0; SideIndex < SideCount; ++SideIndex)
        {
            const float Angle = (static_cast<float>(SideIndex) / static_cast<float>(SideCount)) * UE_TWO_PI + Rings[RingIndex].TwistRadians;
            const FVertexID VertexID = MeshDescription.CreateVertex();
            VertexPositions[VertexID] = FVector3f(
                Rings[RingIndex].OffsetX + FMath::Cos(Angle) * RingRadius * Rings[RingIndex].RadiusXScale,
                Rings[RingIndex].OffsetY + FMath::Sin(Angle) * RingRadius * Rings[RingIndex].RadiusYScale,
                Rings[RingIndex].Z);
            RingVertices[RingIndex].Add(VertexID);
        }
    }

    const FVertexID BottomCenter = MeshDescription.CreateVertex();
    VertexPositions[BottomCenter] = FVector3f(Rings[0].OffsetX, Rings[0].OffsetY, Rings[0].Z);
    const FVertexID TopCenter = MeshDescription.CreateVertex();
    VertexPositions[TopCenter] = FVector3f(Rings.Last().OffsetX, Rings.Last().OffsetY, Rings.Last().Z);

    auto MakeTriangle = [&MeshDescription, &VertexInstanceUVs, &VertexInstanceColors](
        const FPolygonGroupID Group,
        const FVertexID A,
        const FVertexID B,
        const FVertexID C)
    {
        FVertexInstanceID VertexInstanceIDs[3];
        VertexInstanceIDs[0] = MeshDescription.CreateVertexInstance(A);
        VertexInstanceIDs[1] = MeshDescription.CreateVertexInstance(B);
        VertexInstanceIDs[2] = MeshDescription.CreateVertexInstance(C);

        for (const FVertexInstanceID VertexInstanceID : VertexInstanceIDs)
        {
            VertexInstanceColors[VertexInstanceID] = FVector4f(FLinearColor::White);
            VertexInstanceUVs.Set(VertexInstanceID, 0, FVector2f::ZeroVector);
            VertexInstanceUVs.Set(VertexInstanceID, 1, FVector2f::ZeroVector);
        }

        MeshDescription.CreateTriangle(Group, MakeConstArrayView(VertexInstanceIDs, 3));
    };

    for (int32 RingIndex = 0; RingIndex < Rings.Num() - 1; ++RingIndex)
    {
        const FPolygonGroupID Group = (Rings[RingIndex].bAccentBand || Rings[RingIndex + 1].bAccentBand) ? AccentGroup : PrimaryGroup;
        for (int32 SideIndex = 0; SideIndex < SideCount; ++SideIndex)
        {
            const int32 NextSideIndex = (SideIndex + 1) % SideCount;
            const FVertexID Lower = RingVertices[RingIndex][SideIndex];
            const FVertexID LowerNext = RingVertices[RingIndex][NextSideIndex];
            const FVertexID Upper = RingVertices[RingIndex + 1][SideIndex];
            const FVertexID UpperNext = RingVertices[RingIndex + 1][NextSideIndex];

            MakeTriangle(Group, Lower, UpperNext, LowerNext);
            MakeTriangle(Group, Lower, Upper, UpperNext);
        }
    }

    for (int32 SideIndex = 0; SideIndex < SideCount; ++SideIndex)
    {
        const int32 NextSideIndex = (SideIndex + 1) % SideCount;
        MakeTriangle(AccentGroup, BottomCenter, RingVertices[0][SideIndex], RingVertices[0][NextSideIndex]);
        MakeTriangle(AccentGroup, TopCenter, RingVertices.Last()[NextSideIndex], RingVertices.Last()[SideIndex]);
    }

    if (!CreateFallbackLightmapUvLayout(MeshDescription, 0) || !CreateFallbackLightmapUvLayout(MeshDescription, 1))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to write generated UV atlas for %s"), *AssetPath);
        return nullptr;
    }

    FStaticMeshOperations::ComputeTriangleTangentsAndNormals(MeshDescription, 0.0f, *AssetName);
    FStaticMeshOperations::ComputeTangentsAndNormals(MeshDescription, EComputeNTBsFlags::Normals | EComputeNTBsFlags::Tangents);
    FStaticMeshOperations::DetermineEdgeHardnessesFromVertexInstanceNormals(MeshDescription);

    StaticMesh->GetStaticMaterials().Reset();
    StaticMesh->GetStaticMaterials().Add(FStaticMaterial(PrimaryMaterial, PrimarySlotName, PrimarySlotName));
    StaticMesh->GetStaticMaterials().Add(FStaticMaterial(AccentMaterial, AccentSlotName, AccentSlotName));

    StaticMesh->SetNumSourceModels(1);
    FStaticMeshSourceModel& SourceModel = StaticMesh->GetSourceModel(0);
    SourceModel.BuildSettings.bRecomputeNormals = false;
    SourceModel.BuildSettings.bRecomputeTangents = false;
    SourceModel.BuildSettings.bUseMikkTSpace = true;
    SourceModel.BuildSettings.bUseHighPrecisionTangentBasis = true;
    SourceModel.BuildSettings.bUseFullPrecisionUVs = true;
    SourceModel.BuildSettings.bRemoveDegenerates = true;
    SourceModel.BuildSettings.bGenerateLightmapUVs = false;
    SourceModel.BuildSettings.SrcLightmapIndex = 0;
    SourceModel.BuildSettings.DstLightmapIndex = 1;
    SourceModel.BuildSettings.MinLightmapResolution = 64;
    SourceModel.ReductionSettings.BaseLODModel = 0;
    SourceModel.ReductionSettings.PercentTriangles = 1.0f;
    SourceModel.ReductionSettings.PercentVertices = 1.0f;
    SourceModel.ScreenSize.Default = 1.0f;

    StaticMesh->SetLightMapCoordinateIndex(1);
    StaticMesh->SetLightMapResolution(128);
    StaticMesh->SetAutoComputeLODScreenSize(false);
    StaticMesh->CreateMeshDescription(0, MoveTemp(MeshDescription));
    StaticMesh->CommitMeshDescription(0);

    TArray<FText> BuildErrors;
    StaticMesh->Build(true, &BuildErrors);
    if (BuildErrors.Num() > 0)
    {
        OutFailureReason = BuildErrors[0].ToString();
        return nullptr;
    }

    StaticMesh->CreateBodySetup();
    UBodySetup* BodySetup = StaticMesh->GetBodySetup();
    if (!IsValid(BodySetup))
    {
        OutFailureReason = FString::Printf(TEXT("Static mesh body setup is unavailable after authoring: %s"), *AssetPath);
        return nullptr;
    }

    BodySetup->Modify();
    BodySetup->RemoveSimpleCollision();
    FKBoxElem BoxElem;
    BoxElem.Center = FVector::ZeroVector;
    BoxElem.X = Radius * 2.0f;
    BoxElem.Y = Radius * 2.0f;
    BoxElem.Z = Height;
    BodySetup->AggGeom.BoxElems.Add(BoxElem);
    BodySetup->CollisionTraceFlag = CTF_UseSimpleAndComplex;
    BodySetup->InvalidatePhysicsData();
    BodySetup->CreatePhysicsMeshes();
    BodySetup->MarkPackageDirty();

    StaticMesh->PostEditChange();
    StaticMesh->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(StaticMesh);
    }
    return StaticMesh;
}

UStaticMesh* RepairStaticMeshAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("repair_static_mesh requires asset_path");
        return nullptr;
    }

    FAssetData AssetData;
    UStaticMesh* StaticMesh = Cast<UStaticMesh>(LoadAssetFromPath(AssetRegistry, AssetPath, AssetData));
    if (!IsValid(StaticMesh))
    {
        OutFailureReason = FString::Printf(TEXT("Static mesh could not be loaded: %s"), *AssetPath);
        return nullptr;
    }

    bool bClearSimpleCollision = false;
    bool bAddBoxCollision = false;
    bool bGenerateLightmapUvs = false;
    Operation->TryGetBoolField(TEXT("clear_simple_collision"), bClearSimpleCollision);
    Operation->TryGetBoolField(TEXT("add_box_collision"), bAddBoxCollision);
    Operation->TryGetBoolField(TEXT("generate_lightmap_uvs"), bGenerateLightmapUvs);

    TArray<double> LodPercentTriangles;
    TArray<double> LodScreenSizes;
    if (!TryReadNumberArrayField(Operation, TEXT("lod_percent_triangles"), LodPercentTriangles, OutFailureReason)
        || !TryReadNumberArrayField(Operation, TEXT("lod_screen_sizes"), LodScreenSizes, OutFailureReason))
    {
        return nullptr;
    }

    const bool bHasCollisionWork = bClearSimpleCollision || bAddBoxCollision || Operation->HasField(TEXT("collision_complexity"));
    const bool bHasLodWork = Operation->HasField(TEXT("lod_count"))
        || LodPercentTriangles.Num() > 0
        || LodScreenSizes.Num() > 0
        || Operation->HasField(TEXT("auto_compute_lod_screen_size"));
    if (!bHasCollisionWork
        && !Operation->HasField(TEXT("lightmap_coordinate_index"))
        && !Operation->HasField(TEXT("lightmap_resolution"))
        && !bGenerateLightmapUvs
        && !bHasLodWork)
    {
        OutFailureReason = TEXT("repair_static_mesh requested no supported repair actions");
        return nullptr;
    }

    StaticMesh->Modify();

    if (bHasCollisionWork)
    {
        StaticMesh->CreateBodySetup();
        UBodySetup* BodySetup = StaticMesh->GetBodySetup();
        if (!IsValid(BodySetup))
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh body setup is unavailable: %s"), *AssetPath);
            return nullptr;
        }

        BodySetup->Modify();
        if (bClearSimpleCollision)
        {
            BodySetup->RemoveSimpleCollision();
        }
        if (bAddBoxCollision)
        {
            FBoxSphereBounds Bounds = StaticMesh->GetBounds();
            if (Bounds.BoxExtent.IsNearlyZero())
            {
                const FBox BoundingBox = StaticMesh->GetBoundingBox();
                Bounds = FBoxSphereBounds(BoundingBox);
            }

            FKBoxElem BoxElem;
            BoxElem.Center = Bounds.Origin;
            BoxElem.X = FMath::Max(1.0f, static_cast<float>(Bounds.BoxExtent.X * 2.0));
            BoxElem.Y = FMath::Max(1.0f, static_cast<float>(Bounds.BoxExtent.Y * 2.0));
            BoxElem.Z = FMath::Max(1.0f, static_cast<float>(Bounds.BoxExtent.Z * 2.0));
            BodySetup->AggGeom.BoxElems.Add(BoxElem);
        }

        FString CollisionComplexity;
        if (Operation->TryGetStringField(TEXT("collision_complexity"), CollisionComplexity))
        {
            ECollisionTraceFlag CollisionTraceFlag = CTF_UseDefault;
            if (!TryParseCollisionTraceFlag(CollisionComplexity, CollisionTraceFlag))
            {
                OutFailureReason = FString::Printf(TEXT("Unsupported collision_complexity: %s"), *CollisionComplexity);
                return nullptr;
            }
            BodySetup->CollisionTraceFlag = CollisionTraceFlag;
        }

        BodySetup->InvalidatePhysicsData();
        BodySetup->CreatePhysicsMeshes();
        BodySetup->MarkPackageDirty();
    }

    double NumberValue = 0.0;
    if (Operation->TryGetNumberField(TEXT("lightmap_resolution"), NumberValue))
    {
        if (NumberValue <= 0.0)
        {
            OutFailureReason = TEXT("lightmap_resolution must be positive");
            return nullptr;
        }
        StaticMesh->SetLightMapResolution(FMath::RoundToInt(NumberValue));
    }

    int32 DesiredLightmapCoordinateIndex = StaticMesh->GetLightMapCoordinateIndex();
    if (Operation->TryGetNumberField(TEXT("lightmap_coordinate_index"), NumberValue))
    {
        if (NumberValue < 0.0)
        {
            OutFailureReason = TEXT("lightmap_coordinate_index must be non-negative");
            return nullptr;
        }
        DesiredLightmapCoordinateIndex = FMath::RoundToInt(NumberValue);
        StaticMesh->SetLightMapCoordinateIndex(DesiredLightmapCoordinateIndex);
    }

    if (bGenerateLightmapUvs)
    {
        if (StaticMesh->GetNumSourceModels() <= 0)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh has no source model for lightmap UV generation: %s"), *AssetPath);
            return nullptr;
        }
        FMeshDescription* MeshDescription = StaticMesh->GetMeshDescription(0);
        if (MeshDescription == nullptr)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh LOD0 mesh description is unavailable for lightmap UV generation: %s"), *AssetPath);
            return nullptr;
        }

        if (DesiredLightmapCoordinateIndex <= 0)
        {
            DesiredLightmapCoordinateIndex = 1;
            StaticMesh->SetLightMapCoordinateIndex(DesiredLightmapCoordinateIndex);
        }
        if (DesiredLightmapCoordinateIndex >= MAX_MESH_TEXTURE_COORDS_MD)
        {
            OutFailureReason = FString::Printf(TEXT("Requested lightmap_coordinate_index %d exceeds max mesh texture coordinates"), DesiredLightmapCoordinateIndex);
            return nullptr;
        }

        FStaticMeshSourceModel& SourceModel = StaticMesh->GetSourceModel(0);
        FStaticMeshAttributes Attributes(*MeshDescription);
        TVertexInstanceAttributesRef<FVector2f> VertexInstanceUVs = Attributes.GetVertexInstanceUVs();
        const int32 ExistingChannelCount = VertexInstanceUVs.GetNumChannels();
        if (ExistingChannelCount <= 0)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh has no source UV channel for lightmap UV generation: %s"), *AssetPath);
            return nullptr;
        }
        if (SourceModel.BuildSettings.SrcLightmapIndex >= ExistingChannelCount)
        {
            SourceModel.BuildSettings.SrcLightmapIndex = 0;
        }
        if (DesiredLightmapCoordinateIndex >= ExistingChannelCount)
        {
            VertexInstanceUVs.SetNumChannels(DesiredLightmapCoordinateIndex + 1);
        }

        FOverlappingCorners OverlappingCorners;
        FStaticMeshOperations::FindOverlappingCorners(OverlappingCorners, *MeshDescription, UE_THRESH_POINTS_ARE_SAME);
        SourceModel.BuildSettings.MinLightmapResolution = FMath::Max(4, SourceModel.BuildSettings.MinLightmapResolution);
        const bool bLightmapLayoutCreated = FStaticMeshOperations::CreateLightMapUVLayout(
            *MeshDescription,
            SourceModel.BuildSettings.SrcLightmapIndex,
            DesiredLightmapCoordinateIndex,
            SourceModel.BuildSettings.MinLightmapResolution,
            ELightmapUVVersion::Latest,
            OverlappingCorners
        );
        if (!bLightmapLayoutCreated)
        {
            UE_LOG(LogCodexAssetAutomationCommandlet, Warning, TEXT("CreateLightMapUVLayout failed for %s; writing fallback per-triangle lightmap UV atlas"), *AssetPath);
            if (!CreateFallbackLightmapUvLayout(*MeshDescription, DesiredLightmapCoordinateIndex))
            {
                OutFailureReason = FString::Printf(TEXT("Failed to pack generated lightmap UVs for %s"), *AssetPath);
                return nullptr;
            }
        }

        SourceModel.BuildSettings.bGenerateLightmapUVs = true;
        SourceModel.BuildSettings.SrcLightmapIndex = 0;
        SourceModel.BuildSettings.DstLightmapIndex = DesiredLightmapCoordinateIndex;
        StaticMesh->CommitMeshDescription(0);
        TArray<FText> BuildErrors;
        StaticMesh->Build(true, &BuildErrors);
        if (BuildErrors.Num() > 0)
        {
            OutFailureReason = BuildErrors[0].ToString();
            return nullptr;
        }
    }

    if (bHasLodWork)
    {
        if (StaticMesh->GetNumSourceModels() <= 0)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh has no source model for LOD generation: %s"), *AssetPath);
            return nullptr;
        }

        int32 DesiredLodCount = StaticMesh->GetNumSourceModels();
        if (Operation->TryGetNumberField(TEXT("lod_count"), NumberValue))
        {
            DesiredLodCount = FMath::RoundToInt(NumberValue);
        }
        else
        {
            DesiredLodCount = FMath::Max(DesiredLodCount, LodPercentTriangles.Num());
            DesiredLodCount = FMath::Max(DesiredLodCount, LodScreenSizes.Num());
        }

        if (DesiredLodCount <= 0 || DesiredLodCount > MAX_STATIC_MESH_LODS)
        {
            OutFailureReason = FString::Printf(TEXT("lod_count must be between 1 and %d"), MAX_STATIC_MESH_LODS);
            return nullptr;
        }
        if (LodPercentTriangles.Num() > DesiredLodCount)
        {
            OutFailureReason = TEXT("lod_percent_triangles contains more entries than lod_count");
            return nullptr;
        }
        if (LodScreenSizes.Num() > DesiredLodCount)
        {
            OutFailureReason = TEXT("lod_screen_sizes contains more entries than lod_count");
            return nullptr;
        }
        if (DesiredLodCount > 1 && StaticMesh->GetMeshDescription(0) == nullptr)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh LOD0 mesh description is unavailable for LOD generation: %s"), *AssetPath);
            return nullptr;
        }

        StaticMesh->SetNumSourceModels(DesiredLodCount);
        for (int32 LODIndex = 0; LODIndex < DesiredLodCount; ++LODIndex)
        {
            FStaticMeshSourceModel& SourceModel = StaticMesh->GetSourceModel(LODIndex);
            if (LODIndex > 0)
            {
                SourceModel.BuildSettings = StaticMesh->GetSourceModel(LODIndex - 1).BuildSettings;
            }

            const float PercentTriangles = LodPercentTriangles.IsValidIndex(LODIndex)
                ? static_cast<float>(LodPercentTriangles[LODIndex])
                : (LODIndex == 0 ? 1.0f : FMath::Pow(0.5f, static_cast<float>(LODIndex)));
            if (PercentTriangles <= 0.0f || PercentTriangles > 1.0f)
            {
                OutFailureReason = FString::Printf(TEXT("lod_percent_triangles[%d] must be > 0 and <= 1"), LODIndex);
                return nullptr;
            }

            SourceModel.ReductionSettings.BaseLODModel = 0;
            SourceModel.ReductionSettings.PercentTriangles = PercentTriangles;
            SourceModel.ReductionSettings.PercentVertices = PercentTriangles;
            SourceModel.ReductionSettings.MaxNumOfTriangles = MAX_uint32;
            SourceModel.ReductionSettings.MaxNumOfVerts = MAX_uint32;
            SourceModel.ReductionSettings.TerminationCriterion = EStaticMeshReductionTerimationCriterion::Triangles;

            if (LodScreenSizes.IsValidIndex(LODIndex))
            {
                const float ScreenSize = static_cast<float>(LodScreenSizes[LODIndex]);
                if (ScreenSize < 0.0f || ScreenSize > 1.0f)
                {
                    OutFailureReason = FString::Printf(TEXT("lod_screen_sizes[%d] must be >= 0 and <= 1"), LODIndex);
                    return nullptr;
                }
                SourceModel.ScreenSize.Default = ScreenSize;
            }
            else if (LODIndex == 0)
            {
                SourceModel.ScreenSize.Default = 1.0f;
            }
            else if (!Operation->HasField(TEXT("auto_compute_lod_screen_size")))
            {
                SourceModel.ScreenSize.Default = FMath::Pow(0.5f, static_cast<float>(LODIndex));
            }
        }

        bool bAutoComputeLodScreenSize = StaticMesh->GetAutoComputeLODScreenSize();
        if (Operation->TryGetBoolField(TEXT("auto_compute_lod_screen_size"), bAutoComputeLodScreenSize))
        {
            StaticMesh->SetAutoComputeLODScreenSize(bAutoComputeLodScreenSize);
        }
        else if (LodScreenSizes.Num() > 0)
        {
            StaticMesh->SetAutoComputeLODScreenSize(false);
        }

        TArray<FText> BuildErrors;
        StaticMesh->Build(true, &BuildErrors);
        if (BuildErrors.Num() > 0)
        {
            OutFailureReason = BuildErrors[0].ToString();
            return nullptr;
        }
        if (StaticMesh->GetNumSourceModels() < DesiredLodCount || StaticMesh->GetNumLODs() < DesiredLodCount)
        {
            OutFailureReason = FString::Printf(TEXT("Static mesh LOD build produced %d source models and %d render LODs, expected at least %d"), StaticMesh->GetNumSourceModels(), StaticMesh->GetNumLODs(), DesiredLodCount);
            return nullptr;
        }
    }

    StaticMesh->MarkPackageDirty();
    StaticMesh->PostEditChange();
    return StaticMesh;
}

TSharedRef<FJsonObject> AuthorAssets(const TSharedPtr<FJsonObject>& Request, const FString& ResultMode = TEXT("author_assets"))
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
        UE_LOG(LogCodexAssetAutomationCommandlet, Error, TEXT("Missing -Mode=<Capability|Validate|PlanExport|ExecuteExport|Observe|ImportAssets|AuthorAssets|RepairAssets>"));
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
        else if (Mode.Equals(TEXT("AuthorAssets"), ESearchCase::IgnoreCase))
        {
            Output = AuthorAssets(Request);
        }
        else if (Mode.Equals(TEXT("RepairAssets"), ESearchCase::IgnoreCase))
        {
            Output = AuthorAssets(Request, TEXT("repair_assets"));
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
