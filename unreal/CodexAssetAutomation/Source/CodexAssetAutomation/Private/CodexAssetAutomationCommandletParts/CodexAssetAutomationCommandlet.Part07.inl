    if (!Material)
    {
        return;
    }

    Material->GetExpressionCollection().Empty();
    Material->EditorParameters.Empty();
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        ClearMaterialRootInputs(EditorOnly);
        EditorOnly->MarkPackageDirty();
    }
}

UMaterial* AuthorMaterialAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FLinearColor BaseColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.0f);
    if (Operation->HasField(TEXT("base_color")) && !TryReadLinearColorField(Operation, TEXT("base_color"), BaseColor, OutFailureReason))
    {
        return nullptr;
    }

    double Roughness = 0.5;
    Operation->TryGetNumberField(TEXT("roughness"), Roughness);
    double Metallic = 0.0;
    Operation->TryGetNumberField(TEXT("metallic"), Metallic);
    bool bUsedWithSkeletalMesh = false;
    Operation->TryGetBoolField(TEXT("used_with_skeletal_mesh"), bUsedWithSkeletalMesh);

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UMaterial::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UMaterial* Material = Cast<UMaterial>(ExistingObject);
    const bool bCreated = Material == nullptr;
    if (Material == nullptr)
    {
        UMaterialFactoryNew* MaterialFactory = NewObject<UMaterialFactoryNew>();
        Material = Cast<UMaterial>(MaterialFactory->FactoryCreateNew(
            UMaterial::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(Material))
    {
        if (OutFailureReason.IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create material: %s"), *AssetPath);
        }
        return nullptr;
    }

    Material->Modify();
    Material->MaterialDomain = MD_Surface;
    Material->BlendMode = BLEND_Opaque;
    Material->SetShadingModel(MSM_DefaultLit);
    if (bUsedWithSkeletalMesh)
    {
        Material->bUsedWithSkeletalMesh = true;
        bool bNeedsUsageRecompile = false;
        Material->SetMaterialUsage(bNeedsUsageRecompile, MATUSAGE_SkeletalMesh);
    }
    ResetAuthoredMaterialGraph(Material);

    UMaterialExpressionVectorParameter* BaseColorExpression = AddVectorParameterExpression(Material, TEXT("BaseColor"), BaseColor, -400, -120);
    UMaterialExpressionScalarParameter* RoughnessExpression = AddScalarParameterExpression(
        Material,
        TEXT("Roughness"),
        static_cast<float>(FMath::Clamp(Roughness, 0.0, 1.0)),
        -400,
        80);
    if (!BaseColorExpression || !RoughnessExpression)
    {
        OutFailureReason = TEXT("Failed to create BaseColor/Roughness parameter expressions for authored material");
        return nullptr;
    }

    ConnectMaterialProperty(Material, MP_BaseColor, BaseColorExpression);
    ConnectMaterialProperty(Material, MP_Roughness, RoughnessExpression);
    if (UMaterialEditorOnlyData* EditorOnly = Material->GetEditorOnlyData())
    {
        EditorOnly->Modify();
        ClearMaterialInput(EditorOnly->Metallic);
        EditorOnly->Metallic.UseConstant = 1;
        EditorOnly->Metallic.Constant = static_cast<float>(FMath::Clamp(Metallic, 0.0, 1.0));
        EditorOnly->MarkPackageDirty();
    }

    Material->BuildEditorParameterList();
    Material->PostEditChange();
    Material->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Material);
    }
    return Material;
}

