#pragma once

#include "CodexAssetAutomationBPLibrary.h"
#include "CodexVehicleControlRigUnits.h"
#include "CodexVehicleShowcaseDriveComponent.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimTypes.h"
#include "Animation/WidgetAnimation.h"
#include "AdvancedPreviewScene.h"
#include "BaseWidgetBlueprint.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetNavigation.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/CameraTypes.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "AssetCompilingManager.h"
#include "CanvasTypes.h"
#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelSlot.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "ContentStreaming.h"
#include "ControlRig.h"
#include "ControlRigBlueprintLegacy.h"
#include "ControlRigComponent.h"
#include "ControlRigGizmoLibrary.h"
#include "Dom/JsonObject.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetToolsModule.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureDefines.h"
#include "Engine/Texture.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineModule.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Factories/MaterialFunctionFactoryNew.h"
#include "Factories/MaterialFunctionMaterialLayerBlendFactory.h"
#include "Factories/MaterialFunctionMaterialLayerFactory.h"
#include "Factories/MaterialFactoryNew.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/IConsoleManager.h"
#include "IAssetTools.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "GameTime.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "LegacyScreenPercentageDriver.h"
#include "MaterialExpressionIO.h"
#include "MaterialEditingLibrary.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialExpressionComment.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionBlendMaterialAttributes.h"
#include "Materials/MaterialExpressionFunctionInput.h"
#include "Materials/MaterialExpressionFunctionOutput.h"
#include "Materials/MaterialExpressionMakeMaterialAttributes.h"
#include "Materials/MaterialExpressionMaterialAttributeLayers.h"
#include "Materials/MaterialExpressionMaterialFunctionCall.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionParticleColor.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialFunction.h"
#include "Materials/MaterialFunctionInterface.h"
#include "Materials/MaterialFunctionMaterialLayer.h"
#include "Materials/MaterialFunctionMaterialLayerBlend.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceConstant.h"
#include "MaterialShaderPrecompileMode.h"
#include "MaterialShared.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/ObjectThumbnail.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ObjectTools.h"
#include "PackageTools.h"
#include "NiagaraComponent.h"
#include "NiagaraConstants.h"
#include "NiagaraActor.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterFactoryNew.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraEditorUtilities.h"
#include "NiagaraMeshRendererProperties.h"
#include "NiagaraRendererProperties.h"
#include "NiagaraScript.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemFactoryNew.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraWorldManager.h"
#include "PixelFormat.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/BodySetup.h"
#include "PreviewScene.h"
#include "ReferenceSkeleton.h"
#include "RendererInterface.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "ModularRig.h"
#include "MovieScene.h"
#include "MovieSceneSection.h"
#include "RigVMModel/RigVMClient.h"
#include "RigVMModel/RigVMGraph.h"
#include "RigVMModel/RigVMNode.h"
#include "RigVMModel/RigVMPin.h"
#include "RigVMModel/Nodes/RigVMUnitNode.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "Rigs/RigHierarchy.h"
#include "RHIUtilities.h"
#include "SkeletalMeshTypes.h"
#include "RHIShaderPlatform.h"
#include "SceneView.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "Stateless/NiagaraStatelessEmitter.h"
#include "Stateless/NiagaraStatelessEmitterTemplate.h"
#include "Stateless/Modules/NiagaraStatelessModule_AddVelocity.h"
#include "Stateless/Modules/NiagaraStatelessModule_CurlNoiseForce.h"
#include "Stateless/Modules/NiagaraStatelessModule_Drag.h"
#include "Stateless/Modules/NiagaraStatelessModule_InitializeParticle.h"
#include "Stateless/Modules/NiagaraStatelessModule_ScaleColor.h"
#include "Stateless/Modules/NiagaraStatelessModule_ScaleSpriteSize.h"
#include "Stateless/Modules/NiagaraStatelessModule_ShapeLocation.h"
#include "Stateless/Modules/NiagaraStatelessModule_SpriteRotationRate.h"
#include "Stateless/NiagaraStatelessSpawnInfo.h"
#include "StaticMeshAttributes.h"
#include "ThumbnailRendering/ThumbnailManager.h"
#include "ThumbnailRendering/SceneThumbnailInfoWithPrimitive.h"
#include "ThumbnailHelpers.h"
#include "UObject/FieldIterator.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectHash.h"
#include "Units/Execution/RigUnit_BeginExecution.h"
#include "Units/Execution/RigUnit_PrepareForExecution.h"
#include "Units/Hierarchy/RigUnit_GetControlTransform.h"
#include "Units/Hierarchy/RigUnit_SetTransform.h"
#include "ProfilingDebugging/ResourceSize.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "Input/Reply.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PlayInEditorDataTypes.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Tracks/MovieScenePropertyTrack.h"
#include "WidgetBlueprint.h"
#include "Widgets/SWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/SVirtualWindow.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

