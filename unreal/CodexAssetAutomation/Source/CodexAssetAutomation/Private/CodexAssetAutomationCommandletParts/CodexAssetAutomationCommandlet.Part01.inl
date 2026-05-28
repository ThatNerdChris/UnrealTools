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
