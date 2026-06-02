#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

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
    int32 MaterialAttributeLayerStackCount = 0;
    int32 ValidMaterialAttributeLayerStackCount = 0;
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

        if (const UMaterialExpressionMaterialAttributeLayers* LayerExpression = Cast<UMaterialExpressionMaterialAttributeLayers>(Expression))
        {
            ++MaterialAttributeLayerStackCount;
            const FMaterialLayersFunctions& Layers = LayerExpression->DefaultLayers;
            const bool bCountValid = Layers.Layers.Num() >= 2 && Layers.Blends.Num() == Layers.Layers.Num() - 1;
            const bool bEditorOnlyCountsValid = Layers.EditorOnly.LayerStates.Num() == Layers.Layers.Num()
                && Layers.EditorOnly.LayerNames.Num() == Layers.Layers.Num()
                && Layers.EditorOnly.LayerGuids.Num() == Layers.Layers.Num()
                && Layers.EditorOnly.LayerLinkStates.Num() == Layers.Layers.Num();
            if (bCountValid && bEditorOnlyCountsValid)
            {
                ++ValidMaterialAttributeLayerStackCount;
            }

            TArray<TSharedPtr<FJsonValue>> LayerObjects;
            for (int32 LayerIndex = 0; LayerIndex < Layers.Layers.Num(); ++LayerIndex)
            {
                UMaterialFunctionInterface* LayerFunction = Layers.Layers[LayerIndex];
                TSharedRef<FJsonObject> LayerObject = MakeShared<FJsonObject>();
                LayerObject->SetNumberField(TEXT("index"), LayerIndex);
                LayerObject->SetStringField(TEXT("asset_path"), AssetPath(LayerFunction));
                LayerObject->SetStringField(TEXT("usage"), IsValid(LayerFunction) ? EnumToString(LayerFunction->GetMaterialFunctionUsage()) : FString());
                LayerObject->SetStringField(TEXT("class"), IsValid(LayerFunction) && LayerFunction->GetClass() ? LayerFunction->GetClass()->GetName() : FString());
                if (Layers.EditorOnly.LayerNames.IsValidIndex(LayerIndex))
                {
                    LayerObject->SetStringField(TEXT("name"), Layers.EditorOnly.LayerNames[LayerIndex].ToString());
                }
                if (Layers.EditorOnly.LayerStates.IsValidIndex(LayerIndex))
                {
                    LayerObject->SetBoolField(TEXT("enabled"), Layers.EditorOnly.LayerStates[LayerIndex]);
                }
                LayerObjects.Add(ObjectValue(LayerObject));
            }

            TArray<TSharedPtr<FJsonValue>> BlendObjects;
            for (int32 BlendIndex = 0; BlendIndex < Layers.Blends.Num(); ++BlendIndex)
            {
                UMaterialFunctionInterface* BlendFunction = Layers.Blends[BlendIndex];
                TSharedRef<FJsonObject> BlendObject = MakeShared<FJsonObject>();
                BlendObject->SetNumberField(TEXT("index"), BlendIndex);
                BlendObject->SetStringField(TEXT("asset_path"), AssetPath(BlendFunction));
                BlendObject->SetStringField(TEXT("usage"), IsValid(BlendFunction) ? EnumToString(BlendFunction->GetMaterialFunctionUsage()) : FString());
                BlendObject->SetStringField(TEXT("class"), IsValid(BlendFunction) && BlendFunction->GetClass() ? BlendFunction->GetClass()->GetName() : FString());
                BlendObjects.Add(ObjectValue(BlendObject));
            }

            TSharedRef<FJsonObject> LayerStack = MakeShared<FJsonObject>();
            LayerStack->SetStringField(TEXT("status"), bCountValid && bEditorOnlyCountsValid ? TEXT("checked") : TEXT("failed"));
            LayerStack->SetNumberField(TEXT("layer_count"), Layers.Layers.Num());
            LayerStack->SetNumberField(TEXT("blend_count"), Layers.Blends.Num());
            LayerStack->SetBoolField(TEXT("count_valid"), bCountValid);
            LayerStack->SetBoolField(TEXT("editor_only_counts_valid"), bEditorOnlyCountsValid);
            LayerStack->SetBoolField(TEXT("layer_graph_built"), LayerExpression->bIsLayerGraphBuilt);
            LayerStack->SetNumberField(TEXT("active_layer_caller_count"), LayerExpression->NumActiveLayerCallers);
            LayerStack->SetNumberField(TEXT("active_blend_caller_count"), LayerExpression->NumActiveBlendCallers);
            LayerStack->SetArrayField(TEXT("layers"), LayerObjects);
            LayerStack->SetArrayField(TEXT("blends"), BlendObjects);
            Node->SetObjectField(TEXT("material_layer_stack"), LayerStack);
        }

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
    Graph->SetNumberField(TEXT("material_attribute_layer_stack_count"), MaterialAttributeLayerStackCount);
    Graph->SetNumberField(TEXT("valid_material_attribute_layer_stack_count"), ValidMaterialAttributeLayerStackCount);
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

} // namespace CodexAssetAutomation::BPLibraryPrivate
