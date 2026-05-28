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

FString CodexSanitizeObservationFileName(const FString& Value)
{
    FString Safe;
    Safe.Reserve(Value.Len());
    for (const TCHAR Character : Value)
    {
        Safe.AppendChar(FChar::IsAlnum(Character) ? Character : TEXT('_'));
    }
    return Safe.IsEmpty() ? TEXT("asset") : Safe;
}

TSharedRef<FJsonObject> CodexBuildImageRecord(const FString& Kind, const FString& AssetPath, const FString& ViewName)
{
    TSharedRef<FJsonObject> Image = MakeShared<FJsonObject>();
    Image->SetStringField(TEXT("kind"), Kind);
    Image->SetStringField(TEXT("asset"), AssetPath);
    if (!ViewName.IsEmpty())
    {
        Image->SetStringField(TEXT("view"), ViewName);
    }
    return Image;
}

bool CodexSaveImagePng(const FImageView& Image, const FString& PngPath, int64& OutBytes, FString& OutError)
{
    TArray64<uint8> PngData;
    if (!FImageUtils::CompressImage(PngData, TEXT("png"), Image) || PngData.Num() == 0)
    {
        OutError = TEXT("Failed to encode PNG");
        return false;
    }

    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PngPath), true);
    if (!FFileHelper::SaveArrayToFile(PngData, *PngPath))
    {
        OutError = FString::Printf(TEXT("Failed to write PNG: %s"), *PngPath);
        return false;
    }

    OutBytes = PngData.Num();
    return true;
}

void CodexDrawPoint(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const int32 X, const int32 Y, const FColor& Color, const int32 Radius)
{
    for (int32 OffsetY = -Radius; OffsetY <= Radius; ++OffsetY)
    {
        for (int32 OffsetX = -Radius; OffsetX <= Radius; ++OffsetX)
        {
            const int32 PixelX = X + OffsetX;
            const int32 PixelY = Y + OffsetY;
            if (PixelX >= 0 && PixelX < Width && PixelY >= 0 && PixelY < Height)
            {
                Pixels[PixelY * Width + PixelX] = Color;
            }
        }
    }
}

void CodexDrawLine(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, FIntPoint A, FIntPoint B, const FColor& Color, const int32 Radius = 1)
{
    const int32 Dx = FMath::Abs(B.X - A.X);
    const int32 Sx = A.X < B.X ? 1 : -1;
    const int32 Dy = -FMath::Abs(B.Y - A.Y);
    const int32 Sy = A.Y < B.Y ? 1 : -1;
    int32 Error = Dx + Dy;

    for (;;)
    {
        CodexDrawPoint(Pixels, Width, Height, A.X, A.Y, Color, Radius);
        if (A == B)
        {
            break;
        }
        const int32 TwiceError = 2 * Error;
        if (TwiceError >= Dy)
        {
            Error += Dy;
            A.X += Sx;
        }
        if (TwiceError <= Dx)
        {
            Error += Dx;
            A.Y += Sy;
        }
    }
}

void CodexDrawFilledRect(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color)
{
    const int32 X0 = FMath::Clamp(FMath::Min(Min.X, Max.X), 0, Width - 1);
    const int32 X1 = FMath::Clamp(FMath::Max(Min.X, Max.X), 0, Width - 1);
    const int32 Y0 = FMath::Clamp(FMath::Min(Min.Y, Max.Y), 0, Height - 1);
    const int32 Y1 = FMath::Clamp(FMath::Max(Min.Y, Max.Y), 0, Height - 1);
    for (int32 Y = Y0; Y <= Y1; ++Y)
    {
        for (int32 X = X0; X <= X1; ++X)
        {
            Pixels[Y * Width + X] = Color;
        }
    }
}

void CodexDrawRectOutline(TArrayView64<FColor> Pixels, const int32 Width, const int32 Height, const FIntPoint Min, const FIntPoint Max, const FColor& Color, const int32 Radius = 1)
{
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Min.Y), FIntPoint(Max.X, Min.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Min.Y), FIntPoint(Max.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Max.X, Max.Y), FIntPoint(Min.X, Max.Y), Color, Radius);
    CodexDrawLine(Pixels, Width, Height, FIntPoint(Min.X, Max.Y), FIntPoint(Min.X, Min.Y), Color, Radius);
}

FColor CodexStableObservationColor(const FString& Value)
{
    const uint32 Hash = GetTypeHash(Value);
    return FColor(
        static_cast<uint8>(72 + (Hash & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 8) & 0x7Fu)),
        static_cast<uint8>(72 + ((Hash >> 16) & 0x7Fu)),
        255);
}

bool CodexHasVisibleAlphaPixels(const FImageView& Image)
{
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return false;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    int32 VisiblePixels = 0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        if (Pixel.A > 8)
        {
            ++VisiblePixels;
            if (VisiblePixels >= 16)
            {
                return true;
            }
        }
    }
    return false;
}

