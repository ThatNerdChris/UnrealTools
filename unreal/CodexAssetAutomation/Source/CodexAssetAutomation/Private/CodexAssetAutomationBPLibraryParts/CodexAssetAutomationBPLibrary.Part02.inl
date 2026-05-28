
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
