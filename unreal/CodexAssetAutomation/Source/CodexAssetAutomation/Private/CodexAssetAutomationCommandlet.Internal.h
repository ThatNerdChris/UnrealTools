#pragma once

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

DECLARE_LOG_CATEGORY_EXTERN(LogCodexAssetAutomationCommandlet, Log, All);

namespace CodexAssetAutomation::CommandletPrivate
{

inline constexpr const TCHAR* SchemaVersion = TEXT("1.0.0");

inline constexpr int32 UefnStaticMeshVertexLimit = 20000;

struct FObservationLine3d
{
    FVector3d A;
    FVector3d B;
};

struct FSkeletalSkinWeightBoneStats
{
    int32 BoneIndex = INDEX_NONE;
    FName BoneName = NAME_None;
    int32 WeightedVertexCount = 0;
    int64 TotalWeight = 0;
    int32 MaxWeight = 0;
};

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

TSharedPtr<FJsonValue> JsonString(const FString& Value);

TSharedPtr<FJsonValue> JsonNumber(const double Value);

TSharedPtr<FJsonValue> JsonBool(const bool Value);

TSharedPtr<FJsonValue> JsonObjectValue(const TSharedRef<FJsonObject>& Object);

TArray<TSharedPtr<FJsonValue>> ToJsonStringArray(const TArray<FString>& Values);

TArray<TSharedPtr<FJsonValue>> ToJsonNameArray(const TArray<FName>& Values);

bool WriteJsonFile(const FString& Path, const TSharedRef<FJsonObject>& Object);

bool ReadJsonFile(const FString& Path, TSharedPtr<FJsonObject>& OutObject, FString& OutError);

TSharedPtr<FJsonObject> ParseJsonObjectString(const FString& Text);

TSharedPtr<FJsonObject> CloneJsonObject(const TSharedRef<FJsonObject>& Object);

void AddIssue(TArray<TSharedPtr<FJsonValue>>& Issues, const FString& Severity, const FString& Code, const FString& Message);

FString NormalizePackageName(const FString& AssetPath);

FString PackageNameToObjectPath(const FString& PackageName);

FString DomainForAsset(UObject* Asset);

TSharedPtr<FJsonObject> BuildDomainReport(UObject* Asset);

bool StringContainsUnknownToken(const FString& Value);

bool JsonValueContainsUnknown(const TSharedPtr<FJsonValue>& Value);

bool ReportContainsUnknown(const TSharedPtr<FJsonObject>& Object);

bool ReportContainsFailedStatus(const TSharedPtr<FJsonObject>& Object);

void AddPolicyFindings(const TSharedPtr<FJsonObject>& Report, TArray<TSharedPtr<FJsonValue>>& Issues);

FAssetData ResolveAssetData(IAssetRegistry& AssetRegistry, const FString& AssetPath);

UObject* LoadAssetFromPath(IAssetRegistry& AssetRegistry, const FString& AssetPath, FAssetData& OutAssetData);

UAssetImportData* GetAssetImportDataForObject(UObject* Asset);

void SetAssetImportDataForObject(UObject* Asset, UAssetImportData* ImportData);

void EnsureAssetImportSourceFile(UObject* Asset, const FString& SourceFile);

void AppendAssetImportDataFields(TSharedRef<FJsonObject> Object, UObject* Asset);

void GatherDependencyClosure(IAssetRegistry& AssetRegistry, const TArray<FName>& Roots, TArray<FName>& OutPackages, TArray<FName>& OutExternalPackages);

FString DestinationFileForPackage(const FString& PackageName, const FString& DestinationContentPath);

TSharedRef<FJsonObject> PackageFileObject(IAssetRegistry& AssetRegistry, const FName& PackageName, const FString& DestinationContentPath);

TSharedRef<FJsonObject> BuildCapabilityObject();

TSharedRef<FJsonObject> BuildValidationReport(const TSharedPtr<FJsonObject>& Request);

void GatherBlockingIssueCodesFromJsonValue(const TSharedPtr<FJsonValue>& Value, TArray<FString>& OutCodes);

TArray<FString> GatherBlockingIssueCodes(const TSharedRef<FJsonObject>& Object);

bool IsAllowedLiveEditorValidationOverrideCode(
    const FString& Code,
    const bool bHasMaterialGraphBlindSpot,
    const bool bHasMaterialFunctionCommandletGraphBlindSpot,
    const bool bHasNiagaraEmitterHandleBlindSpot);

void CopyValidationPackageArrayField(const TSharedRef<FJsonObject>& Source, const FString& FieldName, const TSharedRef<FJsonObject>& Destination);

bool TryBuildEffectiveValidationOverride(
    const TSharedPtr<FJsonObject>& Request,
    const TSharedRef<FJsonObject>& CommandletValidation,
    TSharedPtr<FJsonObject>& OutEffectiveValidation,
    TSharedPtr<FJsonObject>& OutOverrideEvidence);

TSharedRef<FJsonObject> BuildPlanReport(const TSharedPtr<FJsonObject>& Request);

TSharedRef<FJsonObject> ExecuteExport(const TSharedPtr<FJsonObject>& Request);

FString SanitizeObservationFileName(const FString& Value);

TSharedRef<FJsonObject> BuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName);