struct FCodexUvTriangle
{
    int32 Index = 0;
    FVector2f Uv0 = FVector2f::ZeroVector;
    FVector2f Uv1 = FVector2f::ZeroVector;
    FVector2f Uv2 = FVector2f::ZeroVector;
    double UvArea = 0.0;
    double SurfaceArea = 0.0;
    bool bDegenerateUv = false;
    bool bOutOfBounds = false;
};

struct FCodexUvChannelSummary
{
    TSharedPtr<FJsonObject> Json;
    TSharedPtr<FJsonObject> Padding;
    TSharedPtr<FJsonObject> TexelDensity;
    bool bOverlapKnown = false;
    bool bOverlap = false;
    bool bOutOfBounds = false;
    bool bPaddingKnown = false;
    bool bTexelDensityKnown = false;
};

struct FCodexControlRigExpectedSolve
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    FString Mode;
    FName TargetBone;
    FVector TranslationOffset = FVector::ZeroVector;
    FTransform ExpectedGlobalTransform = FTransform::Identity;
    bool bPropagateToChildren = true;
    FString SourceAssetPath;
};

struct FCodexControlRigVehicleWheelSample
{
    FName Bone;
    FString Axle;
    FTransform ReferenceGlobalTransform = FTransform::Identity;
    FTransform ExpectedGlobalTransform = FTransform::Identity;
};

struct FCodexControlRigVehicleWheelSolve
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    double WheelRadiusCm = 0.0;
    double DriveDistanceCm = 0.0;
    double SteerDegrees = 0.0;
    double SpinDegrees = 0.0;
    bool bDynamicControls = false;
    FName DriveControlName;
    FName SteerControlName;
    TArray<FCodexControlRigVehicleWheelSample> Wheels;
    FString SourceAssetPath;
};

struct FCodexControlRigVehicleControlSample
{
    FString Label;
    double DriveDistanceCm = 0.0;
    double SteerDegrees = 0.0;
};

struct FCodexControlRigControlFixture
{
    bool bPresent = false;
    bool bValid = false;
    FString InvalidReason;
    FString Fixture;
    FName ControlName;
    FName TargetBone;
    FString ControlType;
    bool bShapeVisible = false;
    FString ShapeName;
    FString ShapeColor;
    FTransform ShapeTransform = FTransform::Identity;
    bool bShapeTransformPresent = false;
    FString SourceAssetPath;
};

struct FCodexImageColorStats
{
    int64 PixelCount = 0;
    int64 VisiblePixelCount = 0;
    double VisiblePixelFraction = 0.0;
    double AverageR = 0.0;
    double AverageG = 0.0;
    double AverageB = 0.0;
    double AverageA = 0.0;
    double MaxLuma = 0.0;
    double LumaStdDev = 0.0;
};

struct FCodexImageBrightStats
{
    int64 PixelCount = 0;
    int64 BrightPixelCount = 0;
    double BrightPixelFraction = 0.0;
};

struct FCodexImageMagentaStats
{
    int64 PixelCount = 0;
    int64 BrightCandidatePixelCount = 0;
    int64 MagentaPixelCount = 0;
    double MagentaPixelFraction = 0.0;
    double MagentaBrightPixelFraction = 0.0;
};

struct FCodexImageDeltaStats
{
    int64 ComparedPixelCount = 0;
    int64 ChangedPixelCount = 0;
    double ChangedPixelFraction = 0.0;
    double MeanAbsLumaDelta = 0.0;
    double MaxAbsLumaDelta = 0.0;
};

class FCodexAnimationPlaybackPreviewScene : public FThumbnailPreviewScene
{
public:
    FCodexAnimationPlaybackPreviewScene()
        : FThumbnailPreviewScene()
    {
        bForceAllUsedMipsResident = false;
        PreviewComponent = NewObject<USkeletalMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (IsValid(PreviewComponent))
        {
            PreviewComponent->SetMobility(EComponentMobility::Movable);
            PreviewComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            PreviewComponent->bSelectable = false;
            AddComponent(PreviewComponent, FTransform::Identity);
        }
    }