struct FCodexImageColorStats
{
    int64 PixelCount = 0;
    int64 VisiblePixelCount = 0;
    double VisiblePixelFraction = 0.0;
    double AverageR = 0.0;
    double AverageG = 0.0;
    double AverageB = 0.0;
    double AverageA = 0.0;
    double MaxLuma = 0.0;
    double LumaStdDev = 0.0;
};

FCodexImageColorStats CodexMeasureImageColorStats(const FImageView& Image)
{
    FCodexImageColorStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    double SumR = 0.0;
    double SumG = 0.0;
    double SumB = 0.0;
    double SumA = 0.0;
    double SumLuma = 0.0;
    double SumLumaSq = 0.0;
    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        SumA += Pixel.A;
        if (Pixel.A <= 8)
        {
            continue;
        }

        ++Stats.VisiblePixelCount;
        SumR += Pixel.R;
        SumG += Pixel.G;
        SumB += Pixel.B;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        SumLuma += Luma;
        SumLumaSq += Luma * Luma;
        Stats.MaxLuma = FMath::Max(Stats.MaxLuma, Luma);
    }

    if (Stats.PixelCount > 0)
    {
        Stats.AverageA = SumA / static_cast<double>(Stats.PixelCount);
        Stats.VisiblePixelFraction = static_cast<double>(Stats.VisiblePixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.VisiblePixelCount > 0)
    {
        const double VisibleCount = static_cast<double>(Stats.VisiblePixelCount);
        Stats.AverageR = SumR / VisibleCount;
        Stats.AverageG = SumG / VisibleCount;
        Stats.AverageB = SumB / VisibleCount;
        const double MeanLuma = SumLuma / VisibleCount;
        const double Variance = FMath::Max(0.0, (SumLumaSq / VisibleCount) - (MeanLuma * MeanLuma));
        Stats.LumaStdDev = FMath::Sqrt(Variance);
    }
    return Stats;
}

void CodexWriteImageColorStats(const TSharedRef<FJsonObject>& Image, const FCodexImageColorStats& Stats)
{
    Image->SetNumberField(TEXT("pixel_count"), static_cast<double>(Stats.PixelCount));
    Image->SetNumberField(TEXT("visible_pixel_count"), static_cast<double>(Stats.VisiblePixelCount));
    Image->SetNumberField(TEXT("visible_pixel_fraction"), Stats.VisiblePixelFraction);
    Image->SetNumberField(TEXT("average_red"), Stats.AverageR);
    Image->SetNumberField(TEXT("average_green"), Stats.AverageG);
    Image->SetNumberField(TEXT("average_blue"), Stats.AverageB);
    Image->SetNumberField(TEXT("average_alpha"), Stats.AverageA);
    Image->SetNumberField(TEXT("max_luma"), Stats.MaxLuma);
    Image->SetNumberField(TEXT("luma_std_dev"), Stats.LumaStdDev);
}

struct FCodexImageBrightStats
{
    int64 PixelCount = 0;
    int64 BrightPixelCount = 0;
    double BrightPixelFraction = 0.0;
};