UMaterialInstanceConstant* AuthorMaterialInstanceAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);
    FString ParentPath;
    Operation->TryGetStringField(TEXT("parent"), ParentPath);
    if (ParentPath.IsEmpty())
    {
        OutFailureReason = TEXT("Material instance operation requires parent");
        return nullptr;
    }

    FAssetData ParentAssetData;
    UMaterialInterface* ParentMaterial = Cast<UMaterialInterface>(LoadAssetFromPath(AssetRegistry, ParentPath, ParentAssetData));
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
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UMaterialInstanceConstant::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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
        OutFailureReason = FString::Printf(TEXT("Failed to create material instance: %s"), *AssetPath);
        return nullptr;
    }

    Instance->Modify();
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
            if (!TryReadLinearColorValue(Pair.Value, Value, OutFailureReason))
            {
                OutFailureReason = FString::Printf(TEXT("Vector material parameter '%s' is invalid: %s"), *Pair.Key, *OutFailureReason);
                return nullptr;
            }
            Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(*Pair.Key)), Value);
        }
    }

    Instance->PostEditChange();
    Instance->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Instance);
    }
    return Instance;
}

bool SetButtonFocusableForAuthoring(UButton* Button, const bool bFocusable, FString& OutFailureReason)
{
    if (!IsValid(Button))
    {
        OutFailureReason = TEXT("Button is invalid");
        return false;
    }

    FBoolProperty* IsFocusableProperty = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"));
    if (!IsFocusableProperty)
    {
        OutFailureReason = TEXT("UButton IsFocusable property could not be resolved");
        return false;
    }

    IsFocusableProperty->SetPropertyValue_InContainer(Button, bFocusable);
    return true;
}

bool AuthorWidgetMenuStateAnimation(UWidgetBlueprint* WidgetBlueprint, UWidget* AnimationTarget, FString& OutFailureReason)
{
    if (!IsValid(WidgetBlueprint))
    {
        OutFailureReason = TEXT("Widget blueprint is invalid for menu-state animation authoring");
        return false;
    }
    if (!IsValid(AnimationTarget))
    {
        OutFailureReason = TEXT("Menu-state animation target widget is invalid");
        return false;
    }

    AnimationTarget->Modify();
    AnimationTarget->SetRenderOpacity(1.0f);

    const FName AnimationName = MakeUniqueObjectName(WidgetBlueprint, UWidgetAnimation::StaticClass(), TEXT("CodexMenuStatePulse"));
    UWidgetAnimation* MenuAnimation = NewObject<UWidgetAnimation>(WidgetBlueprint, AnimationName, RF_Transactional);
    if (!IsValid(MenuAnimation))
    {
        OutFailureReason = TEXT("Failed to create UWidgetAnimation for menu-state workflow");
        return false;
    }
    MenuAnimation->Modify();
#if WITH_EDITOR
    MenuAnimation->SetDisplayLabel(AnimationName.ToString());
#endif

    MenuAnimation->MovieScene = NewObject<UMovieScene>(MenuAnimation, AnimationName, RF_Transactional);
    UMovieScene* MovieScene = MenuAnimation->GetMovieScene();
    if (!IsValid(MovieScene))
    {
        OutFailureReason = TEXT("Failed to create MovieScene for Widget animation");
        return false;
    }
    MovieScene->Modify();
    MovieScene->SetTickResolutionDirectly(FFrameRate(20, 1));
    MovieScene->SetDisplayRate(FFrameRate(20, 1));

    const FFrameNumber StartFrame(0);
    const FFrameNumber MidFrame(10);
    const FFrameNumber EndFrame(20);
    MovieScene->SetPlaybackRange(StartFrame, EndFrame.Value + 1);
#if WITH_EDITORONLY_DATA
    MovieScene->GetEditorData().WorkStart = 0.0;
    MovieScene->GetEditorData().WorkEnd = 1.0;
    MovieScene->GetEditorData().ViewStart = 0.0;
    MovieScene->GetEditorData().ViewEnd = 1.0;
#endif

    const FGuid PossessableGuid = MovieScene->AddPossessable(AnimationTarget->GetName(), AnimationTarget->GetClass());
    if (!PossessableGuid.IsValid())
    {
        OutFailureReason = TEXT("Failed to add Widget animation possessable binding");
        return false;
    }

    FWidgetAnimationBinding Binding;
    Binding.WidgetName = AnimationTarget->GetFName();
    Binding.AnimationGuid = PossessableGuid;
    Binding.bIsRootWidget = false;
    MenuAnimation->AnimationBindings.Add(Binding);

    UMovieSceneFloatTrack* OpacityTrack = MovieScene->AddTrack<UMovieSceneFloatTrack>(PossessableGuid);
    if (!IsValid(OpacityTrack))
    {
        OutFailureReason = TEXT("Failed to add RenderOpacity float track to Widget animation");
        return false;
    }
    OpacityTrack->Modify();
    OpacityTrack->SetPropertyNameAndPath(FName(TEXT("RenderOpacity")), TEXT("RenderOpacity"));

    UMovieSceneSection* Section = OpacityTrack->CreateNewSection();
    UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(Section);
    if (!IsValid(FloatSection))
    {
        OutFailureReason = TEXT("Failed to create float section for Widget RenderOpacity animation");
        return false;
    }
    FloatSection->Modify();
    FloatSection->SetRange(TRange<FFrameNumber>(StartFrame, EndFrame + 1));
    OpacityTrack->AddSection(*FloatSection);
    OpacityTrack->SetSectionToKey(FloatSection);

    FMovieSceneFloatChannel& Channel = FloatSection->GetChannel();
    Channel.SetDefault(1.0f);
    Channel.AddCubicKey(StartFrame, 1.0f);
    Channel.AddCubicKey(MidFrame, 0.35f);
    Channel.AddCubicKey(EndFrame, 1.0f);
    Channel.AutoSetTangents();

    WidgetBlueprint->Animations.Add(MenuAnimation);
    return true;
}