    bool SetAnimationAtTime(UAnimSequence* Sequence, USkeletalMesh* SkeletalMesh, const double TimeSeconds, FString& OutError)
    {
        if (!IsValid(PreviewComponent))
        {
            OutError = TEXT("Preview skeletal mesh component could not be created");
            return false;
        }
        if (!IsValid(Sequence))
        {
            OutError = TEXT("Animation sequence could not be loaded");
            return false;
        }
        if (!IsValid(SkeletalMesh))
        {
            OutError = TEXT("No compatible skeletal mesh was available for live animation preview-scene rendering");
            return false;
        }

        CurrentSequence = Sequence;
        CurrentMesh = SkeletalMesh;
        const float ClampedTime = static_cast<float>(FMath::Clamp(TimeSeconds, 0.0, static_cast<double>(Sequence->GetPlayLength())));

        PreviewComponent->SetSkeletalMesh(SkeletalMesh);
        PreviewComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        PreviewComponent->SetAnimation(Sequence);
        PreviewComponent->Play(false);
        PreviewComponent->Stop();
        PreviewComponent->SetPosition(ClampedTime, false);
        if (UAnimSingleNodeInstance* SingleNodeInstance = PreviewComponent->GetSingleNodeInstance())
        {
            SingleNodeInstance->UpdateMontageWeightForTimeSkip(ClampedTime);
        }
        PreviewComponent->RefreshBoneTransforms(nullptr);
        PreviewComponent->TickComponent(0.0f, LEVELTICK_All, nullptr);

        PreviewComponent->SetWorldLocation(FVector::ZeroVector, false, nullptr, ETeleportType::TeleportPhysics);
        PreviewComponent->UpdateBounds();
        const float BoundsZOffset = GetBoundsZOffset(PreviewComponent->Bounds);
        PreviewComponent->SetWorldLocation(-PreviewComponent->Bounds.Origin + FVector(0.0, 0.0, BoundsZOffset), false, nullptr, ETeleportType::TeleportPhysics);
        PreviewComponent->UpdateBounds();
        PreviewComponent->RecreateRenderState_Concurrent();
        return true;
    }

protected:
    virtual void GetViewMatrixParameters(const float InFOVDegrees, FVector& OutOrigin, float& OutOrbitPitch, float& OutOrbitYaw, float& OutOrbitZoom) const override
    {
        const FBoxSphereBounds Bounds = IsValid(PreviewComponent)
            ? PreviewComponent->Bounds
            : FBoxSphereBounds(FVector::ZeroVector, FVector(64.0, 64.0, 64.0), 64.0);
        const float HalfFOVRadians = FMath::DegreesToRadians<float>(InFOVDegrees) * 0.5f;
        const float HalfMeshSize = FMath::Max(1.0f, static_cast<float>(Bounds.SphereRadius));
        const float BoundsZOffset = GetBoundsZOffset(Bounds);
        const float TargetDistance = HalfMeshSize / FMath::Tan(HalfFOVRadians);

        USceneThumbnailInfo* ThumbnailInfo = nullptr;
        if (IsValid(CurrentMesh))
        {
            ThumbnailInfo = Cast<USceneThumbnailInfo>(CurrentMesh->GetThumbnailInfo());
        }
        if (!ThumbnailInfo)
        {
            ThumbnailInfo = USceneThumbnailInfo::StaticClass()->GetDefaultObject<USceneThumbnailInfo>();
        }

        OutOrigin = FVector(0.0, 0.0, -BoundsZOffset);
        OutOrbitPitch = ThumbnailInfo ? ThumbnailInfo->OrbitPitch : -11.25f;
        OutOrbitYaw = ThumbnailInfo ? ThumbnailInfo->OrbitYaw : -157.5f;
        OutOrbitZoom = TargetDistance + (ThumbnailInfo ? ThumbnailInfo->OrbitZoom : 0.0f);
    }

private:
    USkeletalMeshComponent* PreviewComponent = nullptr;
    UAnimSequence* CurrentSequence = nullptr;
    USkeletalMesh* CurrentMesh = nullptr;
};

struct FCodexMaterialObservationNode
{
    const UMaterialExpression* Expression = nullptr;
    int32 Index = INDEX_NONE;
    FVector2D EditorPosition = FVector2D::ZeroVector;
    FIntPoint Pixel = FIntPoint::ZeroValue;
    FColor Color = FColor::White;
};

struct FCodexMaterialObservationEdge
{
    int32 FromIndex = INDEX_NONE;
    int32 ToIndex = INDEX_NONE;
    FString RootInputName;
};

struct FCodexNiagaraObservationEmitter
{
    FString Name;
    FString Mode;
    bool bEnabled = false;
    bool bFailed = false;
    int32 RendererCount = 0;
    int32 MaterialCount = 0;
    int32 SpawnParameterCount = 0;
    double SpawnRate = 0.0;
};

struct FCodexNiagaraObservationStats
{
    TArray<FCodexNiagaraObservationEmitter> Emitters;
    TSet<FString> MaterialPaths;
    int32 EnabledEmitterCount = 0;
    int32 StatelessEmitterCount = 0;
    int32 StatefulEmitterCount = 0;
    int32 RendererCount = 0;
    int32 FailedEmitterDataCount = 0;
    int32 InnerNiagaraEmitterCount = 0;
    int32 InnerStatelessEmitterCount = 0;
    int32 InnerRendererCount = 0;
    int32 SpawnParameterCount = 0;
    double AggregateSpawnRate = 0.0;
    FBox FixedBounds;
    bool bFixedBoundsValid = false;
    bool bZeroHandleInnerEmitterMismatch = false;
};

FString WriteJson(const TSharedRef<FJsonObject>& Object);

TSharedPtr<FJsonValue> StringValue(const FString& Value);

TSharedPtr<FJsonValue> NumberValue(const double Value);

TSharedPtr<FJsonValue> ObjectValue(const TSharedRef<FJsonObject>& Object);