bool SaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError);

void DrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius);

void DrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius = 1);

void DrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color);

void DrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius = 1);

FColor StableObservationColor(const FString& Value);

FString ObservationColorToRgbaString(const FColor& Color);

FColor SpectrogramColor(const double Value);

bool IsNearlyBlackImage(const FImageView& Image);

bool HasVisibleAlphaPixels(const FImageView& Image);

FIntPoint ProjectedPointToPixel(const FVector2d& Point, const FVector2d& Min, const FVector2d& Max, const int32 Size, const int32 Margin);

double TriangleEdgeFunction(const FVector2d& A, const FVector2d& B, const FVector2d& P);

void DrawFilledTriangle(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint& A, const FIntPoint& B, const FIntPoint& C, const FColor& Color);

TSharedRef<FJsonObject> RenderStaticMeshProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendStaticMeshProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderStaticMeshMaterialSlotProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendStaticMeshMaterialSlotImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderStaticMeshUvImage(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const int32 ChannelIndex,
    const FString& OutputDir,
    const FString& ViewName);

void AppendStaticMeshUvImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

FVector2d ProjectObservationPoint(const FVector3d& Point, const FVector3d& U, const FVector3d& V);

void ExpandProjectionBounds(const FVector2d& Point, FVector2d& Min, FVector2d& Max);

void AddBoxObservationLines(const FTransform& Transform, const FVector3d& Extents, TArray<FObservationLine3d>& Lines);

void AddCircleObservationLines(const FTransform& Transform, const double Radius, const FVector3d& LocalAxisA, const FVector3d& LocalAxisB, TArray<FObservationLine3d>& Lines);

TSharedRef<FJsonObject> RenderStaticMeshLodProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 LodIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendStaticMeshLodProjectionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderStaticMeshNormalsTangents(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FMeshDescription& MeshDescription,
    const FString& OutputDir);

void AppendStaticMeshNormalsTangentsImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderStaticMeshSimpleCollisionProjection(
    UStaticMesh* StaticMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendStaticMeshCollisionImages(UStaticMesh* StaticMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TArray<FTransform> BuildReferenceSkeletonComponentTransforms(const FReferenceSkeleton& RefSkeleton);

TSharedRef<FJsonObject> RenderSkeletalReferenceSkeletonProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendSkeletalReferenceSkeletonImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderSkeletalSkinWeightHistogram(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir);

FColor SkinWeightHeatColor(const double Weight);

TArray<FSkeletalSkinWeightBoneStats> BuildSkeletalSkinWeightBoneStats(USkeletalMesh* SkeletalMesh);

TSharedRef<FJsonObject> RenderSkeletalSkinWeightProjection(
    USkeletalMesh* SkeletalMesh,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const FSkeletalSkinWeightBoneStats& BoneStats,
    const int32 RankIndex,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendSkeletalSkinWeightProjectionImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

void AppendSkeletalMeshObservationImages(USkeletalMesh* SkeletalMesh, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TArray<FTransform> BuildAnimationMeshComponentTransforms(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    int32& OutMappedBoneCount,
    int32& OutUnmappedBoneCount,
    int32& OutInvalidLocalTransformCount);

USkeletalMesh* ResolveSkeletalMeshForAnimationObservation(UAnimSequence* Sequence, IAssetRegistry& AssetRegistry, FString& OutResolution);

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
    const FVector3d& AxisV);

TSharedRef<FJsonObject> RenderAnimationPoseSkeletonProjection(
    UAnimSequence* Sequence,
    const FAssetData& AssetData,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& ViewName,
    const FVector3d& AxisU,
    const FVector3d& AxisV);

void AppendAnimationPoseObservationImages(UAnimSequence* Sequence, const FAssetData& AssetData, const FString& OutputDir, IAssetRegistry& AssetRegistry, TArray<TSharedPtr<FJsonValue>>& VisualImages);

void AppendUniqueRigKeys(TArray<FRigElementKey>& Keys, const TArray<FRigElementKey>& Incoming);

FColor RigElementColor(const FRigElementKey& Key);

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
    const FVector3d& AxisV);

void AppendControlRigFailureImage(UObject* Asset, const FAssetData& AssetData, const FString& Kind, const FString& ViewName, const FString& Reason, TArray<TSharedPtr<FJsonValue>>& VisualImages);

void AppendControlRigObservationImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

FColor MaterialExpressionClassColor(const UMaterialExpression* Expression);

const FExpressionInput* TryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container);

void AppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FMaterialObservationEdge>& OutEdges);

void AppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FMaterialObservationEdge>& OutEdges);

TSharedRef<FJsonObject> RenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir);

TSharedRef<FJsonObject> RenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir);

void AppendMaterialObservationImages(UMaterialInterface* MaterialInterface, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

void AppendNiagaraObservationImages(UNiagaraSystem* NiagaraSystem, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderTextureSourcePreview(UTexture2D* Texture, const FAssetData& AssetData, const FString& OutputDir);

TSharedRef<FJsonObject> RenderSoundWaveformPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir);

TSharedRef<FJsonObject> RenderSoundSpectrogramPreview(USoundWave* SoundWave, const FAssetData& AssetData, const FString& OutputDir);

UWidgetTree* ResolveWidgetTreeForObservation(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass);

TSharedRef<FJsonObject> RenderWidgetPreview(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName);

void AppendWidgetRenderedPreviewImages(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& VisualImages);

TSharedRef<FJsonObject> RenderObservationThumbnail(UObject* Asset, const FAssetData& AssetData, const FString& OutputDir);

bool IsImageImportExtension(const FString& SourceFile);

FString NormalizeImportKind(FString ImportKind);

void AppendImportedAssetRecord(UObject* ImportedAsset, TArray<UPackage*>& PackagesToSave, TArray<TSharedPtr<FJsonValue>>& ImportedAssetObjects);

bool ResolveAuthorAssetPath(const FString& InputAssetPath, FString& OutPackageName, FString& OutAssetName, FString& OutFailureReason);

bool PrepareAuthorPackage(
    const FString& AssetPath,
    const bool bReplaceExisting,
    const UClass* ExpectedClass,
    UPackage*& OutPackage,
    UObject*& OutExistingObject,
    FString& OutPackageName,
    FString& OutAssetName,
    FString& OutFailureReason);

bool MoveExistingObjectAsideForReplacement(UObject* ExistingObject, const FString& AssetName, FString& OutFailureReason);

bool TryReadLinearColorArray(const TArray<TSharedPtr<FJsonValue>>& Values, FLinearColor& OutColor, FString& OutFailureReason);

bool TryReadLinearColorValue(const TSharedPtr<FJsonValue>& Value, FLinearColor& OutColor, FString& OutFailureReason);

bool TryReadLinearColorField(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutColor, FString& OutFailureReason);

UMaterial* DuplicateBasicShapeMaterialTemplate(UPackage* Package, const FString& AssetName, FString& OutFailureReason);

UMaterialExpressionVectorParameter* AddVectorParameterExpression(UMaterial* Material, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y);

UMaterialExpressionScalarParameter* AddScalarParameterExpression(UMaterial* Material, const FName ParameterName, const float Value, const int32 X, const int32 Y);

void ConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression);

