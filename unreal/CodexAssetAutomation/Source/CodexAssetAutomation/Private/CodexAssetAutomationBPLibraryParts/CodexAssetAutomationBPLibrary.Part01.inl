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