bool IsTruthySetting(const FString& Value);

TArray<TSharedPtr<FJsonValue>> StringArray(const TArray<FString>& Values);

TArray<TSharedPtr<FJsonValue>> SingleStringArray(const FString& Value);

FString ShaderPlatformToString(const EShaderPlatform Value);

FString CollisionTraceFlagToString(const ECollisionTraceFlag Value);

FString AssetPath(const UObject* Asset);

TSharedRef<FJsonObject> ErrorObject(const FString& Domain, const FString& AssetPathText, const FString& Reason);

bool IsPowerOfTwo(const int32 Value);

bool IsFiniteVector(const FVector3f& Value);

bool IsFiniteVectorD(const FVector& Value);

bool IsFiniteVector2(const FVector2f& Value);

TArray<TSharedPtr<FJsonValue>> VectorArray(const FVector& Value);

TArray<TSharedPtr<FJsonValue>> QuatArray(const FQuat& Value);

TArray<TSharedPtr<FJsonValue>> LinearColorArray(const FLinearColor& Value);

TSharedRef<FJsonObject> TransformObject(const FTransform& Transform);

double Cross2D(const FVector2f& A, const FVector2f& B, const FVector2f& C);

double DistancePointSegment2D(const FVector2f& Point, const FVector2f& A, const FVector2f& B);

bool PointInTriangleStrict2D(const FVector2f& Point, const FVector2f& A, const FVector2f& B, const FVector2f& C, const double Epsilon);

bool SegmentsProperlyIntersect2D(
    const FVector2f& A0,
    const FVector2f& A1,
    const FVector2f& B0,
    const FVector2f& B1,
    const double Epsilon
);

bool TrianglesOverlapArea2D(const FCodexUvTriangle& A, const FCodexUvTriangle& B, const double Epsilon);

double TriangleDistance2D(const FCodexUvTriangle& A, const FCodexUvTriangle& B);

bool PointsNearlyEqual2D(const FVector2f& A, const FVector2f& B, const double Epsilon);

bool TrianglesShareUvEdge(const FCodexUvTriangle& A, const FCodexUvTriangle& B, const double Epsilon);

int32 FindParent(TArray<int32>& Parents, int32 Index);

void UnionParents(TArray<int32>& Parents, const int32 A, const int32 B);

FCodexUvChannelSummary BuildUvChannelSummary(
    const FMeshDescription& MeshDescription,
    const FStaticMeshConstAttributes& Attributes,
    const int32 ChannelIndex
);

void AddStaticMeshUvQuality(
    UStaticMesh* StaticMesh,
    FMeshDescription& MeshDescription,
    const FStaticMeshConstAttributes& Attributes,
    const TSharedRef<FJsonObject>& Object
);

void AddStaticMeshLodQuality(UStaticMesh* StaticMesh, const TSharedRef<FJsonObject>& Object);

bool SegmentIntersectsBox(const FVector& Start, const FVector& End, const FBox& Box);

TSharedRef<FJsonObject> BoxToJson(const FBox& Box);

void AddShapeBox(TArray<FBox>& ShapeBoxes, const FBox& Box);

TSharedRef<FJsonObject> BuildCollisionSweepTests(const TArray<FBox>& ShapeBoxes);

void AddStaticMeshCollisionQuality(UStaticMesh* StaticMesh, const TSharedRef<FJsonObject>& Object);

bool IsExpressionInputStruct(const FStructProperty* StructProperty);

TSharedRef<FJsonObject> BuildExpressionInputObject(const FStructProperty* StructProperty, const void* Container);

void AddExpressionInputs(const void* Container, const UClass* Class, TArray<TSharedPtr<FJsonValue>>& Inputs, int32& ConnectedCount);

int32 CountInnerMaterialExpressions(const UObject* Outer, TArray<TSharedPtr<FJsonValue>>& SampleNames);

int32 CollectInnerObjectSamples(const UObject* Outer, TArray<TSharedPtr<FJsonValue>>& SampleObjects);

int32 CountDeprecatedMaterialExpressions(const UMaterial* Material);

bool HasDeprecatedMaterialExpressionProperty();

TSharedRef<FJsonObject> BuildMaterialGraphObject(const UMaterial* Material);

TSharedRef<FJsonObject> BuildMaterialFunctionGraphObject(UMaterialFunctionInterface* FunctionInterface);

TSharedRef<FJsonObject> UnknownFieldObject(const FString& Reason);

void SetUnknownField(const TSharedRef<FJsonObject>& Object, const FString& FieldName, const FString& Reason);

bool TryExportPropertyText(const UObject* Asset, const FString& PropertyName, FString& OutValue);

void AddRawProperties(const UObject* Asset, const TArray<FString>& PropertyNames, const TSharedRef<FJsonObject>& Object);

void SetFirstAvailableProperty(
    const TSharedRef<FJsonObject>& Object,
    const UObject* Asset,
    const FString& OutputField,
    const TArray<FString>& CandidateProperties,
    const FString& UnknownReason
);

void AddSkeletalMeshWeightQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object);

void AddSkeletalMaterialSlotQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object);

void AddSkeletalBindPoseQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object);

void AddAnimationSequenceQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object);

FString BlueprintStatusToString(const EBlueprintStatus Status);

void AppendBlueprintGraphs(const TArray<TObjectPtr<UEdGraph>>& Graphs, const FString& Kind, TArray<TSharedPtr<FJsonValue>>& OutGraphs);

TArray<TSharedPtr<FJsonValue>> RigKeySampleArray(const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16);

TSharedRef<FJsonObject> RigKeySummaryObject(const TArray<FRigElementKey>& Keys, const int32 MaxSampleCount = 16);

TArray<TSharedPtr<FJsonValue>> RigControlDetailArray(URigHierarchy* Hierarchy, const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16);

FString SoftObjectPathString(const FSoftObjectPath& Path);

void AppendRigTransformSamples(
    URigHierarchy* Hierarchy,
    const TArray<FRigElementKey>& Keys,
    const FString& Phase,
    const FString& ElementSet,
    TArray<TSharedPtr<FJsonValue>>& OutSamples,
    int32& OutSampledTransformCount,
    int32& OutInvalidTransformCount,
    const int32 MaxSampleCount = 8);

TArray<FTransform> BuildReferenceSkeletonComponentTransformsForValidation(const FReferenceSkeleton& RefSkeleton);

double QuatAngularDistanceDegrees(const FQuat& A, const FQuat& B);

bool IsFiniteValidTransform(const FTransform& Transform);

bool IsPositiveScaleTransform(const FTransform& Transform);

void CompareTransforms(
    const FTransform& Expected,
    const FTransform& Actual,
    double& OutTranslationDelta,
    double& OutRotationDeltaDegrees,
    double& OutScaleDelta,
    bool& bOutMatches);

FTransform BuildVehicleWheelExpectedTransformForValidation(
    const FTransform& ReferenceGlobalTransform,
    const bool bFrontAxle,
    const double WheelRadiusCm,
    const double DriveDistanceCm,
    const double SteerDegrees);

bool ControlRigBlueprintHasShapeNameStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FString& ShapeName,
    FString& OutReason);

FString GetAssetMetadataValue(const UObject* Asset, const TCHAR* Key);

bool ImportTransformText(const FString& Text, FTransform& OutTransform);

FCodexControlRigExpectedSolve ReadControlRigExpectedSolveMetadata(const UObject* Asset);

bool TryParseMetadataDouble(const FString& Text, double& OutValue);

FCodexControlRigVehicleWheelSolve ReadControlRigVehicleWheelSolveMetadata(const UObject* Asset);

FCodexControlRigControlFixture ReadControlRigControlFixtureMetadata(const UObject* Asset);

void FillControlRigExpectedSetTransformGoldenPoseComparison(
    const FCodexControlRigExpectedSolve& Expected,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed);

void FillControlRigVehicleWheelGoldenPoseComparison(
    const FCodexControlRigVehicleWheelSolve& VehicleSolve,
    UControlRig* RigInstance,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed);

void FillControlRigNoOpGoldenPoseComparison(
    USkeletalMesh* PreviewMesh,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed);

FString TruncatedRigVMDefaultValue(const FString& Value);

TArray<TSharedPtr<FJsonValue>> RigVMPinPathArray(const TArray<URigVMPin*>& Pins, const int32 MaxItems);

TSharedRef<FJsonObject> RigVMPinObject(const URigVMPin* Pin);

TSharedRef<FJsonObject> ControlRigRigVMGraphReport(UControlRigBlueprint* ControlRigBlueprint);

void AddControlRigBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object);

void AddRapidIterationFloatParameters(
    UNiagaraScript* Script,
    const FString& ScriptRole,
    const FString& NameToken,
    TArray<TSharedPtr<FJsonValue>>& OutParameters,
    double& OutTotal,
    int32& OutCount);

void AddNiagaraSystemQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object);

TSharedRef<FJsonObject> Vector2DObject(const FVector2D& Value);

bool IsFiniteVector2D(const FVector2D& Value);

void AddWidgetNavigationRule(
    const FString& Direction,
    const FWidgetNavigationData& Data,
    TArray<TSharedPtr<FJsonValue>>& OutRules,
    int32& OutExplicitRuleCount
);

UWidgetTree* ResolveWidgetTreeArchetype(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass);

const FWidgetNavigationData* GetWidgetNavigationDataForDirection(const UWidgetNavigation* Navigation, const EUINavigation Direction);

FString WidgetNameForSlateWidget(const TArray<UWidget*>& Widgets, const TSharedPtr<SWidget>& SlateWidget);

void CollectWidgetAnimationAssets(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass, TArray<UWidgetAnimation*>& OutAnimations);

TSharedRef<FJsonObject> BuildWidgetMenuAnimationQuality(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass);