void ClearExpressionInput(FExpressionInput& Input);

void ClearMaterialInput(FColorMaterialInput& Input);

void ClearMaterialInput(FScalarMaterialInput& Input);

void ClearMaterialInput(FVectorMaterialInput& Input);

void ClearMaterialInput(FVector2MaterialInput& Input);

void ClearMaterialInput(FShadingModelMaterialInput& Input);

void ClearMaterialInput(FSubstrateMaterialInput& Input);

void ClearMaterialInput(FMaterialAttributesInput& Input);

void ClearMaterialRootInputs(UMaterialEditorOnlyData* EditorOnly);

void ResetAuthoredMaterialGraph(UMaterial* Material);

UMaterial* AuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

UMaterialInstanceConstant* AuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

bool SetButtonFocusableForAuthoring(UButton* Button, const bool bFocusable, FString& OutFailureReason);

bool AuthorWidgetMenuStateAnimation(UWidgetBlueprint* WidgetBlueprint, UWidget* AnimationTarget, FString& OutFailureReason);

UWidgetBlueprint* AuthorWidgetBlueprintAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

UBlueprint* AuthorVehicleShowcaseBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

UNiagaraSystem* AuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

bool TryReadVector3Field(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, FVector& OutValue, FString& OutFailureReason);

bool IsFiniteVector3(const FVector& Value);

bool IsPositiveFiniteScale3D(const FVector& Value);

bool TryGetReferenceSkeletonComponentTransform(const FReferenceSkeleton& RefSkeleton, const FName BoneName, FTransform& OutTransform);

FString ExportTransformText(const FTransform& Transform);

void SetControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key, const FString& Value);

void RemoveControlRigMetadataValue(UControlRigBlueprint* ControlRigBlueprint, const TCHAR* Key);

void ClearCodexControlRigSolveMetadata(UControlRigBlueprint* ControlRigBlueprint);

void ClearCodexControlRigControlMetadata(UControlRigBlueprint* ControlRigBlueprint);

bool ResolveControlRigShapeDefinitionStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ShapeName,
    const FControlRigShapeDefinition*& OutShapeDefinition,
    FString& OutFailureReason);

URigVMUnitNode* FindUnitNodeByScriptStruct(URigVMGraph* Model, UScriptStruct* ScriptStruct);

const URigVMPin* FindLastExecutePinInChain(const URigVMPin* StartPin);

bool SetRigVMPinDefault(URigVMController* Controller, const FString& PinPath, const FString& DefaultValue, FString& OutFailureReason);

bool AuthorControlRigExpectedSetTransformSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName TargetBone,
    const FVector TranslationOffset,
    const FTransform& ExpectedGlobalTransform,
    const bool bPropagateToChildren,
    FString& OutFailureReason);

bool AddControlRigSetTransformNode(
    UControlRigBlueprint* ControlRigBlueprint,
    URigVMGraph* Model,
    URigVMController* Controller,
    URigVMUnitNode* BeginNode,
    const FName TargetBone,
    const FTransform& ExpectedGlobalTransform,
    const FString& NodeNameHint,
    const FVector2D NodePosition,
    FString& OutFailureReason);

FTransform BuildVehicleWheelExpectedTransform(
    const FTransform& ReferenceGlobalTransform,
    const bool bFrontAxle,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees);

bool AddControlRigVehicleFloatControl(
    UControlRigBlueprint* ControlRigBlueprint,
    const FName ControlName,
    const FString& DisplayName,
    const float DefaultValue,
    const FLinearColor& ShapeColor,
    const FTransform& ShapeTransform,
    FString& OutFailureReason);

