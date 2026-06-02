#include "CodexAssetAutomationBPLibrary.h"
#include "CodexAssetAutomationBPLibrary.Internal.h"

using namespace CodexAssetAutomation::BPLibraryPrivate;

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
        Object->SetBoolField(TEXT("use_material_attributes"), BaseMaterial->bUseMaterialAttributes);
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