UWidget* ResolveRuntimeNavigationTarget(UWidgetTree* WidgetTree, const FWidgetNavigationData& NavigationData);

bool TryGetGamepadNavigationKey(const EUINavigation Direction, FKey& OutKey);

bool CodexWaitForPIEState(const bool bWantPlayWorld, const float TimeoutSeconds);

TSharedRef<FJsonObject> CodexRunWidgetRuntimeNavigationCheck(UObject* Asset, const FIntPoint DrawSize);

bool CodexIsUnsafeWidgetPIEViewportProbeEnabled();

TSharedRef<FJsonObject> CodexBuildWidgetPIEViewportInputQuarantineReport(UObject* Asset, const FIntPoint DrawSize);

TSharedRef<FJsonObject> CodexRunWidgetPIEViewportInputCheck(UObject* Asset, const FIntPoint DrawSize);

FString CodexSanitizeObservationFileName(const FString& Value);

TSharedRef<FJsonObject> CodexBuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName);

bool CodexSaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError);

void CodexDrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius);

void CodexDrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius = 1);

void CodexDrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color);

void CodexDrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius = 1);

FColor CodexStableObservationColor(const FString& Value);

bool CodexHasVisibleAlphaPixels(const FImageView& Image);

FCodexImageColorStats CodexMeasureImageColorStats(const FImageView& Image);

void CodexWriteImageColorStats(const TSharedRef<FJsonObject>& Image, const FCodexImageColorStats& Stats);

FCodexImageBrightStats CodexMeasureImageBrightStats(const FImageView& Image, const double LumaThreshold);

FCodexImageMagentaStats CodexMeasureImageMagentaStats(const FImageView& Image, const double MinimumLuma);

void CodexWriteImageMagentaStats(const TSharedRef<FJsonObject>& Image, const FCodexImageMagentaStats& Stats);

FCodexImageDeltaStats CodexMeasureImageDeltaStats(const FImageView& PreviousImage, const FImageView& CurrentImage, const double ChangedLumaThreshold);

FString CodexAudioPlayStateToString(const EAudioComponentPlayState PlayState);

TSharedRef<FJsonObject> CodexRunSoundWavePlaybackProbe(USoundWave* SoundWave);

TSharedRef<FJsonObject> CodexRenderSoundLivePlaybackProbeImage(
    USoundWave* SoundWave,
    const FString& OutputDir,
    TSharedPtr<FJsonObject>& OutPlaybackProbe);

bool CodexIsBlankPreviewImage(const FImageView& Image);

bool CodexRenderThumbnailImage(UObject* Asset, const uint32 ThumbnailSize, FImage& OutImage, FString& OutError);

UMaterialInterface* CodexBuildMaterialThumbnailRenderTarget(UMaterialInterface* Material, UMaterialInstanceConstant*& OutProxy);

FString CodexDescribeThumbnailPrimitive(const EThumbnailPrimType PrimitiveType);

FString CodexDescribeMaterialPreviewPrimitive(UMaterialInterface* Material);

bool CodexRenderMaterialPreviewSceneImage(UMaterialInterface* Material, const uint32 ImageSize, FImage& OutImage, FString& OutError);

TSharedRef<FJsonObject> CodexRenderMaterialPreviewScene(UMaterialInterface* MaterialInterface, const FString& OutputDir);

USkeletalMesh* CodexResolveAnimationThumbnailMesh(UAnimSequence* Sequence, FString& OutResolution);

bool CodexRenderAnimationPreviewSceneImage(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    const uint32 ImageSize,
    FImage& OutImage,
    FString& OutError);

TSharedRef<FJsonObject> CodexRenderAnimationPreviewSceneFrame(
    UAnimSequence* Sequence,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& SampleName);

TSharedRef<FJsonObject> CodexRenderAnimationEditorThumbnail(UAnimSequence* Sequence, const FString& OutputDir);

FColor CodexMaterialExpressionClassColor(const UMaterialExpression* Expression);

const FExpressionInput* CodexTryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container);

void CodexAppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FCodexMaterialObservationEdge>& OutEdges);

void CodexAppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FCodexMaterialObservationEdge>& OutEdges);

TSharedRef<FJsonObject> CodexRenderMaterialPreviewThumbnail(
    UMaterialInterface* ObservedMaterial,
    UMaterialInterface* PreviewMaterial,
    const FString& OutputDir,
    const FString& ViewName,
    const FString& FileSuffix);

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParentPreviewComparison(UMaterialInterface* MaterialInterface, const FString& OutputDir);

TSharedRef<FJsonObject> CodexRenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir);

TSharedRef<FJsonObject> CodexRenderMaterialFunctionGraphSummary(UMaterialFunctionInterface* FunctionInterface, const FString& OutputDir);

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir);

void CodexAccumulateNiagaraRendererMaterials(
    const UNiagaraRendererProperties* Renderer,
    FCodexNiagaraObservationStats& Stats,
    TSet<FString>& EmitterMaterialPaths);

