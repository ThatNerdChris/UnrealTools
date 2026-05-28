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