FCodexImageBrightStats CodexMeasureImageBrightStats(const FImageView& Image, const double LumaThreshold)
{
    FCodexImageBrightStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        const double Luma = (static_cast<double>(Pixel.R) + Pixel.G + Pixel.B) / 3.0;
        if (Pixel.A > 8 && Luma >= LumaThreshold)
        {
            ++Stats.BrightPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.BrightPixelFraction = static_cast<double>(Stats.BrightPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    return Stats;
}

struct FCodexImageMagentaStats
{
    int64 PixelCount = 0;
    int64 BrightCandidatePixelCount = 0;
    int64 MagentaPixelCount = 0;
    double MagentaPixelFraction = 0.0;
    double MagentaBrightPixelFraction = 0.0;
};

FCodexImageMagentaStats CodexMeasureImageMagentaStats(const FImageView& Image, const double MinimumLuma)
{
    FCodexImageMagentaStats Stats;
    if (Image.RawData == nullptr || Image.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage Converted;
    FImageView BgraView = Image;
    if (Image.Format != ERawImageFormat::BGRA8)
    {
        Image.CopyTo(Converted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        BgraView = Converted;
    }

    for (const FColor& Pixel : BgraView.AsBGRA8())
    {
        ++Stats.PixelCount;
        if (Pixel.A <= 8)
        {
            continue;
        }

        const double R = static_cast<double>(Pixel.R);
        const double G = static_cast<double>(Pixel.G);
        const double B = static_cast<double>(Pixel.B);
        const double Luma = (R + G + B) / 3.0;
        if (Luma < MinimumLuma)
        {
            continue;
        }

        ++Stats.BrightCandidatePixelCount;
        const bool bMagentaDominant = R >= 70.0
            && B >= 60.0
            && R >= G * 1.25
            && B >= G * 1.10
            && FMath::Abs(R - B) <= 110.0;
        if (bMagentaDominant)
        {
            ++Stats.MagentaPixelCount;
        }
    }

    if (Stats.PixelCount > 0)
    {
        Stats.MagentaPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.PixelCount);
    }
    if (Stats.BrightCandidatePixelCount > 0)
    {
        Stats.MagentaBrightPixelFraction = static_cast<double>(Stats.MagentaPixelCount) / static_cast<double>(Stats.BrightCandidatePixelCount);
    }
    return Stats;
}

void CodexWriteImageMagentaStats(const TSharedRef<FJsonObject>& Image, const FCodexImageMagentaStats& Stats)
{
    Image->SetNumberField(TEXT("magenta_pixel_count"), static_cast<double>(Stats.MagentaPixelCount));
    Image->SetNumberField(TEXT("magenta_pixel_fraction"), Stats.MagentaPixelFraction);
    Image->SetNumberField(TEXT("magenta_bright_candidate_pixel_count"), static_cast<double>(Stats.BrightCandidatePixelCount));
    Image->SetNumberField(TEXT("magenta_bright_pixel_fraction"), Stats.MagentaBrightPixelFraction);
}

struct FCodexImageDeltaStats
{
    int64 ComparedPixelCount = 0;
    int64 ChangedPixelCount = 0;
    double ChangedPixelFraction = 0.0;
    double MeanAbsLumaDelta = 0.0;
    double MaxAbsLumaDelta = 0.0;
};

FCodexImageDeltaStats CodexMeasureImageDeltaStats(const FImageView& PreviousImage, const FImageView& CurrentImage, const double ChangedLumaThreshold)
{
    FCodexImageDeltaStats Stats;
    if (PreviousImage.RawData == nullptr || CurrentImage.RawData == nullptr || PreviousImage.GetNumPixels() <= 0 || CurrentImage.GetNumPixels() <= 0)
    {
        return Stats;
    }

    FImage PreviousConverted;
    FImage CurrentConverted;
    FImageView PreviousBgra = PreviousImage;
    FImageView CurrentBgra = CurrentImage;
    if (PreviousImage.Format != ERawImageFormat::BGRA8)
    {
        PreviousImage.CopyTo(PreviousConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        PreviousBgra = PreviousConverted;
    }
    if (CurrentImage.Format != ERawImageFormat::BGRA8)
    {
        CurrentImage.CopyTo(CurrentConverted, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
        CurrentBgra = CurrentConverted;
    }

    const TArrayView64<const FColor> PreviousPixels = PreviousBgra.AsBGRA8();
    const TArrayView64<const FColor> CurrentPixels = CurrentBgra.AsBGRA8();
    const int64 PixelCount = FMath::Min<int64>(PreviousPixels.Num(), CurrentPixels.Num());
    double SumAbsLumaDelta = 0.0;
    for (int64 Index = 0; Index < PixelCount; ++Index)
    {
        const FColor& A = PreviousPixels[Index];
        const FColor& B = CurrentPixels[Index];
        const double LumaA = (static_cast<double>(A.R) + A.G + A.B) / 3.0;
        const double LumaB = (static_cast<double>(B.R) + B.G + B.B) / 3.0;
        const double AbsDelta = FMath::Abs(LumaB - LumaA);
        SumAbsLumaDelta += AbsDelta;
        Stats.MaxAbsLumaDelta = FMath::Max(Stats.MaxAbsLumaDelta, AbsDelta);
        if (AbsDelta >= ChangedLumaThreshold)
        {
            ++Stats.ChangedPixelCount;
        }
    }

    Stats.ComparedPixelCount = PixelCount;
    if (PixelCount > 0)
    {
        Stats.ChangedPixelFraction = static_cast<double>(Stats.ChangedPixelCount) / static_cast<double>(PixelCount);
        Stats.MeanAbsLumaDelta = SumAbsLumaDelta / static_cast<double>(PixelCount);
    }
    return Stats;
}

FString CodexAudioPlayStateToString(const EAudioComponentPlayState PlayState)
{
    switch (PlayState)
    {
    case EAudioComponentPlayState::Playing:
        return TEXT("Playing");
    case EAudioComponentPlayState::Stopped:
        return TEXT("Stopped");
    case EAudioComponentPlayState::Paused:
        return TEXT("Paused");
    case EAudioComponentPlayState::FadingIn:
        return TEXT("FadingIn");
    case EAudioComponentPlayState::FadingOut:
        return TEXT("FadingOut");
    default:
        return TEXT("Unknown");
    }
}

TSharedRef<FJsonObject> CodexRunSoundWavePlaybackProbe(USoundWave* SoundWave)
{
    TSharedRef<FJsonObject> Probe = MakeShared<FJsonObject>();
    Probe->SetStringField(TEXT("method"), TEXT("UGameplayStatics::CreateSound2D + UAudioComponent::Play/IsPlaying/GetPlayState in live UnrealEditor.exe"));
    Probe->SetStringField(TEXT("runtime"), IsRunningCommandlet() ? TEXT("unreal_commandlet_cpp") : TEXT("live_unreal_editor_cpp_bridge"));
    Probe->SetStringField(TEXT("asset_path"), IsValid(SoundWave) ? SoundWave->GetPathName() : FString());
    Probe->SetBoolField(TEXT("is_running_commandlet"), IsRunningCommandlet());
    Probe->SetBoolField(TEXT("gengine_available"), GEngine != nullptr);
    Probe->SetBoolField(TEXT("engine_uses_sound"), GEngine != nullptr && GEngine->UseSound());
    Probe->SetNumberField(TEXT("probe_wait_seconds"), 0.10);

    auto Fail = [&Probe](const FString& Reason) -> TSharedRef<FJsonObject>
    {
        Probe->SetStringField(TEXT("status"), TEXT("failed"));
        Probe->SetStringField(TEXT("reason"), Reason);
        return Probe;
    };

    if (IsRunningCommandlet())
    {
        return Fail(TEXT("Audio playback probing requires live UnrealEditor.exe runtime, not commandlet runtime"));
    }
    if (!IsValid(SoundWave))
    {
        return Fail(TEXT("SoundWave could not be loaded"));
    }

    Probe->SetBoolField(TEXT("sound_is_playable"), SoundWave->IsPlayable());
    if (!SoundWave->IsPlayable())
    {
        return Fail(TEXT("USoundWave::IsPlayable returned false"));
    }
    if (GEngine == nullptr || !GEngine->UseSound())
    {
        return Fail(TEXT("Unreal sound is disabled in this editor process; rerun live observation with --enable-audio-playback so the host does not pass -NoSound"));
    }

    UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    Probe->SetBoolField(TEXT("editor_world_available"), EditorWorld != nullptr);
    if (EditorWorld == nullptr)
    {
        return Fail(TEXT("Editor world was unavailable for live audio playback probing"));
    }

    const bool bOriginalAllowAudioPlayback = EditorWorld->bAllowAudioPlayback;
    bool bForcedAudioPlayback = false;
    Probe->SetBoolField(TEXT("world_allowed_audio_playback_before_probe"), bOriginalAllowAudioPlayback);
    if (!EditorWorld->bAllowAudioPlayback)
    {
        EditorWorld->bAllowAudioPlayback = true;
        bForcedAudioPlayback = true;
    }
    Probe->SetBoolField(TEXT("world_audio_forced_enabled"), bForcedAudioPlayback);
    ON_SCOPE_EXIT
    {
        if (EditorWorld)
        {
            EditorWorld->bAllowAudioPlayback = bOriginalAllowAudioPlayback;
        }
    };

    UAudioComponent* AudioComponent = UGameplayStatics::CreateSound2D(EditorWorld, SoundWave, 0.25f, 1.0f, 0.0f, nullptr, false, false);
    Probe->SetBoolField(TEXT("audio_component_created"), AudioComponent != nullptr);
    if (AudioComponent == nullptr)
    {
        return Fail(TEXT("UGameplayStatics::CreateSound2D returned null"));
    }

    ON_SCOPE_EXIT
    {
        if (AudioComponent)
        {
            AudioComponent->Stop();
            AudioComponent->DestroyComponent();
        }
    };

    Probe->SetStringField(TEXT("initial_play_state"), CodexAudioPlayStateToString(AudioComponent->GetPlayState()));
    Probe->SetBoolField(TEXT("initial_is_playing"), AudioComponent->IsPlaying());

    AudioComponent->Play(0.0f);
    const bool bImmediateIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterPlay = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("play_called"), true);
    Probe->SetBoolField(TEXT("immediate_is_playing"), bImmediateIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_play"), CodexAudioPlayStateToString(StateAfterPlay));

    FPlatformProcess::Sleep(0.10);
    const bool bPostWaitIsPlaying = AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterWait = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("post_wait_is_playing"), bPostWaitIsPlaying);
    Probe->SetStringField(TEXT("play_state_after_wait"), CodexAudioPlayStateToString(StateAfterWait));

    AudioComponent->Stop();
    const bool bStoppedAfterStop = !AudioComponent->IsPlaying();
    const EAudioComponentPlayState StateAfterStop = AudioComponent->GetPlayState();
    Probe->SetBoolField(TEXT("stop_called"), true);
    Probe->SetBoolField(TEXT("stopped_after_stop"), bStoppedAfterStop);
