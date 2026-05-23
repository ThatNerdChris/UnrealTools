#include "CodexAssetAutomationBPLibrary.h"

#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimTypes.h"
#include "BaseWidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetNavigation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Dom/JsonObject.h"
#include "EdGraph/EdGraph.h"
#include "Animation/Skeleton.h"
#include "Engine/Blueprint.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureDefines.h"
#include "MaterialExpressionIO.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstance.h"
#include "MaterialShaderPrecompileMode.h"
#include "MaterialShared.h"
#include "MeshDescription.h"
#include "PixelFormat.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/BodySetup.h"
#include "ReferenceSkeleton.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "RHIGlobals.h"
#include "SkeletalMeshTypes.h"
#include "RHIShaderPlatform.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "StaticMeshAttributes.h"
#include "UObject/FieldIterator.h"
#include "UObject/UnrealType.h"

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
        SetUnknownField(Object, TEXT("lightmap_overlap"), TEXT("Configured lightmap UV channel is unavailable"));
        SetUnknownField(Object, TEXT("lightmap_padding"), TEXT("Configured lightmap UV channel is unavailable"));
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
    AddExpressionInputs(Material, Material->GetClass(), MaterialInputs, EdgeCount);

    Graph->SetStringField(TEXT("status"), TEXT("extracted"));
    Graph->SetNumberField(TEXT("node_count"), Expressions.Num());
    Graph->SetNumberField(TEXT("edge_count"), EdgeCount);
    Graph->SetBoolField(TEXT("truncated"), Expressions.Num() > Nodes.Num());
    Graph->SetArrayField(TEXT("nodes"), Nodes);
    Graph->SetArrayField(TEXT("material_inputs"), MaterialInputs);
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
    int32 MaxWeightSum = 0;
    TArray<TSharedPtr<FJsonValue>> SectionSummaries;

    for (int32 SectionIndex = 0; SectionIndex < LODModel.Sections.Num(); ++SectionIndex)
    {
        const FSkelMeshSection& Section = LODModel.Sections[SectionIndex];
        int32 SectionVertexCount = 0;
        int32 SectionMaxInfluences = 0;
        int32 SectionUnweightedVertices = 0;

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
                }
            }

            if (VertexInfluenceCount > 0)
            {
                ++VerticesWithWeights;
                TotalInfluenceCount += VertexInfluenceCount;
                TotalWeight += VertexWeightSum;
            }
            else
            {
                ++UnweightedVertices;
                ++SectionUnweightedVertices;
            }

            MaxInfluenceCount = FMath::Max(MaxInfluenceCount, VertexInfluenceCount);
            SectionMaxInfluences = FMath::Max(SectionMaxInfluences, VertexInfluenceCount);
            MaxWeightSum = FMath::Max(MaxWeightSum, VertexWeightSum);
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

    TSharedRef<FJsonObject> SkinWeights = MakeShared<FJsonObject>();
    SkinWeights->SetStringField(TEXT("status"), UnweightedVertices == 0 ? TEXT("checked") : TEXT("failed"));
    SkinWeights->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices"));
    SkinWeights->SetNumberField(TEXT("lod_index"), 0);
    SkinWeights->SetNumberField(TEXT("vertex_count"), VertexCount);
    SkinWeights->SetNumberField(TEXT("weighted_vertices"), VerticesWithWeights);
    SkinWeights->SetNumberField(TEXT("unweighted_vertices"), UnweightedVertices);
    SkinWeights->SetNumberField(TEXT("average_weight_sum"), AverageWeightSum);
    SkinWeights->SetNumberField(TEXT("max_weight_sum"), MaxWeightSum);
    SkinWeights->SetArrayField(TEXT("sections"), SectionSummaries);
    Object->SetObjectField(TEXT("skin_weights"), SkinWeights);

    TSharedRef<FJsonObject> Influences = MakeShared<FJsonObject>();
    Influences->SetStringField(TEXT("status"), UnweightedVertices == 0 ? TEXT("checked") : TEXT("failed"));
    Influences->SetStringField(TEXT("source"), TEXT("FSkeletalMeshModel.LODModels[0].Sections.SoftVertices.InfluenceWeights"));
    Influences->SetNumberField(TEXT("max_influences"), MaxInfluenceCount);
    Influences->SetNumberField(TEXT("average_influences"), AverageInfluenceCount);
    Influences->SetNumberField(TEXT("vertices_over_4_influences"), VerticesOverFourInfluences);
    Influences->SetNumberField(TEXT("vertices_over_8_influences"), VerticesOverEightInfluences);
    Influences->SetNumberField(TEXT("max_supported_influences"), MAX_TOTAL_INFLUENCES);
    Object->SetObjectField(TEXT("influences"), Influences);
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
    SampledFrames->SetStringField(TEXT("coverage_note"), TEXT("Samples root-track transforms at start, midpoint, and end; full per-bone deformation remains a broader runtime harness concern."));
    Object->SetObjectField(TEXT("sampled_frames"), SampledFrames);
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

void AddControlRigBlueprintQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    UBlueprint* Blueprint = Cast<UBlueprint>(Asset);
    if (!IsValid(Blueprint))
    {
        SetUnknownField(Object, TEXT("graph"), TEXT("Asset is not a blueprint-derived Control Rig asset"));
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

    const bool bHasGeneratedClass = Blueprint->GeneratedClass != nullptr;
    const FString BlueprintStatus = BlueprintStatusToString(static_cast<EBlueprintStatus>(Blueprint->Status.GetValue()));
    Object->SetStringField(TEXT("compile_status"), (bHasGeneratedClass && Blueprint->Status.GetValue() != BS_Error) ? TEXT("passed") : TEXT("failed"));
    Object->SetStringField(TEXT("blueprint_status"), BlueprintStatus);
    Object->SetStringField(TEXT("generated_class"), bHasGeneratedClass ? Blueprint->GeneratedClass->GetPathName() : FString());

    bool bInstantiated = false;
    bool bHierarchyFunctionFound = false;
    bool bHierarchyReturned = false;
    bool bGeneratedClassAbstract = false;
    FString InstanceClass;
    if (bHasGeneratedClass)
    {
        bGeneratedClassAbstract = Blueprint->GeneratedClass->HasAnyClassFlags(CLASS_Abstract);
        if (!bGeneratedClassAbstract)
        {
            UObject* RigInstance = NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass);
            bInstantiated = IsValid(RigInstance);
            if (RigInstance)
            {
                InstanceClass = RigInstance->GetClass()->GetName();
                if (UFunction* GetHierarchyFunction = RigInstance->FindFunction(FName(TEXT("GetHierarchy"))))
                {
                    bHierarchyFunctionFound = true;
                    struct FGetHierarchyParams
                    {
                        UObject* ReturnValue = nullptr;
                    };
                    FGetHierarchyParams Params;
                    RigInstance->ProcessEvent(GetHierarchyFunction, &Params);
                    bHierarchyReturned = IsValid(Params.ReturnValue);
                }
            }
        }
    }

    TSharedRef<FJsonObject> PoseTests = MakeShared<FJsonObject>();
    PoseTests->SetStringField(TEXT("status"), (bInstantiated && bHierarchyFunctionFound) ? TEXT("checked") : TEXT("failed"));
    PoseTests->SetStringField(TEXT("method"), TEXT("generated_control_rig_class_instance_hierarchy_smoke"));
    PoseTests->SetBoolField(TEXT("generated_class_present"), bHasGeneratedClass);
    PoseTests->SetBoolField(TEXT("generated_class_abstract"), bGeneratedClassAbstract);
    PoseTests->SetBoolField(TEXT("instance_created"), bInstantiated);
    PoseTests->SetStringField(TEXT("instance_class"), InstanceClass);
    PoseTests->SetBoolField(TEXT("get_hierarchy_function_found"), bHierarchyFunctionFound);
    PoseTests->SetBoolField(TEXT("hierarchy_returned"), bHierarchyReturned);
    PoseTests->SetStringField(TEXT("coverage_note"), TEXT("Instantiates the generated Control Rig class and queries its hierarchy function; full solve-pose validation remains a broader runtime harness concern."));
    Object->SetObjectField(TEXT("pose_tests"), PoseTests);
}

