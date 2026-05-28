#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "CodexAssetAutomationBPLibrary.generated.h"

UCLASS()
class CODEXASSETAUTOMATION_API UCodexAssetAutomationBPLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString GetPluginCapabilityJson();

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildUnknownValidatorJson(const FString& Domain, const FString& AssetPath, const FString& Reason);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildStaticMeshDeepReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildTextureReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildMaterialReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildSkeletalMeshReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildAnimationReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildControlRigReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildNiagaraReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildAudioReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildWidgetReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString BuildActorBlueprintReportJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString ConfigureDomainSmokeWidgetJson(UObject* Asset);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderWidgetPreviewImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderMaterialObservationImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderNiagaraObservationImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderAnimationObservationImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderAudioObservationImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static FString RenderActorBlueprintObservationImagesJson(UObject* Asset, const FString& OutputDir);

    UFUNCTION(BlueprintCallable, Category = "Codex Asset Automation")
    static bool RunLiveEditorAuthoringRequest(const FString& RequestPath, const FString& ReportPath);
};
