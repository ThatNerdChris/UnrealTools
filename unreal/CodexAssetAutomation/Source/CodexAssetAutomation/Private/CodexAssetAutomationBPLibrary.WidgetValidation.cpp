#include "CodexAssetAutomationBPLibrary.Internal.h"

namespace CodexAssetAutomation::BPLibraryPrivate
{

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

} // namespace CodexAssetAutomation::BPLibraryPrivate