UWidgetBlueprint* AuthorWidgetBlueprintAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    FString DisplayText = TEXT("Codex UI Smoke");
    Operation->TryGetStringField(TEXT("display_text"), DisplayText);
    if (DisplayText.TrimStartAndEnd().IsEmpty())
    {
        OutFailureReason = TEXT("Widget display_text must not be empty");
        return nullptr;
    }
    bool bIncludeControllerButtons = false;
    Operation->TryGetBoolField(TEXT("include_controller_buttons"), bIncludeControllerButtons);
    bool bIncludeMenuAnimation = false;
    Operation->TryGetBoolField(TEXT("include_menu_animation"), bIncludeMenuAnimation);
    FString PrimaryLabel = TEXT("Accept");
    Operation->TryGetStringField(TEXT("primary_label"), PrimaryLabel);
    FString SecondaryLabel = TEXT("Back");
    Operation->TryGetStringField(TEXT("secondary_label"), SecondaryLabel);
    if (bIncludeControllerButtons && (PrimaryLabel.TrimStartAndEnd().IsEmpty() || SecondaryLabel.TrimStartAndEnd().IsEmpty()))
    {
        OutFailureReason = TEXT("Widget controller button labels must not be empty");
        return nullptr;
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UWidgetBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(ExistingObject);
    const bool bCreated = WidgetBlueprint == nullptr;
    if (WidgetBlueprint == nullptr)
    {
        UWidgetBlueprintFactory* WidgetFactory = NewObject<UWidgetBlueprintFactory>();
        WidgetFactory->BlueprintType = BPTYPE_Normal;
        WidgetFactory->ParentClass = UUserWidget::StaticClass();
        WidgetBlueprint = Cast<UWidgetBlueprint>(WidgetFactory->FactoryCreateNew(
            UWidgetBlueprint::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone | RF_Transactional,
            nullptr,
            GWarn));
    }
    if (!IsValid(WidgetBlueprint) || !WidgetBlueprint->WidgetTree)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create widget blueprint: %s"), *AssetPath);
        return nullptr;
    }

    WidgetBlueprint->Modify();
    WidgetBlueprint->WidgetTree->Modify();

    const FName RootName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
    UCanvasPanel* RootCanvas = WidgetBlueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), RootName);
    if (!IsValid(RootCanvas))
    {
        OutFailureReason = TEXT("Failed to create root CanvasPanel for widget blueprint");
        return nullptr;
    }

    const FName TextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("StatusText"));
    UTextBlock* TextBlock = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TextName);
    if (!IsValid(TextBlock))
    {
        OutFailureReason = TEXT("Failed to create TextBlock for widget blueprint");
        return nullptr;
    }

    TextBlock->SetText(FText::FromString(DisplayText));
    TextBlock->SetVisibility(ESlateVisibility::Visible);
    TextBlock->SetClipping(EWidgetClipping::Inherit);

    WidgetBlueprint->WidgetTree->RootWidget = RootCanvas;
    if (UCanvasPanelSlot* TextSlot = RootCanvas->AddChildToCanvas(TextBlock))
    {
        TextSlot->SetAnchors(FAnchors(0.5f, 0.5f));
        TextSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        TextSlot->SetPosition(bIncludeControllerButtons ? FVector2D(0.0f, -110.0f) : FVector2D(0.0f, 0.0f));
        TextSlot->SetSize(FVector2D(420.0f, 80.0f));
    }

    UButton* PrimaryButton = nullptr;
    if (bIncludeControllerButtons)
    {
        const FName PrimaryButtonName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UButton::StaticClass(), TEXT("PrimaryButton"));
        PrimaryButton = WidgetBlueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), PrimaryButtonName);
        const FName SecondaryButtonName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UButton::StaticClass(), TEXT("SecondaryButton"));
        UButton* SecondaryButton = WidgetBlueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), SecondaryButtonName);
        const FName PrimaryTextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("PrimaryButtonText"));
        UTextBlock* PrimaryText = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), PrimaryTextName);
        const FName SecondaryTextName = MakeUniqueObjectName(WidgetBlueprint->WidgetTree, UTextBlock::StaticClass(), TEXT("SecondaryButtonText"));
        UTextBlock* SecondaryText = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), SecondaryTextName);
        if (!IsValid(PrimaryButton) || !IsValid(SecondaryButton) || !IsValid(PrimaryText) || !IsValid(SecondaryText))
        {
            OutFailureReason = TEXT("Failed to create controller navigation buttons for widget blueprint");
            return nullptr;
        }

        PrimaryText->SetText(FText::FromString(PrimaryLabel));
        PrimaryText->SetVisibility(ESlateVisibility::Visible);
        PrimaryText->SetClipping(EWidgetClipping::Inherit);
        SecondaryText->SetText(FText::FromString(SecondaryLabel));
        SecondaryText->SetVisibility(ESlateVisibility::Visible);
        SecondaryText->SetClipping(EWidgetClipping::Inherit);

        if (!SetButtonFocusableForAuthoring(PrimaryButton, true, OutFailureReason)
            || !SetButtonFocusableForAuthoring(SecondaryButton, true, OutFailureReason))
        {
            return nullptr;
        }
        PrimaryButton->SetVisibility(ESlateVisibility::Visible);
        PrimaryButton->SetClipping(EWidgetClipping::Inherit);
        PrimaryButton->SetContent(PrimaryText);
        SecondaryButton->SetVisibility(ESlateVisibility::Visible);
        SecondaryButton->SetClipping(EWidgetClipping::Inherit);
        SecondaryButton->SetContent(SecondaryText);

        if (UCanvasPanelSlot* PrimarySlot = RootCanvas->AddChildToCanvas(PrimaryButton))
        {
            PrimarySlot->SetAnchors(FAnchors(0.5f, 0.5f));
            PrimarySlot->SetAlignment(FVector2D(0.5f, 0.5f));
            PrimarySlot->SetPosition(FVector2D(-130.0f, 40.0f));
            PrimarySlot->SetSize(FVector2D(220.0f, 64.0f));
        }
        if (UCanvasPanelSlot* SecondarySlot = RootCanvas->AddChildToCanvas(SecondaryButton))
        {
            SecondarySlot->SetAnchors(FAnchors(0.5f, 0.5f));
            SecondarySlot->SetAlignment(FVector2D(0.5f, 0.5f));
            SecondarySlot->SetPosition(FVector2D(130.0f, 40.0f));
            SecondarySlot->SetSize(FVector2D(220.0f, 64.0f));
        }

        PrimaryButton->Navigation = NewObject<UWidgetNavigation>(PrimaryButton, UWidgetNavigation::StaticClass(), NAME_None, RF_Transactional);
        SecondaryButton->Navigation = NewObject<UWidgetNavigation>(SecondaryButton, UWidgetNavigation::StaticClass(), NAME_None, RF_Transactional);
        if (PrimaryButton->Navigation && SecondaryButton->Navigation)
        {
            PrimaryButton->Navigation->Right.Rule = EUINavigationRule::Explicit;
            PrimaryButton->Navigation->Right.Widget = SecondaryButton;
            PrimaryButton->Navigation->Right.WidgetToFocus = SecondaryButton->GetFName();
            PrimaryButton->Navigation->Next.Rule = EUINavigationRule::Explicit;
            PrimaryButton->Navigation->Next.Widget = SecondaryButton;
            PrimaryButton->Navigation->Next.WidgetToFocus = SecondaryButton->GetFName();

            SecondaryButton->Navigation->Left.Rule = EUINavigationRule::Explicit;
            SecondaryButton->Navigation->Left.Widget = PrimaryButton;
            SecondaryButton->Navigation->Left.WidgetToFocus = PrimaryButton->GetFName();
            SecondaryButton->Navigation->Previous.Rule = EUINavigationRule::Explicit;
            SecondaryButton->Navigation->Previous.Widget = PrimaryButton;
            SecondaryButton->Navigation->Previous.WidgetToFocus = PrimaryButton->GetFName();
        }
    }

    if (bIncludeMenuAnimation)
    {
        UWidget* AnimationTarget = IsValid(PrimaryButton) ? Cast<UWidget>(PrimaryButton) : Cast<UWidget>(TextBlock);
        if (!AuthorWidgetMenuStateAnimation(WidgetBlueprint, AnimationTarget, OutFailureReason))
        {
            return nullptr;
        }
    }

    FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);
    WidgetBlueprint->PostEditChange();
    WidgetBlueprint->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(WidgetBlueprint);
    }
    return WidgetBlueprint;
}

