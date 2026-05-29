#include "CodexAssetAutomationCommandlet.Internal.h"

namespace CodexAssetAutomation::CommandletPrivate
{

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

} // namespace CodexAssetAutomation::CommandletPrivate