void AddNiagaraSystemQuality(UObject* Asset, const TSharedRef<FJsonObject>& Object)
{
    FString EmitterHandles;
    const bool bEmitterHandlesReadable = TryExportPropertyText(Asset, TEXT("EmitterHandles"), EmitterHandles);
    const bool bNoEmitters = bEmitterHandlesReadable && EmitterHandles.TrimStartAndEnd().IsEmpty();
    if (bNoEmitters)
    {
        TSharedRef<FJsonObject> Emitters = MakeShared<FJsonObject>();
        Emitters->SetStringField(TEXT("status"), TEXT("checked"));
        Emitters->SetStringField(TEXT("source"), TEXT("EmitterHandles reflection"));
        Emitters->SetNumberField(TEXT("count"), 0);
        Emitters->SetArrayField(TEXT("handles"), TArray<TSharedPtr<FJsonValue>>());
        Object->SetObjectField(TEXT("emitters"), Emitters);

        TSharedRef<FJsonObject> SpawnRate = MakeShared<FJsonObject>();
        SpawnRate->SetStringField(TEXT("status"), TEXT("checked"));
        SpawnRate->SetStringField(TEXT("source"), TEXT("zero_emitters"));
        SpawnRate->SetNumberField(TEXT("aggregate_spawn_rate"), 0.0);
        SpawnRate->SetStringField(TEXT("coverage_note"), TEXT("No emitters are present, so aggregate spawn rate is deterministically zero."));
        Object->SetObjectField(TEXT("spawn_rate"), SpawnRate);

        TSharedRef<FJsonObject> CpuGpuMode = MakeShared<FJsonObject>();
        CpuGpuMode->SetStringField(TEXT("status"), TEXT("checked"));
        CpuGpuMode->SetStringField(TEXT("mode"), TEXT("not_applicable_no_emitters"));
        Object->SetObjectField(TEXT("cpu_gpu_mode"), CpuGpuMode);

        TSharedRef<FJsonObject> Materials = MakeShared<FJsonObject>();
        Materials->SetStringField(TEXT("status"), TEXT("checked"));
        Materials->SetStringField(TEXT("source"), TEXT("zero_emitters"));
        Materials->SetNumberField(TEXT("count"), 0);
        Materials->SetArrayField(TEXT("items"), TArray<TSharedPtr<FJsonValue>>());
        Object->SetObjectField(TEXT("materials"), Materials);
    }
    else
    {
        SetUnknownField(Object, TEXT("emitters"), TEXT("Non-empty Niagara emitter handles require renderer/emitter graph extraction"));
        SetUnknownField(Object, TEXT("spawn_rate"), TEXT("Niagara spawn-rate analysis requires emitter graph extraction"));
        SetUnknownField(Object, TEXT("cpu_gpu_mode"), TEXT("Niagara CPU/GPU mode requires emitter graph extraction"));
        SetUnknownField(Object, TEXT("materials"), TEXT("Niagara material dependency extraction requires renderer inspection"));
    }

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
    if (Data.Rule != EUINavigationRule::Escape || !Data.WidgetToFocus.IsNone() || Data.Widget.IsValid())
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

        if (const UWidgetNavigation* Navigation = Widget->Navigation)
        {
            ++WidgetsWithNavigation;
            TArray<TSharedPtr<FJsonValue>> Rules;
            AddWidgetNavigationRule(TEXT("up"), Navigation->Up, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("down"), Navigation->Down, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("left"), Navigation->Left, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("right"), Navigation->Right, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("next"), Navigation->Next, Rules, ExplicitNavigationRuleCount);
            AddWidgetNavigationRule(TEXT("previous"), Navigation->Previous, Rules, ExplicitNavigationRuleCount);

            TSharedRef<FJsonObject> NavigationObject = MakeShared<FJsonObject>();
            NavigationObject->SetStringField(TEXT("widget"), Widget->GetName());
            NavigationObject->SetBoolField(TEXT("default_navigation"), Navigation->IsDefaultNavigation());
            NavigationObject->SetArrayField(TEXT("rules"), Rules);
            NavigationItems.Add(ObjectValue(NavigationObject));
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

    TSharedRef<FJsonObject> Navigation = MakeShared<FJsonObject>();
    Navigation->SetStringField(TEXT("status"), TEXT("checked"));
    Navigation->SetStringField(TEXT("method"), TEXT("widget_navigation_rule_static_scan"));
    Navigation->SetNumberField(TEXT("widget_count"), Widgets.Num());
    Navigation->SetNumberField(TEXT("widgets_with_navigation"), WidgetsWithNavigation);
    Navigation->SetNumberField(TEXT("explicit_rule_count"), ExplicitNavigationRuleCount);
    Navigation->SetArrayField(TEXT("widgets"), NavigationItems);
    Navigation->SetStringField(TEXT("coverage_note"), TEXT("Static navigation-rule inspection; live controller traversal is reserved for an input automation harness."));
    Object->SetObjectField(TEXT("controller_navigation"), Navigation);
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
    Object->SetStringField(TEXT("status"), TEXT("extracted_with_unknowns"));
    AddRawProperties(Asset, RawPropertyNames, Object);
    return Object;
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
    Object->SetBoolField(TEXT("material_compile_extractor"), true);
    Object->SetBoolField(TEXT("material_property_analysis_extractor"), true);
    Object->SetBoolField(TEXT("skeletal_reflection_extractor"), true);
    Object->SetBoolField(TEXT("animation_reflection_extractor"), true);
    Object->SetBoolField(TEXT("control_rig_reflection_extractor"), true);
    Object->SetBoolField(TEXT("niagara_reflection_extractor"), true);
    Object->SetBoolField(TEXT("audio_reflection_extractor"), true);
    Object->SetBoolField(TEXT("widget_reflection_extractor"), true);
    Object->SetBoolField(TEXT("skeletal_skin_weight_extractor"), true);
    Object->SetBoolField(TEXT("animation_root_track_sampler"), true);
    Object->SetBoolField(TEXT("control_rig_generated_class_smoke_tester"), true);
    Object->SetBoolField(TEXT("niagara_empty_system_static_extractor"), true);
    Object->SetBoolField(TEXT("widget_static_tree_extractor"), true);
    Object->SetBoolField(TEXT("niagara_graph_extractor"), false);
    Object->SetBoolField(TEXT("control_rig_pose_tester"), false);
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
    NormalsTangents->SetStringField(TEXT("status"), (bHasNormals && bHasTangents) ? TEXT("checked") : TEXT("unknown"));
    NormalsTangents->SetBoolField(TEXT("has_normals"), bHasNormals);
    NormalsTangents->SetBoolField(TEXT("has_tangents"), bHasTangents);
    NormalsTangents->SetNumberField(TEXT("vertex_instance_count"), MeshDescription->VertexInstances().Num());
    NormalsTangents->SetNumberField(TEXT("invalid_normal_count"), InvalidNormalCount);
    NormalsTangents->SetNumberField(TEXT("invalid_tangent_count"), InvalidTangentCount);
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
    UMaterialInterface* MaterialInterface = Cast<UMaterialInterface>(Asset);
    if (!MaterialInterface)
    {
        return WriteJson(ErrorObject(TEXT("materials"), AssetPath(Asset), TEXT("asset is not a UMaterialInterface")));
    }

    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("domain"), TEXT("materials"));
    Object->SetStringField(TEXT("asset_path"), AssetPath(MaterialInterface));
    Object->SetStringField(TEXT("asset_class"), MaterialInterface->GetClass()->GetName());
    Object->SetStringField(TEXT("status"), TEXT("extracted"));

    const UMaterial* BaseMaterial = MaterialInterface->GetMaterial();
    Object->SetStringField(TEXT("base_material"), AssetPath(BaseMaterial));
    if (BaseMaterial)
    {
        Object->SetStringField(TEXT("material_domain"), EnumToString(static_cast<EMaterialDomain>(BaseMaterial->MaterialDomain.GetValue())));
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
        {MP_Roughness, TEXT("roughness")},
        {MP_Normal, TEXT("normal")},
        {MP_EmissiveColor, TEXT("emissive_color")}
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

    SetUnknownField(Object, TEXT("loop"), TEXT("Loop behavior must be proven by sampled playback or task policy"));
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
    SetUnknownField(Object, TEXT("memory_estimate"), TEXT("Audio runtime memory estimate requires resource-size runtime extraction"));
    return WriteJson(Object);
}

FString UCodexAssetAutomationBPLibrary::BuildWidgetReportJson(UObject* Asset)
{
    TArray<FString> RawProperties;
    RawProperties.Add(TEXT("WidgetTree"));
    RawProperties.Add(TEXT("GeneratedClass"));
    RawProperties.Add(TEXT("DesignerFlags"));
    TSharedRef<FJsonObject> Object = BuildDomainReflectionReport(TEXT("widgets_ui"), Asset, RawProperties);

    TArray<FString> TreeCandidates;
    TreeCandidates.Add(TEXT("WidgetTree"));
    TreeCandidates.Add(TEXT("widget_tree"));
    SetFirstAvailableProperty(Object, Asset, TEXT("widget_tree"), TreeCandidates, TEXT("Widget tree was not readable through reflection"));

    AddWidgetBlueprintQuality(Asset, Object);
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