FCodexNiagaraObservationStats CodexCollectNiagaraObservationStats(UNiagaraSystem* NiagaraSystem);

TSharedRef<FJsonObject> CodexRenderNiagaraSystemSummary(UNiagaraSystem* NiagaraSystem, const FString& OutputDir);

TSharedRef<FJsonObject> CodexRenderNiagaraActualVisualFrames(
    UNiagaraSystem* NiagaraSystem,
    const FString& OutputDir,
    TArray<TSharedPtr<FJsonValue>>& Images);

TSharedRef<FJsonObject> CodexRenderWidgetPreviewImage(UObject* Asset, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName);

TSharedRef<FJsonObject> CodexRenderWidgetAnimationFrameImage(
    UObject* Asset,
    const FString& OutputDir,
    UUserWidget* Instance,
    const TSharedRef<SWidget>& SlateWidget,
    const FIntPoint DrawSize,
    const FString& ViewName,
    const FString& StateName,
    UWidgetAnimation* Animation,
    UWidget* BoundWidget,
    const float TimeSeconds,
    const float BoundWidgetRenderOpacity);

TSharedRef<FJsonObject> CodexRunWidgetAnimationStateCheck(UObject* Asset, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& OutImages);

void AddWidgetBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object);

TSharedRef<FJsonObject> BuildDomainReflectionReport(
    const FString& Domain,
    UObject* Asset,
    const TArray<FString>& RawPropertyNames
);

bool CodexWriteJsonFile(const FString& Path, const TSharedRef<FJsonObject>& Object);

bool CodexReadJsonFile(const FString& Path, TSharedPtr<FJsonObject>& OutObject, FString& OutError);

void CodexAddIssue(
    TArray<TSharedPtr<FJsonValue>>& OutIssues,
    const FString& Severity,
    const FString& Code,
    const FString& Message,
    const FString& Operation = FString());

FString CodexNormalizePackageName(const FString& AssetPath);

FString CodexPackageNameToObjectPath(const FString& PackageName);

FAssetData CodexResolveAssetData(IAssetRegistry& AssetRegistry, const FString& AssetPath);

UObject* CodexLoadAssetFromPath(IAssetRegistry& AssetRegistry, const FString& AssetPath, FAssetData& OutAssetData);

UTexture2D* CodexLoadTexture2DFromPath(const FString& AssetPath, FString& OutFailureReason);

UStaticMesh* CodexLoadStaticMeshFromPath(const FString& AssetPath, FString& OutFailureReason);

bool CodexResolveAuthorAssetPath(const FString& InputAssetPath, FString& OutPackageName, FString& OutAssetName, FString& OutFailureReason);

bool CodexPrepareAuthorPackage(
    const FString& AssetPathText,
    const bool bReplaceExisting,
    const UClass* ExpectedClass,
    UPackage*& OutPackage,
    UObject*& OutExistingObject,
    FString& OutPackageName,
    FString& OutAssetName,
    FString& OutFailureReason);

bool CodexMoveExistingObjectAsideForReplacement(UObject* ExistingObject, const FString& AssetName, FString& OutFailureReason);

bool CodexTryReadLinearColorArray(const TArray<TSharedPtr<FJsonValue>>& Values, FLinearColor& OutColor, FString& OutFailureReason);

bool CodexTryReadLinearColorValue(const TSharedPtr<FJsonValue>& Value, FLinearColor& OutColor, FString& OutFailureReason);

bool CodexTryReadLinearColorField(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutColor, FString& OutFailureReason);

bool CodexTryReadVector3Field(const TSharedPtr<FJsonObject>& Object, const FString& FieldName, FLinearColor& OutVector, FString& OutFailureReason);

bool CodexExpressionCollectionContains(FMaterialExpressionCollection& Collection, UMaterialExpression* Expression);

void CodexEnsureExpressionInCollections(UMaterial* Material, UMaterialExpression* Expression);

UMaterialExpressionVectorParameter* CodexAddVectorParameterExpression(UMaterial* Material, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y);

UMaterialExpressionScalarParameter* CodexAddScalarParameterExpression(UMaterial* Material, const FName ParameterName, const float Value, const int32 X, const int32 Y);

UMaterialExpressionTextureSampleParameter2D* CodexAddTextureParameterExpression(
    UMaterial* Material,
    const FName ParameterName,
    UTexture2D* Texture,
    const EMaterialSamplerType SamplerType,
    const int32 X,
    const int32 Y);

UMaterialExpressionMultiply* CodexAddMultiplyExpression(UMaterial* Material, const int32 X, const int32 Y);

UMaterialExpressionComponentMask* CodexAddComponentMaskExpression(
    UMaterial* Material,
    const bool bR,
    const bool bG,
    const bool bB,
    const bool bA,
    const int32 X,
    const int32 Y);

void CodexConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression, const int32 OutputIndex = 0);

void CodexClearExpressionInput(FExpressionInput& Input);