UBlueprint* AuthorVehicleShowcaseBlueprintAsset(
    const TSharedPtr<FJsonObject>& Operation,
    IAssetRegistry& AssetRegistry,
    FString& OutFailureReason)
{
    FString AssetPath;
    if (!Operation->TryGetStringField(TEXT("asset_path"), AssetPath) || AssetPath.IsEmpty())
    {
        OutFailureReason = TEXT("create_vehicle_showcase_blueprint requires asset_path");
        return nullptr;
    }

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);

    auto LoadRequiredAsset = [&AssetRegistry, &OutFailureReason](const TSharedPtr<FJsonObject>& SourceOperation, const TCHAR* FieldName, UClass* ExpectedClass) -> UObject*
    {
        FString Path;
        SourceOperation->TryGetStringField(FieldName, Path);
        if (Path.TrimStartAndEnd().IsEmpty())
        {
            OutFailureReason = FString::Printf(TEXT("create_vehicle_showcase_blueprint requires %s"), FieldName);
            return nullptr;
        }

        FAssetData AssetData;
        UObject* LoadedAsset = LoadAssetFromPath(AssetRegistry, Path, AssetData);
        if (!IsValid(LoadedAsset) || !LoadedAsset->IsA(ExpectedClass))
        {
            OutFailureReason = FString::Printf(
                TEXT("%s could not be loaded as %s: %s"),
                FieldName,
                ExpectedClass ? *ExpectedClass->GetName() : TEXT("expected asset class"),
                *Path);
            return nullptr;
        }
        return LoadedAsset;
    };

    USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(LoadRequiredAsset(Operation, TEXT("skeletal_mesh"), USkeletalMesh::StaticClass()));
    if (!IsValid(SkeletalMesh))
    {
        return nullptr;
    }
    UMaterialInterface* PaintMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("paint_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(PaintMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TireMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("tire_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(TireMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* HubMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("hub_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(HubMaterial))
    {
        return nullptr;
    }
    UMaterialInterface* TrimMaterial = Cast<UMaterialInterface>(LoadRequiredAsset(Operation, TEXT("trim_material"), UMaterialInterface::StaticClass()));
    if (!IsValid(TrimMaterial))
    {
        return nullptr;
    }
    UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(LoadRequiredAsset(Operation, TEXT("niagara_system"), UNiagaraSystem::StaticClass()));
    if (!IsValid(NiagaraSystem))
    {
        return nullptr;
    }
    UBlueprint* ControlRigBlueprint = Cast<UBlueprint>(LoadRequiredAsset(Operation, TEXT("control_rig"), UBlueprint::StaticClass()));
    if (!IsValid(ControlRigBlueprint) || !ControlRigBlueprint->GeneratedClass || !ControlRigBlueprint->GeneratedClass->IsChildOf(UControlRig::StaticClass()))
    {
        OutFailureReason = TEXT("control_rig must be a compiled Control Rig Blueprint with a generated UControlRig class");
        return nullptr;
    }
    USoundBase* EngineSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("engine_sound"), USoundBase::StaticClass()));
    if (!IsValid(EngineSound))
    {
        return nullptr;
    }
    USoundBase* AccelerationSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("acceleration_sound"), USoundBase::StaticClass()));
    if (!IsValid(AccelerationSound))
    {
        return nullptr;
    }
    USoundBase* BrakeSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("brake_sound"), USoundBase::StaticClass()));
    if (!IsValid(BrakeSound))
    {
        return nullptr;
    }
    USoundBase* HardTurnSound = Cast<USoundBase>(LoadRequiredAsset(Operation, TEXT("hard_turn_sound"), USoundBase::StaticClass()));
    if (!IsValid(HardTurnSound))
    {
        return nullptr;
    }

    double NumberValue = 0.0;
    float WheelRadiusCm = 34.0f;
    if (Operation->TryGetNumberField(TEXT("wheel_radius"), NumberValue))
    {
        WheelRadiusCm = FMath::Clamp(static_cast<float>(NumberValue), 1.0f, 250.0f);
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UBlueprint::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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

    UBlueprint* Blueprint = Cast<UBlueprint>(ExistingObject);
    const bool bCreated = Blueprint == nullptr;
    if (Blueprint == nullptr)
    {
        Blueprint = FKismetEditorUtilities::CreateBlueprint(
            AActor::StaticClass(),
            Package,
            FName(*AssetName),
            BPTYPE_Normal,
            UBlueprint::StaticClass(),
            UBlueprintGeneratedClass::StaticClass());
    }
    if (!IsValid(Blueprint) || !Blueprint->SimpleConstructionScript)
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Actor Blueprint: %s"), *AssetPath);
        return nullptr;
    }

    Blueprint->Modify();
    USimpleConstructionScript* SCS = Blueprint->SimpleConstructionScript;
    SCS->Modify();

    const FName TailpipeSocketName(TEXT("TailpipeSocket"));
    auto CreateNode = [&SCS, &OutFailureReason](UClass* ComponentClass, const FName VariableName) -> USCS_Node*
    {
        USCS_Node* Node = SCS->CreateNode(ComponentClass, VariableName);
        if (!IsValid(Node) || !IsValid(Node->ComponentTemplate))
        {
            OutFailureReason = FString::Printf(TEXT("Failed to create Blueprint component node: %s"), *VariableName.ToString());
            return nullptr;
        }
        Node->ComponentTemplate->ComponentTags.AddUnique(TEXT("CodexVehicleShowcase"));
        return Node;
    };

    USCS_Node* RootNode = CreateNode(USceneComponent::StaticClass(), TEXT("SceneRoot"));
    if (!RootNode)
    {
        return nullptr;
    }
    USceneComponent* RootComponent = Cast<USceneComponent>(RootNode->ComponentTemplate);
    RootComponent->Mobility = EComponentMobility::Movable;
    SCS->AddNode(RootNode);

    USCS_Node* MeshNode = CreateNode(USkeletalMeshComponent::StaticClass(), TEXT("CarMesh"));
    if (!MeshNode)
    {
        return nullptr;
    }
    USkeletalMeshComponent* MeshComponent = Cast<USkeletalMeshComponent>(MeshNode->ComponentTemplate);
    MeshComponent->SetSkeletalMesh(SkeletalMesh);
    MeshComponent->SetMaterial(0, PaintMaterial);
    MeshComponent->SetMaterial(1, TireMaterial);
    MeshComponent->SetMaterial(2, HubMaterial);
    MeshComponent->SetMaterial(3, TrimMaterial);
    MeshComponent->SetRelativeLocation(FVector::ZeroVector);
    MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
    RootNode->AddChildNode(MeshNode);

    USCS_Node* ControlRigNode = CreateNode(UControlRigComponent::StaticClass(), TEXT("VehicleControlRig"));
    if (!ControlRigNode)
    {
        return nullptr;
    }
    UControlRigComponent* ControlRigComponent = Cast<UControlRigComponent>(ControlRigNode->ComponentTemplate);
    ControlRigComponent->SetControlRigClass(TSubclassOf<UControlRig>(ControlRigBlueprint->GeneratedClass));
    ControlRigComponent->bUpdateRigOnTick = true;
    ControlRigComponent->bUpdateInEditor = true;
    ControlRigComponent->bDrawBones = false;
    ControlRigComponent->bAutoActivate = true;
    MeshNode->AddChildNode(ControlRigNode);

    USCS_Node* NiagaraNode = CreateNode(UNiagaraComponent::StaticClass(), TEXT("TailpipeFireSparks"));
    if (!NiagaraNode)
    {
        return nullptr;
    }
    UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(NiagaraNode->ComponentTemplate);
    NiagaraComponent->SetAsset(NiagaraSystem);
    NiagaraComponent->bAutoActivate = true;
    NiagaraComponent->SetRelativeLocation(FVector(-18.0f, 0.0f, 0.0f));
    NiagaraComponent->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
    NiagaraComponent->SetRelativeScale3D(FVector(0.48f, 0.48f, 0.48f));
    NiagaraNode->AttachToName = TailpipeSocketName;
    MeshNode->AddChildNode(NiagaraNode);

    auto AddAudioNode = [&CreateNode, &MeshNode](const FName NodeName, USoundBase* Sound, const bool bAutoActivate, const FVector& RelativeLocation) -> UAudioComponent*
    {
        USCS_Node* AudioNode = CreateNode(UAudioComponent::StaticClass(), NodeName);
        if (!AudioNode)
        {
            return nullptr;
        }
        UAudioComponent* AudioComponent = Cast<UAudioComponent>(AudioNode->ComponentTemplate);
        AudioComponent->SetSound(Sound);
        AudioComponent->bAutoActivate = bAutoActivate;
        AudioComponent->VolumeMultiplier = bAutoActivate ? 0.55f : 0.82f;
        AudioComponent->SetRelativeLocation(RelativeLocation);
        MeshNode->AddChildNode(AudioNode);
        return AudioComponent;
    };

    if (!AddAudioNode(TEXT("EngineLoopAudio"), EngineSound, true, FVector(24.0f, 0.0f, 78.0f))
        || !AddAudioNode(TEXT("AccelerationAudio"), AccelerationSound, false, FVector(64.0f, 0.0f, 70.0f))
        || !AddAudioNode(TEXT("BrakeAudio"), BrakeSound, false, FVector(-40.0f, 0.0f, 54.0f))
        || !AddAudioNode(TEXT("HardTurnAudio"), HardTurnSound, false, FVector(0.0f, 0.0f, 82.0f)))
    {
        OutFailureReason = TEXT("Failed to create one or more vehicle audio components");
        return nullptr;
    }

    USCS_Node* DriveNode = CreateNode(UCodexVehicleShowcaseDriveComponent::StaticClass(), TEXT("VehicleDriveRuntime"));
    if (!DriveNode)
    {
        return nullptr;
    }
    UCodexVehicleShowcaseDriveComponent* DriveComponent = Cast<UCodexVehicleShowcaseDriveComponent>(DriveNode->ComponentTemplate);
    DriveComponent->WheelRadiusCm = WheelRadiusCm;
    DriveComponent->bAutoPreviewMotionWhenStationary = true;
    DriveComponent->PreviewDriveSpeedCmPerSecond = 180.0f;
    DriveComponent->PreviewSteerAmplitudeDegrees = 26.0f;
    SCS->AddNode(DriveNode);