bool AddVehicleControlGetterNode(
    URigVMController* Controller,
    const FName ControlName,
    const FVector2D NodePosition,
    URigVMUnitNode*& OutNode,
    FString& OutFailureReason);

bool AuthorControlRigVehicleWheelSolve(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees,
    FString& OutFailureReason);

FName ChooseControlRigFixtureTargetBone(const FReferenceSkeleton& RefSkeleton, const FString& RequestedTargetBone);

FString SanitizeControlRigElementNameToken(const FString& Value);

bool AuthorControlRigSourceFkControlFixture(
    UControlRigBlueprint* ControlRigBlueprint,
    const FReferenceSkeleton& RefSkeleton,
    const FString& RequestedTargetBone,
    const FString& RequestedShapeName,
    const FTransform& ShapeTransform,
    const FString& SourceAssetPath,
    FString& OutFailureReason);

UControlRigBlueprint* AuthorControlRigBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

void AppendPolicyIssues(const TSharedPtr<FJsonObject>& DomainReport, TArray<TSharedPtr<FJsonValue>>& Issues, int32& ErrorCount, int32& WaiverCount);

bool SaveAuthoredAssetPackage(UObject* AuthoredAsset);

bool TryParseCollisionTraceFlag(const FString& RawValue, ECollisionTraceFlag& OutFlag);

bool TryReadNumberArrayField(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, TArray<double>& OutValues, FString& OutFailureReason);

FString NormalizeRepairToken(FString Value);

bool TryParseTextureCompressionSetting(const FString& Value, TextureCompressionSettings& OutCompression);

bool TryParseTextureGroupSetting(const FString& Value, TextureGroup& OutGroup);

bool TryParseTextureMipGenSetting(const FString& Value, TextureMipGenSettings& OutMipGenSettings);

bool TryParseSoundVirtualizationMode(const FString& Value, EVirtualizationMode& OutMode);

bool TryParseMaxConcurrentResolutionRule(const FString& Value, EMaxConcurrentResolutionRule::Type& OutRule);

FString BuildDefaultRelatedAudioAssetPath(const FString& SoundAssetPath, const FString& Prefix);

USoundBase* RepairAudioAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason);

UTexture2D* RepairTextureAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason);

bool CreateFallbackLightmapUvLayout(FMeshDescription& MeshDescription, const int32 DestinationChannelIndex);

USkeletalMesh* AuthorVehicleSkeletalMeshAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

UStaticMesh* AuthorStaticMeshAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

UStaticMesh* RepairStaticMeshAsset(const TSharedPtr<FJsonObject>& Operation, IAssetRegistry& AssetRegistry, FString& OutFailureReason);

TSharedRef<FJsonObject> AuthorAssets(const TSharedPtr<FJsonObject>& Request, const FString& ResultMode = TEXT("author_assets"));

bool LoadSkeletonForImport(const FString& SkeletonAssetPath, USkeleton*& OutSkeleton, FString& OutFailureReason);

bool ResolveOptionalBoolImportSetting(
    const TSharedPtr<FJsonObject>& ImportSettings,
    const TCHAR* FieldName,
    const bool DefaultValue,
    const TSharedRef<FJsonObject>& EffectiveSettings);

bool ConfigureFbxImportTask(
    UAssetImportTask* Task,
    const FString& ImportKind,
    const FString& SkeletonAssetPath,
    const TSharedPtr<FJsonObject>& ImportSettings,
    TSharedPtr<FJsonObject>& OutEffectiveSettings,
    FString& OutFailureReason);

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
    FString& OutFailureReason);

TSharedRef<FJsonObject> ImportAssetsIntoSandbox(const TSharedPtr<FJsonObject>& Request);

TSharedRef<FJsonObject> BuildObservationBundle(const TSharedPtr<FJsonObject>& Request);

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

} // namespace CodexAssetAutomation::CommandletPrivate
