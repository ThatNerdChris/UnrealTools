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

namespace
{
FString WriteJson(const TSharedRef<FJsonObject>& Object)
{
    FString Output;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
    FJsonSerializer::Serialize(Object, Writer);
    return Output;
}

TSharedPtr<FJsonValue> StringValue(const FString& Value)
{
    return MakeShared<FJsonValueString>(Value);
}

TSharedPtr<FJsonValue> NumberValue(const double Value)
{
    return MakeShared<FJsonValueNumber>(Value);
}

TSharedPtr<FJsonValue> ObjectValue(const TSharedRef<FJsonObject>& Object)
{
    return MakeShared<FJsonValueObject>(Object);
}

bool IsTruthySetting(const FString& Value)
{
    const FString Normalized = Value.TrimStartAndEnd();
    return Normalized == TEXT("1")
        || Normalized.Equals(TEXT("true"), ESearchCase::IgnoreCase)
        || Normalized.Equals(TEXT("yes"), ESearchCase::IgnoreCase)
        || Normalized.Equals(TEXT("on"), ESearchCase::IgnoreCase);
}

TArray<TSharedPtr<FJsonValue>> StringArray(const TArray<FString>& Values)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(Values.Num());
    for (const FString& Value : Values)
    {
        Output.Add(StringValue(Value));
    }
    return Output;
}

TArray<TSharedPtr<FJsonValue>> SingleStringArray(const FString& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Add(StringValue(Value));
    return Output;
}

template <typename EnumType>
FString EnumToString(const EnumType Value)
{
    if (const UEnum* Enum = StaticEnum<EnumType>())
    {
        return Enum->GetNameStringByValue(static_cast<int64>(Value));
    }
    return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
}

FString ShaderPlatformToString(const EShaderPlatform Value)
{
    return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
}

FString CollisionTraceFlagToString(const ECollisionTraceFlag Value)
{
    switch (Value)
    {
    case CTF_UseDefault:
        return TEXT("CTF_UseDefault");
    case CTF_UseSimpleAndComplex:
        return TEXT("CTF_UseSimpleAndComplex");
    case CTF_UseSimpleAsComplex:
        return TEXT("CTF_UseSimpleAsComplex");
    case CTF_UseComplexAsSimple:
        return TEXT("CTF_UseComplexAsSimple");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString AssetPath(const UObject* Asset)
{
    return IsValid(Asset) ? Asset->GetPathName() : FString();
}

TSharedRef<FJsonObject> ErrorObject(const FString& Domain, const FString& AssetPathText, const FString& Reason)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), Domain);
    Object->SetStringField(TEXT("asset_path"), AssetPathText);
    Object->SetStringField(TEXT("status"), TEXT("unknown"));
    Object->SetBoolField(TEXT("ready"), false);
    Object->SetArrayField(TEXT("errors"), SingleStringArray(Reason));
    return Object;
}

TSharedRef<FJsonObject> UnknownFieldObject(const FString& Reason);
void SetUnknownField(const TSharedRef<FJsonObject>& Object, const FString& FieldName, const FString& Reason);

bool IsPowerOfTwo(const int32 Value)
{
    return Value > 0 && (Value & (Value - 1)) == 0;
}

bool IsFiniteVector(const FVector3f& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsFiniteVectorD(const FVector& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y) && FMath::IsFinite(Value.Z);
}

bool IsFiniteVector2(const FVector2f& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y);
}

TArray<TSharedPtr<FJsonValue>> VectorArray(const FVector& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(3);
    Output.Add(NumberValue(Value.X));
    Output.Add(NumberValue(Value.Y));
    Output.Add(NumberValue(Value.Z));
    return Output;
}

TArray<TSharedPtr<FJsonValue>> QuatArray(const FQuat& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(4);
    Output.Add(NumberValue(Value.X));
    Output.Add(NumberValue(Value.Y));
    Output.Add(NumberValue(Value.Z));
    Output.Add(NumberValue(Value.W));
    return Output;
}

TArray<TSharedPtr<FJsonValue>> LinearColorArray(const FLinearColor& Value)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    Output.Reserve(4);
    Output.Add(NumberValue(Value.R));
    Output.Add(NumberValue(Value.G));
    Output.Add(NumberValue(Value.B));
    Output.Add(NumberValue(Value.A));
    return Output;
}

TSharedRef<FJsonObject> TransformObject(const FTransform& Transform)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetArrayField(TEXT("translation"), VectorArray(Transform.GetLocation()));
    Object->SetArrayField(TEXT("rotation_quat"), QuatArray(Transform.GetRotation()));
    Object->SetArrayField(TEXT("scale"), VectorArray(Transform.GetScale3D()));
    Object->SetBoolField(TEXT("contains_nan"), Transform.ContainsNaN());
    Object->SetBoolField(TEXT("is_valid"), Transform.IsValid());
    return Object;
}

double Cross2D(const FVector2f& A, const FVector2f& B, const FVector2f& C)
{
    return static_cast<double>(B.X - A.X) * static_cast<double>(C.Y - A.Y)
        - static_cast<double>(B.Y - A.Y) * static_cast<double>(C.X - A.X);
}

double DistancePointSegment2D(const FVector2f& Point, const FVector2f& A, const FVector2f& B)
{
    const double ABx = static_cast<double>(B.X - A.X);
    const double ABy = static_cast<double>(B.Y - A.Y);
    const double APx = static_cast<double>(Point.X - A.X);
    const double APy = static_cast<double>(Point.Y - A.Y);
    const double LengthSquared = ABx * ABx + ABy * ABy;
    if (LengthSquared <= UE_SMALL_NUMBER)
    {
        const double Dx = static_cast<double>(Point.X - A.X);
        const double Dy = static_cast<double>(Point.Y - A.Y);
        return FMath::Sqrt(Dx * Dx + Dy * Dy);
    }
    const double T = FMath::Clamp((APx * ABx + APy * ABy) / LengthSquared, 0.0, 1.0);
    const double ClosestX = static_cast<double>(A.X) + T * ABx;
    const double ClosestY = static_cast<double>(A.Y) + T * ABy;
    const double Dx = static_cast<double>(Point.X) - ClosestX;
    const double Dy = static_cast<double>(Point.Y) - ClosestY;
    return FMath::Sqrt(Dx * Dx + Dy * Dy);
}

bool PointInTriangleStrict2D(const FVector2f& Point, const FVector2f& A, const FVector2f& B, const FVector2f& C, const double Epsilon)
{
    const double C0 = Cross2D(A, B, Point);
    const double C1 = Cross2D(B, C, Point);
    const double C2 = Cross2D(C, A, Point);
    return (C0 > Epsilon && C1 > Epsilon && C2 > Epsilon)
        || (C0 < -Epsilon && C1 < -Epsilon && C2 < -Epsilon);
}

bool SegmentsProperlyIntersect2D(
    const FVector2f& A0,
    const FVector2f& A1,
    const FVector2f& B0,
    const FVector2f& B1,
    const double Epsilon
)
{
    const double A = Cross2D(A0, A1, B0);
    const double B = Cross2D(A0, A1, B1);
    const double C = Cross2D(B0, B1, A0);
    const double D = Cross2D(B0, B1, A1);
    return ((A > Epsilon && B < -Epsilon) || (A < -Epsilon && B > Epsilon))
        && ((C > Epsilon && D < -Epsilon) || (C < -Epsilon && D > Epsilon));
}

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

bool TrianglesOverlapArea2D(const FCodexUvTriangle& A, const FCodexUvTriangle& B, const double Epsilon)
{
    const FVector2f ATri[3] = {A.Uv0, A.Uv1, A.Uv2};
    const FVector2f BTri[3] = {B.Uv0, B.Uv1, B.Uv2};
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector2f A0 = ATri[I];
        const FVector2f A1 = ATri[(I + 1) % 3];
        for (int32 J = 0; J < 3; ++J)
        {
            if (SegmentsProperlyIntersect2D(A0, A1, BTri[J], BTri[(J + 1) % 3], Epsilon))
            {
                return true;
            }
        }
    }
    const FVector2f ACentroid((A.Uv0.X + A.Uv1.X + A.Uv2.X) / 3.0f, (A.Uv0.Y + A.Uv1.Y + A.Uv2.Y) / 3.0f);
    const FVector2f BCentroid((B.Uv0.X + B.Uv1.X + B.Uv2.X) / 3.0f, (B.Uv0.Y + B.Uv1.Y + B.Uv2.Y) / 3.0f);
    return PointInTriangleStrict2D(ACentroid, B.Uv0, B.Uv1, B.Uv2, Epsilon)
        || PointInTriangleStrict2D(BCentroid, A.Uv0, A.Uv1, A.Uv2, Epsilon);
}

double TriangleDistance2D(const FCodexUvTriangle& A, const FCodexUvTriangle& B)
{
    const FVector2f ATri[3] = {A.Uv0, A.Uv1, A.Uv2};
    const FVector2f BTri[3] = {B.Uv0, B.Uv1, B.Uv2};
    double MinDistance = TNumericLimits<double>::Max();
    for (int32 I = 0; I < 3; ++I)
    {
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(ATri[I], BTri[0], BTri[1]));
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(ATri[I], BTri[1], BTri[2]));
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(ATri[I], BTri[2], BTri[0]));
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(BTri[I], ATri[0], ATri[1]));
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(BTri[I], ATri[1], ATri[2]));
        MinDistance = FMath::Min(MinDistance, DistancePointSegment2D(BTri[I], ATri[2], ATri[0]));
    }
    return MinDistance;
}

bool PointsNearlyEqual2D(const FVector2f& A, const FVector2f& B, const double Epsilon)
{
    return FMath::Abs(static_cast<double>(A.X - B.X)) <= Epsilon
        && FMath::Abs(static_cast<double>(A.Y - B.Y)) <= Epsilon;
}

bool TrianglesShareUvEdge(const FCodexUvTriangle& A, const FCodexUvTriangle& B, const double Epsilon)
{
    const FVector2f ATri[3] = {A.Uv0, A.Uv1, A.Uv2};
    const FVector2f BTri[3] = {B.Uv0, B.Uv1, B.Uv2};
    int32 SharedPointCount = 0;
    bool bMatchedA[3] = {false, false, false};
    bool bMatchedB[3] = {false, false, false};
    for (int32 I = 0; I < 3; ++I)
    {
        for (int32 J = 0; J < 3; ++J)
        {
            if (!bMatchedA[I] && !bMatchedB[J] && PointsNearlyEqual2D(ATri[I], BTri[J], Epsilon))
            {
                bMatchedA[I] = true;
                bMatchedB[J] = true;
                ++SharedPointCount;
                break;
            }
        }
    }
    return SharedPointCount >= 2;
}

int32 FindParent(TArray<int32>& Parents, int32 Index)
{
    while (Parents.IsValidIndex(Index) && Parents[Index] != Index)
    {
        Parents[Index] = Parents[Parents[Index]];
        Index = Parents[Index];
    }
    return Index;
}

void UnionParents(TArray<int32>& Parents, const int32 A, const int32 B)
{
    const int32 RootA = FindParent(Parents, A);
    const int32 RootB = FindParent(Parents, B);
    if (RootA != RootB && Parents.IsValidIndex(RootA))
    {
        Parents[RootA] = RootB;
    }
}

FCodexUvChannelSummary BuildUvChannelSummary(
    const FMeshDescription& MeshDescription,
    const FStaticMeshConstAttributes& Attributes,
    const int32 ChannelIndex
)
{
    constexpr double Epsilon = 1.0e-6;
    constexpr int64 MaxPairChecks = 250000;

    FCodexUvChannelSummary Summary;
    Summary.Json = MakeShared<FJsonObject>();
    Summary.Padding = MakeShared<FJsonObject>();
    Summary.TexelDensity = MakeShared<FJsonObject>();

    Summary.Json->SetNumberField(TEXT("channel"), ChannelIndex);
    const auto UVs = Attributes.GetVertexInstanceUVs();
    if (ChannelIndex < 0 || ChannelIndex >= UVs.GetNumChannels())
    {
        Summary.Json->SetStringField(TEXT("status"), TEXT("unknown"));
        Summary.Json->SetStringField(TEXT("reason"), TEXT("UV channel is unavailable"));
        Summary.Padding->SetStringField(TEXT("status"), TEXT("unknown"));
        Summary.Padding->SetStringField(TEXT("reason"), TEXT("UV channel is unavailable"));
        Summary.TexelDensity->SetStringField(TEXT("status"), TEXT("unknown"));
        Summary.TexelDensity->SetStringField(TEXT("reason"), TEXT("UV channel is unavailable"));
        return Summary;
    }

    TArray<FCodexUvTriangle> Triangles;
    Triangles.Reserve(MeshDescription.Triangles().Num());
    double TotalUvArea = 0.0;
    double TotalSurfaceArea = 0.0;
    int32 DegenerateUvTriangleCount = 0;
    int32 OutOfBoundsTriangleCount = 0;

    for (const FTriangleID TriangleID : MeshDescription.Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription.GetTriangleVertexInstances(TriangleID);
        const TArrayView<const FVertexID> Vertices = MeshDescription.GetTriangleVertices(TriangleID);
        if (VertexInstances.Num() < 3 || Vertices.Num() < 3)
        {
            continue;
        }

        FCodexUvTriangle Triangle;
        Triangle.Index = TriangleID.GetValue();
        Triangle.Uv0 = UVs.Get(VertexInstances[0], ChannelIndex);
        Triangle.Uv1 = UVs.Get(VertexInstances[1], ChannelIndex);
        Triangle.Uv2 = UVs.Get(VertexInstances[2], ChannelIndex);
        Triangle.UvArea = FMath::Abs(Cross2D(Triangle.Uv0, Triangle.Uv1, Triangle.Uv2)) * 0.5;
        Triangle.bDegenerateUv = Triangle.UvArea <= Epsilon
            || !IsFiniteVector2(Triangle.Uv0)
            || !IsFiniteVector2(Triangle.Uv1)
            || !IsFiniteVector2(Triangle.Uv2);
        Triangle.bOutOfBounds =
            Triangle.Uv0.X < -Epsilon || Triangle.Uv0.X > 1.0 + Epsilon || Triangle.Uv0.Y < -Epsilon || Triangle.Uv0.Y > 1.0 + Epsilon
            || Triangle.Uv1.X < -Epsilon || Triangle.Uv1.X > 1.0 + Epsilon || Triangle.Uv1.Y < -Epsilon || Triangle.Uv1.Y > 1.0 + Epsilon
            || Triangle.Uv2.X < -Epsilon || Triangle.Uv2.X > 1.0 + Epsilon || Triangle.Uv2.Y < -Epsilon || Triangle.Uv2.Y > 1.0 + Epsilon;

        const FVector3f P0 = MeshDescription.GetVertexPosition(Vertices[0]);
        const FVector3f P1 = MeshDescription.GetVertexPosition(Vertices[1]);
        const FVector3f P2 = MeshDescription.GetVertexPosition(Vertices[2]);
        Triangle.SurfaceArea = FVector3f::CrossProduct(P2 - P0, P1 - P0).Size() * 0.5;

        if (Triangle.bDegenerateUv)
        {
            ++DegenerateUvTriangleCount;
        }
        if (Triangle.bOutOfBounds)
        {
            ++OutOfBoundsTriangleCount;
        }
        TotalUvArea += Triangle.UvArea;
        TotalSurfaceArea += Triangle.SurfaceArea;
        Triangles.Add(Triangle);
    }

    const int64 PairCount = static_cast<int64>(Triangles.Num()) * static_cast<int64>(FMath::Max(0, Triangles.Num() - 1)) / 2;
    const bool bPairAnalysisComplete = PairCount <= MaxPairChecks;
    int32 OverlappingPairCount = 0;
    int32 InterIslandPairCount = 0;
    int32 UvIslandCount = 0;
    double MinPadding = TNumericLimits<double>::Max();
    if (bPairAnalysisComplete)
    {
        TArray<int32> Parents;
        Parents.Reserve(Triangles.Num());
        for (int32 I = 0; I < Triangles.Num(); ++I)
        {
            Parents.Add(I);
        }
        for (int32 I = 0; I < Triangles.Num(); ++I)
        {
            if (Triangles[I].bDegenerateUv)
            {
                continue;
            }
            for (int32 J = I + 1; J < Triangles.Num(); ++J)
            {
                if (Triangles[J].bDegenerateUv)
                {
                    continue;
                }
                if (TrianglesShareUvEdge(Triangles[I], Triangles[J], Epsilon))
                {
                    UnionParents(Parents, I, J);
                }
            }
        }

        TSet<int32> IslandRoots;
        for (int32 I = 0; I < Triangles.Num(); ++I)
        {
            if (!Triangles[I].bDegenerateUv)
            {
                IslandRoots.Add(FindParent(Parents, I));
            }
        }
        UvIslandCount = IslandRoots.Num();

        for (int32 I = 0; I < Triangles.Num(); ++I)
        {
            if (Triangles[I].bDegenerateUv)
            {
                continue;
            }
            for (int32 J = I + 1; J < Triangles.Num(); ++J)
            {
                if (Triangles[J].bDegenerateUv)
                {
                    continue;
                }
                if (TrianglesOverlapArea2D(Triangles[I], Triangles[J], Epsilon))
                {
                    ++OverlappingPairCount;
                    MinPadding = 0.0;
                }
                else if (FindParent(Parents, I) != FindParent(Parents, J))
                {
                    ++InterIslandPairCount;
                    MinPadding = FMath::Min(MinPadding, TriangleDistance2D(Triangles[I], Triangles[J]));
                }
            }
        }
    }

    Summary.Json->SetStringField(TEXT("status"), bPairAnalysisComplete ? TEXT("checked") : TEXT("partial_pair_limit"));
    Summary.Json->SetNumberField(TEXT("triangle_count"), Triangles.Num());
    Summary.Json->SetNumberField(TEXT("pair_count"), PairCount);
    Summary.Json->SetNumberField(TEXT("pair_check_limit"), MaxPairChecks);
    Summary.Json->SetNumberField(TEXT("degenerate_uv_triangle_count"), DegenerateUvTriangleCount);
    Summary.Json->SetNumberField(TEXT("out_of_bounds_triangle_count"), OutOfBoundsTriangleCount);
    Summary.Json->SetNumberField(TEXT("total_uv_area"), TotalUvArea);
    Summary.Json->SetNumberField(TEXT("total_surface_area"), TotalSurfaceArea);
    Summary.Json->SetNumberField(TEXT("uv_island_count"), UvIslandCount);
    Summary.bOutOfBounds = OutOfBoundsTriangleCount > 0;
    Summary.Json->SetBoolField(TEXT("out_of_bounds"), Summary.bOutOfBounds);

    if (bPairAnalysisComplete)
    {
        Summary.bOverlapKnown = true;
        Summary.bOverlap = OverlappingPairCount > 0;
        Summary.Json->SetBoolField(TEXT("overlap"), Summary.bOverlap);
        Summary.Json->SetNumberField(TEXT("overlapping_pair_count"), OverlappingPairCount);

        Summary.bPaddingKnown = true;
        Summary.Padding->SetStringField(TEXT("status"), TEXT("checked"));
        Summary.Padding->SetStringField(TEXT("metric"), TEXT("minimum_inter_island_uv_triangle_gap"));
        Summary.Padding->SetNumberField(TEXT("minimum_normalized_gap"), MinPadding == TNumericLimits<double>::Max() ? 0.0 : MinPadding);
        Summary.Padding->SetNumberField(TEXT("pair_count"), PairCount);
        Summary.Padding->SetNumberField(TEXT("inter_island_pair_count"), InterIslandPairCount);
        Summary.Padding->SetNumberField(TEXT("uv_island_count"), UvIslandCount);
    }
    else
    {
        Summary.Json->SetStringField(TEXT("overlap"), TEXT("unknown"));
        Summary.Json->SetNumberField(TEXT("overlapping_pair_count"), -1);
        Summary.Padding->SetStringField(TEXT("status"), TEXT("unknown"));
        Summary.Padding->SetStringField(TEXT("reason"), TEXT("UV pair analysis exceeded deterministic pair-check limit"));
        Summary.Padding->SetNumberField(TEXT("pair_count"), PairCount);
        Summary.Padding->SetNumberField(TEXT("pair_check_limit"), MaxPairChecks);
    }
    Summary.Json->SetObjectField(TEXT("padding"), Summary.Padding);

    if (TotalSurfaceArea > UE_SMALL_NUMBER && TotalUvArea >= 0.0)
    {
        Summary.bTexelDensityKnown = true;
        Summary.TexelDensity->SetStringField(TEXT("status"), TEXT("checked"));
        Summary.TexelDensity->SetStringField(TEXT("basis"), TEXT("normalized_uv_area_per_surface_unit"));
        Summary.TexelDensity->SetNumberField(TEXT("uv_area"), TotalUvArea);
        Summary.TexelDensity->SetNumberField(TEXT("surface_area"), TotalSurfaceArea);
        Summary.TexelDensity->SetNumberField(TEXT("normalized_density"), FMath::Sqrt(TotalUvArea / TotalSurfaceArea));
    }
    else
    {
        Summary.TexelDensity->SetStringField(TEXT("status"), TEXT("unknown"));
        Summary.TexelDensity->SetStringField(TEXT("reason"), TEXT("surface area was unavailable or zero"));
    }
    Summary.Json->SetObjectField(TEXT("texel_density"), Summary.TexelDensity);
    return Summary;
}

void AddStaticMeshUvQuality(
    UStaticMesh* StaticMesh,
    FMeshDescription& MeshDescription,
    const FStaticMeshConstAttributes& Attributes,
    const TSharedRef<FJsonObject>& Object
)
{
    const auto UVs = Attributes.GetVertexInstanceUVs();
    const int32 ChannelCount = UVs.GetNumChannels();
    TArray<TSharedPtr<FJsonValue>> ChannelReports;
    ChannelReports.Reserve(ChannelCount);

    TMap<int32, FCodexUvChannelSummary> Summaries;
    for (int32 ChannelIndex = 0; ChannelIndex < ChannelCount; ++ChannelIndex)
    {
        FCodexUvChannelSummary Summary = BuildUvChannelSummary(MeshDescription, Attributes, ChannelIndex);
        ChannelReports.Add(ObjectValue(Summary.Json.ToSharedRef()));
        Summaries.Add(ChannelIndex, Summary);
    }

    TSharedRef<FJsonObject> UvAnalysis = MakeShared<FJsonObject>();
    UvAnalysis->SetStringField(TEXT("status"), ChannelCount > 0 ? TEXT("checked") : TEXT("unknown"));
    UvAnalysis->SetNumberField(TEXT("channel_count"), ChannelCount);
    UvAnalysis->SetArrayField(TEXT("channels"), ChannelReports);
    Object->SetObjectField(TEXT("uv_analysis"), UvAnalysis);

    if (FCodexUvChannelSummary* Primary = Summaries.Find(0))
    {
        if (Primary->bOverlapKnown)
        {
            Object->SetBoolField(TEXT("overlap"), Primary->bOverlap);
        }
        else
        {
            SetUnknownField(Object, TEXT("overlap"), TEXT("UV0 overlap analysis exceeded deterministic limits"));
        }
        Object->SetBoolField(TEXT("out_of_bounds"), Primary->bOutOfBounds);
        Object->SetObjectField(TEXT("padding"), Primary->Padding.ToSharedRef());
        Object->SetObjectField(TEXT("texel_density"), Primary->TexelDensity.ToSharedRef());
    }
    else
    {
        SetUnknownField(Object, TEXT("overlap"), TEXT("UV0 is unavailable"));
        SetUnknownField(Object, TEXT("out_of_bounds"), TEXT("UV0 is unavailable"));
        SetUnknownField(Object, TEXT("padding"), TEXT("UV0 is unavailable"));
        SetUnknownField(Object, TEXT("texel_density"), TEXT("UV0 is unavailable"));
    }

    const int32 LightmapChannel = StaticMesh->GetLightMapCoordinateIndex();
    if (FCodexUvChannelSummary* LightmapSummary = Summaries.Find(LightmapChannel))
    {
        LightmapSummary->Json->SetBoolField(TEXT("configured_lightmap_channel"), true);
        if (LightmapSummary->bOverlapKnown)
        {
            Object->SetBoolField(TEXT("lightmap_overlap"), LightmapSummary->bOverlap);
        }
        else
        {
            SetUnknownField(Object, TEXT("lightmap_overlap"), TEXT("Lightmap UV overlap analysis exceeded deterministic limits"));
        }
        Object->SetObjectField(TEXT("lightmap_padding"), LightmapSummary->Padding.ToSharedRef());
    }
    else
    {
        TSharedRef<FJsonObject> LightmapIssue = MakeShared<FJsonObject>();
        LightmapIssue->SetStringField(TEXT("status"), TEXT("failed"));
        LightmapIssue->SetStringField(TEXT("reason"), TEXT("Configured lightmap UV channel is unavailable"));
        LightmapIssue->SetNumberField(TEXT("coordinate_index"), LightmapChannel);
        LightmapIssue->SetNumberField(TEXT("available_channel_count"), ChannelCount);
        Object->SetObjectField(TEXT("lightmap_uv_channel"), LightmapIssue);

        TSharedRef<FJsonObject> LightmapOverlap = MakeShared<FJsonObject>();
        LightmapOverlap->SetStringField(TEXT("status"), TEXT("not_checked"));
        LightmapOverlap->SetStringField(TEXT("reason"), TEXT("Configured lightmap UV channel is unavailable"));
        LightmapOverlap->SetNumberField(TEXT("coordinate_index"), LightmapChannel);
        LightmapOverlap->SetNumberField(TEXT("available_channel_count"), ChannelCount);
        Object->SetObjectField(TEXT("lightmap_overlap"), LightmapOverlap);

        TSharedRef<FJsonObject> LightmapPadding = MakeShared<FJsonObject>();
        LightmapPadding->SetStringField(TEXT("status"), TEXT("not_checked"));
        LightmapPadding->SetStringField(TEXT("reason"), TEXT("Configured lightmap UV channel is unavailable"));
        LightmapPadding->SetNumberField(TEXT("coordinate_index"), LightmapChannel);
        LightmapPadding->SetNumberField(TEXT("available_channel_count"), ChannelCount);
        Object->SetObjectField(TEXT("lightmap_padding"), LightmapPadding);
    }
}

void AddStaticMeshLodQuality(UStaticMesh* StaticMesh, const TSharedRef<FJsonObject>& Object)
{
    const int32 LodCount = StaticMesh ? StaticMesh->GetNumLODs() : 0;
    TArray<TSharedPtr<FJsonValue>> TriangleDeltas;
    TArray<TSharedPtr<FJsonValue>> SilhouetteDeltas;
    if (LodCount <= 1)
    {
        TSharedRef<FJsonObject> TriangleDelta = MakeShared<FJsonObject>();
        TriangleDelta->SetStringField(TEXT("status"), TEXT("checked"));
        TriangleDelta->SetStringField(TEXT("method"), TEXT("not_applicable_single_lod"));
        TriangleDelta->SetNumberField(TEXT("delta_count"), 0);
        Object->SetObjectField(TEXT("triangle_deltas"), TriangleDelta);

        TSharedRef<FJsonObject> SilhouetteDelta = MakeShared<FJsonObject>();
        SilhouetteDelta->SetStringField(TEXT("status"), TEXT("checked"));
        SilhouetteDelta->SetStringField(TEXT("method"), TEXT("not_applicable_single_lod"));
        SilhouetteDelta->SetNumberField(TEXT("delta_count"), 0);
        Object->SetObjectField(TEXT("silhouette_deltas"), SilhouetteDelta);
        return;
    }

    bool bAllLodDescriptionsAvailable = true;
    TArray<double> LodDiagonalLengths;
    LodDiagonalLengths.Reserve(LodCount);
    const FVector AssetExtent = StaticMesh->GetBounds().BoxExtent;
    const double AssetBoundsDiagonal = (AssetExtent * 2.0).Size();
    for (int32 LODIndex = 0; LODIndex < LodCount; ++LODIndex)
    {
        FMeshDescription* LodDescription = StaticMesh->GetMeshDescription(LODIndex);
        if (!LodDescription || LodDescription->Vertices().Num() == 0)
        {
            bAllLodDescriptionsAvailable = false;
            LodDiagonalLengths.Add(AssetBoundsDiagonal);
            continue;
        }
        bool bInitialized = false;
        FVector3f Min(0.0f, 0.0f, 0.0f);
        FVector3f Max(0.0f, 0.0f, 0.0f);
        for (const FVertexID VertexID : LodDescription->Vertices().GetElementIDs())
        {
            const FVector3f Position = LodDescription->GetVertexPosition(VertexID);
            if (!bInitialized)
            {
                Min = Position;
                Max = Position;
                bInitialized = true;
            }
            else
            {
                Min.X = FMath::Min(Min.X, Position.X);
                Min.Y = FMath::Min(Min.Y, Position.Y);
                Min.Z = FMath::Min(Min.Z, Position.Z);
                Max.X = FMath::Max(Max.X, Position.X);
                Max.Y = FMath::Max(Max.Y, Position.Y);
                Max.Z = FMath::Max(Max.Z, Position.Z);
            }
        }
        LodDiagonalLengths.Add(static_cast<double>((Max - Min).Size()));
    }

    for (int32 LODIndex = 1; LODIndex < LodCount; ++LODIndex)
    {
        const int32 PreviousTriangles = StaticMesh->GetNumTriangles(LODIndex - 1);
        const int32 CurrentTriangles = StaticMesh->GetNumTriangles(LODIndex);
        TSharedRef<FJsonObject> Delta = MakeShared<FJsonObject>();
        Delta->SetNumberField(TEXT("from_lod"), LODIndex - 1);
        Delta->SetNumberField(TEXT("to_lod"), LODIndex);
        Delta->SetNumberField(TEXT("previous_triangle_count"), PreviousTriangles);
        Delta->SetNumberField(TEXT("triangle_count"), CurrentTriangles);
        Delta->SetNumberField(
            TEXT("triangle_reduction_ratio"),
            PreviousTriangles > 0 ? 1.0 - static_cast<double>(CurrentTriangles) / static_cast<double>(PreviousTriangles) : 0.0
        );
        TriangleDeltas.Add(ObjectValue(Delta));

        TSharedRef<FJsonObject> Silhouette = MakeShared<FJsonObject>();
        Silhouette->SetNumberField(TEXT("from_lod"), LODIndex - 1);
        Silhouette->SetNumberField(TEXT("to_lod"), LODIndex);
        Silhouette->SetStringField(
            TEXT("method"),
            bAllLodDescriptionsAvailable
                ? TEXT("mesh_bounds_diagonal_proxy")
                : TEXT("asset_bounds_diagonal_proxy_missing_lod_mesh_descriptions")
        );
        Silhouette->SetStringField(
            TEXT("source"),
            bAllLodDescriptionsAvailable
                ? TEXT("lod_mesh_description_bounds")
                : TEXT("static_mesh_asset_bounds")
        );
        Silhouette->SetBoolField(TEXT("mesh_description_available"), bAllLodDescriptionsAvailable);
        if (!bAllLodDescriptionsAvailable)
        {
            Silhouette->SetStringField(TEXT("confidence"), TEXT("proxy"));
            Silhouette->SetStringField(TEXT("fallback_reason"), TEXT("One or more LOD mesh descriptions are unavailable"));
        }
        const double PreviousDiagonal = LodDiagonalLengths.IsValidIndex(LODIndex - 1) ? LodDiagonalLengths[LODIndex - 1] : 0.0;
        const double CurrentDiagonal = LodDiagonalLengths.IsValidIndex(LODIndex) ? LodDiagonalLengths[LODIndex] : 0.0;
        Silhouette->SetNumberField(TEXT("previous_bounds_diagonal"), PreviousDiagonal);
        Silhouette->SetNumberField(TEXT("bounds_diagonal"), CurrentDiagonal);
        Silhouette->SetNumberField(TEXT("relative_bounds_delta"), PreviousDiagonal > UE_SMALL_NUMBER ? FMath::Abs(CurrentDiagonal - PreviousDiagonal) / PreviousDiagonal : 0.0);
        SilhouetteDeltas.Add(ObjectValue(Silhouette));
    }
    Object->SetArrayField(TEXT("triangle_deltas"), TriangleDeltas);
    Object->SetArrayField(TEXT("silhouette_deltas"), SilhouetteDeltas);
}

bool SegmentIntersectsBox(const FVector& Start, const FVector& End, const FBox& Box)
{
    if (!Box.IsValid)
    {
        return false;
    }
    const FVector Direction = End - Start;
    double MinT = 0.0;
    double MaxT = 1.0;
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        const double StartValue = Start[Axis];
        const double DirectionValue = Direction[Axis];
        const double BoxMin = Box.Min[Axis];
        const double BoxMax = Box.Max[Axis];
        if (FMath::Abs(DirectionValue) <= UE_SMALL_NUMBER)
        {
            if (StartValue < BoxMin || StartValue > BoxMax)
            {
                return false;
            }
            continue;
        }
        double T0 = (BoxMin - StartValue) / DirectionValue;
        double T1 = (BoxMax - StartValue) / DirectionValue;
        if (T0 > T1)
        {
            Swap(T0, T1);
        }
        MinT = FMath::Max(MinT, T0);
        MaxT = FMath::Min(MaxT, T1);
        if (MinT > MaxT)
        {
            return false;
        }
    }
    return true;
}

TSharedRef<FJsonObject> BoxToJson(const FBox& Box)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetBoolField(TEXT("valid"), Box.IsValid != 0);
    if (Box.IsValid)
    {
        TArray<TSharedPtr<FJsonValue>> MinValues;
        MinValues.Add(NumberValue(Box.Min.X));
        MinValues.Add(NumberValue(Box.Min.Y));
        MinValues.Add(NumberValue(Box.Min.Z));
        Object->SetArrayField(TEXT("min"), MinValues);

        TArray<TSharedPtr<FJsonValue>> MaxValues;
        MaxValues.Add(NumberValue(Box.Max.X));
        MaxValues.Add(NumberValue(Box.Max.Y));
        MaxValues.Add(NumberValue(Box.Max.Z));
        Object->SetArrayField(TEXT("max"), MaxValues);

        const FVector Center = Box.GetCenter();
        const FVector Extent = Box.GetExtent();
        TArray<TSharedPtr<FJsonValue>> CenterValues;
        CenterValues.Add(NumberValue(Center.X));
        CenterValues.Add(NumberValue(Center.Y));
        CenterValues.Add(NumberValue(Center.Z));
        Object->SetArrayField(TEXT("center"), CenterValues);
        TArray<TSharedPtr<FJsonValue>> ExtentValues;
        ExtentValues.Add(NumberValue(Extent.X));
        ExtentValues.Add(NumberValue(Extent.Y));
        ExtentValues.Add(NumberValue(Extent.Z));
        Object->SetArrayField(TEXT("extent"), ExtentValues);
    }
    return Object;
}

void AddShapeBox(TArray<FBox>& ShapeBoxes, const FBox& Box)
{
    if (Box.IsValid && IsFiniteVectorD(Box.Min) && IsFiniteVectorD(Box.Max))
    {
        ShapeBoxes.Add(Box);
    }
}

TSharedRef<FJsonObject> BuildCollisionSweepTests(const TArray<FBox>& ShapeBoxes)
{
    TSharedRef<FJsonObject> Sweep = MakeShared<FJsonObject>();
    Sweep->SetStringField(TEXT("method"), TEXT("body_setup_aggregate_geometry_axis_sweeps"));
    Sweep->SetNumberField(TEXT("shape_aabb_count"), ShapeBoxes.Num());
    if (ShapeBoxes.IsEmpty())
    {
        Sweep->SetStringField(TEXT("status"), TEXT("failed"));
        Sweep->SetBoolField(TEXT("passed"), false);
        Sweep->SetStringField(TEXT("reason"), TEXT("No simple collision primitive AABBs were available for deterministic sweep tests"));
        Sweep->SetNumberField(TEXT("trace_count"), 0);
        Sweep->SetNumberField(TEXT("hit_count"), 0);
        return Sweep;
    }

    FBox Combined(ForceInit);
    for (const FBox& ShapeBox : ShapeBoxes)
    {
        Combined += ShapeBox;
    }
    Sweep->SetObjectField(TEXT("collision_bounds"), BoxToJson(Combined));

    const FVector Center = Combined.GetCenter();
    const FVector Extent = Combined.GetExtent();
    const double MaxExtent = FMath::Max3(FMath::Abs(Extent.X), FMath::Abs(Extent.Y), FMath::Abs(Extent.Z));
    const double Margin = FMath::Max(MaxExtent * 2.0, 100.0);
    const FVector Directions[3] = {
        FVector(1.0, 0.0, 0.0),
        FVector(0.0, 1.0, 0.0),
        FVector(0.0, 0.0, 1.0),
    };
    const TCHAR* AxisNames[3] = {TEXT("x"), TEXT("y"), TEXT("z")};

    TArray<TSharedPtr<FJsonValue>> Traces;
    int32 HitCount = 0;
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        const FVector Start = Center - Directions[Axis] * (MaxExtent + Margin);
        const FVector End = Center + Directions[Axis] * (MaxExtent + Margin);
        int32 HitShapeIndex = INDEX_NONE;
        for (int32 ShapeIndex = 0; ShapeIndex < ShapeBoxes.Num(); ++ShapeIndex)
        {
            if (SegmentIntersectsBox(Start, End, ShapeBoxes[ShapeIndex]))
            {
                HitShapeIndex = ShapeIndex;
                break;
            }
        }
        TSharedRef<FJsonObject> Trace = MakeShared<FJsonObject>();
        Trace->SetStringField(TEXT("axis"), AxisNames[Axis]);
        Trace->SetBoolField(TEXT("hit"), HitShapeIndex != INDEX_NONE);
        Trace->SetNumberField(TEXT("hit_shape_index"), HitShapeIndex);
        if (HitShapeIndex != INDEX_NONE)
        {
            ++HitCount;
        }
        Traces.Add(ObjectValue(Trace));
    }
    const bool bPassed = HitCount == 3;
    Sweep->SetStringField(TEXT("status"), bPassed ? TEXT("checked") : TEXT("failed"));
    Sweep->SetBoolField(TEXT("passed"), bPassed);
    Sweep->SetNumberField(TEXT("trace_count"), 3);
    Sweep->SetNumberField(TEXT("hit_count"), HitCount);
    Sweep->SetArrayField(TEXT("traces"), Traces);
    return Sweep;
}

void AddStaticMeshCollisionQuality(UStaticMesh* StaticMesh, const TSharedRef<FJsonObject>& Object)
{
    UBodySetup* BodySetup = StaticMesh ? StaticMesh->GetBodySetup() : nullptr;
    TSharedRef<FJsonObject> Collision = MakeShared<FJsonObject>();
    Collision->SetStringField(TEXT("status"), BodySetup ? TEXT("checked") : TEXT("unknown"));
    if (!BodySetup)
    {
        Collision->SetStringField(TEXT("reason"), TEXT("BodySetup is unavailable"));
        Object->SetObjectField(TEXT("collision"), Collision);
        SetUnknownField(Object, TEXT("sweep_tests"), TEXT("BodySetup is unavailable"));
        return;
    }

    const FKAggregateGeom& AggGeom = BodySetup->AggGeom;
    const int32 BoxCount = AggGeom.BoxElems.Num();
    const int32 SphereCount = AggGeom.SphereElems.Num();
    const int32 CapsuleCount = AggGeom.SphylElems.Num();
    const int32 ConvexCount = AggGeom.ConvexElems.Num();
    const int32 SimpleCount = BoxCount + SphereCount + CapsuleCount + ConvexCount;

    Collision->SetNumberField(TEXT("simple_count"), SimpleCount);
    Collision->SetNumberField(TEXT("box_count"), BoxCount);
    Collision->SetNumberField(TEXT("sphere_count"), SphereCount);
    Collision->SetNumberField(TEXT("capsule_count"), CapsuleCount);
    Collision->SetNumberField(TEXT("convex_count"), ConvexCount);
    const ECollisionTraceFlag CollisionTraceFlag = static_cast<ECollisionTraceFlag>(BodySetup->CollisionTraceFlag.GetValue());
    Collision->SetStringField(TEXT("complexity"), CollisionTraceFlagToString(CollisionTraceFlag));
    Object->SetNumberField(TEXT("simple_collision_count"), SimpleCount);
    Object->SetNumberField(TEXT("convex_collision_count"), ConvexCount);
    Object->SetStringField(TEXT("collision_complexity"), CollisionTraceFlagToString(CollisionTraceFlag));

    TArray<FBox> ShapeBoxes;
    ShapeBoxes.Reserve(SimpleCount);
    const FTransform Identity = FTransform::Identity;
    for (const FKBoxElem& BoxElem : AggGeom.BoxElems)
    {
        AddShapeBox(ShapeBoxes, BoxElem.CalcAABB(Identity, 1.0f));
    }
    for (const FKSphereElem& SphereElem : AggGeom.SphereElems)
    {
        AddShapeBox(ShapeBoxes, SphereElem.CalcAABB(Identity, 1.0f));
    }
    for (const FKSphylElem& CapsuleElem : AggGeom.SphylElems)
    {
        AddShapeBox(ShapeBoxes, CapsuleElem.CalcAABB(Identity, 1.0f));
    }
    for (const FKConvexElem& ConvexElem : AggGeom.ConvexElems)
    {
        AddShapeBox(ShapeBoxes, ConvexElem.CalcAABB(Identity, FVector::OneVector));
    }
    Collision->SetNumberField(TEXT("shape_aabb_count"), ShapeBoxes.Num());
    Object->SetObjectField(TEXT("collision"), Collision);
    Object->SetObjectField(TEXT("sweep_tests"), BuildCollisionSweepTests(ShapeBoxes));
}

bool IsExpressionInputStruct(const FStructProperty* StructProperty)
{
    if (!StructProperty || !StructProperty->Struct)
    {
        return false;
    }
    const FString StructName = StructProperty->Struct->GetName();
    return StructName == TEXT("ExpressionInput")
        || StructName == TEXT("MaterialAttributesInput")
        || StructName.EndsWith(TEXT("MaterialInput"));
}

TSharedRef<FJsonObject> BuildExpressionInputObject(const FStructProperty* StructProperty, const void* Container)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("field"), StructProperty ? StructProperty->GetName() : FString());

    if (!StructProperty || !Container)
    {
        Object->SetBoolField(TEXT("connected"), false);
        Object->SetStringField(TEXT("status"), TEXT("unknown"));
        return Object;
    }

    const FExpressionInput* Input = StructProperty->ContainerPtrToValuePtr<FExpressionInput>(Container);
    if (!Input)
    {
        Object->SetBoolField(TEXT("connected"), false);
        Object->SetStringField(TEXT("status"), TEXT("unknown"));
        return Object;
    }

    Object->SetBoolField(TEXT("connected"), Input->Expression != nullptr);
    Object->SetStringField(TEXT("input_name"), Input->InputName.ToString());
    Object->SetNumberField(TEXT("output_index"), Input->OutputIndex);
    Object->SetNumberField(TEXT("mask"), Input->Mask);
    Object->SetNumberField(TEXT("mask_r"), Input->MaskR);
    Object->SetNumberField(TEXT("mask_g"), Input->MaskG);
    Object->SetNumberField(TEXT("mask_b"), Input->MaskB);
    Object->SetNumberField(TEXT("mask_a"), Input->MaskA);
    if (Input->Expression)
    {
        Object->SetStringField(TEXT("source_expression"), AssetPath(Input->Expression));
        Object->SetStringField(TEXT("source_expression_class"), Input->Expression->GetClass()->GetName());
        Object->SetStringField(TEXT("source_expression_name"), Input->Expression->GetName());
    }
    return Object;
}

void AddExpressionInputs(const void* Container, const UClass* Class, TArray<TSharedPtr<FJsonValue>>& Inputs, int32& ConnectedCount)
{
    if (!Container || !Class)
    {
        return;
    }
    for (TFieldIterator<FStructProperty> It(Class, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        const FStructProperty* StructProperty = *It;
        if (!IsExpressionInputStruct(StructProperty))
        {
            continue;
        }
        TSharedRef<FJsonObject> InputObject = BuildExpressionInputObject(StructProperty, Container);
        bool bConnected = false;
        InputObject->TryGetBoolField(TEXT("connected"), bConnected);
        if (bConnected)
        {
            ++ConnectedCount;
        }
        Inputs.Add(ObjectValue(InputObject));
    }
}

int32 CountInnerMaterialExpressions(const UObject* Outer, TArray<TSharedPtr<FJsonValue>>& SampleNames)
{
    if (!Outer)
    {
        return 0;
    }

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(Outer, InnerObjects, true);
    int32 Count = 0;
    for (const UObject* InnerObject : InnerObjects)
    {
        const UMaterialExpression* Expression = Cast<UMaterialExpression>(InnerObject);
        if (!Expression)
        {
            continue;
        }
        ++Count;
        if (SampleNames.Num() < 20)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("name"), Expression->GetName());
            Sample->SetStringField(TEXT("class"), Expression->GetClass()->GetName());
            Sample->SetStringField(TEXT("path"), AssetPath(Expression));
            Sample->SetNumberField(TEXT("object_flags"), static_cast<double>(Expression->GetFlags()));
            Sample->SetBoolField(TEXT("is_transient"), Expression->HasAnyFlags(RF_Transient));
            Sample->SetBoolField(TEXT("is_public"), Expression->HasAnyFlags(RF_Public));
            Sample->SetBoolField(TEXT("is_standalone"), Expression->HasAnyFlags(RF_Standalone));
            SampleNames.Add(ObjectValue(Sample));
        }
    }
    return Count;
}

int32 CollectInnerObjectSamples(const UObject* Outer, TArray<TSharedPtr<FJsonValue>>& SampleObjects)
{
    if (!Outer)
    {
        return 0;
    }

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(Outer, InnerObjects, true);
    int32 Count = 0;
    for (const UObject* InnerObject : InnerObjects)
    {
        if (!InnerObject)
        {
            continue;
        }
        ++Count;
        if (SampleObjects.Num() < 30)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("name"), InnerObject->GetName());
            Sample->SetStringField(TEXT("class"), InnerObject->GetClass()->GetName());
            Sample->SetStringField(TEXT("path"), AssetPath(InnerObject));
            Sample->SetNumberField(TEXT("object_flags"), static_cast<double>(InnerObject->GetFlags()));
            Sample->SetBoolField(TEXT("is_transient"), InnerObject->HasAnyFlags(RF_Transient));
            Sample->SetBoolField(TEXT("is_public"), InnerObject->HasAnyFlags(RF_Public));
            Sample->SetBoolField(TEXT("is_standalone"), InnerObject->HasAnyFlags(RF_Standalone));
            SampleObjects.Add(ObjectValue(Sample));
        }
    }
    return Count;
}

int32 CountDeprecatedMaterialExpressions(const UMaterial* Material)
{
    if (!Material)
    {
        return 0;
    }

    const FArrayProperty* DeprecatedExpressionsProperty = FindFProperty<FArrayProperty>(UMaterial::StaticClass(), TEXT("Expressions_DEPRECATED"));
    if (!DeprecatedExpressionsProperty)
    {
        return 0;
    }

    const TArray<TObjectPtr<UMaterialExpression>>* DeprecatedExpressions =
        DeprecatedExpressionsProperty->ContainerPtrToValuePtr<TArray<TObjectPtr<UMaterialExpression>>>(const_cast<UMaterial*>(Material));
    return DeprecatedExpressions ? DeprecatedExpressions->Num() : 0;
}

bool HasDeprecatedMaterialExpressionProperty()
{
    return FindFProperty<FArrayProperty>(UMaterial::StaticClass(), TEXT("Expressions_DEPRECATED")) != nullptr;
}

TSharedRef<FJsonObject> BuildMaterialGraphObject(const UMaterial* Material)
{
    TSharedRef<FJsonObject> Graph = MakeShared<FJsonObject>();
    if (!Material)
    {
        Graph->SetStringField(TEXT("status"), TEXT("unknown"));
        Graph->SetStringField(TEXT("reason"), TEXT("base material was not available"));
        return Graph;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSharedPtr<FJsonValue>> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = Material->GetExpressions();
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    int32 EdgeCount = 0;
    int32 Index = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }
        NodeIndices.Add(Expression, Index);
        TSharedRef<FJsonObject> Node = MakeShared<FJsonObject>();
        Node->SetNumberField(TEXT("index"), Index);
        Node->SetStringField(TEXT("class"), Expression->GetClass()->GetName());
        Node->SetStringField(TEXT("name"), Expression->GetName());
        Node->SetStringField(TEXT("path"), AssetPath(Expression));
        Node->SetNumberField(TEXT("object_flags"), static_cast<double>(Expression->GetFlags()));
        Node->SetBoolField(TEXT("is_transient"), Expression->HasAnyFlags(RF_Transient));
        Node->SetBoolField(TEXT("is_public"), Expression->HasAnyFlags(RF_Public));
        Node->SetBoolField(TEXT("is_standalone"), Expression->HasAnyFlags(RF_Standalone));
        Node->SetNumberField(TEXT("editor_x"), Expression->MaterialExpressionEditorX);
        Node->SetNumberField(TEXT("editor_y"), Expression->MaterialExpressionEditorY);
        Node->SetStringField(TEXT("description"), Expression->GetDescription());

        TArray<FString> Captions;
        Expression->GetCaption(Captions);
        Node->SetArrayField(TEXT("captions"), StringArray(Captions));

        TArray<TSharedPtr<FJsonValue>> Outputs;
        for (int32 OutputIndex = 0; OutputIndex < Expression->Outputs.Num(); ++OutputIndex)
        {
            const FExpressionOutput& Output = Expression->Outputs[OutputIndex];
            TSharedRef<FJsonObject> OutputObject = MakeShared<FJsonObject>();
            OutputObject->SetNumberField(TEXT("index"), OutputIndex);
            OutputObject->SetStringField(TEXT("name"), Output.OutputName.ToString());
            OutputObject->SetNumberField(TEXT("mask"), Output.Mask);
            OutputObject->SetNumberField(TEXT("mask_r"), Output.MaskR);
            OutputObject->SetNumberField(TEXT("mask_g"), Output.MaskG);
            OutputObject->SetNumberField(TEXT("mask_b"), Output.MaskB);
            OutputObject->SetNumberField(TEXT("mask_a"), Output.MaskA);
            Outputs.Add(ObjectValue(OutputObject));
        }
        Node->SetArrayField(TEXT("outputs"), Outputs);

        TArray<TSharedPtr<FJsonValue>> Inputs;
        AddExpressionInputs(Expression, Expression->GetClass(), Inputs, EdgeCount);
        Node->SetArrayField(TEXT("inputs"), Inputs);
        Nodes.Add(ObjectValue(Node));
        ++Index;
        if (Nodes.Num() >= 500)
        {
            break;
        }
    }

    TArray<TSharedPtr<FJsonValue>> MaterialInputs;
    const UMaterialEditorOnlyData* EditorOnlyData = Material->GetEditorOnlyData();
    AddExpressionInputs(EditorOnlyData, EditorOnlyData ? EditorOnlyData->GetClass() : nullptr, MaterialInputs, EdgeCount);

    TArray<TSharedPtr<FJsonValue>> InnerExpressionSamples;
    const int32 InnerExpressionCount = CountInnerMaterialExpressions(Material, InnerExpressionSamples);
    const int32 EditorOnlyInnerExpressionCount = CountInnerMaterialExpressions(EditorOnlyData, InnerExpressionSamples);
    TArray<TSharedPtr<FJsonValue>> InnerObjectSamples;
    const int32 InnerObjectCount = CollectInnerObjectSamples(Material, InnerObjectSamples);
    const int32 EditorOnlyInnerObjectCount = CollectInnerObjectSamples(EditorOnlyData, InnerObjectSamples);
    const int32 DeprecatedExpressionCount = CountDeprecatedMaterialExpressions(Material);

    Graph->SetStringField(TEXT("status"), TEXT("extracted"));
    Graph->SetNumberField(TEXT("node_count"), Expressions.Num());
    Graph->SetNumberField(TEXT("edge_count"), EdgeCount);
    Graph->SetNumberField(TEXT("inner_expression_count"), InnerExpressionCount);
    Graph->SetNumberField(TEXT("editor_only_inner_expression_count"), EditorOnlyInnerExpressionCount);
    Graph->SetNumberField(TEXT("deprecated_expression_count"), DeprecatedExpressionCount);
    Graph->SetBoolField(TEXT("deprecated_expression_property_found"), HasDeprecatedMaterialExpressionProperty());
    Graph->SetArrayField(TEXT("inner_expression_samples"), InnerExpressionSamples);
    Graph->SetBoolField(TEXT("editor_only_data_valid"), Material->IsEditorOnlyDataValid());
    if (EditorOnlyData)
    {
        Graph->SetStringField(TEXT("editor_only_data_name"), EditorOnlyData->GetName());
        Graph->SetStringField(TEXT("editor_only_data_class"), EditorOnlyData->GetClass()->GetName());
        Graph->SetStringField(TEXT("editor_only_data_path"), AssetPath(EditorOnlyData));
        Graph->SetNumberField(TEXT("editor_only_data_flags"), static_cast<double>(EditorOnlyData->GetFlags()));
        Graph->SetNumberField(TEXT("editor_only_expression_collection_count"), EditorOnlyData->ExpressionCollection.Expressions.Num());
    }
    Graph->SetNumberField(TEXT("inner_object_count"), InnerObjectCount);
    Graph->SetNumberField(TEXT("editor_only_inner_object_count"), EditorOnlyInnerObjectCount);
    Graph->SetArrayField(TEXT("inner_object_samples"), InnerObjectSamples);
    Graph->SetBoolField(TEXT("package_filter_editor_only"), Material->GetOutermost()->HasAnyPackageFlags(PKG_FilterEditorOnly));
    Graph->SetNumberField(TEXT("package_flags"), static_cast<double>(Material->GetOutermost()->GetPackageFlags()));
    Graph->SetStringField(TEXT("material_input_source"), TEXT("editor_only_data"));
    Graph->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    Graph->SetArrayField(TEXT("nodes"), Nodes);
    Graph->SetArrayField(TEXT("material_inputs"), MaterialInputs);
#else
    Graph->SetStringField(TEXT("status"), TEXT("unknown"));
    Graph->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available"));
#endif

    return Graph;
}

TSharedRef<FJsonObject> BuildMaterialFunctionGraphObject(UMaterialFunctionInterface* FunctionInterface)
{
    TSharedRef<FJsonObject> Graph = MakeShared<FJsonObject>();
    const UMaterialFunction* Function = FunctionInterface ? FunctionInterface->GetBaseFunction() : nullptr;
    if (!Function)
    {
        Graph->SetStringField(TEXT("status"), TEXT("unknown"));
        Graph->SetStringField(TEXT("reason"), TEXT("material function base resource was not available"));
        return Graph;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSharedPtr<FJsonValue>> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = Function->GetExpressions();
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    int32 EdgeCount = 0;
    int32 FunctionInputCount = 0;
    int32 FunctionOutputCount = 0;
    int32 ParameterCount = 0;
    int32 FunctionCallCount = 0;
    int32 MaterialAttributesOutputCount = 0;
    int32 Index = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }

        if (Cast<UMaterialExpressionFunctionInput>(Expression))
        {
            ++FunctionInputCount;
        }
        if (const UMaterialExpressionFunctionOutput* OutputExpression = Cast<UMaterialExpressionFunctionOutput>(Expression))
        {
            ++FunctionOutputCount;
            if (const_cast<UMaterialExpressionFunctionOutput*>(OutputExpression)->IsResultMaterialAttributes(0))
            {
                ++MaterialAttributesOutputCount;
            }
        }
        if (Expression->bIsParameterExpression)
        {
            ++ParameterCount;
        }
        if (Cast<UMaterialExpressionMaterialFunctionCall>(Expression))
        {
            ++FunctionCallCount;
        }

        NodeIndices.Add(Expression, Index);
        TSharedRef<FJsonObject> Node = MakeShared<FJsonObject>();
        Node->SetNumberField(TEXT("index"), Index);
        Node->SetStringField(TEXT("class"), Expression->GetClass()->GetName());
        Node->SetStringField(TEXT("name"), Expression->GetName());
        Node->SetStringField(TEXT("path"), AssetPath(Expression));
        Node->SetNumberField(TEXT("object_flags"), static_cast<double>(Expression->GetFlags()));
        Node->SetBoolField(TEXT("is_transient"), Expression->HasAnyFlags(RF_Transient));
        Node->SetBoolField(TEXT("is_public"), Expression->HasAnyFlags(RF_Public));
        Node->SetBoolField(TEXT("is_standalone"), Expression->HasAnyFlags(RF_Standalone));
        Node->SetNumberField(TEXT("editor_x"), Expression->MaterialExpressionEditorX);
        Node->SetNumberField(TEXT("editor_y"), Expression->MaterialExpressionEditorY);
        Node->SetStringField(TEXT("description"), Expression->GetDescription());

        if (const UMaterialExpressionFunctionInput* InputExpression = Cast<UMaterialExpressionFunctionInput>(Expression))
        {
            Node->SetStringField(TEXT("function_input_name"), InputExpression->InputName.ToString());
            Node->SetStringField(TEXT("function_input_type"), UMaterialExpressionFunctionInput::GetInputTypeDisplayName(InputExpression->InputType));
            Node->SetBoolField(TEXT("use_preview_value_as_default"), InputExpression->bUsePreviewValueAsDefault != 0);
        }
        if (const UMaterialExpressionFunctionOutput* OutputExpression = Cast<UMaterialExpressionFunctionOutput>(Expression))
        {
            Node->SetStringField(TEXT("function_output_name"), OutputExpression->OutputName.ToString());
        }
        if (const UMaterialExpressionMaterialFunctionCall* FunctionCall = Cast<UMaterialExpressionMaterialFunctionCall>(Expression))
        {
            Node->SetStringField(TEXT("called_function"), AssetPath(FunctionCall->MaterialFunction));
            Node->SetNumberField(TEXT("function_call_input_count"), FunctionCall->FunctionInputs.Num());
            Node->SetNumberField(TEXT("function_call_output_count"), FunctionCall->FunctionOutputs.Num());
        }

        TArray<FString> Captions;
        Expression->GetCaption(Captions);
        Node->SetArrayField(TEXT("captions"), StringArray(Captions));

        TArray<TSharedPtr<FJsonValue>> Outputs;
        for (int32 OutputIndex = 0; OutputIndex < Expression->Outputs.Num(); ++OutputIndex)
        {
            const FExpressionOutput& Output = Expression->Outputs[OutputIndex];
            TSharedRef<FJsonObject> OutputObject = MakeShared<FJsonObject>();
            OutputObject->SetNumberField(TEXT("index"), OutputIndex);
            OutputObject->SetStringField(TEXT("name"), Output.OutputName.ToString());
            OutputObject->SetNumberField(TEXT("mask"), Output.Mask);
            OutputObject->SetNumberField(TEXT("mask_r"), Output.MaskR);
            OutputObject->SetNumberField(TEXT("mask_g"), Output.MaskG);
            OutputObject->SetNumberField(TEXT("mask_b"), Output.MaskB);
            OutputObject->SetNumberField(TEXT("mask_a"), Output.MaskA);
            Outputs.Add(ObjectValue(OutputObject));
        }
        Node->SetArrayField(TEXT("outputs"), Outputs);

        TArray<TSharedPtr<FJsonValue>> Inputs;
        AddExpressionInputs(Expression, Expression->GetClass(), Inputs, EdgeCount);
        Node->SetArrayField(TEXT("inputs"), Inputs);
        Nodes.Add(ObjectValue(Node));
        ++Index;
        if (Nodes.Num() >= 500)
        {
            break;
        }
    }

    TArray<TSharedPtr<FJsonValue>> FunctionInputs;
    TArray<TSharedPtr<FJsonValue>> FunctionOutputs;
    TArray<FFunctionExpressionInput> ExposedInputs;
    TArray<FFunctionExpressionOutput> ExposedOutputs;
    Function->GetInputsAndOutputs(ExposedInputs, ExposedOutputs);
    for (const FFunctionExpressionInput& Input : ExposedInputs)
    {
        TSharedRef<FJsonObject> InputObject = MakeShared<FJsonObject>();
        InputObject->SetStringField(TEXT("name"), Input.ExpressionInput ? Input.ExpressionInput->InputName.ToString() : Input.Input.InputName.ToString());
        InputObject->SetStringField(TEXT("id"), Input.ExpressionInputId.ToString(EGuidFormats::DigitsWithHyphens));
        if (Input.ExpressionInput)
        {
            InputObject->SetStringField(TEXT("type"), UMaterialExpressionFunctionInput::GetInputTypeDisplayName(Input.ExpressionInput->InputType));
            InputObject->SetNumberField(TEXT("sort_priority"), Input.ExpressionInput->SortPriority);
            InputObject->SetStringField(TEXT("blend_input_relevance"), EnumToString(static_cast<EBlendInputRelevance>(Input.ExpressionInput->BlendInputRelevance.GetValue())));
        }
        FunctionInputs.Add(ObjectValue(InputObject));
    }
    for (const FFunctionExpressionOutput& Output : ExposedOutputs)
    {
        TSharedRef<FJsonObject> OutputObject = MakeShared<FJsonObject>();
        OutputObject->SetStringField(TEXT("name"), Output.ExpressionOutput ? Output.ExpressionOutput->OutputName.ToString() : Output.Output.OutputName.ToString());
        OutputObject->SetStringField(TEXT("id"), Output.ExpressionOutputId.ToString(EGuidFormats::DigitsWithHyphens));
        if (Output.ExpressionOutput)
        {
            OutputObject->SetNumberField(TEXT("sort_priority"), Output.ExpressionOutput->SortPriority);
            OutputObject->SetBoolField(TEXT("material_attributes"), Output.ExpressionOutput->IsResultMaterialAttributes(0));
        }
        FunctionOutputs.Add(ObjectValue(OutputObject));
    }

    TArray<TSharedPtr<FJsonValue>> InnerObjectSamples;
    const int32 InnerObjectCount = CollectInnerObjectSamples(Function, InnerObjectSamples);
    const int32 EditorOnlyInnerObjectCount = CollectInnerObjectSamples(Function->GetEditorOnlyData(), InnerObjectSamples);

    Graph->SetStringField(TEXT("status"), TEXT("extracted"));
    Graph->SetNumberField(TEXT("node_count"), Expressions.Num());
    Graph->SetNumberField(TEXT("edge_count"), EdgeCount);
    Graph->SetNumberField(TEXT("function_input_count"), FunctionInputCount);
    Graph->SetNumberField(TEXT("function_output_count"), FunctionOutputCount);
    Graph->SetNumberField(TEXT("exposed_input_count"), ExposedInputs.Num());
    Graph->SetNumberField(TEXT("exposed_output_count"), ExposedOutputs.Num());
    Graph->SetNumberField(TEXT("parameter_count"), ParameterCount);
    Graph->SetNumberField(TEXT("function_call_count"), FunctionCallCount);
    Graph->SetNumberField(TEXT("material_attributes_output_count"), MaterialAttributesOutputCount);
    Graph->SetBoolField(TEXT("editor_only_data_valid"), Function->GetEditorOnlyData() != nullptr);
    Graph->SetBoolField(TEXT("package_filter_editor_only"), Function->GetOutermost()->HasAnyPackageFlags(PKG_FilterEditorOnly));
    Graph->SetNumberField(TEXT("package_flags"), static_cast<double>(Function->GetOutermost()->GetPackageFlags()));
    Graph->SetNumberField(TEXT("inner_object_count"), InnerObjectCount);
    Graph->SetNumberField(TEXT("editor_only_inner_object_count"), EditorOnlyInnerObjectCount);
    Graph->SetArrayField(TEXT("inner_object_samples"), InnerObjectSamples);
    Graph->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    Graph->SetArrayField(TEXT("nodes"), Nodes);
    Graph->SetArrayField(TEXT("function_inputs"), FunctionInputs);
    Graph->SetArrayField(TEXT("function_outputs"), FunctionOutputs);
#else
    Graph->SetStringField(TEXT("status"), TEXT("unknown"));
    Graph->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available"));
#endif

    return Graph;
}

TSharedRef<FJsonObject> UnknownFieldObject(const FString& Reason)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("status"), TEXT("unknown"));
    Object->SetStringField(TEXT("reason"), Reason);
    return Object;
}

void SetUnknownField(const TSharedRef<FJsonObject>& Object, const FString& FieldName, const FString& Reason)
{
    Object->SetObjectField(FieldName, UnknownFieldObject(Reason));
}

bool TryExportPropertyText(const UObject* Asset, const FString& PropertyName, FString& OutValue)
{
    if (!IsValid(Asset) || !Asset->GetClass())
    {
        return false;
    }
    const FProperty* Property = Asset->GetClass()->FindPropertyByName(FName(*PropertyName));
    if (!Property)
    {
        return false;
    }
    Property->ExportText_InContainer(0, OutValue, Asset, Asset, const_cast<UObject*>(Asset), PPF_None);
    return true;
}

void AddRawProperties(const UObject* Asset, const TArray<FString>& PropertyNames, const TSharedRef<FJsonObject>& Object)
{
    TSharedRef<FJsonObject> Raw = MakeShared<FJsonObject>();
    TArray<FString> Missing;
    for (const FString& PropertyName : PropertyNames)
    {
        FString Value;
        if (TryExportPropertyText(Asset, PropertyName, Value))
        {
            Raw->SetStringField(PropertyName, Value);
        }
        else
        {
            Missing.Add(PropertyName);
        }
    }
    Object->SetObjectField(TEXT("raw_properties"), Raw);
    Object->SetArrayField(TEXT("missing_reflected_properties"), StringArray(Missing));
}

void SetFirstAvailableProperty(
    const TSharedRef<FJsonObject>& Object,
    const UObject* Asset,
    const FString& OutputField,
    const TArray<FString>& CandidateProperties,
    const FString& UnknownReason
)
{
    for (const FString& PropertyName : CandidateProperties)
    {
        FString Value;
        if (TryExportPropertyText(Asset, PropertyName, Value) && !Value.IsEmpty())
        {
            Object->SetStringField(OutputField, Value);
            return;
        }
    }
    SetUnknownField(Object, OutputField, UnknownReason);
}

void AddSkeletalMeshWeightQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object)
{
    if (!IsValid(SkeletalMesh))
    {
        SetUnknownField(Object, TEXT("skin_weights"), TEXT("Asset is not a valid skeletal mesh"));
        SetUnknownField(Object, TEXT("influences"), TEXT("Asset is not a valid skeletal mesh"));
        return;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        SetUnknownField(Object, TEXT("skin_weights"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        SetUnknownField(Object, TEXT("influences"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return;
    }

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    int32 VertexCount = 0;
    int32 VerticesWithWeights = 0;
    int32 UnweightedVertices = 0;
    int32 MaxInfluenceCount = 0;
    int32 VerticesOverFourInfluences = 0;
    int32 VerticesOverEightInfluences = 0;
    int64 TotalInfluenceCount = 0;
    int64 TotalWeight = 0;
    int32 MinWeightSum = TNumericLimits<int32>::Max();
    int32 MaxWeightSum = 0;
    int32 NonNormalizedWeightSumVertices = 0;
    int32 InvalidBoneMapInfluences = 0;
    TArray<TSharedPtr<FJsonValue>> SectionSummaries;

    for (int32 SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
    {
        const FSkelMeshSection& Section = LODModel.Sections[SectionIndex];
        int32 SectionVertexCount = 0;
        int32 SectionMaxInfluences = 0;
        int32 SectionUnweightedVertices = 0;
        int32 SectionMinWeightSum = TNumericLimits<int32>::Max();
        int32 SectionMaxWeightSum = 0;
        int32 SectionNonNormalizedWeightSumVertices = 0;
        int32 SectionInvalidBoneMapInfluences = 0;
        const int32 DeclaredMaxInfluenceCount = FMath::Clamp(Section.GetMaxBoneInfluences(), 0, MAX_TOTAL_INFLUENCES);

        for (const FSoftSkinVertex& Vertex : Section.SoftVertices)
        {
            ++VertexCount;
            ++SectionVertexCount;
            int32 VertexInfluenceCount = 0;
            int32 VertexWeightSum = 0;

            for (int32 InfluenceIndex = 0; InfluenceIndex < MAX_TOTAL_INFLUENCES; ++InfluenceIndex)
            {
                const int32 Weight = static_cast<int32>(Vertex.InfluenceWeights[InfluenceIndex]);
                if (Weight > 0)
                {
                    ++VertexInfluenceCount;
                    VertexWeightSum += Weight;
                    if (InfluenceIndex < DeclaredMaxInfluenceCount)
                    {
                        const int32 SectionBoneIndex = static_cast<int32>(Vertex.InfluenceBones[InfluenceIndex]);
                        if (!Section.BoneMap.IsValidIndex(SectionBoneIndex))
                        {
                            ++InvalidBoneMapInfluences;
                            ++SectionInvalidBoneMapInfluences;
                        }
                    }
                }
            }

            if (VertexInfluenceCount > 0)
            {
                ++VerticesWithWeights;
                TotalInfluenceCount += VertexInfluenceCount;
                TotalWeight += VertexWeightSum;
                MinWeightSum = FMath::Min(MinWeightSum, VertexWeightSum);
                SectionMinWeightSum = FMath::Min(SectionMinWeightSum, VertexWeightSum);
                if (FMath::Abs(VertexWeightSum - 65535) > 1)
                {
                    ++NonNormalizedWeightSumVertices;
                    ++SectionNonNormalizedWeightSumVertices;
                }
            }
            else
            {
                ++UnweightedVertices;
                ++SectionUnweightedVertices;
            }

            MaxInfluenceCount = FMath::Max(MaxInfluenceCount, VertexInfluenceCount);
            SectionMaxInfluences = FMath::Max(SectionMaxInfluences, VertexInfluenceCount);
            MaxWeightSum = FMath::Max(MaxWeightSum, VertexWeightSum);
            SectionMaxWeightSum = FMath::Max(SectionMaxWeightSum, VertexWeightSum);
            if (VertexInfluenceCount > 4)
            {
                ++VerticesOverFourInfluences;
            }
            if (VertexInfluenceCount > 8)
            {
                ++VerticesOverEightInfluences;
            }
        }

        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
        SectionObject->SetNumberField(TEXT("section_index"), SectionIndex);
        SectionObject->SetNumberField(TEXT("material_index"), Section.MaterialIndex);
        SectionObject->SetNumberField(TEXT("vertex_count"), SectionVertexCount);
        SectionObject->SetNumberField(TEXT("num_vertices_reported"), Section.NumVertices);
        SectionObject->SetNumberField(TEXT("max_influences"), SectionMaxInfluences);
        SectionObject->SetNumberField(TEXT("declared_max_bone_influences"), Section.MaxBoneInfluences);
        SectionObject->SetNumberField(TEXT("unweighted_vertices"), SectionUnweightedVertices);
        SectionObject->SetNumberField(TEXT("min_weight_sum"), SectionMinWeightSum == TNumericLimits<int32>::Max() ? 0 : SectionMinWeightSum);
        SectionObject->SetNumberField(TEXT("max_weight_sum"), SectionMaxWeightSum);
        SectionObject->SetNumberField(TEXT("non_normalized_weight_sum_vertices"), SectionNonNormalizedWeightSumVertices);
        SectionObject->SetNumberField(TEXT("invalid_bone_map_influences"), SectionInvalidBoneMapInfluences);
        SectionObject->SetNumberField(TEXT("bone_map_count"), Section.BoneMap.Num());
        SectionSummaries.Add(ObjectValue(SectionObject));
    }

    if (VertexCount <= 0)
    {
        SetUnknownField(Object, TEXT("skin_weights"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        SetUnknownField(Object, TEXT("influences"), TEXT("Skeletal LOD0 contained no soft vertices to inspect"));
        return;
    }

    const double AverageInfluenceCount = VerticesWithWeights > 0 ? static_cast<double>(TotalInfluenceCount) / static_cast<double>(VerticesWithWeights) : 0.0;
    const double AverageWeightSum = VerticesWithWeights > 0 ? static_cast<double>(TotalWeight) / static_cast<double>(VerticesWithWeights) : 0.0;
    const bool bSkinWeightsPassed = UnweightedVertices == 0 && NonNormalizedWeightSumVertices == 0 && InvalidBoneMapInfluences == 0;

    TSharedRef<FJsonObject> SkinWeights = MakeShared<FJsonObject>();
    SkinWeights->SetStringField(TEXT("status"), bSkinWeightsPassed ? TEXT("checked") : TEXT("failed"));
    SkinWeights->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices"));
    SkinWeights->SetNumberField(TEXT("lod_index"), 0);
    SkinWeights->SetNumberField(TEXT("vertex_count"), VertexCount);
    SkinWeights->SetNumberField(TEXT("weighted_vertices"), VerticesWithWeights);
    SkinWeights->SetNumberField(TEXT("unweighted_vertices"), UnweightedVertices);
    SkinWeights->SetNumberField(TEXT("expected_weight_sum"), 65535);
    SkinWeights->SetNumberField(TEXT("min_weight_sum"), MinWeightSum == TNumericLimits<int32>::Max() ? 0 : MinWeightSum);
    SkinWeights->SetNumberField(TEXT("average_weight_sum"), AverageWeightSum);
    SkinWeights->SetNumberField(TEXT("max_weight_sum"), MaxWeightSum);
    SkinWeights->SetNumberField(TEXT("non_normalized_weight_sum_vertices"), NonNormalizedWeightSumVertices);
    SkinWeights->SetNumberField(TEXT("invalid_bone_map_influences"), InvalidBoneMapInfluences);
    SkinWeights->SetArrayField(TEXT("sections"), SectionSummaries);
    Object->SetObjectField(TEXT("skin_weights"), SkinWeights);

    TSharedRef<FJsonObject> Influences = MakeShared<FJsonObject>();
    Influences->SetStringField(TEXT("status"), bSkinWeightsPassed ? TEXT("checked") : TEXT("failed"));
    Influences->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceWeights"));
    Influences->SetNumberField(TEXT("max_influences"), MaxInfluenceCount);
    Influences->SetNumberField(TEXT("average_influences"), AverageInfluenceCount);
    Influences->SetNumberField(TEXT("vertices_over_4_influences"), VerticesOverFourInfluences);
    Influences->SetNumberField(TEXT("vertices_over_8_influences"), VerticesOverEightInfluences);
    Influences->SetNumberField(TEXT("invalid_bone_map_influences"), InvalidBoneMapInfluences);
    Influences->SetNumberField(TEXT("max_supported_influences"), MAX_TOTAL_INFLUENCES);
    Object->SetObjectField(TEXT("influences"), Influences);
}

void AddSkeletalMaterialSlotQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object)
{
    if (!IsValid(SkeletalMesh))
    {
        SetUnknownField(Object, TEXT("material_slots"), TEXT("Asset is not a valid skeletal mesh"));
        return;
    }

    const FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
    if (!ImportedModel || ImportedModel->LODModels.Num() <= 0)
    {
        SetUnknownField(Object, TEXT("material_slots"), TEXT("Skeletal imported model or LOD0 data was unavailable"));
        return;
    }

    const FSkeletalMeshLODModel& LODModel = ImportedModel->LODModels[0];
    const TArray<FSkeletalMaterial>& SkeletalMaterials = SkeletalMesh->GetMaterials();

    TArray<TSharedPtr<FJsonValue>> SlotObjects;
    int32 ResolvedMaterialCount = 0;
    for (int32 MaterialIndex = 0; MaterialIndex < SkeletalMaterials.Num(); ++MaterialIndex)
    {
        const FSkeletalMaterial& SkeletalMaterial = SkeletalMaterials[MaterialIndex];
        FString MaterialPath;
        if (UMaterialInterface* MaterialInterface = SkeletalMaterial.MaterialInterface.Get())
        {
            MaterialPath = MaterialInterface->GetPathName();
            ++ResolvedMaterialCount;
        }

        TSharedRef<FJsonObject> Slot = MakeShared<FJsonObject>();
        Slot->SetNumberField(TEXT("material_index"), MaterialIndex);
        Slot->SetStringField(TEXT("material_slot_name"), SkeletalMaterial.MaterialSlotName.IsNone() ? TEXT("<none>") : SkeletalMaterial.MaterialSlotName.ToString());
        Slot->SetStringField(TEXT("imported_material_slot_name"), SkeletalMaterial.ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : SkeletalMaterial.ImportedMaterialSlotName.ToString());
        Slot->SetStringField(TEXT("material"), MaterialPath);
        Slot->SetBoolField(TEXT("material_resolved"), !MaterialPath.IsEmpty());
        SlotObjects.Add(ObjectValue(Slot));
    }

    TArray<TSharedPtr<FJsonValue>> SectionObjects;
    int32 TotalTriangleCount = 0;
    int32 UnknownMaterialTriangleCount = 0;
    int32 SectionsWithResolvedMaterial = 0;
    for (int32 SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
    {
        const FSkelMeshSection& Section = LODModel.Sections[SectionIndex];
        FString MaterialPath;
        FName MaterialSlotName = NAME_None;
        FName ImportedMaterialSlotName = NAME_None;
        const bool bMaterialIndexValid = SkeletalMaterials.IsValidIndex(Section.MaterialIndex);
        if (bMaterialIndexValid)
        {
            const FSkeletalMaterial& SkeletalMaterial = SkeletalMaterials[Section.MaterialIndex];
            MaterialSlotName = SkeletalMaterial.MaterialSlotName;
            ImportedMaterialSlotName = SkeletalMaterial.ImportedMaterialSlotName;
            if (UMaterialInterface* MaterialInterface = SkeletalMaterial.MaterialInterface.Get())
            {
                MaterialPath = MaterialInterface->GetPathName();
            }
        }

        const int32 SectionTriangleCount = static_cast<int32>(Section.NumTriangles);
        TotalTriangleCount += SectionTriangleCount;
        if (!bMaterialIndexValid || MaterialPath.IsEmpty())
        {
            UnknownMaterialTriangleCount += SectionTriangleCount;
        }
        else
        {
            ++SectionsWithResolvedMaterial;
        }

        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
        SectionObject->SetNumberField(TEXT("section_index"), SectionIndex);
        SectionObject->SetNumberField(TEXT("material_index"), Section.MaterialIndex);
        SectionObject->SetStringField(TEXT("material_slot_name"), MaterialSlotName.IsNone() ? TEXT("<none>") : MaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("imported_material_slot_name"), ImportedMaterialSlotName.IsNone() ? TEXT("<none>") : ImportedMaterialSlotName.ToString());
        SectionObject->SetStringField(TEXT("material"), MaterialPath);
        SectionObject->SetBoolField(TEXT("material_resolved"), !MaterialPath.IsEmpty());
        SectionObject->SetNumberField(TEXT("triangle_count"), SectionTriangleCount);
        SectionObject->SetNumberField(TEXT("vertex_count"), Section.SoftVertices.Num());
        SectionObjects.Add(ObjectValue(SectionObject));
    }

    TSharedRef<FJsonObject> MaterialSlots = MakeShared<FJsonObject>();
    MaterialSlots->SetStringField(TEXT("status"), UnknownMaterialTriangleCount == 0 ? TEXT("checked") : TEXT("checked_with_warnings"));
    MaterialSlots->SetStringField(TEXT("source"), TEXT("USkeletalMesh.GetMaterials and FSkeletalMeshModel.LODModels[0].Sections.MaterialIndex"));
    MaterialSlots->SetNumberField(TEXT("slot_count"), SkeletalMaterials.Num());
    MaterialSlots->SetNumberField(TEXT("resolved_material_count"), ResolvedMaterialCount);
    MaterialSlots->SetNumberField(TEXT("section_count"), LODModel.Sections.Num());
    MaterialSlots->SetNumberField(TEXT("sections_with_resolved_material_count"), SectionsWithResolvedMaterial);
    MaterialSlots->SetNumberField(TEXT("sections_missing_resolved_material_count"), LODModel.Sections.Num() - SectionsWithResolvedMaterial);
    MaterialSlots->SetNumberField(TEXT("triangle_count"), TotalTriangleCount);
    MaterialSlots->SetNumberField(TEXT("unknown_material_triangle_count"), UnknownMaterialTriangleCount);
    MaterialSlots->SetArrayField(TEXT("slots"), SlotObjects);
    MaterialSlots->SetArrayField(TEXT("sections"), SectionObjects);
    MaterialSlots->SetStringField(TEXT("coverage_note"), TEXT("Resolves persisted skeletal mesh LOD0 section material indices to skeletal material slots and material assets; this validates assignment coverage, not shader-lit rendering."));
    Object->SetObjectField(TEXT("material_slots"), MaterialSlots);
}

void AddSkeletalBindPoseQuality(USkeletalMesh* SkeletalMesh, const TSharedRef<FJsonObject>& Object)
{
    if (!IsValid(SkeletalMesh))
    {
        SetUnknownField(Object, TEXT("pose_tests"), TEXT("Asset is not a valid skeletal mesh"));
        return;
    }

    const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
    const int32 BoneCount = RefSkeleton.GetNum();
    const TArray<FTransform>& RefBonePose = RefSkeleton.GetRefBonePose();
    if (BoneCount <= 0 || RefBonePose.Num() <= 0)
    {
        SetUnknownField(Object, TEXT("pose_tests"), TEXT("Reference skeleton bind pose was unavailable"));
        return;
    }

    TArray<TSharedPtr<FJsonValue>> InvalidBones;
    for (int32 BoneIndex = 0; BoneIndex < RefBonePose.Num(); ++BoneIndex)
    {
        const FTransform& Transform = RefBonePose[BoneIndex];
        if (Transform.ContainsNaN() || !Transform.IsValid())
        {
            TSharedRef<FJsonObject> InvalidBone = MakeShared<FJsonObject>();
            InvalidBone->SetNumberField(TEXT("bone_index"), BoneIndex);
            InvalidBone->SetStringField(TEXT("bone_name"), RefSkeleton.GetBoneName(BoneIndex).ToString());
            InvalidBone->SetBoolField(TEXT("contains_nan"), Transform.ContainsNaN());
            InvalidBone->SetBoolField(TEXT("is_valid"), Transform.IsValid());
            InvalidBones.Add(ObjectValue(InvalidBone));
        }
    }

    TSharedRef<FJsonObject> PoseTests = MakeShared<FJsonObject>();
    PoseTests->SetStringField(TEXT("status"), InvalidBones.Num() == 0 ? TEXT("passed") : TEXT("failed"));
    PoseTests->SetStringField(TEXT("method"), TEXT("reference_skeleton_bind_pose_sanity"));
    PoseTests->SetNumberField(TEXT("pose_count"), 1);
    PoseTests->SetNumberField(TEXT("bone_count"), BoneCount);
    PoseTests->SetNumberField(TEXT("ref_bone_pose_count"), RefBonePose.Num());
    PoseTests->SetNumberField(TEXT("invalid_bone_count"), InvalidBones.Num());
    PoseTests->SetArrayField(TEXT("invalid_bones"), InvalidBones);
    PoseTests->SetStringField(TEXT("coverage_note"), TEXT("Bind-pose deterministic sanity only; sampled deformation validation remains a separate runtime harness requirement."));
    Object->SetObjectField(TEXT("pose_tests"), PoseTests);
}

void AddAnimationSequenceQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UAnimSequence* Sequence = Cast<UAnimSequence>(Asset);
    if (!IsValid(Sequence))
    {
        SetUnknownField(Object, TEXT("curves"), TEXT("Asset is not a valid animation sequence"));
        SetUnknownField(Object, TEXT("notifies"), TEXT("Asset is not a valid animation sequence"));
        SetUnknownField(Object, TEXT("sampled_frames"), TEXT("Asset is not a valid animation sequence"));
        SetUnknownField(Object, TEXT("per_bone_pose_samples"), TEXT("Asset is not a valid animation sequence"));
        return;
    }

    TSharedRef<FJsonObject> Curves = MakeShared<FJsonObject>();
    Curves->SetStringField(TEXT("status"), TEXT("checked"));
    if (const IAnimationDataModel* DataModel = Sequence->GetDataModel())
    {
        Curves->SetStringField(TEXT("source"), TEXT("IAnimationDataModel"));
        Curves->SetNumberField(TEXT("float_curve_count"), DataModel->GetNumberOfFloatCurves());
        Curves->SetNumberField(TEXT("transform_curve_count"), DataModel->GetNumberOfTransformCurves());
    }
    else
    {
        const FRawCurveTracks& CurveData = Sequence->GetCurveData();
        Curves->SetStringField(TEXT("source"), TEXT("UAnimSequenceBase.GetCurveData"));
        Curves->SetNumberField(TEXT("float_curve_count"), CurveData.FloatCurves.Num());
        Curves->SetNumberField(TEXT("transform_curve_count"), CurveData.TransformCurves.Num());
    }
    Object->SetObjectField(TEXT("curves"), Curves);

    TArray<TSharedPtr<FJsonValue>> NotifySamples;
    for (int32 NotifyIndex = 0; NotifyIndex < Sequence->Notifies.Num() && NotifyIndex < 16; ++NotifyIndex)
    {
        const FAnimNotifyEvent& Notify = Sequence->Notifies[NotifyIndex];
        TSharedRef<FJsonObject> NotifyObject = MakeShared<FJsonObject>();
        NotifyObject->SetNumberField(TEXT("notify_index"), NotifyIndex);
        NotifyObject->SetStringField(TEXT("notify_name"), Notify.NotifyName.ToString());
        NotifyObject->SetNumberField(TEXT("trigger_time"), Notify.GetTriggerTime());
        NotifyObject->SetNumberField(TEXT("duration"), Notify.GetDuration());
        NotifyObject->SetNumberField(TEXT("track_index"), Notify.TrackIndex);
        NotifyObject->SetBoolField(TEXT("is_blueprint_notify"), Notify.IsBlueprintNotify());
        NotifySamples.Add(ObjectValue(NotifyObject));
    }
    TSharedRef<FJsonObject> Notifies = MakeShared<FJsonObject>();
    Notifies->SetStringField(TEXT("status"), TEXT("checked"));
    Notifies->SetStringField(TEXT("source"), TEXT("UAnimSequenceBase.Notifies"));
    Notifies->SetNumberField(TEXT("count"), Sequence->Notifies.Num());
    Notifies->SetArrayField(TEXT("samples"), NotifySamples);
    Object->SetObjectField(TEXT("notifies"), Notifies);

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    TArray<double> SampleTimes;
    SampleTimes.Add(0.0);
    if (PlayLength > 0.0)
    {
        SampleTimes.Add(PlayLength * 0.5);
        SampleTimes.Add(PlayLength);
    }

    int32 InvalidSampleCount = 0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        const double TimeSeconds = FMath::Clamp(SampleTimes[SampleIndex], 0.0, PlayLength);
        const FTransform RootTransform = Sequence->ExtractRootTrackTransform(FAnimExtractContext(TimeSeconds), nullptr);
        const bool bContainsNaN = RootTransform.ContainsNaN();
        const bool bIsValid = RootTransform.IsValid();
        if (bContainsNaN || !bIsValid)
        {
            ++InvalidSampleCount;
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetNumberField(TEXT("sample_index"), SampleIndex);
        Sample->SetNumberField(TEXT("time_seconds"), TimeSeconds);
        Sample->SetBoolField(TEXT("root_transform_contains_nan"), bContainsNaN);
        Sample->SetBoolField(TEXT("root_transform_valid"), bIsValid);
        Samples.Add(ObjectValue(Sample));
    }

    TSharedRef<FJsonObject> SampledFrames = MakeShared<FJsonObject>();
    SampledFrames->SetStringField(TEXT("status"), InvalidSampleCount == 0 && Samples.Num() > 0 ? TEXT("checked") : TEXT("failed"));
    SampledFrames->SetStringField(TEXT("method"), TEXT("root_track_transform_sample_sanity"));
    SampledFrames->SetNumberField(TEXT("sample_count"), Samples.Num());
    SampledFrames->SetNumberField(TEXT("invalid_sample_count"), InvalidSampleCount);
    SampledFrames->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    SampledFrames->SetNumberField(TEXT("number_of_sampled_keys"), Sequence->GetNumberOfSampledKeys());
    SampledFrames->SetArrayField(TEXT("samples"), Samples);
    SampledFrames->SetStringField(TEXT("coverage_note"), TEXT("Samples root-track transforms at start, midpoint, and end; per-bone local transform sampling is reported separately."));
    Object->SetObjectField(TEXT("sampled_frames"), SampledFrames);

    TSharedRef<FJsonObject> PerBonePoseSamples = MakeShared<FJsonObject>();
    PerBonePoseSamples->SetStringField(TEXT("method"), TEXT("anim_sequence_per_bone_local_transform_sample_sanity"));
    PerBonePoseSamples->SetNumberField(TEXT("play_length_seconds"), PlayLength);

    USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!IsValid(Skeleton))
    {
        PerBonePoseSamples->SetStringField(TEXT("status"), TEXT("failed"));
        PerBonePoseSamples->SetStringField(TEXT("reason"), TEXT("Animation sequence has no valid skeleton"));
        PerBonePoseSamples->SetNumberField(TEXT("sample_count"), 0);
        PerBonePoseSamples->SetNumberField(TEXT("sampled_transform_count"), 0);
        PerBonePoseSamples->SetNumberField(TEXT("invalid_transform_count"), 0);
        PerBonePoseSamples->SetStringField(TEXT("coverage_note"), TEXT("Cannot sample per-bone transforms without a skeleton; validator fails this section instead of treating it as pass."));
        Object->SetObjectField(TEXT("per_bone_pose_samples"), PerBonePoseSamples);
        return;
    }

    const FReferenceSkeleton& ReferenceSkeleton = Skeleton->GetReferenceSkeleton();
    const int32 BoneCount = ReferenceSkeleton.GetNum();
    const TArray<FTransform>& ReferencePose = ReferenceSkeleton.GetRefBonePose();

    TSet<FName> AnimatedTrackNames;
    int32 BoneTrackCount = INDEX_NONE;
    bool bTrackInventoryAvailable = false;
    if (const IAnimationDataModel* DataModel = Sequence->GetDataModel())
    {
        TArray<FName> BoneTrackNames;
        DataModel->GetBoneTrackNames(BoneTrackNames);
        BoneTrackCount = DataModel->GetNumBoneTracks();
        bTrackInventoryAvailable = true;
        for (const FName& TrackName : BoneTrackNames)
        {
            AnimatedTrackNames.Add(TrackName);
        }
    }

    int32 SkeletonBonesWithoutAnimatedTrack = 0;
    if (bTrackInventoryAvailable)
    {
        for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
        {
            if (!AnimatedTrackNames.Contains(ReferenceSkeleton.GetBoneName(BoneIndex)))
            {
                ++SkeletonBonesWithoutAnimatedTrack;
            }
        }
    }

    int32 PerBoneInvalidTransformCount = 0;
    int32 PerBoneSampledTransformCount = 0;
    int32 AnimatedTrackSampleCount = 0;
    int32 ReferencePoseFallbackSampleCount = 0;
    TArray<TSharedPtr<FJsonValue>> PerBoneSamples;
    TArray<TSharedPtr<FJsonValue>> InvalidTransformDetails;

    for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
    {
        const double TimeSeconds = FMath::Clamp(SampleTimes[SampleIndex], 0.0, PlayLength);
        int32 SampleInvalidTransformCount = 0;
        int32 SampleAnimatedTrackCount = 0;
        int32 SampleReferenceFallbackCount = 0;

        for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
        {
            const FName BoneName = ReferenceSkeleton.GetBoneName(BoneIndex);
            const bool bHasAnimatedTrack = !bTrackInventoryAvailable || AnimatedTrackNames.Contains(BoneName);
            FTransform BoneTransform = ReferencePose.IsValidIndex(BoneIndex) ? ReferencePose[BoneIndex] : FTransform::Identity;

            if (bHasAnimatedTrack)
            {
                Sequence->GetBoneTransform(BoneTransform, FSkeletonPoseBoneIndex(BoneIndex), FAnimExtractContext(TimeSeconds), false);
                ++SampleAnimatedTrackCount;
                ++AnimatedTrackSampleCount;
            }
            else
            {
                ++SampleReferenceFallbackCount;
                ++ReferencePoseFallbackSampleCount;
            }

            ++PerBoneSampledTransformCount;
            const bool bContainsNaN = BoneTransform.ContainsNaN();
            const bool bIsValidTransform = BoneTransform.IsValid();
            if (bContainsNaN || !bIsValidTransform)
            {
                ++SampleInvalidTransformCount;
                ++PerBoneInvalidTransformCount;
                if (InvalidTransformDetails.Num() < 32)
                {
                    TSharedRef<FJsonObject> InvalidTransform = MakeShared<FJsonObject>();
                    InvalidTransform->SetNumberField(TEXT("sample_index"), SampleIndex);
                    InvalidTransform->SetNumberField(TEXT("time_seconds"), TimeSeconds);
                    InvalidTransform->SetNumberField(TEXT("bone_index"), BoneIndex);
                    InvalidTransform->SetStringField(TEXT("bone_name"), BoneName.ToString());
                    InvalidTransform->SetBoolField(TEXT("has_animated_track"), bHasAnimatedTrack);
                    InvalidTransform->SetBoolField(TEXT("contains_nan"), bContainsNaN);
                    InvalidTransform->SetBoolField(TEXT("is_valid"), bIsValidTransform);
                    InvalidTransformDetails.Add(ObjectValue(InvalidTransform));
                }
            }
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetNumberField(TEXT("sample_index"), SampleIndex);
        Sample->SetNumberField(TEXT("time_seconds"), TimeSeconds);
        Sample->SetNumberField(TEXT("bone_count"), BoneCount);
        Sample->SetNumberField(TEXT("animated_track_sample_count"), SampleAnimatedTrackCount);
        Sample->SetNumberField(TEXT("reference_pose_fallback_count"), SampleReferenceFallbackCount);
        Sample->SetNumberField(TEXT("invalid_transform_count"), SampleInvalidTransformCount);
        PerBoneSamples.Add(ObjectValue(Sample));
    }

    const bool bPerBoneSampled = PerBoneSampledTransformCount > 0 && BoneCount > 0 && ReferencePose.Num() >= BoneCount;
    PerBonePoseSamples->SetStringField(TEXT("status"), bPerBoneSampled && PerBoneInvalidTransformCount == 0 ? TEXT("checked") : TEXT("failed"));
    PerBonePoseSamples->SetStringField(TEXT("source"), TEXT("UAnimSequence.GetBoneTransform with FSkeletonPoseBoneIndex"));
    PerBonePoseSamples->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
    PerBonePoseSamples->SetNumberField(TEXT("skeleton_bone_count"), BoneCount);
    PerBonePoseSamples->SetNumberField(TEXT("reference_pose_count"), ReferencePose.Num());
    PerBonePoseSamples->SetBoolField(TEXT("track_inventory_available"), bTrackInventoryAvailable);
    if (bTrackInventoryAvailable)
    {
        PerBonePoseSamples->SetNumberField(TEXT("bone_track_count"), BoneTrackCount);
        PerBonePoseSamples->SetNumberField(TEXT("skeleton_bones_without_animated_track"), SkeletonBonesWithoutAnimatedTrack);
    }
    PerBonePoseSamples->SetNumberField(TEXT("sample_count"), PerBoneSamples.Num());
    PerBonePoseSamples->SetNumberField(TEXT("sampled_transform_count"), PerBoneSampledTransformCount);
    PerBonePoseSamples->SetNumberField(TEXT("animated_track_sample_count"), AnimatedTrackSampleCount);
    PerBonePoseSamples->SetNumberField(TEXT("reference_pose_fallback_sample_count"), ReferencePoseFallbackSampleCount);
    PerBonePoseSamples->SetNumberField(TEXT("invalid_transform_count"), PerBoneInvalidTransformCount);
    PerBonePoseSamples->SetArrayField(TEXT("samples"), PerBoneSamples);
    PerBonePoseSamples->SetArrayField(TEXT("invalid_transforms"), InvalidTransformDetails);
    PerBonePoseSamples->SetStringField(TEXT("coverage_note"), TEXT("Samples every skeleton bone at start, midpoint, and end using UE animation extraction; this is deterministic local-transform validation, not a rendered skinned-mesh viewport capture."));
    Object->SetObjectField(TEXT("per_bone_pose_samples"), PerBonePoseSamples);
}

FString BlueprintStatusToString(const EBlueprintStatus Status)
{
    switch (Status)
    {
    case BS_Dirty:
        return TEXT("dirty");
    case BS_Error:
        return TEXT("error");
    case BS_UpToDate:
        return TEXT("up_to_date");
    case BS_BeingCreated:
        return TEXT("being_created");
    case BS_UpToDateWithWarnings:
        return TEXT("up_to_date_with_warnings");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Status));
    }
}

void AppendBlueprintGraphs(const TArray<TObjectPtr<UEdGraph>>& Graphs, const FString& Kind, TArray<TSharedPtr<FJsonValue>>& OutGraphs)
{
    for (const TObjectPtr<UEdGraph>& GraphPtr : Graphs)
    {
        const UEdGraph* Graph = GraphPtr.Get();
        if (!Graph)
        {
            continue;
        }
        TSharedRef<FJsonObject> GraphObject = MakeShared<FJsonObject>();
        GraphObject->SetStringField(TEXT("kind"), Kind);
        GraphObject->SetStringField(TEXT("name"), Graph->GetName());
        GraphObject->SetStringField(TEXT("schema"), Graph->Schema ? Graph->Schema->GetClass()->GetName() : FString());
        GraphObject->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());
        OutGraphs.Add(ObjectValue(GraphObject));
    }
}

TArray<TSharedPtr<FJsonValue>> RigKeySampleArray(const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16)
{
    TArray<TSharedPtr<FJsonValue>> Values;
    const int32 Count = FMath::Min(Keys.Num(), MaxCount);
    Values.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        Values.Add(StringValue(Keys[Index].ToString()));
    }
    return Values;
}

TSharedRef<FJsonObject> RigKeySummaryObject(const TArray<FRigElementKey>& Keys, const int32 MaxSampleCount = 16)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("status"), TEXT("checked"));
    Object->SetNumberField(TEXT("count"), Keys.Num());
    Object->SetNumberField(TEXT("sample_limit"), MaxSampleCount);
    Object->SetArrayField(TEXT("sample"), RigKeySampleArray(Keys, MaxSampleCount));
    return Object;
}

TArray<TSharedPtr<FJsonValue>> RigControlDetailArray(URigHierarchy* Hierarchy, const TArray<FRigElementKey>& Keys, const int32 MaxCount = 16)
{
    TArray<TSharedPtr<FJsonValue>> Values;
    if (!IsValid(Hierarchy))
    {
        return Values;
    }

    const int32 Count = FMath::Min(Keys.Num(), MaxCount);
    Values.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FRigElementKey& Key = Keys[Index];
        const FRigControlElement* ControlElement = Hierarchy->Find<FRigControlElement>(Key);

        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        Object->SetStringField(TEXT("key"), Key.ToString());
        Object->SetStringField(TEXT("name"), Key.Name.ToString());
        Object->SetStringField(TEXT("parent_key"), Hierarchy->GetFirstParent(Key).ToString());
        Object->SetBoolField(TEXT("found"), ControlElement != nullptr);

        if (ControlElement != nullptr)
        {
            const FRigControlSettings& Settings = ControlElement->Settings;
            Object->SetStringField(TEXT("animation_type"), EnumToString(Settings.AnimationType));
            Object->SetStringField(TEXT("control_type"), EnumToString(Settings.ControlType));
            Object->SetStringField(TEXT("display_name"), Settings.DisplayName.ToString());
            Object->SetStringField(TEXT("primary_axis"), EnumToString(Settings.PrimaryAxis));
            Object->SetBoolField(TEXT("shape_visible"), Settings.bShapeVisible);
            Object->SetStringField(TEXT("shape_visibility"), EnumToString(Settings.ShapeVisibility));
            Object->SetStringField(TEXT("shape_name"), Settings.ShapeName.ToString());
            Object->SetArrayField(TEXT("shape_color_rgba"), LinearColorArray(Settings.ShapeColor));
            Object->SetBoolField(TEXT("supports_shape"), Settings.SupportsShape());
            Object->SetBoolField(TEXT("is_visible"), Settings.IsVisible());
            Object->SetBoolField(TEXT("is_animatable"), Settings.IsAnimatable());
            Object->SetBoolField(TEXT("is_transient_control"), Settings.bIsTransientControl);
            Object->SetBoolField(TEXT("group_with_parent_control"), Settings.bGroupWithParentControl);
            Object->SetObjectField(TEXT("initial_global_offset"), TransformObject(Hierarchy->GetGlobalControlOffsetTransform(Key, true)));
            Object->SetObjectField(TEXT("current_global_offset"), TransformObject(Hierarchy->GetGlobalControlOffsetTransform(Key, false)));
            Object->SetObjectField(TEXT("initial_local_shape"), TransformObject(Hierarchy->GetLocalControlShapeTransformByIndex(Hierarchy->GetIndex(Key), true)));
            Object->SetObjectField(TEXT("current_local_shape"), TransformObject(Hierarchy->GetLocalControlShapeTransformByIndex(Hierarchy->GetIndex(Key), false)));
            Object->SetObjectField(TEXT("initial_global_shape"), TransformObject(Hierarchy->GetGlobalControlShapeTransform(Key, true)));
            Object->SetObjectField(TEXT("current_global_shape"), TransformObject(Hierarchy->GetGlobalControlShapeTransform(Key, false)));
        }

        Values.Add(ObjectValue(Object));
    }
    return Values;
}

FString SoftObjectPathString(const FSoftObjectPath& Path)
{
    return Path.IsNull() ? FString() : Path.ToString();
}

void AppendRigTransformSamples(
    URigHierarchy* Hierarchy,
    const TArray<FRigElementKey>& Keys,
    const FString& Phase,
    const FString& ElementSet,
    TArray<TSharedPtr<FJsonValue>>& OutSamples,
    int32& OutSampledTransformCount,
    int32& OutInvalidTransformCount,
    const int32 MaxSampleCount = 8)
{
    if (!IsValid(Hierarchy))
    {
        return;
    }

    const int32 Count = FMath::Min(Keys.Num(), MaxSampleCount);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FRigElementKey& Key = Keys[Index];
        const FTransform LocalTransform = Hierarchy->GetLocalTransform(Key);
        const FTransform GlobalTransform = Hierarchy->GetGlobalTransform(Key);
        const bool bLocalInvalid = LocalTransform.ContainsNaN() || !LocalTransform.IsValid();
        const bool bGlobalInvalid = GlobalTransform.ContainsNaN() || !GlobalTransform.IsValid();

        OutSampledTransformCount += 2;
        if (bLocalInvalid)
        {
            ++OutInvalidTransformCount;
        }
        if (bGlobalInvalid)
        {
            ++OutInvalidTransformCount;
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetStringField(TEXT("phase"), Phase);
        Sample->SetStringField(TEXT("element_set"), ElementSet);
        Sample->SetStringField(TEXT("key"), Key.ToString());
        Sample->SetObjectField(TEXT("local"), TransformObject(LocalTransform));
        Sample->SetObjectField(TEXT("global"), TransformObject(GlobalTransform));
        Sample->SetBoolField(TEXT("valid"), !bLocalInvalid && !bGlobalInvalid);
        OutSamples.Add(ObjectValue(Sample));
    }
}

TArray<FTransform> BuildReferenceSkeletonComponentTransformsForValidation(const FReferenceSkeleton& RefSkeleton)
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

double QuatAngularDistanceDegrees(const FQuat& A, const FQuat& B)
{
    const FQuat NormalizedA = A.GetNormalized();
    const FQuat NormalizedB = B.GetNormalized();
    const double Dot = FMath::Abs(
        static_cast<double>(NormalizedA.X) * static_cast<double>(NormalizedB.X)
        + static_cast<double>(NormalizedA.Y) * static_cast<double>(NormalizedB.Y)
        + static_cast<double>(NormalizedA.Z) * static_cast<double>(NormalizedB.Z)
        + static_cast<double>(NormalizedA.W) * static_cast<double>(NormalizedB.W));
    return FMath::RadiansToDegrees(2.0 * FMath::Acos(FMath::Clamp(Dot, 0.0, 1.0)));
}

bool IsFiniteValidTransform(const FTransform& Transform)
{
    return !Transform.ContainsNaN() && Transform.IsValid()
        && FMath::IsFinite(Transform.GetLocation().X)
        && FMath::IsFinite(Transform.GetLocation().Y)
        && FMath::IsFinite(Transform.GetLocation().Z)
        && FMath::IsFinite(Transform.GetScale3D().X)
        && FMath::IsFinite(Transform.GetScale3D().Y)
        && FMath::IsFinite(Transform.GetScale3D().Z);
}

bool IsPositiveScaleTransform(const FTransform& Transform)
{
    const FVector Scale = Transform.GetScale3D();
    return Scale.X > UE_KINDA_SMALL_NUMBER
        && Scale.Y > UE_KINDA_SMALL_NUMBER
        && Scale.Z > UE_KINDA_SMALL_NUMBER;
}

void CompareTransforms(
    const FTransform& Expected,
    const FTransform& Actual,
    double& OutTranslationDelta,
    double& OutRotationDeltaDegrees,
    double& OutScaleDelta,
    bool& bOutMatches)
{
    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;
    OutTranslationDelta = FVector::Dist(Expected.GetLocation(), Actual.GetLocation());
    OutRotationDeltaDegrees = QuatAngularDistanceDegrees(Expected.GetRotation(), Actual.GetRotation());
    OutScaleDelta = FVector::Dist(Expected.GetScale3D(), Actual.GetScale3D());
    bOutMatches = OutTranslationDelta <= TranslationToleranceCm
        && OutRotationDeltaDegrees <= RotationToleranceDegrees
        && OutScaleDelta <= ScaleTolerance;
}

FTransform BuildVehicleWheelExpectedTransformForValidation(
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

bool ControlRigBlueprintHasShapeNameStrict(
    UControlRigBlueprint* ControlRigBlueprint,
    const FString& ShapeName,
    FString& OutReason)
{
    if (!IsValid(ControlRigBlueprint))
    {
        OutReason = TEXT("Control Rig Blueprint is unavailable");
        return false;
    }
    if (ShapeName.IsEmpty())
    {
        OutReason = TEXT("Shape name is empty");
        return false;
    }

#if WITH_EDITORONLY_DATA
    TArray<TSoftObjectPtr<UControlRigShapeLibrary>> ShapeLibraries = ControlRigBlueprint->GetShapeLibraries();
    int32 LoadedLibraryCount = 0;
    for (TSoftObjectPtr<UControlRigShapeLibrary>& ShapeLibraryPtr : ShapeLibraries)
    {
        UControlRigShapeLibrary* ShapeLibrary = ShapeLibraryPtr.IsValid() ? ShapeLibraryPtr.Get() : ShapeLibraryPtr.LoadSynchronous();
        if (IsValid(ShapeLibrary))
        {
            ++LoadedLibraryCount;
        }
    }

    TMap<FString, FString> LibraryNameMap;
    if (UControlRigShapeLibrary::GetShapeByName(FName(*ShapeName), ShapeLibraries, LibraryNameMap, false) == nullptr)
    {
        OutReason = FString::Printf(TEXT("Shape '%s' was not found in %d loaded Control Rig shape libraries"), *ShapeName, LoadedLibraryCount);
        return false;
    }
    OutReason = FString::Printf(TEXT("Shape '%s' resolved in loaded Control Rig shape libraries"), *ShapeName);
    return true;
#else
    OutReason = TEXT("Shape-library lookup requires editor-only data");
    return false;
#endif
}

FString GetAssetMetadataValue(const UObject* Asset, const TCHAR* Key)
{
#if WITH_METADATA
    if (IsValid(Asset))
    {
        if (UPackage* Package = Asset->GetOutermost())
        {
            if (const FString* Value = Package->GetMetaData().FindValue(Asset, Key))
            {
                return *Value;
            }
        }
    }
#endif
    return FString();
}

bool ImportTransformText(const FString& Text, FTransform& OutTransform)
{
    OutTransform = FTransform::Identity;
    if (Text.IsEmpty())
    {
        return false;
    }
    return TBaseStructure<FTransform>::Get()->ImportText(
        *Text,
        &OutTransform,
        nullptr,
        PPF_None,
        nullptr,
        TBaseStructure<FTransform>::Get()->GetName(),
        true) != nullptr;
}

FCodexControlRigExpectedSolve ReadControlRigExpectedSolveMetadata(const UObject* Asset)
{
    FCodexControlRigExpectedSolve Expected;
    Expected.Mode = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSolveMode"));
    if (Expected.Mode.IsEmpty())
    {
        return Expected;
    }

    Expected.bPresent = true;
    if (Expected.Mode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase)
        || Expected.Mode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase))
    {
        Expected.bPresent = false;
        return Expected;
    }
    if (!Expected.Mode.Equals(TEXT("expected_set_transform"), ESearchCase::IgnoreCase))
    {
        Expected.InvalidReason = FString::Printf(TEXT("Unsupported CodexControlRigSolveMode metadata: %s"), *Expected.Mode);
        return Expected;
    }

    const FString TargetBone = GetAssetMetadataValue(Asset, TEXT("CodexControlRigTargetBone"));
    if (TargetBone.IsEmpty())
    {
        Expected.InvalidReason = TEXT("CodexControlRigTargetBone metadata is missing");
        return Expected;
    }
    Expected.TargetBone = FName(*TargetBone);

    const FString TranslationOffsetText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigTranslationOffset"));
    if (!Expected.TranslationOffset.InitFromString(TranslationOffsetText))
    {
        Expected.InvalidReason = FString::Printf(TEXT("CodexControlRigTranslationOffset metadata could not be parsed: %s"), *TranslationOffsetText);
        return Expected;
    }

    const FString ExpectedTransformText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigExpectedGlobalTransform"));
    if (!ImportTransformText(ExpectedTransformText, Expected.ExpectedGlobalTransform))
    {
        Expected.InvalidReason = FString::Printf(TEXT("CodexControlRigExpectedGlobalTransform metadata could not be parsed: %s"), *ExpectedTransformText);
        return Expected;
    }

    const FString PropagateText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigPropagateToChildren"));
    Expected.bPropagateToChildren = !PropagateText.Equals(TEXT("false"), ESearchCase::IgnoreCase);
    Expected.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSourceAsset"));
    Expected.bValid = true;
    return Expected;
}

bool TryParseMetadataDouble(const FString& Text, double& OutValue)
{
    OutValue = 0.0;
    if (Text.IsEmpty())
    {
        return false;
    }
    OutValue = FCString::Atod(*Text);
    return FMath::IsFinite(OutValue);
}

FCodexControlRigVehicleWheelSolve ReadControlRigVehicleWheelSolveMetadata(const UObject* Asset)
{
    FCodexControlRigVehicleWheelSolve Solve;
    const FString Mode = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSolveMode"));
    if (!Mode.Equals(TEXT("vehicle_wheel_spin_steer"), ESearchCase::IgnoreCase)
        && !Mode.Equals(TEXT("vehicle-wheel-spin-steer"), ESearchCase::IgnoreCase))
    {
        return Solve;
    }

    Solve.bPresent = true;
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleWheelRadiusCm")), Solve.WheelRadiusCm)
        || Solve.WheelRadiusCm <= UE_KINDA_SMALL_NUMBER)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleWheelRadiusCm metadata is missing, invalid, or non-positive");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDriveDistanceCm")), Solve.DriveDistanceCm)
        || FMath::Abs(Solve.DriveDistanceCm) <= UE_KINDA_SMALL_NUMBER)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleDriveDistanceCm metadata is missing, invalid, or zero");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSteerDegrees")), Solve.SteerDegrees)
        || FMath::Abs(Solve.SteerDegrees) > 75.0)
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleSteerDegrees metadata is missing, invalid, or outside +/-75 degrees");
        return Solve;
    }
    if (!TryParseMetadataDouble(GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSpinDegrees")), Solve.SpinDegrees))
    {
        Solve.InvalidReason = TEXT("CodexControlRigVehicleSpinDegrees metadata is missing or invalid");
        return Solve;
    }
    Solve.bDynamicControls = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDynamicControls")).Equals(TEXT("true"), ESearchCase::IgnoreCase);
    if (Solve.bDynamicControls)
    {
        const FString DriveControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleDriveControlName"));
        if (DriveControlName.IsEmpty())
        {
            Solve.InvalidReason = TEXT("CodexControlRigVehicleDriveControlName metadata is missing for dynamic vehicle solve");
            return Solve;
        }
        Solve.DriveControlName = FName(*DriveControlName);

        const FString SteerControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleSteerControlName"));
        if (SteerControlName.IsEmpty())
        {
            Solve.InvalidReason = TEXT("CodexControlRigVehicleSteerControlName metadata is missing for dynamic vehicle solve");
            return Solve;
        }
        Solve.SteerControlName = FName(*SteerControlName);
    }

    const FString WheelCountText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigVehicleWheelCount"));
    const int32 WheelCount = FCString::Atoi(*WheelCountText);
    if (WheelCount <= 0 || WheelCount > 8)
    {
        Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheelCount metadata is invalid: %s"), *WheelCountText);
        return Solve;
    }

    for (int32 Index = 0; Index < WheelCount; ++Index)
    {
        FCodexControlRigVehicleWheelSample Sample;
        const FString BoneName = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone"), Index));
        if (BoneName.IsEmpty())
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dBone metadata is missing"), Index);
            return Solve;
        }
        Sample.Bone = FName(*BoneName);
        Sample.Axle = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle"), Index));
        if (!Sample.Axle.Equals(TEXT("front"), ESearchCase::IgnoreCase)
            && !Sample.Axle.Equals(TEXT("rear"), ESearchCase::IgnoreCase))
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dAxle metadata must be front or rear"), Index);
            return Solve;
        }
        const FString ReferenceTransformText = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform"), Index));
        if (!ReferenceTransformText.IsEmpty())
        {
            if (!ImportTransformText(ReferenceTransformText, Sample.ReferenceGlobalTransform))
            {
                Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform metadata could not be parsed: %s"), Index, *ReferenceTransformText);
                return Solve;
            }
            Sample.ReferenceGlobalTransform.NormalizeRotation();
        }
        else if (Solve.bDynamicControls)
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dReferenceGlobalTransform metadata is missing for dynamic vehicle solve"), Index);
            return Solve;
        }
        const FString ExpectedTransformText = GetAssetMetadataValue(Asset, *FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform"), Index));
        if (!ImportTransformText(ExpectedTransformText, Sample.ExpectedGlobalTransform))
        {
            Solve.InvalidReason = FString::Printf(TEXT("CodexControlRigVehicleWheel%dExpectedGlobalTransform metadata could not be parsed: %s"), Index, *ExpectedTransformText);
            return Solve;
        }
        Sample.ExpectedGlobalTransform.NormalizeRotation();
        if (ReferenceTransformText.IsEmpty())
        {
            Sample.ReferenceGlobalTransform = Sample.ExpectedGlobalTransform;
        }
        Solve.Wheels.Add(Sample);
    }

    Solve.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigSourceAsset"));
    Solve.bValid = true;
    return Solve;
}

FCodexControlRigControlFixture ReadControlRigControlFixtureMetadata(const UObject* Asset)
{
    FCodexControlRigControlFixture Fixture;
    Fixture.Fixture = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlFixture"));
    if (Fixture.Fixture.IsEmpty())
    {
        return Fixture;
    }

    Fixture.bPresent = true;
    if (!Fixture.Fixture.Equals(TEXT("source_fk_control"), ESearchCase::IgnoreCase))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("Unsupported CodexControlRigControlFixture metadata: %s"), *Fixture.Fixture);
        return Fixture;
    }

    const FString ControlName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlName"));
    if (ControlName.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlName metadata is missing");
        return Fixture;
    }
    Fixture.ControlName = FName(*ControlName);

    const FString TargetBone = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlTargetBone"));
    if (TargetBone.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlTargetBone metadata is missing");
        return Fixture;
    }
    Fixture.TargetBone = FName(*TargetBone);

    Fixture.ControlType = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlType"));
    if (Fixture.ControlType.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlType metadata is missing");
        return Fixture;
    }

    Fixture.bShapeVisible = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeVisible")).Equals(TEXT("true"), ESearchCase::IgnoreCase);
    Fixture.ShapeName = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeName"));
    Fixture.ShapeColor = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeColor"));
    if (Fixture.ShapeName.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlShapeName metadata is missing");
        return Fixture;
    }
    if (Fixture.ShapeColor.IsEmpty())
    {
        Fixture.InvalidReason = TEXT("CodexControlRigControlShapeColor metadata is missing");
        return Fixture;
    }

    const FString ShapeTransformText = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlShapeTransform"));
    if (!ImportTransformText(ShapeTransformText, Fixture.ShapeTransform))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("CodexControlRigControlShapeTransform metadata could not be parsed: %s"), *ShapeTransformText);
        return Fixture;
    }
    Fixture.ShapeTransform.NormalizeRotation();
    Fixture.bShapeTransformPresent = true;
    if (!IsFiniteValidTransform(Fixture.ShapeTransform) || !IsPositiveScaleTransform(Fixture.ShapeTransform))
    {
        Fixture.InvalidReason = FString::Printf(TEXT("CodexControlRigControlShapeTransform metadata is not finite, valid, positive-scale transform: %s"), *ShapeTransformText);
        return Fixture;
    }

    Fixture.SourceAssetPath = GetAssetMetadataValue(Asset, TEXT("CodexControlRigControlSourceAsset"));
    Fixture.bValid = true;
    return Fixture;
}

void FillControlRigExpectedSetTransformGoldenPoseComparison(
    const FCodexControlRigExpectedSolve& Expected,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = true;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), TEXT("authored_set_transform_forward_solve_vs_expected_global_transform"));
    OutGoldenPose->SetStringField(TEXT("source"), TEXT("Codex-authored FRigUnit_SetTransform RigVM node compared to URigHierarchy global transform after BeginExecution"));
    OutGoldenPose->SetStringField(TEXT("solve_mode"), Expected.Mode);
    OutGoldenPose->SetStringField(TEXT("target_bone"), Expected.TargetBone.ToString());
    OutGoldenPose->SetArrayField(TEXT("translation_offset"), VectorArray(Expected.TranslationOffset));
    OutGoldenPose->SetObjectField(TEXT("expected_global"), TransformObject(Expected.ExpectedGlobalTransform));
    OutGoldenPose->SetBoolField(TEXT("propagate_to_children"), Expected.bPropagateToChildren);
    OutGoldenPose->SetStringField(TEXT("source_asset"), Expected.SourceAssetPath);
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!Expected.bValid)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), Expected.InvalidReason.IsEmpty() ? TEXT("Expected solve metadata is invalid") : Expected.InvalidReason);
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        return;
    }

    const FRigElementKey TargetKey(Expected.TargetBone, ERigElementType::Bone);
    if (!RuntimeHierarchy->Contains(TargetKey))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), FString::Printf(TEXT("Runtime hierarchy does not contain expected target bone: %s"), *Expected.TargetBone.ToString()));
        OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), 0);
        return;
    }

    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;

    const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(TargetKey);
    const double TranslationDelta = FVector::Dist(RuntimeTransform.GetLocation(), Expected.ExpectedGlobalTransform.GetLocation());
    const double RotationDelta = QuatAngularDistanceDegrees(RuntimeTransform.GetRotation(), Expected.ExpectedGlobalTransform.GetRotation());
    const double ScaleDelta = FVector::Dist(RuntimeTransform.GetScale3D(), Expected.ExpectedGlobalTransform.GetScale3D());
    bOutComparisonPassed = TranslationDelta <= TranslationToleranceCm
        && RotationDelta <= RotationToleranceDegrees
        && ScaleDelta <= ScaleTolerance;

    TArray<TSharedPtr<FJsonValue>> Samples;
    TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
    Sample->SetStringField(TEXT("bone"), Expected.TargetBone.ToString());
    Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
    Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
    Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
    Sample->SetBoolField(TEXT("matches"), bOutComparisonPassed);
    Sample->SetObjectField(TEXT("expected_global"), TransformObject(Expected.ExpectedGlobalTransform));
    Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
    Samples.Add(ObjectValue(Sample));

    TArray<TSharedPtr<FJsonValue>> Mismatches;
    if (!bOutComparisonPassed)
    {
        Mismatches.Add(ObjectValue(Sample));
    }

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), 1);
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), 1);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), 0);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), bOutComparisonPassed ? 0 : 1);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), TranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), RotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), ScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve pose matched the authored expected global transform within tolerance")
            : TEXT("Runtime forward-solve pose did not match the authored expected global transform within tolerance"));
}

void FillControlRigVehicleWheelGoldenPoseComparison(
    const FCodexControlRigVehicleWheelSolve& VehicleSolve,
    UControlRig* RigInstance,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = true;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), VehicleSolve.bDynamicControls
        ? TEXT("dynamic_vehicle_drive_and_steer_control_samples_vs_expected_wheel_transforms")
        : TEXT("authored_vehicle_wheel_spin_steer_forward_solve_vs_expected_global_transforms"));
    OutGoldenPose->SetStringField(TEXT("source"), VehicleSolve.bDynamicControls
        ? TEXT("Codex-authored FRigUnit_CodexVehicleWheelDrive fed by DriveDistanceCm and SteerDegrees controls; each test frame is evaluated through UControlRig and compared to expected wheel transforms")
        : TEXT("Codex-authored FRigUnit_SetTransform nodes for four wheel bones compared to URigHierarchy global transforms after BeginExecution"));
    OutGoldenPose->SetStringField(TEXT("solve_mode"), TEXT("vehicle_wheel_spin_steer"));
    OutGoldenPose->SetNumberField(TEXT("wheel_radius_cm"), VehicleSolve.WheelRadiusCm);
    OutGoldenPose->SetNumberField(TEXT("drive_distance_cm"), VehicleSolve.DriveDistanceCm);
    OutGoldenPose->SetNumberField(TEXT("steer_degrees"), VehicleSolve.SteerDegrees);
    OutGoldenPose->SetNumberField(TEXT("spin_degrees"), VehicleSolve.SpinDegrees);
    OutGoldenPose->SetBoolField(TEXT("dynamic_controls"), VehicleSolve.bDynamicControls);
    OutGoldenPose->SetStringField(TEXT("drive_control_name"), VehicleSolve.DriveControlName.ToString());
    OutGoldenPose->SetStringField(TEXT("steer_control_name"), VehicleSolve.SteerControlName.ToString());
    OutGoldenPose->SetStringField(TEXT("source_asset"), VehicleSolve.SourceAssetPath);
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!VehicleSolve.bValid)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), VehicleSolve.InvalidReason.IsEmpty() ? TEXT("Vehicle wheel solve metadata is invalid") : VehicleSolve.InvalidReason);
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        return;
    }

    if (VehicleSolve.bDynamicControls)
    {
        if (!IsValid(RigInstance))
        {
            OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
            OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig instance was unavailable for dynamic vehicle control samples"));
            return;
        }

        const FRigElementKey DriveControlKey(VehicleSolve.DriveControlName, ERigElementType::Control);
        const FRigElementKey SteerControlKey(VehicleSolve.SteerControlName, ERigElementType::Control);
        const bool bDriveControlFound = RuntimeHierarchy->Contains(DriveControlKey);
        const bool bSteerControlFound = RuntimeHierarchy->Contains(SteerControlKey);
        OutGoldenPose->SetBoolField(TEXT("drive_control_found"), bDriveControlFound);
        OutGoldenPose->SetBoolField(TEXT("steer_control_found"), bSteerControlFound);
        if (!bDriveControlFound || !bSteerControlFound)
        {
            OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
            OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Dynamic vehicle controls were not present in the runtime hierarchy"));
            return;
        }

        TArray<FCodexControlRigVehicleControlSample> ControlSamples;
        ControlSamples.Add({TEXT("forward_left"), VehicleSolve.DriveDistanceCm, VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("reverse_left"), -VehicleSolve.DriveDistanceCm, VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("forward_right"), VehicleSolve.DriveDistanceCm, -VehicleSolve.SteerDegrees});
        ControlSamples.Add({TEXT("reverse_right"), -VehicleSolve.DriveDistanceCm, -VehicleSolve.SteerDegrees});

        int32 ComparedBoneCount = 0;
        int32 MissingExpectedBoneCount = 0;
        int32 MismatchedBoneCount = 0;
        int32 EvaluatedSampleCount = 0;
        double MaxTranslationDelta = 0.0;
        double MaxRotationDelta = 0.0;
        double MaxScaleDelta = 0.0;
        TArray<TSharedPtr<FJsonValue>> Samples;
        TArray<TSharedPtr<FJsonValue>> Mismatches;

        for (const FCodexControlRigVehicleControlSample& ControlSample : ControlSamples)
        {
            RigInstance->SetControlValue<float>(VehicleSolve.DriveControlName, static_cast<float>(ControlSample.DriveDistanceCm), false, FRigControlModifiedContext(), false, false);
            RigInstance->SetControlValue<float>(VehicleSolve.SteerControlName, static_cast<float>(ControlSample.SteerDegrees), false, FRigControlModifiedContext(), false, false);
            RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
            RigInstance->Evaluate_AnyThread();
            ++EvaluatedSampleCount;

            for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
            {
                const FRigElementKey WheelKey(Wheel.Bone, ERigElementType::Bone);
                if (!RuntimeHierarchy->Contains(WheelKey))
                {
                    ++MissingExpectedBoneCount;
                    TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
                    Mismatch->SetStringField(TEXT("frame"), ControlSample.Label);
                    Mismatch->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
                    Mismatch->SetStringField(TEXT("axle"), Wheel.Axle);
                    Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime hierarchy does not contain expected wheel bone"));
                    Mismatches.Add(ObjectValue(Mismatch));
                    continue;
                }

                const bool bFrontAxle = Wheel.Axle.Equals(TEXT("front"), ESearchCase::IgnoreCase);
                const FTransform ExpectedGlobalTransform = BuildVehicleWheelExpectedTransformForValidation(
                    Wheel.ReferenceGlobalTransform,
                    bFrontAxle,
                    VehicleSolve.WheelRadiusCm,
                    ControlSample.DriveDistanceCm,
                    ControlSample.SteerDegrees);
                const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(WheelKey);

                double TranslationDelta = 0.0;
                double RotationDeltaDegrees = 0.0;
                double ScaleDelta = 0.0;
                bool bMatches = false;
                CompareTransforms(
                    ExpectedGlobalTransform,
                    RuntimeTransform,
                    TranslationDelta,
                    RotationDeltaDegrees,
                    ScaleDelta,
                    bMatches);

                ++ComparedBoneCount;
                MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
                MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDeltaDegrees);
                MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);
                if (!bMatches)
                {
                    ++MismatchedBoneCount;
                }

                TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
                Sample->SetStringField(TEXT("frame"), ControlSample.Label);
                Sample->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
                Sample->SetStringField(TEXT("axle"), Wheel.Axle);
                Sample->SetNumberField(TEXT("drive_distance_cm"), ControlSample.DriveDistanceCm);
                Sample->SetNumberField(TEXT("steer_degrees"), ControlSample.SteerDegrees);
                Sample->SetNumberField(TEXT("spin_degrees"), FMath::RadiansToDegrees(ControlSample.DriveDistanceCm / VehicleSolve.WheelRadiusCm));
                Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
                Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDeltaDegrees);
                Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
                Sample->SetBoolField(TEXT("matches"), bMatches);
                Sample->SetObjectField(TEXT("reference_global"), TransformObject(Wheel.ReferenceGlobalTransform));
                Sample->SetObjectField(TEXT("expected_global"), TransformObject(ExpectedGlobalTransform));
                Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
                Samples.Add(ObjectValue(Sample));

                if (!bMatches)
                {
                    Mismatches.Add(ObjectValue(Sample));
                }
            }
        }

        bOutComparisonPassed = EvaluatedSampleCount == ControlSamples.Num()
            && ComparedBoneCount == ControlSamples.Num() * VehicleSolve.Wheels.Num()
            && MissingExpectedBoneCount == 0
            && MismatchedBoneCount == 0;

        OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
        OutGoldenPose->SetNumberField(TEXT("test_frame_count"), ControlSamples.Num());
        OutGoldenPose->SetNumberField(TEXT("evaluated_test_frame_count"), EvaluatedSampleCount);
        OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), ControlSamples.Num() * VehicleSolve.Wheels.Num());
        OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
        OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
        OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
        OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
        OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
        OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
        OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
        OutGoldenPose->SetStringField(
            TEXT("reason"),
            bOutComparisonPassed
                ? TEXT("Dynamic vehicle controls matched expected forward, reverse, left, and right wheel spin/steer poses within tolerance")
                : TEXT("Dynamic vehicle controls did not match expected forward, reverse, left, and right wheel spin/steer poses within tolerance"));
        return;
    }

    int32 ComparedBoneCount = 0;
    int32 MissingExpectedBoneCount = 0;
    int32 MismatchedBoneCount = 0;
    double MaxTranslationDelta = 0.0;
    double MaxRotationDelta = 0.0;
    double MaxScaleDelta = 0.0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    TArray<TSharedPtr<FJsonValue>> Mismatches;

    for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
    {
        const FRigElementKey WheelKey(Wheel.Bone, ERigElementType::Bone);
        if (!RuntimeHierarchy->Contains(WheelKey))
        {
            ++MissingExpectedBoneCount;
            TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
            Mismatch->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
            Mismatch->SetStringField(TEXT("axle"), Wheel.Axle);
            Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime hierarchy does not contain expected wheel bone"));
            Mismatches.Add(ObjectValue(Mismatch));
            continue;
        }

        ++ComparedBoneCount;
        const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(WheelKey);
        double TranslationDelta = 0.0;
        double RotationDeltaDegrees = 0.0;
        double ScaleDelta = 0.0;
        bool bMatches = false;
        CompareTransforms(
            Wheel.ExpectedGlobalTransform,
            RuntimeTransform,
            TranslationDelta,
            RotationDeltaDegrees,
            ScaleDelta,
            bMatches);

        MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
        MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDeltaDegrees);
        MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);
        if (!bMatches)
        {
            ++MismatchedBoneCount;
        }

        TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
        Sample->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
        Sample->SetStringField(TEXT("axle"), Wheel.Axle);
        Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
        Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDeltaDegrees);
        Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
        Sample->SetBoolField(TEXT("matches"), bMatches);
        Sample->SetObjectField(TEXT("expected_global"), TransformObject(Wheel.ExpectedGlobalTransform));
        Sample->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
        Samples.Add(ObjectValue(Sample));

        if (!bMatches)
        {
            Mismatches.Add(ObjectValue(Sample));
        }
    }

    bOutComparisonPassed = ComparedBoneCount == VehicleSolve.Wheels.Num()
        && MissingExpectedBoneCount == 0
        && MismatchedBoneCount == 0;

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), VehicleSolve.Wheels.Num());
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeHierarchy->GetBoneKeys(true).Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve wheel pose matched the authored spin and steering test frame within tolerance")
            : TEXT("Runtime forward-solve wheel pose did not match the authored spin and steering test frame within tolerance"));
}

void FillControlRigNoOpGoldenPoseComparison(
    USkeletalMesh* PreviewMesh,
    URigHierarchy* RuntimeHierarchy,
    const TSharedRef<FJsonObject>& OutGoldenPose,
    bool& bOutComparisonAvailable,
    bool& bOutComparisonPassed)
{
    bOutComparisonAvailable = false;
    bOutComparisonPassed = false;

    OutGoldenPose->SetStringField(TEXT("method"), TEXT("no_op_forward_solve_vs_preview_mesh_reference_pose"));
    OutGoldenPose->SetStringField(TEXT("source"), TEXT("USkeletalMesh.GetRefSkeleton component-space ref pose compared to URigHierarchy global transforms after BeginExecution"));
    OutGoldenPose->SetNumberField(TEXT("translation_tolerance_cm"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("rotation_tolerance_degrees"), 0.1);
    OutGoldenPose->SetNumberField(TEXT("scale_tolerance"), 0.001);

    if (!IsValid(PreviewMesh))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("not_available"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Control Rig has no resolved preview skeletal mesh, so no reference-pose golden frame is available"));
        return;
    }
    if (!IsValid(RuntimeHierarchy))
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime Control Rig hierarchy was unavailable after forward solve"));
        bOutComparisonAvailable = true;
        return;
    }

    const FReferenceSkeleton& RefSkeleton = PreviewMesh->GetRefSkeleton();
    const int32 RefBoneCount = RefSkeleton.GetNum();
    const TArray<FTransform> ExpectedComponentTransforms = BuildReferenceSkeletonComponentTransformsForValidation(RefSkeleton);
    if (RefBoneCount <= 0 || ExpectedComponentTransforms.Num() < RefBoneCount)
    {
        OutGoldenPose->SetStringField(TEXT("status"), TEXT("failed"));
        OutGoldenPose->SetStringField(TEXT("reason"), TEXT("Preview skeletal mesh reference pose is empty"));
        bOutComparisonAvailable = true;
        return;
    }

    TMap<FName, FTransform> ExpectedByBoneName;
    ExpectedByBoneName.Reserve(RefBoneCount);
    for (int32 BoneIndex = 0; BoneIndex < RefBoneCount; ++BoneIndex)
    {
        ExpectedByBoneName.Add(RefSkeleton.GetBoneName(BoneIndex), ExpectedComponentTransforms[BoneIndex]);
    }

    constexpr double TranslationToleranceCm = 0.1;
    constexpr double RotationToleranceDegrees = 0.1;
    constexpr double ScaleTolerance = 0.001;

    const TArray<FRigElementKey> RuntimeBoneKeys = RuntimeHierarchy->GetBoneKeys(true);
    int32 ComparedBoneCount = 0;
    int32 MissingExpectedBoneCount = 0;
    int32 MismatchedBoneCount = 0;
    double MaxTranslationDelta = 0.0;
    double MaxRotationDelta = 0.0;
    double MaxScaleDelta = 0.0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    TArray<TSharedPtr<FJsonValue>> Mismatches;

    for (const FRigElementKey& RuntimeBoneKey : RuntimeBoneKeys)
    {
        const FTransform* ExpectedTransform = ExpectedByBoneName.Find(RuntimeBoneKey.Name);
        if (!ExpectedTransform)
        {
            ++MissingExpectedBoneCount;
            if (Mismatches.Num() < 16)
            {
                TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
                Mismatch->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
                Mismatch->SetStringField(TEXT("reason"), TEXT("Runtime bone was not found in the preview skeletal mesh reference skeleton"));
                Mismatches.Add(ObjectValue(Mismatch));
            }
            continue;
        }

        ++ComparedBoneCount;
        const FTransform RuntimeTransform = RuntimeHierarchy->GetGlobalTransform(RuntimeBoneKey);
        const double TranslationDelta = FVector::Dist(RuntimeTransform.GetLocation(), ExpectedTransform->GetLocation());
        const double RotationDelta = QuatAngularDistanceDegrees(RuntimeTransform.GetRotation(), ExpectedTransform->GetRotation());
        const double ScaleDelta = FVector::Dist(RuntimeTransform.GetScale3D(), ExpectedTransform->GetScale3D());
        MaxTranslationDelta = FMath::Max(MaxTranslationDelta, TranslationDelta);
        MaxRotationDelta = FMath::Max(MaxRotationDelta, RotationDelta);
        MaxScaleDelta = FMath::Max(MaxScaleDelta, ScaleDelta);

        const bool bMatches = TranslationDelta <= TranslationToleranceCm
            && RotationDelta <= RotationToleranceDegrees
            && ScaleDelta <= ScaleTolerance;
        if (!bMatches)
        {
            ++MismatchedBoneCount;
        }

        if (Samples.Num() < 16)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
            Sample->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
            Sample->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
            Sample->SetNumberField(TEXT("scale_delta"), ScaleDelta);
            Sample->SetBoolField(TEXT("matches"), bMatches);
            Samples.Add(ObjectValue(Sample));
        }

        if (!bMatches && Mismatches.Num() < 16)
        {
            TSharedRef<FJsonObject> Mismatch = MakeShared<FJsonObject>();
            Mismatch->SetStringField(TEXT("bone"), RuntimeBoneKey.Name.ToString());
            Mismatch->SetNumberField(TEXT("translation_delta_cm"), TranslationDelta);
            Mismatch->SetNumberField(TEXT("rotation_delta_degrees"), RotationDelta);
            Mismatch->SetNumberField(TEXT("scale_delta"), ScaleDelta);
            Mismatch->SetObjectField(TEXT("expected_global"), TransformObject(*ExpectedTransform));
            Mismatch->SetObjectField(TEXT("runtime_global"), TransformObject(RuntimeTransform));
            Mismatches.Add(ObjectValue(Mismatch));
        }
    }

    bOutComparisonAvailable = true;
    bOutComparisonPassed = ComparedBoneCount > 0 && MissingExpectedBoneCount == 0 && MismatchedBoneCount == 0;

    OutGoldenPose->SetStringField(TEXT("status"), bOutComparisonPassed ? TEXT("checked") : TEXT("failed"));
    OutGoldenPose->SetStringField(TEXT("preview_mesh"), PreviewMesh->GetPathName());
    OutGoldenPose->SetNumberField(TEXT("expected_bone_count"), RefBoneCount);
    OutGoldenPose->SetNumberField(TEXT("runtime_bone_count"), RuntimeBoneKeys.Num());
    OutGoldenPose->SetNumberField(TEXT("compared_bone_count"), ComparedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("missing_expected_bone_count"), MissingExpectedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("mismatched_bone_count"), MismatchedBoneCount);
    OutGoldenPose->SetNumberField(TEXT("max_translation_delta_cm"), MaxTranslationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_rotation_delta_degrees"), MaxRotationDelta);
    OutGoldenPose->SetNumberField(TEXT("max_scale_delta"), MaxScaleDelta);
    OutGoldenPose->SetArrayField(TEXT("samples"), Samples);
    OutGoldenPose->SetArrayField(TEXT("mismatches"), Mismatches);
    OutGoldenPose->SetStringField(
        TEXT("reason"),
        bOutComparisonPassed
            ? TEXT("Runtime forward-solve pose matched the no-op preview reference pose within tolerance")
            : TEXT("Runtime forward-solve pose did not match the no-op preview reference pose within tolerance"));
}

FString TruncatedRigVMDefaultValue(const FString& Value)
{
    constexpr int32 MaxDefaultValueChars = 512;
    if (Value.Len() <= MaxDefaultValueChars)
    {
        return Value;
    }
    return Value.Left(MaxDefaultValueChars) + TEXT("...");
}

TArray<TSharedPtr<FJsonValue>> RigVMPinPathArray(const TArray<URigVMPin*>& Pins, const int32 MaxItems)
{
    TArray<TSharedPtr<FJsonValue>> Output;
    const int32 Count = FMath::Min(Pins.Num(), MaxItems);
    Output.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const URigVMPin* Pin = Pins[Index];
        if (IsValid(Pin))
        {
            Output.Add(StringValue(Pin->GetPinPath(true)));
        }
    }
    return Output;
}

TSharedRef<FJsonObject> RigVMPinObject(const URigVMPin* Pin)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    if (!IsValid(Pin))
    {
        Object->SetStringField(TEXT("status"), TEXT("invalid"));
        return Object;
    }

    const TArray<URigVMPin*> LinkedSourcePins = Pin->GetLinkedSourcePins(false);
    const TArray<URigVMPin*> LinkedTargetPins = Pin->GetLinkedTargetPins(false);
    const FString DefaultValue = Pin->GetDefaultValue();

    Object->SetStringField(TEXT("status"), TEXT("checked"));
    Object->SetStringField(TEXT("name"), Pin->GetName());
    Object->SetStringField(TEXT("path"), Pin->GetPinPath(true));
    Object->SetStringField(TEXT("segment_path"), Pin->GetSegmentPath(true));
    Object->SetStringField(TEXT("display_name"), Pin->GetDisplayName().ToString());
    Object->SetStringField(TEXT("direction"), EnumToString(Pin->GetDirection()));
    Object->SetStringField(TEXT("cpp_type"), Pin->GetCPPType());
    Object->SetStringField(TEXT("default_value"), TruncatedRigVMDefaultValue(DefaultValue));
    Object->SetBoolField(TEXT("has_default_value"), !DefaultValue.IsEmpty());
    Object->SetNumberField(TEXT("linked_source_count"), LinkedSourcePins.Num());
    Object->SetNumberField(TEXT("linked_target_count"), LinkedTargetPins.Num());
    Object->SetArrayField(TEXT("linked_sources"), RigVMPinPathArray(LinkedSourcePins, 8));
    Object->SetArrayField(TEXT("linked_targets"), RigVMPinPathArray(LinkedTargetPins, 8));
    return Object;
}

TSharedRef<FJsonObject> ControlRigRigVMGraphReport(UControlRigBlueprint* ControlRigBlueprint)
{
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("source"), TEXT("URigVMBlueprint::GetRigVMClient, FRigVMClient::GetAllModels, URigVMGraph::GetNodes, and URigVMPin link/default APIs"));

    if (!IsValid(ControlRigBlueprint))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("Asset is not a UControlRigBlueprint"));
        return Report;
    }

    URigVMBlueprint* RigVMBlueprint = Cast<URigVMBlueprint>(ControlRigBlueprint);
    if (!IsValid(RigVMBlueprint))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("Control Rig Blueprint is not a URigVMBlueprint"));
        return Report;
    }

    FRigVMClient* RigVMClient = RigVMBlueprint->GetRigVMClient();
    if (RigVMClient == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("RigVM client is unavailable"));
        return Report;
    }

    const URigVMGraph* DefaultModel = RigVMClient->GetDefaultModel();
    const TArray<URigVMGraph*> Models = RigVMClient->GetAllModels(false, true);
    TArray<TSharedPtr<FJsonValue>> ModelObjects;
    ModelObjects.Reserve(Models.Num());

    int32 TotalNodeCount = 0;
    int32 TotalUnitNodeCount = 0;
    bool bContainsBeginExecutionUnit = false;
    bool bContainsSetTransformUnit = false;
    bool bContainsGetControlFloatUnit = false;
    bool bContainsCodexVehicleWheelDriveUnit = false;

    for (const URigVMGraph* Model : Models)
    {
        if (!IsValid(Model))
        {
            continue;
        }

        TSharedRef<FJsonObject> ModelObject = MakeShared<FJsonObject>();
        const TArray<URigVMNode*>& Nodes = Model->GetNodes();
        TArray<TSharedPtr<FJsonValue>> NodeObjects;
        const int32 MaxNodesToSample = 64;
        NodeObjects.Reserve(FMath::Min(Nodes.Num(), MaxNodesToSample));

        int32 ModelUnitNodeCount = 0;
        int32 ModelSetTransformNodeCount = 0;
        int32 ModelBeginExecutionNodeCount = 0;
        int32 ModelGetControlFloatNodeCount = 0;
        int32 ModelCodexVehicleWheelDriveNodeCount = 0;

        for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
        {
            const URigVMNode* Node = Nodes[NodeIndex];
            if (!IsValid(Node))
            {
                continue;
            }

            ++TotalNodeCount;

            const URigVMUnitNode* UnitNode = Cast<URigVMUnitNode>(Node);
            UScriptStruct* ScriptStruct = UnitNode ? UnitNode->GetScriptStruct() : nullptr;
            const bool bIsUnitNode = UnitNode != nullptr;
            const bool bIsBeginExecution = ScriptStruct == FRigUnit_BeginExecution::StaticStruct();
            const bool bIsSetTransform = ScriptStruct == FRigUnit_SetTransform::StaticStruct();
            const bool bIsGetControlFloat = ScriptStruct == FRigUnit_GetControlFloat::StaticStruct();
            const bool bIsCodexVehicleWheelDrive = ScriptStruct == FRigUnit_CodexVehicleWheelDrive::StaticStruct();
            if (bIsUnitNode)
            {
                ++TotalUnitNodeCount;
                ++ModelUnitNodeCount;
            }
            if (bIsBeginExecution)
            {
                bContainsBeginExecutionUnit = true;
                ++ModelBeginExecutionNodeCount;
            }
            if (bIsSetTransform)
            {
                bContainsSetTransformUnit = true;
                ++ModelSetTransformNodeCount;
            }
            if (bIsGetControlFloat)
            {
                bContainsGetControlFloatUnit = true;
                ++ModelGetControlFloatNodeCount;
            }
            if (bIsCodexVehicleWheelDrive)
            {
                bContainsCodexVehicleWheelDriveUnit = true;
                ++ModelCodexVehicleWheelDriveNodeCount;
            }

            if (NodeObjects.Num() >= MaxNodesToSample)
            {
                continue;
            }

            TSharedRef<FJsonObject> NodeObject = MakeShared<FJsonObject>();
            NodeObject->SetStringField(TEXT("name"), Node->GetName());
            NodeObject->SetStringField(TEXT("path"), Node->GetNodePath(true));
            NodeObject->SetStringField(TEXT("class"), Node->GetClass() ? Node->GetClass()->GetName() : FString());
            NodeObject->SetStringField(TEXT("title"), Node->GetNodeTitle());
            const FVector2D NodePosition = Node->GetPosition();
            TSharedRef<FJsonObject> PositionObject = MakeShared<FJsonObject>();
            PositionObject->SetNumberField(TEXT("x"), NodePosition.X);
            PositionObject->SetNumberField(TEXT("y"), NodePosition.Y);
            NodeObject->SetObjectField(TEXT("position"), PositionObject);
            NodeObject->SetBoolField(TEXT("is_unit_node"), bIsUnitNode);
            NodeObject->SetBoolField(TEXT("is_begin_execution_unit"), bIsBeginExecution);
            NodeObject->SetBoolField(TEXT("is_set_transform_unit"), bIsSetTransform);
            NodeObject->SetBoolField(TEXT("is_get_control_float_unit"), bIsGetControlFloat);
            NodeObject->SetBoolField(TEXT("is_codex_vehicle_wheel_drive_unit"), bIsCodexVehicleWheelDrive);
            NodeObject->SetStringField(TEXT("script_struct"), ScriptStruct ? ScriptStruct->GetPathName() : FString());
            NodeObject->SetStringField(TEXT("method"), UnitNode ? UnitNode->GetMethodName().ToString() : FString());
            NodeObject->SetStringField(TEXT("event_name"), UnitNode ? UnitNode->GetEventName().ToString() : FString());

            const TArray<URigVMPin*> Pins = Node->GetAllPinsRecursively();
            TArray<TSharedPtr<FJsonValue>> PinObjects;
            const int32 MaxPinsToSample = 96;
            PinObjects.Reserve(FMath::Min(Pins.Num(), MaxPinsToSample));
            int32 PinsWithDefaults = 0;
            int32 PinsWithLinks = 0;
            for (int32 PinIndex = 0; PinIndex < Pins.Num(); ++PinIndex)
            {
                const URigVMPin* Pin = Pins[PinIndex];
                if (!IsValid(Pin))
                {
                    continue;
                }
                if (!Pin->GetDefaultValue().IsEmpty())
                {
                    ++PinsWithDefaults;
                }
                if (Pin->GetLinkedSourcePins(false).Num() > 0 || Pin->GetLinkedTargetPins(false).Num() > 0)
                {
                    ++PinsWithLinks;
                }
                if (PinObjects.Num() < MaxPinsToSample)
                {
                    PinObjects.Add(ObjectValue(RigVMPinObject(Pin)));
                }
            }
            NodeObject->SetNumberField(TEXT("pin_count"), Pins.Num());
            NodeObject->SetNumberField(TEXT("pins_with_default_count"), PinsWithDefaults);
            NodeObject->SetNumberField(TEXT("pins_with_link_count"), PinsWithLinks);
            NodeObject->SetNumberField(TEXT("pin_sample_limit"), MaxPinsToSample);
            NodeObject->SetArrayField(TEXT("pins"), PinObjects);
            NodeObjects.Add(ObjectValue(NodeObject));
        }

        ModelObject->SetStringField(TEXT("name"), Model->GetName());
        ModelObject->SetStringField(TEXT("path"), Model->GetNodePath());
        ModelObject->SetBoolField(TEXT("is_default_model"), Model == DefaultModel);
        ModelObject->SetNumberField(TEXT("node_count"), Nodes.Num());
        ModelObject->SetNumberField(TEXT("unit_node_count"), ModelUnitNodeCount);
        ModelObject->SetNumberField(TEXT("begin_execution_node_count"), ModelBeginExecutionNodeCount);
        ModelObject->SetNumberField(TEXT("set_transform_node_count"), ModelSetTransformNodeCount);
        ModelObject->SetNumberField(TEXT("get_control_float_node_count"), ModelGetControlFloatNodeCount);
        ModelObject->SetNumberField(TEXT("codex_vehicle_wheel_drive_node_count"), ModelCodexVehicleWheelDriveNodeCount);
        ModelObject->SetNumberField(TEXT("node_sample_limit"), MaxNodesToSample);
        ModelObject->SetArrayField(TEXT("nodes"), NodeObjects);
        ModelObjects.Add(ObjectValue(ModelObject));
    }

    Report->SetStringField(TEXT("status"), Models.Num() > 0 ? TEXT("checked") : TEXT("failed"));
    if (Models.Num() <= 0)
    {
        Report->SetStringField(TEXT("reason"), TEXT("RigVM client returned no models"));
    }
    Report->SetNumberField(TEXT("model_count"), Models.Num());
    Report->SetStringField(TEXT("default_model"), IsValid(DefaultModel) ? DefaultModel->GetName() : FString());
    Report->SetNumberField(TEXT("node_count"), TotalNodeCount);
    Report->SetNumberField(TEXT("unit_node_count"), TotalUnitNodeCount);
    Report->SetBoolField(TEXT("contains_begin_execution_unit"), bContainsBeginExecutionUnit);
    Report->SetBoolField(TEXT("contains_set_transform_unit"), bContainsSetTransformUnit);
    Report->SetBoolField(TEXT("contains_get_control_float_unit"), bContainsGetControlFloatUnit);
    Report->SetBoolField(TEXT("contains_codex_vehicle_wheel_drive_unit"), bContainsCodexVehicleWheelDriveUnit);
    Report->SetArrayField(TEXT("models"), ModelObjects);
    Report->SetStringField(TEXT("coverage_note"), TEXT("Persistent RigVM model inventory including unit node structs, selected pin defaults, and direct pin links. Runtime solve behavior is covered separately by pose_tests."));
    return Report;
}

void AddControlRigBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!IsValid(Blueprint))
    {
        SetUnknownField(Object, TEXT("graph"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("rigvm_graph"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("compile_status"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        SetUnknownField(Object, TEXT("pose_tests"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
        return;
    }

    TArray<TSharedPtr<FJsonValue>> Graphs;
#if WITH_EDITORONLY_DATA
    AppendBlueprintGraphs(Blueprint->UbergraphPages, TEXT("ubergraph"), Graphs);
    AppendBlueprintGraphs(Blueprint->FunctionGraphs, TEXT("function"), Graphs);
    AppendBlueprintGraphs(Blueprint->DelegateSignatureGraphs, TEXT("delegate_signature"), Graphs);
    AppendBlueprintGraphs(Blueprint->MacroGraphs, TEXT("macro"), Graphs);
    AppendBlueprintGraphs(Blueprint->EventGraphs, TEXT("event"), Graphs);
#endif

    TSharedRef<FJsonObject> Graph = MakeShared<FJsonObject>();
    Graph->SetStringField(TEXT("status"), TEXT("checked"));
    Graph->SetStringField(TEXT("source"), TEXT("UBlueprint editor graph arrays"));
    Graph->SetNumberField(TEXT("graph_count"), Graphs.Num());
    Graph->SetArrayField(TEXT("graphs"), Graphs);
    Graph->SetStringField(TEXT("coverage_note"), TEXT("Blueprint graph inventory; deeper RigVM node traversal is a separate runtime extractor."));
    Object->SetObjectField(TEXT("graph"), Graph);

    UControlRigBlueprint* ControlRigBlueprint = Cast<UControlRigBlueprint>(Asset);
    Object->SetObjectField(TEXT("rigvm_graph"), ControlRigRigVMGraphReport(ControlRigBlueprint));

    TSharedRef<FJsonObject> HierarchyObject = MakeShared<FJsonObject>();
    if (!IsValid(ControlRigBlueprint))
    {
        HierarchyObject->SetStringField(TEXT("status"), TEXT("failed"));
        HierarchyObject->SetStringField(TEXT("reason"), TEXT("Asset is not a UControlRigBlueprint"));
    }
    else if (URigHierarchy* Hierarchy = ControlRigBlueprint->GetHierarchy())
    {
        const TArray<FRigElementKey> BoneKeys = Hierarchy->GetBoneKeys(true);
        const TArray<FRigElementKey> NullKeys = Hierarchy->GetNullKeys(true);
        const TArray<FRigElementKey> ControlKeys = Hierarchy->GetControlKeys(true);
        const TArray<FRigElementKey> CurveKeys = Hierarchy->GetCurveKeys();
        const TArray<FRigElementKey> ReferenceKeys = Hierarchy->GetReferenceKeys(true);
        const TArray<FRigElementKey> ConnectorKeys = Hierarchy->GetConnectorKeys(true);
        const TArray<FRigElementKey> SocketKeys = Hierarchy->GetSocketKeys(true);
        const TArray<FRigElementKey> RootKeys = Hierarchy->GetRootElementKeys();

        const TSoftObjectPtr<UObject>& SourceHierarchyImport = ControlRigBlueprint->GetSourceHierarchyImport();
        const TSoftObjectPtr<UObject>& SourceCurveImport = ControlRigBlueprint->GetSourceCurveImport();
        const TSoftObjectPtr<USkeletalMesh>& PreviewSkeletalMesh = ControlRigBlueprint->GetPreviewSkeletalMesh();
        UObject* ResolvedSourceHierarchy = SourceHierarchyImport.Get();
        UObject* ResolvedSourceCurve = SourceCurveImport.Get();
        USkeletalMesh* ResolvedPreviewMesh = ControlRigBlueprint->GetPreviewMesh();

        HierarchyObject->SetStringField(TEXT("status"), TEXT("checked"));
        HierarchyObject->SetStringField(TEXT("source"), TEXT("UControlRigBlueprint::GetHierarchy and URigHierarchy typed key APIs"));
        HierarchyObject->SetNumberField(TEXT("total_count"), Hierarchy->Num());
        HierarchyObject->SetObjectField(TEXT("bones"), RigKeySummaryObject(BoneKeys));
        HierarchyObject->SetObjectField(TEXT("nulls"), RigKeySummaryObject(NullKeys));
        TSharedRef<FJsonObject> ControlsObject = RigKeySummaryObject(ControlKeys);
        ControlsObject->SetArrayField(TEXT("details"), RigControlDetailArray(Hierarchy, ControlKeys));
        HierarchyObject->SetObjectField(TEXT("controls"), ControlsObject);
        HierarchyObject->SetObjectField(TEXT("curves"), RigKeySummaryObject(CurveKeys));
        HierarchyObject->SetObjectField(TEXT("references"), RigKeySummaryObject(ReferenceKeys));
        HierarchyObject->SetObjectField(TEXT("connectors"), RigKeySummaryObject(ConnectorKeys));
        HierarchyObject->SetObjectField(TEXT("sockets"), RigKeySummaryObject(SocketKeys));
        HierarchyObject->SetObjectField(TEXT("roots"), RigKeySummaryObject(RootKeys));
        HierarchyObject->SetStringField(TEXT("source_hierarchy_import"), SoftObjectPathString(SourceHierarchyImport.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("source_curve_import"), SoftObjectPathString(SourceCurveImport.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("preview_skeletal_mesh"), SoftObjectPathString(PreviewSkeletalMesh.ToSoftObjectPath()));
        HierarchyObject->SetStringField(TEXT("resolved_source_hierarchy_import"), IsValid(ResolvedSourceHierarchy) ? ResolvedSourceHierarchy->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("resolved_source_curve_import"), IsValid(ResolvedSourceCurve) ? ResolvedSourceCurve->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("resolved_preview_mesh"), IsValid(ResolvedPreviewMesh) ? ResolvedPreviewMesh->GetPathName() : FString());
        HierarchyObject->SetStringField(TEXT("coverage_note"), TEXT("Persistent hierarchy inventory from the loaded Control Rig Blueprint; runtime initialization and event evaluation are covered by pose_tests."));
    }
    else
    {
        HierarchyObject->SetStringField(TEXT("status"), TEXT("failed"));
        HierarchyObject->SetStringField(TEXT("reason"), TEXT("UControlRigBlueprint::GetHierarchy returned null"));
    }
    Object->SetObjectField(TEXT("hierarchy"), HierarchyObject);

    const bool bHasGeneratedClass = Blueprint->GeneratedClass != nullptr;
    const bool bGeneratedClassIsModularRig = bHasGeneratedClass && Blueprint->GeneratedClass->IsChildOf(UModularRig::StaticClass());
    const FString BlueprintStatus = BlueprintStatusToString(static_cast<EBlueprintStatus>(Blueprint->Status.GetValue()));
    Object->SetStringField(TEXT("parent_class"), IsValid(Blueprint->ParentClass) ? Blueprint->ParentClass->GetPathName() : FString());
    Object->SetBoolField(TEXT("generated_class_is_modular_rig"), bGeneratedClassIsModularRig);
    Object->SetStringField(TEXT("compile_status"), (bHasGeneratedClass && Blueprint->Status.GetValue() != BS_Error) ? TEXT("passed") : TEXT("failed"));
    Object->SetStringField(TEXT("blueprint_status"), BlueprintStatus);
    Object->SetStringField(TEXT("generated_class"), bHasGeneratedClass ? Blueprint->GeneratedClass->GetPathName() : FString());

    bool bInstantiated = false;
    bool bGeneratedClassAbstract = false;
    bool bGeneratedClassIsControlRig = false;
    bool bInitialized = false;
    bool bRequestedInit = false;
    bool bAppliedPreviewInitialTransforms = false;
    bool bRuntimeHierarchyReturned = false;
    bool bCanExecuteBeforeEvaluation = false;
    bool bConstructionEventEvaluated = false;
    bool bForwardSolveEvaluated = false;
    int32 RuntimeHierarchyCount = 0;
    int32 RuntimeBoneCount = 0;
    int32 RuntimeControlCount = 0;
    int32 RuntimeNullCount = 0;
    int32 RuntimeRootCount = 0;
    int32 SampledTransformCount = 0;
    int32 InvalidTransformCount = 0;
    FString InstanceClass;
    TArray<TSharedPtr<FJsonValue>> RuntimeTransformSamples;
    TArray<FString> FailureReasons;
    TSharedRef<FJsonObject> GoldenPose = MakeShared<FJsonObject>();
    GoldenPose->SetStringField(TEXT("status"), TEXT("not_available"));
    GoldenPose->SetStringField(TEXT("reason"), TEXT("Runtime forward-solve pose was not reached"));
    bool bGoldenPoseComparisonAvailable = false;
    bool bGoldenPoseComparisonPassed = false;
    const FCodexControlRigExpectedSolve ExpectedSolve = ReadControlRigExpectedSolveMetadata(Asset);
    const FCodexControlRigVehicleWheelSolve VehicleSolve = ReadControlRigVehicleWheelSolveMetadata(Asset);
    const FCodexControlRigControlFixture ControlFixture = ReadControlRigControlFixtureMetadata(Asset);
    bool bControlFixtureControlFound = false;
    bool bControlFixtureTargetBoneFound = false;
    bool bControlFixtureShapeResolved = false;
    FString ControlFixtureShapeResolveStatus;
    FString ControlFixtureRuntimeControlType;
    FString ControlFixtureRuntimeShapeName;
    bool bControlFixtureRuntimeShapeVisible = false;
    bool bControlFixtureRuntimeShapeNameMatches = false;
    bool bControlFixtureRuntimeInitialLocalShapeValid = false;
    bool bControlFixtureRuntimeCurrentLocalShapeValid = false;
    bool bControlFixtureRuntimeInitialLocalShapeMatches = false;
    bool bControlFixtureRuntimeCurrentLocalShapeMatches = false;
    FTransform ControlFixtureRuntimeInitialLocalShape = FTransform::Identity;
    FTransform ControlFixtureRuntimeCurrentLocalShape = FTransform::Identity;
    double ControlFixtureInitialShapeTranslationDelta = 0.0;
    double ControlFixtureInitialShapeRotationDeltaDegrees = 0.0;
    double ControlFixtureInitialShapeScaleDelta = 0.0;
    double ControlFixtureCurrentShapeTranslationDelta = 0.0;
    double ControlFixtureCurrentShapeRotationDeltaDegrees = 0.0;
    double ControlFixtureCurrentShapeScaleDelta = 0.0;
    if (ControlFixture.bPresent && ControlFixture.bValid)
    {
        bControlFixtureShapeResolved = ControlRigBlueprintHasShapeNameStrict(ControlRigBlueprint, ControlFixture.ShapeName, ControlFixtureShapeResolveStatus);
    }
    if (bHasGeneratedClass)
    {
        bGeneratedClassAbstract = Blueprint->GeneratedClass->HasAnyClassFlags(CLASS_Abstract);
        bGeneratedClassIsControlRig = Blueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass());
        if (!bGeneratedClassAbstract && bGeneratedClassIsControlRig)
        {
            UControlRig* RigInstance = NewObject<UControlRig>(GetTransientPackage(), Blueprint->GeneratedClass);
            bInstantiated = IsValid(RigInstance);
            if (RigInstance)
            {
                InstanceClass = RigInstance->GetClass()->GetName();

                RigInstance->Initialize(true);
                bInitialized = true;

                if (IsValid(ControlRigBlueprint))
                {
                    if (USkeletalMesh* ResolvedPreviewMesh = ControlRigBlueprint->GetPreviewMesh())
                    {
                        RigInstance->SetBoneInitialTransformsFromSkeletalMesh(ResolvedPreviewMesh);
                        bAppliedPreviewInitialTransforms = true;
                    }
                }

                RigInstance->RequestInit();
                bRequestedInit = true;

                if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                {
                    bRuntimeHierarchyReturned = true;
                    RuntimeHierarchyCount = RuntimeHierarchy->Num();
                    const TArray<FRigElementKey> RuntimeBoneKeys = RuntimeHierarchy->GetBoneKeys(true);
                    const TArray<FRigElementKey> RuntimeControlKeys = RuntimeHierarchy->GetControlKeys(true);
                    const TArray<FRigElementKey> RuntimeNullKeys = RuntimeHierarchy->GetNullKeys(true);
                    const TArray<FRigElementKey> RuntimeRootKeys = RuntimeHierarchy->GetRootElementKeys();
                    RuntimeBoneCount = RuntimeBoneKeys.Num();
                    RuntimeControlCount = RuntimeControlKeys.Num();
                    RuntimeNullCount = RuntimeNullKeys.Num();
                    RuntimeRootCount = RuntimeRootKeys.Num();

                    if (ControlFixture.bPresent && ControlFixture.bValid)
                    {
                        const FRigElementKey ExpectedControlKey(ControlFixture.ControlName, ERigElementType::Control);
                        const FRigElementKey ExpectedBoneKey(ControlFixture.TargetBone, ERigElementType::Bone);
                        if (const FRigControlElement* RuntimeControl = RuntimeHierarchy->Find<FRigControlElement>(ExpectedControlKey))
                        {
                            bControlFixtureControlFound = true;
                            ControlFixtureRuntimeControlType = EnumToString(RuntimeControl->Settings.ControlType);
                            ControlFixtureRuntimeShapeName = RuntimeControl->Settings.ShapeName.ToString();
                            bControlFixtureRuntimeShapeVisible = RuntimeControl->Settings.bShapeVisible;
                            bControlFixtureRuntimeShapeNameMatches = ControlFixtureRuntimeShapeName.Equals(ControlFixture.ShapeName, ESearchCase::CaseSensitive);

                            const int32 RuntimeControlIndex = RuntimeHierarchy->GetIndex(ExpectedControlKey);
                            ControlFixtureRuntimeInitialLocalShape = RuntimeHierarchy->GetLocalControlShapeTransformByIndex(RuntimeControlIndex, true);
                            ControlFixtureRuntimeCurrentLocalShape = RuntimeHierarchy->GetLocalControlShapeTransformByIndex(RuntimeControlIndex, false);
                            ControlFixtureRuntimeInitialLocalShape.NormalizeRotation();
                            ControlFixtureRuntimeCurrentLocalShape.NormalizeRotation();
                            bControlFixtureRuntimeInitialLocalShapeValid = IsFiniteValidTransform(ControlFixtureRuntimeInitialLocalShape);
                            bControlFixtureRuntimeCurrentLocalShapeValid = IsFiniteValidTransform(ControlFixtureRuntimeCurrentLocalShape);
                            if (ControlFixture.bShapeTransformPresent && bControlFixtureRuntimeInitialLocalShapeValid)
                            {
                                CompareTransforms(
                                    ControlFixture.ShapeTransform,
                                    ControlFixtureRuntimeInitialLocalShape,
                                    ControlFixtureInitialShapeTranslationDelta,
                                    ControlFixtureInitialShapeRotationDeltaDegrees,
                                    ControlFixtureInitialShapeScaleDelta,
                                    bControlFixtureRuntimeInitialLocalShapeMatches);
                            }
                            if (ControlFixture.bShapeTransformPresent && bControlFixtureRuntimeCurrentLocalShapeValid)
                            {
                                CompareTransforms(
                                    ControlFixture.ShapeTransform,
                                    ControlFixtureRuntimeCurrentLocalShape,
                                    ControlFixtureCurrentShapeTranslationDelta,
                                    ControlFixtureCurrentShapeRotationDeltaDegrees,
                                    ControlFixtureCurrentShapeScaleDelta,
                                    bControlFixtureRuntimeCurrentLocalShapeMatches);
                            }
                        }
                        bControlFixtureTargetBoneFound = RuntimeHierarchy->Find<FRigBoneElement>(ExpectedBoneKey) != nullptr;
                    }

                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeBoneKeys, TEXT("after_initialize"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeControlKeys, TEXT("after_initialize"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    AppendRigTransformSamples(RuntimeHierarchy, RuntimeNullKeys, TEXT("after_initialize"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                }

                bCanExecuteBeforeEvaluation = RigInstance->CanExecute();
                if (bCanExecuteBeforeEvaluation)
                {
                    RigInstance->SetEventQueue({FRigUnit_PrepareForExecution::EventName});
                    RigInstance->Evaluate_AnyThread();
                    bConstructionEventEvaluated = true;

                    if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                    {
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetBoneKeys(true), TEXT("after_construction_event"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetControlKeys(true), TEXT("after_construction_event"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetNullKeys(true), TEXT("after_construction_event"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                    }

                    RigInstance->SetEventQueue({FRigUnit_BeginExecution::EventName});
                    RigInstance->Evaluate_AnyThread();
                    bForwardSolveEvaluated = true;

                    if (URigHierarchy* RuntimeHierarchy = RigInstance->GetHierarchy())
                    {
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetBoneKeys(true), TEXT("after_forward_solve_event"), TEXT("bones"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetControlKeys(true), TEXT("after_forward_solve_event"), TEXT("controls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);
                        AppendRigTransformSamples(RuntimeHierarchy, RuntimeHierarchy->GetNullKeys(true), TEXT("after_forward_solve_event"), TEXT("nulls"), RuntimeTransformSamples, SampledTransformCount, InvalidTransformCount);

                        if (VehicleSolve.bPresent)
                        {
                            FillControlRigVehicleWheelGoldenPoseComparison(
                                VehicleSolve,
                                RigInstance,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                        else if (ExpectedSolve.bPresent)
                        {
                            FillControlRigExpectedSetTransformGoldenPoseComparison(
                                ExpectedSolve,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                        else
                        {
                            USkeletalMesh* GoldenPreviewMesh = IsValid(ControlRigBlueprint) ? ControlRigBlueprint->GetPreviewMesh() : nullptr;
                            FillControlRigNoOpGoldenPoseComparison(
                                GoldenPreviewMesh,
                                RuntimeHierarchy,
                                GoldenPose,
                                bGoldenPoseComparisonAvailable,
                                bGoldenPoseComparisonPassed);
                        }
                    }
                }
            }
        }
    }

    if (!bHasGeneratedClass)
    {
        FailureReasons.Add(TEXT("Generated Control Rig class is missing"));
    }
    if (bGeneratedClassAbstract)
    {
        FailureReasons.Add(TEXT("Generated Control Rig class is abstract"));
    }
    if (bHasGeneratedClass && !bGeneratedClassIsControlRig)
    {
        FailureReasons.Add(TEXT("Generated class is not a UControlRig subclass"));
    }
    if (!bInstantiated)
    {
        FailureReasons.Add(TEXT("Generated Control Rig instance could not be created"));
    }
    if (!bInitialized)
    {
        FailureReasons.Add(TEXT("UControlRig::Initialize was not executed"));
    }
    if (!bRequestedInit)
    {
        FailureReasons.Add(TEXT("UControlRig::RequestInit was not executed"));
    }
    if (!bRuntimeHierarchyReturned)
    {
        FailureReasons.Add(TEXT("Runtime UControlRig::GetHierarchy returned null"));
    }
    if (!bCanExecuteBeforeEvaluation)
    {
        FailureReasons.Add(TEXT("Runtime Control Rig reported CanExecute=false after initialization"));
    }
    if (!bConstructionEventEvaluated)
    {
        FailureReasons.Add(TEXT("PrepareForExecution event was not evaluated"));
    }
    if (!bForwardSolveEvaluated)
    {
        FailureReasons.Add(TEXT("BeginExecution forward-solve event was not evaluated"));
    }
    if (SampledTransformCount <= 0)
    {
        FailureReasons.Add(TEXT("No runtime hierarchy transforms were sampled"));
    }
    if (InvalidTransformCount > 0)
    {
        FailureReasons.Add(FString::Printf(TEXT("%d sampled runtime hierarchy transforms were invalid"), InvalidTransformCount));
    }
    if (bGoldenPoseComparisonAvailable && !bGoldenPoseComparisonPassed)
    {
        FailureReasons.Add(VehicleSolve.bPresent
            ? (VehicleSolve.bDynamicControls
                ? TEXT("Runtime dynamic vehicle drive/steer samples did not match the authored wheel spin/steer poses")
                : TEXT("Runtime forward-solve pose did not match the authored vehicle wheel spin/steer pose"))
            : (ExpectedSolve.bPresent
                ? TEXT("Runtime forward-solve pose did not match the authored expected Control Rig pose")
                : TEXT("Runtime forward-solve pose did not match the no-op preview reference pose")));
    }
    if (VehicleSolve.bPresent && !VehicleSolve.bValid)
    {
        FailureReasons.Add(FString::Printf(TEXT("Vehicle wheel solve metadata is invalid: %s"), *VehicleSolve.InvalidReason));
    }
    if (ControlFixture.bPresent && !ControlFixture.bValid)
    {
        FailureReasons.Add(FString::Printf(TEXT("Control fixture metadata is invalid: %s"), *ControlFixture.InvalidReason));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureControlFound)
    {
        FailureReasons.Add(FString::Printf(TEXT("Runtime hierarchy did not contain expected authored control '%s'"), *ControlFixture.ControlName.ToString()));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureTargetBoneFound)
    {
        FailureReasons.Add(FString::Printf(TEXT("Runtime hierarchy did not contain expected authored-control target bone '%s'"), *ControlFixture.TargetBone.ToString()));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !ControlFixture.bShapeVisible)
    {
        FailureReasons.Add(TEXT("Control fixture metadata did not require a visible control shape"));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && !bControlFixtureShapeResolved)
    {
        FailureReasons.Add(FString::Printf(TEXT("Control fixture shape could not be resolved strictly from shape libraries: %s"), *ControlFixtureShapeResolveStatus));
    }
    if (ControlFixture.bPresent && ControlFixture.bValid && bControlFixtureControlFound)
    {
        if (!bControlFixtureRuntimeShapeVisible)
        {
            FailureReasons.Add(FString::Printf(TEXT("Runtime authored control '%s' did not retain visible shape settings"), *ControlFixture.ControlName.ToString()));
        }
        if (!bControlFixtureRuntimeShapeNameMatches)
        {
            FailureReasons.Add(FString::Printf(
                TEXT("Runtime authored control '%s' shape name mismatch: expected '%s', actual '%s'"),
                *ControlFixture.ControlName.ToString(),
                *ControlFixture.ShapeName,
                *ControlFixtureRuntimeShapeName));
        }
        if (!bControlFixtureRuntimeInitialLocalShapeValid || !bControlFixtureRuntimeCurrentLocalShapeValid)
        {
            FailureReasons.Add(FString::Printf(TEXT("Runtime authored control '%s' has invalid local shape transform data"), *ControlFixture.ControlName.ToString()));
        }
        if (!bControlFixtureRuntimeInitialLocalShapeMatches || !bControlFixtureRuntimeCurrentLocalShapeMatches)
        {
            FailureReasons.Add(FString::Printf(
                TEXT("Runtime authored control '%s' local shape transform mismatch: initial delta cm/deg/scale %.6f/%.6f/%.6f current %.6f/%.6f/%.6f"),
                *ControlFixture.ControlName.ToString(),
                ControlFixtureInitialShapeTranslationDelta,
                ControlFixtureInitialShapeRotationDeltaDegrees,
                ControlFixtureInitialShapeScaleDelta,
                ControlFixtureCurrentShapeTranslationDelta,
                ControlFixtureCurrentShapeRotationDeltaDegrees,
                ControlFixtureCurrentShapeScaleDelta));
        }
    }

    const bool bRuntimePoseChecked = FailureReasons.Num() == 0;

    TSharedRef<FJsonObject> PoseTests = MakeShared<FJsonObject>();
    PoseTests->SetStringField(TEXT("status"), bRuntimePoseChecked ? TEXT("checked") : TEXT("failed"));
    PoseTests->SetStringField(TEXT("method"), TEXT("generated_control_rig_runtime_initialize_evaluate_transform_sampling"));
    PoseTests->SetStringField(TEXT("source"), TEXT("UControlRig::Initialize, RequestInit, SetEventQueue, Evaluate_AnyThread, and URigHierarchy transform APIs"));
    PoseTests->SetBoolField(TEXT("generated_class_present"), bHasGeneratedClass);
    PoseTests->SetBoolField(TEXT("generated_class_abstract"), bGeneratedClassAbstract);
    PoseTests->SetBoolField(TEXT("generated_class_is_control_rig"), bGeneratedClassIsControlRig);
    PoseTests->SetBoolField(TEXT("generated_class_is_modular_rig"), bGeneratedClassIsModularRig);
    PoseTests->SetBoolField(TEXT("instance_created"), bInstantiated);
    PoseTests->SetStringField(TEXT("instance_class"), InstanceClass);
    PoseTests->SetBoolField(TEXT("initialized"), bInitialized);
    PoseTests->SetBoolField(TEXT("request_init_called"), bRequestedInit);
    PoseTests->SetBoolField(TEXT("preview_mesh_initial_transforms_applied"), bAppliedPreviewInitialTransforms);
    PoseTests->SetBoolField(TEXT("runtime_hierarchy_returned"), bRuntimeHierarchyReturned);
    PoseTests->SetBoolField(TEXT("can_execute_before_evaluation"), bCanExecuteBeforeEvaluation);
    PoseTests->SetBoolField(TEXT("construction_event_evaluated"), bConstructionEventEvaluated);
    PoseTests->SetBoolField(TEXT("forward_solve_event_evaluated"), bForwardSolveEvaluated);
    PoseTests->SetNumberField(TEXT("runtime_hierarchy_total_count"), RuntimeHierarchyCount);
    PoseTests->SetNumberField(TEXT("runtime_bone_count"), RuntimeBoneCount);
    PoseTests->SetNumberField(TEXT("runtime_control_count"), RuntimeControlCount);
    PoseTests->SetNumberField(TEXT("runtime_null_count"), RuntimeNullCount);
    PoseTests->SetNumberField(TEXT("runtime_root_count"), RuntimeRootCount);
    PoseTests->SetNumberField(TEXT("sampled_transform_count"), SampledTransformCount);
    PoseTests->SetNumberField(TEXT("invalid_transform_count"), InvalidTransformCount);
    PoseTests->SetArrayField(TEXT("transform_samples"), RuntimeTransformSamples);

    TSharedRef<FJsonObject> ExpectedSolveObject = MakeShared<FJsonObject>();
    ExpectedSolveObject->SetBoolField(TEXT("present"), ExpectedSolve.bPresent);
    ExpectedSolveObject->SetBoolField(TEXT("valid"), ExpectedSolve.bValid);
    ExpectedSolveObject->SetStringField(TEXT("mode"), ExpectedSolve.Mode);
    ExpectedSolveObject->SetStringField(TEXT("target_bone"), ExpectedSolve.TargetBone.ToString());
    ExpectedSolveObject->SetArrayField(TEXT("translation_offset"), VectorArray(ExpectedSolve.TranslationOffset));
    ExpectedSolveObject->SetObjectField(TEXT("expected_global_transform"), TransformObject(ExpectedSolve.ExpectedGlobalTransform));
    ExpectedSolveObject->SetBoolField(TEXT("propagate_to_children"), ExpectedSolve.bPropagateToChildren);
    ExpectedSolveObject->SetStringField(TEXT("source_asset"), ExpectedSolve.SourceAssetPath);
    ExpectedSolveObject->SetStringField(TEXT("invalid_reason"), ExpectedSolve.InvalidReason);
    PoseTests->SetObjectField(TEXT("expected_solve"), ExpectedSolveObject);

    TSharedRef<FJsonObject> VehicleSolveObject = MakeShared<FJsonObject>();
    VehicleSolveObject->SetBoolField(TEXT("present"), VehicleSolve.bPresent);
    VehicleSolveObject->SetBoolField(TEXT("valid"), VehicleSolve.bValid);
    VehicleSolveObject->SetNumberField(TEXT("wheel_radius_cm"), VehicleSolve.WheelRadiusCm);
    VehicleSolveObject->SetNumberField(TEXT("drive_distance_cm"), VehicleSolve.DriveDistanceCm);
    VehicleSolveObject->SetNumberField(TEXT("steer_degrees"), VehicleSolve.SteerDegrees);
    VehicleSolveObject->SetNumberField(TEXT("spin_degrees"), VehicleSolve.SpinDegrees);
    VehicleSolveObject->SetBoolField(TEXT("dynamic_controls"), VehicleSolve.bDynamicControls);
    VehicleSolveObject->SetStringField(TEXT("drive_control_name"), VehicleSolve.DriveControlName.ToString());
    VehicleSolveObject->SetStringField(TEXT("steer_control_name"), VehicleSolve.SteerControlName.ToString());
    VehicleSolveObject->SetStringField(TEXT("source_asset"), VehicleSolve.SourceAssetPath);
    VehicleSolveObject->SetStringField(TEXT("invalid_reason"), VehicleSolve.InvalidReason);
    TArray<TSharedPtr<FJsonValue>> VehicleWheelObjects;
    for (const FCodexControlRigVehicleWheelSample& Wheel : VehicleSolve.Wheels)
    {
        TSharedRef<FJsonObject> WheelObject = MakeShared<FJsonObject>();
        WheelObject->SetStringField(TEXT("bone"), Wheel.Bone.ToString());
        WheelObject->SetStringField(TEXT("axle"), Wheel.Axle);
        WheelObject->SetObjectField(TEXT("reference_global_transform"), TransformObject(Wheel.ReferenceGlobalTransform));
        WheelObject->SetObjectField(TEXT("expected_global_transform"), TransformObject(Wheel.ExpectedGlobalTransform));
        VehicleWheelObjects.Add(ObjectValue(WheelObject));
    }
    VehicleSolveObject->SetNumberField(TEXT("wheel_count"), VehicleSolve.Wheels.Num());
    VehicleSolveObject->SetArrayField(TEXT("wheels"), VehicleWheelObjects);
    PoseTests->SetObjectField(TEXT("vehicle_wheel_solve"), VehicleSolveObject);

    TSharedRef<FJsonObject> ControlFixtureObject = MakeShared<FJsonObject>();
    ControlFixtureObject->SetBoolField(TEXT("present"), ControlFixture.bPresent);
    ControlFixtureObject->SetBoolField(TEXT("valid"), ControlFixture.bValid);
    ControlFixtureObject->SetStringField(TEXT("fixture"), ControlFixture.Fixture);
    ControlFixtureObject->SetStringField(TEXT("control_name"), ControlFixture.ControlName.ToString());
    ControlFixtureObject->SetStringField(TEXT("target_bone"), ControlFixture.TargetBone.ToString());
    ControlFixtureObject->SetStringField(TEXT("control_type"), ControlFixture.ControlType);
    ControlFixtureObject->SetBoolField(TEXT("shape_visible"), ControlFixture.bShapeVisible);
    ControlFixtureObject->SetStringField(TEXT("shape_name"), ControlFixture.ShapeName);
    ControlFixtureObject->SetStringField(TEXT("shape_color"), ControlFixture.ShapeColor);
    ControlFixtureObject->SetBoolField(TEXT("shape_transform_present"), ControlFixture.bShapeTransformPresent);
    ControlFixtureObject->SetObjectField(TEXT("shape_transform"), TransformObject(ControlFixture.ShapeTransform));
    ControlFixtureObject->SetBoolField(TEXT("shape_resolved"), bControlFixtureShapeResolved);
    ControlFixtureObject->SetStringField(TEXT("shape_resolve_status"), ControlFixtureShapeResolveStatus);
    ControlFixtureObject->SetStringField(TEXT("source_asset"), ControlFixture.SourceAssetPath);
    ControlFixtureObject->SetStringField(TEXT("invalid_reason"), ControlFixture.InvalidReason);
    ControlFixtureObject->SetBoolField(TEXT("runtime_control_found"), bControlFixtureControlFound);
    ControlFixtureObject->SetBoolField(TEXT("runtime_target_bone_found"), bControlFixtureTargetBoneFound);
    ControlFixtureObject->SetStringField(TEXT("runtime_control_type"), ControlFixtureRuntimeControlType);
    ControlFixtureObject->SetBoolField(TEXT("runtime_shape_visible"), bControlFixtureRuntimeShapeVisible);
    ControlFixtureObject->SetStringField(TEXT("runtime_shape_name"), ControlFixtureRuntimeShapeName);
    ControlFixtureObject->SetBoolField(TEXT("runtime_shape_name_matches"), bControlFixtureRuntimeShapeNameMatches);
    ControlFixtureObject->SetBoolField(TEXT("runtime_initial_local_shape_valid"), bControlFixtureRuntimeInitialLocalShapeValid);
    ControlFixtureObject->SetObjectField(TEXT("runtime_initial_local_shape"), TransformObject(ControlFixtureRuntimeInitialLocalShape));
    ControlFixtureObject->SetBoolField(TEXT("runtime_initial_local_shape_matches"), bControlFixtureRuntimeInitialLocalShapeMatches);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_translation_delta_cm"), ControlFixtureInitialShapeTranslationDelta);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_rotation_delta_degrees"), ControlFixtureInitialShapeRotationDeltaDegrees);
    ControlFixtureObject->SetNumberField(TEXT("runtime_initial_local_shape_scale_delta"), ControlFixtureInitialShapeScaleDelta);
    ControlFixtureObject->SetBoolField(TEXT("runtime_current_local_shape_valid"), bControlFixtureRuntimeCurrentLocalShapeValid);
    ControlFixtureObject->SetObjectField(TEXT("runtime_current_local_shape"), TransformObject(ControlFixtureRuntimeCurrentLocalShape));
    ControlFixtureObject->SetBoolField(TEXT("runtime_current_local_shape_matches"), bControlFixtureRuntimeCurrentLocalShapeMatches);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_translation_delta_cm"), ControlFixtureCurrentShapeTranslationDelta);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_rotation_delta_degrees"), ControlFixtureCurrentShapeRotationDeltaDegrees);
    ControlFixtureObject->SetNumberField(TEXT("runtime_current_local_shape_scale_delta"), ControlFixtureCurrentShapeScaleDelta);
    PoseTests->SetObjectField(TEXT("control_fixture"), ControlFixtureObject);

    PoseTests->SetObjectField(TEXT("golden_pose"), GoldenPose);
    PoseTests->SetArrayField(TEXT("failure_reasons"), StringArray(FailureReasons));
    PoseTests->SetStringField(TEXT("coverage_note"), VehicleSolve.bPresent
        ? (VehicleSolve.bDynamicControls
            ? TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, sets dynamic DriveDistanceCm and SteerDegrees controls through forward, reverse, left, and right samples, and compares every wheel against metadata-backed expected transforms.")
            : TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and compares authored wheel spin/steer SetTransform nodes against metadata-backed expected wheel transforms."))
        : (ExpectedSolve.bPresent
            ? TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and compares the authored SetTransform solve against metadata-backed expected global transform evidence.")
            : TEXT("Instantiates the generated Control Rig class, initializes it, runs construction and forward solve events, samples finite runtime hierarchy transforms, and when a preview skeletal mesh exists compares the no-op forward-solve pose against the preview reference pose as a golden frame.")));
    Object->SetObjectField(TEXT("pose_tests"), PoseTests);
}

void AddRapidIterationFloatParameters(
    UNiagaraScript* Script,
    const FString& ScriptRole,
    const FString& NameToken,
    TArray<TSharedPtr<FJsonValue>>& OutParameters,
    double& OutTotal,
    int32& OutCount)
{
    if (!IsValid(Script))
    {
        return;
    }

    for (const FNiagaraVariableWithOffset& Parameter : Script->RapidIterationParameters.ReadParameterVariables())
    {
        const FString ParameterName = Parameter.GetName().ToString();
        if (!ParameterName.Contains(NameToken, ESearchCase::IgnoreCase) || Parameter.GetSizeInBytes() != sizeof(float))
        {
            continue;
        }

        const uint8* Data = Script->RapidIterationParameters.GetParameterData(Parameter);
        if (!Data)
        {
            continue;
        }

        float Value = 0.0f;
        FMemory::Memcpy(&Value, Data, sizeof(float));
        if (!FMath::IsFinite(Value))
        {
            continue;
        }

        TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
        ParameterObject->SetStringField(TEXT("script_role"), ScriptRole);
        ParameterObject->SetStringField(TEXT("script_name"), Script->GetName());
        ParameterObject->SetStringField(TEXT("parameter"), ParameterName);
        ParameterObject->SetNumberField(TEXT("value"), Value);
        OutParameters.Add(ObjectValue(ParameterObject));
        OutTotal += Value;
        ++OutCount;
    }
}

void AddNiagaraSystemQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset);
    if (!IsValid(NiagaraSystem))
    {
        SetUnknownField(Object, TEXT("emitters"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("spawn_rate"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("cpu_gpu_mode"), TEXT("Asset is not a Niagara System"));
        SetUnknownField(Object, TEXT("materials"), TEXT("Asset is not a Niagara System"));
        return;
    }

    const TArray<FNiagaraEmitterHandle>& EmitterHandles = NiagaraSystem->GetEmitterHandles();
    TArray<TSharedPtr<FJsonValue>> HandleObjects;
    TArray<TSharedPtr<FJsonValue>> CpuGpuModes;
    TArray<TSharedPtr<FJsonValue>> MaterialObjects;
    TSet<FString> UniqueMaterialPaths;
    TArray<TSharedPtr<FJsonValue>> SpawnRateParameters;
    double AggregateSpawnRate = 0.0;
    int32 SpawnRateParameterCount = 0;
    bool bHasRapidIterationSpawnRate = false;
    bool bHasStatelessSpawnRate = false;
    int32 FailedEmitterDataCount = 0;
    int32 RendererCount = 0;
    int32 InnerNiagaraEmitterCount = 0;
    int32 InnerStatelessEmitterCount = 0;
    int32 InnerRendererCount = 0;
    TArray<TSharedPtr<FJsonValue>> InnerNiagaraSamples;

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(NiagaraSystem, InnerObjects, true);
    for (UObject* InnerObject : InnerObjects)
    {
        if (!IsValid(InnerObject))
        {
            continue;
        }

        const bool bIsEmitter = InnerObject->IsA<UNiagaraEmitter>();
        const bool bIsStatelessEmitter = InnerObject->IsA<UNiagaraStatelessEmitter>();
        const bool bIsRenderer = InnerObject->IsA<UNiagaraRendererProperties>();
        if (bIsEmitter)
        {
            ++InnerNiagaraEmitterCount;
        }
        if (bIsStatelessEmitter)
        {
            ++InnerStatelessEmitterCount;
        }
        if (bIsRenderer)
        {
            ++InnerRendererCount;
        }

        if ((bIsEmitter || bIsStatelessEmitter || bIsRenderer) && InnerNiagaraSamples.Num() < 32)
        {
            TSharedRef<FJsonObject> Sample = MakeShared<FJsonObject>();
            Sample->SetStringField(TEXT("name"), InnerObject->GetName());
            Sample->SetStringField(TEXT("class"), InnerObject->GetClass() ? InnerObject->GetClass()->GetName() : FString());
            Sample->SetStringField(TEXT("path"), InnerObject->GetPathName());
            Sample->SetNumberField(TEXT("object_flags"), static_cast<double>(InnerObject->GetFlags()));
            InnerNiagaraSamples.Add(ObjectValue(Sample));
        }
    }
    const int32 InnerEmitterLikeCount = InnerNiagaraEmitterCount + InnerStatelessEmitterCount;
    const bool bZeroHandleInnerEmitterMismatch = EmitterHandles.Num() == 0 && InnerEmitterLikeCount > 0;

    TSharedRef<FJsonObject> InnerNiagara = MakeShared<FJsonObject>();
    InnerNiagara->SetStringField(TEXT("status"), TEXT("checked"));
    InnerNiagara->SetStringField(TEXT("source"), TEXT("GetObjectsWithOuter(NiagaraSystem, recursive=true)"));
    InnerNiagara->SetNumberField(TEXT("object_count"), InnerObjects.Num());
    InnerNiagara->SetNumberField(TEXT("niagara_emitter_count"), InnerNiagaraEmitterCount);
    InnerNiagara->SetNumberField(TEXT("stateless_emitter_count"), InnerStatelessEmitterCount);
    InnerNiagara->SetNumberField(TEXT("renderer_count"), InnerRendererCount);
    InnerNiagara->SetArrayField(TEXT("samples"), InnerNiagaraSamples);
    Object->SetObjectField(TEXT("inner_niagara_objects"), InnerNiagara);

    for (const FNiagaraEmitterHandle& Handle : EmitterHandles)
    {
        TSharedRef<FJsonObject> HandleObject = MakeShared<FJsonObject>();
        HandleObject->SetStringField(TEXT("name"), Handle.GetName().ToString());
        HandleObject->SetStringField(TEXT("id"), Handle.GetId().ToString(EGuidFormats::DigitsWithHyphens));
        HandleObject->SetBoolField(TEXT("enabled"), Handle.GetIsEnabled());
        HandleObject->SetStringField(TEXT("mode"), EnumToString(Handle.GetEmitterMode()));
        HandleObject->SetStringField(TEXT("unique_instance_name"), Handle.GetUniqueInstanceName());

        if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
        {
            UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter();
            HandleObject->SetStringField(TEXT("instance_path"), IsValid(StatelessEmitter) ? StatelessEmitter->GetPathName() : FString());
            HandleObject->SetStringField(TEXT("instance_version"), FString());
            if (!IsValid(StatelessEmitter))
            {
                HandleObject->SetStringField(TEXT("status"), TEXT("failed"));
                HandleObject->SetStringField(TEXT("reason"), TEXT("Stateless emitter handle did not expose a valid stateless emitter"));
                ++FailedEmitterDataCount;
                HandleObjects.Add(ObjectValue(HandleObject));
                continue;
            }

            HandleObject->SetStringField(TEXT("status"), TEXT("checked"));
            HandleObject->SetStringField(TEXT("sim_target"), TEXT("stateless"));

            TSharedRef<FJsonObject> CpuGpuObject = MakeShared<FJsonObject>();
            CpuGpuObject->SetStringField(TEXT("emitter"), Handle.GetName().ToString());
            CpuGpuObject->SetStringField(TEXT("mode"), TEXT("stateless"));
            CpuGpuModes.Add(ObjectValue(CpuGpuObject));

            TArray<TSharedPtr<FJsonValue>> RendererObjects;
            for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
            {
                if (!IsValid(Renderer))
                {
                    continue;
                }

                ++RendererCount;
                TSharedRef<FJsonObject> RendererObject = MakeShared<FJsonObject>();
                RendererObject->SetStringField(TEXT("class"), Renderer->GetClass()->GetName());
                RendererObject->SetStringField(TEXT("path"), Renderer->GetPathName());
                RendererObject->SetBoolField(TEXT("enabled"), Renderer->GetIsEnabled());
                RendererObject->SetBoolField(TEXT("sim_target_supported"), Renderer->IsSimTargetSupported(ENiagaraSimTarget::CPUSim));

                TArray<UMaterialInterface*> UsedMaterials;
                Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                TArray<TSharedPtr<FJsonValue>> RendererMaterialPaths;
                for (UMaterialInterface* Material : UsedMaterials)
                {
                    if (!IsValid(Material))
                    {
                        continue;
                    }

                    const FString MaterialPath = Material->GetPathName();
                    RendererMaterialPaths.Add(StringValue(MaterialPath));
                    if (!UniqueMaterialPaths.Contains(MaterialPath))
                    {
                        UniqueMaterialPaths.Add(MaterialPath);
                        TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
                        MaterialObject->SetStringField(TEXT("path"), MaterialPath);
                        MaterialObject->SetStringField(TEXT("class"), Material->GetClass()->GetName());
                        MaterialObjects.Add(ObjectValue(MaterialObject));
                    }
                }
                RendererObject->SetNumberField(TEXT("used_material_count"), RendererMaterialPaths.Num());
                RendererObject->SetArrayField(TEXT("used_materials"), RendererMaterialPaths);
                if (const UNiagaraMeshRendererProperties* MeshRenderer = Cast<UNiagaraMeshRendererProperties>(Renderer))
                {
                    TArray<TSharedPtr<FJsonValue>> MeshObjects;
                    int32 ValidMeshCount = 0;
                    for (int32 MeshIndex = 0; MeshIndex < MeshRenderer->Meshes.Num(); ++MeshIndex)
                    {
                        const FNiagaraMeshRendererMeshProperties& MeshProperties = MeshRenderer->Meshes[MeshIndex];
                        TSharedRef<FJsonObject> MeshObject = MakeShared<FJsonObject>();
                        MeshObject->SetNumberField(TEXT("index"), MeshIndex);
                        MeshObject->SetStringField(TEXT("mesh_path"), IsValid(MeshProperties.Mesh) ? MeshProperties.Mesh->GetPathName() : FString());
                        MeshObject->SetBoolField(TEXT("valid"), IsValid(MeshProperties.Mesh));
                        MeshObject->SetNumberField(TEXT("scale_x"), MeshProperties.Scale.X);
                        MeshObject->SetNumberField(TEXT("scale_y"), MeshProperties.Scale.Y);
                        MeshObject->SetNumberField(TEXT("scale_z"), MeshProperties.Scale.Z);
                        MeshObject->SetNumberField(TEXT("lod_level"), MeshProperties.LODLevel);
                        if (IsValid(MeshProperties.Mesh))
                        {
                            ++ValidMeshCount;
                            MeshObject->SetNumberField(TEXT("material_slot_count"), MeshProperties.Mesh->GetStaticMaterials().Num());
                            const FStaticMeshRenderData* RenderData = MeshProperties.Mesh->GetRenderData();
                            MeshObject->SetNumberField(TEXT("render_lod_count"), RenderData ? RenderData->LODResources.Num() : 0);
                        }
                        MeshObjects.Add(ObjectValue(MeshObject));
                    }

                    TArray<TSharedPtr<FJsonValue>> OverrideMaterialObjects;
                    for (int32 OverrideIndex = 0; OverrideIndex < MeshRenderer->OverrideMaterials.Num(); ++OverrideIndex)
                    {
                        const FNiagaraMeshMaterialOverride& MaterialOverride = MeshRenderer->OverrideMaterials[OverrideIndex];
                        TSharedRef<FJsonObject> OverrideObject = MakeShared<FJsonObject>();
                        OverrideObject->SetNumberField(TEXT("index"), OverrideIndex);
                        OverrideObject->SetStringField(TEXT("explicit_material"), IsValid(MaterialOverride.ExplicitMat) ? MaterialOverride.ExplicitMat->GetPathName() : FString());
                        OverrideMaterialObjects.Add(ObjectValue(OverrideObject));
                    }

                    RendererObject->SetStringField(TEXT("renderer_detail"), TEXT("mesh"));
                    RendererObject->SetStringField(TEXT("source_mode"), EnumToString(MeshRenderer->SourceMode));
                    RendererObject->SetStringField(TEXT("facing_mode"), EnumToString(MeshRenderer->FacingMode));
                    RendererObject->SetBoolField(TEXT("override_materials_enabled"), MeshRenderer->bOverrideMaterials != 0);
                    RendererObject->SetNumberField(TEXT("mesh_count"), MeshRenderer->Meshes.Num());
                    RendererObject->SetNumberField(TEXT("valid_mesh_count"), ValidMeshCount);
                    RendererObject->SetNumberField(TEXT("override_material_count"), MeshRenderer->OverrideMaterials.Num());
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_x"), MeshRenderer->MeshBoundsScale.X);
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_y"), MeshRenderer->MeshBoundsScale.Y);
                    RendererObject->SetNumberField(TEXT("mesh_bounds_scale_z"), MeshRenderer->MeshBoundsScale.Z);
                    RendererObject->SetArrayField(TEXT("meshes"), MeshObjects);
                    RendererObject->SetArrayField(TEXT("override_materials"), OverrideMaterialObjects);
                }
                RendererObjects.Add(ObjectValue(RendererObject));
            }
            HandleObject->SetNumberField(TEXT("renderer_count"), RendererObjects.Num());
            HandleObject->SetArrayField(TEXT("renderers"), RendererObjects);

            TArray<TSharedPtr<FJsonValue>> SpawnInfoObjects;
            const int32 SpawnInfoCount = StatelessEmitter->GetNumSpawnInfos();
            for (int32 SpawnInfoIndex = 0; SpawnInfoIndex < SpawnInfoCount; ++SpawnInfoIndex)
            {
                FNiagaraStatelessSpawnInfo* SpawnInfo = StatelessEmitter->GetSpawnInfoByIndex(SpawnInfoIndex);
                if (SpawnInfo == nullptr)
                {
                    continue;
                }

                TSharedRef<FJsonObject> SpawnInfoObject = MakeShared<FJsonObject>();
                SpawnInfoObject->SetStringField(TEXT("script_role"), TEXT("stateless_spawn"));
                SpawnInfoObject->SetStringField(TEXT("script_name"), Handle.GetName().ToString());
                SpawnInfoObject->SetStringField(TEXT("parameter"), TEXT("SpawnRate"));
                SpawnInfoObject->SetNumberField(TEXT("index"), SpawnInfoIndex);
                SpawnInfoObject->SetBoolField(TEXT("enabled"), SpawnInfo->bEnabled != 0);
                SpawnInfoObject->SetStringField(TEXT("type"), EnumToString(SpawnInfo->Type));
                if (SpawnInfo->Type == ENiagaraStatelessSpawnInfoType::Rate && SpawnInfo->bEnabled)
                {
                    SpawnInfoObject->SetStringField(TEXT("source"), TEXT("FNiagaraStatelessSpawnInfo::Rate"));
                    SpawnInfoObject->SetStringField(TEXT("distribution_mode"), EnumToString(SpawnInfo->Rate.Mode));
                    SpawnInfoObject->SetNumberField(TEXT("min"), SpawnInfo->Rate.Min);
                    SpawnInfoObject->SetNumberField(TEXT("max"), SpawnInfo->Rate.Max);
                    SpawnInfoObject->SetNumberField(TEXT("value"), SpawnInfo->Rate.Min == SpawnInfo->Rate.Max ? SpawnInfo->Rate.Min : SpawnInfo->Rate.Max);
                    AggregateSpawnRate += SpawnInfo->Rate.Min == SpawnInfo->Rate.Max ? SpawnInfo->Rate.Min : SpawnInfo->Rate.Max;
                    ++SpawnRateParameterCount;
                    bHasStatelessSpawnRate = true;
                }
                SpawnInfoObjects.Add(ObjectValue(SpawnInfoObject));
            }
            HandleObject->SetNumberField(TEXT("spawn_info_count"), SpawnInfoObjects.Num());
            HandleObject->SetArrayField(TEXT("spawn_infos"), SpawnInfoObjects);

            HandleObjects.Add(ObjectValue(HandleObject));
            continue;
        }

        const FVersionedNiagaraEmitter Instance = Handle.GetInstance();
        HandleObject->SetStringField(TEXT("instance_path"), IsValid(Instance.Emitter) ? Instance.Emitter->GetPathName() : FString());
        HandleObject->SetStringField(TEXT("instance_version"), Instance.Version.ToString(EGuidFormats::DigitsWithHyphens));

        FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData();
        if (!EmitterData)
        {
            HandleObject->SetStringField(TEXT("status"), TEXT("failed"));
            HandleObject->SetStringField(TEXT("reason"), TEXT("Emitter handle did not expose versioned emitter data"));
            ++FailedEmitterDataCount;
            HandleObjects.Add(ObjectValue(HandleObject));
            continue;
        }

        HandleObject->SetStringField(TEXT("status"), TEXT("checked"));
        HandleObject->SetStringField(TEXT("sim_target"), EnumToString(EmitterData->SimTarget));

        TSharedRef<FJsonObject> CpuGpuObject = MakeShared<FJsonObject>();
        CpuGpuObject->SetStringField(TEXT("emitter"), Handle.GetName().ToString());
        CpuGpuObject->SetStringField(TEXT("mode"), EnumToString(EmitterData->SimTarget));
        CpuGpuModes.Add(ObjectValue(CpuGpuObject));

        TArray<TSharedPtr<FJsonValue>> RendererObjects;
        for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
        {
            if (!IsValid(Renderer))
            {
                continue;
            }

            ++RendererCount;
            TSharedRef<FJsonObject> RendererObject = MakeShared<FJsonObject>();
            RendererObject->SetStringField(TEXT("class"), Renderer->GetClass()->GetName());
            RendererObject->SetStringField(TEXT("path"), Renderer->GetPathName());
            RendererObject->SetBoolField(TEXT("enabled"), Renderer->GetIsEnabled());
            RendererObject->SetBoolField(TEXT("sim_target_supported"), Renderer->IsSimTargetSupported(EmitterData->SimTarget));

            TArray<UMaterialInterface*> UsedMaterials;
            Renderer->GetUsedMaterials(nullptr, UsedMaterials);
            TArray<TSharedPtr<FJsonValue>> RendererMaterialPaths;
            for (UMaterialInterface* Material : UsedMaterials)
            {
                if (!IsValid(Material))
                {
                    continue;
                }

                const FString MaterialPath = Material->GetPathName();
                RendererMaterialPaths.Add(StringValue(MaterialPath));
                if (!UniqueMaterialPaths.Contains(MaterialPath))
                {
                    UniqueMaterialPaths.Add(MaterialPath);
                    TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
                    MaterialObject->SetStringField(TEXT("path"), MaterialPath);
                    MaterialObject->SetStringField(TEXT("class"), Material->GetClass()->GetName());
                    MaterialObjects.Add(ObjectValue(MaterialObject));
                }
            }
            RendererObject->SetNumberField(TEXT("used_material_count"), RendererMaterialPaths.Num());
            RendererObject->SetArrayField(TEXT("used_materials"), RendererMaterialPaths);
            if (const UNiagaraMeshRendererProperties* MeshRenderer = Cast<UNiagaraMeshRendererProperties>(Renderer))
            {
                TArray<TSharedPtr<FJsonValue>> MeshObjects;
                int32 ValidMeshCount = 0;
                for (int32 MeshIndex = 0; MeshIndex < MeshRenderer->Meshes.Num(); ++MeshIndex)
                {
                    const FNiagaraMeshRendererMeshProperties& MeshProperties = MeshRenderer->Meshes[MeshIndex];
                    TSharedRef<FJsonObject> MeshObject = MakeShared<FJsonObject>();
                    MeshObject->SetNumberField(TEXT("index"), MeshIndex);
                    MeshObject->SetStringField(TEXT("mesh_path"), IsValid(MeshProperties.Mesh) ? MeshProperties.Mesh->GetPathName() : FString());
                    MeshObject->SetBoolField(TEXT("valid"), IsValid(MeshProperties.Mesh));
                    MeshObject->SetNumberField(TEXT("scale_x"), MeshProperties.Scale.X);
                    MeshObject->SetNumberField(TEXT("scale_y"), MeshProperties.Scale.Y);
                    MeshObject->SetNumberField(TEXT("scale_z"), MeshProperties.Scale.Z);
                    MeshObject->SetNumberField(TEXT("lod_level"), MeshProperties.LODLevel);
                    if (IsValid(MeshProperties.Mesh))
                    {
                        ++ValidMeshCount;
                        MeshObject->SetNumberField(TEXT("material_slot_count"), MeshProperties.Mesh->GetStaticMaterials().Num());
                        const FStaticMeshRenderData* RenderData = MeshProperties.Mesh->GetRenderData();
                        MeshObject->SetNumberField(TEXT("render_lod_count"), RenderData ? RenderData->LODResources.Num() : 0);
                    }
                    MeshObjects.Add(ObjectValue(MeshObject));
                }

                TArray<TSharedPtr<FJsonValue>> OverrideMaterialObjects;
                for (int32 OverrideIndex = 0; OverrideIndex < MeshRenderer->OverrideMaterials.Num(); ++OverrideIndex)
                {
                    const FNiagaraMeshMaterialOverride& MaterialOverride = MeshRenderer->OverrideMaterials[OverrideIndex];
                    TSharedRef<FJsonObject> OverrideObject = MakeShared<FJsonObject>();
                    OverrideObject->SetNumberField(TEXT("index"), OverrideIndex);
                    OverrideObject->SetStringField(TEXT("explicit_material"), IsValid(MaterialOverride.ExplicitMat) ? MaterialOverride.ExplicitMat->GetPathName() : FString());
                    OverrideMaterialObjects.Add(ObjectValue(OverrideObject));
                }

                RendererObject->SetStringField(TEXT("renderer_detail"), TEXT("mesh"));
                RendererObject->SetStringField(TEXT("source_mode"), EnumToString(MeshRenderer->SourceMode));
                RendererObject->SetStringField(TEXT("facing_mode"), EnumToString(MeshRenderer->FacingMode));
                RendererObject->SetBoolField(TEXT("override_materials_enabled"), MeshRenderer->bOverrideMaterials != 0);
                RendererObject->SetNumberField(TEXT("mesh_count"), MeshRenderer->Meshes.Num());
                RendererObject->SetNumberField(TEXT("valid_mesh_count"), ValidMeshCount);
                RendererObject->SetNumberField(TEXT("override_material_count"), MeshRenderer->OverrideMaterials.Num());
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_x"), MeshRenderer->MeshBoundsScale.X);
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_y"), MeshRenderer->MeshBoundsScale.Y);
                RendererObject->SetNumberField(TEXT("mesh_bounds_scale_z"), MeshRenderer->MeshBoundsScale.Z);
                RendererObject->SetArrayField(TEXT("meshes"), MeshObjects);
                RendererObject->SetArrayField(TEXT("override_materials"), OverrideMaterialObjects);
            }
            RendererObjects.Add(ObjectValue(RendererObject));
        }
        HandleObject->SetNumberField(TEXT("renderer_count"), RendererObjects.Num());
        HandleObject->SetArrayField(TEXT("renderers"), RendererObjects);

        const int32 SpawnRateParameterCountBeforeRapidIteration = SpawnRateParameterCount;
        AddRapidIterationFloatParameters(EmitterData->EmitterSpawnScriptProps.Script, TEXT("emitter_spawn"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->EmitterUpdateScriptProps.Script, TEXT("emitter_update"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->SpawnScriptProps.Script, TEXT("particle_spawn"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        AddRapidIterationFloatParameters(EmitterData->UpdateScriptProps.Script, TEXT("particle_update"), TEXT("SpawnRate"), SpawnRateParameters, AggregateSpawnRate, SpawnRateParameterCount);
        bHasRapidIterationSpawnRate = bHasRapidIterationSpawnRate || SpawnRateParameterCount > SpawnRateParameterCountBeforeRapidIteration;

        HandleObjects.Add(ObjectValue(HandleObject));
    }

    TSharedRef<FJsonObject> Emitters = MakeShared<FJsonObject>();
    Emitters->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    Emitters->SetStringField(TEXT("source"), TEXT("UNiagaraSystem::GetEmitterHandles"));
    Emitters->SetNumberField(TEXT("count"), EmitterHandles.Num());
    Emitters->SetNumberField(TEXT("failed_emitter_data_count"), FailedEmitterDataCount);
    Emitters->SetNumberField(TEXT("renderer_count"), RendererCount);
    Emitters->SetArrayField(TEXT("handles"), HandleObjects);
    if (bZeroHandleInnerEmitterMismatch)
    {
        Emitters->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
        Emitters->SetStringField(TEXT("reason"), TEXT("Niagara package contains inner emitter objects but UNiagaraSystem::GetEmitterHandles returned zero handles in this runtime."));
        Emitters->SetNumberField(TEXT("inner_emitter_like_count"), InnerEmitterLikeCount);
    }
    Object->SetObjectField(TEXT("emitters"), Emitters);

    TSharedRef<FJsonObject> SpawnRate = MakeShared<FJsonObject>();
    if (bZeroHandleInnerEmitterMismatch)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("failed"));
        SpawnRate->SetStringField(TEXT("reason"), TEXT("Spawn rate cannot be trusted because emitter handles are empty while inner emitter objects exist."));
        SpawnRate->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), 0.0);
    }
    else if (EmitterHandles.Num() == 0)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("checked"));
        SpawnRate->SetStringField(TEXT("source"), TEXT("zero_emitters"));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), 0.0);
        SpawnRate->SetStringField(TEXT("coverage_note"), TEXT("No emitters are present, so aggregate spawn rate is deterministically zero."));
    }
    else if (SpawnRateParameterCount > 0)
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("checked"));
        SpawnRate->SetStringField(TEXT("source"), bHasStatelessSpawnRate && bHasRapidIterationSpawnRate ? TEXT("mixed_spawn_rate_parameters") : (bHasStatelessSpawnRate ? TEXT("stateless_spawn_infos") : TEXT("rapid_iteration_parameters")));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), AggregateSpawnRate);
        SpawnRate->SetNumberField(TEXT("parameter_count"), SpawnRateParameterCount);
        SpawnRate->SetArrayField(TEXT("parameters"), SpawnRateParameters);
    }
    else
    {
        SpawnRate->SetStringField(TEXT("status"), TEXT("unknown"));
        SpawnRate->SetStringField(TEXT("reason"), TEXT("No rapid-iteration SpawnRate parameter was found in non-empty Niagara emitters"));
        SpawnRate->SetArrayField(TEXT("parameters"), SpawnRateParameters);
    }
    Object->SetObjectField(TEXT("spawn_rate"), SpawnRate);

    TSharedRef<FJsonObject> CpuGpuMode = MakeShared<FJsonObject>();
    CpuGpuMode->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    CpuGpuMode->SetStringField(TEXT("source"), EmitterHandles.Num() == 0 ? TEXT("zero_emitters") : TEXT("FVersionedNiagaraEmitterData::SimTarget"));
    CpuGpuMode->SetStringField(TEXT("mode"), EmitterHandles.Num() == 0 ? TEXT("not_applicable_no_emitters") : TEXT("per_emitter"));
    if (bZeroHandleInnerEmitterMismatch)
    {
        CpuGpuMode->SetStringField(TEXT("reason"), TEXT("CPU/GPU mode cannot be trusted because emitter handles are empty while inner emitter objects exist."));
    }
    CpuGpuMode->SetArrayField(TEXT("emitters"), CpuGpuModes);
    Object->SetObjectField(TEXT("cpu_gpu_mode"), CpuGpuMode);

    TSharedRef<FJsonObject> Materials = MakeShared<FJsonObject>();
    Materials->SetStringField(TEXT("status"), FailedEmitterDataCount == 0 && !bZeroHandleInnerEmitterMismatch ? TEXT("checked") : TEXT("failed"));
    Materials->SetStringField(TEXT("source"), EmitterHandles.Num() == 0 ? TEXT("zero_emitters") : TEXT("UNiagaraRendererProperties::GetUsedMaterials"));
    Materials->SetNumberField(TEXT("count"), MaterialObjects.Num());
    if (bZeroHandleInnerEmitterMismatch)
    {
        Materials->SetStringField(TEXT("reason"), TEXT("Renderer material extraction cannot be trusted because emitter handles are empty while inner emitter objects exist."));
    }
    Materials->SetArrayField(TEXT("items"), MaterialObjects);
    Object->SetObjectField(TEXT("materials"), Materials);

    FString ScalabilityOverrides;
    if (TryExportPropertyText(Asset, TEXT("ScalabilityOverrides"), ScalabilityOverrides))
    {
        TSharedRef<FJsonObject> Scalability = MakeShared<FJsonObject>();
        Scalability->SetStringField(TEXT("status"), TEXT("checked"));
        Scalability->SetStringField(TEXT("source"), TEXT("ScalabilityOverrides reflection"));
        Scalability->SetStringField(TEXT("raw"), ScalabilityOverrides);
        Scalability->SetNumberField(TEXT("override_count"), ScalabilityOverrides.TrimStartAndEnd().IsEmpty() ? 0 : 1);
        Object->SetObjectField(TEXT("scalability"), Scalability);
    }
    else
    {
        SetUnknownField(Object, TEXT("scalability"), TEXT("Niagara scalability overrides were not readable through reflection"));
    }
}

TSharedRef<FJsonObject> Vector2DObject(const FVector2D& Value)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("x"), Value.X);
    Object->SetNumberField(TEXT("y"), Value.Y);
    return Object;
}

bool IsFiniteVector2D(const FVector2D& Value)
{
    return FMath::IsFinite(Value.X) && FMath::IsFinite(Value.Y);
}

void AddWidgetNavigationRule(
    const FString& Direction,
    const FWidgetNavigationData& Data,
    TArray<TSharedPtr<FJsonValue>>& OutRules,
    int32& OutExplicitRuleCount
)
{
    TSharedRef<FJsonObject> Rule = MakeShared<FJsonObject>();
    Rule->SetStringField(TEXT("direction"), Direction);
    Rule->SetStringField(TEXT("rule"), EnumToString(Data.Rule));
    Rule->SetStringField(TEXT("widget_to_focus"), Data.WidgetToFocus.ToString());
    Rule->SetStringField(TEXT("resolved_widget"), Data.Widget.IsValid() ? Data.Widget->GetPathName() : FString());
    if (Data.Rule == EUINavigationRule::Explicit && (!Data.WidgetToFocus.IsNone() || Data.Widget.IsValid()))
    {
        ++OutExplicitRuleCount;
    }
    OutRules.Add(ObjectValue(Rule));
}

UWidgetTree* ResolveWidgetTreeArchetype(UObject* Asset, const UWidgetBlueprintGeneratedClass*& OutGeneratedClass)
{
    OutGeneratedClass = nullptr;
    const UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    OutGeneratedClass = Blueprint
        ? Cast<UWidgetBlueprintGeneratedClass>(Blueprint->GeneratedClass)
        : Cast<UWidgetBlueprintGeneratedClass>(Asset ? Asset->GetClass() : nullptr);
#if WITH_EDITORONLY_DATA
    if (UBaseWidgetBlueprint* WidgetBlueprint = Cast<UBaseWidgetBlueprint>(Asset))
    {
        if (WidgetBlueprint->WidgetTree)
        {
            return WidgetBlueprint->WidgetTree;
        }
    }
#endif
    return OutGeneratedClass ? OutGeneratedClass->GetWidgetTreeArchetype() : nullptr;
}

const FWidgetNavigationData* GetWidgetNavigationDataForDirection(const UWidgetNavigation* Navigation, const EUINavigation Direction)
{
    if (!Navigation)
    {
        return nullptr;
    }

    switch (Direction)
    {
    case EUINavigation::Up:
        return &Navigation->Up;
    case EUINavigation::Down:
        return &Navigation->Down;
    case EUINavigation::Left:
        return &Navigation->Left;
    case EUINavigation::Right:
        return &Navigation->Right;
    case EUINavigation::Next:
        return &Navigation->Next;
    case EUINavigation::Previous:
        return &Navigation->Previous;
    default:
        return nullptr;
    }
}

FString WidgetNameForSlateWidget(const TArray<UWidget*>& Widgets, const TSharedPtr<SWidget>& SlateWidget)
{
    if (!SlateWidget.IsValid())
    {
        return FString();
    }

    for (UWidget* Widget : Widgets)
    {
        if (IsValid(Widget) && Widget->GetCachedWidget() == SlateWidget)
        {
            return Widget->GetName();
        }
    }
    return SlateWidget->ToString();
}

void CollectWidgetAnimationAssets(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass, TArray<UWidgetAnimation*>& OutAnimations)
{
    OutAnimations.Reset();
#if WITH_EDITORONLY_DATA
    if (const UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Asset))
    {
        for (UWidgetAnimation* Animation : WidgetBlueprint->Animations)
        {
            if (IsValid(Animation))
            {
                OutAnimations.Add(Animation);
            }
        }
    }
#endif
    if (OutAnimations.Num() == 0 && GeneratedClass)
    {
        for (UWidgetAnimation* Animation : GeneratedClass->Animations)
        {
            if (IsValid(Animation))
            {
                OutAnimations.Add(Animation);
            }
        }
    }
}

TSharedRef<FJsonObject> BuildWidgetMenuAnimationQuality(UObject* Asset, const UWidgetBlueprintGeneratedClass* GeneratedClass)
{
    TArray<UWidgetAnimation*> Animations;
    CollectWidgetAnimationAssets(Asset, GeneratedClass, Animations);

    TSharedRef<FJsonObject> Summary = MakeShared<FJsonObject>();
    Summary->SetStringField(TEXT("method"), TEXT("widget_animation_movie_scene_static_scan"));
    Summary->SetNumberField(TEXT("animation_count"), Animations.Num());

    TArray<TSharedPtr<FJsonValue>> AnimationItems;
    int32 CheckedAnimationCount = 0;
    int32 FailedAnimationCount = 0;
    int32 RenderOpacityTrackTotal = 0;
    int32 FloatKeyTotal = 0;

    for (UWidgetAnimation* Animation : Animations)
    {
        TSharedRef<FJsonObject> AnimationObject = MakeShared<FJsonObject>();
        AnimationObject->SetStringField(TEXT("name"), Animation->GetName());
        AnimationObject->SetStringField(TEXT("path"), Animation->GetPathName());
#if WITH_EDITOR
        AnimationObject->SetStringField(TEXT("display_label"), Animation->GetDisplayLabel());
#endif
        AnimationObject->SetNumberField(TEXT("start_time_seconds"), Animation->GetStartTime());
        AnimationObject->SetNumberField(TEXT("end_time_seconds"), Animation->GetEndTime());

        const UMovieScene* MovieScene = Animation->GetMovieScene();
        const bool bHasMovieScene = IsValid(MovieScene);
        AnimationObject->SetBoolField(TEXT("movie_scene_present"), bHasMovieScene);

        const TArray<FWidgetAnimationBinding>& AnimationBindings = Animation->GetBindings();
        AnimationObject->SetNumberField(TEXT("animation_binding_count"), AnimationBindings.Num());
        TArray<TSharedPtr<FJsonValue>> BindingItems;
        for (const FWidgetAnimationBinding& Binding : AnimationBindings)
        {
            TSharedRef<FJsonObject> BindingObject = MakeShared<FJsonObject>();
            BindingObject->SetStringField(TEXT("widget_name"), Binding.WidgetName.ToString());
            BindingObject->SetStringField(TEXT("slot_widget_name"), Binding.SlotWidgetName.ToString());
            BindingObject->SetStringField(TEXT("animation_guid"), Binding.AnimationGuid.ToString());
            BindingObject->SetBoolField(TEXT("is_root_widget"), Binding.bIsRootWidget);
            BindingItems.Add(ObjectValue(BindingObject));
        }
        AnimationObject->SetArrayField(TEXT("animation_bindings"), BindingItems);

        int32 PossessableCount = 0;
        int32 ObjectBindingCount = 0;
        int32 TrackCount = 0;
        int32 RenderOpacityTrackCount = 0;
        int32 FloatSectionCount = 0;
        int32 FloatKeyCount = 0;
        TArray<TSharedPtr<FJsonValue>> MovieSceneBindings;

        if (MovieScene)
        {
            PossessableCount = MovieScene->GetPossessableCount();
            const TArray<FMovieSceneBinding>& Bindings = MovieScene->GetBindings();
            ObjectBindingCount = Bindings.Num();
            for (const FMovieSceneBinding& Binding : Bindings)
            {
                TSharedRef<FJsonObject> BindingObject = MakeShared<FJsonObject>();
                BindingObject->SetStringField(TEXT("name"), Binding.GetName());
                BindingObject->SetStringField(TEXT("guid"), Binding.GetObjectGuid().ToString());

                TArray<TSharedPtr<FJsonValue>> TrackItems;
                for (UMovieSceneTrack* Track : Binding.GetTracks())
                {
                    if (!IsValid(Track))
                    {
                        continue;
                    }
                    ++TrackCount;
                    TSharedRef<FJsonObject> TrackObject = MakeShared<FJsonObject>();
                    TrackObject->SetStringField(TEXT("class"), Track->GetClass() ? Track->GetClass()->GetName() : FString());

                    const UMovieScenePropertyTrack* PropertyTrack = Cast<UMovieScenePropertyTrack>(Track);
                    const FName PropertyName = PropertyTrack ? PropertyTrack->GetPropertyName() : NAME_None;
                    const FName PropertyPath = PropertyTrack ? PropertyTrack->GetPropertyPath() : NAME_None;
                    TrackObject->SetStringField(TEXT("property_name"), PropertyName.ToString());
                    TrackObject->SetStringField(TEXT("property_path"), PropertyPath.ToString());

                    int32 TrackFloatSectionCount = 0;
                    int32 TrackFloatKeyCount = 0;
                    TArray<TSharedPtr<FJsonValue>> SectionItems;
                    for (UMovieSceneSection* Section : Track->GetAllSections())
                    {
                        if (!IsValid(Section))
                        {
                            continue;
                        }
                        TSharedRef<FJsonObject> SectionObject = MakeShared<FJsonObject>();
                        SectionObject->SetStringField(TEXT("class"), Section->GetClass() ? Section->GetClass()->GetName() : FString());
                        SectionObject->SetBoolField(TEXT("has_start_frame"), Section->HasStartFrame());
                        SectionObject->SetBoolField(TEXT("has_end_frame"), Section->HasEndFrame());
                        if (Section->HasStartFrame())
                        {
                            SectionObject->SetNumberField(TEXT("inclusive_start_frame"), Section->GetInclusiveStartFrame().Value);
                        }
                        if (Section->HasEndFrame())
                        {
                            SectionObject->SetNumberField(TEXT("exclusive_end_frame"), Section->GetExclusiveEndFrame().Value);
                        }

                        const UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(Section);
                        if (FloatSection)
                        {
                            ++TrackFloatSectionCount;
                            ++FloatSectionCount;
                            const FMovieSceneFloatChannel& Channel = FloatSection->GetChannel();
                            const int32 KeyCount = Channel.GetNumKeys();
                            TrackFloatKeyCount += KeyCount;
                            FloatKeyCount += KeyCount;
                            SectionObject->SetNumberField(TEXT("float_key_count"), KeyCount);

                            TArray<TSharedPtr<FJsonValue>> Keys;
                            const TArrayView<const FFrameNumber> Times = Channel.GetTimes();
                            const TArrayView<const FMovieSceneFloatValue> Values = Channel.GetValues();
                            const int32 KeySampleCount = FMath::Min(Times.Num(), Values.Num());
                            for (int32 KeyIndex = 0; KeyIndex < KeySampleCount; ++KeyIndex)
                            {
                                TSharedRef<FJsonObject> KeyObject = MakeShared<FJsonObject>();
                                KeyObject->SetNumberField(TEXT("frame"), Times[KeyIndex].Value);
                                KeyObject->SetNumberField(TEXT("value"), Values[KeyIndex].Value);
                                Keys.Add(ObjectValue(KeyObject));
                            }
                            SectionObject->SetArrayField(TEXT("keys"), Keys);
                        }
                        SectionItems.Add(ObjectValue(SectionObject));
                    }

                    const bool bRenderOpacityTrack = PropertyName == FName(TEXT("RenderOpacity")) && TrackFloatSectionCount > 0;
                    if (bRenderOpacityTrack)
                    {
                        ++RenderOpacityTrackCount;
                    }
                    TrackObject->SetBoolField(TEXT("render_opacity_track"), bRenderOpacityTrack);
                    TrackObject->SetNumberField(TEXT("section_count"), Track->GetAllSections().Num());
                    TrackObject->SetNumberField(TEXT("float_section_count"), TrackFloatSectionCount);
                    TrackObject->SetNumberField(TEXT("float_key_count"), TrackFloatKeyCount);
                    TrackObject->SetArrayField(TEXT("sections"), SectionItems);
                    TrackItems.Add(ObjectValue(TrackObject));
                }

                BindingObject->SetNumberField(TEXT("track_count"), TrackItems.Num());
                BindingObject->SetArrayField(TEXT("tracks"), TrackItems);
                MovieSceneBindings.Add(ObjectValue(BindingObject));
            }
        }

        RenderOpacityTrackTotal += RenderOpacityTrackCount;
        FloatKeyTotal += FloatKeyCount;
        AnimationObject->SetNumberField(TEXT("movie_scene_possessable_count"), PossessableCount);
        AnimationObject->SetNumberField(TEXT("movie_scene_binding_count"), ObjectBindingCount);
        AnimationObject->SetNumberField(TEXT("track_count"), TrackCount);
        AnimationObject->SetNumberField(TEXT("render_opacity_track_count"), RenderOpacityTrackCount);
        AnimationObject->SetNumberField(TEXT("float_section_count"), FloatSectionCount);
        AnimationObject->SetNumberField(TEXT("float_key_count"), FloatKeyCount);
        AnimationObject->SetArrayField(TEXT("movie_scene_bindings"), MovieSceneBindings);

        const bool bAnimationValid = bHasMovieScene
            && AnimationBindings.Num() > 0
            && PossessableCount > 0
            && ObjectBindingCount > 0
            && RenderOpacityTrackCount > 0
            && FloatKeyCount >= 2
            && Animation->GetEndTime() > Animation->GetStartTime();
        if (bAnimationValid)
        {
            AnimationObject->SetStringField(TEXT("status"), TEXT("checked"));
            ++CheckedAnimationCount;
        }
        else
        {
            AnimationObject->SetStringField(TEXT("status"), TEXT("failed"));
            AnimationObject->SetStringField(TEXT("reason"), TEXT("Widget animation is missing a MovieScene, binding, possessable, RenderOpacity float track, keyed section, or positive duration"));
            ++FailedAnimationCount;
        }
        AnimationItems.Add(ObjectValue(AnimationObject));
    }

    Summary->SetNumberField(TEXT("checked_animation_count"), CheckedAnimationCount);
    Summary->SetNumberField(TEXT("failed_animation_count"), FailedAnimationCount);
    Summary->SetNumberField(TEXT("render_opacity_track_count"), RenderOpacityTrackTotal);
    Summary->SetNumberField(TEXT("float_key_count"), FloatKeyTotal);
    Summary->SetArrayField(TEXT("animations"), AnimationItems);
    Summary->SetStringField(
        TEXT("coverage_note"),
        TEXT("Static scan of UWidgetAnimation source data and MovieScene property tracks. Live time-sampled playback and pixel renders are verified during live editor widget observation.")
    );
    if (Animations.Num() == 0)
    {
        Summary->SetStringField(TEXT("status"), TEXT("not_applicable"));
        Summary->SetStringField(TEXT("reason"), TEXT("Widget Blueprint has no animations"));
    }
    else if (FailedAnimationCount == 0)
    {
        Summary->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        Summary->SetStringField(TEXT("status"), TEXT("failed"));
    }
    return Summary;
}

UWidget* ResolveRuntimeNavigationTarget(UWidgetTree* WidgetTree, const FWidgetNavigationData& NavigationData)
{
    if (NavigationData.Widget.IsValid())
    {
        return NavigationData.Widget.Get();
    }
    if (WidgetTree && !NavigationData.WidgetToFocus.IsNone())
    {
        return WidgetTree->FindWidget(NavigationData.WidgetToFocus);
    }
    return nullptr;
}

bool TryGetGamepadNavigationKey(const EUINavigation Direction, FKey& OutKey)
{
    switch (Direction)
    {
    case EUINavigation::Left:
        OutKey = EKeys::Gamepad_DPad_Left;
        return true;
    case EUINavigation::Right:
        OutKey = EKeys::Gamepad_DPad_Right;
        return true;
    case EUINavigation::Up:
        OutKey = EKeys::Gamepad_DPad_Up;
        return true;
    case EUINavigation::Down:
        OutKey = EKeys::Gamepad_DPad_Down;
        return true;
    default:
        return false;
    }
}

bool CodexWaitForPIEState(const bool bWantPlayWorld, const float TimeoutSeconds)
{
    (void)TimeoutSeconds;
    return GEditor && ((GEditor->PlayWorld != nullptr) == bWantPlayWorld);
}

TSharedRef<FJsonObject> CodexRunWidgetRuntimeNavigationCheck(UObject* Asset, const FIntPoint DrawSize)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("status"), TEXT("failed"));
    Report->SetStringField(TEXT("asset_path"), AssetPath);
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("method"), TEXT("slate_virtual_window_controller_navigation"));
    Report->SetStringField(TEXT("navigation_genesis"), TEXT("controller"));
    Report->SetNumberField(TEXT("virtual_window_width"), DrawSize.X);
    Report->SetNumberField(TEXT("virtual_window_height"), DrawSize.Y);
    Report->SetBoolField(TEXT("registered_virtual_window"), false);

    auto Fail = [&Report](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), Reason);
        return Report;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Live controller navigation traversal requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(Asset))
    {
        return Fail(TEXT("Widget asset could not be loaded"));
    }
    if (!FSlateApplication::IsInitialized())
    {
        return Fail(TEXT("Slate application is not initialized; controller navigation traversal requires an initialized Unreal Editor UI runtime"));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* ArchetypeTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!ArchetypeTree || !ArchetypeTree->RootWidget)
    {
        return Fail(TEXT("Widget tree root was unavailable"));
    }
    if (!GeneratedClass || !GeneratedClass->IsChildOf(UUserWidget::StaticClass()))
    {
        return Fail(TEXT("Widget Blueprint generated class was unavailable or is not a UUserWidget class"));
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!EditorWorld)
    {
        return Fail(TEXT("Editor world was unavailable for live Widget Blueprint instantiation"));
    }

    UUserWidget* Instance = CreateWidget<UUserWidget>(EditorWorld, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
    if (!Instance)
    {
        return Fail(TEXT("CreateWidget did not instantiate the Widget Blueprint"));
    }

    Instance->AddToRoot();
    TSharedPtr<SVirtualWindow> VirtualWindow;
    bool bRegisteredVirtualWindow = false;
    FSlateApplication& SlateApplication = FSlateApplication::Get();
    ON_SCOPE_EXIT
    {
        if (FSlateApplication::IsInitialized())
        {
            SlateApplication.ClearUserFocus(0, EFocusCause::SetDirectly);
            SlateApplication.ClearKeyboardFocus(EFocusCause::SetDirectly);
            if (bRegisteredVirtualWindow && VirtualWindow.IsValid())
            {
                SlateApplication.UnregisterVirtualWindow(VirtualWindow.ToSharedRef());
            }
        }
        if (Instance)
        {
            Instance->RemoveFromRoot();
        }
    };

    TSharedRef<SWidget> RootSlateWidget = Instance->TakeWidget();
    if (!Instance->WidgetTree || !Instance->WidgetTree->RootWidget)
    {
        return Fail(TEXT("Instantiated Widget Blueprint has no runtime widget tree root"));
    }

    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    VirtualWindow = SNew(SVirtualWindow).Size(RenderDrawSize);
    VirtualWindow->SetIsFocusable(true);
    VirtualWindow->SetContent(RootSlateWidget);
    VirtualWindow->Resize(RenderDrawSize);
    SlateApplication.RegisterVirtualWindow(VirtualWindow.ToSharedRef());
    bRegisteredVirtualWindow = true;
    Report->SetBoolField(TEXT("registered_virtual_window"), true);

    VirtualWindow->SlatePrepass(1.0f);
    RootSlateWidget->SlatePrepass(1.0f);

    IConsoleVariable* GamepadEditorNavigationCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Slate.EnableGamepadEditorNavigation"));
    Report->SetBoolField(TEXT("slate_enable_gamepad_editor_navigation"), GamepadEditorNavigationCVar ? GamepadEditorNavigationCVar->GetBool() : true);
    Report->SetStringField(TEXT("generated_class"), GeneratedClass->GetPathName());
    Report->SetStringField(TEXT("widget_tree"), Instance->WidgetTree->GetPathName());

    TArray<UWidget*> Widgets;
    Instance->WidgetTree->GetAllWidgets(Widgets);

    static const EUINavigation DirectionsToAttempt[] = {
        EUINavigation::Left,
        EUINavigation::Right,
        EUINavigation::Up,
        EUINavigation::Down,
        EUINavigation::Next,
        EUINavigation::Previous
    };

    int32 FocusableWidgetCount = 0;
    int32 ExplicitTransitionCount = 0;
    int32 AttemptedTransitionCount = 0;
    int32 CheckedTransitionCount = 0;
    int32 FailedTransitionCount = 0;
    int32 InputEventAttemptedTransitionCount = 0;
    int32 InputEventCheckedTransitionCount = 0;
    int32 InputEventFailedTransitionCount = 0;
    int32 InputEventSkippedTransitionCount = 0;
    TArray<TSharedPtr<FJsonValue>> Attempts;

    for (UWidget* Widget : Widgets)
    {
        UButton* SourceButton = Cast<UButton>(Widget);
        if (!IsValid(SourceButton) || !SourceButton->GetIsFocusable())
        {
            continue;
        }

        ++FocusableWidgetCount;
        const TSharedPtr<SWidget> SourceSlateWidget = SourceButton->GetCachedWidget();
        for (const EUINavigation Direction : DirectionsToAttempt)
        {
            const FWidgetNavigationData* NavigationData = GetWidgetNavigationDataForDirection(SourceButton->Navigation, Direction);
            if (!NavigationData || NavigationData->Rule != EUINavigationRule::Explicit)
            {
                continue;
            }

            ++ExplicitTransitionCount;
            ++AttemptedTransitionCount;
            UWidget* TargetWidget = ResolveRuntimeNavigationTarget(Instance->WidgetTree, *NavigationData);
            const TSharedPtr<SWidget> TargetSlateWidget = IsValid(TargetWidget) ? TargetWidget->GetCachedWidget() : TSharedPtr<SWidget>();

            TSharedRef<FJsonObject> Attempt = MakeShared<FJsonObject>();
            Attempt->SetStringField(TEXT("status"), TEXT("failed"));
            Attempt->SetStringField(TEXT("source_widget"), SourceButton->GetName());
            Attempt->SetStringField(TEXT("source_path"), SourceButton->GetPathName());
            Attempt->SetStringField(TEXT("direction"), EnumToString(Direction));
            Attempt->SetStringField(TEXT("rule"), EnumToString(NavigationData->Rule));
            Attempt->SetStringField(TEXT("widget_to_focus"), NavigationData->WidgetToFocus.ToString());
            Attempt->SetStringField(TEXT("target_widget"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetStringField(TEXT("target_path"), IsValid(TargetWidget) ? TargetWidget->GetPathName() : FString());
            Attempt->SetStringField(TEXT("navigation_genesis"), TEXT("controller"));
            Attempt->SetStringField(TEXT("processor"), TEXT("FSlateApplication::ProcessReply(FReply::SetNavigation, ENavigationGenesis::Controller)"));
            Attempt->SetStringField(TEXT("input_event_status"), TEXT("not_attempted"));
            Attempt->SetStringField(TEXT("input_event_processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent)"));
            Attempt->SetBoolField(TEXT("source_slate_valid"), SourceSlateWidget.IsValid());
            Attempt->SetBoolField(TEXT("target_slate_valid"), TargetSlateWidget.IsValid());
            Attempt->SetBoolField(TEXT("source_supports_keyboard_focus"), SourceSlateWidget.IsValid() && SourceSlateWidget->SupportsKeyboardFocus());
            Attempt->SetBoolField(TEXT("target_supports_keyboard_focus"), TargetSlateWidget.IsValid() && TargetSlateWidget->SupportsKeyboardFocus());

            FWidgetPath SourcePath;
            const bool bSourcePathFound = SourceSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(SourceSlateWidget.ToSharedRef(), SourcePath, EVisibility::All);
            FWidgetPath TargetPath;
            const bool bTargetPathFound = TargetSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(TargetSlateWidget.ToSharedRef(), TargetPath, EVisibility::All);
            Attempt->SetBoolField(TEXT("source_path_found"), bSourcePathFound);
            Attempt->SetBoolField(TEXT("target_path_found"), bTargetPathFound);

            if (!SourceSlateWidget.IsValid() || !TargetSlateWidget.IsValid() || !bSourcePathFound || !bTargetPathFound)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Source or target Slate widget could not be resolved inside the registered virtual window"));
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("skipped"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Source or target Slate widget could not be resolved for raw gamepad key-event routing"));
                ++InputEventSkippedTransitionCount;
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const bool bSetFocus = SlateApplication.SetUserFocus(0, SourceSlateWidget, EFocusCause::SetDirectly);
            const TSharedPtr<SWidget> FocusBefore = SlateApplication.GetUserFocusedWidget(0);
            const bool bSourceFocusReady = FocusBefore == SourceSlateWidget;
            Attempt->SetBoolField(TEXT("set_focus_success"), bSetFocus);
            Attempt->SetStringField(TEXT("focus_before"), WidgetNameForSlateWidget(Widgets, FocusBefore));
            Attempt->SetBoolField(TEXT("focus_before_is_source"), bSourceFocusReady);
            Attempt->SetBoolField(TEXT("source_focus_ready"), bSourceFocusReady);
            if (!bSourceFocusReady)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Slate user focus could not be set to the source widget before traversal"));
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("skipped"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Slate user focus could not be set to the source widget before raw gamepad key-event routing"));
                ++InputEventSkippedTransitionCount;
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            FReply NavigationReply = FReply::Handled().SetNavigation(Direction, ENavigationGenesis::Controller, ENavigationSource::FocusedWidget);
            SlateApplication.ProcessReply(SourcePath, NavigationReply, nullptr, nullptr, 0);

            const TSharedPtr<SWidget> FocusAfter = SlateApplication.GetUserFocusedWidget(0);
            const bool bReachedExpected = FocusAfter == TargetSlateWidget;
            Attempt->SetStringField(TEXT("focus_after"), WidgetNameForSlateWidget(Widgets, FocusAfter));
            Attempt->SetStringField(TEXT("expected_focus_after"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetBoolField(TEXT("focus_reached_expected"), bReachedExpected);
            if (bReachedExpected)
            {
                Attempt->SetStringField(TEXT("status"), TEXT("checked"));
                ++CheckedTransitionCount;
            }
            else
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Controller navigation reply did not move Slate focus to the explicit target widget"));
                ++FailedTransitionCount;
            }

            FKey InputEventKey;
            if (!TryGetGamepadNavigationKey(Direction, InputEventKey))
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("not_applicable"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("This probe only maps directional controller navigation to UE gamepad D-pad key events; Next/Previous are covered by the FReply navigation gate."));
                ++InputEventSkippedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            ++InputEventAttemptedTransitionCount;
            Attempt->SetStringField(TEXT("input_event_key"), InputEventKey.ToString());
            Attempt->SetStringField(TEXT("input_event_origin"), TEXT("gamepad_dpad_synthesized_fkeyevent"));
            Attempt->SetBoolField(TEXT("input_event_physical_device_polled"), false);
            Attempt->SetStringField(TEXT("input_event_physical_device_note"), TEXT("This is a real Slate key-event routing probe using UE gamepad keys; it does not poll a physical controller device."));

            const bool bInputSetUserFocus = SlateApplication.SetUserFocus(0, SourceSlateWidget, EFocusCause::SetDirectly);
            const bool bInputSetKeyboardFocus = SlateApplication.SetKeyboardFocus(SourceSlateWidget, EFocusCause::SetDirectly);
            const TSharedPtr<SWidget> InputFocusBefore = SlateApplication.GetUserFocusedWidget(0);
            const bool bInputSourceFocusReady = InputFocusBefore == SourceSlateWidget;
            Attempt->SetBoolField(TEXT("input_event_set_user_focus_success"), bInputSetUserFocus);
            Attempt->SetBoolField(TEXT("input_event_set_keyboard_focus_success"), bInputSetKeyboardFocus);
            Attempt->SetStringField(TEXT("input_event_focus_before"), WidgetNameForSlateWidget(Widgets, InputFocusBefore));
            Attempt->SetBoolField(TEXT("input_event_focus_before_is_source"), bInputSourceFocusReady);

            if (!bInputSourceFocusReady)
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("failed"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Slate focus could not be reset to the source widget before raw gamepad key-event routing"));
                ++InputEventFailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const FKeyEvent KeyDownEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const EUINavigation InputDirection = SlateApplication.GetNavigationDirectionFromKey(KeyDownEvent);
            Attempt->SetStringField(TEXT("input_event_navigation_direction"), EnumToString(InputDirection));
            Attempt->SetBoolField(TEXT("input_event_direction_matches_rule"), InputDirection == Direction);

            const bool bKeyDownHandled = SlateApplication.ProcessKeyDownEvent(KeyDownEvent);
            const TSharedPtr<SWidget> InputFocusAfter = SlateApplication.GetUserFocusedWidget(0);
            const bool bInputReachedExpected = InputFocusAfter == TargetSlateWidget;
            const FKeyEvent KeyUpEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const bool bKeyUpHandled = SlateApplication.ProcessKeyUpEvent(KeyUpEvent);
            Attempt->SetBoolField(TEXT("input_event_key_down_handled"), bKeyDownHandled);
            Attempt->SetBoolField(TEXT("input_event_key_up_handled"), bKeyUpHandled);
            Attempt->SetStringField(TEXT("input_event_focus_after"), WidgetNameForSlateWidget(Widgets, InputFocusAfter));
            Attempt->SetStringField(TEXT("input_event_expected_focus_after"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetBoolField(TEXT("input_event_focus_reached_expected"), bInputReachedExpected);

            if (bKeyDownHandled && InputDirection == Direction && bInputReachedExpected)
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("checked"));
                ++InputEventCheckedTransitionCount;
            }
            else
            {
                Attempt->SetStringField(TEXT("input_event_status"), TEXT("failed"));
                Attempt->SetStringField(TEXT("input_event_reason"), TEXT("Raw UE gamepad key event did not route through Slate navigation to the explicit target widget"));
                ++InputEventFailedTransitionCount;
            }
            Attempts.Add(ObjectValue(Attempt));
        }
    }

    Report->SetNumberField(TEXT("focusable_widget_count"), FocusableWidgetCount);
    Report->SetNumberField(TEXT("explicit_transition_count"), ExplicitTransitionCount);
    Report->SetNumberField(TEXT("attempted_transition_count"), AttemptedTransitionCount);
    Report->SetNumberField(TEXT("checked_transition_count"), CheckedTransitionCount);
    Report->SetNumberField(TEXT("failed_transition_count"), FailedTransitionCount);
    Report->SetArrayField(TEXT("attempts"), Attempts);

    TSharedRef<FJsonObject> InputEventNavigation = MakeShared<FJsonObject>();
    InputEventNavigation->SetStringField(TEXT("method"), TEXT("slate_gamepad_key_event_navigation"));
    InputEventNavigation->SetStringField(TEXT("processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent(EKeys::Gamepad_DPad_*))"));
    InputEventNavigation->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    InputEventNavigation->SetBoolField(TEXT("physical_device_polled"), false);
    InputEventNavigation->SetStringField(TEXT("physical_device_note"), TEXT("No physical controller hardware is polled; this probe synthesizes UE gamepad FKeyEvent values and routes them through the live Slate input path."));
    InputEventNavigation->SetNumberField(TEXT("attempted_transition_count"), InputEventAttemptedTransitionCount);
    InputEventNavigation->SetNumberField(TEXT("checked_transition_count"), InputEventCheckedTransitionCount);
    InputEventNavigation->SetNumberField(TEXT("failed_transition_count"), InputEventFailedTransitionCount);
    InputEventNavigation->SetNumberField(TEXT("skipped_transition_count"), InputEventSkippedTransitionCount);
    InputEventNavigation->SetStringField(
        TEXT("coverage_note"),
        TEXT("Verifies actual Slate key-event routing for directional gamepad navigation on the instantiated Widget Blueprint inside the registered virtual window. This is stronger than directly injecting FReply navigation, but it is not physical controller polling and not PIE gameplay viewport input.")
    );
    if (InputEventAttemptedTransitionCount == 0)
    {
        InputEventNavigation->SetStringField(TEXT("status"), TEXT("not_applicable"));
        InputEventNavigation->SetStringField(TEXT("reason"), TEXT("No explicit directional controller-navigation transitions were present for D-pad key-event routing"));
    }
    else if (InputEventFailedTransitionCount == 0 && InputEventCheckedTransitionCount == InputEventAttemptedTransitionCount)
    {
        InputEventNavigation->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        InputEventNavigation->SetStringField(TEXT("status"), TEXT("failed"));
        InputEventNavigation->SetStringField(TEXT("reason"), TEXT("One or more raw UE gamepad key-event transitions failed live Slate routing"));
    }
    Report->SetObjectField(TEXT("input_event_navigation"), InputEventNavigation);
    Report->SetStringField(
        TEXT("coverage_note"),
        TEXT("Instantiates the Widget Blueprint in the live editor, attaches it to a registered SVirtualWindow, sends controller-origin FReply navigation and raw gamepad D-pad FKeyEvent navigation through FSlateApplication, and verifies user focus lands on the expected cached Slate widget.")
    );

    if (AttemptedTransitionCount == 0)
    {
        Report->SetStringField(TEXT("status"), TEXT("not_applicable"));
        Report->SetStringField(TEXT("reason"), TEXT("No explicit focusable controller-navigation transitions were present on runtime UButton widgets"));
    }
    else if (FailedTransitionCount == 0
        && CheckedTransitionCount == AttemptedTransitionCount
        && (InputEventAttemptedTransitionCount == 0 || (InputEventFailedTransitionCount == 0 && InputEventCheckedTransitionCount == InputEventAttemptedTransitionCount)))
    {
        Report->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), InputEventFailedTransitionCount > 0
            ? TEXT("One or more raw UE gamepad key-event transitions failed live Slate focus traversal")
            : TEXT("One or more explicit controller-navigation transitions failed live Slate focus traversal"));
    }
    return Report;
}

bool CodexIsUnsafeWidgetPIEViewportProbeEnabled()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("CodexEnableWidgetPIEViewportProbe")))
    {
        return true;
    }

    return IsTruthySetting(FPlatformMisc::GetEnvironmentVariable(TEXT("CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE")));
}

TSharedRef<FJsonObject> CodexBuildWidgetPIEViewportInputQuarantineReport(UObject* Asset, const FIntPoint DrawSize)
{
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("status"), TEXT("quarantined"));
    Report->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("method"), TEXT("pie_game_viewport_gamepad_key_event_navigation"));
    Report->SetStringField(TEXT("input_event_origin"), TEXT("gamepad_dpad_synthesized_fkeyevent"));
    Report->SetStringField(TEXT("input_event_processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent(EKeys::Gamepad_DPad_*))"));
    Report->SetBoolField(TEXT("physical_device_polled"), false);
    Report->SetBoolField(TEXT("custom_pie_window_registered"), false);
    Report->SetBoolField(TEXT("pie_requested"), false);
    Report->SetBoolField(TEXT("pie_play_world_started"), false);
    Report->SetBoolField(TEXT("pie_end_requested"), false);
    Report->SetBoolField(TEXT("queued_play_session_cancelled"), false);
    Report->SetBoolField(TEXT("widget_added_to_player_screen"), false);
    Report->SetBoolField(TEXT("game_viewport_client_available"), false);
    Report->SetNumberField(TEXT("draw_size_x"), DrawSize.X);
    Report->SetNumberField(TEXT("draw_size_y"), DrawSize.Y);
    Report->SetStringField(
        TEXT("reason"),
        TEXT("Quarantined by default because the live PIE player-screen widget probe produced a real Optional.h:445 assert during RenderWidgetPreviewImagesJson. Enable only for manual experiments with -CodexEnableWidgetPIEViewportProbe or CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE=1."));
    Report->SetStringField(TEXT("manual_enablement_commandline_flag"), TEXT("-CodexEnableWidgetPIEViewportProbe"));
    Report->SetStringField(TEXT("manual_enablement_environment_variable"), TEXT("CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE=1"));
    Report->SetStringField(
        TEXT("fallback_coverage"),
        TEXT("Default observation still runs FWidgetRenderer preview renders, live SVirtualWindow controller navigation, raw gamepad D-pad FKeyEvent routing through FSlateApplication, and widget animation-state renders without starting PIE."));

    TSharedRef<FJsonObject> CrashEvidence = MakeShared<FJsonObject>();
    CrashEvidence->SetStringField(TEXT("crash_root"), TEXT("C:/Users/user/Documents/Unreal Projects/Unreal_5_Test_Here/Saved/Crashes/UECC-Windows-5C75298F4415E036B4D316A8F03188A9_0000"));
    CrashEvidence->SetStringField(TEXT("crash_utc"), TEXT("2026-05-25T00:39:34.2187095Z"));
    CrashEvidence->SetStringField(TEXT("error"), TEXT("Assertion failed: IsSet() [File:D:/build/++UE5/Sync/Engine/Source/Runtime/Core/Public/Misc/Optional.h] [Line: 445] It is an error to call GetValue() on an unset TOptional."));
    CrashEvidence->SetStringField(TEXT("script_stack"), TEXT("/Script/CodexAssetAutomation.CodexAssetAutomationBPLibrary.RenderWidgetPreviewImagesJson"));
    CrashEvidence->SetStringField(TEXT("last_log_signal"), TEXT("PIE custom window teardown after adding the Widget Blueprint to a PlayerController player screen"));
    Report->SetObjectField(TEXT("crash_evidence"), CrashEvidence);

    return Report;
}

TSharedRef<FJsonObject> CodexRunWidgetPIEViewportInputCheck(UObject* Asset, const FIntPoint DrawSize)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("status"), TEXT("failed"));
    Report->SetStringField(TEXT("asset_path"), AssetPath);
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("method"), TEXT("pie_game_viewport_gamepad_key_event_navigation"));
    Report->SetStringField(TEXT("input_event_origin"), TEXT("gamepad_dpad_synthesized_fkeyevent"));
    Report->SetStringField(TEXT("input_event_processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent(EKeys::Gamepad_DPad_*))"));
    Report->SetBoolField(TEXT("physical_device_polled"), false);
    Report->SetBoolField(TEXT("custom_pie_window_registered"), false);
    Report->SetBoolField(TEXT("pie_requested"), false);
    Report->SetBoolField(TEXT("pie_play_world_started"), false);
    Report->SetBoolField(TEXT("pie_end_requested"), false);
    Report->SetBoolField(TEXT("queued_play_session_cancelled"), false);
    Report->SetBoolField(TEXT("widget_added_to_player_screen"), false);
    Report->SetBoolField(TEXT("game_viewport_client_available"), false);

    auto Fail = [&Report](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), Reason);
        return Report;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("PIE gameplay viewport input requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!GEditor)
    {
        return Fail(TEXT("GEditor is unavailable; cannot start an isolated PIE session"));
    }
    if (!IsValid(Asset))
    {
        return Fail(TEXT("Widget asset could not be loaded"));
    }
    if (!FSlateApplication::IsInitialized())
    {
        return Fail(TEXT("Slate application is not initialized; PIE viewport input requires an initialized Unreal Editor UI runtime"));
    }
    if (GEditor->IsPlaySessionInProgress() || GEditor->PlayWorld)
    {
        return Fail(TEXT("A play session is already active or queued; refusing to disturb an existing PIE/SIE session"));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* ArchetypeTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!ArchetypeTree || !ArchetypeTree->RootWidget)
    {
        return Fail(TEXT("Widget tree root was unavailable"));
    }
    if (!GeneratedClass || !GeneratedClass->IsChildOf(UUserWidget::StaticClass()))
    {
        return Fail(TEXT("Widget Blueprint generated class was unavailable or is not a UUserWidget class"));
    }

    FSlateApplication& SlateApplication = FSlateApplication::Get();
    const FVector2D WindowSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    TSharedPtr<SWindow> PieWindow =
        SNew(SWindow)
        .Title(FText::FromString(TEXT("Codex PIE Widget Input Probe")))
        .ClientSize(WindowSize)
        .SizingRule(ESizingRule::FixedSize)
        .SupportsMaximize(false)
        .SupportsMinimize(false)
        .AutoCenter(EAutoCenter::PreferredWorkArea);

    bool bWidgetAddedToPlayerScreen = false;
    UUserWidget* Instance = nullptr;
    ON_SCOPE_EXIT
    {
        if (FSlateApplication::IsInitialized())
        {
            SlateApplication.ClearUserFocus(0, EFocusCause::SetDirectly);
            SlateApplication.ClearKeyboardFocus(EFocusCause::SetDirectly);
        }
        if (Instance)
        {
            Instance->RemoveFromParent();
            Instance->RemoveFromRoot();
        }
        if (GEditor && GEditor->PlayWorld)
        {
            GEditor->RequestEndPlayMap();
            Report->SetBoolField(TEXT("pie_end_requested"), true);
            Report->SetStringField(TEXT("pie_end_method"), TEXT("UEditorEngine::RequestEndPlayMap"));
        }
        else if (GEditor && GEditor->IsPlaySessionRequestQueued())
        {
            GEditor->CancelRequestPlaySession();
            Report->SetBoolField(TEXT("queued_play_session_cancelled"), true);
        }
        // RequestEndPlayMap lets the editor tear down the custom PIE SWindow on its own tick.
        // Destroying the window or ending PIE directly from this probe can re-enter Slate/PIE cleanup.
    };

    SlateApplication.AddWindow(PieWindow.ToSharedRef(), true);
    Report->SetBoolField(TEXT("custom_pie_window_registered"), true);

    FRequestPlaySessionParams Params;
    Params.SessionDestination = EPlaySessionDestinationType::InProcess;
    Params.WorldType = EPlaySessionWorldType::PlayInEditor;
    Params.CustomPIEWindow = PieWindow;
    Params.bAllowOnlineSubsystem = false;

    GEditor->RequestPlaySession(Params);
    Report->SetBoolField(TEXT("pie_requested"), true);
    Report->SetStringField(TEXT("play_session_world_type"), TEXT("PlayInEditor"));
    Report->SetStringField(TEXT("play_session_destination"), TEXT("InProcess"));
    Report->SetBoolField(TEXT("online_subsystem_allowed"), false);
    GEditor->StartQueuedPlaySessionRequest();

    if (!CodexWaitForPIEState(true, 0.0f))
    {
        return Fail(TEXT("PIE PlayWorld did not start synchronously after StartQueuedPlaySessionRequest in this live editor process"));
    }

    UWorld* PlayWorld = GEditor->PlayWorld;
    FWorldContext* PIEContext = GEditor->GetPIEWorldContext();
    if (PIEContext && PIEContext->World())
    {
        PlayWorld = PIEContext->World();
    }
    if (!PlayWorld)
    {
        return Fail(TEXT("PIE world context was unavailable after PlayWorld start"));
    }

    Report->SetBoolField(TEXT("pie_play_world_started"), true);
    Report->SetStringField(TEXT("pie_world_name"), PlayWorld->GetName());
    Report->SetStringField(TEXT("pie_world_package"), PlayWorld->GetOutermost() ? PlayWorld->GetOutermost()->GetName() : FString());
    Report->SetBoolField(TEXT("pie_world_is_game_world"), PlayWorld->IsGameWorld());

    APlayerController* PlayerController = PlayWorld->GetFirstPlayerController();
    if (!PlayerController)
    {
        return Fail(TEXT("PIE PlayerController was unavailable immediately after synchronous PIE start; cannot attach Widget Blueprint to the gameplay viewport without unsafe editor-tick reentry"));
    }

    UGameViewportClient* GameViewportClient = PlayWorld->GetGameViewport();
    Report->SetBoolField(TEXT("game_viewport_client_available"), GameViewportClient != nullptr);
    Report->SetStringField(TEXT("game_viewport_client"), GameViewportClient ? GameViewportClient->GetPathName() : FString());
    if (!GameViewportClient)
    {
        return Fail(TEXT("PIE GameViewportClient was unavailable"));
    }

    Instance = CreateWidget<UUserWidget>(PlayerController, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
    if (!Instance)
    {
        return Fail(TEXT("CreateWidget did not instantiate the Widget Blueprint in the PIE player context"));
    }
    Instance->AddToRoot();
    bWidgetAddedToPlayerScreen = Instance->AddToPlayerScreen(100);
    Report->SetBoolField(TEXT("widget_added_to_player_screen"), bWidgetAddedToPlayerScreen);
    if (!bWidgetAddedToPlayerScreen)
    {
        return Fail(TEXT("UUserWidget::AddToPlayerScreen failed; widget was not attached to the PIE gameplay viewport"));
    }

    if (!Instance->WidgetTree || !Instance->WidgetTree->RootWidget)
    {
        return Fail(TEXT("Instantiated PIE Widget Blueprint has no runtime widget tree root"));
    }

    TSharedPtr<SWidget> RootSlateWidget = Instance->GetCachedWidget();
    if (!RootSlateWidget.IsValid())
    {
        RootSlateWidget = Instance->TakeWidget();
    }
    if (!RootSlateWidget.IsValid())
    {
        return Fail(TEXT("PIE Widget Blueprint did not produce a cached Slate root widget"));
    }
    RootSlateWidget->SlatePrepass(1.0f);

    TArray<UWidget*> Widgets;
    Instance->WidgetTree->GetAllWidgets(Widgets);

    FInputModeUIOnly InputMode;
    if (RootSlateWidget->SupportsKeyboardFocus())
    {
        InputMode.SetWidgetToFocus(RootSlateWidget);
        Report->SetBoolField(TEXT("input_mode_focus_widget_set"), true);
    }
    else
    {
        Report->SetBoolField(TEXT("input_mode_focus_widget_set"), false);
        Report->SetStringField(TEXT("input_mode_focus_widget_skip_reason"), TEXT("Root Slate widget does not support keyboard focus; per-transition probes set focus to each source button"));
    }
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerController->SetInputMode(InputMode);
    PlayerController->bShowMouseCursor = true;
    Report->SetStringField(TEXT("player_controller"), PlayerController->GetPathName());
    Report->SetBoolField(TEXT("input_mode_ui_only_set"), true);

    static const EUINavigation DirectionsToAttempt[] = {
        EUINavigation::Left,
        EUINavigation::Right,
        EUINavigation::Up,
        EUINavigation::Down
    };

    int32 FocusableWidgetCount = 0;
    int32 ExplicitDirectionalTransitionCount = 0;
    int32 AttemptedTransitionCount = 0;
    int32 CheckedTransitionCount = 0;
    int32 FailedTransitionCount = 0;
    int32 SkippedTransitionCount = 0;
    TArray<TSharedPtr<FJsonValue>> Attempts;

    for (UWidget* Widget : Widgets)
    {
        UButton* SourceButton = Cast<UButton>(Widget);
        if (!IsValid(SourceButton) || !SourceButton->GetIsFocusable())
        {
            continue;
        }

        ++FocusableWidgetCount;
        const TSharedPtr<SWidget> SourceSlateWidget = SourceButton->GetCachedWidget();
        for (const EUINavigation Direction : DirectionsToAttempt)
        {
            const FWidgetNavigationData* NavigationData = GetWidgetNavigationDataForDirection(SourceButton->Navigation, Direction);
            if (!NavigationData || NavigationData->Rule != EUINavigationRule::Explicit)
            {
                continue;
            }

            ++ExplicitDirectionalTransitionCount;
            ++AttemptedTransitionCount;
            UWidget* TargetWidget = ResolveRuntimeNavigationTarget(Instance->WidgetTree, *NavigationData);
            const TSharedPtr<SWidget> TargetSlateWidget = IsValid(TargetWidget) ? TargetWidget->GetCachedWidget() : TSharedPtr<SWidget>();

            TSharedRef<FJsonObject> Attempt = MakeShared<FJsonObject>();
            Attempt->SetStringField(TEXT("status"), TEXT("failed"));
            Attempt->SetStringField(TEXT("source_widget"), SourceButton->GetName());
            Attempt->SetStringField(TEXT("source_path"), SourceButton->GetPathName());
            Attempt->SetStringField(TEXT("target_widget"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetStringField(TEXT("target_path"), IsValid(TargetWidget) ? TargetWidget->GetPathName() : FString());
            Attempt->SetStringField(TEXT("direction"), EnumToString(Direction));
            Attempt->SetStringField(TEXT("rule"), EnumToString(NavigationData->Rule));
            Attempt->SetStringField(TEXT("widget_to_focus"), NavigationData->WidgetToFocus.ToString());
            Attempt->SetStringField(TEXT("input_event_origin"), TEXT("gamepad_dpad_synthesized_fkeyevent"));
            Attempt->SetStringField(TEXT("processor"), TEXT("FSlateApplication::ProcessKeyDownEvent(FKeyEvent)"));
            Attempt->SetBoolField(TEXT("physical_device_polled"), false);
            Attempt->SetBoolField(TEXT("source_slate_valid"), SourceSlateWidget.IsValid());
            Attempt->SetBoolField(TEXT("target_slate_valid"), TargetSlateWidget.IsValid());

            FWidgetPath SourcePath;
            const bool bSourcePathFound = SourceSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(SourceSlateWidget.ToSharedRef(), SourcePath, EVisibility::All);
            FWidgetPath TargetPath;
            const bool bTargetPathFound = TargetSlateWidget.IsValid()
                && SlateApplication.GeneratePathToWidgetUnchecked(TargetSlateWidget.ToSharedRef(), TargetPath, EVisibility::All);
            Attempt->SetBoolField(TEXT("source_path_found"), bSourcePathFound);
            Attempt->SetBoolField(TEXT("target_path_found"), bTargetPathFound);

            FKey InputEventKey;
            if (!TryGetGamepadNavigationKey(Direction, InputEventKey))
            {
                Attempt->SetStringField(TEXT("status"), TEXT("not_applicable"));
                Attempt->SetStringField(TEXT("reason"), TEXT("No UE gamepad D-pad key maps to this navigation direction"));
                ++SkippedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }
            Attempt->SetStringField(TEXT("input_event_key"), InputEventKey.ToString());

            if (!SourceSlateWidget.IsValid() || !TargetSlateWidget.IsValid() || !bSourcePathFound || !bTargetPathFound)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Source or target Slate widget could not be resolved inside the PIE game viewport layer"));
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const bool bSetUserFocus = SlateApplication.SetUserFocus(0, SourceSlateWidget, EFocusCause::SetDirectly);
            const bool bSetKeyboardFocus = SlateApplication.SetKeyboardFocus(SourceSlateWidget, EFocusCause::SetDirectly);
            const TSharedPtr<SWidget> FocusBefore = SlateApplication.GetUserFocusedWidget(0);
            const bool bSourceFocusReady = FocusBefore == SourceSlateWidget;
            Attempt->SetBoolField(TEXT("set_user_focus_success"), bSetUserFocus);
            Attempt->SetBoolField(TEXT("set_keyboard_focus_success"), bSetKeyboardFocus);
            Attempt->SetStringField(TEXT("focus_before"), WidgetNameForSlateWidget(Widgets, FocusBefore));
            Attempt->SetBoolField(TEXT("focus_before_is_source"), bSourceFocusReady);
            if (!bSourceFocusReady)
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Slate user focus could not be set to the source widget inside the PIE game viewport layer"));
                ++FailedTransitionCount;
                Attempts.Add(ObjectValue(Attempt));
                continue;
            }

            const FKeyEvent KeyDownEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const EUINavigation InputDirection = SlateApplication.GetNavigationDirectionFromKey(KeyDownEvent);
            Attempt->SetStringField(TEXT("input_event_navigation_direction"), EnumToString(InputDirection));
            Attempt->SetBoolField(TEXT("input_event_direction_matches_rule"), InputDirection == Direction);

            const bool bKeyDownHandled = SlateApplication.ProcessKeyDownEvent(KeyDownEvent);
            const TSharedPtr<SWidget> FocusAfter = SlateApplication.GetUserFocusedWidget(0);
            const bool bReachedExpected = FocusAfter == TargetSlateWidget;
            const FKeyEvent KeyUpEvent(InputEventKey, FModifierKeysState(), 0, false, 0, 0);
            const bool bKeyUpHandled = SlateApplication.ProcessKeyUpEvent(KeyUpEvent);
            Attempt->SetBoolField(TEXT("input_event_key_down_handled"), bKeyDownHandled);
            Attempt->SetBoolField(TEXT("input_event_key_up_handled"), bKeyUpHandled);
            Attempt->SetStringField(TEXT("focus_after"), WidgetNameForSlateWidget(Widgets, FocusAfter));
            Attempt->SetStringField(TEXT("expected_focus_after"), IsValid(TargetWidget) ? TargetWidget->GetName() : FString());
            Attempt->SetBoolField(TEXT("focus_reached_expected"), bReachedExpected);

            if (bKeyDownHandled && InputDirection == Direction && bReachedExpected)
            {
                Attempt->SetStringField(TEXT("status"), TEXT("checked"));
                ++CheckedTransitionCount;
            }
            else
            {
                Attempt->SetStringField(TEXT("reason"), TEXT("Gamepad D-pad key event did not move PIE game-viewport focus to the explicit target widget"));
                ++FailedTransitionCount;
            }
            Attempts.Add(ObjectValue(Attempt));
        }
    }

    Report->SetNumberField(TEXT("focusable_widget_count"), FocusableWidgetCount);
    Report->SetNumberField(TEXT("explicit_directional_transition_count"), ExplicitDirectionalTransitionCount);
    Report->SetNumberField(TEXT("attempted_transition_count"), AttemptedTransitionCount);
    Report->SetNumberField(TEXT("checked_transition_count"), CheckedTransitionCount);
    Report->SetNumberField(TEXT("failed_transition_count"), FailedTransitionCount);
    Report->SetNumberField(TEXT("skipped_transition_count"), SkippedTransitionCount);
    Report->SetArrayField(TEXT("attempts"), Attempts);
    Report->SetStringField(
        TEXT("coverage_note"),
        TEXT("Starts an isolated in-process PIE session, attaches the Widget Blueprint to the owning player screen/game viewport, sets UI-only input mode, routes synthesized UE gamepad D-pad FKeyEvent values through live Slate input, and verifies focus reaches the explicit target widget. It does not poll physical controller hardware.")
    );

    if (AttemptedTransitionCount == 0)
    {
        Report->SetStringField(TEXT("status"), TEXT("not_applicable"));
        Report->SetStringField(TEXT("reason"), TEXT("No explicit directional controller-navigation transitions were present on runtime PIE UButton widgets"));
    }
    else if (FailedTransitionCount == 0 && CheckedTransitionCount == AttemptedTransitionCount)
    {
        Report->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), TEXT("One or more synthesized gamepad D-pad key-event transitions failed inside the PIE gameplay viewport"));
    }
    return Report;
}

FString CodexSanitizeObservationFileName(const FString& Value)
{
    FString Safe;
    Safe.Reserve(Value.Len());
    for (const TCHAR Character : Value)
    {
        Safe.AppendChar(FChar::IsAlnum(Character) ? Character : TEXT('_'));
    }
    return Safe.IsEmpty() ? TEXT("asset") : Safe;
}

TSharedRef<FJsonObject> CodexBuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName)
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

bool CodexSaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError)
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

void CodexDrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius)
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

void CodexDrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius = 1)
{
    const int32 Dx = FMath::Abs(B.X - A.X);
    const int32 Sx = A.X < B.X ? 1 : -1;
    const int32 Dy = -FMath::Abs(B.Y - A.Y);
    const int32 Sy = A.Y < B.Y ? 1 : -1;
    int32 Error = Dx + Dy;

    for (;;)
    {
        CodexDrawPoint(Pixels, Width, Height, A.X, A.Y, Color, Radius);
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

void CodexDrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color)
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

void CodexDrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius = 1)
{
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Min.Y), FIntPoint(Max.X, Min.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Min.Y), FIntPoint(Max.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Max.Y), FIntPoint(Min.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Max.Y), FIntPoint(Min.X, Min.Y), Color, Radius);
}

FColor CodexStableObservationColor(const FString& Value)
{
    const uint32 Hash = GetTypeHash(Value);
    return FColor(
        static_cast<uint8>(72 + (Hash & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 8) & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 16) & 0x7Fu)),
        255);
}

bool CodexHasVisibleAlphaPixels(const FImageView& Image)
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

FCodexImageColorStats CodexMeasureImageColorStats(const FImageView& Image)
{
    FCodexImageColorStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    double SumR = 0.0;
    double SumG = 0.0;
    double SumB = 0.0;
    double SumA = 0.0;
    double SumLuma = 0.0;
    double SumLumaSq = 0.0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        SumA += Pixel.A;
        if (Pixel.A <= 8)
        {
            continue;
        }

        ++Stats.VisiblePixelCount;
        SumR += Pixel.R;
        SumG += Pixel.G;
        SumB += Pixel.B;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        SumLuma += Luma;
        SumLumaSq += Luma * Luma;
        Stats.MaxLuma = FMath::Max(Stats.MaxLuma, Luma);
    }

    if (Stats.PixelCount > 0)
    {
        Stats.AverageA = SumA / static_cast<double>(Stats.PixelCount);
        Stats.VisiblePixelFraction = static_cast<double>(Stats.VisiblePixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.VisiblePixelCount > 0)
    {
        const double VisibleCount = static_cast<double>(Stats.VisiblePixelCount);
        Stats.AverageR = SumR / VisibleCount;
        Stats.AverageG = SumG / VisibleCount;
        Stats.AverageB = SumB / VisibleCount;
        const double MeanLuma = SumLuma / VisibleCount;
        const double Variance = FMath::Max(0.0, (SumLumaSq / VisibleCount) - (MeanLuma * MeanLuma));
        Stats.LumaStdDev = FMath::Sqrt(Variance);
    }
    return Stats;
}

void CodexWriteImageColorStats(const TSharedRef<FJsonObject>& Image, const FCodexImageColorStats& Stats)
{
    Image->SetNumberField(TEXT("pixel_count"), static_cast<double>(Stats.PixelCount));
    Image->SetNumberField(TEXT("visible_pixel_count"), static_cast<double>(Stats.VisiblePixelCount));
    Image->SetNumberField(TEXT("visible_pixel_fraction"), Stats.VisiblePixelFraction);
    Image->SetNumberField(TEXT("average_red"), Stats.AverageR);
    Image->SetNumberField(TEXT("average_green"), Stats.AverageG);
    Image->SetNumberField(TEXT("average_blue"), Stats.AverageB);
    Image->SetNumberField(TEXT("average_alpha"), Stats.AverageA);
    Image->SetNumberField(TEXT("max_luma"), Stats.MaxLuma);
    Image->SetNumberField(TEXT("luma_std_dev"), Stats.LumaStdDev);
}

struct FCodexImageBrightStats
{
    int64 PixelCount = 0;
    int64 BrightPixelCount = 0;
    double BrightPixelFraction = 0.0;
};

FCodexImageBrightStats CodexMeasureImageBrightStats(const FImageView& Image, const double LumaThreshold)
{
    FCodexImageBrightStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        if (Pixel.A > 8 && Luma >= LumaThreshold)
        {
            ++Stats.BrightPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.BrightPixelFraction = static_cast<double>(Stats.BrightPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    return Stats;
}

struct FCodexImageMagentaStats
{
    int64 PixelCount = 0;
    int64 BrightCandidatePixelCount = 0;
    int64 MagentaPixelCount = 0;
    double MagentaPixelFraction = 0.0;
    double MagentaBrightPixelFraction = 0.0;
};

FCodexImageMagentaStats CodexMeasureImageMagentaStats(const FImageView& Image, const double MinimumLuma)
{
    FCodexImageMagentaStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        if (Pixel.A <= 8)
        {
            continue;
        }

        const double R = static_cast<double>(Pixel.R);
        const double G = static_cast<double>(Pixel.G);
        const double B = static_cast<double>(Pixel.B);
        const double Luma = (R + G + B) / 3.0;
        if (Luma < MinimumLuma)
        {
            continue;
        }

        ++Stats.BrightCandidatePixelCount;
        const bool bMagentaDominant = R >= 70.0
            && B >= 60.0
            && R >= G * 1.25
            && B >= G * 1.10
            && FMath::Abs(R - B) <= 110.0;
        if (bMagentaDominant)
        {
            ++Stats.MagentaPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.MagentaPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.BrightCandidatePixelCount > 0)
    {
        Stats.MagentaBrightPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.BrightCandidatePixelCount);
    }
    return Stats;
}

void CodexWriteImageMagentaStats(const TSharedRef<FJsonObject>& Image, const FCodexImageMagentaStats& Stats)
{
    Image->SetNumberField(TEXT("magenta_pixel_count"), static_cast<double>(Stats.MagentaPixelCount));
    Image->SetNumberField(TEXT("magenta_pixel_fraction"), Stats.MagentaPixelFraction);
    Image->SetNumberField(TEXT("magenta_bright_candidate_pixel_count"), static_cast<double>(Stats.BrightCandidatePixelCount));
    Image->SetNumberField(TEXT("magenta_bright_pixel_fraction"), Stats.MagentaBrightPixelFraction);
}

struct FCodexImageDeltaStats
{
    int64 ComparedPixelCount = 0;
    int64 ChangedPixelCount = 0;
    double ChangedPixelFraction = 0.0;
    double MeanAbsLumaDelta = 0.0;
    double MaxAbsLumaDelta = 0.0;
};

FCodexImageDeltaStats CodexMeasureImageDeltaStats(const FImageView& PreviousImage, const FImageView& CurrentImage, const double ChangedLumaThreshold)
{
    FCodexImageDeltaStats Stats;
    if (PreviousImage.RawData == nullptr || CurrentImage.RawData == nullptr || PreviousImage.GetNumPixels() <= 0 || CurrentImage.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage PreviousConverted;
    FImage CurrentConverted;
    FImageView PreviousBgra = PreviousImage;
    FImageView CurrentBgra = CurrentImage;
    if (PreviousImage.Format != ERawImageFormat::BGRA8)
    {
        PreviousImage.CopyTo(PreviousConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        PreviousBgra = PreviousConverted;
    }
    if (CurrentImage.Format != ERawImageFormat::BGRA8)
    {
        CurrentImage.CopyTo(CurrentConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        CurrentBgra = CurrentConverted;
    }

    const TArrayView64<const FColor> PreviousPixels = PreviousBgra.AsBGRA8();
    const TArrayView64<const FColor> CurrentPixels = CurrentBgra.AsBGRA8();
    const int64 PixelCount = FMath::Min<int64>(PreviousPixels.Num(), CurrentPixels.Num());
    double SumAbsLumaDelta = 0.0;
    for (int64 Index = 0; Index < PixelCount; ++Index)
    {
        const FColor& A = PreviousPixels[Index];
        const FColor& B = CurrentPixels[Index];
        const double LumaA = (static_cast<double>(A.R) + A.G + A.B) / 3.0;
        const double LumaB = (static_cast<double>(B.R) + B.G + B.B) / 3.0;
        const double AbsDelta = FMath::Abs(LumaB - LumaA);
        SumAbsLumaDelta += AbsDelta;
        Stats.MaxAbsLumaDelta = FMath::Max(Stats.MaxAbsLumaDelta, AbsDelta);
        if (AbsDelta >= ChangedLumaThreshold)
        {
            ++Stats.ChangedPixelCount;
        }
    }

    Stats.ComparedPixelCount = PixelCount;
    if (PixelCount > 0)
    {
        Stats.ChangedPixelFraction = static_cast<double>(Stats.ChangedPixelCount) / static_cast<double>(PixelCount);
        Stats.MeanAbsLumaDelta = SumAbsLumaDelta / static_cast<double>(PixelCount);
    }
    return Stats;
}

FString CodexAudioPlayStateToString(const EAudioComponentPlayState PlayState)
{
    switch (PlayState)
    {
    case EAudioComponentPlayState::Playing:
        return TEXT("Playing");
    case EAudioComponentPlayState::Stopped:
        return TEXT("Stopped");
    case EAudioComponentPlayState::Paused:
        return TEXT("Paused");
    case EAudioComponentPlayState::FadingIn:
        return TEXT("FadingIn");
    case EAudioComponentPlayState::FadingOut:
        return TEXT("FadingOut");
    default:
        return TEXT("Unknown");
    }
}

TSharedRef<FJsonObject> CodexRunSoundWavePlaybackProbe(USoundWave* SoundWave)
{
    TSharedRef<FJsonObject> Probe = MakeShared<FJsonObject>();
    Probe->SetStringField(TEXT("method"), TEXT("UGameplayStatics::CreateSound2D + UAudioComponent::Play/IsPlaying/GetPlayState in live UnrealEditor.exe"));
    Probe->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Probe->SetStringField(TEXT("asset_path"), IsValid(SoundWave) ? SoundWave->GetPathName() : FString());
    Probe->SetBoolField(TEXT("is_running_commandlet"), IsRunningCommandlet());
    Probe->SetBoolField(TEXT("gengine_available"), GEngine != nullptr);
    Probe->SetBoolField(TEXT("engine_uses_sound"), GEngine != nullptr && GEngine->UseSound());
    Probe->SetNumberField(TEXT("probe_wait_seconds"), 0.10);

    auto Fail = [&Probe](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), Reason);
        return Probe;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Audio playback probing requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(SoundWave))
    {
        return Fail(TEXT("SoundWave could not be loaded"));
    }

    Probe->SetBoolField(TEXT("sound_is_playable"), SoundWave->IsPlayable());
    if (!SoundWave->IsPlayable())
    {
        return Fail(TEXT("USoundWave::IsPlayable returned false"));
    }
    if (GEngine == nullptr || !GEngine->UseSound())
    {
        return Fail(TEXT("Unreal sound is disabled in this editor process; rerun live observation with --enable-audio-playback so the host does not pass -NoSound"));
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    Probe->SetBoolField(TEXT("editor_world_available"), EditorWorld != nullptr);
    if (EditorWorld == nullptr)
    {
        return Fail(TEXT("Editor world was unavailable for live audio playback probing"));
    }

    const bool bOriginalAllowAudioPlayback = EditorWorld->bAllowAudioPlayback;
    bool bForcedAudioPlayback = false;
    Probe->SetBoolField(TEXT("world_allowed_audio_playback_before_probe"), bOriginalAllowAudioPlayback);
    if (!EditorWorld->bAllowAudioPlayback)
    {
        EditorWorld->bAllowAudioPlayback = true;
        bForcedAudioPlayback = true;
    }
    Probe->SetBoolField(TEXT("world_audio_forced_enabled"), bForcedAudioPlayback);
    ON_SCOPE_EXIT
    {
        if (EditorWorld)
        {
            EditorWorld->bAllowAudioPlayback = bOriginalAllowAudioPlayback;
        }
    };

    UAudioComponent* AudioComponent = UGameplayStatics::CreateSound2D(EditorWorld, SoundWave, 0.25f, 1.0f, 0.0f, nullptr, false, false);
    Probe->SetBoolField(TEXT("audio_component_created"), AudioComponent != nullptr);
    if (AudioComponent == nullptr)
    {
        return Fail(TEXT("UGameplayStatics::CreateSound2D returned null"));
    }

    ON_SCOPE_EXIT
    {
        if (AudioComponent)
        {
            AudioComponent->Stop();
            AudioComponent->DestroyComponent();
        }
    };

    Probe->SetStringField(TEXT("initial_play_state"), CodexAudioPlayStateToString(AudioComponent->GetPlayState()));
    Probe->SetBoolField(TEXT("initial_is_playing"), AudioComponent->IsPlaying());

    AudioComponent->Play(0.0f);
    const bool bImmediateIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterPlay = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("play_called"), true);
    Probe->SetBoolField(TEXT("immediate_is_playing"), bImmediateIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_play"), CodexAudioPlayStateToString(StateAfterPlay));

    FPlatformProcess::Sleep(0.10);
    const bool bPostWaitIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterWait = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("post_wait_is_playing"), bPostWaitIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_wait"), CodexAudioPlayStateToString(StateAfterWait));

    AudioComponent->Stop();
    const bool bStoppedAfterStop = !AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterStop = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("stop_called"), true);
    Probe->SetBoolField(TEXT("stopped_after_stop"), bStoppedAfterStop);
    Probe->SetStringField(TEXT("play_state_after_stop"), CodexAudioPlayStateToString(StateAfterStop));

    if ((bImmediateIsPlaying || bPostWaitIsPlaying) && bStoppedAfterStop)
    {
        Probe->SetStringField(TEXT("status"), TEXT("checked"));
        Probe->SetStringField(TEXT("coverage_note"), TEXT("This proves live editor runtime playback state transitions for the imported SoundWave through UAudioComponent. It does not capture audible output or judge subjective mix quality."));
    }
    else
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), TEXT("UAudioComponent did not report a playing state after Play followed by a stopped state after Stop"));
    }
    return Probe;
}

TSharedRef<FJsonObject> CodexRenderSoundLivePlaybackProbeImage(
    USoundWave* SoundWave,
    const FString& OutputDir,
    TSharedPtr<FJsonObject>& OutPlaybackProbe)
{
    const FString AssetPathText = IsValid(SoundWave) ? SoundWave->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("sound_live_playback_probe"), AssetPathText, TEXT("live_editor_audio_component"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("UAudioComponent playback probe + imported PCM waveform raster"));

    OutPlaybackProbe = CodexRunSoundWavePlaybackProbe(SoundWave);
    Image->SetObjectField(TEXT("playback_probe"), OutPlaybackProbe.ToSharedRef());

    FString ProbeStatus;
    if (!OutPlaybackProbe->TryGetStringField(TEXT("status"), ProbeStatus) || ProbeStatus != TEXT("checked"))
    {
        FString Reason;
        OutPlaybackProbe->TryGetStringField(TEXT("reason"), Reason);
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Reason.IsEmpty() ? TEXT("Live audio playback probe did not pass") : Reason);
        return Image;
    }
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
        Image->SetStringField(TEXT("reason"), TEXT("USoundWave.GetImportedSoundWaveData did not expose imported PCM data for the playback probe raster"));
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
    constexpr int32 HeaderHeight = 30;
    const int32 DrawnChannelCount = FMath::Clamp(static_cast<int32>(NumChannels), 1, 8);
    const int32 LaneHeight = 86;
    const int32 Height = HeaderHeight + DrawnChannelCount * LaneHeight;
    constexpr int32 MarginX = 20;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 243, 255);
    }

    CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(0, 0), FIntPoint(Width - 1, HeaderHeight - 1), FColor(42, 135, 83, 255));
    const FColor CenterColor(186, 188, 183, 255);
    const FColor WaveColor(32, 88, 146, 255);
    const FColor PeakColor(30, 130, 80, 255);
    for (int32 ChannelIndex = 0; ChannelIndex < DrawnChannelCount; ++ChannelIndex)
    {
        const int32 LaneTop = HeaderHeight + ChannelIndex * LaneHeight;
        const int32 CenterY = LaneTop + LaneHeight / 2;
        const int32 AmplitudePixels = FMath::Max(1, LaneHeight / 2 - 10);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, CenterY), FIntPoint(Width - MarginX - 1, CenterY), CenterColor, 1);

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
            CodexDrawLine(Pixels, Width, Height, FIntPoint(X, Y0), FIntPoint(X, Y1), WaveColor, 1);
        }
        const int32 PeakY = CenterY - FMath::RoundToInt((static_cast<double>(PeakAbsSample) / 32768.0) * AmplitudePixels);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, PeakY), FIntPoint(Width - MarginX - 1, PeakY), PeakColor, 1);
    }

    FString PackageName = SoundWave->GetOutermost() ? SoundWave->GetOutermost()->GetName() : SoundWave->GetPathName();
    int32 ObjectDelimiterIndex = INDEX_NONE;
    if (PackageName.FindChar(TEXT('.'), ObjectDelimiterIndex))
    {
        PackageName = PackageName.Left(ObjectDelimiterIndex);
    }
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_live_audio_playback_probe")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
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
    Image->SetStringField(TEXT("source"), TEXT("Live UAudioComponent playback state plus USoundWave.GetImportedSoundWaveData imported PCM"));
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

bool CodexIsBlankPreviewImage(const FImageView& Image)
{
    const FCodexImageColorStats Stats = CodexMeasureImageColorStats(Image);
    return Stats.VisiblePixelCount < 16;
}

bool CodexRenderThumbnailImage(UObject* Asset, const uint32 ThumbnailSize, FImage& OutImage, FString& OutError)
{
    if (!IsValid(Asset))
    {
        OutError = TEXT("Asset could not be loaded");
        return false;
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor thumbnail rendering is not available in this runtime");
        return false;
    }
    UThumbnailManager* ThumbnailManager = UThumbnailManager::TryGet();
    if (ThumbnailManager == nullptr)
    {
        OutError = TEXT("UE thumbnail manager is not initialized in this runtime");
        return false;
    }
    FThumbnailRenderingInfo* RenderInfo = ThumbnailManager->GetRenderingInfo(Asset);
    if (RenderInfo == nullptr || RenderInfo->Renderer == nullptr)
    {
        OutError = FString::Printf(TEXT("UE thumbnail renderer is not registered for asset class %s"), *GetNameSafe(Asset->GetClass()));
        return false;
    }
    if (!RenderInfo->Renderer->CanVisualizeAsset(Asset))
    {
        OutError = FString::Printf(TEXT("UE thumbnail renderer cannot visualize asset class %s in its current state"), *GetNameSafe(Asset->GetClass()));
        return false;
    }

    FObjectThumbnail Thumbnail;
    ThumbnailTools::RenderThumbnail(
        Asset,
        ThumbnailSize,
        ThumbnailSize,
        ThumbnailTools::EThumbnailTextureFlushMode::AlwaysFlush,
        nullptr,
        &Thumbnail);

    FImageView ThumbnailImage = Thumbnail.GetImage();
    if (Thumbnail.IsEmpty() || ThumbnailImage.GetNumPixels() <= 0 || ThumbnailImage.RawData == nullptr)
    {
        OutError = TEXT("UE thumbnail renderer did not return image data for this asset class");
        return false;
    }

    ThumbnailImage.CopyTo(OutImage, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    if (CodexIsBlankPreviewImage(OutImage))
    {
        OutError = TEXT("UE thumbnail renderer returned no visible pixels");
        return false;
    }
    return true;
}

UMaterialInterface* CodexBuildMaterialThumbnailRenderTarget(UMaterialInterface* Material, UMaterialInstanceConstant*& OutProxy)
{
    OutProxy = nullptr;
    if (!IsValid(Material))
    {
        return nullptr;
    }

    UMaterial* RawMaterial = Cast<UMaterial>(Material);
    if (RawMaterial == nullptr)
    {
        return Material;
    }

    OutProxy = NewObject<UMaterialInstanceConstant>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(OutProxy))
    {
        return Material;
    }
    OutProxy->SetParentEditorOnly(RawMaterial);
    return OutProxy;
}

FString CodexDescribeThumbnailPrimitive(const EThumbnailPrimType PrimitiveType)
{
    switch (PrimitiveType)
    {
    case TPT_None:
        return TEXT("custom_or_plane");
    case TPT_Cube:
        return TEXT("cube");
    case TPT_Sphere:
        return TEXT("sphere");
    case TPT_Cylinder:
        return TEXT("cylinder");
    case TPT_Plane:
        return TEXT("plane");
    default:
        return TEXT("unknown");
    }
}

FString CodexDescribeMaterialPreviewPrimitive(UMaterialInterface* Material)
{
    if (!IsValid(Material))
    {
        return TEXT("unknown");
    }

    UMaterial* BaseMaterial = Material->GetBaseMaterial();
    const bool bForcePlanePreview = BaseMaterial ? BaseMaterial->ShouldForcePlanePreview() : Material->ShouldForcePlanePreview();
    if (bForcePlanePreview)
    {
        return TEXT("plane_forced_by_material");
    }

    const USceneThumbnailInfoWithPrimitive* ThumbnailInfo = Cast<USceneThumbnailInfoWithPrimitive>(Material->ThumbnailInfo);
    if (!ThumbnailInfo)
    {
        ThumbnailInfo = USceneThumbnailInfoWithPrimitive::StaticClass()->GetDefaultObject<USceneThumbnailInfoWithPrimitive>();
    }
    return CodexDescribeThumbnailPrimitive(ThumbnailInfo ? ThumbnailInfo->PrimitiveType.GetValue() : TPT_Sphere);
}

bool CodexRenderMaterialPreviewSceneImage(UMaterialInterface* Material, const uint32 ImageSize, FImage& OutImage, FString& OutError)
{
    if (!IsValid(Material))
    {
        OutError = TEXT("Material asset could not be loaded");
        return false;
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor preview-scene rendering is not available in this runtime");
        return false;
    }
    if (!GIsRHIInitialized)
    {
        OutError = TEXT("RHI is not initialized for material preview-scene rendering");
        return false;
    }

    UTextureRenderTarget2D* RenderTargetTexture = GEditor->GetScratchRenderTarget(ImageSize);
    if (!RenderTargetTexture)
    {
        OutError = TEXT("UE editor scratch render target was unavailable");
        return false;
    }

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        OutError = TEXT("UE editor scratch render target resource was unavailable");
        return false;
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    UMaterialInstanceConstant* PreviewProxy = nullptr;
    UMaterialInterface* RenderMaterial = CodexBuildMaterialThumbnailRenderTarget(Material, PreviewProxy);
    if (!IsValid(RenderMaterial))
    {
        OutError = TEXT("Preview material proxy could not be prepared");
        return false;
    }

    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::GetTimeSinceAppStart(), GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor(0.018f, 0.018f, 0.018f, 1.0f));

    FMaterialThumbnailScene PreviewScene;
    PreviewScene.SetMaterialInterface(RenderMaterial);
    FSceneViewFamilyContext ViewFamily(
        FSceneViewFamily::ConstructionValues(RenderTargetResource, PreviewScene.GetScene(), FEngineShowFlags(ESFIM_Game))
        .SetTime(FGameTime::GetTimeSinceAppStart())
        .SetAdditionalViewFamily(false));

    ViewFamily.EngineShowFlags.DisableAdvancedFeatures();
    ViewFamily.EngineShowFlags.SetSeparateTranslucency(PreviewScene.ShouldSetSeparateTranslucency(RenderMaterial));
    ViewFamily.EngineShowFlags.MotionBlur = 0;
    ViewFamily.EngineShowFlags.AntiAliasing = 0;
    ViewFamily.EngineShowFlags.ScreenPercentage = false;
    ViewFamily.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(ViewFamily, 1.0f));

    FSceneView* View = PreviewScene.CreateView(&ViewFamily, 0, 0, ImageSize, ImageSize);
    if (!View)
    {
        PreviewScene.SetMaterialInterface(nullptr);
        OutError = TEXT("UE material preview scene failed to create a scene view");
        return false;
    }

    GetRendererModule().BeginRenderingViewFamily(&Canvas, &ViewFamily);
    PreviewScene.SetMaterialInterface(nullptr);
    Canvas.Flush_GameThread();

    ENQUEUE_RENDER_COMMAND(CodexMaterialPreviewSceneCopy)(
        [RenderTargetResource](FRHICommandListImmediate& RHICmdList)
        {
            TransitionAndCopyTexture(RHICmdList, RenderTargetResource->GetRenderTargetTexture(), RenderTargetResource->TextureRHI, {});
        });
    FlushRenderingCommands();

    TArray<FColor> Pixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(ImageSize), static_cast<int32>(ImageSize));
    if (!RenderTargetResource->ReadPixels(Pixels, FReadSurfaceDataFlags(), ReadRect))
    {
        OutError = TEXT("UE material preview scene did not return readable pixels");
        return false;
    }
    if (Pixels.Num() != static_cast<int32>(ImageSize * ImageSize))
    {
        OutError = FString::Printf(TEXT("UE material preview scene returned %d pixels for %ux%u output"), Pixels.Num(), ImageSize, ImageSize);
        return false;
    }

    OutImage = FImage(static_cast<int32>(ImageSize), static_cast<int32>(ImageSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = OutImage.AsBGRA8();
    for (int32 Index = 0; Index < Pixels.Num(); ++Index)
    {
        OutputPixels[Index] = Pixels[Index];
    }

    if (CodexIsBlankPreviewImage(OutImage))
    {
        OutError = TEXT("UE material preview scene returned no visible pixels");
        return false;
    }
    return true;
}

TSharedRef<FJsonObject> CodexRenderMaterialPreviewScene(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_preview_scene_render"), AssetPathText, TEXT("lit_preview_scene"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FMaterialThumbnailScene + FSceneViewFamily"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material preview scene with the observed material applied to the thumbnail primitive"));
    Image->SetBoolField(TEXT("is_interactive_material_editor_viewport"), false);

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

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderMaterialPreviewSceneImage(MaterialInterface, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = MaterialInterface->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInterface->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_preview_scene")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Raster.SizeX);
    Image->SetNumberField(TEXT("height"), Raster.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("preview_primitive"), CodexDescribeMaterialPreviewPrimitive(MaterialInterface));
    Image->SetStringField(TEXT("preview_material"), MaterialInterface->GetPathName());
    if (const UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
    {
        Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    }
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

USkeletalMesh* CodexResolveAnimationThumbnailMesh(UAnimSequence* Sequence, FString& OutResolution)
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

    if (USkeletalMesh* AssetPreviewMesh = Skeleton->GetAssetPreviewMesh(Sequence))
    {
        OutResolution = TEXT("USkeleton.GetAssetPreviewMesh");
        return AssetPreviewMesh;
    }

    if (USkeletalMesh* CompatibleMesh = Skeleton->FindCompatibleMesh())
    {
        OutResolution = TEXT("USkeleton.FindCompatibleMesh");
        return CompatibleMesh;
    }

    OutResolution = TEXT("no thumbnail-compatible skeletal mesh found through USkeleton.GetAssetPreviewMesh or USkeleton.FindCompatibleMesh");
    return nullptr;
}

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

bool CodexRenderAnimationPreviewSceneImage(
    UAnimSequence* Sequence,
    USkeletalMesh* SkeletalMesh,
    const double TimeSeconds,
    const uint32 ImageSize,
    FImage& OutImage,
    FString& OutError)
{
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
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        OutError = TEXT("UE editor preview-scene rendering is not available in this runtime");
        return false;
    }
    if (!GIsRHIInitialized)
    {
        OutError = TEXT("RHI is not initialized for animation preview-scene rendering");
        return false;
    }

    UTextureRenderTarget2D* RenderTargetTexture = GEditor->GetScratchRenderTarget(ImageSize);
    if (!RenderTargetTexture)
    {
        OutError = TEXT("UE editor scratch render target was unavailable");
        return false;
    }

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        OutError = TEXT("UE editor scratch render target resource was unavailable");
        return false;
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    FCodexAnimationPlaybackPreviewScene PreviewScene;
    if (!PreviewScene.SetAnimationAtTime(Sequence, SkeletalMesh, TimeSeconds, OutError))
    {
        return false;
    }
    PreviewScene.UpdateCaptureContents();

    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::GetTimeSinceAppStart(), GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor(0.018f, 0.018f, 0.018f, 1.0f));

    FSceneViewFamilyContext ViewFamily(
        FSceneViewFamily::ConstructionValues(RenderTargetResource, PreviewScene.GetScene(), FEngineShowFlags(ESFIM_Game))
        .SetTime(FGameTime::GetTimeSinceAppStart())
        .SetAdditionalViewFamily(false));

    ViewFamily.EngineShowFlags.DisableAdvancedFeatures();
    ViewFamily.EngineShowFlags.MotionBlur = 0;
    ViewFamily.EngineShowFlags.AntiAliasing = 0;
    ViewFamily.EngineShowFlags.ScreenPercentage = false;
    ViewFamily.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(ViewFamily, 1.0f));

    FSceneView* View = PreviewScene.CreateView(&ViewFamily, 0, 0, ImageSize, ImageSize);
    if (!View)
    {
        OutError = TEXT("UE animation preview scene failed to create a scene view");
        return false;
    }

    GetRendererModule().BeginRenderingViewFamily(&Canvas, &ViewFamily);
    Canvas.Flush_GameThread();

    ENQUEUE_RENDER_COMMAND(CodexAnimationPreviewSceneCopy)(
        [RenderTargetResource](FRHICommandListImmediate& RHICmdList)
        {
            TransitionAndCopyTexture(RHICmdList, RenderTargetResource->GetRenderTargetTexture(), RenderTargetResource->TextureRHI, {});
        });
    FlushRenderingCommands();

    TArray<FColor> Pixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(ImageSize), static_cast<int32>(ImageSize));
    if (!RenderTargetResource->ReadPixels(Pixels, FReadSurfaceDataFlags(), ReadRect))
    {
        OutError = TEXT("UE animation preview scene did not return readable pixels");
        return false;
    }
    if (Pixels.Num() != static_cast<int32>(ImageSize * ImageSize))
    {
        OutError = FString::Printf(TEXT("UE animation preview scene returned %d pixels for %ux%u output"), Pixels.Num(), ImageSize, ImageSize);
        return false;
    }

    OutImage = FImage(static_cast<int32>(ImageSize), static_cast<int32>(ImageSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = OutImage.AsBGRA8();
    for (int32 Index = 0; Index < Pixels.Num(); ++Index)
    {
        OutputPixels[Index] = Pixels[Index];
    }

    const FCodexImageColorStats Stats = CodexMeasureImageColorStats(OutImage);
    if (Stats.VisiblePixelCount < 16 || Stats.LumaStdDev < 1.0 || Stats.MaxLuma < 10.0)
    {
        OutError = TEXT("UE animation preview scene returned no useful visible detail");
        return false;
    }
    return true;
}

TSharedRef<FJsonObject> CodexRenderAnimationPreviewSceneFrame(
    UAnimSequence* Sequence,
    const FString& OutputDir,
    const int32 SampleIndex,
    const double TimeSeconds,
    const FString& SampleName)
{
    const FString AssetPathText = IsValid(Sequence) ? Sequence->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("animation_lit_preview_scene_frame"), AssetPathText, SampleName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FThumbnailPreviewScene + USkeletalMeshComponent single-node animation playback + FSceneViewFamily"));
    Image->SetStringField(TEXT("source"), TEXT("Live editor preview scene with a real USkeletalMeshComponent posed by UAnimSequence single-node playback at an explicit sample time"));
    Image->SetBoolField(TEXT("is_interactive_animation_editor_viewport"), false);
    Image->SetBoolField(TEXT("uses_lit_editor_renderer"), true);
    Image->SetStringField(TEXT("sample_policy"), TEXT("start/mid/end explicit animation times"));
    Image->SetNumberField(TEXT("sample_index"), SampleIndex);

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

    const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
    const double ClampedTime = FMath::Clamp(TimeSeconds, 0.0, PlayLength);
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("time_seconds"), ClampedTime);
    Image->SetNumberField(TEXT("sampled_key_count"), Sequence->GetNumberOfSampledKeys());
    if (USkeleton* Skeleton = Sequence->GetSkeleton())
    {
        Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
        Image->SetNumberField(TEXT("skeleton_bone_count"), Skeleton->GetReferenceSkeleton().GetNum());
    }

    FString MeshResolution;
    USkeletalMesh* PreviewMesh = CodexResolveAnimationThumbnailMesh(Sequence, MeshResolution);
    Image->SetStringField(TEXT("preview_mesh_resolution"), MeshResolution);
    if (IsValid(PreviewMesh))
    {
        Image->SetStringField(TEXT("preview_skeletal_mesh"), PreviewMesh->GetPathName());
        Image->SetNumberField(TEXT("preview_mesh_material_slot_count"), PreviewMesh->GetMaterials().Num());
    }

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderAnimationPreviewSceneImage(Sequence, PreviewMesh, ClampedTime, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = Sequence->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Sequence->GetPathName();
    const FString SafeTime = FString::Printf(TEXT("%0.3f"), ClampedTime).Replace(TEXT("."), TEXT("_"));
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_animation_preview_scene_") + SampleName + TEXT("_") + SafeTime) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Raster.SizeX);
    Image->SetNumberField(TEXT("height"), Raster.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderAnimationEditorThumbnail(UAnimSequence* Sequence, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(Sequence) ? Sequence->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("animation_editor_thumbnail_render"), AssetPathText, TEXT("ue_thumbnail_mid_pose"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail + UAnimSequenceThumbnailRenderer + FAnimationSequenceThumbnailScene"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor animation thumbnail renderer using a real preview skeletal mesh component posed at the animation midpoint"));
    Image->SetBoolField(TEXT("is_interactive_animation_editor_viewport"), false);
    Image->SetStringField(TEXT("sample_policy"), TEXT("UE animation thumbnail renderer poses UAnimSequenceBase at PlayLength / 2"));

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

    const float PlayLength = Sequence->GetPlayLength();
    Image->SetNumberField(TEXT("play_length_seconds"), PlayLength);
    Image->SetNumberField(TEXT("sample_time_seconds"), PlayLength * 0.5f);
    Image->SetNumberField(TEXT("sampled_key_count"), Sequence->GetNumberOfSampledKeys());
    if (USkeleton* Skeleton = Sequence->GetSkeleton())
    {
        Image->SetStringField(TEXT("skeleton"), Skeleton->GetPathName());
        Image->SetNumberField(TEXT("skeleton_bone_count"), Skeleton->GetReferenceSkeleton().GetNum());
    }

    FString MeshResolution;
    USkeletalMesh* ThumbnailMesh = CodexResolveAnimationThumbnailMesh(Sequence, MeshResolution);
    Image->SetStringField(TEXT("thumbnail_mesh_resolution"), MeshResolution);
    if (IsValid(ThumbnailMesh))
    {
        Image->SetStringField(TEXT("thumbnail_skeletal_mesh"), ThumbnailMesh->GetPathName());
        Image->SetNumberField(TEXT("thumbnail_mesh_material_slot_count"), ThumbnailMesh->GetMaterials().Num());
    }

    constexpr uint32 PreviewSize = 768;
    FImage Raster;
    FString RenderError;
    if (!CodexRenderThumbnailImage(Sequence, PreviewSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        return Image;
    }

    const UPackage* Package = Sequence->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Sequence->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_animation_editor_thumbnail")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Raster.SizeX);
    Image->SetNumberField(TEXT("height"), Raster.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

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

FColor CodexMaterialExpressionClassColor(const UMaterialExpression* Expression)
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
    return CodexStableObservationColor(ClassName);
}

const FExpressionInput* CodexTryGetExpressionInputProperty(const FStructProperty* StructProperty, const void* Container)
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

void CodexAppendExpressionInputEdges(
    const void* Container,
    const UStruct* Struct,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    const int32 OwnerIndex,
    TArray<FCodexMaterialObservationEdge>& OutEdges)
{
    if (Container == nullptr || Struct == nullptr || OwnerIndex == INDEX_NONE)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(Struct, EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = CodexTryGetExpressionInputProperty(StructProperty, Container);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FCodexMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = OwnerIndex;
        OutEdges.Add(Edge);
    }
}

void CodexAppendMaterialRootInputEdges(
    const UMaterialEditorOnlyData* EditorOnlyData,
    const TMap<const UMaterialExpression*, int32>& NodeIndices,
    TArray<FCodexMaterialObservationEdge>& OutEdges)
{
    if (!EditorOnlyData)
    {
        return;
    }

    for (TFieldIterator<FProperty> PropertyIt(EditorOnlyData->GetClass(), EFieldIteratorFlags::IncludeSuper); PropertyIt; ++PropertyIt)
    {
        const FStructProperty* StructProperty = CastField<FStructProperty>(*PropertyIt);
        const FExpressionInput* Input = CodexTryGetExpressionInputProperty(StructProperty, EditorOnlyData);
        if (!Input || !Input->Expression)
        {
            continue;
        }

        const int32* SourceIndex = NodeIndices.Find(Input->Expression);
        if (SourceIndex == nullptr)
        {
            continue;
        }

        FCodexMaterialObservationEdge Edge;
        Edge.FromIndex = *SourceIndex;
        Edge.ToIndex = INDEX_NONE;
        Edge.RootInputName = PropertyIt->GetName();
        OutEdges.Add(Edge);
    }
}

TSharedRef<FJsonObject> CodexRenderMaterialPreviewThumbnail(
    UMaterialInterface* ObservedMaterial,
    UMaterialInterface* PreviewMaterial,
    const FString& OutputDir,
    const FString& ViewName,
    const FString& FileSuffix)
{
    const FString AssetPathText = IsValid(ObservedMaterial) ? ObservedMaterial->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_preview_thumbnail"), AssetPathText, ViewName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material thumbnail renderer"));

    if (!IsValid(ObservedMaterial) || !IsValid(PreviewMaterial))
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

    constexpr uint32 ThumbnailSize = 512;
    FImage Raster;
    FString RenderError;
    UMaterialInstanceConstant* PreviewProxy = nullptr;
    UMaterialInterface* ThumbnailRenderMaterial = CodexBuildMaterialThumbnailRenderTarget(PreviewMaterial, PreviewProxy);
    if (!CodexRenderThumbnailImage(ThumbnailRenderMaterial, ThumbnailSize, Raster, RenderError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), RenderError);
        Image->SetStringField(TEXT("preview_material"), PreviewMaterial->GetPathName());
        return Image;
    }

    const UPackage* Package = ObservedMaterial->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : ObservedMaterial->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + FileSuffix) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Raster.SizeX);
    Image->SetNumberField(TEXT("height"), Raster.SizeY);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("preview_material"), PreviewMaterial->GetPathName());
    Image->SetStringField(TEXT("thumbnail_render_asset_class"), GetNameSafe(ThumbnailRenderMaterial ? ThumbnailRenderMaterial->GetClass() : nullptr));
    if (PreviewProxy)
    {
        Image->SetStringField(TEXT("thumbnail_render_proxy"), TEXT("transient_material_instance_constant"));
    }
    if (const UMaterial* BaseMaterial = PreviewMaterial->GetMaterial())
    {
        Image->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
    }
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Raster));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParentPreviewComparison(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_instance_parent_preview_comparison"), AssetPathText, TEXT("parent_vs_instance_thumbnail"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail"));
    Image->SetStringField(TEXT("source"), TEXT("UE editor material thumbnail renderer side-by-side parent/instance comparison"));

    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    if (!MaterialInstance)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset is not a UMaterialInstance"));
        return Image;
    }
    UMaterialInterface* ParentMaterial = MaterialInstance->Parent;
    if (!IsValid(ParentMaterial))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material instance parent could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    constexpr uint32 ThumbnailSize = 512;
    FImage ParentImage;
    FImage InstanceImage;
    FString ParentError;
    FString InstanceError;
    UMaterialInstanceConstant* ParentPreviewProxy = nullptr;
    UMaterialInterface* ParentThumbnailRenderMaterial = CodexBuildMaterialThumbnailRenderTarget(ParentMaterial, ParentPreviewProxy);
    if (!CodexRenderThumbnailImage(ParentThumbnailRenderMaterial, ThumbnailSize, ParentImage, ParentError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("Parent thumbnail failed: %s"), *ParentError));
        Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
        return Image;
    }
    if (!CodexRenderThumbnailImage(const_cast<UMaterialInstance*>(MaterialInstance), ThumbnailSize, InstanceImage, InstanceError))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), FString::Printf(TEXT("Instance thumbnail failed: %s"), *InstanceError));
        Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
        return Image;
    }

    constexpr int32 CompositeWidth = static_cast<int32>(ThumbnailSize) * 3;
    constexpr int32 CompositeHeight = static_cast<int32>(ThumbnailSize);
    FImage Composite(CompositeWidth, CompositeHeight, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> CompositePixels = Composite.AsBGRA8();
    TArrayView64<FColor> ParentPixels = ParentImage.AsBGRA8();
    TArrayView64<FColor> InstancePixels = InstanceImage.AsBGRA8();

    double SumAbsDelta = 0.0;
    int32 MaxAbsDelta = 0;
    int64 ComparedPixelCount = 0;
    for (int32 Y = 0; Y < static_cast<int32>(ThumbnailSize); ++Y)
    {
        for (int32 X = 0; X < static_cast<int32>(ThumbnailSize); ++X)
        {
            const int64 SourceIndex = static_cast<int64>(Y) * ThumbnailSize + X;
            const FColor ParentPixel = ParentPixels[SourceIndex];
            const FColor InstancePixel = InstancePixels[SourceIndex];
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + X] = ParentPixel;
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + static_cast<int32>(ThumbnailSize) + X] = InstancePixel;

            const int32 DR = FMath::Abs(static_cast<int32>(InstancePixel.R) - static_cast<int32>(ParentPixel.R));
            const int32 DG = FMath::Abs(static_cast<int32>(InstancePixel.G) - static_cast<int32>(ParentPixel.G));
            const int32 DB = FMath::Abs(static_cast<int32>(InstancePixel.B) - static_cast<int32>(ParentPixel.B));
            const int32 PixelDelta = (DR + DG + DB) / 3;
            SumAbsDelta += static_cast<double>(PixelDelta);
            MaxAbsDelta = FMath::Max(MaxAbsDelta, PixelDelta);
            ++ComparedPixelCount;
            CompositePixels[static_cast<int64>(Y) * CompositeWidth + static_cast<int32>(ThumbnailSize) * 2 + X] = FColor(
                static_cast<uint8>(DR),
                static_cast<uint8>(DG),
                static_cast<uint8>(DB),
                255);
        }
    }

    const UPackage* Package = MaterialInstance->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInstance->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_parent_instance_preview_comparison")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Composite, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), CompositeWidth);
    Image->SetNumberField(TEXT("height"), CompositeHeight);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("parent"), ParentMaterial->GetPathName());
    Image->SetStringField(TEXT("instance"), MaterialInstance->GetPathName());
    Image->SetNumberField(TEXT("compared_pixel_count"), static_cast<double>(ComparedPixelCount));
    Image->SetNumberField(TEXT("mean_absolute_rgb_delta"), ComparedPixelCount > 0 ? SumAbsDelta / static_cast<double>(ComparedPixelCount) : 0.0);
    Image->SetNumberField(TEXT("max_absolute_rgb_delta"), MaxAbsDelta);
    Image->SetStringField(TEXT("layout"), TEXT("left=parent, middle=instance, right=absolute_rgb_delta"));
    Image->SetStringField(TEXT("parent_thumbnail_render_asset_class"), GetNameSafe(ParentThumbnailRenderMaterial ? ParentThumbnailRenderMaterial->GetClass() : nullptr));
    if (ParentPreviewProxy)
    {
        Image->SetStringField(TEXT("parent_thumbnail_render_proxy"), TEXT("transient_material_instance_constant"));
    }
    TSharedRef<FJsonObject> ParentStats = MakeShared<FJsonObject>();
    CodexWriteImageColorStats(ParentStats, CodexMeasureImageColorStats(ParentImage));
    Image->SetObjectField(TEXT("parent_thumbnail_stats"), ParentStats);
    TSharedRef<FJsonObject> InstanceStats = MakeShared<FJsonObject>();
    CodexWriteImageColorStats(InstanceStats, CodexMeasureImageColorStats(InstanceImage));
    Image->SetObjectField(TEXT("instance_thumbnail_stats"), InstanceStats);
    CodexWriteImageColorStats(Image, CodexMeasureImageColorStats(Composite));
    return Image;
}

TSharedRef<FJsonObject> CodexRenderMaterialGraphSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_graph_summary"), AssetPathText, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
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

    TArray<FCodexMaterialObservationNode> Nodes;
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

        FCodexMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = CodexMaterialExpressionClassColor(Expression);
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
    for (FCodexMaterialObservationNode& Node : Nodes)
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

    TArray<FCodexMaterialObservationEdge> Edges;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        CodexAppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }
    CodexAppendMaterialRootInputEdges(BaseMaterial->GetEditorOnlyData(), NodeIndices, Edges);

    TMap<FString, int32> RootInputRows;
    for (const FCodexMaterialObservationEdge& Edge : Edges)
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
    for (const FCodexMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex))
        {
            continue;
        }
        const FIntPoint From = Nodes[Edge.FromIndex].Pixel;
        if (Nodes.IsValidIndex(Edge.ToIndex))
        {
            CodexDrawLine(Pixels, Width, Height, From, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
        }
        else
        {
            const int32* Row = RootInputRows.Find(Edge.RootInputName);
            const int32 RootCount = FMath::Max(1, RootInputRows.Num());
            const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(Row ? *Row : 0) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
            CodexDrawLine(Pixels, Width, Height, From, FIntPoint(RootLaneX, RootY), RootEdgeColor, 2);
        }
    }

    for (const TPair<FString, int32>& RootInput : RootInputRows)
    {
        const int32 RootCount = FMath::Max(1, RootInputRows.Num());
        const int32 RootY = Margin + FMath::RoundToInt((static_cast<double>(RootInput.Value) + 0.5) * AvailableHeight / static_cast<double>(RootCount));
        const FIntPoint RootMin(RootLaneX - 16, RootY - 16);
        const FIntPoint RootMax(RootLaneX + 16, RootY + 16);
        CodexDrawFilledRect(Pixels, Width, Height, RootMin, RootMax, RootColor);
        CodexDrawRectOutline(Pixels, Width, Height, RootMin, RootMax, NodeBorderColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        CodexDrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        CodexDrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        CodexDrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = MaterialInterface->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInterface->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Base material has no editor expression nodes in the active editor runtime"));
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

TSharedRef<FJsonObject> CodexRenderMaterialFunctionGraphSummary(UMaterialFunctionInterface* FunctionInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(FunctionInterface) ? FunctionInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_function_graph_summary"), AssetPathText, TEXT("editor_expressions"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("source"), TEXT("UMaterialFunction.GetExpressions plus function input/output metadata"));

    UMaterialFunction* Function = IsValid(FunctionInterface) ? FunctionInterface->GetBaseFunction() : nullptr;
    if (!IsValid(Function))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Material function asset could not be loaded"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

#if WITH_EDITORONLY_DATA
    const TConstArrayView<TObjectPtr<UMaterialExpression>> Expressions = Function->GetExpressions();
    constexpr int32 Width = 1024;
    constexpr int32 Height = 720;
    constexpr int32 Margin = 54;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(246, 247, 243, 255);
    }

    TArray<FCodexMaterialObservationNode> Nodes;
    TMap<const UMaterialExpression*, int32> NodeIndices;
    Nodes.Reserve(FMath::Min(Expressions.Num(), 500));
    double MinX = TNumericLimits<double>::Max();
    double MinY = TNumericLimits<double>::Max();
    double MaxX = TNumericLimits<double>::Lowest();
    double MaxY = TNumericLimits<double>::Lowest();
    int32 NodeIndex = 0;
    int32 FunctionInputCount = 0;
    int32 FunctionOutputCount = 0;
    for (const TObjectPtr<UMaterialExpression>& ExpressionPtr : Expressions)
    {
        const UMaterialExpression* Expression = ExpressionPtr.Get();
        if (!Expression)
        {
            continue;
        }
        if (Cast<UMaterialExpressionFunctionInput>(Expression))
        {
            ++FunctionInputCount;
        }
        if (Cast<UMaterialExpressionFunctionOutput>(Expression))
        {
            ++FunctionOutputCount;
        }

        FCodexMaterialObservationNode Node;
        Node.Expression = Expression;
        Node.Index = NodeIndex;
        Node.EditorPosition = FVector2D(Expression->MaterialExpressionEditorX, Expression->MaterialExpressionEditorY);
        Node.Color = CodexMaterialExpressionClassColor(Expression);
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
    const int32 GraphRight = Width - Margin;
    const int32 GraphBottom = Height - Margin;
    const int32 AvailableWidth = GraphRight - Margin;
    const int32 AvailableHeight = GraphBottom - Margin;
    const int32 GridColumns = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(static_cast<double>(FMath::Max(1, Nodes.Num())))));
    for (FCodexMaterialObservationNode& Node : Nodes)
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

    TArray<FCodexMaterialObservationEdge> Edges;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        CodexAppendExpressionInputEdges(Node.Expression, Node.Expression ? Node.Expression->GetClass() : nullptr, NodeIndices, Node.Index, Edges);
    }

    const FColor EdgeColor(116, 120, 122, 255);
    const FColor NodeBorderColor(36, 38, 40, 255);
    for (const FCodexMaterialObservationEdge& Edge : Edges)
    {
        if (!Nodes.IsValidIndex(Edge.FromIndex) || !Nodes.IsValidIndex(Edge.ToIndex))
        {
            continue;
        }
        CodexDrawLine(Pixels, Width, Height, Nodes[Edge.FromIndex].Pixel, Nodes[Edge.ToIndex].Pixel, EdgeColor, 1);
    }

    constexpr int32 NodeHalfWidth = 27;
    constexpr int32 NodeHalfHeight = 16;
    for (const FCodexMaterialObservationNode& Node : Nodes)
    {
        const FIntPoint NodeMin(Node.Pixel.X - NodeHalfWidth, Node.Pixel.Y - NodeHalfHeight);
        const FIntPoint NodeMax(Node.Pixel.X + NodeHalfWidth, Node.Pixel.Y + NodeHalfHeight);
        CodexDrawFilledRect(Pixels, Width, Height, NodeMin, NodeMax, Node.Color);
        CodexDrawRectOutline(Pixels, Width, Height, NodeMin, NodeMax, NodeBorderColor, 1);
        CodexDrawPoint(Pixels, Width, Height, Node.Pixel.X, Node.Pixel.Y, FColor::White, 2);
    }

    if (Nodes.Num() == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 90, Height / 2 - 90), FIntPoint(Width / 2 + 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 90, Height / 2 - 90), FIntPoint(Width / 2 - 90, Height / 2 + 90), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = Function->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Function->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_function_graph_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), Nodes.Num() > 0 ? TEXT("rendered") : TEXT("rendered_with_warnings"));
    if (Nodes.Num() == 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Material function has no editor expression nodes in the active editor runtime"));
    }
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("material_function"), Function->GetPathName());
    Image->SetStringField(TEXT("usage"), EnumToString(Function->GetMaterialFunctionUsage()));
    Image->SetNumberField(TEXT("node_count"), Nodes.Num());
    Image->SetNumberField(TEXT("edge_count"), Edges.Num());
    Image->SetNumberField(TEXT("function_input_count"), FunctionInputCount);
    Image->SetNumberField(TEXT("function_output_count"), FunctionOutputCount);
    Image->SetBoolField(TEXT("used_editor_positions"), bUseEditorPositions);
    Image->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    return Image;
#else
    Image->SetStringField(TEXT("status"), TEXT("failed"));
    Image->SetStringField(TEXT("reason"), TEXT("WITH_EDITORONLY_DATA is not available for material function graph observation"));
    return Image;
#endif
}

TSharedRef<FJsonObject> CodexRenderMaterialInstanceParameterSummary(UMaterialInterface* MaterialInterface, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("material_instance_parameter_summary"), AssetPathText, TEXT("overrides"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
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
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 6), FIntPoint(Width - MarginX, Y + 24), BorderColor, 1);
        const double Normalized = FMath::Clamp(static_cast<double>(Parameter.ParameterValue), 0.0, 1.0);
        const int32 FillRight = MarginX + FMath::RoundToInt(Normalized * static_cast<double>(Width - MarginX * 2));
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 1, Y + 7), FIntPoint(FillRight, Y + 23), ScalarColor);
        ++RowIndex;
    }

    for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FLinearColor& Value = Parameter.ParameterValue;
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), Value.ToFColor(true));
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 2), FIntPoint(MarginX + 96, Y + 28), VectorBorderColor, 2);
        const int32 AlphaFill = FMath::RoundToInt(FMath::Clamp(static_cast<double>(Value.A), 0.0, 1.0) * static_cast<double>(Width - MarginX * 2 - 120));
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(MarginX + 120 + AlphaFill, Y + 22), VectorBorderColor);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX + 120, Y + 8), FIntPoint(Width - MarginX, Y + 22), BorderColor, 1);
        ++RowIndex;
    }

    for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
    {
        const int32 Y = TopY + RowIndex * RowHeight;
        const FString TexturePath = IsValid(Parameter.ParameterValue) ? Parameter.ParameterValue->GetPathName() : FString();
        const FColor TextureHashColor = TexturePath.IsEmpty() ? FColor(128, 128, 122, 255) : CodexStableObservationColor(TexturePath);
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), TextureColor);
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(MarginX + 8, Y + 7), FIntPoint(MarginX + 88, Y + 23), TextureHashColor);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, Y + 3), FIntPoint(Width - MarginX, Y + 27), BorderColor, 1);
        ++RowIndex;
    }

    if (ScalarCount + VectorCount + TextureCount == 0)
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 70, Height / 2), FIntPoint(Width / 2 + 70, Height / 2), FColor(160, 91, 64, 255), 4);
    }

    const UPackage* Package = MaterialInstance->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : MaterialInstance->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_material_instance_parameters")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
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

void CodexAccumulateNiagaraRendererMaterials(
    const UNiagaraRendererProperties* Renderer,
    FCodexNiagaraObservationStats& Stats,
    TSet<FString>& EmitterMaterialPaths)
{
    if (!IsValid(Renderer))
    {
        return;
    }

    ++Stats.RendererCount;
    TArray<UMaterialInterface*> UsedMaterials;
    Renderer->GetUsedMaterials(nullptr, UsedMaterials);
    for (UMaterialInterface* Material : UsedMaterials)
    {
        if (!IsValid(Material))
        {
            continue;
        }

        const FString MaterialPath = Material->GetPathName();
        Stats.MaterialPaths.Add(MaterialPath);
        EmitterMaterialPaths.Add(MaterialPath);
    }
}

FCodexNiagaraObservationStats CodexCollectNiagaraObservationStats(UNiagaraSystem* NiagaraSystem)
{
    FCodexNiagaraObservationStats Stats;
    if (!IsValid(NiagaraSystem))
    {
        return Stats;
    }

    Stats.FixedBounds = NiagaraSystem->GetFixedBounds();
    Stats.bFixedBoundsValid = Stats.FixedBounds.IsValid != 0;

    TArray<UObject*> InnerObjects;
    GetObjectsWithOuter(NiagaraSystem, InnerObjects, true);
    for (UObject* InnerObject : InnerObjects)
    {
        if (!IsValid(InnerObject))
        {
            continue;
        }

        if (InnerObject->IsA<UNiagaraEmitter>())
        {
            ++Stats.InnerNiagaraEmitterCount;
        }
        if (InnerObject->IsA<UNiagaraStatelessEmitter>())
        {
            ++Stats.InnerStatelessEmitterCount;
        }
        if (InnerObject->IsA<UNiagaraRendererProperties>())
        {
            ++Stats.InnerRendererCount;
        }
    }

    const TArray<FNiagaraEmitterHandle>& EmitterHandles = NiagaraSystem->GetEmitterHandles();
    Stats.bZeroHandleInnerEmitterMismatch = EmitterHandles.Num() == 0
        && (Stats.InnerNiagaraEmitterCount + Stats.InnerStatelessEmitterCount) > 0;

    for (const FNiagaraEmitterHandle& Handle : EmitterHandles)
    {
        FCodexNiagaraObservationEmitter Emitter;
        Emitter.Name = Handle.GetName().ToString();
        Emitter.Mode = EnumToString(Handle.GetEmitterMode());
        Emitter.bEnabled = Handle.GetIsEnabled();
        if (Emitter.bEnabled)
        {
            ++Stats.EnabledEmitterCount;
        }

        TSet<FString> EmitterMaterialPaths;
        if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
        {
            ++Stats.StatelessEmitterCount;
            UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter();
            if (!IsValid(StatelessEmitter))
            {
                Emitter.bFailed = true;
                ++Stats.FailedEmitterDataCount;
                Stats.Emitters.Add(Emitter);
                continue;
            }

            for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
            {
                CodexAccumulateNiagaraRendererMaterials(Renderer, Stats, EmitterMaterialPaths);
                ++Emitter.RendererCount;
            }

            const int32 SpawnInfoCount = StatelessEmitter->GetNumSpawnInfos();
            for (int32 SpawnInfoIndex = 0; SpawnInfoIndex < SpawnInfoCount; ++SpawnInfoIndex)
            {
                FNiagaraStatelessSpawnInfo* SpawnInfo = StatelessEmitter->GetSpawnInfoByIndex(SpawnInfoIndex);
                if (SpawnInfo == nullptr || !SpawnInfo->bEnabled || SpawnInfo->Type != ENiagaraStatelessSpawnInfoType::Rate)
                {
                    continue;
                }

                const double SpawnRate = SpawnInfo->Rate.Min == SpawnInfo->Rate.Max ? SpawnInfo->Rate.Min : SpawnInfo->Rate.Max;
                Emitter.SpawnRate += SpawnRate;
                Stats.AggregateSpawnRate += SpawnRate;
                ++Emitter.SpawnParameterCount;
                ++Stats.SpawnParameterCount;
            }
        }
        else
        {
            ++Stats.StatefulEmitterCount;
            FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData();
            if (EmitterData == nullptr)
            {
                Emitter.bFailed = true;
                ++Stats.FailedEmitterDataCount;
                Stats.Emitters.Add(Emitter);
                continue;
            }

            for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
            {
                CodexAccumulateNiagaraRendererMaterials(Renderer, Stats, EmitterMaterialPaths);
                ++Emitter.RendererCount;
            }

            TArray<TSharedPtr<FJsonValue>> SpawnParameters;
            double EmitterSpawnRate = 0.0;
            int32 EmitterSpawnParameterCount = 0;
            AddRapidIterationFloatParameters(EmitterData->EmitterSpawnScriptProps.Script, TEXT("emitter_spawn"), TEXT("SpawnRate"), SpawnParameters, EmitterSpawnRate, EmitterSpawnParameterCount);
            AddRapidIterationFloatParameters(EmitterData->EmitterUpdateScriptProps.Script, TEXT("emitter_update"), TEXT("SpawnRate"), SpawnParameters, EmitterSpawnRate, EmitterSpawnParameterCount);
            AddRapidIterationFloatParameters(EmitterData->SpawnScriptProps.Script, TEXT("particle_spawn"), TEXT("SpawnRate"), SpawnParameters, EmitterSpawnRate, EmitterSpawnParameterCount);
            AddRapidIterationFloatParameters(EmitterData->UpdateScriptProps.Script, TEXT("particle_update"), TEXT("SpawnRate"), SpawnParameters, EmitterSpawnRate, EmitterSpawnParameterCount);
            Emitter.SpawnRate = EmitterSpawnRate;
            Emitter.SpawnParameterCount = EmitterSpawnParameterCount;
            Stats.AggregateSpawnRate += EmitterSpawnRate;
            Stats.SpawnParameterCount += EmitterSpawnParameterCount;
        }

        Emitter.MaterialCount = EmitterMaterialPaths.Num();
        Stats.Emitters.Add(Emitter);
    }

    return Stats;
}

TSharedRef<FJsonObject> CodexRenderNiagaraSystemSummary(UNiagaraSystem* NiagaraSystem, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(NiagaraSystem) ? NiagaraSystem->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("niagara_system_summary"), AssetPathText, TEXT("emitters_renderers_spawn"));
    Image->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("source"), TEXT("UNiagaraSystem::GetEmitterHandles, renderer materials, stateless spawn infos, rapid-iteration SpawnRate parameters, fixed bounds, and inner Niagara object scan"));

    if (!IsValid(NiagaraSystem))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Asset is not a UNiagaraSystem"));
        return Image;
    }
    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }

    const FCodexNiagaraObservationStats Stats = CodexCollectNiagaraObservationStats(NiagaraSystem);
    constexpr int32 Width = 1024;
    constexpr int32 Height = 576;
    constexpr int32 MarginX = 48;
    constexpr int32 TopY = 48;
    constexpr int32 EmitterTopY = 210;
    constexpr int32 EmitterBottomY = 480;
    FImage Raster(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (FColor& Pixel : Pixels)
    {
        Pixel = FColor(248, 248, 244, 255);
    }

    const FColor BorderColor(44, 48, 50, 255);
    const FColor GridColor(207, 209, 202, 255);
    const FColor EnabledColor(42, 127, 116, 255);
    const FColor DisabledColor(155, 158, 152, 255);
    const FColor StatelessColor(58, 105, 170, 255);
    const FColor StatefulColor(138, 91, 160, 255);
    const FColor WarningColor(192, 92, 45, 255);
    const FColor SpawnColor(37, 136, 78, 255);
    const FColor RendererColor(34, 86, 132, 255);
    const FColor MaterialColor(190, 132, 40, 255);

    CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(MarginX, TopY), FIntPoint(Width - MarginX, Height - 46), BorderColor, 1);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, EmitterTopY), FIntPoint(Width - MarginX, EmitterTopY), GridColor, 1);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX, EmitterBottomY), FIntPoint(Width - MarginX, EmitterBottomY), GridColor, 1);

    const double MaxSpawnForScale = FMath::Max(1.0, Stats.AggregateSpawnRate);
    const int32 DrawnEmitterCount = FMath::Min(Stats.Emitters.Num(), 32);
    if (DrawnEmitterCount > 0)
    {
        const int32 AvailableWidth = Width - MarginX * 2 - 24;
        const int32 LaneStep = FMath::Max(24, AvailableWidth / DrawnEmitterCount);
        const int32 LaneWidth = FMath::Clamp(LaneStep - 8, 18, 72);
        for (int32 EmitterIndex = 0; EmitterIndex < DrawnEmitterCount; ++EmitterIndex)
        {
            const FCodexNiagaraObservationEmitter& Emitter = Stats.Emitters[EmitterIndex];
            const int32 CenterX = MarginX + 12 + EmitterIndex * LaneStep + LaneStep / 2;
            const int32 Left = CenterX - LaneWidth / 2;
            const int32 Right = CenterX + LaneWidth / 2;
            const FColor BaseColor = Emitter.Mode.Contains(TEXT("Stateless")) ? StatelessColor : StatefulColor;
            const FColor FillColor = Emitter.bEnabled ? BaseColor : DisabledColor;
            const int32 BodyTop = EmitterTopY + 18;
            const int32 BodyBottom = EmitterBottomY - 54;
            CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(Left, BodyTop), FIntPoint(Right, BodyBottom), FillColor);
            CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(Left, BodyTop), FIntPoint(Right, BodyBottom), Emitter.bFailed ? WarningColor : BorderColor, Emitter.bFailed ? 3 : 1);

            const int32 RendererBlockHeight = 9;
            const int32 DrawnRenderers = FMath::Min(Emitter.RendererCount, 10);
            for (int32 RendererIndex = 0; RendererIndex < DrawnRenderers; ++RendererIndex)
            {
                const int32 BlockTop = BodyTop + 8 + RendererIndex * (RendererBlockHeight + 3);
                CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(Left + 5, BlockTop), FIntPoint(Right - 5, BlockTop + RendererBlockHeight), RendererColor);
            }

            const double SpawnRatio = FMath::Clamp(Emitter.SpawnRate / MaxSpawnForScale, 0.0, 1.0);
            const int32 SpawnHeight = FMath::Max(2, FMath::RoundToInt(SpawnRatio * 42.0));
            CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(Left, EmitterBottomY - SpawnHeight), FIntPoint(Right, EmitterBottomY), SpawnColor);

            const int32 MaterialDots = FMath::Min(Emitter.MaterialCount, 5);
            for (int32 MaterialIndex = 0; MaterialIndex < MaterialDots; ++MaterialIndex)
            {
                CodexDrawPoint(Pixels, Width, Height, Left + 8 + MaterialIndex * 9, BodyBottom + 20, MaterialColor, 3);
            }
        }
    }
    else
    {
        const int32 CenterY = (EmitterTopY + EmitterBottomY) / 2;
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX + 60, CenterY), FIntPoint(Width - MarginX - 60, CenterY), Stats.bZeroHandleInnerEmitterMismatch ? WarningColor : EnabledColor, Stats.bZeroHandleInnerEmitterMismatch ? 4 : 2);
        if (Stats.bZeroHandleInnerEmitterMismatch)
        {
            CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 - 80, CenterY - 80), FIntPoint(Width / 2 + 80, CenterY + 80), WarningColor, 5);
            CodexDrawLine(Pixels, Width, Height, FIntPoint(Width / 2 + 80, CenterY - 80), FIntPoint(Width / 2 - 80, CenterY + 80), WarningColor, 5);
        }
    }

    const int32 SummaryTop = 82;
    const int32 SummaryBarHeight = 20;
    const int32 SummaryMaxWidth = Width - MarginX * 2 - 240;
    const int32 SummaryLeft = MarginX + 190;
    const int32 SummaryRight = SummaryLeft + SummaryMaxWidth;
    const int32 SummaryValues[] = {
        Stats.Emitters.Num(),
        Stats.RendererCount,
        Stats.MaterialPaths.Num(),
        FMath::RoundToInt(Stats.AggregateSpawnRate),
        Stats.InnerNiagaraEmitterCount + Stats.InnerStatelessEmitterCount
    };
    const FColor SummaryColors[] = {
        EnabledColor,
        RendererColor,
        MaterialColor,
        SpawnColor,
        Stats.bZeroHandleInnerEmitterMismatch ? WarningColor : GridColor
    };
    int32 MaxSummaryValue = 1;
    for (const int32 Value : SummaryValues)
    {
        MaxSummaryValue = FMath::Max(MaxSummaryValue, Value);
    }
    for (int32 RowIndex = 0; RowIndex < 5; ++RowIndex)
    {
        const int32 RowY = SummaryTop + RowIndex * 25;
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(SummaryLeft, RowY), FIntPoint(SummaryRight, RowY + SummaryBarHeight), BorderColor, 1);
        const int32 FillRight = SummaryLeft + FMath::RoundToInt((static_cast<double>(SummaryValues[RowIndex]) / static_cast<double>(MaxSummaryValue)) * static_cast<double>(SummaryMaxWidth));
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(SummaryLeft + 1, RowY + 1), FIntPoint(FillRight, RowY + SummaryBarHeight - 1), SummaryColors[RowIndex]);
    }

    if (Stats.bFixedBoundsValid)
    {
        const FVector Extent = Stats.FixedBounds.GetExtent();
        const double MaxExtent = FMath::Max3(FMath::Abs(Extent.X), FMath::Abs(Extent.Y), FMath::Abs(Extent.Z));
        const double XRatio = FMath::Clamp(FMath::Abs(Extent.X) / FMath::Max(MaxExtent, 1.0), 0.05, 1.0);
        const double ZRatio = FMath::Clamp(FMath::Abs(Extent.Z) / FMath::Max(MaxExtent, 1.0), 0.05, 1.0);
        const int32 BoxHalfWidth = FMath::RoundToInt(XRatio * 64.0);
        const int32 BoxHalfHeight = FMath::RoundToInt(ZRatio * 64.0);
        const FIntPoint BoxCenter(MarginX + 72, SummaryTop + 58);
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(BoxCenter.X - BoxHalfWidth, BoxCenter.Y - BoxHalfHeight), FIntPoint(BoxCenter.X + BoxHalfWidth, BoxCenter.Y + BoxHalfHeight), StatelessColor, 3);
        CodexDrawPoint(Pixels, Width, Height, BoxCenter.X, BoxCenter.Y, StatefulColor, 4);
    }
    else
    {
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX + 24, SummaryTop + 22), FIntPoint(MarginX + 120, SummaryTop + 118), WarningColor, 4);
        CodexDrawLine(Pixels, Width, Height, FIntPoint(MarginX + 120, SummaryTop + 22), FIntPoint(MarginX + 24, SummaryTop + 118), WarningColor, 4);
    }

    const int32 MaterialSwatches = FMath::Min(Stats.MaterialPaths.Num(), 20);
    int32 SwatchIndex = 0;
    for (const FString& MaterialPath : Stats.MaterialPaths)
    {
        if (SwatchIndex >= MaterialSwatches)
        {
            break;
        }
        const int32 SwatchX = MarginX + 20 + SwatchIndex * 32;
        const int32 SwatchY = Height - 80;
        CodexDrawFilledRect(Pixels, Width, Height, FIntPoint(SwatchX, SwatchY), FIntPoint(SwatchX + 22, SwatchY + 22), CodexStableObservationColor(MaterialPath));
        CodexDrawRectOutline(Pixels, Width, Height, FIntPoint(SwatchX, SwatchY), FIntPoint(SwatchX + 22, SwatchY + 22), BorderColor, 1);
        ++SwatchIndex;
    }

    const UPackage* Package = NiagaraSystem->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_niagara_system_summary")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    const bool bWarning = Stats.bZeroHandleInnerEmitterMismatch || Stats.FailedEmitterDataCount > 0 || !Stats.bFixedBoundsValid;
    Image->SetStringField(TEXT("status"), bWarning ? TEXT("rendered_with_warnings") : TEXT("rendered"));
    if (Stats.bZeroHandleInnerEmitterMismatch)
    {
        Image->SetStringField(TEXT("reason"), TEXT("UNiagaraSystem::GetEmitterHandles returned zero handles while inner emitter objects exist in this runtime"));
        Image->SetStringField(TEXT("issue_code"), TEXT("niagara.emitter_handles_empty_with_inner_emitters"));
    }
    else if (Stats.FailedEmitterDataCount > 0)
    {
        Image->SetStringField(TEXT("reason"), TEXT("One or more Niagara emitter handles did not expose renderer/spawn data"));
    }
    else if (!Stats.bFixedBoundsValid)
    {
        Image->SetStringField(TEXT("reason"), TEXT("Niagara fixed bounds are not valid or not enabled; emitter/render/spawn summary still rendered"));
    }

    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), Width);
    Image->SetNumberField(TEXT("height"), Height);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("emitter_count"), Stats.Emitters.Num());
    Image->SetNumberField(TEXT("enabled_emitter_count"), Stats.EnabledEmitterCount);
    Image->SetNumberField(TEXT("stateless_emitter_count"), Stats.StatelessEmitterCount);
    Image->SetNumberField(TEXT("stateful_emitter_count"), Stats.StatefulEmitterCount);
    Image->SetNumberField(TEXT("renderer_count"), Stats.RendererCount);
    Image->SetNumberField(TEXT("material_count"), Stats.MaterialPaths.Num());
    Image->SetNumberField(TEXT("spawn_parameter_count"), Stats.SpawnParameterCount);
    Image->SetNumberField(TEXT("aggregate_spawn_rate"), Stats.AggregateSpawnRate);
    Image->SetNumberField(TEXT("failed_emitter_data_count"), Stats.FailedEmitterDataCount);
    Image->SetNumberField(TEXT("inner_niagara_emitter_count"), Stats.InnerNiagaraEmitterCount);
    Image->SetNumberField(TEXT("inner_stateless_emitter_count"), Stats.InnerStatelessEmitterCount);
    Image->SetNumberField(TEXT("inner_renderer_count"), Stats.InnerRendererCount);
    Image->SetBoolField(TEXT("fixed_bounds_valid"), Stats.bFixedBoundsValid);
    Image->SetBoolField(TEXT("zero_handle_inner_emitter_mismatch"), Stats.bZeroHandleInnerEmitterMismatch);
    if (Stats.bFixedBoundsValid)
    {
        const FVector Center = Stats.FixedBounds.GetCenter();
        const FVector Extent = Stats.FixedBounds.GetExtent();
        Image->SetNumberField(TEXT("fixed_bounds_center_x"), Center.X);
        Image->SetNumberField(TEXT("fixed_bounds_center_y"), Center.Y);
        Image->SetNumberField(TEXT("fixed_bounds_center_z"), Center.Z);
        Image->SetNumberField(TEXT("fixed_bounds_extent_x"), Extent.X);
        Image->SetNumberField(TEXT("fixed_bounds_extent_y"), Extent.Y);
        Image->SetNumberField(TEXT("fixed_bounds_extent_z"), Extent.Z);
    }
    return Image;
}

TSharedRef<FJsonObject> CodexRenderNiagaraActualVisualFrames(
    UNiagaraSystem* NiagaraSystem,
    const FString& OutputDir,
    TArray<TSharedPtr<FJsonValue>>& Images)
{
    const FString AssetPathText = IsValid(NiagaraSystem) ? NiagaraSystem->GetPathName() : FString();
    TSharedRef<FJsonObject> ActualVisual = MakeShared<FJsonObject>();
    ActualVisual->SetStringField(TEXT("visual_kind"), TEXT("niagara_actual_visual"));
    ActualVisual->SetStringField(TEXT("asset"), AssetPathText);
    ActualVisual->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    ActualVisual->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
    ActualVisual->SetStringField(TEXT("source"), TEXT("Niagara editor-style preview scene capture with a transient real UNiagaraComponent driven to explicit 24fps sample times and captured through UE scene capture"));
    ActualVisual->SetBoolField(TEXT("direct_preview_scene_render"), true);
    ActualVisual->SetBoolField(TEXT("direct_editor_world_scene_capture_render"), false);
    ActualVisual->SetBoolField(TEXT("uses_real_niagara_component"), true);
    ActualVisual->SetBoolField(TEXT("uses_scene_capture_component"), true);
    ActualVisual->SetBoolField(TEXT("uses_scene_view_family"), false);
    ActualVisual->SetNumberField(TEXT("frame_rate"), 24.0);
    ActualVisual->SetNumberField(TEXT("required_frame_count"), 3.0);
    ActualVisual->SetNumberField(TEXT("required_motion_pair_count"), 1.0);
    ActualVisual->SetNumberField(TEXT("rendered_frame_count"), 0.0);
    ActualVisual->SetNumberField(TEXT("useful_frame_count"), 0.0);
    ActualVisual->SetNumberField(TEXT("motion_pair_count"), 0.0);

    auto Fail = [&ActualVisual, &Images, &AssetPathText](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), Reason);
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("niagara_lit_preview_scene_frame"), AssetPathText, TEXT("actual_visual_failed"));
        Failure->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
        Failure->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), Reason);
        Failure->SetBoolField(TEXT("uses_real_niagara_component"), true);
        Failure->SetBoolField(TEXT("uses_scene_capture_component"), true);
        Failure->SetBoolField(TEXT("uses_scene_view_family"), false);
        Images.Add(ObjectValue(Failure));
        return ActualVisual;
    };

    if (!IsValid(NiagaraSystem))
    {
        return Fail(TEXT("Asset is not a UNiagaraSystem"));
    }
    if (OutputDir.IsEmpty())
    {
        return Fail(TEXT("No observation_output_dir was provided"));
    }
    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Direct Niagara frame rendering requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        return Fail(TEXT("UE editor preview-scene rendering is not available in this runtime"));
    }
    if (!GIsRHIInitialized)
    {
        return Fail(TEXT("RHI is not initialized for Niagara preview-scene rendering"));
    }

    constexpr uint32 PreviewSize = 768;
    constexpr double FrameRate = 24.0;
    constexpr double FrameDelta = 1.0 / FrameRate;
    constexpr double FirstSampleTime = 0.25;
    constexpr double BrightLumaThreshold = 24.0;
    constexpr int64 MinimumBrightPixels = 24;
    constexpr double MinimumFrameLumaStdDev = 0.75;
    constexpr double MinimumFrameMaxLuma = 30.0;
    constexpr double ChangedLumaThreshold = 6.0;
    constexpr double MinimumChangedPixelFraction = 0.00005;
    constexpr double MinimumMeanAbsLumaDelta = 0.01;
    constexpr int64 MinimumMagentaPixels = 24;
    constexpr double MinimumMagentaBrightPixelFraction = 0.25;

    bool bRequiresMagentaVisual = AssetPathText.Contains(TEXT("Magenta"), ESearchCase::IgnoreCase);
    if (UPackage* NiagaraPackage = NiagaraSystem->GetOutermost())
    {
        const FString NiagaraStyle = NiagaraPackage->GetMetaData().GetValue(NiagaraSystem, TEXT("CodexNiagaraStyle"));
        bRequiresMagentaVisual = bRequiresMagentaVisual || NiagaraStyle.Contains(TEXT("magenta"), ESearchCase::IgnoreCase);
        ActualVisual->SetStringField(TEXT("niagara_style"), NiagaraStyle);
    }
    ActualVisual->SetBoolField(TEXT("requires_magenta_visual"), bRequiresMagentaVisual);
    ActualVisual->SetNumberField(TEXT("min_magenta_pixel_count"), static_cast<double>(MinimumMagentaPixels));
    ActualVisual->SetNumberField(TEXT("min_magenta_bright_pixel_fraction"), MinimumMagentaBrightPixelFraction);

    const FName RenderTargetName = MakeUniqueObjectName(GetTransientPackage(), UTextureRenderTarget2D::StaticClass(), TEXT("CodexNiagaraActualVisualRT"));
    UTextureRenderTarget2D* RenderTargetTexture = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), RenderTargetName, RF_Transient);
    if (!RenderTargetTexture)
    {
        return Fail(TEXT("Failed to create transient Niagara actual-visual render target"));
    }

    RenderTargetTexture->ClearColor = FLinearColor::Black;
    RenderTargetTexture->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8_SRGB;
    RenderTargetTexture->TargetGamma = GEngine ? GEngine->GetDisplayGamma() : 2.2f;
    RenderTargetTexture->InitAutoFormat(PreviewSize, PreviewSize);
    RenderTargetTexture->UpdateResourceImmediate(true);
    RenderTargetTexture->AddToRoot();

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Niagara actual-visual render target resource was unavailable"));
    }

    TArray<UMaterialInterface*> NiagaraVisualMaterials;
    TSet<FString> NiagaraVisualMaterialPaths;
    auto AddNiagaraVisualMaterials = [&NiagaraVisualMaterials, &NiagaraVisualMaterialPaths](const UNiagaraRendererProperties* Renderer) -> void
    {
        if (!IsValid(Renderer))
        {
            return;
        }

        TArray<UMaterialInterface*> UsedMaterials;
        Renderer->GetUsedMaterials(nullptr, UsedMaterials);
        for (UMaterialInterface* Material : UsedMaterials)
        {
            if (!IsValid(Material))
            {
                continue;
            }

            const FString MaterialPath = Material->GetPathName();
            if (!NiagaraVisualMaterialPaths.Contains(MaterialPath))
            {
                NiagaraVisualMaterialPaths.Add(MaterialPath);
                NiagaraVisualMaterials.Add(Material);
            }
        }
    };

    for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
    {
        if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
        {
            if (const UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter())
            {
                for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
                {
                    AddNiagaraVisualMaterials(Renderer);
                }
            }
            continue;
        }

        if (FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData())
        {
            for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
            {
                AddNiagaraVisualMaterials(Renderer);
            }
        }
    }

    TArray<TSharedPtr<FJsonValue>> NiagaraVisualMaterialObjects;
    int32 SynchronouslyCompiledMaterialCount = 0;
    for (UMaterialInterface* MaterialInterface : NiagaraVisualMaterials)
    {
        if (!IsValid(MaterialInterface))
        {
            continue;
        }

        TSharedRef<FJsonObject> MaterialObject = MakeShared<FJsonObject>();
        MaterialObject->SetStringField(TEXT("path"), MaterialInterface->GetPathName());
        MaterialObject->SetStringField(TEXT("class"), MaterialInterface->GetClass()->GetName());
        if (UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
        {
            BaseMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
            MaterialObject->SetBoolField(TEXT("base_material_valid"), true);
            MaterialObject->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
            MaterialObject->SetBoolField(TEXT("usage_niagara_mesh_particles"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles));
            MaterialObject->SetBoolField(TEXT("usage_niagara_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites));
            ++SynchronouslyCompiledMaterialCount;
        }
        else
        {
            MaterialObject->SetBoolField(TEXT("base_material_valid"), false);
        }
        NiagaraVisualMaterialObjects.Add(ObjectValue(MaterialObject));
    }
    ActualVisual->SetNumberField(TEXT("renderer_material_precompile_count"), SynchronouslyCompiledMaterialCount);
    ActualVisual->SetArrayField(TEXT("renderer_materials_precompiled"), NiagaraVisualMaterialObjects);

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();
    NiagaraSystem->RequestCompile(false);
    NiagaraSystem->WaitForCompilationComplete();

    FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Disabled);

    const FVector EditorWorldOrigin = FVector::ZeroVector;
    TSharedPtr<FAdvancedPreviewScene> AdvancedPreviewScene = MakeShareable(new FAdvancedPreviewScene(FPreviewScene::ConstructionValues()));
    if (!AdvancedPreviewScene)
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create Niagara actual-visual advanced preview scene"));
    }
    AdvancedPreviewScene->SetFloorVisibility(false);

    UNiagaraComponent* PreviewComponent = NewObject<UNiagaraComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(PreviewComponent))
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient UNiagaraComponent for Niagara actual-visual preview-scene capture"));
    }
    PreviewComponent->CastShadow = true;
    PreviewComponent->bCastDynamicShadow = true;
    PreviewComponent->SetAllowScalability(false);
    PreviewComponent->SetAsset(NiagaraSystem);
    PreviewComponent->SetForceSolo(true);
    PreviewComponent->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
    PreviewComponent->SetSeekDelta(static_cast<float>(FrameDelta));
    PreviewComponent->SetLockDesiredAgeDeltaTimeToSeekDelta(true);
    PreviewComponent->SetCanRenderWhileSeeking(true);
    PreviewComponent->SetMaxSimTime(0.0f);
    PreviewComponent->SetRenderingEnabled(true);
    PreviewComponent->SetVisibility(true, true);
    PreviewComponent->SetHiddenInGame(false);
    PreviewComponent->SetGpuComputeDebug(true);
    PreviewComponent->SetRelativeLocation(EditorWorldOrigin);
    PreviewComponent->Activate(true);
    AdvancedPreviewScene->AddComponent(PreviewComponent, PreviewComponent->GetRelativeTransform());

    UPointLightComponent* KeyLightComponent = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (IsValid(KeyLightComponent))
    {
        KeyLightComponent->SetWorldLocation(EditorWorldOrigin + FVector(-220.0, -180.0, 260.0));
        KeyLightComponent->Intensity = 250000.0f;
        KeyLightComponent->AttenuationRadius = 2000.0f;
        AdvancedPreviewScene->AddComponent(KeyLightComponent, KeyLightComponent->GetComponentTransform());
    }

    UWorld* World = PreviewComponent->GetWorld();
    if (!World)
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Niagara actual-visual preview scene did not provide a renderable world"));
    }

    ActualVisual->SetStringField(TEXT("component_initialize_system_call"), TEXT("not_called_epic_baker_pattern"));
    ActualVisual->SetBoolField(TEXT("component_registered_after_init"), PreviewComponent->IsRegistered());
    ActualVisual->SetBoolField(TEXT("component_active_after_init"), PreviewComponent->IsActive());
    ActualVisual->SetBoolField(TEXT("component_render_state_created_after_init"), PreviewComponent->IsRenderStateCreated());

    USceneCaptureComponent2D* CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!IsValid(CaptureComponent))
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            PreviewComponent->SetGpuComputeDebug(false);
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient USceneCaptureComponent2D for Niagara preview-scene rendering"));
    }

    CaptureComponent->RegisterComponentWithWorld(World);
    CaptureComponent->SetComponentTickEnabled(false);
    CaptureComponent->SetVisibility(true);
    CaptureComponent->bCaptureEveryFrame = false;
    CaptureComponent->bCaptureOnMovement = false;
    CaptureComponent->bAlwaysPersistRenderingState = true;
    CaptureComponent->TextureTarget = RenderTargetTexture;
    CaptureComponent->CaptureSource = SCS_FinalColorLDR;
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(1);
    CaptureComponent->ShowOnlyComponents.Add(PreviewComponent);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ShowFlags.SetStaticMeshes(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;

    auto ReadCaptureRaster = [&RenderTargetTexture, &RenderTargetResource, PreviewSize](FImage& OutRaster, FString& OutError) -> bool
    {
        if (RenderTargetTexture && RenderTargetTexture->GetFormat() == PF_FloatRGBA)
        {
            TArray<FFloat16Color> FloatPixels;
            if (RenderTargetResource->ReadFloat16Pixels(FloatPixels) && FloatPixels.Num() == static_cast<int32>(PreviewSize * PreviewSize))
            {
                OutRaster = FImage(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
                TArrayView64<FColor> OutputPixels = OutRaster.AsBGRA8();
                for (int32 PixelIndex = 0; PixelIndex < FloatPixels.Num(); ++PixelIndex)
                {
                    OutputPixels[PixelIndex] = FloatPixels[PixelIndex].GetFloats().ToFColor(true);
                }
                return true;
            }
        }

        TArray<FColor> SurfacePixels;
        const FIntRect ReadRect(0, 0, static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize));
        if (RenderTargetResource->ReadPixels(SurfacePixels, FReadSurfaceDataFlags(), ReadRect) && SurfacePixels.Num() == static_cast<int32>(PreviewSize * PreviewSize))
        {
            OutRaster = FImage(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
            TArrayView64<FColor> OutputPixels = OutRaster.AsBGRA8();
            for (int32 PixelIndex = 0; PixelIndex < SurfacePixels.Num(); ++PixelIndex)
            {
                OutputPixels[PixelIndex] = SurfacePixels[PixelIndex];
            }
            return true;
        }

        OutError = FString::Printf(TEXT("Scene capture did not return a readable %ux%u pixel buffer"), PreviewSize, PreviewSize);
        return false;
    };

    ON_SCOPE_EXIT
    {
        FNiagaraWorldManager::SetScalabilityCullingMode(ENiagaraScalabilityCullingMode::Enabled);
        CaptureComponent->TextureTarget = nullptr;
        RenderTargetTexture->RemoveFromRoot();
        if (CaptureComponent->IsRegistered())
        {
            CaptureComponent->UnregisterComponent();
        }
        if (IsValid(KeyLightComponent) && AdvancedPreviewScene)
        {
            AdvancedPreviewScene->RemoveComponent(KeyLightComponent);
            KeyLightComponent->DestroyComponent();
        }
        if (IsValid(PreviewComponent) && AdvancedPreviewScene)
        {
            PreviewComponent->SetGpuComputeDebug(false);
            AdvancedPreviewScene->RemoveComponent(PreviewComponent);
            PreviewComponent->DestroyComponent();
        }
        AdvancedPreviewScene.Reset();
    };

    auto RenderSceneCaptureDiagnosticMesh = [&]() -> void
    {
        TSharedRef<FJsonObject> DiagnosticImage = CodexBuildImageRecord(TEXT("niagara_scene_capture_diagnostic_mesh_frame"), AssetPathText, TEXT("scene_capture_static_mesh_control"));
        DiagnosticImage->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
        DiagnosticImage->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + UStaticMeshComponent + USceneCaptureComponent2D"));
        DiagnosticImage->SetStringField(TEXT("source"), TEXT("Non-gating static-mesh control render through the same preview-scene scene capture used for Niagara actual visual checks"));
        DiagnosticImage->SetBoolField(TEXT("diagnostic_only"), true);
        DiagnosticImage->SetBoolField(TEXT("satisfies_niagara_actual_visual_gate"), false);
        DiagnosticImage->SetBoolField(TEXT("uses_scene_capture_component"), true);
        DiagnosticImage->SetBoolField(TEXT("uses_real_niagara_component"), false);

        auto FinishDiagnostic = [&ActualVisual, &Images, &DiagnosticImage](const FString& Status, const FString& Reason = FString()) -> void
        {
            DiagnosticImage->SetStringField(TEXT("status"), Status);
            if (!Reason.IsEmpty())
            {
                DiagnosticImage->SetStringField(TEXT("reason"), Reason);
            }
            ActualVisual->SetStringField(TEXT("scene_capture_static_mesh_diagnostic_status"), Status);
            if (!Reason.IsEmpty())
            {
                ActualVisual->SetStringField(TEXT("scene_capture_static_mesh_diagnostic_reason"), Reason);
            }
            Images.Add(ObjectValue(DiagnosticImage));
        };

        UStaticMesh* DiagnosticMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        if (!IsValid(DiagnosticMesh))
        {
            FinishDiagnostic(TEXT("failed"), TEXT("Static-mesh control could not load /Engine/BasicShapes/Sphere.Sphere"));
            return;
        }

        UStaticMeshComponent* DiagnosticComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (!IsValid(DiagnosticComponent))
        {
            FinishDiagnostic(TEXT("failed"), TEXT("Static-mesh control could not create UStaticMeshComponent"));
            return;
        }

        DiagnosticComponent->SetStaticMesh(DiagnosticMesh);
        DiagnosticComponent->SetMobility(EComponentMobility::Movable);
        DiagnosticComponent->SetRelativeScale3D(FVector(1.25, 1.25, 1.25));
        if (UMaterialInterface* DiagnosticMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
        {
            DiagnosticComponent->SetMaterial(0, DiagnosticMaterial);
            DiagnosticImage->SetStringField(TEXT("diagnostic_material"), DiagnosticMaterial->GetPathName());
        }
        DiagnosticImage->SetStringField(TEXT("diagnostic_mesh"), DiagnosticMesh->GetPathName());

        DiagnosticComponent->SetWorldLocation(EditorWorldOrigin);
        AdvancedPreviewScene->AddComponent(DiagnosticComponent, DiagnosticComponent->GetComponentTransform());
        CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        CaptureComponent->ShowOnlyComponents.Empty(1);
        CaptureComponent->ShowOnlyComponents.Add(DiagnosticComponent);
        CaptureComponent->ShowFlags.SetStaticMeshes(true);
        CaptureComponent->ShowFlags.SetMaterials(true);
        CaptureComponent->ShowFlags.SetLighting(true);
        const FVector DiagnosticViewCenter = EditorWorldOrigin;
        const FVector DiagnosticCameraLocation = EditorWorldOrigin + FVector(-360.0, -160.0, 120.0);
        const FRotator DiagnosticCameraRotation = FRotationMatrix::MakeFromX(DiagnosticViewCenter - DiagnosticCameraLocation).Rotator();
        CaptureComponent->SetWorldLocationAndRotation(DiagnosticCameraLocation, DiagnosticCameraRotation);
        CaptureComponent->OrthoWidth = 420.0f;

        FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(0.0f, 1.0f / 24.0f), GMaxRHIFeatureLevel);
        Canvas.Clear(FLinearColor::Black);
        Canvas.Flush_GameThread();
        CaptureComponent->CaptureScene();
        FlushRenderingCommands();

        FImage Raster;
        FString ReadError;
        if (!ReadCaptureRaster(Raster, ReadError))
        {
            if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
            {
                AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
                DiagnosticComponent->DestroyComponent();
            }
            CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
            CaptureComponent->ShowOnlyComponents.Empty();
            FinishDiagnostic(TEXT("failed"), ReadError.IsEmpty() ? TEXT("Static-mesh control scene capture did not return a readable 768x768 pixel buffer") : ReadError);
            return;
        }

        const UPackage* Package = NiagaraSystem->GetOutermost();
        const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
        const FString PngPath = FPaths::Combine(
            OutputDir,
            CodexSanitizeObservationFileName(PackageName + TEXT("_niagara_scene_capture_static_mesh_control")) + TEXT(".png"));
        int64 Bytes = 0;
        FString Error;
        if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
        {
            if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
            {
                AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
                DiagnosticComponent->DestroyComponent();
            }
            CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
            CaptureComponent->ShowOnlyComponents.Empty();
            FinishDiagnostic(TEXT("failed"), Error);
            return;
        }

        const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
        const FCodexImageBrightStats BrightStats = CodexMeasureImageBrightStats(Raster, BrightLumaThreshold);
        const bool bVisibleDiagnostic = BrightStats.BrightPixelCount >= MinimumBrightPixels && ColorStats.MaxLuma >= MinimumFrameMaxLuma;
        DiagnosticImage->SetStringField(TEXT("path"), PngPath);
        DiagnosticImage->SetNumberField(TEXT("width"), PreviewSize);
        DiagnosticImage->SetNumberField(TEXT("height"), PreviewSize);
        DiagnosticImage->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
        DiagnosticImage->SetNumberField(TEXT("bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        DiagnosticImage->SetNumberField(TEXT("bright_pixel_fraction"), BrightStats.BrightPixelFraction);
        DiagnosticImage->SetBoolField(TEXT("useful_frame"), bVisibleDiagnostic);
        CodexWriteImageColorStats(DiagnosticImage, ColorStats);
        ActualVisual->SetNumberField(TEXT("scene_capture_static_mesh_diagnostic_bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        ActualVisual->SetNumberField(TEXT("scene_capture_static_mesh_diagnostic_max_luma"), ColorStats.MaxLuma);
        ActualVisual->SetBoolField(TEXT("scene_capture_static_mesh_diagnostic_visible"), bVisibleDiagnostic);

        if (AdvancedPreviewScene && IsValid(DiagnosticComponent))
        {
            AdvancedPreviewScene->RemoveComponent(DiagnosticComponent);
            DiagnosticComponent->DestroyComponent();
        }
        CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
        CaptureComponent->ShowOnlyComponents.Empty();
        FinishDiagnostic(bVisibleDiagnostic ? TEXT("rendered") : TEXT("failed"), bVisibleDiagnostic ? FString() : TEXT("Static-mesh control scene capture was readable but not visibly lit"));
    };

    RenderSceneCaptureDiagnosticMesh();
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(1);
    CaptureComponent->ShowOnlyComponents.Add(PreviewComponent);
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetBillboardSprites(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);

    auto DriveNiagaraToTime = [&PreviewComponent, World](const double SampleTimeSeconds, const double DeltaSeconds) -> bool
    {
        if (!IsValid(PreviewComponent) || !World)
        {
            return false;
        }

        if (!PreviewComponent->IsActive() || SampleTimeSeconds + UE_SMALL_NUMBER < PreviewComponent->GetDesiredAge())
        {
            PreviewComponent->ReinitializeSystem();
            PreviewComponent->Activate(true);
        }

        const float DeltaTime = static_cast<float>(DeltaSeconds);
        const float SampleTime = static_cast<float>(SampleTimeSeconds);
        PreviewComponent->SetSeekDelta(DeltaTime);
        PreviewComponent->SeekToDesiredAge(SampleTime);
        World->TimeSeconds = SampleTime;
        World->UnpausedTimeSeconds = SampleTime;
        World->RealTimeSeconds = SampleTime;
        World->DeltaRealTimeSeconds = DeltaTime;
        World->DeltaTimeSeconds = DeltaTime;
        World->Tick(ELevelTick::LEVELTICK_PauseTick, 0.0f);
        PreviewComponent->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, nullptr);
        PreviewComponent->SetLastRenderTime(SampleTime);
        if (FNiagaraSystemInstanceControllerPtr Controller = PreviewComponent->GetSystemInstanceController())
        {
            if (Controller->IsValid())
            {
                Controller->SetForceSolo(true);
                Controller->SetPaused(false);
                Controller->SetLastRenderTime(SampleTime);
            }
        }
        PreviewComponent->UpdateBounds();
        PreviewComponent->MarkRenderDynamicDataDirty();
        World->SendAllEndOfFrameUpdates();
        if (FNiagaraWorldManager* WorldManager = FNiagaraWorldManager::Get(World))
        {
            WorldManager->FlushComputeAndDeferredQueues(false);
        }
        FlushRenderingCommands();
        return true;
    };

    if (!DriveNiagaraToTime(FirstSampleTime, FrameDelta))
    {
        return Fail(TEXT("Failed to drive Niagara component to the first 24fps sample time"));
    }

    const FBox FixedBounds = NiagaraSystem->GetFixedBounds();
    const bool bFixedBoundsValid = FixedBounds.IsValid != 0;
    const FVector LocalViewCenter = bFixedBoundsValid ? FixedBounds.GetCenter() : (PreviewComponent->Bounds.Origin - EditorWorldOrigin);
    FVector ViewCenter = EditorWorldOrigin + LocalViewCenter;
    double ViewRadius = PreviewComponent->Bounds.SphereRadius > 1.0f ? static_cast<double>(PreviewComponent->Bounds.SphereRadius) : 128.0;
    if (bFixedBoundsValid)
    {
        const FVector Extent = FixedBounds.GetExtent();
        ViewRadius = FMath::Max(ViewRadius, FMath::Max3(FMath::Abs(Extent.X), FMath::Abs(Extent.Y), FMath::Abs(Extent.Z)));
    }
    ViewRadius = FMath::Clamp(ViewRadius, 64.0, 2048.0);
    const double OrthoWidth = FMath::Clamp(ViewRadius * 3.0, 192.0, 4096.0);
    const FVector CameraLocation = ViewCenter + FVector(-OrthoWidth, -OrthoWidth * 0.35, OrthoWidth * 0.25);
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(ViewCenter - CameraLocation).Rotator();
    CaptureComponent->SetWorldLocationAndRotation(CameraLocation, CameraRotation);
    CaptureComponent->OrthoWidth = static_cast<float>(OrthoWidth);
    ActualVisual->SetNumberField(TEXT("ortho_width"), OrthoWidth);
    ActualVisual->SetNumberField(TEXT("view_center_x"), ViewCenter.X);
    ActualVisual->SetNumberField(TEXT("view_center_y"), ViewCenter.Y);
    ActualVisual->SetNumberField(TEXT("view_center_z"), ViewCenter.Z);
    ActualVisual->SetNumberField(TEXT("camera_location_x"), CameraLocation.X);
    ActualVisual->SetNumberField(TEXT("camera_location_y"), CameraLocation.Y);
    ActualVisual->SetNumberField(TEXT("camera_location_z"), CameraLocation.Z);
    ActualVisual->SetBoolField(TEXT("fixed_bounds_valid"), bFixedBoundsValid);
    ActualVisual->SetStringField(TEXT("capture_source"), TEXT("SCS_FinalColorLDR"));
    ActualVisual->SetStringField(TEXT("component_age_update_mode"), TEXT("DesiredAge"));
    ActualVisual->SetStringField(TEXT("render_target_format"), TEXT("RTF_RGBA8_SRGB"));
    ActualVisual->SetStringField(TEXT("render_target_pixel_format"), TEXT("PF_B8G8R8A8"));
    ActualVisual->SetStringField(TEXT("engine_show_flags_profile"), TEXT("USceneCaptureComponent2D_default"));
    ActualVisual->SetStringField(TEXT("primitive_render_mode"), TEXT("PRM_UseShowOnlyList"));
    ActualVisual->SetBoolField(TEXT("show_only_preview_component"), true);
    ActualVisual->SetBoolField(TEXT("show_flag_particles"), CaptureComponent->ShowFlags.Particles);
    ActualVisual->SetBoolField(TEXT("show_flag_niagara"), CaptureComponent->ShowFlags.Niagara);
    ActualVisual->SetBoolField(TEXT("show_flag_materials"), CaptureComponent->ShowFlags.Materials);
    ActualVisual->SetBoolField(TEXT("show_flag_lighting"), CaptureComponent->ShowFlags.Lighting);
    ActualVisual->SetBoolField(TEXT("show_flag_translucency"), CaptureComponent->ShowFlags.Translucency);
    ActualVisual->SetBoolField(TEXT("show_flag_billboard_sprites"), CaptureComponent->ShowFlags.BillboardSprites);
    ActualVisual->SetBoolField(TEXT("show_flag_static_meshes"), CaptureComponent->ShowFlags.StaticMeshes);
    ActualVisual->SetBoolField(TEXT("show_flag_atmosphere"), CaptureComponent->ShowFlags.Atmosphere);
    ActualVisual->SetBoolField(TEXT("show_flag_fog"), CaptureComponent->ShowFlags.Fog);
    ActualVisual->SetBoolField(TEXT("show_flag_cloud"), CaptureComponent->ShowFlags.Cloud);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    ActualVisual->SetBoolField(TEXT("show_flag_post_processing"), CaptureComponent->ShowFlags.PostProcessing);

    const UPackage* Package = NiagaraSystem->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : NiagaraSystem->GetPathName();
    int32 RenderedFrameCount = 0;
    int32 UsefulFrameCount = 0;
    int32 MotionPairCount = 0;
    int32 MaxTotalParticleCount = 0;
    double MaxChangedPixelFraction = 0.0;
    double MaxMeanAbsLumaDelta = 0.0;
    int64 MaxMagentaPixelCount = 0;
    double MaxMagentaBrightPixelFraction = 0.0;
    FImage PreviousFrame;
    bool bHasPreviousFrame = false;

    for (int32 SampleIndex = 0; SampleIndex < 3; ++SampleIndex)
    {
        const double SampleTimeSeconds = FirstSampleTime + static_cast<double>(SampleIndex) * FrameDelta;
        if (!DriveNiagaraToTime(SampleTimeSeconds, FrameDelta))
        {
            return Fail(FString::Printf(TEXT("Failed to drive Niagara component to sample frame %d at %.6fs"), SampleIndex, SampleTimeSeconds));
        }

        FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(static_cast<float>(SampleTimeSeconds), static_cast<float>(FrameDelta)), GMaxRHIFeatureLevel);
        Canvas.Clear(FLinearColor(0.012f, 0.012f, 0.012f, 1.0f));
        Canvas.Flush_GameThread();
        CaptureComponent->CaptureScene();
        FlushRenderingCommands();

        FImage Raster;
        FString ReadError;
        if (!ReadCaptureRaster(Raster, ReadError))
        {
            return Fail(ReadError.IsEmpty()
                ? FString::Printf(TEXT("Scene capture did not return readable pixels for Niagara sample frame %d"), SampleIndex)
                : ReadError);
        }

        TSharedRef<FJsonObject> FrameImage = CodexBuildImageRecord(TEXT("niagara_lit_preview_scene_frame"), AssetPathText, FString::Printf(TEXT("sample_%02d_24fps"), SampleIndex));
        FrameImage->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
        FrameImage->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D"));
        FrameImage->SetStringField(TEXT("source"), TEXT("Niagara editor-style preview scene capture of a transient real UNiagaraComponent at an explicit 24fps sample time"));
        FrameImage->SetBoolField(TEXT("uses_real_niagara_component"), true);
        FrameImage->SetBoolField(TEXT("uses_scene_capture_component"), true);
        FrameImage->SetBoolField(TEXT("uses_scene_view_family"), false);
        FrameImage->SetBoolField(TEXT("uses_lit_editor_renderer"), true);
        FrameImage->SetBoolField(TEXT("dynamic_data_marked_after_tick"), true);
        FrameImage->SetStringField(TEXT("capture_source"), TEXT("SCS_FinalColorLDR"));
        FrameImage->SetStringField(TEXT("component_age_update_mode"), TEXT("DesiredAge"));
        FrameImage->SetStringField(TEXT("render_target_format"), TEXT("RTF_RGBA8_SRGB"));
        FrameImage->SetStringField(TEXT("render_target_pixel_format"), TEXT("PF_B8G8R8A8"));
        FrameImage->SetStringField(TEXT("engine_show_flags_profile"), TEXT("USceneCaptureComponent2D_default"));
        FrameImage->SetStringField(TEXT("primitive_render_mode"), TEXT("PRM_UseShowOnlyList"));
        FrameImage->SetBoolField(TEXT("show_only_preview_component"), true);
        FrameImage->SetBoolField(TEXT("show_flag_particles"), CaptureComponent->ShowFlags.Particles);
        FrameImage->SetBoolField(TEXT("show_flag_niagara"), CaptureComponent->ShowFlags.Niagara);
        FrameImage->SetBoolField(TEXT("show_flag_translucency"), CaptureComponent->ShowFlags.Translucency);
        FrameImage->SetBoolField(TEXT("show_flag_billboard_sprites"), CaptureComponent->ShowFlags.BillboardSprites);
        FrameImage->SetBoolField(TEXT("show_flag_static_meshes"), CaptureComponent->ShowFlags.StaticMeshes);
        FrameImage->SetBoolField(TEXT("show_flag_atmosphere"), CaptureComponent->ShowFlags.Atmosphere);
        FrameImage->SetBoolField(TEXT("show_flag_fog"), CaptureComponent->ShowFlags.Fog);
        FrameImage->SetBoolField(TEXT("show_flag_cloud"), CaptureComponent->ShowFlags.Cloud);
        FrameImage->SetBoolField(TEXT("show_flag_post_processing"), CaptureComponent->ShowFlags.PostProcessing);
        FrameImage->SetNumberField(TEXT("sample_index"), SampleIndex);
        FrameImage->SetNumberField(TEXT("sample_time_seconds"), SampleTimeSeconds);
        FrameImage->SetNumberField(TEXT("frame_rate"), FrameRate);
        FrameImage->SetBoolField(TEXT("component_registered"), PreviewComponent->IsRegistered());
        FrameImage->SetBoolField(TEXT("component_active"), PreviewComponent->IsActive());
        FrameImage->SetBoolField(TEXT("component_render_state_created"), PreviewComponent->IsRenderStateCreated());
        FrameImage->SetNumberField(TEXT("component_bounds_origin_x"), PreviewComponent->Bounds.Origin.X);
        FrameImage->SetNumberField(TEXT("component_bounds_origin_y"), PreviewComponent->Bounds.Origin.Y);
        FrameImage->SetNumberField(TEXT("component_bounds_origin_z"), PreviewComponent->Bounds.Origin.Z);
        FrameImage->SetNumberField(TEXT("component_bounds_sphere_radius"), PreviewComponent->Bounds.SphereRadius);

        int32 TotalParticleCount = 0;
        bool bControllerValid = false;
        bool bSystemInstanceValid = false;
        TArray<TSharedPtr<FJsonValue>> EmitterParticleCounts;
        if (FNiagaraSystemInstanceControllerPtr Controller = PreviewComponent->GetSystemInstanceController())
        {
            bControllerValid = Controller->IsValid();
            if (FNiagaraSystemInstance* SystemInstance = Controller->GetSoloSystemInstance())
            {
                bSystemInstanceValid = true;
                for (const FNiagaraEmitterInstanceRef& EmitterInstance : SystemInstance->GetEmitters())
                {
                    const int32 EmitterParticleCount = EmitterInstance->GetNumParticles();
                    TotalParticleCount += EmitterParticleCount;
                    TSharedRef<FJsonObject> CountObject = MakeShared<FJsonObject>();
                    CountObject->SetStringField(TEXT("emitter"), EmitterInstance->GetEmitterHandle().GetName().ToString());
                    CountObject->SetNumberField(TEXT("particle_count"), EmitterParticleCount);
                    CountObject->SetStringField(TEXT("execution_state"), UEnum::GetValueAsString(EmitterInstance->GetExecutionState()));
                    CountObject->SetStringField(TEXT("emitter_mode"), EmitterInstance->GetEmitterHandle().GetEmitterMode() == ENiagaraEmitterMode::Stateless ? TEXT("stateless") : TEXT("standard"));
                    EmitterParticleCounts.Add(ObjectValue(CountObject));
                }
            }
        }
        MaxTotalParticleCount = FMath::Max(MaxTotalParticleCount, TotalParticleCount);
        FrameImage->SetBoolField(TEXT("controller_valid"), bControllerValid);
        FrameImage->SetBoolField(TEXT("system_instance_valid"), bSystemInstanceValid);
        FrameImage->SetNumberField(TEXT("total_particle_count"), TotalParticleCount);
        FrameImage->SetArrayField(TEXT("emitter_particle_counts"), EmitterParticleCounts);

        const FString PngPath = FPaths::Combine(
            OutputDir,
            CodexSanitizeObservationFileName(PackageName + FString::Printf(TEXT("_niagara_lit_preview_scene_frame_%02d"), SampleIndex)) + TEXT(".png"));
        int64 Bytes = 0;
        FString Error;
        if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
        {
            FrameImage->SetStringField(TEXT("status"), TEXT("failed"));
            FrameImage->SetStringField(TEXT("reason"), Error);
            Images.Add(ObjectValue(FrameImage));
            return Fail(Error);
        }

        const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
        const FCodexImageBrightStats BrightStats = CodexMeasureImageBrightStats(Raster, BrightLumaThreshold);
        const FCodexImageMagentaStats MagentaStats = CodexMeasureImageMagentaStats(Raster, BrightLumaThreshold);
        const bool bUsefulFrame = BrightStats.BrightPixelCount >= MinimumBrightPixels
            && ColorStats.MaxLuma >= MinimumFrameMaxLuma
            && ColorStats.LumaStdDev >= MinimumFrameLumaStdDev;
        const bool bMagentaFrame = MagentaStats.MagentaPixelCount >= MinimumMagentaPixels
            && MagentaStats.MagentaBrightPixelFraction >= MinimumMagentaBrightPixelFraction;

        FrameImage->SetStringField(TEXT("status"), TEXT("rendered"));
        FrameImage->SetStringField(TEXT("path"), PngPath);
        FrameImage->SetNumberField(TEXT("width"), PreviewSize);
        FrameImage->SetNumberField(TEXT("height"), PreviewSize);
        FrameImage->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
        FrameImage->SetNumberField(TEXT("bright_pixel_count"), static_cast<double>(BrightStats.BrightPixelCount));
        FrameImage->SetNumberField(TEXT("bright_pixel_fraction"), BrightStats.BrightPixelFraction);
        FrameImage->SetBoolField(TEXT("useful_frame"), bUsefulFrame);
        FrameImage->SetBoolField(TEXT("magenta_visual_frame"), bMagentaFrame);
        CodexWriteImageColorStats(FrameImage, ColorStats);
        CodexWriteImageMagentaStats(FrameImage, MagentaStats);
        MaxMagentaPixelCount = FMath::Max(MaxMagentaPixelCount, MagentaStats.MagentaPixelCount);
        MaxMagentaBrightPixelFraction = FMath::Max(MaxMagentaBrightPixelFraction, MagentaStats.MagentaBrightPixelFraction);

        if (bHasPreviousFrame)
        {
            const FCodexImageDeltaStats DeltaStats = CodexMeasureImageDeltaStats(PreviousFrame, Raster, ChangedLumaThreshold);
            const bool bMotionPair = DeltaStats.ChangedPixelFraction >= MinimumChangedPixelFraction
                && DeltaStats.MeanAbsLumaDelta >= MinimumMeanAbsLumaDelta;
            FrameImage->SetNumberField(TEXT("changed_pixel_count_from_previous"), static_cast<double>(DeltaStats.ChangedPixelCount));
            FrameImage->SetNumberField(TEXT("changed_pixel_fraction_from_previous"), DeltaStats.ChangedPixelFraction);
            FrameImage->SetNumberField(TEXT("mean_abs_luma_delta_from_previous"), DeltaStats.MeanAbsLumaDelta);
            FrameImage->SetNumberField(TEXT("max_abs_luma_delta_from_previous"), DeltaStats.MaxAbsLumaDelta);
            FrameImage->SetBoolField(TEXT("motion_from_previous_passed"), bMotionPair);
            MaxChangedPixelFraction = FMath::Max(MaxChangedPixelFraction, DeltaStats.ChangedPixelFraction);
            MaxMeanAbsLumaDelta = FMath::Max(MaxMeanAbsLumaDelta, DeltaStats.MeanAbsLumaDelta);
            if (bMotionPair)
            {
                ++MotionPairCount;
            }
        }

        Images.Add(ObjectValue(FrameImage));
        ++RenderedFrameCount;
        if (bUsefulFrame)
        {
            ++UsefulFrameCount;
        }
        PreviousFrame = MoveTemp(Raster);
        bHasPreviousFrame = true;
    }

    ActualVisual->SetNumberField(TEXT("rendered_frame_count"), RenderedFrameCount);
    ActualVisual->SetNumberField(TEXT("useful_frame_count"), UsefulFrameCount);
    ActualVisual->SetNumberField(TEXT("motion_pair_count"), MotionPairCount);
    ActualVisual->SetNumberField(TEXT("max_total_particle_count"), MaxTotalParticleCount);
    ActualVisual->SetNumberField(TEXT("max_changed_pixel_fraction"), MaxChangedPixelFraction);
    ActualVisual->SetNumberField(TEXT("max_mean_abs_luma_delta"), MaxMeanAbsLumaDelta);
    ActualVisual->SetNumberField(TEXT("max_magenta_pixel_count"), static_cast<double>(MaxMagentaPixelCount));
    ActualVisual->SetNumberField(TEXT("max_magenta_bright_pixel_fraction"), MaxMagentaBrightPixelFraction);
    ActualVisual->SetNumberField(TEXT("min_bright_pixel_count"), static_cast<double>(MinimumBrightPixels));
    ActualVisual->SetNumberField(TEXT("min_changed_pixel_fraction"), MinimumChangedPixelFraction);
    ActualVisual->SetNumberField(TEXT("min_mean_abs_luma_delta"), MinimumMeanAbsLumaDelta);

    const bool bPassedVisualGate = RenderedFrameCount >= 3 && UsefulFrameCount >= 3 && MotionPairCount >= 1;
    const bool bPassedMagentaGate = !bRequiresMagentaVisual
        || (MaxMagentaPixelCount >= MinimumMagentaPixels && MaxMagentaBrightPixelFraction >= MinimumMagentaBrightPixelFraction);
    ActualVisual->SetBoolField(TEXT("passed_non_empty_motion_gate"), bPassedVisualGate);
    ActualVisual->SetBoolField(TEXT("passed_magenta_visual_gate"), bPassedMagentaGate);

    if (bPassedVisualGate && bPassedMagentaGate)
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), bPassedVisualGate
            ? TEXT("Niagara preview scene rendered and moved, but did not produce enough magenta-dominant pixels for a magenta-tagged effect")
            : TEXT("Niagara preview scene did not produce three useful rendered frames with at least one 24fps motion pair"));
    }
    return ActualVisual;
}

TSharedRef<FJsonObject> CodexRenderWidgetPreviewImage(UObject* Asset, const FString& OutputDir, const FIntPoint DrawSize, const FString& ViewName)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("widget_umg_render"), AssetPath, ViewName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Image->SetNumberField(TEXT("width"), DrawSize.X);
    Image->SetNumberField(TEXT("height"), DrawSize.Y);

    if (IsRunningCommandlet())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget Blueprint rendered previews require live UnrealEditor.exe runtime, not commandlet runtime"));
        return Image;
    }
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
    if (!FSlateApplication::IsInitialized())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Slate application is not initialized; Widget Blueprint rendered previews require an initialized Unreal Editor UI runtime"));
        return Image;
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* WidgetTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!WidgetTree || !WidgetTree->RootWidget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget tree root was unavailable"));
        return Image;
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    UUserWidget* Instance = nullptr;
    const bool bCanInstantiate = GeneratedClass
        && GeneratedClass->IsChildOf(UUserWidget::StaticClass())
        && EditorWorld != nullptr;
    if (bCanInstantiate)
    {
        Instance = CreateWidget<UUserWidget>(EditorWorld, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
        if (Instance)
        {
            Instance->AddToRoot();
        }
    }

    TSharedRef<SWidget> SlateWidget = Instance
        ? Instance->TakeWidget()
        : WidgetTree->RootWidget->TakeWidget();
    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    SlateWidget->SlatePrepass(1.0f);

    FWidgetRenderer WidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
    UTextureRenderTarget2D* RenderTarget = FWidgetRenderer::CreateTargetFor(RenderDrawSize, TF_Bilinear, true);
    if (!RenderTarget)
    {
        if (Instance)
        {
            Instance->RemoveFromRoot();
        }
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
    if (Instance)
    {
        Instance->RemoveFromRoot();
    }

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

    if (!CodexHasVisibleAlphaPixels(Raster))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer returned a fully transparent or empty image"));
        return Image;
    }

    const UPackage* Package = Asset->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Asset->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("widget_source"), Instance ? TEXT("generated_user_widget") : TEXT("widget_tree_root"));
    Image->SetStringField(TEXT("widget_tree"), WidgetTree->GetPathName());
    Image->SetStringField(TEXT("root_widget"), WidgetTree->RootWidget->GetPathName());
    Image->SetStringField(TEXT("generated_class"), GeneratedClass ? GeneratedClass->GetPathName() : FString());
    return Image;
}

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
    const float BoundWidgetRenderOpacity)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("widget_animation_state_render"), AssetPath, ViewName);
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Image->SetStringField(TEXT("state"), StateName);
    Image->SetStringField(TEXT("animation_name"), IsValid(Animation) ? Animation->GetName() : FString());
    Image->SetStringField(TEXT("bound_widget"), IsValid(BoundWidget) ? BoundWidget->GetName() : FString());
    Image->SetNumberField(TEXT("time_seconds"), TimeSeconds);
    Image->SetNumberField(TEXT("bound_widget_render_opacity"), BoundWidgetRenderOpacity);
    Image->SetNumberField(TEXT("width"), DrawSize.X);
    Image->SetNumberField(TEXT("height"), DrawSize.Y);

    if (OutputDir.IsEmpty())
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("No observation_output_dir was provided"));
        return Image;
    }
    if (!IsValid(Instance) || !IsValid(Animation))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("Widget instance or animation was invalid"));
        return Image;
    }

    const FVector2D RenderDrawSize(static_cast<double>(DrawSize.X), static_cast<double>(DrawSize.Y));
    SlateWidget->SlatePrepass(1.0f);

    FWidgetRenderer WidgetRenderer(/*bUseGammaCorrection*/ true, /*bInClearTarget*/ true);
    UTextureRenderTarget2D* RenderTarget = FWidgetRenderer::CreateTargetFor(RenderDrawSize, TF_Bilinear, true);
    if (!RenderTarget)
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer did not create a render target for animated widget state"));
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
        Image->SetStringField(TEXT("reason"), TEXT("Animated widget state pixels could not be read back from the render target"));
        return Image;
    }

    FImage Raster(DrawSize.X, DrawSize.Y, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> Pixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        Pixels[Index] = SurfacePixels[Index];
    }

    if (!CodexHasVisibleAlphaPixels(Raster))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), TEXT("FWidgetRenderer returned a fully transparent or empty animated widget state image"));
        return Image;
    }

    const UPackage* Package = Asset ? Asset->GetOutermost() : nullptr;
    const FString PackageName = Package ? Package->GetName() : AssetPath;
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_") + ViewName) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Error);
        return Image;
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));
    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetStringField(TEXT("widget_source"), TEXT("generated_user_widget"));
    Image->SetStringField(TEXT("generated_class"), Instance->GetClass() ? Instance->GetClass()->GetPathName() : FString());
    return Image;
}

TSharedRef<FJsonObject> CodexRunWidgetAnimationStateCheck(UObject* Asset, const FString& OutputDir, TArray<TSharedPtr<FJsonValue>>& OutImages)
{
    const FString AssetPath = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("status"), TEXT("failed"));
    Report->SetStringField(TEXT("asset_path"), AssetPath);
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("method"), TEXT("umg_widget_animation_render_opacity_time_sampling"));
    Report->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Report->SetBoolField(TEXT("uses_physical_input"), false);

    auto Fail = [&Report](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), Reason);
        return Report;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Widget animation state rendering requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(Asset))
    {
        return Fail(TEXT("Widget asset could not be loaded"));
    }
    if (!FSlateApplication::IsInitialized())
    {
        return Fail(TEXT("Slate application is not initialized; Widget animation state rendering requires an initialized Unreal Editor UI runtime"));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* ArchetypeTree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!ArchetypeTree || !ArchetypeTree->RootWidget)
    {
        return Fail(TEXT("Widget tree root was unavailable"));
    }
    if (!GeneratedClass || !GeneratedClass->IsChildOf(UUserWidget::StaticClass()))
    {
        return Fail(TEXT("Widget Blueprint generated class was unavailable or is not a UUserWidget class"));
    }

    TArray<UWidgetAnimation*> RuntimeAnimations;
    for (UWidgetAnimation* Animation : GeneratedClass->Animations)
    {
        if (IsValid(Animation))
        {
            RuntimeAnimations.Add(Animation);
        }
    }
    Report->SetNumberField(TEXT("animation_count"), RuntimeAnimations.Num());
    if (RuntimeAnimations.Num() == 0)
    {
        Report->SetStringField(TEXT("status"), TEXT("not_applicable"));
        Report->SetStringField(TEXT("reason"), TEXT("Widget Blueprint generated class has no runtime animations"));
        return Report;
    }

    UWidgetAnimation* SelectedAnimation = nullptr;
    UWidget* BoundWidget = nullptr;
    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!EditorWorld)
    {
        return Fail(TEXT("Editor world was unavailable for live Widget Blueprint animation instantiation"));
    }

    UUserWidget* Instance = CreateWidget<UUserWidget>(EditorWorld, const_cast<UWidgetBlueprintGeneratedClass*>(GeneratedClass));
    if (!Instance)
    {
        return Fail(TEXT("CreateWidget did not instantiate the animated Widget Blueprint"));
    }
    Instance->AddToRoot();
    ON_SCOPE_EXIT
    {
        if (Instance)
        {
            Instance->StopAllAnimations();
            Instance->RemoveFromRoot();
        }
    };

    TSharedRef<SWidget> RootSlateWidget = Instance->TakeWidget();
    if (!Instance->WidgetTree || !Instance->WidgetTree->RootWidget)
    {
        return Fail(TEXT("Instantiated animated Widget Blueprint has no runtime widget tree root"));
    }

    for (UWidgetAnimation* Animation : RuntimeAnimations)
    {
        if (!IsValid(Animation) || Animation->GetBindings().Num() == 0 || Animation->GetEndTime() <= Animation->GetStartTime())
        {
            continue;
        }
        for (const FWidgetAnimationBinding& Binding : Animation->GetBindings())
        {
            UWidget* Candidate = Instance->WidgetTree->FindWidget(Binding.WidgetName);
            if (IsValid(Candidate))
            {
                SelectedAnimation = Animation;
                BoundWidget = Candidate;
                break;
            }
        }
        if (SelectedAnimation)
        {
            break;
        }
    }

    if (!IsValid(SelectedAnimation) || !IsValid(BoundWidget))
    {
        return Fail(TEXT("No runtime Widget animation had a positive duration and a resolvable bound widget"));
    }

    Report->SetStringField(TEXT("animation_name"), SelectedAnimation->GetName());
    Report->SetStringField(TEXT("animation_path"), SelectedAnimation->GetPathName());
    Report->SetStringField(TEXT("bound_widget"), BoundWidget->GetName());
    Report->SetStringField(TEXT("bound_widget_path"), BoundWidget->GetPathName());
    Report->SetNumberField(TEXT("start_time_seconds"), SelectedAnimation->GetStartTime());
    Report->SetNumberField(TEXT("end_time_seconds"), SelectedAnimation->GetEndTime());

    struct FAnimationSample
    {
        const TCHAR* Name;
        float TimeSeconds;
    };

    const float StartTime = SelectedAnimation->GetStartTime();
    const float EndTime = SelectedAnimation->GetEndTime();
    const float MidTime = (StartTime + EndTime) * 0.5f;
    const FAnimationSample Samples[] = {
        { TEXT("start"), StartTime },
        { TEXT("mid"), MidTime },
        { TEXT("end"), EndTime }
    };

    TArray<TSharedPtr<FJsonValue>> SampleObjects;
    int32 RenderedStateCount = 0;
    float StartOpacity = 0.0f;
    float MidOpacity = 0.0f;
    float EndOpacity = 0.0f;

    for (int32 SampleIndex = 0; SampleIndex < UE_ARRAY_COUNT(Samples); ++SampleIndex)
    {
        const FAnimationSample& Sample = Samples[SampleIndex];
        Instance->StopAllAnimations();
        Instance->FlushAnimations();
        Instance->PlayAnimation(SelectedAnimation, Sample.TimeSeconds, 1, EUMGSequencePlayMode::Forward, 1.0f, false);
        Instance->FlushAnimations();
        RootSlateWidget->SlatePrepass(1.0f);

        const float Opacity = BoundWidget->GetRenderOpacity();
        if (SampleIndex == 0)
        {
            StartOpacity = Opacity;
        }
        else if (SampleIndex == 1)
        {
            MidOpacity = Opacity;
        }
        else
        {
            EndOpacity = Opacity;
        }

        TSharedRef<FJsonObject> SampleObject = MakeShared<FJsonObject>();
        SampleObject->SetStringField(TEXT("state"), Sample.Name);
        SampleObject->SetNumberField(TEXT("time_seconds"), Sample.TimeSeconds);
        SampleObject->SetNumberField(TEXT("bound_widget_render_opacity"), Opacity);
        SampleObjects.Add(ObjectValue(SampleObject));

        const FString ViewName = FString::Printf(TEXT("animation_%s_%s"), *SelectedAnimation->GetName(), Sample.Name);
        TSharedRef<FJsonObject> Image = CodexRenderWidgetAnimationFrameImage(
            Asset,
            OutputDir,
            Instance,
            RootSlateWidget,
            FIntPoint(1280, 720),
            ViewName,
            Sample.Name,
            SelectedAnimation,
            BoundWidget,
            Sample.TimeSeconds,
            Opacity);
        FString ImageStatus;
        if (Image->TryGetStringField(TEXT("status"), ImageStatus) && ImageStatus == TEXT("rendered"))
        {
            ++RenderedStateCount;
        }
        OutImages.Add(ObjectValue(Image));
    }

    const bool bOpacityChangedAtMid = FMath::Abs(StartOpacity - MidOpacity) > 0.05f
        || FMath::Abs(EndOpacity - MidOpacity) > 0.05f;
    Report->SetArrayField(TEXT("samples"), SampleObjects);
    Report->SetNumberField(TEXT("rendered_state_count"), RenderedStateCount);
    Report->SetNumberField(TEXT("expected_state_count"), UE_ARRAY_COUNT(Samples));
    Report->SetNumberField(TEXT("start_render_opacity"), StartOpacity);
    Report->SetNumberField(TEXT("mid_render_opacity"), MidOpacity);
    Report->SetNumberField(TEXT("end_render_opacity"), EndOpacity);
    Report->SetBoolField(TEXT("opacity_changed_at_mid"), bOpacityChangedAtMid);
    Report->SetStringField(TEXT("coverage_note"), TEXT("Instantiates the Widget Blueprint in live UnrealEditor.exe, plays the generated UWidgetAnimation, seeks start/mid/end time, checks the bound widget RenderOpacity, and renders each state through FWidgetRenderer."));

    if (RenderedStateCount == UE_ARRAY_COUNT(Samples) && bOpacityChangedAtMid)
    {
        Report->SetStringField(TEXT("status"), TEXT("checked"));
    }
    else
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        Report->SetStringField(TEXT("reason"), RenderedStateCount != UE_ARRAY_COUNT(Samples)
            ? TEXT("One or more animated widget state renders failed")
            : TEXT("Animation playback did not change the bound widget RenderOpacity at the sampled mid state"));
    }
    return Report;
}

void AddWidgetBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* Tree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!Tree)
    {
        SetUnknownField(Object, TEXT("widget_tree"), TEXT("Widget blueprint generated class or widget tree archetype was unavailable"));
        SetUnknownField(Object, TEXT("anchors"), TEXT("Widget tree was unavailable for static layout inspection"));
        SetUnknownField(Object, TEXT("resolutions"), TEXT("Widget tree was unavailable for static resolution inspection"));
        SetUnknownField(Object, TEXT("clipping"), TEXT("Widget tree was unavailable for clipping inspection"));
        SetUnknownField(Object, TEXT("readability"), TEXT("Widget tree was unavailable for text readability inspection"));
        SetUnknownField(Object, TEXT("controller_navigation"), TEXT("Widget tree was unavailable for navigation inspection"));
        SetUnknownField(Object, TEXT("menu_animations"), TEXT("Widget tree was unavailable for animation inspection"));
        return;
    }

    TArray<UWidget*> Widgets;
    Tree->GetAllWidgets(Widgets);

    TArray<TSharedPtr<FJsonValue>> WidgetItems;
    TArray<TSharedPtr<FJsonValue>> AnchorSamples;
    TArray<TSharedPtr<FJsonValue>> AnchorViolations;
    TArray<TSharedPtr<FJsonValue>> ClippingItems;
    TArray<TSharedPtr<FJsonValue>> TextItems;
    TArray<TSharedPtr<FJsonValue>> NavigationItems;
    int32 CanvasSlotCount = 0;
    int32 InvalidAnchorCount = 0;
    int32 ExplicitClipCount = 0;
    int32 TextWidgetCount = 0;
    int32 VisibleTextWidgetCount = 0;
    int32 EmptyVisibleTextCount = 0;
    int32 WidgetsWithNavigation = 0;
    int32 ExplicitNavigationRuleCount = 0;
    int32 FocusableWidgetCount = 0;
    int32 FocusableWithExplicitNavigationCount = 0;
    int32 FocusableWithoutExplicitNavigationCount = 0;

    for (UWidget* Widget : Widgets)
    {
        if (!IsValid(Widget))
        {
            continue;
        }

        TSharedRef<FJsonObject> WidgetObject = MakeShared<FJsonObject>();
        WidgetObject->SetStringField(TEXT("name"), Widget->GetName());
        WidgetObject->SetStringField(TEXT("path"), Widget->GetPathName());
        WidgetObject->SetStringField(TEXT("class"), Widget->GetClass() ? Widget->GetClass()->GetName() : FString());
        WidgetObject->SetStringField(TEXT("visibility"), EnumToString(Widget->GetVisibility()));
        WidgetObject->SetStringField(TEXT("clipping"), EnumToString(Widget->GetClipping()));
        WidgetObject->SetStringField(TEXT("slot_class"), Widget->Slot ? Widget->Slot->GetClass()->GetName() : FString());

        bool bSupportsFocus = false;
        bool bIsFocusable = false;
        if (const UButton* Button = Cast<UButton>(Widget))
        {
            bSupportsFocus = true;
            bIsFocusable = Button->GetIsFocusable();
        }
        WidgetObject->SetBoolField(TEXT("supports_focus"), bSupportsFocus);
        WidgetObject->SetBoolField(TEXT("is_focusable"), bIsFocusable);
        WidgetItems.Add(ObjectValue(WidgetObject));

        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            ++CanvasSlotCount;
            const FAnchors Anchors = CanvasSlot->GetAnchors();
            const bool bFinite = IsFiniteVector2D(Anchors.Minimum) && IsFiniteVector2D(Anchors.Maximum);
            const bool bOrdered = Anchors.Minimum.X <= Anchors.Maximum.X && Anchors.Minimum.Y <= Anchors.Maximum.Y;
            const bool bNormalized = Anchors.Minimum.X >= 0.0 && Anchors.Minimum.Y >= 0.0 && Anchors.Maximum.X <= 1.0 && Anchors.Maximum.Y <= 1.0;

            TSharedRef<FJsonObject> AnchorObject = MakeShared<FJsonObject>();
            AnchorObject->SetStringField(TEXT("widget"), Widget->GetName());
            AnchorObject->SetObjectField(TEXT("minimum"), Vector2DObject(Anchors.Minimum));
            AnchorObject->SetObjectField(TEXT("maximum"), Vector2DObject(Anchors.Maximum));
            AnchorObject->SetBoolField(TEXT("finite"), bFinite);
            AnchorObject->SetBoolField(TEXT("ordered"), bOrdered);
            AnchorObject->SetBoolField(TEXT("normalized"), bNormalized);
            AnchorSamples.Add(ObjectValue(AnchorObject));

            if (!bFinite || !bOrdered || !bNormalized)
            {
                ++InvalidAnchorCount;
                AnchorViolations.Add(ObjectValue(AnchorObject));
            }
        }

        const EWidgetClipping Clipping = Widget->GetClipping();
        if (Clipping != EWidgetClipping::Inherit)
        {
            ++ExplicitClipCount;
        }
        TSharedRef<FJsonObject> ClipObject = MakeShared<FJsonObject>();
        ClipObject->SetStringField(TEXT("widget"), Widget->GetName());
        ClipObject->SetStringField(TEXT("mode"), EnumToString(Clipping));
        ClippingItems.Add(ObjectValue(ClipObject));

        FString TextValue;
        if (TryExportPropertyText(Widget, TEXT("Text"), TextValue))
        {
            ++TextWidgetCount;
            const bool bVisible = Widget->GetVisibility() == ESlateVisibility::Visible;
            const bool bEmpty = TextValue.TrimStartAndEnd().IsEmpty();
            if (bVisible)
            {
                ++VisibleTextWidgetCount;
                if (bEmpty)
                {
                    ++EmptyVisibleTextCount;
                }
            }
            TSharedRef<FJsonObject> TextObject = MakeShared<FJsonObject>();
            TextObject->SetStringField(TEXT("widget"), Widget->GetName());
            TextObject->SetStringField(TEXT("class"), Widget->GetClass() ? Widget->GetClass()->GetName() : FString());
            TextObject->SetBoolField(TEXT("visible"), bVisible);
            TextObject->SetBoolField(TEXT("empty"), bEmpty);
            TextObject->SetNumberField(TEXT("character_count"), TextValue.Len());
            TextItems.Add(ObjectValue(TextObject));
        }

        int32 WidgetExplicitRuleCount = 0;
        if (const UWidgetNavigation* Navigation = Widget->Navigation)
        {
            ++WidgetsWithNavigation;
            TArray<TSharedPtr<FJsonValue>> Rules;
            const int32 ExplicitBefore = ExplicitNavigationRuleCount;
            AddWidgetNavigationRule(TEXT("up"), Navigation->Up, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("down"), Navigation->Down, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("left"), Navigation->Left, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("right"), Navigation->Right, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("next"), Navigation->Next, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("previous"), Navigation->Previous, Rules, ExplicitNavigationRuleCount);
            WidgetExplicitRuleCount = ExplicitNavigationRuleCount - ExplicitBefore;

            TSharedRef<FJsonObject> NavigationObject = MakeShared<FJsonObject>();
            NavigationObject->SetStringField(TEXT("widget"), Widget->GetName());
            NavigationObject->SetBoolField(TEXT("supports_focus"), bSupportsFocus);
            NavigationObject->SetBoolField(TEXT("is_focusable"), bIsFocusable);
            NavigationObject->SetBoolField(TEXT("default_navigation"), Navigation->IsDefaultNavigation());
            NavigationObject->SetNumberField(TEXT("explicit_rule_count"), WidgetExplicitRuleCount);
            NavigationObject->SetArrayField(TEXT("rules"), Rules);
            NavigationItems.Add(ObjectValue(NavigationObject));
        }
        else if (bIsFocusable)
        {
            TSharedRef<FJsonObject> NavigationObject = MakeShared<FJsonObject>();
            NavigationObject->SetStringField(TEXT("widget"), Widget->GetName());
            NavigationObject->SetBoolField(TEXT("supports_focus"), bSupportsFocus);
            NavigationObject->SetBoolField(TEXT("is_focusable"), bIsFocusable);
            NavigationObject->SetBoolField(TEXT("default_navigation"), true);
            NavigationObject->SetNumberField(TEXT("explicit_rule_count"), 0);
            NavigationObject->SetArrayField(TEXT("rules"), TArray<TSharedPtr<FJsonValue>>());
            NavigationItems.Add(ObjectValue(NavigationObject));
        }

        if (bIsFocusable)
        {
            ++FocusableWidgetCount;
            if (WidgetExplicitRuleCount > 0)
            {
                ++FocusableWithExplicitNavigationCount;
            }
            else
            {
                ++FocusableWithoutExplicitNavigationCount;
            }
        }
    }

    TSharedRef<FJsonObject> RootObject = MakeShared<FJsonObject>();
    if (Tree->RootWidget)
    {
        RootObject->SetStringField(TEXT("name"), Tree->RootWidget->GetName());
        RootObject->SetStringField(TEXT("path"), Tree->RootWidget->GetPathName());
        RootObject->SetStringField(TEXT("class"), Tree->RootWidget->GetClass() ? Tree->RootWidget->GetClass()->GetName() : FString());
    }

    TSharedRef<FJsonObject> WidgetTree = MakeShared<FJsonObject>();
    WidgetTree->SetStringField(TEXT("status"), TEXT("checked"));
    WidgetTree->SetStringField(
        TEXT("source"),
        Tree->GetOuter() == Asset ? TEXT("UBaseWidgetBlueprint::WidgetTree") : TEXT("UWidgetBlueprintGeneratedClass::GetWidgetTreeArchetype")
    );
    WidgetTree->SetStringField(TEXT("generated_class"), GeneratedClass->GetPathName());
    WidgetTree->SetNumberField(TEXT("widget_count"), Widgets.Num());
    WidgetTree->SetObjectField(TEXT("root_widget"), RootObject);
    WidgetTree->SetArrayField(TEXT("widgets"), WidgetItems);
    Object->SetObjectField(TEXT("widget_tree"), WidgetTree);

    TSharedRef<FJsonObject> Anchors = MakeShared<FJsonObject>();
    Anchors->SetStringField(TEXT("status"), InvalidAnchorCount == 0 ? TEXT("checked") : TEXT("failed"));
    Anchors->SetStringField(TEXT("method"), TEXT("canvas_slot_anchor_static_sanity"));
    Anchors->SetNumberField(TEXT("checked_widget_count"), Widgets.Num());
    Anchors->SetNumberField(TEXT("canvas_slot_count"), CanvasSlotCount);
    Anchors->SetNumberField(TEXT("violation_count"), InvalidAnchorCount);
    Anchors->SetArrayField(TEXT("samples"), AnchorSamples);
    Anchors->SetArrayField(TEXT("violations"), AnchorViolations);
    Object->SetObjectField(TEXT("anchors"), Anchors);

    TArray<TSharedPtr<FJsonValue>> ResolutionItems;
    const TArray<FIntPoint> Viewports = {
        FIntPoint(1280, 720),
        FIntPoint(1920, 1080),
        FIntPoint(2560, 1440)
    };
    for (const FIntPoint& Viewport : Viewports)
    {
        TSharedRef<FJsonObject> Resolution = MakeShared<FJsonObject>();
        Resolution->SetNumberField(TEXT("width"), Viewport.X);
        Resolution->SetNumberField(TEXT("height"), Viewport.Y);
        Resolution->SetStringField(TEXT("status"), InvalidAnchorCount == 0 ? TEXT("checked") : TEXT("failed"));
        Resolution->SetNumberField(TEXT("anchor_violation_count"), InvalidAnchorCount);
        ResolutionItems.Add(ObjectValue(Resolution));
    }
    TSharedRef<FJsonObject> Resolutions = MakeShared<FJsonObject>();
    Resolutions->SetStringField(TEXT("status"), InvalidAnchorCount == 0 ? TEXT("checked") : TEXT("failed"));
    Resolutions->SetStringField(TEXT("method"), TEXT("static_anchor_sanity_scan_across_viewport_sizes"));
    Resolutions->SetBoolField(TEXT("rendering_performed"), false);
    Resolutions->SetStringField(TEXT("coverage_note"), TEXT("Deterministic design-time layout scan over widget tree anchors; this is not a rendered pixel validation."));
    Resolutions->SetArrayField(TEXT("viewports"), ResolutionItems);
    Object->SetObjectField(TEXT("resolutions"), Resolutions);

    TSharedRef<FJsonObject> Clipping = MakeShared<FJsonObject>();
    Clipping->SetStringField(TEXT("status"), TEXT("checked"));
    Clipping->SetStringField(TEXT("method"), TEXT("widget_tree_clipping_property_scan"));
    Clipping->SetNumberField(TEXT("widget_count"), Widgets.Num());
    Clipping->SetNumberField(TEXT("explicit_clip_count"), ExplicitClipCount);
    Clipping->SetArrayField(TEXT("widgets"), ClippingItems);
    Object->SetObjectField(TEXT("clipping"), Clipping);

    TSharedRef<FJsonObject> Readability = MakeShared<FJsonObject>();
    Readability->SetStringField(TEXT("status"), EmptyVisibleTextCount == 0 ? TEXT("checked") : TEXT("failed"));
    Readability->SetStringField(TEXT("method"), TEXT("static_visible_text_property_scan"));
    Readability->SetNumberField(TEXT("text_widget_count"), TextWidgetCount);
    Readability->SetNumberField(TEXT("visible_text_widget_count"), VisibleTextWidgetCount);
    Readability->SetNumberField(TEXT("empty_visible_text_count"), EmptyVisibleTextCount);
    Readability->SetArrayField(TEXT("text_widgets"), TextItems);
    Readability->SetStringField(TEXT("coverage_note"), TEXT("Checks visible text properties in the widget blueprint tree; font rendering and contrast require a later rendered harness."));
    Object->SetObjectField(TEXT("readability"), Readability);

    const bool bFocusableNavigationMissing = FocusableWidgetCount > 1 && FocusableWithoutExplicitNavigationCount > 0;
    TSharedRef<FJsonObject> Navigation = MakeShared<FJsonObject>();
    Navigation->SetStringField(TEXT("status"), bFocusableNavigationMissing ? TEXT("checked_with_warnings") : TEXT("checked"));
    Navigation->SetStringField(TEXT("method"), TEXT("widget_navigation_rule_static_scan"));
    Navigation->SetNumberField(TEXT("widget_count"), Widgets.Num());
    Navigation->SetNumberField(TEXT("widgets_with_navigation"), WidgetsWithNavigation);
    Navigation->SetNumberField(TEXT("explicit_rule_count"), ExplicitNavigationRuleCount);
    Navigation->SetNumberField(TEXT("focusable_widget_count"), FocusableWidgetCount);
    Navigation->SetNumberField(TEXT("focusable_with_explicit_navigation_count"), FocusableWithExplicitNavigationCount);
    Navigation->SetNumberField(TEXT("focusable_without_explicit_navigation_count"), FocusableWithoutExplicitNavigationCount);
    Navigation->SetArrayField(TEXT("widgets"), NavigationItems);
    Navigation->SetStringField(TEXT("coverage_note"), TEXT("Static navigation-rule inspection over focusable UMG buttons; live controller traversal is verified during live editor widget observation through a registered Slate virtual window."));
    Object->SetObjectField(TEXT("controller_navigation"), Navigation);
    Object->SetObjectField(TEXT("menu_animations"), BuildWidgetMenuAnimationQuality(Asset, GeneratedClass));
}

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
    const FString& Operation = FString())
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

void CodexConnectMaterialProperty(UMaterial* Material, const EMaterialProperty Property, UMaterialExpression* Expression, const int32 OutputIndex = 0)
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

void CodexFinalizeMaterialEdit(UMaterial* Material)
{
    if (!Material)
    {
        return;
    }

    UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
    UMaterialEditingLibrary::RecompileMaterial(Material);
    Material->BuildEditorParameterList();
    Material->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
    FAssetCompilingManager::Get().FinishAllCompilation();
    Material->MarkPackageDirty();
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->MarkPackageDirty();
    }

    FPropertyChangedEvent PropertyChangedEvent(nullptr);
    Material->PostEditChangeProperty(PropertyChangedEvent);
    Material->PostEditChange();
}

bool CodexTryParseMaterialBlendMode(FString Value, EBlendMode& OutBlendMode)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value == TEXT("opaque"))
    {
        OutBlendMode = BLEND_Opaque;
        return true;
    }
    if (Value == TEXT("masked") || Value == TEXT("mask"))
    {
        OutBlendMode = BLEND_Masked;
        return true;
    }
    if (Value == TEXT("translucent") || Value == TEXT("transparency"))
    {
        OutBlendMode = BLEND_Translucent;
        return true;
    }
    if (Value == TEXT("additive") || Value == TEXT("add"))
    {
        OutBlendMode = BLEND_Additive;
        return true;
    }
    return false;
}

bool CodexTryParseMaterialShadingModel(FString Value, EMaterialShadingModel& OutShadingModel)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value.IsEmpty() || Value == TEXT("default-lit") || Value == TEXT("lit"))
    {
        OutShadingModel = MSM_DefaultLit;
        return true;
    }
    if (Value == TEXT("unlit"))
    {
        OutShadingModel = MSM_Unlit;
        return true;
    }
    return false;
}

bool CodexTryParseMaterialFunctionKind(FString Value, FString& OutKind)
{
    Value.TrimStartAndEndInline();
    Value.ToLowerInline();
    Value.ReplaceInline(TEXT("_"), TEXT("-"));
    if (Value.IsEmpty() || Value == TEXT("default") || Value == TEXT("regular") || Value == TEXT("function"))
    {
        OutKind = TEXT("default");
        return true;
    }
    if (Value == TEXT("layer") || Value == TEXT("material-layer"))
    {
        OutKind = TEXT("material-layer");
        return true;
    }
    if (Value == TEXT("blend") || Value == TEXT("layer-blend") || Value == TEXT("material-layer-blend"))
    {
        OutKind = TEXT("material-layer-blend");
        return true;
    }
    return false;
}

UMaterialExpressionVectorParameter* CodexAddFunctionVectorParameterExpression(UMaterialFunction* Function, const FName ParameterName, const FLinearColor Value, const int32 X, const int32 Y)
{
    UMaterialExpressionVectorParameter* Expression = Cast<UMaterialExpressionVectorParameter>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionVectorParameter::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->UpdateMaterialExpressionGuid(true, true);
    return Expression;
}

UMaterialExpressionScalarParameter* CodexAddFunctionScalarParameterExpression(UMaterialFunction* Function, const FName ParameterName, const float Value, const int32 X, const int32 Y)
{
    UMaterialExpressionScalarParameter* Expression = Cast<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionScalarParameter::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->ParameterName = ParameterName;
    Expression->DefaultValue = Value;
    Expression->UpdateMaterialExpressionGuid(true, true);
    return Expression;
}

UMaterialExpressionFunctionInput* CodexAddFunctionInputExpression(
    UMaterialFunction* Function,
    const FName InputName,
    const EFunctionInputType InputType,
    const FVector4f PreviewValue,
    const int32 SortPriority,
    const EBlendInputRelevance BlendInputRelevance,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionFunctionInput* Expression = Cast<UMaterialExpressionFunctionInput>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionFunctionInput::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->InputName = InputName;
    Expression->InputType = InputType;
    Expression->PreviewValue = PreviewValue;
    Expression->bUsePreviewValueAsDefault = true;
    Expression->SortPriority = SortPriority;
    Expression->BlendInputRelevance = BlendInputRelevance;
    Expression->ConditionallyGenerateId(true);
#if WITH_EDITOR
    Expression->ValidateName();
#endif
    return Expression;
}

UMaterialExpressionFunctionOutput* CodexAddFunctionOutputExpression(
    UMaterialFunction* Function,
    const FName OutputName,
    const int32 SortPriority,
    const int32 X,
    const int32 Y)
{
    UMaterialExpressionFunctionOutput* Expression = Cast<UMaterialExpressionFunctionOutput>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionFunctionOutput::StaticClass(), X, Y));
    if (!Expression)
    {
        return nullptr;
    }
    Expression->OutputName = OutputName;
    Expression->SortPriority = SortPriority;
    Expression->ConditionallyGenerateId(true);
#if WITH_EDITOR
    Expression->ValidateName();
#endif
    return Expression;
}

UMaterialExpressionMultiply* CodexAddFunctionMultiplyExpression(UMaterialFunction* Function, const int32 X, const int32 Y)
{
    return Cast<UMaterialExpressionMultiply>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionMultiply::StaticClass(), X, Y));
}

bool CodexSetDeprecatedObjectArrayProperty(
    UObject* Owner,
    const FName PropertyName,
    const TArray<UObject*>& Objects,
    FString& OutFailureReason)
{
    if (!Owner)
    {
        OutFailureReason = FString::Printf(TEXT("Cannot mirror %s because the owning object is invalid"), *PropertyName.ToString());
        return false;
    }

    FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Owner->GetClass(), PropertyName);
    if (!ArrayProperty)
    {
        OutFailureReason = FString::Printf(TEXT("Required reflected array property %s was not found on %s"), *PropertyName.ToString(), *Owner->GetClass()->GetName());
        return false;
    }

    FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(ArrayProperty->Inner);
    if (!ObjectProperty || !ObjectProperty->PropertyClass)
    {
        OutFailureReason = FString::Printf(TEXT("Reflected array property %s is not an object-reference array"), *PropertyName.ToString());
        return false;
    }

    for (UObject* Object : Objects)
    {
        if (Object && !Object->IsA(ObjectProperty->PropertyClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("Cannot mirror %s into %s because %s is not a %s"),
                *Object->GetName(),
                *PropertyName.ToString(),
                *Object->GetClass()->GetName(),
                *ObjectProperty->PropertyClass->GetName());
            return false;
        }
    }

    void* ArrayValue = ArrayProperty->ContainerPtrToValuePtr<void>(Owner);
    FScriptArrayHelper ArrayHelper(ArrayProperty, ArrayValue);
    ArrayHelper.EmptyAndAddValues(Objects.Num());
    for (int32 Index = 0; Index < Objects.Num(); ++Index)
    {
        ObjectProperty->SetObjectPropertyValue(ArrayHelper.GetRawPtr(Index), Objects[Index]);
    }
    Owner->MarkPackageDirty();
    return true;
}

void CodexAssignMaterialFunctionExpressionOwners(UMaterialFunction* Function)
{
    if (!Function)
    {
        return;
    }

    FMaterialExpressionCollection& Collection = Function->GetExpressionCollection();
    for (const TObjectPtr<UMaterialExpression>& Expression : Collection.Expressions)
    {
        if (!Expression)
        {
            continue;
        }

        Expression->Modify();
        Expression->Material = nullptr;
        Expression->Function = Function;
        Expression->ClearFlags(RF_Transient);
        Expression->SetFlags(RF_Transactional);
        Expression->MarkPackageDirty();
    }

    for (const TObjectPtr<UMaterialExpressionComment>& Comment : Collection.EditorComments)
    {
        if (!Comment)
        {
            continue;
        }

        Comment->Modify();
        Comment->Material = nullptr;
        Comment->Function = Function;
        Comment->ClearFlags(RF_Transient);
        Comment->SetFlags(RF_Transactional);
        Comment->MarkPackageDirty();
    }

    if (UMaterialFunctionEditorOnlyData* EditorOnly = Function->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        EditorOnly->MarkPackageDirty();
    }

    Function->MarkPackageDirty();
}

bool CodexMirrorMaterialFunctionGraphForPackageSave(UMaterialFunction* Function, FString& OutFailureReason)
{
    if (!Function)
    {
        OutFailureReason = TEXT("Cannot mirror material function graph because the function is invalid");
        return false;
    }

    CodexAssignMaterialFunctionExpressionOwners(Function);

    TArray<UObject*> Expressions;
    for (const TObjectPtr<UMaterialExpression>& Expression : Function->GetExpressionCollection().Expressions)
    {
        if (Expression)
        {
            Expression->SetFlags(RF_Transactional);
            Expression->MarkPackageDirty();
            Expressions.Add(Expression.Get());
        }
    }

    if (Expressions.Num() == 0)
    {
        OutFailureReason = TEXT("Cannot mirror material function graph because no function expressions were authored");
        return false;
    }

    if (!FindFProperty<FArrayProperty>(Function->GetClass(), TEXT("FunctionExpressions_DEPRECATED")))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Material function graph mirroring skipped: FunctionExpressions_DEPRECATED is not reflected on %s. Fresh reload validation must prove graph persistence."),
            *Function->GetClass()->GetName());
        return true;
    }

    if (!CodexSetDeprecatedObjectArrayProperty(Function, TEXT("FunctionExpressions_DEPRECATED"), Expressions, OutFailureReason))
    {
        return false;
    }

    TArray<UObject*> Comments;
    for (const TObjectPtr<UMaterialExpressionComment>& Comment : Function->GetExpressionCollection().EditorComments)
    {
        if (Comment)
        {
            Comment->SetFlags(RF_Transactional);
            Comment->MarkPackageDirty();
            Comments.Add(Comment.Get());
        }
    }

    if (!FindFProperty<FArrayProperty>(Function->GetClass(), TEXT("FunctionEditorComments_DEPRECATED")))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Material function editor-comment mirroring skipped: FunctionEditorComments_DEPRECATED is not reflected on %s."),
            *Function->GetClass()->GetName());
        return true;
    }

    if (!CodexSetDeprecatedObjectArrayProperty(Function, TEXT("FunctionEditorComments_DEPRECATED"), Comments, OutFailureReason))
    {
        return false;
    }

    return true;
}

bool CodexFinalizeMaterialFunctionEdit(UMaterialFunction* Function, FString& OutFailureReason)
{
    if (!Function)
    {
        OutFailureReason = TEXT("Cannot finalize material function because the function is invalid");
        return false;
    }

    CodexAssignMaterialFunctionExpressionOwners(Function);
    UMaterialEditingLibrary::LayoutMaterialFunctionExpressions(Function);
    UMaterialEditingLibrary::UpdateMaterialFunction(Function, nullptr);
    CodexAssignMaterialFunctionExpressionOwners(Function);
    Function->UpdateInputOutputTypes();
    Function->MarkPackageDirty();
    if (UMaterialFunctionEditorOnlyData* EditorOnly = Function->GetEditorOnlyData())
    {
        EditorOnly->MarkPackageDirty();
    }

    FPropertyChangedEvent PropertyChangedEvent(nullptr);
    Function->PostEditChangeProperty(PropertyChangedEvent);
    CodexAssignMaterialFunctionExpressionOwners(Function);
    return CodexMirrorMaterialFunctionGraphForPackageSave(Function, OutFailureReason);
}

bool CodexBuildDefaultMaterialFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor Tint,
    const double Scale,
    FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionFunctionInput* InputColor = CodexAddFunctionInputExpression(
        Function,
        TEXT("InputColor"),
        FunctionInput_Vector3,
        FVector4f(1.0f, 1.0f, 1.0f, 1.0f),
        0,
        EBlendInputRelevance::General,
        -760,
        -120);
    UMaterialExpressionVectorParameter* TintExpression = CodexAddFunctionVectorParameterExpression(Function, TEXT("Tint"), Tint, -760, 80);
    UMaterialExpressionScalarParameter* ScaleExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("Scale"), static_cast<float>(Scale), -760, 280);
    UMaterialExpressionMultiply* TintMultiply = CodexAddFunctionMultiplyExpression(Function, -380, -80);
    UMaterialExpressionMultiply* ScaleMultiply = CodexAddFunctionMultiplyExpression(Function, -120, 40);
    UMaterialExpressionFunctionOutput* OutputColor = CodexAddFunctionOutputExpression(Function, TEXT("OutColor"), 0, 180, 40);
    if (!InputColor || !TintExpression || !ScaleExpression || !TintMultiply || !ScaleMultiply || !OutputColor)
    {
        OutFailureReason = TEXT("Failed to create material function expressions for default function graph");
        return false;
    }

    InputColor->ConnectExpression(&TintMultiply->A, 0);
    TintExpression->ConnectExpression(&TintMultiply->B, 0);
    TintMultiply->ConnectExpression(&ScaleMultiply->A, 0);
    ScaleExpression->ConnectExpression(&ScaleMultiply->B, 0);
    ScaleMultiply->ConnectExpression(&OutputColor->A, 0);
    return true;
}

bool CodexBuildMaterialLayerFunctionGraph(
    UMaterialFunction* Function,
    const FLinearColor BaseColor,
    const double Roughness,
    const double Metallic,
    FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionVectorParameter* BaseColorExpression = CodexAddFunctionVectorParameterExpression(Function, TEXT("LayerBaseColor"), BaseColor, -760, -160);
    UMaterialExpressionScalarParameter* RoughnessExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("LayerRoughness"), static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)), -760, 40);
    UMaterialExpressionScalarParameter* MetallicExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("LayerMetallic"), static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0)), -760, 240);
    UMaterialExpressionMakeMaterialAttributes* MakeAttributes = Cast<UMaterialExpressionMakeMaterialAttributes>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionMakeMaterialAttributes::StaticClass(), -320, 40));
    UMaterialExpressionFunctionOutput* OutputAttributes = CodexAddFunctionOutputExpression(Function, TEXT("MaterialAttributes"), 0, 120, 40);
    if (!BaseColorExpression || !RoughnessExpression || !MetallicExpression || !MakeAttributes || !OutputAttributes)
    {
        OutFailureReason = TEXT("Failed to create material layer function expressions");
        return false;
    }

    BaseColorExpression->ConnectExpression(&MakeAttributes->BaseColor, 0);
    RoughnessExpression->ConnectExpression(&MakeAttributes->Roughness, 0);
    MetallicExpression->ConnectExpression(&MakeAttributes->Metallic, 0);
    MakeAttributes->ConnectExpression(&OutputAttributes->A, 0);
    return true;
}

bool CodexBuildMaterialLayerBlendFunctionGraph(UMaterialFunction* Function, const double Alpha, FString& OutFailureReason)
{
    UMaterialEditingLibrary::DeleteAllMaterialExpressionsInFunction(Function);

    UMaterialExpressionFunctionInput* BottomLayer = CodexAddFunctionInputExpression(
        Function,
        TEXT("Bottom Layer"),
        FunctionInput_MaterialAttributes,
        FVector4f(0.0f, 0.0f, 0.0f, 0.0f),
        0,
        EBlendInputRelevance::Bottom,
        -760,
        -120);
    UMaterialExpressionFunctionInput* TopLayer = CodexAddFunctionInputExpression(
        Function,
        TEXT("Top Layer"),
        FunctionInput_MaterialAttributes,
        FVector4f(0.0f, 0.0f, 0.0f, 0.0f),
        1,
        EBlendInputRelevance::Top,
        -760,
        80);
    UMaterialExpressionScalarParameter* AlphaExpression = CodexAddFunctionScalarParameterExpression(Function, TEXT("BlendAlpha"), static_cast<float>(FMath::Clamp(Alpha, 0.0, 1.0)), -760, 280);
    UMaterialExpressionBlendMaterialAttributes* BlendAttributes = Cast<UMaterialExpressionBlendMaterialAttributes>(
        UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, UMaterialExpressionBlendMaterialAttributes::StaticClass(), -300, 40));
    UMaterialExpressionFunctionOutput* OutputAttributes = CodexAddFunctionOutputExpression(Function, TEXT("MaterialAttributes"), 0, 140, 40);
    if (!BottomLayer || !TopLayer || !AlphaExpression || !BlendAttributes || !OutputAttributes)
    {
        OutFailureReason = TEXT("Failed to create material layer blend function expressions");
        return false;
    }

    BottomLayer->ConnectExpression(&BlendAttributes->A, 0);
    TopLayer->ConnectExpression(&BlendAttributes->B, 0);
    AlphaExpression->ConnectExpression(&BlendAttributes->Alpha, 0);
    BlendAttributes->ConnectExpression(&OutputAttributes->A, 0);
    return true;
}

UMaterialFunction* CodexAuthorMaterialFunctionAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString KindText = TEXT("default");
    Operation->TryGetStringField(TEXT("function_kind"), KindText);
    FString FunctionKind;
    if (!CodexTryParseMaterialFunctionKind(KindText, FunctionKind))
    {
        OutFailureReason = FString::Printf(TEXT("Unsupported material function kind: %s"), *KindText);
        return nullptr;
    }

    FLinearColor Tint = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
    if (Operation->HasField(TEXT("tint")) && !CodexTryReadLinearColorField(Operation, TEXT("tint"), Tint, OutFailureReason))
    {
        return nullptr;
    }
    FLinearColor LayerBaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !CodexTryReadLinearColorField(Operation, TEXT("base_color"), LayerBaseColor, OutFailureReason))
    {
        return nullptr;
    }
    double Scale = 1.0;
    Operation->TryGetNumberField(TEXT("scale"), Scale);
    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    double Alpha = 0.5;
    Operation->TryGetNumberField(TEXT("alpha"), Alpha);

    UClass* FunctionClass = UMaterialFunction::StaticClass();
    UFactory* Factory = NewObject<UMaterialFunctionFactoryNew>();
    if (FunctionKind == TEXT("material-layer"))
    {
        FunctionClass = UMaterialFunctionMaterialLayer::StaticClass();
        Factory = NewObject<UMaterialFunctionMaterialLayerFactory>();
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        FunctionClass = UMaterialFunctionMaterialLayerBlend::StaticClass();
        Factory = NewObject<UMaterialFunctionMaterialLayerBlendFactory>();
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, FunctionClass, Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!CodexMoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
        {
            return nullptr;
        }
        ExistingObject = nullptr;
    }

    UMaterialFunction* Function = Cast<UMaterialFunction>(ExistingObject);
    const bool bCreated = Function == nullptr;
    if (Function == nullptr)
    {
        FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
        UObject* CreatedAsset = AssetToolsModule.Get().CreateAsset(
            AssetName,
            FPackageName::GetLongPackagePath(PackageName),
            FunctionClass,
            Factory);
        Function = Cast<UMaterialFunction>(CreatedAsset);
        if (!Function)
        {
            Function = Cast<UMaterialFunction>(Factory->FactoryCreateNew(
                FunctionClass,
                Package,
                FName(*AssetName),
                RF_Public | RF_Standalone | RF_Transactional,
                nullptr,
                GWarn));
        }
    }

    if (!IsValid(Function))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create material function: %s"), *AssetPathText);
        return nullptr;
    }

    Function->Modify();
    Function->PreEditChange(nullptr);
    Function->Description = TEXT("Codex-authored material function smoke asset");
    Function->UserExposedCaption = AssetName;
    Function->bExposeToLibrary = true;
    if (FunctionKind == TEXT("material-layer"))
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::MaterialLayer);
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::MaterialLayerBlend);
    }
    else
    {
        Function->SetMaterialFunctionUsage(EMaterialFunctionUsage::Default);
    }

    bool bGraphBuilt = false;
    if (FunctionKind == TEXT("material-layer"))
    {
        bGraphBuilt = CodexBuildMaterialLayerFunctionGraph(Function, LayerBaseColor, Roughness, Metallic, OutFailureReason);
    }
    else if (FunctionKind == TEXT("material-layer-blend"))
    {
        bGraphBuilt = CodexBuildMaterialLayerBlendFunctionGraph(Function, Alpha, OutFailureReason);
    }
    else
    {
        bGraphBuilt = CodexBuildDefaultMaterialFunctionGraph(Function, Tint, Scale, OutFailureReason);
    }
    if (!bGraphBuilt)
    {
        return nullptr;
    }

    if (!CodexFinalizeMaterialFunctionEdit(Function, OutFailureReason))
    {
        return nullptr;
    }
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Function);
    }
    return Function;
}

UMaterial* CodexAuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FLinearColor BaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !CodexTryReadLinearColorField(Operation, TEXT("base_color"), BaseColor, OutFailureReason))
    {
        return nullptr;
    }

    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    double Opacity = 1.0;
    const bool bHasOpacity = Operation->TryGetNumberField(TEXT("opacity"), Opacity);
    double OpacityMask = 1.0;
    const bool bHasOpacityMask = Operation->TryGetNumberField(TEXT("opacity_mask"), OpacityMask);
    if (bHasOpacity && bHasOpacityMask)
    {
        OutFailureReason = TEXT("Material authoring supports either opacity or opacity_mask, not both");
        return nullptr;
    }

    FLinearColor EmissiveColor = FLinearColor::Black;
    const bool bHasEmissiveColor = Operation->HasField(TEXT("emissive_color"));
    if (bHasEmissiveColor && !CodexTryReadLinearColorField(Operation, TEXT("emissive_color"), EmissiveColor, OutFailureReason))
    {
        return nullptr;
    }
    double EmissiveStrength = 1.0;
    Operation->TryGetNumberField(TEXT("emissive_strength"), EmissiveStrength);
    FLinearColor WorldPositionOffset = FLinearColor::Black;
    const bool bHasWorldPositionOffset = Operation->HasField(TEXT("world_position_offset"));
    if (bHasWorldPositionOffset && !CodexTryReadVector3Field(Operation, TEXT("world_position_offset"), WorldPositionOffset, OutFailureReason))
    {
        return nullptr;
    }

    EBlendMode RequestedBlendMode = BLEND_Opaque;
    FString BlendModeText;
    if (Operation->TryGetStringField(TEXT("blend_mode"), BlendModeText))
    {
        if (!CodexTryParseMaterialBlendMode(BlendModeText, RequestedBlendMode))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported blend_mode: %s"), *BlendModeText);
            return nullptr;
        }
    }
    else if (bHasOpacity)
    {
        RequestedBlendMode = BLEND_Translucent;
    }
    else if (bHasOpacityMask)
    {
        RequestedBlendMode = BLEND_Masked;
    }
    EMaterialShadingModel RequestedShadingModel = MSM_DefaultLit;
    FString ShadingModelText;
    if (Operation->TryGetStringField(TEXT("shading_model"), ShadingModelText))
    {
        if (!CodexTryParseMaterialShadingModel(ShadingModelText, RequestedShadingModel))
        {
            OutFailureReason = FString::Printf(TEXT("Unsupported shading_model: %s"), *ShadingModelText);
            return nullptr;
        }
    }

    bool bUsedWithNiagaraSprites = false;
    Operation->TryGetBoolField(TEXT("used_with_niagara_sprites"), bUsedWithNiagaraSprites);
    bool bUsedWithNiagaraMeshParticles = false;
    Operation->TryGetBoolField(TEXT("used_with_niagara_mesh_particles"), bUsedWithNiagaraMeshParticles);
    bool bUsedWithSkeletalMesh = false;
    Operation->TryGetBoolField(TEXT("used_with_skeletal_mesh"), bUsedWithSkeletalMesh);
    const bool bUsedWithNiagaraRendererParticles = bUsedWithNiagaraSprites || bUsedWithNiagaraMeshParticles;

    if (bHasOpacity && RequestedBlendMode != BLEND_Translucent && RequestedBlendMode != BLEND_Additive)
    {
        OutFailureReason = TEXT("opacity requires blend_mode translucent or additive");
        return nullptr;
    }
    if (bHasOpacityMask && RequestedBlendMode != BLEND_Masked)
    {
        OutFailureReason = TEXT("opacity_mask requires blend_mode masked");
        return nullptr;
    }

    FString BaseColorTexturePath;
    UTexture2D* BaseColorTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("base_color_texture"), BaseColorTexturePath) && !BaseColorTexturePath.TrimStartAndEnd().IsEmpty())
    {
        BaseColorTexture = CodexLoadTexture2DFromPath(BaseColorTexturePath, OutFailureReason);
        if (!BaseColorTexture)
        {
            return nullptr;
        }
    }

    FString NormalTexturePath;
    UTexture2D* NormalTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("normal_texture"), NormalTexturePath) && !NormalTexturePath.TrimStartAndEnd().IsEmpty())
    {
        NormalTexture = CodexLoadTexture2DFromPath(NormalTexturePath, OutFailureReason);
        if (!NormalTexture)
        {
            return nullptr;
        }
    }

    FString OrmTexturePath;
    UTexture2D* OrmTexture = nullptr;
    if (Operation->TryGetStringField(TEXT("orm_texture"), OrmTexturePath) && !OrmTexturePath.TrimStartAndEnd().IsEmpty())
    {
        OrmTexture = CodexLoadTexture2DFromPath(OrmTexturePath, OutFailureReason);
        if (!OrmTexture)
        {
            return nullptr;
        }
    }

    FString BaseColorFunctionPath;
    UMaterialFunctionInterface* BaseColorFunction = nullptr;
    if (Operation->TryGetStringField(TEXT("base_color_function"), BaseColorFunctionPath) && !BaseColorFunctionPath.TrimStartAndEnd().IsEmpty())
    {
        const FString ObjectPath = BaseColorFunctionPath.Contains(TEXT("."))
            ? BaseColorFunctionPath
            : CodexPackageNameToObjectPath(CodexNormalizePackageName(BaseColorFunctionPath));
        BaseColorFunction = LoadObject<UMaterialFunctionInterface>(nullptr, *ObjectPath, nullptr, LOAD_EditorOnly);
        if (!IsValid(BaseColorFunction))
        {
            OutFailureReason = FString::Printf(TEXT("Material function could not be loaded: %s"), *BaseColorFunctionPath);
            return nullptr;
        }
        if (BaseColorFunction->GetMaterialFunctionUsage() != EMaterialFunctionUsage::Default)
        {
            OutFailureReason = FString::Printf(TEXT("base_color_function must reference a default material function, not %s"), *EnumToString(BaseColorFunction->GetMaterialFunctionUsage()));
            return nullptr;
        }
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UMaterial::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!CodexMoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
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
        FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
        UObject* CreatedAsset = AssetToolsModule.Get().CreateAsset(
            AssetName,
            FPackageName::GetLongPackagePath(PackageName),
            UMaterial::StaticClass(),
            MaterialFactory);
        Material = Cast<UMaterial>(CreatedAsset);
        if (!Material)
        {
            Material = Cast<UMaterial>(MaterialFactory->FactoryCreateNew(
                UMaterial::StaticClass(),
                Package,
                FName(*AssetName),
                RF_Public | RF_Standalone | RF_Transactional,
                nullptr,
                GWarn));
        }
    }
    if (!IsValid(Material))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create material: %s"), *AssetPathText);
        return nullptr;
    }

    Material->Modify();
    Material->PreEditChange(nullptr);
    Material->MaterialDomain = MD_Surface;
    Material->BlendMode = RequestedBlendMode;
    Material->SetShadingModel(RequestedShadingModel);
    if (bUsedWithNiagaraSprites)
    {
        Material->bUsedWithNiagaraSprites = true;
        Material->bUsedWithParticleSprites = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraSprites);
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_ParticleSprites);
    }
    if (bUsedWithNiagaraMeshParticles)
    {
        Material->bUsedWithNiagaraMeshParticles = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraMeshParticles);
    }
    if (bUsedWithSkeletalMesh)
    {
        Material->bUsedWithSkeletalMesh = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_SkeletalMesh);
    }
    Material->OpacityMaskClipValue = 0.3333f;
    CodexResetAuthoredMaterialGraph(Material);

    UMaterialExpressionVectorParameter* BaseColorExpression = CodexAddVectorParameterExpression(Material, TEXT("BaseColor"), BaseColor, -400, -120);
    UMaterialExpressionScalarParameter* RoughnessExpression = CodexAddScalarParameterExpression(
        Material,
        TEXT("Roughness"),
        static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)),
        -400,
        80);
    UMaterialExpressionScalarParameter* MetallicExpression = CodexAddScalarParameterExpression(
        Material,
        TEXT("Metallic"),
        static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0)),
        -400,
        260);
    if (!BaseColorExpression || !RoughnessExpression || !MetallicExpression)
    {
        OutFailureReason = TEXT("Failed to create BaseColor/Roughness/Metallic parameter expressions for authored material");
        return nullptr;
    }

    UMaterialExpression* BaseColorSourceExpression = BaseColorExpression;
    UMaterialExpressionTextureSampleParameter2D* BaseColorTextureExpression = nullptr;
    if (BaseColorTexture)
    {
        BaseColorTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("BaseColorTexture"),
            BaseColorTexture,
            SAMPLERTYPE_Color,
            -760,
            -120);
        UMaterialExpressionMultiply* BaseColorMultiplyExpression = CodexAddMultiplyExpression(Material, -120, -120);
        if (!BaseColorTextureExpression || !BaseColorMultiplyExpression)
        {
            OutFailureReason = TEXT("Failed to create BaseColor texture parameter graph for authored material");
            return nullptr;
        }
        BaseColorTextureExpression->ConnectExpression(&BaseColorMultiplyExpression->A, 0);
        BaseColorExpression->ConnectExpression(&BaseColorMultiplyExpression->B, 0);
        BaseColorSourceExpression = BaseColorMultiplyExpression;
    }

    if (BaseColorFunction)
    {
        UMaterialExpressionMaterialFunctionCall* FunctionCall = Cast<UMaterialExpressionMaterialFunctionCall>(
            UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMaterialFunctionCall::StaticClass(), 160, -120));
        if (!FunctionCall || !FunctionCall->SetMaterialFunction(BaseColorFunction))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create material function call for %s"), *BaseColorFunctionPath);
            return nullptr;
        }
        if (FunctionCall->FunctionInputs.Num() <= 0 || FunctionCall->FunctionOutputs.Num() <= 0)
        {
            OutFailureReason = FString::Printf(TEXT("Material function %s exposes no usable input/output pins"), *BaseColorFunctionPath);
            return nullptr;
        }
        BaseColorSourceExpression->ConnectExpression(&FunctionCall->FunctionInputs[0].Input, 0);
        CodexConnectMaterialProperty(Material, MP_BaseColor, FunctionCall);
    }
    else
    {
        CodexConnectMaterialProperty(Material, MP_BaseColor, BaseColorSourceExpression);
    }

    if (OrmTexture)
    {
        UMaterialExpressionTextureSampleParameter2D* OrmTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("OrmTexture"),
            OrmTexture,
            SAMPLERTYPE_Masks,
            -760,
            440);
        UMaterialExpressionComponentMask* AmbientOcclusionMask = CodexAddComponentMaskExpression(Material, true, false, false, false, -400, 440);
        UMaterialExpressionComponentMask* RoughnessMask = CodexAddComponentMaskExpression(Material, false, true, false, false, -400, 540);
        UMaterialExpressionComponentMask* MetallicMask = CodexAddComponentMaskExpression(Material, false, false, true, false, -400, 640);
        if (!OrmTextureExpression || !AmbientOcclusionMask || !RoughnessMask || !MetallicMask)
        {
            OutFailureReason = TEXT("Failed to create packed ORM texture graph for authored material");
            return nullptr;
        }

        OrmTextureExpression->ConnectExpression(&AmbientOcclusionMask->Input, 0);
        OrmTextureExpression->ConnectExpression(&RoughnessMask->Input, 0);
        OrmTextureExpression->ConnectExpression(&MetallicMask->Input, 0);
        CodexConnectMaterialProperty(Material, MP_AmbientOcclusion, AmbientOcclusionMask);
        CodexConnectMaterialProperty(Material, MP_Roughness, RoughnessMask);
        CodexConnectMaterialProperty(Material, MP_Metallic, MetallicMask);
    }
    else
    {
        CodexConnectMaterialProperty(Material, MP_Roughness, RoughnessExpression);
        CodexConnectMaterialProperty(Material, MP_Metallic, MetallicExpression);
    }
    UMaterialExpressionParticleColor* ParticleColorExpression = nullptr;
    if (bHasEmissiveColor || (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr))
    {
        UMaterialExpressionVectorParameter* EmissiveExpression = nullptr;
        if (bHasEmissiveColor)
        {
            EmissiveExpression = CodexAddVectorParameterExpression(
                Material,
                TEXT("EmissiveColor"),
                EmissiveColor,
                -400,
                620);
            if (!EmissiveExpression)
            {
                OutFailureReason = TEXT("Failed to create EmissiveColor parameter expression for authored material");
                return nullptr;
            }
        }

        UMaterialExpression* EmissiveSourceExpression = EmissiveExpression;
        if (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr)
        {
            EmissiveSourceExpression = BaseColorTextureExpression;
            if (EmissiveExpression)
            {
                UMaterialExpressionMultiply* TextureTintMultiply = CodexAddMultiplyExpression(Material, -180, 620);
                if (!TextureTintMultiply)
                {
                OutFailureReason = TEXT("Failed to create texture tint graph for Niagara renderer material");
                    return nullptr;
                }
                BaseColorTextureExpression->ConnectExpression(&TextureTintMultiply->A, 0);
                EmissiveExpression->ConnectExpression(&TextureTintMultiply->B, 0);
                EmissiveSourceExpression = TextureTintMultiply;
            }
        }
        else if (bUsedWithNiagaraSprites && EmissiveExpression)
        {
            ParticleColorExpression = Cast<UMaterialExpressionParticleColor>(
                UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionParticleColor::StaticClass(), -760, 620));
            UMaterialExpressionMultiply* ParticleTintMultiply = CodexAddMultiplyExpression(Material, -180, 620);
            if (!ParticleColorExpression || !ParticleTintMultiply)
            {
                OutFailureReason = TEXT("Failed to create ParticleColor tint graph for Niagara renderer material");
                return nullptr;
            }
            ParticleColorExpression->ConnectExpression(&ParticleTintMultiply->A, 0);
            EmissiveExpression->ConnectExpression(&ParticleTintMultiply->B, 0);
            EmissiveSourceExpression = ParticleTintMultiply;
        }
        if (!EmissiveSourceExpression)
        {
            OutFailureReason = TEXT("Failed to resolve emissive source expression for authored material");
            return nullptr;
        }
        if (!FMath::IsNearlyEqual(static_cast<float>(EmissiveStrength), 1.0f))
        {
            UMaterialExpressionScalarParameter* EmissiveStrengthExpression = CodexAddScalarParameterExpression(
                Material,
                TEXT("EmissiveStrength"),
                static_cast<float>(FMath::Max(0.0, EmissiveStrength)),
                -400,
                980);
            UMaterialExpressionMultiply* EmissiveStrengthMultiply = CodexAddMultiplyExpression(Material, 120, 620);
            if (!EmissiveStrengthExpression || !EmissiveStrengthMultiply)
            {
                OutFailureReason = TEXT("Failed to create EmissiveStrength graph for authored material");
                return nullptr;
            }
            EmissiveSourceExpression->ConnectExpression(&EmissiveStrengthMultiply->A, 0);
            EmissiveStrengthExpression->ConnectExpression(&EmissiveStrengthMultiply->B, 0);
            EmissiveSourceExpression = EmissiveStrengthMultiply;
        }
        CodexConnectMaterialProperty(Material, MP_EmissiveColor, EmissiveSourceExpression);
    }
    if (bHasOpacity)
    {
        UMaterialExpressionScalarParameter* OpacityExpression = CodexAddScalarParameterExpression(
            Material,
            TEXT("Opacity"),
            static_cast<float>(FMath::Clamp(Opacity, 0.0, 1.0)),
            -400,
            800);
        if (!OpacityExpression)
        {
            OutFailureReason = TEXT("Failed to create Opacity parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_Opacity, OpacityExpression);
    }
    if (bHasOpacityMask)
    {
        UMaterialExpressionScalarParameter* OpacityMaskExpression = CodexAddScalarParameterExpression(
            Material,
            TEXT("OpacityMask"),
            static_cast<float>(FMath::Clamp(OpacityMask, 0.0, 1.0)),
            -400,
            800);
        if (!OpacityMaskExpression)
        {
            OutFailureReason = TEXT("Failed to create OpacityMask parameter expression for authored material");
            return nullptr;
        }
        if (bUsedWithNiagaraRendererParticles && BaseColorTextureExpression != nullptr)
        {
            CodexConnectMaterialProperty(Material, MP_OpacityMask, BaseColorTextureExpression, 4);
        }
        else
        {
            CodexConnectMaterialProperty(Material, MP_OpacityMask, OpacityMaskExpression);
        }
    }
    if (NormalTexture)
    {
        UMaterialExpressionTextureSampleParameter2D* NormalTextureExpression = CodexAddTextureParameterExpression(
            Material,
            TEXT("NormalTexture"),
            NormalTexture,
            SAMPLERTYPE_Normal,
            -400,
            440);
        if (!NormalTextureExpression)
        {
            OutFailureReason = TEXT("Failed to create Normal texture parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_Normal, NormalTextureExpression);
    }
    if (bHasWorldPositionOffset)
    {
        UMaterialExpressionVectorParameter* WorldPositionOffsetExpression = CodexAddVectorParameterExpression(
            Material,
            TEXT("WorldPositionOffset"),
            WorldPositionOffset,
            -400,
            980);
        if (!WorldPositionOffsetExpression)
        {
            OutFailureReason = TEXT("Failed to create WorldPositionOffset parameter expression for authored material");
            return nullptr;
        }
        CodexConnectMaterialProperty(Material, MP_WorldPositionOffset, WorldPositionOffsetExpression);
    }

    CodexFinalizeMaterialEdit(Material);
    if (!Material->GetShadingModels().HasOnlyShadingModel(RequestedShadingModel))
    {
        Material->SetShadingModel(RequestedShadingModel);
        CodexFinalizeMaterialEdit(Material);
    }
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Material);
    }
    return Material;
}

UMaterialInstanceConstant* CodexAuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);
    FString ParentPath;
    Operation->TryGetStringField(TEXT("parent"), ParentPath);
    if (ParentPath.IsEmpty())
    {
        OutFailureReason = TEXT("Material instance operation requires parent");
        return nullptr;
    }

    FAssetData ParentAssetData;
    UMaterialInterface* ParentMaterial = Cast<UMaterialInterface>(CodexLoadAssetFromPath(AssetRegistry, ParentPath, ParentAssetData));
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
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UMaterialInstanceConstant::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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
        OutFailureReason = FString::Printf(TEXT("Failed to create material instance: %s"), *AssetPathText);
        return nullptr;
    }

    Instance->Modify();
    Instance->PreEditChange(nullptr);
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
            if (!CodexTryReadLinearColorValue(Pair.Value, Value, OutFailureReason))
            {
                OutFailureReason = FString::Printf(TEXT("Vector material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Value);
        }
    }

    const TSharedPtr<FJsonObject>* TextureParameters = nullptr;
    if (Operation->TryGetObjectField(TEXT("texture_parameters"), TextureParameters) && TextureParameters && TextureParameters->IsValid())
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*TextureParameters)->Values)
        {
            if (!Pair.Value.IsValid() || Pair.Value->Type != EJson::String)
            {
                OutFailureReason = FString::Printf(TEXT("Texture material parameter '%s' must be a /Game/... asset path"), *Pair.Key);
                return nullptr;
            }

            UTexture2D* Texture = CodexLoadTexture2DFromPath(Pair.Value->AsString(), OutFailureReason);
            if (!Texture)
            {
                OutFailureReason = FString::Printf(TEXT("Texture material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Texture);
        }
    }
    if (Operation->HasField(TEXT("world_position_offset")))
    {
        FLinearColor WorldPositionOffset;
        if (!CodexTryReadVector3Field(Operation, TEXT("world_position_offset"), WorldPositionOffset, OutFailureReason))
        {
            return nullptr;
        }
        Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(TEXT("WorldPositionOffset"))), WorldPositionOffset);
    }

    Instance->PostEditChange();
    Instance->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Instance);
    }
    return Instance;
}

UMaterialInterface* CodexResolveNiagaraRendererMaterial(const FString& RendererMaterialPath, FString& OutFailureReason)
{
    UMaterialInterface* RendererMaterial = nullptr;
    if (!RendererMaterialPath.TrimStartAndEnd().IsEmpty())
    {
        FString NormalizedRendererMaterialPath = RendererMaterialPath.TrimStartAndEnd();
        if (!NormalizedRendererMaterialPath.Contains(TEXT(".")) && NormalizedRendererMaterialPath.StartsWith(TEXT("/")))
        {
            NormalizedRendererMaterialPath = CodexPackageNameToObjectPath(CodexNormalizePackageName(NormalizedRendererMaterialPath));
        }
        RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(NormalizedRendererMaterialPath).TryLoad());
        if (!IsValid(RendererMaterial))
        {
            RendererMaterial = LoadObject<UMaterialInterface>(nullptr, *NormalizedRendererMaterialPath);
        }
        if (!IsValid(RendererMaterial))
        {
            OutFailureReason = FString::Printf(TEXT("Niagara renderer material could not be loaded: %s"), *RendererMaterialPath);
            return nullptr;
        }
    }
    if (!IsValid(RendererMaterial))
    {
        RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(TEXT("Material'/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial'")).TryLoad());
    }
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = TEXT("Niagara default sprite material could not be loaded: /Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial");
        return nullptr;
    }
    return RendererMaterial;
}

UNiagaraStatelessEmitterTemplate* CodexResolveDefaultStatelessEmitterTemplate(FString& OutFailureReason)
{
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
    return EmitterTemplate;
}

template <typename TModule>
TModule* CodexGetMutableStatelessModule(UNiagaraStatelessEmitter* StatelessEmitter)
{
    return IsValid(StatelessEmitter)
        ? Cast<TModule>(StatelessEmitter->GetModule(TModule::StaticClass()))
        : nullptr;
}

void CodexSetRange(FNiagaraDistributionRangeVector2& Distribution, const FVector2f& MinValue, const FVector2f& MaxValue)
{
    Distribution.Mode = ENiagaraDistributionMode::NonUniformRange;
    Distribution.Min = MinValue;
    Distribution.Max = MaxValue;
}

void CodexSetRange(FNiagaraDistributionRangeVector3& Distribution, const FVector3f& MinValue, const FVector3f& MaxValue)
{
    Distribution.Mode = ENiagaraDistributionMode::NonUniformRange;
    Distribution.Min = MinValue;
    Distribution.Max = MaxValue;
}

bool CodexConfigureMagentaTrailEmitter(UNiagaraStatelessEmitter* StatelessEmitter, const bool bSparkEmitter, FString& OutFailureReason)
{
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = TEXT("Cannot configure invalid Niagara stateless emitter.");
        return false;
    }

    UNiagaraStatelessModule_InitializeParticle* Initialize = CodexGetMutableStatelessModule<UNiagaraStatelessModule_InitializeParticle>(StatelessEmitter);
    UNiagaraStatelessModule_ShapeLocation* Shape = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ShapeLocation>(StatelessEmitter);
    UNiagaraStatelessModule_AddVelocity* AddVelocity = CodexGetMutableStatelessModule<UNiagaraStatelessModule_AddVelocity>(StatelessEmitter);
    UNiagaraStatelessModule_CurlNoiseForce* CurlNoise = CodexGetMutableStatelessModule<UNiagaraStatelessModule_CurlNoiseForce>(StatelessEmitter);
    UNiagaraStatelessModule_Drag* Drag = CodexGetMutableStatelessModule<UNiagaraStatelessModule_Drag>(StatelessEmitter);
    UNiagaraStatelessModule_ScaleColor* ScaleColor = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ScaleColor>(StatelessEmitter);
    UNiagaraStatelessModule_ScaleSpriteSize* ScaleSpriteSize = CodexGetMutableStatelessModule<UNiagaraStatelessModule_ScaleSpriteSize>(StatelessEmitter);
    UNiagaraStatelessModule_SpriteRotationRate* RotationRate = CodexGetMutableStatelessModule<UNiagaraStatelessModule_SpriteRotationRate>(StatelessEmitter);

    if (!Initialize || !Shape || !AddVelocity || !CurlNoise || !Drag || !ScaleColor || !ScaleSpriteSize || !RotationRate)
    {
        OutFailureReason = FString::Printf(
            TEXT("Niagara stateless default template did not expose required modules for magenta fire trail: Initialize=%d Shape=%d Velocity=%d Curl=%d Drag=%d ScaleColor=%d ScaleSize=%d RotationRate=%d"),
            Initialize != nullptr,
            Shape != nullptr,
            AddVelocity != nullptr,
            CurlNoise != nullptr,
            Drag != nullptr,
            ScaleColor != nullptr,
            ScaleSpriteSize != nullptr,
            RotationRate != nullptr);
        return false;
    }

    Initialize->SetIsModuleEnabled(true);
    Shape->SetIsModuleEnabled(true);
    AddVelocity->SetIsModuleEnabled(true);
    CurlNoise->SetIsModuleEnabled(true);
    Drag->SetIsModuleEnabled(true);
    ScaleColor->SetIsModuleEnabled(true);
    ScaleSpriteSize->SetIsModuleEnabled(true);
    RotationRate->SetIsModuleEnabled(true);

    if (bSparkEmitter)
    {
        Initialize->LifetimeDistribution = FNiagaraDistributionRangeFloat(0.22f, 0.72f);
        Initialize->ColorDistribution.InitConstant(FLinearColor(1.0f, 0.05f, 0.95f, 1.0f));
        CodexSetRange(Initialize->SpriteSizeDistribution, FVector2f(3.0f, 10.0f), FVector2f(9.0f, 26.0f));
        CodexSetRange(Initialize->MeshScaleDistribution, FVector3f(0.35f, 0.18f, 0.18f), FVector3f(1.15f, 0.48f, 0.48f));
        Initialize->SpriteRotationDistribution = FNiagaraDistributionRangeFloat(-180.0f, 180.0f);

        Shape->ShapePrimitive = ENSM_ShapePrimitive::Cylinder;
        Shape->CylinderHeight = FNiagaraDistributionRangeFloat(24.0f);
        Shape->CylinderRadius = FNiagaraDistributionRangeFloat(16.0f);
        Shape->CylinderHeightMidpoint = FNiagaraDistributionRangeFloat(0.45f);
        Shape->bCylinderSurfaceOnly = false;
        Shape->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        AddVelocity->VelocityType = ENSM_VelocityType::Linear;
        CodexSetRange(AddVelocity->LinearVelocityDistribution, FVector3f(-720.0f, -170.0f, 70.0f), FVector3f(-260.0f, 170.0f, 360.0f));
        AddVelocity->LinearVelocityScale = FNiagaraDistributionRangeFloat(1.0f);
        AddVelocity->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        CurlNoise->NoiseStrength = 80.0f;
        CurlNoise->NoiseFrequency = 58.0f;
        Drag->DragDistribution = FNiagaraDistributionRangeFloat(0.08f, 0.55f);
        ScaleColor->ScaleDistribution.InitConstant(FLinearColor(2.2f, 0.12f, 2.6f, 1.0f));
        ScaleSpriteSize->ScaleDistribution.InitConstant(FVector2f(0.65f, 0.18f));
        RotationRate->RotationRateDistribution = FNiagaraDistributionRangeFloat(-540.0f, 540.0f);
    }
    else
    {
        Initialize->LifetimeDistribution = FNiagaraDistributionRangeFloat(0.46f, 1.05f);
        Initialize->ColorDistribution.InitConstant(FLinearColor(1.0f, 0.0f, 0.72f, 0.92f));
        CodexSetRange(Initialize->SpriteSizeDistribution, FVector2f(30.0f, 42.0f), FVector2f(92.0f, 138.0f));
        CodexSetRange(Initialize->MeshScaleDistribution, FVector3f(0.62f, 0.54f, 0.54f), FVector3f(1.55f, 1.22f, 1.22f));
        Initialize->SpriteRotationDistribution = FNiagaraDistributionRangeFloat(-80.0f, 80.0f);

        Shape->ShapePrimitive = ENSM_ShapePrimitive::Cylinder;
        Shape->CylinderHeight = FNiagaraDistributionRangeFloat(52.0f);
        Shape->CylinderRadius = FNiagaraDistributionRangeFloat(22.0f);
        Shape->CylinderHeightMidpoint = FNiagaraDistributionRangeFloat(0.38f);
        Shape->bCylinderSurfaceOnly = false;
        Shape->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        AddVelocity->VelocityType = ENSM_VelocityType::Linear;
        CodexSetRange(AddVelocity->LinearVelocityDistribution, FVector3f(-430.0f, -84.0f, 34.0f), FVector3f(-155.0f, 84.0f, 250.0f));
        AddVelocity->LinearVelocityScale = FNiagaraDistributionRangeFloat(1.0f);
        AddVelocity->CoordinateSpace = ENiagaraCoordinateSpace::Local;

        CurlNoise->NoiseStrength = 54.0f;
        CurlNoise->NoiseFrequency = 32.0f;
        Drag->DragDistribution = FNiagaraDistributionRangeFloat(0.65f, 1.45f);
        ScaleColor->ScaleDistribution.InitConstant(FLinearColor(1.55f, 0.08f, 1.95f, 0.88f));
        ScaleSpriteSize->ScaleDistribution.InitConstant(FVector2f(1.18f, 1.42f));
        RotationRate->RotationRateDistribution = FNiagaraDistributionRangeFloat(-220.0f, 220.0f);
    }

    return true;
}

bool CodexAddStatelessSpriteEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason)
{
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = TEXT("Cannot add Niagara emitter to an invalid system.");
        return false;
    }
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara emitter '%s' without a valid renderer material."), *EmitterName);
        return false;
    }
    if (UMaterial* BaseRendererMaterial = RendererMaterial->GetMaterial())
    {
        BaseRendererMaterial->Modify();
        BaseRendererMaterial->bUsedWithNiagaraSprites = true;
        BaseRendererMaterial->bUsedWithParticleSprites = true;
        bool bNeedsUsageRecompile = false;
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraSprites, RendererMaterial);
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_ParticleSprites, RendererMaterial);
        BaseRendererMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        FAssetCompilingManager::Get().FinishAllCompilation();
        BaseRendererMaterial->MarkPackageDirty();
        CodexSaveAuthoredAssetPackage(BaseRendererMaterial);
    }
    if (!RendererMaterial->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites))
    {
        OutFailureReason = FString::Printf(
            TEXT("Renderer material '%s' does not pass MATUSAGE_NiagaraSprites; UE would render the default material instead."),
            *RendererMaterial->GetPathName());
        return false;
    }

    UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
        NiagaraSystem,
        MakeUniqueObjectName(NiagaraSystem, UNiagaraStatelessEmitter::StaticClass(), FName(*FString::Printf(TEXT("Stateless_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless sprite emitter: %s"), *EmitterName);
        return false;
    }

    StatelessEmitter->SetUniqueEmitterName(*EmitterName);

    FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
    SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
    SpawnInfo.Rate = FNiagaraDistributionRangeFloat(SpawnRate);
    SpawnInfo.bEnabled = true;

    UNiagaraStatelessEmitterTemplate* EmitterTemplate = CodexResolveDefaultStatelessEmitterTemplate(OutFailureReason);
    if (!IsValid(EmitterTemplate))
    {
        return false;
    }
    StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

    if (!CodexConfigureMagentaTrailEmitter(StatelessEmitter, bSparkEmitter, OutFailureReason))
    {
        return false;
    }

    UNiagaraSpriteRendererProperties* Renderer = NewObject<UNiagaraSpriteRendererProperties>(
        StatelessEmitter,
        MakeUniqueObjectName(StatelessEmitter, UNiagaraSpriteRendererProperties::StaticClass(), FName(*FString::Printf(TEXT("Renderer_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(Renderer))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara sprite renderer for emitter: %s"), *EmitterName);
        return false;
    }
    Renderer->Material = RendererMaterial;
    Renderer->PositionBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_POSITION);
    Renderer->ColorBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_COLOR);
    Renderer->VelocityBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VELOCITY);
    Renderer->SpriteRotationBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_ROTATION);
    Renderer->SpriteSizeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_SIZE);
    Renderer->SpriteFacingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_FACING);
    Renderer->SpriteAlignmentBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SPRITE_ALIGNMENT);
    Renderer->SubImageIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SUB_IMAGE_INDEX);
    Renderer->DynamicMaterialBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM);
    Renderer->DynamicMaterial1Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_1);
    Renderer->DynamicMaterial2Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_2);
    Renderer->DynamicMaterial3Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_3);
    Renderer->CameraOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_CAMERA_OFFSET);
    Renderer->UVScaleBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_UV_SCALE);
    Renderer->PivotOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_PIVOT_OFFSET);
    Renderer->MaterialRandomBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MATERIAL_RANDOM);
    Renderer->NormalizedAgeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_NORMALIZED_AGE);
    Renderer->RendererVisibilityTagBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VISIBILITY_TAG);
    Renderer->CustomSortingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_AGE);
    StatelessEmitter->AddRenderer(Renderer, FGuid());

    UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
        GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UNiagaraEmitter::StaticClass(), FName(*EmitterName)),
        RF_Transactional);
    if (!IsValid(EmptyEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless sprite emitter: %s"), *EmitterName);
        return false;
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
        return false;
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
        return false;
    }
    AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
    AddedHandle->SetStatelessEmitter(StatelessEmitter);
    AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
    return true;
}

bool CodexAddStatelessMeshEmitterToSystem(
    UNiagaraSystem* NiagaraSystem,
    const FString& EmitterName,
    UMaterialInterface* RendererMaterial,
    UStaticMesh* ParticleMesh,
    const float SpawnRate,
    const bool bSparkEmitter,
    FString& OutFailureReason)
{
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = TEXT("Cannot add Niagara mesh emitter to an invalid system.");
        return false;
    }
    if (!IsValid(RendererMaterial))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara mesh emitter '%s' without a valid renderer material."), *EmitterName);
        return false;
    }
    if (!IsValid(ParticleMesh))
    {
        OutFailureReason = FString::Printf(TEXT("Cannot add Niagara mesh emitter '%s' without a valid particle mesh."), *EmitterName);
        return false;
    }
    if (UMaterial* BaseRendererMaterial = RendererMaterial->GetMaterial())
    {
        BaseRendererMaterial->Modify();
        BaseRendererMaterial->bUsedWithNiagaraMeshParticles = true;
        bool bNeedsUsageRecompile = false;
        BaseRendererMaterial->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_NiagaraMeshParticles, RendererMaterial);
        BaseRendererMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        FAssetCompilingManager::Get().FinishAllCompilation();
        BaseRendererMaterial->MarkPackageDirty();
        CodexSaveAuthoredAssetPackage(BaseRendererMaterial);
    }
    if (!RendererMaterial->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles))
    {
        OutFailureReason = FString::Printf(
            TEXT("Renderer material '%s' does not pass MATUSAGE_NiagaraMeshParticles; UE would render the default material instead."),
            *RendererMaterial->GetPathName());
        return false;
    }

    UNiagaraStatelessEmitter* StatelessEmitter = NewObject<UNiagaraStatelessEmitter>(
        NiagaraSystem,
        MakeUniqueObjectName(NiagaraSystem, UNiagaraStatelessEmitter::StaticClass(), FName(*FString::Printf(TEXT("Stateless_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(StatelessEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara stateless mesh emitter: %s"), *EmitterName);
        return false;
    }

    StatelessEmitter->SetUniqueEmitterName(*EmitterName);

    FNiagaraStatelessSpawnInfo& SpawnInfo = StatelessEmitter->AddSpawnInfo();
    SpawnInfo.Type = ENiagaraStatelessSpawnInfoType::Rate;
    SpawnInfo.Rate = FNiagaraDistributionRangeFloat(SpawnRate);
    SpawnInfo.bEnabled = true;

    UNiagaraStatelessEmitterTemplate* EmitterTemplate = CodexResolveDefaultStatelessEmitterTemplate(OutFailureReason);
    if (!IsValid(EmitterTemplate))
    {
        return false;
    }
    StatelessEmitter->SetEmitterTemplate(EmitterTemplate);

    if (!CodexConfigureMagentaTrailEmitter(StatelessEmitter, bSparkEmitter, OutFailureReason))
    {
        return false;
    }

    UNiagaraMeshRendererProperties* Renderer = NewObject<UNiagaraMeshRendererProperties>(
        StatelessEmitter,
        MakeUniqueObjectName(StatelessEmitter, UNiagaraMeshRendererProperties::StaticClass(), FName(*FString::Printf(TEXT("Renderer_%s"), *EmitterName))),
        RF_Transactional);
    if (!IsValid(Renderer))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara mesh renderer for emitter: %s"), *EmitterName);
        return false;
    }

    Renderer->Modify();
    Renderer->Meshes.Reset();
    Renderer->OverrideMaterials.Reset();

    FNiagaraMeshRendererMeshProperties& MeshProperties = Renderer->Meshes.AddDefaulted_GetRef();
    MeshProperties.Mesh = ParticleMesh;
    MeshProperties.Scale = bSparkEmitter ? FVector(0.82, 0.72, 0.72) : FVector(1.0, 1.0, 1.0);
    MeshProperties.Rotation = FRotator(0.0, 90.0, 0.0);
    MeshProperties.PivotOffset = FVector::ZeroVector;
    MeshProperties.PivotOffsetSpace = ENiagaraMeshPivotOffsetSpace::Mesh;
    MeshProperties.LODMode = ENiagaraMeshLODMode::LODLevel;
    MeshProperties.LODLevel = 0;

    Renderer->SourceMode = ENiagaraRendererSourceDataMode::Particles;
    Renderer->FacingMode = ENiagaraMeshFacingMode::Velocity;
    Renderer->MeshBoundsScale = FVector(2.75, 2.75, 2.75);
    Renderer->bOverrideMaterials = true;
    Renderer->bEnableFrustumCulling = false;
    Renderer->bEnableCameraDistanceCulling = false;
    Renderer->bCastShadows = 0;
    Renderer->RendererVisibility = 0;
    const int32 MaterialSlotCount = FMath::Max(1, ParticleMesh->GetStaticMaterials().Num());
    Renderer->OverrideMaterials.Reserve(MaterialSlotCount);
    for (int32 SlotIndex = 0; SlotIndex < MaterialSlotCount; ++SlotIndex)
    {
        FNiagaraMeshMaterialOverride& MaterialOverride = Renderer->OverrideMaterials.AddDefaulted_GetRef();
        MaterialOverride.ExplicitMat = RendererMaterial;
    }

    StatelessEmitter->AddRenderer(Renderer, FGuid());

    // UNiagaraStatelessEmitter::AddRenderer resets renderer bindings to CDO defaults.
    // Re-apply explicit particle bindings afterwards so reload validation and runtime draw data agree.
    Renderer->PositionBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_POSITION);
    Renderer->ColorBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_COLOR);
    Renderer->VelocityBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VELOCITY);
    Renderer->MeshOrientationBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MESH_ORIENTATION);
    Renderer->ScaleBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SCALE);
    Renderer->SubImageIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_SUB_IMAGE_INDEX);
    Renderer->DynamicMaterialBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM);
    Renderer->DynamicMaterial1Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_1);
    Renderer->DynamicMaterial2Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_2);
    Renderer->DynamicMaterial3Binding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_DYNAMIC_MATERIAL_PARAM_3);
    Renderer->MaterialRandomBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MATERIAL_RANDOM);
    Renderer->NormalizedAgeBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_NORMALIZED_AGE);
    Renderer->CameraOffsetBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_CAMERA_OFFSET);
    Renderer->RendererVisibilityTagBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_VISIBILITY_TAG);
    Renderer->MeshIndexBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_MESH_INDEX);
    Renderer->CustomSortingBinding = FNiagaraConstants::GetAttributeDefaultBinding(SYS_PARAM_PARTICLES_AGE);
    Renderer->UpdateMICs();
#if WITH_EDITOR
    Renderer->CheckMaterialUsage();
    Renderer->OnMeshChanged();
    Renderer->PostEditChange();
    StatelessEmitter->PostEditChange();
#endif

    UNiagaraEmitter* EmptyEmitter = NewObject<UNiagaraEmitter>(
        GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UNiagaraEmitter::StaticClass(), FName(*EmitterName)),
        RF_Transactional);
    if (!IsValid(EmptyEmitter))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara backing emitter for stateless mesh emitter: %s"), *EmitterName);
        return false;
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
        OutFailureReason = FString::Printf(TEXT("Failed to add Niagara stateless mesh emitter to system: %s"), *EmitterName);
        return false;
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
        OutFailureReason = FString::Printf(TEXT("Niagara system did not expose newly-added mesh emitter handle: %s"), *AddedEmitterId.ToString(EGuidFormats::DigitsWithHyphens));
        return false;
    }
    AddedHandle->SetName(FName(*EmitterName), *NiagaraSystem);
    AddedHandle->SetStatelessEmitter(StatelessEmitter);
    AddedHandle->SetEmitterMode(*NiagaraSystem, ENiagaraEmitterMode::Stateless);
    return true;
}

UNiagaraSystem* CodexAuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPathText;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPathText);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString EmitterMode = TEXT("empty");
    Operation->TryGetStringField(TEXT("emitter_mode"), EmitterMode);
    EmitterMode = EmitterMode.TrimStartAndEnd();
    if (EmitterMode.IsEmpty())
    {
        EmitterMode = TEXT("empty");
    }

    FString EmitterName = TEXT("CodexSprite");
    Operation->TryGetStringField(TEXT("emitter_name"), EmitterName);
    EmitterName = EmitterName.TrimStartAndEnd();
    if (EmitterName.IsEmpty())
    {
        EmitterName = TEXT("CodexSprite");
    }

    FString EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    Operation->TryGetStringField(TEXT("emitter_template"), EmitterTemplatePath);
    EmitterTemplatePath = EmitterTemplatePath.TrimStartAndEnd();
    if (EmitterTemplatePath.IsEmpty())
    {
        EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    }

    FString RendererMaterialPath;
    Operation->TryGetStringField(TEXT("renderer_material"), RendererMaterialPath);
    RendererMaterialPath = RendererMaterialPath.TrimStartAndEnd();

    const bool bIsMagentaMeshFireTrail = EmitterMode.Equals(TEXT("magenta-fire-trail-mesh"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("magenta-fire-sparks-mesh"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("codex-magenta-fire-trail-mesh"), ESearchCase::IgnoreCase);
    const bool bIsMagentaFireTrail = EmitterMode.Equals(TEXT("magenta-fire-trail"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("magenta-fire-sparks"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("codex-magenta-fire-trail"), ESearchCase::IgnoreCase)
        || bIsMagentaMeshFireTrail;

    const bool bRequiresNonEmptyEmitter = bIsMagentaFireTrail
        || EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase);

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!CodexPrepareAuthorPackage(AssetPathText, bReplaceExisting, UNiagaraSystem::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
    {
        return nullptr;
    }

    if (ExistingObject && bReplaceExisting)
    {
        if (!CodexMoveExistingObjectAsideForReplacement(ExistingObject, AssetName, OutFailureReason))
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
            UNiagaraSystemFactoryNew::InitializeSystem(NiagaraSystem, bRequiresNonEmptyEmitter);
        }
    }
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara system: %s"), *AssetPathText);
        return nullptr;
    }

    NiagaraSystem->Modify();

    bool bAuthoredStatelessEmitter = false;
    if (bIsMagentaFireTrail)
    {
        if (NiagaraSystem->GetNumEmitters() == 0)
        {
            UMaterialInterface* RendererMaterial = CodexResolveNiagaraRendererMaterial(RendererMaterialPath, OutFailureReason);
            if (!IsValid(RendererMaterial))
            {
                return nullptr;
            }

            const bool bUsingDefaultEmitterName = EmitterName.Equals(TEXT("CodexSprite"), ESearchCase::CaseSensitive);
            const FString FlameEmitterName = bUsingDefaultEmitterName ? TEXT("MagentaFlamePlumes") : FString::Printf(TEXT("%s_Flames"), *EmitterName);
            const FString SparkEmitterName = bUsingDefaultEmitterName ? TEXT("MagentaSparkStreaks") : FString::Printf(TEXT("%s_Sparks"), *EmitterName);
            if (bIsMagentaMeshFireTrail)
            {
                FString FlameMeshPath;
                Operation->TryGetStringField(TEXT("flame_mesh"), FlameMeshPath);
                FString SparkMeshPath;
                Operation->TryGetStringField(TEXT("spark_mesh"), SparkMeshPath);
                UStaticMesh* FlameMesh = CodexLoadStaticMeshFromPath(FlameMeshPath, OutFailureReason);
                if (!IsValid(FlameMesh))
                {
                    return nullptr;
                }
                UStaticMesh* SparkMesh = CodexLoadStaticMeshFromPath(SparkMeshPath, OutFailureReason);
                if (!IsValid(SparkMesh))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessMeshEmitterToSystem(NiagaraSystem, FlameEmitterName, RendererMaterial, FlameMesh, 145.0f, false, OutFailureReason))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessMeshEmitterToSystem(NiagaraSystem, SparkEmitterName, RendererMaterial, SparkMesh, 135.0f, true, OutFailureReason))
                {
                    return nullptr;
                }
            }
            else
            {
                if (!CodexAddStatelessSpriteEmitterToSystem(NiagaraSystem, FlameEmitterName, RendererMaterial, 165.0f, false, OutFailureReason))
                {
                    return nullptr;
                }
                if (!CodexAddStatelessSpriteEmitterToSystem(NiagaraSystem, SparkEmitterName, RendererMaterial, 115.0f, true, OutFailureReason))
                {
                    return nullptr;
                }
            }
            bAuthoredStatelessEmitter = true;
        }

        NiagaraSystem->bFixedBounds = true;
        NiagaraSystem->SetFixedBounds(FBox(FVector(-620.0, -220.0, -100.0), FVector(190.0, 220.0, 380.0)));
        if (Package != nullptr)
        {
            Package->GetMetaData().SetValue(NiagaraSystem, TEXT("CodexNiagaraStyle"), bIsMagentaMeshFireTrail ? TEXT("magenta_fire_trail_two_emitter_stateless_mesh") : TEXT("magenta_fire_trail_two_emitter_stateless_sprite"));
        }
        if (NiagaraSystem->GetNumEmitters() < 2)
        {
            OutFailureReason = FString::Printf(TEXT("Magenta fire trail requires at least two emitters after authoring, but found %d."), NiagaraSystem->GetNumEmitters());
            return nullptr;
        }
    }
    else if (EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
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

            UMaterialInterface* RendererMaterial = nullptr;
            if (!RendererMaterialPath.IsEmpty())
            {
                FString NormalizedRendererMaterialPath = RendererMaterialPath;
                if (!NormalizedRendererMaterialPath.Contains(TEXT(".")) && NormalizedRendererMaterialPath.StartsWith(TEXT("/")))
                {
                    NormalizedRendererMaterialPath = FString::Printf(
                        TEXT("%s.%s"),
                        *NormalizedRendererMaterialPath,
                        *FPackageName::GetShortName(NormalizedRendererMaterialPath));
                }
                RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(NormalizedRendererMaterialPath).TryLoad());
                if (!IsValid(RendererMaterial))
                {
                    RendererMaterial = LoadObject<UMaterialInterface>(nullptr, *NormalizedRendererMaterialPath);
                }
                if (!IsValid(RendererMaterial))
                {
                    OutFailureReason = FString::Printf(TEXT("Niagara renderer material could not be loaded: %s"), *RendererMaterialPath);
                    return nullptr;
                }
            }
            if (!IsValid(RendererMaterial))
            {
                RendererMaterial = Cast<UMaterialInterface>(FSoftObjectPath(TEXT("Material'/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial'")).TryLoad());
            }
            Renderer->Material = RendererMaterial;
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
        OutFailureReason = FString::Printf(TEXT("Unsupported Niagara emitter_mode '%s'. Supported modes are magenta-fire-trail, magenta-fire-trail-mesh, default-sprite, stateless-sprite, template, and empty."), *EmitterMode);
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

    NiagaraSystem->PostEditChange();
    NiagaraSystem->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(NiagaraSystem);
    }
    return NiagaraSystem;
}

void CodexAddAuthoredOperationRecord(
    TArray<TSharedPtr<FJsonValue>>& Operations,
    const FString& OperationName,
    UObject* Asset,
    const bool bSaved)
{
    TSharedRef<FJsonObject> Record = MakeShared<FJsonObject>();
    Record->SetStringField(TEXT("operation"), OperationName);
    Record->SetStringField(TEXT("asset_path"), AssetPath(Asset));
    Record->SetStringField(TEXT("class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Record->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Record->SetBoolField(TEXT("saved"), bSaved);
    if (UPackage* Package = IsValid(Asset) ? Asset->GetOutermost() : nullptr)
    {
        Record->SetStringField(TEXT("package"), Package->GetName());
        if (FPackageName::IsValidLongPackageName(Package->GetName()))
        {
            Record->SetStringField(TEXT("package_file"), FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension()));
        }
    }
    if (UMaterial* Material = Cast<UMaterial>(Asset))
    {
        Record->SetObjectField(TEXT("graph_after_authoring"), BuildMaterialGraphObject(Material));
    }
    if (UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset))
    {
        Record->SetObjectField(TEXT("graph_after_authoring"), BuildMaterialFunctionGraphObject(MaterialFunction));
    }
    if (UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset))
    {
        TArray<TSharedPtr<FJsonValue>> Emitters;
        for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
        {
            TSharedRef<FJsonObject> Emitter = MakeShared<FJsonObject>();
            Emitter->SetStringField(TEXT("name"), Handle.GetName().ToString());
            Emitter->SetStringField(TEXT("id"), Handle.GetId().ToString(EGuidFormats::DigitsWithHyphens));
            Emitter->SetStringField(TEXT("mode"), EnumToString(Handle.GetEmitterMode()));
            Emitter->SetBoolField(TEXT("enabled"), Handle.GetIsEnabled());
            Emitters.Add(ObjectValue(Emitter));
        }
        Record->SetNumberField(TEXT("emitter_count_after_authoring"), NiagaraSystem->GetNumEmitters());
        Record->SetArrayField(TEXT("emitters_after_authoring"), Emitters);
    }
    Operations.Add(ObjectValue(Record));
}
}

FString UCodexAssetAutomationBPLibrary::GetPluginCapabilityJson()
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("plugin"), TEXT("CodexAssetAutomation"));
    Object->SetStringField(TEXT("schema_version"), TEXT("1.0.0"));
    Object->SetBoolField(TEXT("deterministic_unknown_is_pass"), false);
    Object->SetBoolField(TEXT("static_mesh_deep_topology_extractor"), true);
    Object->SetBoolField(TEXT("texture_format_extractor"), true);
    Object->SetBoolField(TEXT("material_graph_extractor"), true);
    Object->SetBoolField(TEXT("material_function_graph_extractor"), true);
    Object->SetBoolField(TEXT("material_function_authoring"), true);
    Object->SetBoolField(TEXT("material_layer_function_authoring"), true);
    Object->SetBoolField(TEXT("material_layer_blend_function_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_function_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_function_fresh_reload_validation"), true);
    Object->SetBoolField(TEXT("commandlet_material_function_graph_validation"), false);
    Object->SetBoolField(TEXT("material_function_fresh_commandlet_reload_persistence"), false);
    Object->SetBoolField(TEXT("material_function_export_ready"), false);
    Object->SetStringField(TEXT("material_function_runtime_note"), TEXT("UE 5.7 live editor can author and reload material-function graphs; commandlet graph extraction is not a valid production gate because stock engine material functions also expose empty expression graphs in commandlet validation. Direct host export to UEFN Content is proven; export-ready remains false until UEFN Python ingestion loads generated material-function packages."));
    Object->SetBoolField(TEXT("material_compile_extractor"), true);
    Object->SetBoolField(TEXT("material_property_analysis_extractor"), true);
    Object->SetBoolField(TEXT("material_graph_observation"), true);
    Object->SetBoolField(TEXT("material_function_graph_observation"), true);
    Object->SetBoolField(TEXT("material_preview_thumbnail_observation"), true);
    Object->SetBoolField(TEXT("material_preview_scene_observation"), true);
    Object->SetBoolField(TEXT("material_instance_parameter_observation"), true);
    Object->SetBoolField(TEXT("material_instance_parent_preview_comparison"), true);
    Object->SetBoolField(TEXT("skeletal_reflection_extractor"), true);
    Object->SetBoolField(TEXT("animation_reflection_extractor"), true);
    Object->SetBoolField(TEXT("control_rig_reflection_extractor"), true);
    Object->SetBoolField(TEXT("niagara_reflection_extractor"), true);
    Object->SetBoolField(TEXT("audio_reflection_extractor"), true);
    Object->SetBoolField(TEXT("widget_reflection_extractor"), true);
    Object->SetBoolField(TEXT("skeletal_skin_weight_extractor"), true);
    Object->SetBoolField(TEXT("animation_root_track_sampler"), true);
    Object->SetBoolField(TEXT("control_rig_generated_class_smoke_tester"), true);
    Object->SetBoolField(TEXT("control_rig_runtime_evaluator"), true);
    Object->SetBoolField(TEXT("control_rig_no_op_golden_pose_comparison"), true);
    Object->SetBoolField(TEXT("control_rig_rigvm_graph_inspector"), true);
    Object->SetBoolField(TEXT("control_rig_expected_set_transform_authoring"), true);
    Object->SetBoolField(TEXT("control_rig_expected_set_transform_pose_comparison"), true);
    Object->SetBoolField(TEXT("control_rig_hierarchy_observation"), true);
    Object->SetBoolField(TEXT("control_rig_runtime_pose_observation"), true);
    Object->SetBoolField(TEXT("niagara_empty_system_static_extractor"), true);
    Object->SetBoolField(TEXT("niagara_emitter_renderer_extractor"), true);
    Object->SetBoolField(TEXT("niagara_spawn_rate_rapid_iteration_extractor"), true);
    Object->SetBoolField(TEXT("widget_static_tree_extractor"), true);
    Object->SetBoolField(TEXT("live_editor_material_authoring_bridge"), true);
    Object->SetBoolField(TEXT("live_editor_texture_material_authoring"), true);
    Object->SetBoolField(TEXT("live_editor_material_instance_texture_overrides"), true);
    Object->SetBoolField(TEXT("niagara_graph_extractor"), false);
    Object->SetBoolField(TEXT("control_rig_pose_tester"), true);
    Object->SetStringField(TEXT("status"), TEXT("production_extractors_available_with_explicit_unknowns"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildUnknownValidatorJson(const FString& Domain, const FString& AssetPath, const FString& Reason)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), Domain);
    Object->SetStringField(TEXT("asset_path"), AssetPath);
    Object->SetStringField(TEXT("status"), TEXT("unknown"));
    Object->SetBoolField(TEXT("ready"), false);
    Object->SetStringField(TEXT("reason"), Reason);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildStaticMeshDeepReportJson(UObject* Asset)
{
    UStaticMesh* StaticMesh = Cast<UStaticMesh>(Asset);
    if (!StaticMesh)
    {
        return WriteJson(ErrorObject(TEXT("static_meshes"), AssetPath(Asset), TEXT("asset is not a UStaticMesh")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("static_meshes"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(StaticMesh));
    Object->SetStringField(TEXT("asset_class"), StaticMesh->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));
    Object->SetNumberField(TEXT("lod_count"), StaticMesh->GetNumLODs());
    Object->SetNumberField(TEXT("source_model_count"), StaticMesh->GetNumSourceModels());
    Object->SetBoolField(TEXT("auto_compute_lod_screen_size"), StaticMesh->GetAutoComputeLODScreenSize());
    Object->SetNumberField(TEXT("triangle_count"), StaticMesh->GetNumTriangles(0));

    TSharedRef<FJsonObject> Lightmap = MakeShared<FJsonObject>();
    Lightmap->SetStringField(TEXT("status"), TEXT("checked"));
    Lightmap->SetNumberField(TEXT("coordinate_index"), StaticMesh->GetLightMapCoordinateIndex());
    Lightmap->SetNumberField(TEXT("resolution"), StaticMesh->GetLightMapResolution());
    Object->SetObjectField(TEXT("lightmap"), Lightmap);

    TArray<TSharedPtr<FJsonValue>> Lods;
    for (int32 LODIndex = 0; LODIndex < StaticMesh->GetNumLODs(); ++LODIndex)
    {
        TSharedRef<FJsonObject> Lod = MakeShared<FJsonObject>();
        Lod->SetNumberField(TEXT("index"), LODIndex);
        Lod->SetNumberField(TEXT("triangle_count"), StaticMesh->GetNumTriangles(LODIndex));
        Lod->SetNumberField(TEXT("uv_channel_count"), StaticMesh->GetNumUVChannels(LODIndex));
        if (LODIndex < StaticMesh->GetNumSourceModels())
        {
            const FStaticMeshSourceModel& SourceModel = StaticMesh->GetSourceModel(LODIndex);
            Lod->SetBoolField(TEXT("source_model_available"), true);
            Lod->SetNumberField(TEXT("screen_size"), SourceModel.ScreenSize.Default);
            Lod->SetNumberField(TEXT("reduction_percent_triangles"), SourceModel.ReductionSettings.PercentTriangles);
            Lod->SetNumberField(TEXT("reduction_percent_vertices"), SourceModel.ReductionSettings.PercentVertices);
            Lod->SetNumberField(TEXT("reduction_base_lod_model"), SourceModel.ReductionSettings.BaseLODModel);
            Lod->SetNumberField(TEXT("reduction_max_num_triangles"), static_cast<double>(SourceModel.ReductionSettings.MaxNumOfTriangles));
            Lod->SetNumberField(TEXT("reduction_max_num_vertices"), static_cast<double>(SourceModel.ReductionSettings.MaxNumOfVerts));
        }
        else
        {
            Lod->SetBoolField(TEXT("source_model_available"), false);
        }
        Lods.Add(ObjectValue(Lod));
    }
    Object->SetArrayField(TEXT("lods"), Lods);

    TArray<TSharedPtr<FJsonValue>> MaterialSlots;
    for (const FStaticMaterial& StaticMaterial : StaticMesh->GetStaticMaterials())
    {
        TSharedRef<FJsonObject> Slot = MakeShared<FJsonObject>();
        Slot->SetStringField(TEXT("name"), StaticMaterial.MaterialSlotName.ToString());
        Slot->SetStringField(TEXT("material"), AssetPath(StaticMaterial.MaterialInterface));
        MaterialSlots.Add(ObjectValue(Slot));
    }
    Object->SetArrayField(TEXT("material_slots"), MaterialSlots);
    AddStaticMeshCollisionQuality(StaticMesh, Object);

    FMeshDescription* MeshDescription = StaticMesh->GetMeshDescription(0);
    if (!MeshDescription)
    {
        Object->SetStringField(TEXT("status"), TEXT("unknown"));
        Object->SetArrayField(TEXT("errors"), SingleStringArray(TEXT("LOD0 mesh description is unavailable")));
        Object->SetStringField(TEXT("degenerate_triangles"), TEXT("unknown"));
        Object->SetStringField(TEXT("non_manifold_edges"), TEXT("unknown"));
        Object->SetStringField(TEXT("flipped_normals"), TEXT("unknown"));
        Object->SetObjectField(TEXT("normals_tangents"), ErrorObject(TEXT("static_meshes"), AssetPath(StaticMesh), TEXT("LOD0 mesh description is unavailable")));
        return WriteJson(Object);
    }

    Object->SetNumberField(TEXT("vertex_count"), MeshDescription->Vertices().Num());
    Object->SetNumberField(TEXT("edge_count"), MeshDescription->Edges().Num());
    Object->SetNumberField(TEXT("vertex_instance_count"), MeshDescription->VertexInstances().Num());

    const bool bHasUVs = StaticMesh->GetNumUVChannels(0) > 0;
    const bool bHasNormals = MeshDescription->VertexInstanceAttributes().HasAttributeOfType<FVector3f>(MeshAttribute::VertexInstance::Normal);
    const bool bHasTangents = MeshDescription->VertexInstanceAttributes().HasAttributeOfType<FVector3f>(MeshAttribute::VertexInstance::Tangent);
    FStaticMeshConstAttributes Attributes(*MeshDescription);

    if (bHasUVs)
    {
        TArray<TSharedPtr<FJsonValue>> UvChannels;
        TSharedRef<FJsonObject> Uv = MakeShared<FJsonObject>();
        Uv->SetNumberField(TEXT("lod"), 0);
        Uv->SetNumberField(TEXT("count"), Attributes.GetVertexInstanceUVs().GetNumChannels());
        UvChannels.Add(ObjectValue(Uv));
        Object->SetArrayField(TEXT("uv_channels"), UvChannels);
        AddStaticMeshUvQuality(StaticMesh, *MeshDescription, Attributes, Object);
    }
    AddStaticMeshLodQuality(StaticMesh, Object);

    int32 DegenerateTriangleCount = 0;
    int32 FlippedNormalCount = 0;
    TMap<int32, int32> EdgeUseCounts;
    const auto Normals = bHasNormals ? Attributes.GetVertexInstanceNormals() : TVertexInstanceAttributesConstRef<FVector3f>();

    for (const FTriangleID TriangleID : MeshDescription->Triangles().GetElementIDs())
    {
        const TArrayView<const FVertexID> Vertices = MeshDescription->GetTriangleVertices(TriangleID);
        if (Vertices.Num() < 3)
        {
            ++DegenerateTriangleCount;
            continue;
        }
        const FVector3f P0 = MeshDescription->GetVertexPosition(Vertices[0]);
        const FVector3f P1 = MeshDescription->GetVertexPosition(Vertices[1]);
        const FVector3f P2 = MeshDescription->GetVertexPosition(Vertices[2]);
        const FVector3f Cross = FVector3f::CrossProduct(P2 - P0, P1 - P0);
        if (Cross.SizeSquared() <= UE_SMALL_NUMBER)
        {
            ++DegenerateTriangleCount;
        }

        for (const FEdgeID EdgeID : MeshDescription->GetTriangleEdges(TriangleID))
        {
            EdgeUseCounts.FindOrAdd(EdgeID.GetValue()) += 1;
        }

        if (bHasNormals && Cross.SizeSquared() > UE_SMALL_NUMBER)
        {
            const TArrayView<const FVertexInstanceID> VertexInstances = MeshDescription->GetTriangleVertexInstances(TriangleID);
            FVector3f AverageNormal = FVector3f::ZeroVector;
            int32 NormalSamples = 0;
            for (const FVertexInstanceID VertexInstanceID : VertexInstances)
            {
                const FVector3f Normal = Normals[VertexInstanceID];
                if (IsFiniteVector(Normal) && Normal.SizeSquared() > UE_SMALL_NUMBER)
                {
                    AverageNormal += Normal.GetSafeNormal();
                    ++NormalSamples;
                }
            }
            if (NormalSamples > 0)
            {
                const FVector3f GeometricNormal = Cross.GetSafeNormal();
                const FVector3f SmoothedNormal = AverageNormal.GetSafeNormal();
                if (FVector3f::DotProduct(GeometricNormal, SmoothedNormal) < -0.1f)
                {
                    ++FlippedNormalCount;
                }
            }
        }
    }

    int32 NonManifoldEdgeCount = 0;
    int32 BoundaryEdgeCount = 0;
    for (const TPair<int32, int32>& Entry : EdgeUseCounts)
    {
        if (Entry.Value == 1)
        {
            ++BoundaryEdgeCount;
        }
        else if (Entry.Value > 2)
        {
            ++NonManifoldEdgeCount;
        }
    }

    int32 InvalidNormalCount = 0;
    int32 InvalidTangentCount = 0;
    if (bHasNormals || bHasTangents)
    {
        const auto Tangents = bHasTangents ? Attributes.GetVertexInstanceTangents() : TVertexInstanceAttributesConstRef<FVector3f>();
        for (const FVertexInstanceID VertexInstanceID : MeshDescription->VertexInstances().GetElementIDs())
        {
            if (bHasNormals)
            {
                const FVector3f Normal = Normals[VertexInstanceID];
                if (!IsFiniteVector(Normal) || Normal.SizeSquared() <= UE_SMALL_NUMBER)
                {
                    ++InvalidNormalCount;
                }
            }
            if (bHasTangents)
            {
                const FVector3f Tangent = Tangents[VertexInstanceID];
                if (!IsFiniteVector(Tangent) || Tangent.SizeSquared() <= UE_SMALL_NUMBER)
                {
                    ++InvalidTangentCount;
                }
            }
        }
    }

    Object->SetBoolField(TEXT("degenerate_triangles"), DegenerateTriangleCount > 0);
    Object->SetNumberField(TEXT("degenerate_triangle_count"), DegenerateTriangleCount);
    Object->SetBoolField(TEXT("non_manifold_edges"), NonManifoldEdgeCount > 0);
    Object->SetNumberField(TEXT("non_manifold_edge_count"), NonManifoldEdgeCount);
    Object->SetNumberField(TEXT("boundary_edge_count"), BoundaryEdgeCount);
    Object->SetBoolField(TEXT("flipped_normals"), FlippedNormalCount > 0);
    Object->SetNumberField(TEXT("flipped_normal_count"), FlippedNormalCount);

    TSharedRef<FJsonObject> NormalsTangents = MakeShared<FJsonObject>();
    if (!bHasNormals || !bHasTangents)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("unknown"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description is missing normal or tangent vertex-instance attributes"));
    }
    else if (InvalidNormalCount > 0)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("failed"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description contains non-finite or zero-length normals"));
    }
    else if (InvalidTangentCount > 0 || FlippedNormalCount > 0)
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("checked_with_warnings"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source mesh description has tangent or normal-orientation warnings; UE render data may still rebuild tangents, but the source asset requires review"));
    }
    else
    {
        NormalsTangents->SetStringField(TEXT("status"), TEXT("checked"));
        NormalsTangents->SetStringField(TEXT("reason"), TEXT("LOD0 source normal and tangent samples are finite and non-zero"));
    }
    NormalsTangents->SetBoolField(TEXT("has_normals"), bHasNormals);
    NormalsTangents->SetBoolField(TEXT("has_tangents"), bHasTangents);
    NormalsTangents->SetNumberField(TEXT("vertex_instance_count"), MeshDescription->VertexInstances().Num());
    NormalsTangents->SetNumberField(TEXT("invalid_normal_count"), InvalidNormalCount);
    NormalsTangents->SetNumberField(TEXT("invalid_tangent_count"), InvalidTangentCount);
    NormalsTangents->SetNumberField(TEXT("normal_orientation_mismatch_count"), FlippedNormalCount);
    Object->SetObjectField(TEXT("normals_tangents"), NormalsTangents);

    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildTextureReportJson(UObject* Asset)
{
    UTexture2D* Texture = Cast<UTexture2D>(Asset);
    if (!Texture)
    {
        return WriteJson(ErrorObject(TEXT("textures"), AssetPath(Asset), TEXT("asset is not a UTexture2D")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("textures"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Texture));
    Object->SetStringField(TEXT("asset_class"), Texture->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));

    int32 Width = Texture->GetSizeX();
    int32 Height = Texture->GetSizeY();
    int64 MemoryEstimate = Texture->CalcTextureMemorySizeEnum(TMC_AllMips);
    FString DimensionsSource = TEXT("platform_data");
    FString FormatSource = TEXT("platform_data");
    EPixelFormat PixelFormat = Texture->GetPixelFormat();

#if WITH_EDITORONLY_DATA
    if (Texture->Source.IsValid())
    {
        if (Width <= 0 || Height <= 0)
        {
            Width = Texture->Source.GetSizeX();
            Height = Texture->Source.GetSizeY();
            DimensionsSource = TEXT("source_data");
        }
        const ETextureSourceFormat SourceFormatForFallback = Texture->Source.GetFormat();
        const int32 SourceFormatIndexForFallback = static_cast<int32>(SourceFormatForFallback);
        if (PixelFormat == PF_Unknown && SourceFormatIndexForFallback > 0 && SourceFormatIndexForFallback < TSF_MAX)
        {
            PixelFormat = GTextureSourceFormats[SourceFormatForFallback].PixelFormat;
            FormatSource = TEXT("source_data");
        }
        if (MemoryEstimate <= 0 && SourceFormatIndexForFallback > 0 && SourceFormatIndexForFallback < TSF_MAX)
        {
            MemoryEstimate =
                static_cast<int64>(Texture->Source.GetSizeX())
                * static_cast<int64>(Texture->Source.GetSizeY())
                * static_cast<int64>(FMath::Max(1, Texture->Source.GetNumSlices()))
                * static_cast<int64>(GTextureSourceFormats[SourceFormatForFallback].BytesPerPixel);
        }
    }
#endif

    TSharedRef<FJsonObject> Dimensions = MakeShared<FJsonObject>();
    Dimensions->SetNumberField(TEXT("width"), Width);
    Dimensions->SetNumberField(TEXT("height"), Height);
    Object->SetObjectField(TEXT("dimensions"), Dimensions);
    Object->SetStringField(TEXT("dimensions_source"), DimensionsSource);
    Object->SetBoolField(TEXT("power_of_two"), IsPowerOfTwo(Width) && IsPowerOfTwo(Height));

    const int32 PixelFormatIndex = static_cast<int32>(PixelFormat);
    Object->SetStringField(TEXT("format"), PixelFormatIndex >= 0 && PixelFormatIndex < PF_MAX ? FString(GPixelFormats[PixelFormat].Name) : EnumToString(PixelFormat));
    Object->SetStringField(TEXT("format_source"), FormatSource);
    Object->SetStringField(TEXT("pixel_format_enum"), EnumToString(PixelFormat));
    Object->SetNumberField(TEXT("pixel_format_code"), PixelFormatIndex);
    Object->SetNumberField(TEXT("memory_estimate"), MemoryEstimate);

    const TextureMipGenSettings MipGenSettings = static_cast<TextureMipGenSettings>(Texture->MipGenSettings.GetValue());
    Object->SetStringField(TEXT("mip_gen_settings"), EnumToString(MipGenSettings));
    Object->SetBoolField(TEXT("mipmaps"), MipGenSettings != TMGS_NoMipmaps);
    Object->SetStringField(TEXT("compression"), EnumToString(static_cast<TextureCompressionSettings>(Texture->CompressionSettings.GetValue())));
    Object->SetBoolField(TEXT("srgb"), Texture->SRGB != 0);
    Object->SetStringField(TEXT("lod_group"), EnumToString(static_cast<TextureGroup>(Texture->LODGroup.GetValue())));
    Object->SetBoolField(TEXT("virtual_texture_streaming"), Texture->VirtualTextureStreaming != 0);

#if WITH_EDITORONLY_DATA
    if (Texture->Source.IsValid())
    {
        const ETextureSourceFormat SourceFormat = Texture->Source.GetFormat();
        const int32 SourceFormatIndex = static_cast<int32>(SourceFormat);
        Object->SetStringField(TEXT("source_format"), SourceFormatIndex >= 0 && SourceFormatIndex < TSF_MAX ? FString(GTextureSourceFormats[SourceFormat].Name) : EnumToString(SourceFormat));
        Object->SetStringField(TEXT("source_format_enum"), EnumToString(SourceFormat));
        Object->SetStringField(TEXT("source_compression"), Texture->Source.GetSourceCompressionAsString());
        Object->SetBoolField(TEXT("source_is_compressed"), Texture->Source.IsSourceCompressed());

        TSharedRef<FJsonObject> SourceDimensions = MakeShared<FJsonObject>();
        SourceDimensions->SetNumberField(TEXT("width"), Texture->Source.GetSizeX());
        SourceDimensions->SetNumberField(TEXT("height"), Texture->Source.GetSizeY());
        SourceDimensions->SetNumberField(TEXT("slices"), Texture->Source.GetNumSlices());
        SourceDimensions->SetNumberField(TEXT("mips"), Texture->Source.GetNumMips());
        Object->SetObjectField(TEXT("source_dimensions"), SourceDimensions);
    }
    else
    {
        Object->SetStringField(TEXT("source_format"), TEXT("unknown"));
        Object->SetArrayField(TEXT("errors"), SingleStringArray(TEXT("texture source data is unavailable")));
    }
#endif

    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildMaterialReportJson(UObject* Asset)
{
    if (UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset))
    {
        TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
        const UMaterialFunction* BaseFunction = MaterialFunction->GetBaseFunction();
        Object->SetStringField(TEXT("domain"), TEXT("material_functions"));
        Object->SetStringField(TEXT("asset_path"), AssetPath(MaterialFunction));
        Object->SetStringField(TEXT("asset_class"), MaterialFunction->GetClass()->GetName());
        Object->SetStringField(TEXT("status"), TEXT("extracted"));
        Object->SetStringField(TEXT("usage"), EnumToString(MaterialFunction->GetMaterialFunctionUsage()));
        Object->SetStringField(TEXT("base_function"), AssetPath(BaseFunction));
#if WITH_EDITOR
        Object->SetStringField(TEXT("description"), MaterialFunction->GetDescription());
        Object->SetStringField(TEXT("user_exposed_caption"), MaterialFunction->GetUserExposedCaption());
        Object->SetStringField(TEXT("preview_material"), AssetPath(MaterialFunction->GetPreviewMaterial()));
#endif
        TSharedRef<FJsonObject> Graph = BuildMaterialFunctionGraphObject(MaterialFunction);
        Object->SetObjectField(TEXT("graph"), Graph);

        double NodeCount = 0.0;
        double OutputCount = 0.0;
        double InputCount = 0.0;
        Graph->TryGetNumberField(TEXT("node_count"), NodeCount);
        Graph->TryGetNumberField(TEXT("function_output_count"), OutputCount);
        Graph->TryGetNumberField(TEXT("function_input_count"), InputCount);
        TArray<TSharedPtr<FJsonValue>> Issues;
        FString GraphStatus;
        const bool bGraphExtracted = Graph->TryGetStringField(TEXT("status"), GraphStatus) && GraphStatus == TEXT("extracted");
        if (!bGraphExtracted)
        {
            Issues.Add(StringValue(TEXT("material_function.graph_unavailable")));
        }
        if (NodeCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.graph_empty")));
        }
        if (OutputCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.output_missing")));
        }
        const EMaterialFunctionUsage Usage = MaterialFunction->GetMaterialFunctionUsage();
        if ((Usage == EMaterialFunctionUsage::MaterialLayer || Usage == EMaterialFunctionUsage::MaterialLayerBlend) && OutputCount <= 0.0)
        {
            Issues.Add(StringValue(TEXT("material_function.layer_output_missing")));
        }
        if (Usage == EMaterialFunctionUsage::MaterialLayerBlend && InputCount < 2.0)
        {
            Issues.Add(StringValue(TEXT("material_function.layer_blend_inputs_missing")));
        }
        Object->SetArrayField(TEXT("validation_issues"), Issues);
        Object->SetNumberField(TEXT("validation_issue_count"), Issues.Num());
        Object->SetStringField(TEXT("validation_status"), Issues.Num() == 0 ? TEXT("passed") : TEXT("failed"));
        Object->SetStringField(TEXT("compile_status"), TEXT("not_applicable"));
        return WriteJson(Object);
    }

    UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset);
    if (!MaterialInterface)
    {
        return WriteJson(ErrorObject(TEXT("materials"), AssetPath(Asset), TEXT("asset is neither a UMaterialInterface nor a UMaterialFunctionInterface")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    const UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface);
    Object->SetStringField(TEXT("domain"), MaterialInstance ? TEXT("material_instances") : TEXT("materials"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(MaterialInterface));
    Object->SetStringField(TEXT("asset_class"), MaterialInterface->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));

    const UMaterial* BaseMaterial = MaterialInterface->GetMaterial();
    Object->SetStringField(TEXT("base_material"), AssetPath(BaseMaterial));
    if (MaterialInstance)
    {
        Object->SetStringField(TEXT("parent"), AssetPath(MaterialInstance->Parent));

        TArray<TSharedPtr<FJsonValue>> ScalarOverrides;
        for (const FScalarParameterValue& Parameter : MaterialInstance->ScalarParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetNumberField(TEXT("value"), Parameter.ParameterValue);
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            ScalarOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("scalar_parameter_overrides"), ScalarOverrides);
        Object->SetNumberField(TEXT("scalar_parameter_override_count"), ScalarOverrides.Num());

        TArray<TSharedPtr<FJsonValue>> VectorOverrides;
        for (const FVectorParameterValue& Parameter : MaterialInstance->VectorParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetNumberField(TEXT("r"), Parameter.ParameterValue.R);
            ParameterObject->SetNumberField(TEXT("g"), Parameter.ParameterValue.G);
            ParameterObject->SetNumberField(TEXT("b"), Parameter.ParameterValue.B);
            ParameterObject->SetNumberField(TEXT("a"), Parameter.ParameterValue.A);
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            VectorOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("vector_parameter_overrides"), VectorOverrides);
        Object->SetNumberField(TEXT("vector_parameter_override_count"), VectorOverrides.Num());

        TArray<TSharedPtr<FJsonValue>> TextureOverrides;
        for (const FTextureParameterValue& Parameter : MaterialInstance->TextureParameterValues)
        {
            TSharedRef<FJsonObject> ParameterObject = MakeShared<FJsonObject>();
            ParameterObject->SetStringField(TEXT("name"), Parameter.ParameterInfo.Name.ToString());
            ParameterObject->SetStringField(TEXT("texture"), AssetPath(Parameter.ParameterValue));
            ParameterObject->SetStringField(TEXT("association"), StaticEnum<EMaterialParameterAssociation>()->GetNameStringByValue(static_cast<int64>(Parameter.ParameterInfo.Association)));
            ParameterObject->SetNumberField(TEXT("index"), Parameter.ParameterInfo.Index);
            ParameterObject->SetStringField(TEXT("expression_guid"), Parameter.ExpressionGUID.ToString(EGuidFormats::DigitsWithHyphens));
            TextureOverrides.Add(ObjectValue(ParameterObject));
        }
        Object->SetArrayField(TEXT("texture_parameter_overrides"), TextureOverrides);
        Object->SetNumberField(TEXT("texture_parameter_override_count"), TextureOverrides.Num());
    }
    if (BaseMaterial)
    {
        Object->SetStringField(TEXT("material_domain"), EnumToString(static_cast<EMaterialDomain>(BaseMaterial->MaterialDomain.GetValue())));
        Object->SetStringField(TEXT("blend_mode"), EnumToString(static_cast<EBlendMode>(BaseMaterial->BlendMode.GetValue())));
        Object->SetStringField(TEXT("shading_models"), GetShadingModelFieldString(BaseMaterial->GetShadingModels()));
        Object->SetStringField(TEXT("shading_model"), GetShadingModelString(BaseMaterial->GetShadingModels().GetFirstShadingModel()));
        Object->SetBoolField(TEXT("shading_model_unlit"), BaseMaterial->GetShadingModels().IsUnlit());
        Object->SetBoolField(TEXT("shading_model_lit"), BaseMaterial->GetShadingModels().IsLit());
        Object->SetBoolField(TEXT("used_with_particle_sprites"), BaseMaterial->bUsedWithParticleSprites);
        Object->SetBoolField(TEXT("used_with_skeletal_mesh"), BaseMaterial->bUsedWithSkeletalMesh);
        Object->SetBoolField(TEXT("used_with_niagara_sprites"), BaseMaterial->bUsedWithNiagaraSprites);
        Object->SetBoolField(TEXT("used_with_niagara_mesh_particles"), BaseMaterial->bUsedWithNiagaraMeshParticles);
        Object->SetBoolField(TEXT("check_usage_particle_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_ParticleSprites));
        Object->SetBoolField(TEXT("check_usage_skeletal_mesh"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_SkeletalMesh));
        Object->SetBoolField(TEXT("check_usage_niagara_sprites"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraSprites));
        Object->SetBoolField(TEXT("check_usage_niagara_mesh_particles"), MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_NiagaraMeshParticles));
        Object->SetNumberField(TEXT("opacity_mask_clip_value"), BaseMaterial->OpacityMaskClipValue);
    }
    Object->SetObjectField(TEXT("graph"), BuildMaterialGraphObject(BaseMaterial));

    TArray<UTexture*> UsedTextures;
    MaterialInterface->GetUsedTextures(UsedTextures, TOptional<EMaterialQualityLevel::Type>(), TOptional<EShaderPlatform>());
    TArray<FString> UsedTexturePaths;
    UsedTexturePaths.Reserve(UsedTextures.Num());
    for (const UTexture* Texture : UsedTextures)
    {
        UsedTexturePaths.Add(AssetPath(Texture));
    }
    Object->SetArrayField(TEXT("used_textures"), StringArray(UsedTexturePaths));

    EShaderPlatform AnalysisShaderPlatform = GMaxRHIShaderPlatform;
    if (AnalysisShaderPlatform == SP_NumPlatforms)
    {
        AnalysisShaderPlatform = GetFeatureLevelShaderPlatform(GMaxRHIFeatureLevel);
    }

    MaterialInterface->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
    FMaterialResource* Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
    if (!Resource)
    {
        MaterialInterface->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
        Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
    }
    if (!Resource && BaseMaterial)
    {
        const_cast<UMaterial*>(BaseMaterial)->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
        Resource = MaterialInterface->GetMaterialResource(AnalysisShaderPlatform);
    }
    Object->SetStringField(TEXT("shader_platform"), ShaderPlatformToString(AnalysisShaderPlatform));
    Object->SetNumberField(TEXT("shader_platform_code"), static_cast<int32>(AnalysisShaderPlatform));
    if (!Resource)
    {
        Object->SetStringField(TEXT("compile_status"), TEXT("unknown"));
        Object->SetArrayField(TEXT("compile_errors"), SingleStringArray(TEXT("material resource is unavailable after synchronous ForceRecompileForRendering and CacheShaders")));
        return WriteJson(Object);
    }

    FMaterialAnalysisResult Analysis;
    MaterialInterface->AnalyzeMaterialTranslationOutput(Resource, AnalysisShaderPlatform, true, Analysis);
    Object->SetBoolField(TEXT("translation_success"), Analysis.bTranslationSuccess);
    Object->SetNumberField(TEXT("estimated_texture_samples_vs"), Analysis.EstimatedNumTextureSamplesVS);
    Object->SetNumberField(TEXT("estimated_texture_samples_ps"), Analysis.EstimatedNumTextureSamplesPS);

    TArray<TSharedPtr<FJsonValue>> PropertyAnalyses;
    struct FPropertyToAnalyze
    {
        EMaterialProperty Property;
        const TCHAR* Name;
    };
    const FPropertyToAnalyze PropertiesToAnalyze[] = {
        {MP_BaseColor, TEXT("base_color")},
        {MP_Metallic, TEXT("metallic")},
        {MP_Roughness, TEXT("roughness")},
        {MP_Normal, TEXT("normal")},
        {MP_EmissiveColor, TEXT("emissive_color")},
        {MP_Opacity, TEXT("opacity")},
        {MP_OpacityMask, TEXT("opacity_mask")},
        {MP_AmbientOcclusion, TEXT("ambient_occlusion")},
        {MP_WorldPositionOffset, TEXT("world_position_offset")}
    };
    for (const FPropertyToAnalyze& PropertyToAnalyze : PropertiesToAnalyze)
    {
        FMaterialAnalysisResult PropertyAnalysis;
        MaterialInterface->AnalyzeMaterialPropertyEx(PropertyToAnalyze.Property, PropertyAnalysis);
        TSharedRef<FJsonObject> PropertyObject = MakeShared<FJsonObject>();
        PropertyObject->SetStringField(TEXT("property"), PropertyToAnalyze.Name);
        PropertyObject->SetNumberField(TEXT("texture_coordinate_count"), PropertyAnalysis.TextureCoordinates.FindLast(true) + 1);
        PropertyObject->SetBoolField(TEXT("requires_vertex_data"), PropertyAnalysis.bRequiresVertexData);
        PropertyObject->SetNumberField(TEXT("estimated_texture_samples_vs"), PropertyAnalysis.EstimatedNumTextureSamplesVS);
        PropertyObject->SetNumberField(TEXT("estimated_texture_samples_ps"), PropertyAnalysis.EstimatedNumTextureSamplesPS);
        PropertyAnalyses.Add(ObjectValue(PropertyObject));
    }
    Object->SetArrayField(TEXT("property_analysis"), PropertyAnalyses);

    const TArray<FString>& CompileErrors = Resource->GetCompileErrors();
    Object->SetArrayField(TEXT("compile_errors"), StringArray(CompileErrors));
    Object->SetStringField(TEXT("compile_status"), (Analysis.bTranslationSuccess && CompileErrors.Num() == 0) ? TEXT("passed") : TEXT("failed"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildSkeletalMeshReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("Skeleton"));
    RawProperties.Add(TEXT("PhysicsAsset"));
    RawProperties.Add(TEXT("LODInfo"));
    RawProperties.Add(TEXT("ImportedBounds"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("skeletal_meshes"), Asset, RawProperties);
    USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Asset);

    TArray<FString> SkeletonCandidates;
    SkeletonCandidates.Add(TEXT("Skeleton"));
    SkeletonCandidates.Add(TEXT("skeleton"));
    SetFirstAvailableProperty(Object, Asset, TEXT("skeleton"), SkeletonCandidates, TEXT("Skeletal mesh skeleton was not readable through reflection"));

    TArray<FString> PhysicsCandidates;
    PhysicsCandidates.Add(TEXT("PhysicsAsset"));
    PhysicsCandidates.Add(TEXT("physics_asset"));
    SetFirstAvailableProperty(Object, Asset, TEXT("physics_asset"), PhysicsCandidates, TEXT("Physics asset was not readable through reflection"));

    AddSkeletalMeshWeightQuality(SkeletalMesh, Object);
    AddSkeletalMaterialSlotQuality(SkeletalMesh, Object);
    AddSkeletalBindPoseQuality(SkeletalMesh, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildAnimationReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("SequenceLength"));
    RawProperties.Add(TEXT("NumberOfSampledKeys"));
    RawProperties.Add(TEXT("bEnableRootMotion"));
    RawProperties.Add(TEXT("RootMotionRootLock"));
    RawProperties.Add(TEXT("RawCurveData"));
    RawProperties.Add(TEXT("Notifies"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("animations"), Asset, RawProperties);

    TArray<FString> DurationCandidates;
    DurationCandidates.Add(TEXT("SequenceLength"));
    DurationCandidates.Add(TEXT("sequence_length"));
    SetFirstAvailableProperty(Object, Asset, TEXT("duration"), DurationCandidates, TEXT("Animation duration was not readable through reflection"));

    TArray<FString> FrameCandidates;
    FrameCandidates.Add(TEXT("NumberOfSampledKeys"));
    FrameCandidates.Add(TEXT("number_of_sampled_keys"));
    SetFirstAvailableProperty(Object, Asset, TEXT("frame_count"), FrameCandidates, TEXT("Animation frame count was not readable through reflection"));

    TArray<FString> RootCandidates;
    RootCandidates.Add(TEXT("bEnableRootMotion"));
    RootCandidates.Add(TEXT("RootMotionRootLock"));
    SetFirstAvailableProperty(Object, Asset, TEXT("root_motion"), RootCandidates, TEXT("Root-motion settings were not readable through reflection"));

    TArray<FString> CurveCandidates;
    CurveCandidates.Add(TEXT("RawCurveData"));
    CurveCandidates.Add(TEXT("DataModel"));
    SetFirstAvailableProperty(Object, Asset, TEXT("curves"), CurveCandidates, TEXT("Animation curve data was not readable through reflection"));

    TArray<FString> NotifyCandidates;
    NotifyCandidates.Add(TEXT("Notifies"));
    NotifyCandidates.Add(TEXT("AnimNotifies"));
    SetFirstAvailableProperty(Object, Asset, TEXT("notifies"), NotifyCandidates, TEXT("Animation notifies were not readable through reflection"));

    TSharedRef<FJsonObject> LoopPolicy = MakeShared<FJsonObject>();
    LoopPolicy->SetStringField(TEXT("status"), TEXT("not_applicable_asset_level"));
    LoopPolicy->SetStringField(TEXT("reason"), TEXT("AnimSequence looping is controlled by animation players, montages, or gameplay policy rather than a standalone asset property"));
    LoopPolicy->SetBoolField(TEXT("asset_has_loop_flag"), false);
    Object->SetObjectField(TEXT("loop"), LoopPolicy);
    AddAnimationSequenceQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildControlRigReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("GeneratedClass"));
    RawProperties.Add(TEXT("Skeleton"));
    RawProperties.Add(TEXT("Hierarchy"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("control_rig"), Asset, RawProperties);

    TArray<FString> DependencyCandidates;
    DependencyCandidates.Add(TEXT("GeneratedClass"));
    DependencyCandidates.Add(TEXT("Skeleton"));
    SetFirstAvailableProperty(Object, Asset, TEXT("dependencies"), DependencyCandidates, TEXT("Control Rig dependencies were not readable through reflection"));

    AddControlRigBlueprintQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildNiagaraReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("EmitterHandles"));
    RawProperties.Add(TEXT("FixedBounds"));
    RawProperties.Add(TEXT("ScalabilityOverrides"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("niagara_vfx"), Asset, RawProperties);

    TArray<FString> EmitterCandidates;
    EmitterCandidates.Add(TEXT("EmitterHandles"));
    EmitterCandidates.Add(TEXT("emitters"));
    SetFirstAvailableProperty(Object, Asset, TEXT("emitters"), EmitterCandidates, TEXT("Niagara emitters were not readable through reflection"));

    TArray<FString> BoundsCandidates;
    BoundsCandidates.Add(TEXT("FixedBounds"));
    BoundsCandidates.Add(TEXT("bounds"));
    SetFirstAvailableProperty(Object, Asset, TEXT("bounds"), BoundsCandidates, TEXT("Niagara bounds were not readable through reflection"));

    AddNiagaraSystemQuality(Asset, Object);
    return WriteJson(Object);
}

FString AttenuationShapeToString(const EAttenuationShape::Type Value)
{
    switch (Value)
    {
    case EAttenuationShape::Sphere:
        return TEXT("Sphere");
    case EAttenuationShape::Capsule:
        return TEXT("Capsule");
    case EAttenuationShape::Box:
        return TEXT("Box");
    case EAttenuationShape::Cone:
        return TEXT("Cone");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString MaxConcurrentResolutionRuleToString(const EMaxConcurrentResolutionRule::Type Value)
{
    switch (Value)
    {
    case EMaxConcurrentResolutionRule::PreventNew:
        return TEXT("PreventNew");
    case EMaxConcurrentResolutionRule::StopOldest:
        return TEXT("StopOldest");
    case EMaxConcurrentResolutionRule::StopFarthestThenPreventNew:
        return TEXT("StopFarthestThenPreventNew");
    case EMaxConcurrentResolutionRule::StopFarthestThenOldest:
        return TEXT("StopFarthestThenOldest");
    case EMaxConcurrentResolutionRule::StopLowestPriority:
        return TEXT("StopLowestPriority");
    case EMaxConcurrentResolutionRule::StopQuietest:
        return TEXT("StopQuietest");
    case EMaxConcurrentResolutionRule::StopLowestPriorityThenPreventNew:
        return TEXT("StopLowestPriorityThenPreventNew");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

FString ConcurrencyVolumeScaleModeToString(const EConcurrencyVolumeScaleMode Value)
{
    switch (Value)
    {
    case EConcurrencyVolumeScaleMode::Default:
        return TEXT("Default");
    case EConcurrencyVolumeScaleMode::Distance:
        return TEXT("Distance");
    case EConcurrencyVolumeScaleMode::Priority:
        return TEXT("Priority");
    default:
        return FString::Printf(TEXT("%d"), static_cast<int32>(Value));
    }
}

TSharedRef<FJsonObject> VectorObject(const FVector& Value)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("x"), Value.X);
    Object->SetNumberField(TEXT("y"), Value.Y);
    Object->SetNumberField(TEXT("z"), Value.Z);
    return Object;
}

void AddAttenuationSettingsFields(const FSoundAttenuationSettings& Settings, const TSharedRef<FJsonObject>& Object)
{
    Object->SetBoolField(TEXT("attenuate_enabled"), Settings.bAttenuate != 0);
    Object->SetBoolField(TEXT("spatialization_enabled"), Settings.bSpatialize != 0);
    Object->SetStringField(TEXT("distance_algorithm"), EnumToString(Settings.DistanceAlgorithm));
    Object->SetStringField(TEXT("attenuation_shape"), AttenuationShapeToString(static_cast<EAttenuationShape::Type>(Settings.AttenuationShape.GetValue())));
    Object->SetObjectField(TEXT("attenuation_shape_extents"), VectorObject(Settings.AttenuationShapeExtents));
    Object->SetNumberField(TEXT("falloff_distance"), Settings.FalloffDistance);
    Object->SetBoolField(TEXT("air_absorption_enabled"), Settings.bAttenuateWithLPF != 0);
    Object->SetBoolField(TEXT("occlusion_enabled"), Settings.bEnableOcclusion != 0);
    Object->SetBoolField(TEXT("reverb_send_enabled"), Settings.bEnableReverbSend != 0);
}

void AddConcurrencySettingsFields(const FSoundConcurrencySettings& Settings, const TSharedRef<FJsonObject>& Object)
{
    Object->SetNumberField(TEXT("max_count"), Settings.GetMaxCount());
    Object->SetStringField(TEXT("resolution_rule"), MaxConcurrentResolutionRuleToString(static_cast<EMaxConcurrentResolutionRule::Type>(Settings.ResolutionRule.GetValue())));
    Object->SetBoolField(TEXT("limit_to_owner"), Settings.bLimitToOwner != 0);
    Object->SetNumberField(TEXT("retrigger_time"), Settings.RetriggerTime);
    Object->SetStringField(TEXT("volume_scale_mode"), ConcurrencyVolumeScaleModeToString(Settings.VolumeScaleMode));
    Object->SetNumberField(TEXT("volume_scale_attack_time"), Settings.VolumeScaleAttackTime);
    Object->SetNumberField(TEXT("volume_scale_release_time"), Settings.VolumeScaleReleaseTime);
}

FString UCodexAssetAutomationBPLibrary::BuildAudioReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("Duration"));
    RawProperties.Add(TEXT("SampleRate"));
    RawProperties.Add(TEXT("NumChannels"));
    RawProperties.Add(TEXT("SoundAssetCompressionType"));
    RawProperties.Add(TEXT("CompressionQuality"));
    RawProperties.Add(TEXT("bLooping"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("audio"), Asset, RawProperties);

    TArray<FString> DurationCandidates;
    DurationCandidates.Add(TEXT("Duration"));
    DurationCandidates.Add(TEXT("duration"));
    SetFirstAvailableProperty(Object, Asset, TEXT("duration"), DurationCandidates, TEXT("Audio duration was not readable through reflection"));

    TArray<FString> SampleRateCandidates;
    SampleRateCandidates.Add(TEXT("SampleRate"));
    SampleRateCandidates.Add(TEXT("SampleRateQuality"));
    SetFirstAvailableProperty(Object, Asset, TEXT("sample_rate"), SampleRateCandidates, TEXT("Audio sample rate was not readable through reflection"));

    TArray<FString> ChannelCandidates;
    ChannelCandidates.Add(TEXT("NumChannels"));
    ChannelCandidates.Add(TEXT("channels"));
    SetFirstAvailableProperty(Object, Asset, TEXT("channels"), ChannelCandidates, TEXT("Audio channel count was not readable through reflection"));

    TArray<FString> CompressionCandidates;
    CompressionCandidates.Add(TEXT("SoundAssetCompressionType"));
    CompressionCandidates.Add(TEXT("CompressionQuality"));
    SetFirstAvailableProperty(Object, Asset, TEXT("compression"), CompressionCandidates, TEXT("Audio compression was not readable through reflection"));

    TArray<FString> LoopCandidates;
    LoopCandidates.Add(TEXT("bLooping"));
    LoopCandidates.Add(TEXT("Looping"));
    SetFirstAvailableProperty(Object, Asset, TEXT("loop"), LoopCandidates, TEXT("Audio loop setting was not readable through reflection"));

    Object->SetStringField(TEXT("format"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());

    USoundWave* SoundWave = Cast<USoundWave>(Asset);
    USoundBase* SoundBase = Cast<USoundBase>(Asset);
    if (IsValid(SoundBase))
    {
        Object->SetStringField(TEXT("virtualization_mode"), EnumToString(SoundBase->VirtualizationMode));

        TSharedRef<FJsonObject> Attenuation = MakeShared<FJsonObject>();
        if (IsValid(SoundBase->AttenuationSettings))
        {
            Attenuation->SetStringField(TEXT("status"), TEXT("checked"));
            Attenuation->SetStringField(TEXT("settings_asset"), SoundBase->AttenuationSettings->GetPathName());
            AddAttenuationSettingsFields(SoundBase->AttenuationSettings->Attenuation, Attenuation);
        }
        else
        {
            Attenuation->SetStringField(TEXT("status"), TEXT("not_configured"));
            Attenuation->SetStringField(TEXT("settings_asset"), FString());
        }
        Object->SetObjectField(TEXT("attenuation"), Attenuation);

        TSharedRef<FJsonObject> Concurrency = MakeShared<FJsonObject>();
        Concurrency->SetStringField(TEXT("status"), TEXT("checked"));
        Concurrency->SetBoolField(TEXT("override_enabled"), SoundBase->bOverrideConcurrency != 0);
        Concurrency->SetNumberField(TEXT("concurrency_set_count"), SoundBase->ConcurrencySet.Num());
        TArray<TSharedPtr<FJsonValue>> ConcurrencyAssets;
        for (const TObjectPtr<USoundConcurrency>& ConcurrencyAssetPtr : SoundBase->ConcurrencySet)
        {
            USoundConcurrency* ConcurrencyAsset = ConcurrencyAssetPtr.Get();
            if (!IsValid(ConcurrencyAsset))
            {
                continue;
            }
            TSharedRef<FJsonObject> ConcurrencyAssetObject = MakeShared<FJsonObject>();
            ConcurrencyAssetObject->SetStringField(TEXT("settings_asset"), ConcurrencyAsset->GetPathName());
            AddConcurrencySettingsFields(ConcurrencyAsset->Concurrency, ConcurrencyAssetObject);
            ConcurrencyAssets.Add(ObjectValue(ConcurrencyAssetObject));
        }
        Concurrency->SetArrayField(TEXT("settings_assets"), ConcurrencyAssets);
        if (SoundBase->bOverrideConcurrency)
        {
            TSharedRef<FJsonObject> Override = MakeShared<FJsonObject>();
            AddConcurrencySettingsFields(SoundBase->ConcurrencyOverrides, Override);
            Concurrency->SetObjectField(TEXT("override"), Override);
        }
        Object->SetObjectField(TEXT("concurrency"), Concurrency);
    }
    else
    {
        SetUnknownField(Object, TEXT("sound_base"), TEXT("Asset is not a valid USoundBase"));
    }

    TSharedRef<FJsonObject> MemoryEstimate = MakeShared<FJsonObject>();
    if (IsValid(SoundWave))
    {
        const SIZE_T EstimatedTotalBytes = SoundWave->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
        const SIZE_T ExclusiveRuntimeBytes = SoundWave->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
        MemoryEstimate->SetStringField(TEXT("status"), TEXT("checked"));
        MemoryEstimate->SetStringField(TEXT("method"), TEXT("USoundWave::GetResourceSizeBytes plus editor imported PCM extraction"));
        MemoryEstimate->SetNumberField(TEXT("estimated_total_bytes"), static_cast<double>(EstimatedTotalBytes));
        MemoryEstimate->SetNumberField(TEXT("exclusive_runtime_bytes"), static_cast<double>(ExclusiveRuntimeBytes));
#if WITH_EDITOR
        TArray<uint8> ImportedPcmData;
        uint32 ImportedSampleRate = 0;
        uint16 ImportedChannels = 0;
        if (SoundWave->GetImportedSoundWaveData(ImportedPcmData, ImportedSampleRate, ImportedChannels))
        {
            MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("available"));
            MemoryEstimate->SetNumberField(TEXT("imported_pcm_bytes"), static_cast<double>(ImportedPcmData.Num()));
            MemoryEstimate->SetNumberField(TEXT("imported_sample_rate"), static_cast<double>(ImportedSampleRate));
            MemoryEstimate->SetNumberField(TEXT("imported_channels"), static_cast<double>(ImportedChannels));
        }
        else
        {
            MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("unavailable"));
            MemoryEstimate->SetStringField(TEXT("imported_pcm_note"), TEXT("Source PCM bulk data was not available for this SoundWave"));
        }
#else
        MemoryEstimate->SetStringField(TEXT("imported_pcm_status"), TEXT("not_available_without_editor"));
#endif
    }
    else
    {
        MemoryEstimate->SetStringField(TEXT("status"), IsValid(Asset) ? TEXT("not_applicable") : TEXT("unknown"));
        MemoryEstimate->SetStringField(TEXT("reason"), IsValid(Asset) ? TEXT("Asset is not a SoundWave") : TEXT("Asset is not valid"));
    }
    Object->SetObjectField(TEXT("memory_estimate"), MemoryEstimate);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildWidgetReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("WidgetTree"));
    RawProperties.Add(TEXT("GeneratedClass"));
    RawProperties.Add(TEXT("Animations"));
    RawProperties.Add(TEXT("DesignerFlags"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("widgets_ui"), Asset, RawProperties);

    TArray<FString> TreeCandidates;
    TreeCandidates.Add(TEXT("WidgetTree"));
    TreeCandidates.Add(TEXT("widget_tree"));
    SetFirstAvailableProperty(Object, Asset, TEXT("widget_tree"), TreeCandidates, TEXT("Widget tree was not readable through reflection"));

    AddWidgetBlueprintQuality(Asset, Object);
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildActorBlueprintReportJson(UObject* Asset)
{
    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!Blueprint)
    {
        return WriteJson(ErrorObject(TEXT("actor_blueprints"), AssetPath(Asset), TEXT("asset is not a UBlueprint")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("actor_blueprints"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Blueprint));
    Object->SetStringField(TEXT("asset_class"), Blueprint->GetClass()->GetName());
    Object->SetStringField(TEXT("parent_class"), IsValid(Blueprint->ParentClass) ? Blueprint->ParentClass->GetPathName() : FString());
    Object->SetStringField(TEXT("generated_class"), IsValid(Blueprint->GeneratedClass) ? Blueprint->GeneratedClass->GetPathName() : FString());
    Object->SetStringField(TEXT("blueprint_status"), BlueprintStatusToString(static_cast<EBlueprintStatus>(Blueprint->Status.GetValue())));
    Object->SetBoolField(TEXT("generated_class_is_actor"), Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()));
    Object->SetStringField(TEXT("compile_status"), (Blueprint->GeneratedClass && Blueprint->Status.GetValue() != BS_Error) ? TEXT("passed") : TEXT("failed"));

    const FString ShowcaseMetadata = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleShowcaseBlueprint"));
    const bool bRequiresVehicleContract = ShowcaseMetadata.Equals(TEXT("true"), ESearchCase::IgnoreCase)
        || Blueprint->GetPathName().Contains(TEXT("CodexVehicleShowcase"), ESearchCase::IgnoreCase);
    Object->SetBoolField(TEXT("codex_vehicle_showcase_contract_required"), bRequiresVehicleContract);
    Object->SetStringField(TEXT("codex_authoring_source"), GetAssetMetadataValue(Blueprint, TEXT("CodexAuthoringSource")));

    const FString ExpectedSkeletalMeshPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleSkeletalMesh"));
    const FString ExpectedPaintMaterialPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehiclePaintMaterial"));
    const FString ExpectedNiagaraPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleNiagaraSystem"));
    const FString ExpectedControlRigPath = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleControlRig"));
    const FString ExpectedTailpipeSocket = GetAssetMetadataValue(Blueprint, TEXT("CodexVehicleTailpipeSocket"));

    TSharedRef<FJsonObject> Expected = MakeShared<FJsonObject>();
    Expected->SetStringField(TEXT("skeletal_mesh"), ExpectedSkeletalMeshPath);
    Expected->SetStringField(TEXT("paint_material"), ExpectedPaintMaterialPath);
    Expected->SetStringField(TEXT("niagara_system"), ExpectedNiagaraPath);
    Expected->SetStringField(TEXT("control_rig"), ExpectedControlRigPath);
    Expected->SetStringField(TEXT("tailpipe_socket"), ExpectedTailpipeSocket);
    Object->SetObjectField(TEXT("expected_assets"), Expected);

    TArray<TSharedPtr<FJsonValue>> ComponentObjects;
    TArray<FString> ContractFailures;
    int32 SceneComponentCount = 0;
    int32 SkeletalMeshComponentCount = 0;
    int32 ControlRigComponentCount = 0;
    int32 NiagaraComponentCount = 0;
    int32 AudioComponentCount = 0;
    int32 RuntimeDriverComponentCount = 0;

    bool bHasCarMesh = false;
    bool bCarMeshUsesExpectedMesh = false;
    bool bCarMeshUsesPaintMaterial = false;
    bool bHasControlRig = false;
    bool bControlRigUsesExpectedClass = false;
    bool bHasTailpipeNiagara = false;
    bool bNiagaraUsesExpectedSystem = false;
    bool bNiagaraUsesTailpipeSocket = false;
    bool bHasRuntimeDriver = false;
    bool bHasEngineLoopAudio = false;
    bool bHasAccelerationAudio = false;
    bool bHasBrakeAudio = false;
    bool bHasHardTurnAudio = false;

    TArray<USCS_Node*> Nodes;
    if (Blueprint->SimpleConstructionScript)
    {
        Nodes = Blueprint->SimpleConstructionScript->GetAllNodes();
    }

    for (USCS_Node* Node : Nodes)
    {
        UActorComponent* ComponentTemplate = Node ? Node->ComponentTemplate.Get() : nullptr;
        if (!IsValid(ComponentTemplate))
        {
            continue;
        }

        TSharedRef<FJsonObject> Component = MakeShared<FJsonObject>();
        const FString VariableName = Node->GetVariableName().ToString();
        Component->SetStringField(TEXT("variable_name"), VariableName);
        Component->SetStringField(TEXT("component_class"), ComponentTemplate->GetClass() ? ComponentTemplate->GetClass()->GetName() : FString());
        Component->SetStringField(TEXT("template_name"), ComponentTemplate->GetName());
        Component->SetStringField(TEXT("attach_to_name"), Node->AttachToName.ToString());
        Component->SetBoolField(TEXT("auto_activate"), ComponentTemplate->bAutoActivate);

        if (USceneComponent* SceneComponent = Cast<USceneComponent>(ComponentTemplate))
        {
            ++SceneComponentCount;
            Component->SetNumberField(TEXT("relative_location_x"), SceneComponent->GetRelativeLocation().X);
            Component->SetNumberField(TEXT("relative_location_y"), SceneComponent->GetRelativeLocation().Y);
            Component->SetNumberField(TEXT("relative_location_z"), SceneComponent->GetRelativeLocation().Z);
            Component->SetNumberField(TEXT("relative_rotation_pitch"), SceneComponent->GetRelativeRotation().Pitch);
            Component->SetNumberField(TEXT("relative_rotation_yaw"), SceneComponent->GetRelativeRotation().Yaw);
            Component->SetNumberField(TEXT("relative_rotation_roll"), SceneComponent->GetRelativeRotation().Roll);
        }
        if (USkeletalMeshComponent* MeshComponent = Cast<USkeletalMeshComponent>(ComponentTemplate))
        {
            ++SkeletalMeshComponentCount;
            bHasCarMesh = bHasCarMesh || VariableName.Equals(TEXT("CarMesh"), ESearchCase::IgnoreCase);
            USkeletalMesh* SkeletalMesh = MeshComponent->GetSkeletalMeshAsset();
            const FString MeshPath = AssetPath(SkeletalMesh);
            Component->SetStringField(TEXT("skeletal_mesh"), MeshPath);
            bCarMeshUsesExpectedMesh = bCarMeshUsesExpectedMesh || (!ExpectedSkeletalMeshPath.IsEmpty() && MeshPath == ExpectedSkeletalMeshPath);

            TArray<TSharedPtr<FJsonValue>> MaterialSlots;
            const int32 MaterialCount = MeshComponent->GetNumMaterials();
            for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
            {
                UMaterialInterface* Material = MeshComponent->GetMaterial(MaterialIndex);
                TSharedRef<FJsonObject> Slot = MakeShared<FJsonObject>();
                Slot->SetNumberField(TEXT("index"), MaterialIndex);
                Slot->SetStringField(TEXT("material"), AssetPath(Material));
                MaterialSlots.Add(ObjectValue(Slot));
                if (MaterialIndex == 0 && !ExpectedPaintMaterialPath.IsEmpty() && AssetPath(Material) == ExpectedPaintMaterialPath)
                {
                    bCarMeshUsesPaintMaterial = true;
                }
            }
            Component->SetArrayField(TEXT("materials"), MaterialSlots);
        }
        if (UControlRigComponent* ControlRigComponent = Cast<UControlRigComponent>(ComponentTemplate))
        {
            ++ControlRigComponentCount;
            bHasControlRig = true;
            UClass* ControlRigClass = ControlRigComponent->ControlRigClass.Get();
            UObject* GeneratedBy = ControlRigClass ? ControlRigClass->ClassGeneratedBy : nullptr;
            const FString ControlRigBlueprintPath = AssetPath(GeneratedBy);
            Component->SetStringField(TEXT("control_rig_class"), IsValid(ControlRigClass) ? ControlRigClass->GetPathName() : FString());
            Component->SetStringField(TEXT("control_rig_blueprint"), ControlRigBlueprintPath);
            Component->SetBoolField(TEXT("update_rig_on_tick"), ControlRigComponent->bUpdateRigOnTick);
            Component->SetBoolField(TEXT("update_in_editor"), ControlRigComponent->bUpdateInEditor);
            bControlRigUsesExpectedClass = bControlRigUsesExpectedClass || (!ExpectedControlRigPath.IsEmpty() && ControlRigBlueprintPath == ExpectedControlRigPath);
        }
        if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(ComponentTemplate))
        {
            ++NiagaraComponentCount;
            bHasTailpipeNiagara = bHasTailpipeNiagara || VariableName.Equals(TEXT("TailpipeFireSparks"), ESearchCase::IgnoreCase);
            const FString NiagaraPath = AssetPath(NiagaraComponent->GetAsset());
            Component->SetStringField(TEXT("niagara_system"), NiagaraPath);
            bNiagaraUsesExpectedSystem = bNiagaraUsesExpectedSystem || (!ExpectedNiagaraPath.IsEmpty() && NiagaraPath == ExpectedNiagaraPath);
            bNiagaraUsesTailpipeSocket = bNiagaraUsesTailpipeSocket || (!ExpectedTailpipeSocket.IsEmpty() && Node->AttachToName.ToString() == ExpectedTailpipeSocket);
        }
        if (UAudioComponent* AudioComponent = Cast<UAudioComponent>(ComponentTemplate))
        {
            ++AudioComponentCount;
            Component->SetStringField(TEXT("sound"), AssetPath(AudioComponent->GetSound()));
            bHasEngineLoopAudio = bHasEngineLoopAudio || VariableName.Equals(TEXT("EngineLoopAudio"), ESearchCase::IgnoreCase);
            bHasAccelerationAudio = bHasAccelerationAudio || VariableName.Equals(TEXT("AccelerationAudio"), ESearchCase::IgnoreCase);
            bHasBrakeAudio = bHasBrakeAudio || VariableName.Equals(TEXT("BrakeAudio"), ESearchCase::IgnoreCase);
            bHasHardTurnAudio = bHasHardTurnAudio || VariableName.Equals(TEXT("HardTurnAudio"), ESearchCase::IgnoreCase);
        }
        if (UCodexVehicleShowcaseDriveComponent* DriveComponent = Cast<UCodexVehicleShowcaseDriveComponent>(ComponentTemplate))
        {
            ++RuntimeDriverComponentCount;
            bHasRuntimeDriver = true;
            Component->SetStringField(TEXT("drive_distance_control"), DriveComponent->DriveDistanceControlName.ToString());
            Component->SetStringField(TEXT("steer_control"), DriveComponent->SteerControlName.ToString());
            Component->SetNumberField(TEXT("wheel_radius_cm"), DriveComponent->WheelRadiusCm);
            Component->SetBoolField(TEXT("auto_preview_motion_when_stationary"), DriveComponent->bAutoPreviewMotionWhenStationary);
            Component->SetNumberField(TEXT("preview_drive_speed_cm_per_second"), DriveComponent->PreviewDriveSpeedCmPerSecond);
            Component->SetNumberField(TEXT("preview_steer_amplitude_degrees"), DriveComponent->PreviewSteerAmplitudeDegrees);
        }
        ComponentObjects.Add(ObjectValue(Component));
    }

    TSharedRef<FJsonObject> Components = MakeShared<FJsonObject>();
    Components->SetNumberField(TEXT("total_count"), Nodes.Num());
    Components->SetNumberField(TEXT("scene_component_count"), SceneComponentCount);
    Components->SetNumberField(TEXT("skeletal_mesh_component_count"), SkeletalMeshComponentCount);
    Components->SetNumberField(TEXT("control_rig_component_count"), ControlRigComponentCount);
    Components->SetNumberField(TEXT("niagara_component_count"), NiagaraComponentCount);
    Components->SetNumberField(TEXT("audio_component_count"), AudioComponentCount);
    Components->SetNumberField(TEXT("runtime_driver_component_count"), RuntimeDriverComponentCount);
    Components->SetArrayField(TEXT("items"), ComponentObjects);
    Object->SetObjectField(TEXT("components"), Components);

    auto Require = [&ContractFailures](const bool bCondition, const FString& Failure)
    {
        if (!bCondition)
        {
            ContractFailures.Add(Failure);
        }
    };

    if (bRequiresVehicleContract)
    {
        Require(Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()), TEXT("Blueprint generated class is not an Actor"));
        Require(Blueprint->Status.GetValue() != BS_Error, TEXT("Blueprint compile status is error"));
        Require(bHasCarMesh, TEXT("Missing CarMesh skeletal mesh component"));
        Require(bCarMeshUsesExpectedMesh, TEXT("CarMesh does not reference the expected from-scratch skeletal mesh"));
        Require(bCarMeshUsesPaintMaterial, TEXT("CarMesh material slot 0 does not reference the expected animated paint material"));
        Require(bHasControlRig, TEXT("Missing VehicleControlRig component"));
        Require(bControlRigUsesExpectedClass, TEXT("VehicleControlRig does not reference the expected Control Rig Blueprint generated class"));
        Require(bHasTailpipeNiagara, TEXT("Missing TailpipeFireSparks Niagara component"));
        Require(bNiagaraUsesExpectedSystem, TEXT("TailpipeFireSparks does not reference the expected Niagara system"));
        Require(bNiagaraUsesTailpipeSocket, TEXT("TailpipeFireSparks is not attached to the expected tailpipe socket"));
        Require(bHasRuntimeDriver, TEXT("Missing runtime drive component that applies movement to Control Rig controls"));
        Require(bHasEngineLoopAudio && bHasAccelerationAudio && bHasBrakeAudio && bHasHardTurnAudio, TEXT("Missing one or more required vehicle audio components"));
    }

    TSharedRef<FJsonObject> Contract = MakeShared<FJsonObject>();
    Contract->SetStringField(TEXT("status"), ContractFailures.Num() == 0 ? TEXT("checked") : TEXT("failed"));
    Contract->SetBoolField(TEXT("ready"), ContractFailures.Num() == 0);
    Contract->SetArrayField(TEXT("failures"), StringArray(ContractFailures));
    Contract->SetBoolField(TEXT("has_car_mesh"), bHasCarMesh);
    Contract->SetBoolField(TEXT("car_mesh_uses_expected_mesh"), bCarMeshUsesExpectedMesh);
    Contract->SetBoolField(TEXT("car_mesh_uses_paint_material"), bCarMeshUsesPaintMaterial);
    Contract->SetBoolField(TEXT("has_control_rig"), bHasControlRig);
    Contract->SetBoolField(TEXT("control_rig_uses_expected_class"), bControlRigUsesExpectedClass);
    Contract->SetBoolField(TEXT("has_tailpipe_niagara"), bHasTailpipeNiagara);
    Contract->SetBoolField(TEXT("niagara_uses_expected_system"), bNiagaraUsesExpectedSystem);
    Contract->SetBoolField(TEXT("niagara_uses_tailpipe_socket"), bNiagaraUsesTailpipeSocket);
    Contract->SetBoolField(TEXT("has_runtime_driver"), bHasRuntimeDriver);
    Contract->SetBoolField(TEXT("has_all_audio_components"), bHasEngineLoopAudio && bHasAccelerationAudio && bHasBrakeAudio && bHasHardTurnAudio);
    Object->SetObjectField(TEXT("vehicle_showcase_contract"), Contract);

    Object->SetBoolField(TEXT("ready"), ContractFailures.Num() == 0 && Blueprint->GeneratedClass && Blueprint->Status.GetValue() != BS_Error);
    Object->SetStringField(TEXT("status"), ContractFailures.Num() == 0 ? TEXT("extracted") : TEXT("failed"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::ConfigureDomainSmokeWidgetJson(UObject* Asset)
{
    if (!IsValid(Asset))
    {
        return WriteJson(ErrorObject(TEXT("widgets_ui"), FString(), TEXT("asset is not valid")));
    }

    const UWidgetBlueprintGeneratedClass* GeneratedClass = nullptr;
    UWidgetTree* Tree = ResolveWidgetTreeArchetype(Asset, GeneratedClass);
    if (!Tree)
    {
        return WriteJson(ErrorObject(TEXT("widgets_ui"), AssetPath(Asset), TEXT("Widget blueprint generated class or widget tree archetype was unavailable")));
    }

    TArray<UWidget*> Widgets;
    Tree->GetAllWidgets(Widgets);
    TArray<TSharedPtr<FJsonValue>> Changes;
    int32 TextWidgetCount = 0;
    int32 ChangedTextWidgetCount = 0;

    for (UWidget* Widget : Widgets)
    {
        UTextBlock* TextBlock = Cast<UTextBlock>(Widget);
        if (!IsValid(TextBlock))
        {
            continue;
        }
        ++TextWidgetCount;
        const FString CurrentText = TextBlock->GetText().ToString().TrimStartAndEnd();
        if (!CurrentText.IsEmpty())
        {
            continue;
        }

        const FString ReplacementText = FString::Printf(TEXT("Codex %s"), *TextBlock->GetName());
        TextBlock->Modify();
        TextBlock->SetText(FText::FromString(ReplacementText));
        ++ChangedTextWidgetCount;

        TSharedRef<FJsonObject> Change = MakeShared<FJsonObject>();
        Change->SetStringField(TEXT("widget"), TextBlock->GetName());
        Change->SetStringField(TEXT("text"), ReplacementText);
        Changes.Add(ObjectValue(Change));
    }

    if (ChangedTextWidgetCount > 0)
    {
        Tree->Modify();
        Asset->Modify();
        Asset->MarkPackageDirty();
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("widgets_ui"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(Asset));
    Object->SetStringField(TEXT("asset_class"), Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("generated_class"), GeneratedClass ? GeneratedClass->GetPathName() : FString());
    Object->SetStringField(TEXT("status"), TEXT("passed"));
    Object->SetNumberField(TEXT("widget_count"), Widgets.Num());
    Object->SetNumberField(TEXT("text_widget_count"), TextWidgetCount);
    Object->SetNumberField(TEXT("changed_text_widget_count"), ChangedTextWidgetCount);
    Object->SetArrayField(TEXT("changes"), Changes);
    Object->SetStringField(TEXT("method"), TEXT("domain_smoke_widget_text_seed"));
    return WriteJson(Object);
}

TSharedRef<FJsonObject> CodexRenderActorBlueprintPreviewImage(UObject* Asset, const FString& OutputDir)
{
    const FString AssetPathText = IsValid(Asset) ? Asset->GetPathName() : FString();
    TSharedRef<FJsonObject> Image = CodexBuildImageRecord(TEXT("actor_blueprint_lit_preview_scene"), AssetPathText, TEXT("assembled_vehicle_preview"));
    Image->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Image->SetStringField(TEXT("renderer"), TEXT("FAdvancedPreviewScene + generated Actor Blueprint instance + USceneCaptureComponent2D"));
    Image->SetStringField(TEXT("source"), TEXT("Live editor preview scene with a transient generated Actor Blueprint instance, real component templates, Control Rig control samples, Niagara activation, and UE scene capture"));
    Image->SetBoolField(TEXT("uses_generated_actor_instance"), true);
    Image->SetBoolField(TEXT("uses_scene_capture_component"), true);

    auto Fail = [&Image](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Image->SetStringField(TEXT("status"), TEXT("failed"));
        Image->SetStringField(TEXT("reason"), Reason);
        return Image;
    };

    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!IsValid(Blueprint) || !Blueprint->GeneratedClass || !Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
    {
        return Fail(TEXT("Asset is not a compiled Actor Blueprint"));
    }
    if (OutputDir.IsEmpty())
    {
        return Fail(TEXT("No observation_output_dir was provided"));
    }
    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Actor Blueprint preview rendering requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!FApp::CanEverRender() || GEditor == nullptr)
    {
        return Fail(TEXT("UE editor preview-scene rendering is not available in this runtime"));
    }
    if (!GIsRHIInitialized)
    {
        return Fail(TEXT("RHI is not initialized for Actor Blueprint preview-scene rendering"));
    }

    constexpr uint32 PreviewSize = 960;
    constexpr float FrameDelta = 1.0f / 24.0f;

    const FName RenderTargetName = MakeUniqueObjectName(GetTransientPackage(), UTextureRenderTarget2D::StaticClass(), TEXT("CodexActorBlueprintPreviewRT"));
    UTextureRenderTarget2D* RenderTargetTexture = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), RenderTargetName, RF_Transient);
    if (!RenderTargetTexture)
    {
        return Fail(TEXT("Failed to create transient Actor Blueprint preview render target"));
    }
    const FLinearColor PreviewBackgroundColor(0.070f, 0.074f, 0.084f, 1.0f);
    RenderTargetTexture->ClearColor = PreviewBackgroundColor;
    RenderTargetTexture->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8_SRGB;
    RenderTargetTexture->TargetGamma = GEngine ? GEngine->GetDisplayGamma() : 2.2f;
    RenderTargetTexture->InitAutoFormat(PreviewSize, PreviewSize);
    RenderTargetTexture->UpdateResourceImmediate(true);
    RenderTargetTexture->AddToRoot();

    FTextureRenderTargetResource* RenderTargetResource = RenderTargetTexture->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview render target resource was unavailable"));
    }

    FlushAsyncLoading();
    FAssetCompilingManager::Get().FinishAllCompilation();
    UTexture::ForceUpdateTextureStreaming();
    IStreamingManager::Get().StreamAllResources();

    TSharedPtr<FAdvancedPreviewScene> PreviewScene = MakeShareable(new FAdvancedPreviewScene(FPreviewScene::ConstructionValues()));
    UWorld* PreviewWorld = PreviewScene->GetWorld();
    if (!PreviewWorld)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview scene world was unavailable"));
    }
    PreviewScene->SetFloorVisibility(false);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.ObjectFlags = RF_Transient;
    SpawnParameters.Name = MakeUniqueObjectName(PreviewWorld, Blueprint->GeneratedClass, TEXT("CodexActorBlueprintPreview"));
    AActor* PreviewActor = PreviewWorld->SpawnActor<AActor>(Blueprint->GeneratedClass, FTransform::Identity, SpawnParameters);
    if (!IsValid(PreviewActor))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to spawn a transient instance of the Actor Blueprint in the preview scene"));
    }
    PreviewActor->RegisterAllComponents();

    TArray<USkeletalMeshComponent*> MeshComponents;
    PreviewActor->GetComponents(MeshComponents);
    TArray<UControlRigComponent*> ControlRigComponents;
    PreviewActor->GetComponents(ControlRigComponents);
    TArray<TSharedPtr<FJsonValue>> MeshMaterialReports;
    int32 SynchronouslyCompiledMaterialCount = 0;
    auto PrecompileMaterialForActorPreview = [&SynchronouslyCompiledMaterialCount](UMaterialInterface* MaterialInterface, const EMaterialUsage Usage) -> bool
    {
        if (!IsValid(MaterialInterface))
        {
            return false;
        }
        const bool bUsagePass = MaterialInterface->CheckMaterialUsage_Concurrent(Usage);
        if (UMaterial* BaseMaterial = MaterialInterface->GetMaterial())
        {
            BaseMaterial->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
            ++SynchronouslyCompiledMaterialCount;
        }
        return bUsagePass;
    };
    for (USkeletalMeshComponent* MeshComponent : MeshComponents)
    {
        if (!IsValid(MeshComponent))
        {
            continue;
        }
        const int32 MaterialCount = MeshComponent->GetNumMaterials();
        for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
        {
            UMaterialInterface* MaterialInterface = MeshComponent->GetMaterial(MaterialIndex);
            const bool bSkeletalUsagePass = PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_SkeletalMesh);
            TSharedRef<FJsonObject> MaterialReport = MakeShared<FJsonObject>();
            MaterialReport->SetStringField(TEXT("component"), MeshComponent->GetName());
            MaterialReport->SetNumberField(TEXT("index"), MaterialIndex);
            MaterialReport->SetStringField(TEXT("material"), IsValid(MaterialInterface) ? MaterialInterface->GetPathName() : FString());
            MaterialReport->SetBoolField(TEXT("check_usage_skeletal_mesh"), bSkeletalUsagePass);
            if (UMaterial* BaseMaterial = IsValid(MaterialInterface) ? MaterialInterface->GetMaterial() : nullptr)
            {
                MaterialReport->SetStringField(TEXT("base_material"), BaseMaterial->GetPathName());
            }
            MeshMaterialReports.Add(ObjectValue(MaterialReport));
        }
    }
    for (UControlRigComponent* ControlRigComponent : ControlRigComponents)
    {
        if (!IsValid(ControlRigComponent))
        {
            continue;
        }
        if (MeshComponents.Num() > 0 && IsValid(MeshComponents[0]))
        {
            ControlRigComponent->Initialize();
            ControlRigComponent->ClearMappedElements();
            ControlRigComponent->AddMappedCompleteSkeletalMesh(MeshComponents[0], EControlRigComponentMapDirection::Output);
        }
        ControlRigComponent->SetControlFloat(TEXT("DriveDistanceCm"), 160.0f);
        ControlRigComponent->SetControlFloat(TEXT("SteerDegrees"), 24.0f);
        ControlRigComponent->Update(FrameDelta);
    }

    TArray<UNiagaraComponent*> NiagaraComponents;
    PreviewActor->GetComponents(NiagaraComponents);
    for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
    {
        if (IsValid(NiagaraComponent))
        {
            NiagaraComponent->SetAllowScalability(false);
            NiagaraComponent->SetForceSolo(true);
            NiagaraComponent->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
            NiagaraComponent->SetSeekDelta(static_cast<float>(FrameDelta));
            NiagaraComponent->SetLockDesiredAgeDeltaTimeToSeekDelta(true);
            NiagaraComponent->SetCanRenderWhileSeeking(true);
            NiagaraComponent->SetRenderingEnabled(true);
            NiagaraComponent->SetVisibility(true, true);
            NiagaraComponent->SetHiddenInGame(false);
            if (UNiagaraSystem* NiagaraSystem = NiagaraComponent->GetAsset())
            {
                for (const FNiagaraEmitterHandle& Handle : NiagaraSystem->GetEmitterHandles())
                {
                    if (Handle.GetEmitterMode() == ENiagaraEmitterMode::Stateless)
                    {
                        if (const UNiagaraStatelessEmitter* StatelessEmitter = Handle.GetStatelessEmitter())
                        {
                            for (const UNiagaraRendererProperties* Renderer : StatelessEmitter->GetRenderers())
                            {
                                TArray<UMaterialInterface*> UsedMaterials;
                                Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                                for (UMaterialInterface* MaterialInterface : UsedMaterials)
                                {
                                    PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraMeshParticles);
                                    PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraSprites);
                                }
                            }
                        }
                        continue;
                    }

                    if (FVersionedNiagaraEmitterData* EmitterData = Handle.GetEmitterData())
                    {
                        for (const UNiagaraRendererProperties* Renderer : EmitterData->GetRenderers())
                        {
                            TArray<UMaterialInterface*> UsedMaterials;
                            Renderer->GetUsedMaterials(nullptr, UsedMaterials);
                            for (UMaterialInterface* MaterialInterface : UsedMaterials)
                            {
                                PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraMeshParticles);
                                PrecompileMaterialForActorPreview(MaterialInterface, MATUSAGE_NiagaraSprites);
                            }
                        }
                    }
                }
            }
            NiagaraComponent->SetAutoActivate(true);
            NiagaraComponent->Activate(true);
            NiagaraComponent->TickComponent(FrameDelta, LEVELTICK_All, nullptr);
        }
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    FlushRenderingCommands();

    auto DriveNiagaraComponentsToTime = [&NiagaraComponents, PreviewWorld](const double SampleTimeSeconds, const double DeltaSeconds) -> void
    {
        if (!PreviewWorld)
        {
            return;
        }

        const float DeltaTime = static_cast<float>(DeltaSeconds);
        const float SampleTime = static_cast<float>(SampleTimeSeconds);
        PreviewWorld->TimeSeconds = SampleTime;
        PreviewWorld->UnpausedTimeSeconds = SampleTime;
        PreviewWorld->RealTimeSeconds = SampleTime;
        PreviewWorld->DeltaRealTimeSeconds = DeltaTime;
        PreviewWorld->DeltaTimeSeconds = DeltaTime;

        for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
        {
            if (!IsValid(NiagaraComponent))
            {
                continue;
            }
            if (!NiagaraComponent->IsActive() || SampleTimeSeconds + UE_SMALL_NUMBER < NiagaraComponent->GetDesiredAge())
            {
                NiagaraComponent->ReinitializeSystem();
                NiagaraComponent->Activate(true);
            }
            NiagaraComponent->SetSeekDelta(DeltaTime);
            NiagaraComponent->SeekToDesiredAge(SampleTime);
            NiagaraComponent->TickComponent(DeltaTime, LEVELTICK_All, nullptr);
            NiagaraComponent->SetLastRenderTime(SampleTime);
            if (FNiagaraSystemInstanceControllerPtr Controller = NiagaraComponent->GetSystemInstanceController())
            {
                if (Controller->IsValid())
                {
                    Controller->SetForceSolo(true);
                    Controller->SetPaused(false);
                    Controller->SetLastRenderTime(SampleTime);
                }
            }
            NiagaraComponent->UpdateBounds();
            NiagaraComponent->MarkRenderDynamicDataDirty();
        }

        PreviewWorld->SendAllEndOfFrameUpdates();
        if (FNiagaraWorldManager* WorldManager = FNiagaraWorldManager::Get(PreviewWorld))
        {
            WorldManager->FlushComputeAndDeferredQueues(false);
        }
        FlushRenderingCommands();
    };

    for (int32 TickIndex = 0; TickIndex < 12; ++TickIndex)
    {
        const double SampleTimeSeconds = static_cast<double>(TickIndex + 1) * static_cast<double>(FrameDelta);
        PreviewWorld->Tick(LEVELTICK_All, FrameDelta);
        DriveNiagaraComponentsToTime(SampleTimeSeconds, FrameDelta);
        for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
        {
            if (IsValid(NiagaraComponent))
            {
                NiagaraComponent->TickComponent(FrameDelta, LEVELTICK_All, nullptr);
            }
        }
        for (UControlRigComponent* ControlRigComponent : ControlRigComponents)
        {
            if (IsValid(ControlRigComponent))
            {
                ControlRigComponent->Update(FrameDelta);
            }
        }
    }

    PreviewActor->UpdateComponentTransforms();
    FBox Bounds(EForceInit::ForceInit);
    for (USkeletalMeshComponent* MeshComponent : MeshComponents)
    {
        if (IsValid(MeshComponent))
        {
            Bounds += MeshComponent->Bounds.GetBox();
        }
    }
    int32 PrimitiveComponentCount = 0;
    TArray<UPrimitiveComponent*> PrimitiveComponents;
    PreviewActor->GetComponents(PrimitiveComponents);
    if (!Bounds.IsValid)
    {
        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!IsValid(PrimitiveComponent))
            {
                continue;
            }
            Bounds += PrimitiveComponent->Bounds.GetBox();
        }
    }
    for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
    {
        if (IsValid(PrimitiveComponent))
        {
            PrimitiveComponent->SetVisibility(true, true);
            PrimitiveComponent->SetHiddenInGame(false);
            PrimitiveComponent->MarkRenderStateDirty();
            ++PrimitiveComponentCount;
        }
    }
    if (!Bounds.IsValid)
    {
        Bounds = FBox(FVector(-230.0, -120.0, 0.0), FVector(185.0, 120.0, 170.0));
    }

    const FVector Center = Bounds.GetCenter();
    const FVector Extent = Bounds.GetExtent();
    const double Radius = FMath::Max(60.0, FMath::Max3(Extent.X, Extent.Y, Extent.Z));
    TArray<UPrimitiveComponent*> CapturePrimitiveComponents = PrimitiveComponents;
    UStaticMeshComponent* FloorComponent = nullptr;
    if (UStaticMesh* FloorMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
    {
        FloorComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (FloorComponent)
        {
            FloorComponent->SetStaticMesh(FloorMesh);
            FloorComponent->SetMobility(EComponentMobility::Movable);
            FloorComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            FloorComponent->SetVisibility(true, true);
            FloorComponent->SetHiddenInGame(false);
            const double FloorScale = FMath::Max(5.5, Radius * 0.034);
            const FVector FloorLocation(Center.X - Radius * 0.14, Center.Y, Bounds.Min.Z - 1.5);
            PreviewScene->AddComponent(FloorComponent, FTransform(FRotator::ZeroRotator, FloorLocation, FVector(FloorScale, FloorScale, 1.0)));
            FloorComponent->MarkRenderStateDirty();
            CapturePrimitiveComponents.Add(FloorComponent);
            Image->SetBoolField(TEXT("neutral_floor_added"), true);
        }
    }
    UStaticMeshComponent* BackdropComponent = nullptr;
    if (UStaticMesh* BackdropMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
    {
        BackdropComponent = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        if (BackdropComponent)
        {
            BackdropComponent->SetStaticMesh(BackdropMesh);
            BackdropComponent->SetMobility(EComponentMobility::Movable);
            BackdropComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BackdropComponent->SetVisibility(true, true);
            BackdropComponent->SetHiddenInGame(false);
            const double BackdropWidthScale = FMath::Max(3.2, Radius * 0.026);
            const double BackdropHeightScale = FMath::Max(1.9, Radius * 0.017);
            const FVector BackdropLocation(Center.X - Radius * 1.90, Center.Y + Radius * 0.34, Bounds.Min.Z + Radius * 0.92);
            PreviewScene->AddComponent(
                BackdropComponent,
                FTransform(FRotator::ZeroRotator, BackdropLocation, FVector(0.035, BackdropWidthScale, BackdropHeightScale)));
            BackdropComponent->MarkRenderStateDirty();
            CapturePrimitiveComponents.Add(BackdropComponent);
            Image->SetBoolField(TEXT("neutral_backdrop_added"), true);
        }
    }

    const FVector CameraTarget = Center + FVector(-Radius * 0.06, -Radius * 0.02, Radius * 0.10);
    const FVector CameraLocation = CameraTarget + FVector(Radius * 3.10, -Radius * 2.45, Radius * 1.36);
    const FRotator CameraRotation = FRotationMatrix::MakeFromX(CameraTarget - CameraLocation).Rotator();

    UPointLightComponent* FillLight = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (FillLight)
    {
        FillLight->SetWorldLocation(CameraLocation + FVector(0.0, 0.0, Radius * 0.72));
        FillLight->Intensity = 76000.0f;
        FillLight->AttenuationRadius = Radius * 14.0f;
        FillLight->LightColor = FColor(255, 255, 255);
        PreviewScene->AddComponent(FillLight, FTransform(CameraRotation, CameraLocation));
    }
    UPointLightComponent* RimLight = NewObject<UPointLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
    if (RimLight)
    {
        const FVector RimLocation = Center + FVector(-Radius * 1.8, Radius * 2.2, Radius * 2.1);
        RimLight->SetWorldLocation(RimLocation);
        RimLight->Intensity = 42000.0f;
        RimLight->AttenuationRadius = Radius * 9.0f;
        RimLight->LightColor = FColor(210, 230, 255);
        PreviewScene->AddComponent(RimLight, FTransform(FRotator::ZeroRotator, RimLocation));
    }

    USceneCaptureComponent2D* CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
    if (!CaptureComponent)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Failed to create transient scene capture component for Actor Blueprint preview"));
    }
    CaptureComponent->TextureTarget = RenderTargetTexture;
    CaptureComponent->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
    CaptureComponent->FOVAngle = 42.0f;
    CaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
    CaptureComponent->OrthoWidth = static_cast<float>(Radius * 4.10);
    CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    CaptureComponent->ShowOnlyComponents.Empty(CapturePrimitiveComponents.Num());
    for (UPrimitiveComponent* PrimitiveComponent : CapturePrimitiveComponents)
    {
        if (IsValid(PrimitiveComponent))
        {
            CaptureComponent->ShowOnlyComponents.Add(PrimitiveComponent);
        }
    }
    CaptureComponent->ShowFlags.SetMaterials(true);
    CaptureComponent->ShowFlags.SetLighting(true);
    CaptureComponent->ShowFlags.SetParticles(true);
    CaptureComponent->ShowFlags.SetNiagara(true);
    CaptureComponent->ShowFlags.SetTranslucency(true);
    CaptureComponent->ShowFlags.SetStaticMeshes(true);
    CaptureComponent->ShowFlags.SetPostProcessing(false);
    CaptureComponent->bCaptureEveryFrame = false;
    CaptureComponent->bCaptureOnMovement = false;
    PreviewScene->AddComponent(CaptureComponent, FTransform(CameraRotation, CameraLocation));
    FCanvas Canvas(RenderTargetResource, nullptr, FGameTime::CreateUndilated(0.0f, FrameDelta), GMaxRHIFeatureLevel);
    Canvas.Clear(PreviewBackgroundColor);
    Canvas.Flush_GameThread();
    CaptureComponent->CaptureScene();
    FlushRenderingCommands();

    TArray<FColor> SurfacePixels;
    const FIntRect ReadRect(0, 0, static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize));
    if (!RenderTargetResource->ReadPixels(SurfacePixels, FReadSurfaceDataFlags(), ReadRect) || SurfacePixels.Num() != static_cast<int32>(PreviewSize * PreviewSize))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint scene capture did not return readable pixels"));
    }

    FImage Raster(static_cast<int32>(PreviewSize), static_cast<int32>(PreviewSize), ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArrayView64<FColor> OutputPixels = Raster.AsBGRA8();
    for (int32 Index = 0; Index < SurfacePixels.Num(); ++Index)
    {
        OutputPixels[Index] = SurfacePixels[Index];
    }

    const FCodexImageColorStats ColorStats = CodexMeasureImageColorStats(Raster);
    const FCodexImageMagentaStats MagentaStats = CodexMeasureImageMagentaStats(Raster, 24.0);
    CodexWriteImageColorStats(Image, ColorStats);
    CodexWriteImageMagentaStats(Image, MagentaStats);
    const bool bRequiresMagentaVisual = AssetPathText.Contains(TEXT("CodexMagenta"), ESearchCase::IgnoreCase)
        || AssetPathText.Contains(TEXT("CodexVehicleShowcase"), ESearchCase::IgnoreCase);
    Image->SetBoolField(TEXT("requires_magenta_visual"), bRequiresMagentaVisual);
    Image->SetNumberField(TEXT("min_magenta_pixel_count"), 24.0);
    Image->SetNumberField(TEXT("synchronously_compiled_material_count"), SynchronouslyCompiledMaterialCount);

    const UPackage* Package = Blueprint->GetOutermost();
    const FString PackageName = Package ? Package->GetName() : Blueprint->GetPathName();
    const FString PngPath = FPaths::Combine(OutputDir, CodexSanitizeObservationFileName(PackageName + TEXT("_actor_blueprint_lit_preview_scene")) + TEXT(".png"));
    int64 Bytes = 0;
    FString Error;
    if (!CodexSaveImagePng(Raster, PngPath, Bytes, Error))
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(Error);
    }

    Image->SetStringField(TEXT("path"), PngPath);
    Image->SetNumberField(TEXT("width"), PreviewSize);
    Image->SetNumberField(TEXT("height"), PreviewSize);
    Image->SetNumberField(TEXT("bytes"), static_cast<double>(Bytes));
    Image->SetNumberField(TEXT("primitive_component_count"), PrimitiveComponentCount);
    Image->SetNumberField(TEXT("captured_primitive_component_count"), CapturePrimitiveComponents.Num());
    Image->SetNumberField(TEXT("skeletal_mesh_component_count"), MeshComponents.Num());
    Image->SetNumberField(TEXT("control_rig_component_count"), ControlRigComponents.Num());
    Image->SetNumberField(TEXT("niagara_component_count"), NiagaraComponents.Num());
    Image->SetNumberField(TEXT("sampled_drive_distance_cm"), 160.0);
    Image->SetNumberField(TEXT("sampled_steer_degrees"), 24.0);
    Image->SetNumberField(TEXT("frame_rate"), 24.0);
    Image->SetNumberField(TEXT("ortho_width"), CaptureComponent->OrthoWidth);
    Image->SetArrayField(TEXT("mesh_materials"), MeshMaterialReports);

    if (ColorStats.LumaStdDev < 0.85 || ColorStats.MaxLuma < 18.0)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview scene returned no useful visible detail"));
    }
    if (bRequiresMagentaVisual && MagentaStats.MagentaPixelCount < 24)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview did not contain enough magenta pixels to prove the expected paint/VFX rendered in the assembled asset"));
    }
    Image->SetNumberField(TEXT("max_magenta_bright_pixel_fraction_for_readable_showcase"), 0.58);
    if (bRequiresMagentaVisual && MagentaStats.MagentaBrightPixelFraction > 0.58)
    {
        RenderTargetTexture->RemoveFromRoot();
        return Fail(TEXT("Actor Blueprint preview is dominated by overbright magenta pixels instead of a readable assembled vehicle showcase"));
    }

    Image->SetStringField(TEXT("status"), TEXT("rendered"));

    RenderTargetTexture->RemoveFromRoot();
    return Image;
}

FString UCodexAssetAutomationBPLibrary::RenderWidgetPreviewImagesJson(UObject* Asset, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("widgets_ui"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("FWidgetRenderer"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    Images.Add(ObjectValue(CodexRenderWidgetPreviewImage(Asset, OutputDir, FIntPoint(1280, 720), TEXT("render_1280x720"))));
    Images.Add(ObjectValue(CodexRenderWidgetPreviewImage(Asset, OutputDir, FIntPoint(1920, 1080), TEXT("render_1920x1080"))));
    TSharedRef<FJsonObject> RuntimeNavigation = CodexRunWidgetRuntimeNavigationCheck(Asset, FIntPoint(1280, 720));
    TSharedRef<FJsonObject> GameplayViewportInput = CodexIsUnsafeWidgetPIEViewportProbeEnabled()
        ? CodexRunWidgetPIEViewportInputCheck(Asset, FIntPoint(1280, 720))
        : CodexBuildWidgetPIEViewportInputQuarantineReport(Asset, FIntPoint(1280, 720));
    TSharedRef<FJsonObject> AnimationState = CodexRunWidgetAnimationStateCheck(Asset, OutputDir, Images);

    int32 RenderedCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && Status == TEXT("rendered"))
        {
            ++RenderedCount;
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetObjectField(TEXT("runtime_navigation"), RuntimeNavigation);
    Object->SetObjectField(TEXT("gameplay_viewport_input"), GameplayViewportInput);
    Object->SetObjectField(TEXT("animation_state"), AnimationState);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    FString AnimationStateStatus;
    const bool bAnimationStateFailed = AnimationState->TryGetStringField(TEXT("status"), AnimationStateStatus)
        && AnimationStateStatus == TEXT("failed");
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() && !bAnimationStateFailed ? TEXT("rendered") : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderMaterialObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset);
    UMaterialFunctionInterface* MaterialFunction = Cast<UMaterialFunctionInterface>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), MaterialFunction ? TEXT("material_functions") : (MaterialInterface && Cast<UMaterialInstance>(MaterialInterface) ? TEXT("material_instances") : TEXT("materials")));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    if (MaterialFunction)
    {
        Images.Add(ObjectValue(CodexRenderMaterialFunctionGraphSummary(MaterialFunction, OutputDir)));
    }
    else if (!MaterialInterface)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("material_graph_summary"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("editor_expressions"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is neither a UMaterialInterface nor a UMaterialFunctionInterface"));
        Images.Add(ObjectValue(Failure));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderMaterialGraphSummary(MaterialInterface, OutputDir)));
        Images.Add(ObjectValue(CodexRenderMaterialPreviewThumbnail(
            MaterialInterface,
            MaterialInterface,
            OutputDir,
            TEXT("asset_thumbnail_preview"),
            TEXT("_material_preview_thumbnail"))));
        Images.Add(ObjectValue(CodexRenderMaterialPreviewScene(MaterialInterface, OutputDir)));
        if (Cast<UMaterialInstance>(MaterialInterface))
        {
            Images.Add(ObjectValue(CodexRenderMaterialInstanceParameterSummary(MaterialInterface, OutputDir)));
            Images.Add(ObjectValue(CodexRenderMaterialInstanceParentPreviewComparison(MaterialInterface, OutputDir)));
        }
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderNiagaraObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("niagara_vfx"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    TSharedPtr<FJsonObject> ActualVisual;
    if (!NiagaraSystem)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("niagara_system_summary"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("emitters_renderers_spawn"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a UNiagaraSystem"));
        Images.Add(ObjectValue(Failure));
        ActualVisual = MakeShared<FJsonObject>();
        ActualVisual->SetStringField(TEXT("visual_kind"), TEXT("niagara_actual_visual"));
        ActualVisual->SetStringField(TEXT("status"), TEXT("failed"));
        ActualVisual->SetStringField(TEXT("reason"), TEXT("Asset is not a UNiagaraSystem"));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderNiagaraSystemSummary(NiagaraSystem, OutputDir)));
        ActualVisual = CodexRenderNiagaraActualVisualFrames(NiagaraSystem, OutputDir, Images);
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    bool bActualVisualChecked = false;
    if (ActualVisual.IsValid())
    {
        FString ActualStatus;
        bActualVisualChecked = ActualVisual->TryGetStringField(TEXT("status"), ActualStatus) && ActualStatus == TEXT("checked");
        Object->SetObjectField(TEXT("actual_visual"), ActualVisual.ToSharedRef());
        if (!bActualVisualChecked)
        {
            Failures.Add(ObjectValue(ActualVisual.ToSharedRef()));
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(
        TEXT("status"),
        bActualVisualChecked && RenderedCount == Images.Num()
            ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered"))
            : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderAnimationObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    UAnimSequence* Sequence = Cast<UAnimSequence>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("animations"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("ThumbnailTools::RenderThumbnail + UAnimSequenceThumbnailRenderer + FThumbnailPreviewScene animation frame renderer"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    if (!Sequence)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("animation_editor_thumbnail_render"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("ue_thumbnail_mid_pose"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a UAnimSequence"));
        Images.Add(ObjectValue(Failure));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderAnimationEditorThumbnail(Sequence, OutputDir)));
        const double PlayLength = FMath::Max(0.0, static_cast<double>(Sequence->GetPlayLength()));
        TArray<double> SampleTimes;
        TArray<FString> SampleNames;
        SampleTimes.Add(0.0);
        SampleNames.Add(TEXT("start"));
        if (PlayLength > 0.0)
        {
            SampleTimes.Add(PlayLength * 0.5);
            SampleNames.Add(TEXT("mid"));
            SampleTimes.Add(PlayLength);
            SampleNames.Add(TEXT("end"));
        }

        for (int32 SampleIndex = 0; SampleIndex < SampleTimes.Num(); ++SampleIndex)
        {
            Images.Add(ObjectValue(CodexRenderAnimationPreviewSceneFrame(
                Sequence,
                OutputDir,
                SampleIndex,
                SampleTimes[SampleIndex],
                SampleNames.IsValidIndex(SampleIndex) ? SampleNames[SampleIndex] : FString::Printf(TEXT("sample_%d"), SampleIndex))));
        }
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderAudioObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    USoundWave* SoundWave = Cast<USoundWave>(Asset);
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("audio"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("renderer"), TEXT("UAudioComponent playback probe + imported PCM waveform raster"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    TSharedPtr<FJsonObject> PlaybackProbe;
    if (!SoundWave)
    {
        TSharedRef<FJsonObject> Failure = CodexBuildImageRecord(TEXT("sound_live_playback_probe"), IsValid(Asset) ? Asset->GetPathName() : FString(), TEXT("live_editor_audio_component"));
        Failure->SetStringField(TEXT("status"), TEXT("failed"));
        Failure->SetStringField(TEXT("reason"), TEXT("Asset is not a USoundWave"));
        Images.Add(ObjectValue(Failure));

        PlaybackProbe = MakeShared<FJsonObject>();
        PlaybackProbe->SetStringField(TEXT("status"), TEXT("failed"));
        PlaybackProbe->SetStringField(TEXT("reason"), TEXT("Asset is not a USoundWave"));
    }
    else
    {
        Images.Add(ObjectValue(CodexRenderSoundLivePlaybackProbeImage(SoundWave, OutputDir, PlaybackProbe)));
    }

    int32 RenderedCount = 0;
    int32 WarningCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && (Status == TEXT("rendered") || Status == TEXT("rendered_with_warnings")))
        {
            ++RenderedCount;
            if (Status == TEXT("rendered_with_warnings"))
            {
                ++WarningCount;
            }
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    if (PlaybackProbe.IsValid())
    {
        Object->SetObjectField(TEXT("playback_probe"), PlaybackProbe.ToSharedRef());
    }
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetNumberField(TEXT("visual_warning_count"), WarningCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? (WarningCount > 0 ? TEXT("rendered_with_warnings") : TEXT("rendered")) : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::RenderActorBlueprintObservationImagesJson(UObject* Asset, const FString& OutputDir)
{
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("actor_blueprints"));
    Object->SetStringField(TEXT("asset_path"), IsValid(Asset) ? Asset->GetPathName() : FString());
    Object->SetStringField(TEXT("asset_class"), IsValid(Asset) && Asset->GetClass() ? Asset->GetClass()->GetName() : FString());
    Object->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Object->SetStringField(TEXT("observation_output_dir"), OutputDir);

    TArray<TSharedPtr<FJsonValue>> Images;
    Images.Add(ObjectValue(CodexRenderActorBlueprintPreviewImage(Asset, OutputDir)));

    int32 RenderedCount = 0;
    TArray<TSharedPtr<FJsonValue>> Failures;
    for (const TSharedPtr<FJsonValue>& ImageValue : Images)
    {
        const TSharedPtr<FJsonObject> Image = ImageValue.IsValid() && ImageValue->Type == EJson::Object
            ? ImageValue->AsObject()
            : nullptr;
        FString Status;
        if (Image.IsValid() && Image->TryGetStringField(TEXT("status"), Status) && Status == TEXT("rendered"))
        {
            ++RenderedCount;
        }
        else if (Image.IsValid())
        {
            Failures.Add(ImageValue);
        }
    }

    Object->SetArrayField(TEXT("visual_images"), Images);
    Object->SetNumberField(TEXT("visual_image_count"), Images.Num());
    Object->SetNumberField(TEXT("visual_rendered_count"), RenderedCount);
    Object->SetArrayField(TEXT("failures"), Failures);
    Object->SetStringField(TEXT("status"), RenderedCount == Images.Num() ? TEXT("rendered") : (RenderedCount > 0 ? TEXT("partial") : TEXT("failed")));
    return WriteJson(Object);
}

bool UCodexAssetAutomationBPLibrary::RunLiveEditorAuthoringRequest(const FString& RequestPath, const FString& ReportPath)
{
    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("schemaVersion"), TEXT("1.0.0"));
    Report->SetStringField(TEXT("tool"), TEXT("CodexAssetAutomation"));
    Report->SetStringField(TEXT("runtime"), TEXT("live_unreal_editor_cpp_bridge"));
    Report->SetStringField(TEXT("request_path"), RequestPath);
    Report->SetStringField(TEXT("status"), TEXT("completed"));

    TArray<TSharedPtr<FJsonValue>> Operations;
    TArray<TSharedPtr<FJsonValue>> Issues;

    if (IsRunningCommandlet() || GEditor == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(
            Issues,
            TEXT("error"),
            TEXT("authoring.editor_runtime_required"),
            TEXT("Live editor authoring requires UnrealEditor.exe editor runtime, not commandlet runtime."));
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    TSharedPtr<FJsonObject> Request;
    FString Error;
    if (!CodexReadJsonFile(RequestPath, Request, Error))
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.request_read_failed"), Error);
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* RequestedOperations = nullptr;
    if (!Request->TryGetArrayField(TEXT("operations"), RequestedOperations) || RequestedOperations == nullptr)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
        CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.operations_missing"), TEXT("Request is missing an operations array."));
        Report->SetArrayField(TEXT("operations"), Operations);
        Report->SetArrayField(TEXT("issues"), Issues);
        CodexWriteJsonFile(ReportPath, Report);
        return false;
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    AssetRegistry.SearchAllAssets(true);

    bool bSuccess = true;
    for (const TSharedPtr<FJsonValue>& OperationValue : *RequestedOperations)
    {
        const TSharedPtr<FJsonObject> Operation = OperationValue.IsValid() && OperationValue->Type == EJson::Object
            ? OperationValue->AsObject()
            : nullptr;
        if (!Operation.IsValid())
        {
            bSuccess = false;
            CodexAddIssue(Issues, TEXT("error"), TEXT("authoring.operation_invalid"), TEXT("Operation entry is not an object."));
            break;
        }

        FString OperationName;
        Operation->TryGetStringField(TEXT("operation"), OperationName);
        FString FailureReason;
        UObject* AuthoredAsset = nullptr;
        if (OperationName == TEXT("create_material"))
        {
            AuthoredAsset = CodexAuthorMaterialAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_material_function"))
        {
            AuthoredAsset = CodexAuthorMaterialFunctionAsset(Operation, FailureReason);
        }
        else if (OperationName == TEXT("create_material_instance"))
        {
            AuthoredAsset = CodexAuthorMaterialInstanceAsset(Operation, AssetRegistry, FailureReason);
        }
        else if (OperationName == TEXT("create_niagara_system"))
        {
            AuthoredAsset = CodexAuthorNiagaraSystemAsset(Operation, FailureReason);
        }
        else
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.unsupported_operation"),
                FString::Printf(TEXT("Unsupported live editor operation: %s"), *OperationName),
                OperationName);
            break;
        }

        if (!IsValid(AuthoredAsset))
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.asset_create_failed"),
                FailureReason.IsEmpty() ? TEXT("Asset authoring failed without a detailed reason.") : FailureReason,
                OperationName);
            break;
        }

        const bool bSaved = CodexSaveAuthoredAssetPackage(AuthoredAsset);
        CodexAddAuthoredOperationRecord(Operations, OperationName, AuthoredAsset, bSaved);
        if (!bSaved)
        {
            bSuccess = false;
            CodexAddIssue(
                Issues,
                TEXT("error"),
                TEXT("authoring.save_failed"),
                FString::Printf(TEXT("Failed to save authored asset package: %s"), *AuthoredAsset->GetPathName()),
                OperationName);
            break;
        }
    }

    if (!bSuccess)
    {
        Report->SetStringField(TEXT("status"), TEXT("failed"));
    }
    Report->SetArrayField(TEXT("operations"), Operations);
    Report->SetArrayField(TEXT("issues"), Issues);
    CodexWriteJsonFile(ReportPath, Report);
    return bSuccess;
}