#if WITH_METADATA
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleShowcaseBlueprint"), TEXT("true"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexAuthoringSource"), TEXT("ue_native_from_scratch_actor_blueprint"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleSkeletalMesh"), *SkeletalMesh->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehiclePaintMaterial"), *PaintMaterial->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleNiagaraSystem"), *NiagaraSystem->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleControlRig"), *ControlRigBlueprint->GetPathName());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleTailpipeSocket"), *TailpipeSocketName.ToString());
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleRuntimeDriverComponent"), TEXT("VehicleDriveRuntime"));
    Package->GetMetaData().SetValue(Blueprint, TEXT("CodexVehicleAudioComponents"), TEXT("EngineLoopAudio;AccelerationAudio;BrakeAudio;HardTurnAudio"));
#endif

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error || !Blueprint->GeneratedClass || !Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
    {
        OutFailureReason = TEXT("Vehicle showcase Actor Blueprint failed to compile as an AActor Blueprint");
        return nullptr;
    }

    Blueprint->PostEditChange();
    Blueprint->MarkPackageDirty();
    Package->SetDirtyFlag(true);
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Blueprint);
    }
    return Blueprint;
}

UNiagaraSystem* AuthorNiagaraSystemAsset(const TSharedPtr<FJsonObject>& Operation, FString& OutFailureReason)
{
    FString AssetPath;
    Operation->TryGetStringField(TEXT("asset_path"), AssetPath);

    bool bReplaceExisting = false;
    Operation->TryGetBoolField(TEXT("replace_existing"), bReplaceExisting);
    FString EmitterMode = TEXT("empty");
    Operation->TryGetStringField(TEXT("emitter_mode"), EmitterMode);
    FString EmitterName = TEXT("CodexSprite");
    Operation->TryGetStringField(TEXT("emitter_name"), EmitterName);
    if (EmitterName.TrimStartAndEnd().IsEmpty())
    {
        EmitterName = TEXT("CodexSprite");
    }
    FString EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    Operation->TryGetStringField(TEXT("emitter_template"), EmitterTemplatePath);
    if (EmitterTemplatePath.TrimStartAndEnd().IsEmpty())
    {
        EmitterTemplatePath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain");
    }

    UPackage* Package = nullptr;
    UObject* ExistingObject = nullptr;
    FString PackageName;
    FString AssetName;
    if (!PrepareAuthorPackage(AssetPath, bReplaceExisting, UNiagaraSystem::StaticClass(), Package, ExistingObject, PackageName, AssetName, OutFailureReason))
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
            UNiagaraSystemFactoryNew::InitializeSystem(NiagaraSystem, false);
        }
    }
    if (!IsValid(NiagaraSystem))
    {
        OutFailureReason = FString::Printf(TEXT("Failed to create Niagara system: %s"), *AssetPath);
        return nullptr;
    }

    bool bAuthoredStatelessEmitter = false;
    const bool bRequiresNonEmptyEmitter = EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("stateless-sprite"), ESearchCase::IgnoreCase)
        || EmitterMode.Equals(TEXT("template"), ESearchCase::IgnoreCase);

    if (EmitterMode.Equals(TEXT("default-sprite"), ESearchCase::IgnoreCase)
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

            Renderer->Material = Cast<UMaterialInterface>(FSoftObjectPath(TEXT("Material'/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial'")).TryLoad());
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
        OutFailureReason = FString::Printf(TEXT("Unsupported Niagara emitter_mode '%s'. Supported modes are default-sprite, stateless-sprite, template, and empty."), *EmitterMode);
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
    NiagaraSystem->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(NiagaraSystem);
    }