void CodexClearMaterialInput(FColorMaterialInput& Input);

void CodexClearMaterialInput(FScalarMaterialInput& Input);

void CodexClearMaterialInput(FVectorMaterialInput& Input);

void CodexClearMaterialInput(FVector2MaterialInput& Input);

void CodexClearMaterialInput(FShadingModelMaterialInput& Input);

void CodexClearMaterialInput(FSubstrateMaterialInput& Input);

void CodexClearMaterialInput(FMaterialAttributesInput& Input);

void CodexClearMaterialRootInputs(UMaterialEditorOnlyData* EditorOnly);

void CodexResetAuthoredMaterialGraph(UMaterial* Material);

bool CodexSaveAuthoredAssetPackage(UObject* AuthoredAsset);

void CodexFinalizeMaterialEdit(UMaterial* Material);

bool CodexTryParseMaterialBlendMode(FString Value, EBlendMode& OutBlendMode);

bool CodexTryParseMaterialShadingModel(FString Value, EMaterialShadingModel& OutShadingModel);

bool CodexTryParseMaterialFunctionKind(FString Value, FString& OutKind);

UMaterialExpressionVectorParameter* CodexAddFunctionVectorParameterExpression(UMaterialFunction* Function, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y);

UMaterialExpressionScalarParameter* CodexAddFunctionScalarParameterExpression(UMaterialFunction* Function, const FName ParameterName, const float Value, const int32 X, const int32 Y);

UMaterialExpressionFunctionInput* CodexAddFunctionInputExpression(
    UMaterialFunction* Function,
    const FName InputName,
    const EFunctionInputType InputType,
    const FVector4f PreviewValue,
    const int32 SortPriority,
    const EBlendInputRelevance BlendInputRelevance,
    const int32 X,
    const int32 Y);

UMaterialExpressionFunctionOutput* CodexAddFunctionOutputExpression(
    UMaterialFunction* Function,
    const FName OutputName,
    const int32 SortPriority,
    const int32 X,
    const int32 Y);

UMaterialExpressionMultiply* CodexAddFunctionMultiplyExpression(UMaterialFunction* Function, const int32 X, const int32 Y);

bool CodexSetDeprecatedObjectArrayProperty(
    UObject* Owner,
    const FName PropertyName,
    const TArray<UObject*>& Objects,
    FString& OutFailureReason);

void CodexAssignMaterialFunctionExpressionOwners(UMaterialFunction* Function);

bool CodexMirrorMaterialFunctionGraphForPackageSave(UMaterialFunction* Function, FString& OutFailureReason);

bool CodexFinalizeMaterialFunctionEdit(UMaterialFunction* Function, FString& OutFailureReason);

bool CodexBuildDefaultMaterialFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor Tint,
    const double Scale,
    FString& OutFailureReason);

bool CodexBuildMaterialLayerFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor BaseColor,
    const double Roughness,
    const double Metallic,
    FString& OutFailureReason);

bool CodexBuildMaterialLayerBlendFunctionGraph(UMaterialFunction* Function, const double Alpha, FString& OutFailureReason);

UMaterialFunction* CodexAuthorMaterialFunctionAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

UMaterial* CodexAuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

UMaterialInstanceConstant* CodexAuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason);

UMaterialInterface* CodexResolveNiagaraRendererMaterial(const FString& RendererMaterialPath, FString& OutFailureReason);

UNiagaraStatelessEmitterTemplate* CodexResolveDefaultStatelessEmitterTemplate(FString& OutFailureReason);

void CodexSetRange(FNiagaraDistributionRangeVector2& Distribution, const FVector2f& MinValue, const FVector2f& MaxValue);

void CodexSetRange(FNiagaraDistributionRangeVector3& Distribution, const FVector3f& MinValue, const FVector3f& MaxValue);

bool CodexConfigureMagentaTrailEmitter(UNiagaraStatelessEmitter* StatelessEmitter, const bool bSparkEmitter, FString& OutFailureReason);

bool CodexAddStatelessSpriteEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason);

bool CodexAddStatelessMeshEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    UStaticMesh* ParticleMesh,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason);

UNiagaraSystem* CodexAuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason);

void CodexAddAuthoredOperationRecord(
    TArray<TSharedPtr<FJsonValue>>& Operations,
    const FString& OperationName,
    UObject* Asset,
    const bool bSaved);

template <typename EnumType>
FString EnumToString(const EnumType Value)
{
    if (const UEnum* Enum = StaticEnum<EnumType>())
    {
        return Enum->GetNameStringByValue(static_cast<int64>(Value));
    }
    return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
}

template <typename TModule>
TModule* CodexGetMutableStatelessModule(UNiagaraStatelessEmitter* StatelessEmitter)
{
    return IsValid(StatelessEmitter)
        ? Cast<TModule>(StatelessEmitter->GetModule(TModule::StaticClass()))
        : nullptr;
}

} // namespace CodexAssetAutomation::BPLibraryPrivate
